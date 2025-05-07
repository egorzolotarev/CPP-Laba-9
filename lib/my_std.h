#pragma once

// #include <iostream>
// #include <functional>
// #include <tuple>
// #include <utility>


///////////// forward
template<typename T>
T&& my_forward(std::remove_reference_t<T>& t){
  return static_cast<T&&>(t);
}

///////////// get

// template<size_t I, typename... Args>
// struct get_step;

// template<size_t I, typename Head, typename... Tail>
// struct get_step<I, Head, Tail...> {
//     Head head_;
//     get_step<I - 1, Tail...> next_;

//     get_step(Head head, Tail... tail) : head_(head), next_(tail...) {}

//     auto get_elem() {
//       return next_.get_elem();
//     }
// };

// template<typename Head, typename... Tail>
// struct get_step<0, Head, Tail...> {
//     Head head_;

//     get_step(Head head, Tail... ) : head_(head) {}

//     auto get_elem() {
//       return head_;
//     }
// };  

// template<size_t I>
// struct get_step<I> {
//   auto get_elem() {
//     return -1;
//   }
//   //static_assert(I != I, "Index out of bounds in get_step");
// };

// template<size_t I, typename ...Args>
// auto my_get(std::tuple<Args...>&& t) {
//   get_step<I, Args...> wrapper(args...);
//   return wrapper.get_elem();
// }

///////////// invoke
template<typename Func, typename Obj, typename ...Args>
auto f_is_ptr_on_class(Func&& f, Obj obj, Args... args){
  return (obj.*f)(args...);
}

template<typename Func, typename ...Args>
auto my_invoke(Func&& f, Args&&... args){
  if constexpr (std::is_member_function_pointer_v<std::decay_t<Func>>){
    return f_is_ptr_on_class(f, args...);
  } else {
    return f(args...);
  }
}

///////////// index_sequence
template<std::size_t ...Is>
struct my_index_sequence{};

template<std::size_t N, std::size_t... Is>
struct make_index_sequence_impl : make_index_sequence_impl<N - 1, N - 1, Is...> {};

template<std::size_t... Is>
struct make_index_sequence_impl<0, Is...> {
  using type = my_index_sequence<Is...>;
};

template<std::size_t N>
using my_make_index_sequence = typename make_index_sequence_impl<N>::type;

template<typename... Ts>
using my_index_sequence_for = my_make_index_sequence<sizeof...(Ts)>;

///////////// apply
template<typename Func, typename Tuple, std::size_t... Is>
auto my_apply_dop(Func&& f, Tuple&& t, my_index_sequence<Is...>){
  return f(std::get<Is>(t)...);
}

template<typename Func, typename Tuple>
auto my_apply(Func&& f, Tuple&& t){
  constexpr std::size_t t_size = std::tuple_size<std::remove_reference_t<Tuple>>::value;
  return my_apply_dop(f, t, my_make_index_sequence<t_size>{});
}

