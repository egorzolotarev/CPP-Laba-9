#pragma once
#include <cstdint>

template<typename T>
class FutureResult {
public:
    using ValueType = T;
    FutureResult() = default;
    explicit FutureResult(uint64_t id) : id_(id) {}
    uint64_t id() const { return id_; }
private:
    uint64_t id_ = 0;
};

template<typename T>
struct is_future_result : std::false_type {};

template<typename T>
struct is_future_result<FutureResult<T>> : std::true_type {};

template<typename T>
inline constexpr bool is_future_result_v = is_future_result<T>::value;

template<typename T>
struct resolve_arg {
    using type = T;
};

template<typename T>
struct resolve_arg<FutureResult<T>> {
    using type = typename FutureResult<T>::ValueType;
};

template<typename T>
using resolved_arg_t = typename resolve_arg<std::decay_t<T>>::type;
