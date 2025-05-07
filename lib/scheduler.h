#pragma once


#include "future_result.h"
#include "my_std.h"

#include <vector>
#include <unordered_map>
#include <memory>
#include <queue>
#include <stdexcept>
#include <cstdint>
#include <unordered_set>

class TTaskScheduler;

class TaskBase {
public:
    virtual ~TaskBase() = default;
    virtual void execute(TTaskScheduler& scheduler) = 0;
    virtual bool isExecuted() const = 0;
    virtual void* getResultPtr() = 0;
    virtual std::exception_ptr getException() const = 0;
};

template<typename ResultType, typename Callable, typename... Args>
class TaskImpl : public TaskBase {
public:
    TaskImpl(Callable callable, Args... args)
        : callable_(std::move(callable)), args_(my_forward<Args>(args)...) {}

    void execute(TTaskScheduler& scheduler) override {
        if (executed_) return;
        executed_ = true;

        try {
            auto resolvedArgs = resolveArgs(scheduler);
            result_ = my_apply([this](auto&&... args) {
                return my_invoke(callable_, my_forward<decltype(args)>(args)...);
            }, resolvedArgs);
        } catch (...) {
            exception_ = std::current_exception();
        }
    }

    bool isExecuted() const override { return executed_; }
    void* getResultPtr() override { return &result_; }
    std::exception_ptr getException() const override { return exception_; }

private:
    template<size_t... Is>
    auto resolveArgsHelper(TTaskScheduler& scheduler, my_index_sequence<Is...>) {
        return std::make_tuple(resolveArg(std::get<Is>(args_), scheduler)...);
    }

    auto resolveArgs(TTaskScheduler& scheduler) {
        return resolveArgsHelper(scheduler, my_index_sequence_for<Args...>{});
    }

    template<typename Arg>
    auto resolveArg(const Arg& arg, TTaskScheduler& scheduler) {
        if constexpr (is_future_result_v<std::decay_t<Arg>>) {
            return scheduler.template getResult<typename std::decay_t<Arg>::ValueType>(arg.id());
        } else {
            return arg;
        }
    }

    Callable callable_;
    std::tuple<Args...> args_;
    ResultType result_{};
    std::exception_ptr exception_;
    bool executed_ = false;
};



class TTaskScheduler {
public:
    template <typename... Ts>
    struct decay_pack;

    template <typename... Ts>
    struct decay_pack<std::tuple<Ts...>> {
        using type = std::tuple<std::decay_t<Ts>...>;
    };

    template<typename Callable, typename... Args>
    uint64_t add(Callable&& callable, Args&&... args) {
        using ArgTypes = std::tuple<Args...>;
        using ProcessedArgTypes = process_args_t<ArgTypes>;
        using ResultType = std::invoke_result_t<Callable, resolved_arg_t<Args>...>;

        auto task = std::make_unique<TaskImpl<
            ResultType,
            std::decay_t<Callable>,
            std::decay_t<Args>...
        >>(
            my_forward<Callable>(callable),
            my_forward<Args>(args)...
        );
        
        uint64_t id = nextId_++;
        tasks_[id] = std::move(task);
        processDependencies(id, my_forward<Args>(args)...);
        return id;
    }

    template<typename T>
    T getResult(uint64_t id) {
        auto it = tasks_.find(id);
        if (it == tasks_.end()) throw std::runtime_error("Task not found");
        
        TaskBase* task = it->second.get();
        if (!task->isExecuted()) executeTaskAndDependencies(id);
        
        if (task->getException()) std::rethrow_exception(task->getException());
        return *static_cast<T*>(task->getResultPtr());
    }

    template<typename T>
    FutureResult<T> getFutureResult(uint64_t id) {
        return FutureResult<T>(id);
    }

    void executeAll() {
        std::unordered_map<uint64_t, int> inDegree = inDegree_;
        std::queue<uint64_t> queue;

        for (const auto& [id, _] : tasks_) 
            if (inDegree[id] == 0) queue.push(id);

        while (!queue.empty()) {
            uint64_t currentId = queue.front();
            queue.pop();

            TaskBase* task = tasks_.at(currentId).get();
            if (!task->isExecuted()) task->execute(*this);

            for (uint64_t dependentId : adjacencyList_[currentId]) 
                if (--inDegree[dependentId] == 0) queue.push(dependentId);
        }
    }

private:
    template<typename Tuple, size_t... Is>
    static auto process_args(my_index_sequence<Is...>) {
        return std::tuple<resolved_arg_t<std::tuple_element_t<Is, Tuple>>...>{};
    }

    template<typename Tuple>
    using process_args_t = decltype(process_args<Tuple>(
        my_make_index_sequence<std::tuple_size_v<Tuple>>{}
    ));

    template<typename Arg>
    void processDependencies(uint64_t currentId, Arg&& arg) {
        if constexpr (is_future_result_v<std::decay_t<Arg>>) {
            adjacencyList_[arg.id()].push_back(currentId);
            inDegree_[currentId]++;
        }
    }

    template<typename... Args>
    void processDependencies(uint64_t currentId, Args&&... args) {
        (processDependencies(currentId, my_forward<Args>(args)), ...);
    }

    void executeTaskAndDependencies(uint64_t id) {
        auto* task = tasks_.at(id).get();
        if (task->isExecuted()) return;

        for (uint64_t depId : adjacencyList_[id]) 
            executeTaskAndDependencies(depId);

        task->execute(*this);
    }

    uint64_t nextId_ = 1;
    std::unordered_map<uint64_t, std::unique_ptr<TaskBase>> tasks_;
    std::unordered_map<uint64_t, std::vector<uint64_t>> adjacencyList_;
    std::unordered_map<uint64_t, int> inDegree_;
};



