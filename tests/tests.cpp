#include <gtest/gtest.h>
#include "scheduler.h"

TEST(TaskSchedulerTest, BasicTaskExecution) {
    TTaskScheduler scheduler;
    
    // Тест простой задачи без зависимостей
    auto id = scheduler.add([](int a, int b) {
        return a + b;
    }, 2, 3);
    
    scheduler.executeAll();
    
    EXPECT_EQ(scheduler.getResult<int>(id), 5);
}

TEST(TaskSchedulerTest, FutureDependencies) {
    TTaskScheduler scheduler;
    
    // Создаем цепочку зависимостей
    auto id1 = scheduler.add([]() { return 5; });
    auto future = scheduler.getFutureResult<int>(id1);
    auto id2 = scheduler.add([](int a) { return a * 2; }, future);
    
    scheduler.executeAll();
    
    EXPECT_EQ(scheduler.getResult<int>(id2), 10);
}

TEST(TaskSchedulerTest, ExceptionHandling) {
    TTaskScheduler scheduler;
    
    auto id = scheduler.add([]() {
        throw std::runtime_error("test error");
        return 0;
    });
    
    EXPECT_THROW({
        scheduler.executeAll();
        scheduler.getResult<int>(id);
    }, std::runtime_error);
}

TEST(TaskSchedulerTest, ExecutionOrder) {
    TTaskScheduler scheduler;
    std::vector<int> executionOrder;
    
    auto id1 = scheduler.add([&]() {
        executionOrder.push_back(1);
        return 0;
    });
    
    auto id2 = scheduler.add([&](int) {
        executionOrder.push_back(2);
        return 0;
    }, scheduler.getFutureResult<int>(id1));
    
    auto id3 = scheduler.add([&]() {
        executionOrder.push_back(3);
        return 0;
    });
    
    scheduler.executeAll();
    
    // Проверяем порядок выполнения: 1 и 3 могут выполняться параллельно, 2 после 1
    EXPECT_TRUE((
        executionOrder == std::vector<int>{1, 3, 2} ||
        executionOrder == std::vector<int>{3, 1, 2}
    ));
}

TEST(TaskSchedulerTest, ComplexDependencies) {
    TTaskScheduler scheduler;
    
    auto id1 = scheduler.add([]() { return 10; });
    auto id2 = scheduler.add([]() { return 20; });
    
    auto id3 = scheduler.add([](int a, int b) {
        return a + b;
    }, scheduler.getFutureResult<int>(id1),
       scheduler.getFutureResult<int>(id2));
    
    auto id4 = scheduler.add([](int a) {
        return a * 2;
    }, scheduler.getFutureResult<int>(id3));
    
    scheduler.executeAll();
    
    EXPECT_EQ(scheduler.getResult<int>(id4), 60);
}

TEST(TaskSchedulerTest, LazyExecution) {
    TTaskScheduler scheduler;
    bool executed = false;
    
    auto id = scheduler.add([&]() {
        executed = true;
        return 42;
    });
    
    // Не выполняется до явного вызова
    EXPECT_FALSE(executed);
    
    // При получении результата выполняется с зависимостями
    EXPECT_EQ(scheduler.getResult<int>(id), 42);
    EXPECT_TRUE(executed);
}

TEST(TaskSchedulerTest, MultipleTypes) {
    TTaskScheduler scheduler;
    
    auto str_id = scheduler.add([]() { return std::string("hello"); });
    auto length_id = scheduler.add([](const std::string& s) {
        return s.size();
    }, scheduler.getFutureResult<std::string>(str_id));
    
    scheduler.executeAll();
    
    EXPECT_EQ(scheduler.getResult<size_t>(length_id), 5);
}