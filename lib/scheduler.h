#pragma once
#include <vector>
#include <memory>
// template <typename Func, typename par1_t, typename par2_t>
// class Sheduler;

// /*──────────────────────── trait «это Sheduler» ─────────────────────*/
// template<class T> struct is_sheduler_impl: std::false_type {};
// template<class F,class A1,class A2>
// struct is_sheduler_impl< Sheduler<F,A1,A2> >: std::true_type  {};

// template<class T>
// inline constexpr bool is_sheduler_v =
//     is_sheduler_impl< std::remove_cv_t<std::remove_reference_t<T>> >::value;

// /*────────────────────────  unwrap_type  ───────────────────────────*/
// /* 0)  общая версия: «оставь как есть» */
// template<class T> struct unwrap_type {
//     using Decayed = std::remove_cv_t<std::remove_reference_t<T>>;
//     using type    = Decayed;
// };

// /* 1)  если сам Sheduler<…>  →  его FuncReturnType */
// template<class F,class A1,class A2>
// struct unwrap_type< Sheduler<F,A1,A2> > {
//     using type = typename Sheduler<F,A1,A2>::FuncReturnType;
// };

// /* 2)  если указатель на что‑то  →  распаковать то, на что он указывает
//        (* T может снова быть Sheduler, или Sheduler*, и так рекурсивно) */
// template<class T>
// struct unwrap_type< T* > {
//     using type = typename unwrap_type<T>::type;
// };

// /* alias‑псевдоним */
// template<class T>
// using unwrap_t = typename unwrap_type<T>::type;


struct ISheduler {
  virtual ~ISheduler() = default;
  virtual void exec() = 0;
  bool has_res = false;
};

template <typename Func, typename par1_t, typename par2_t>
class Sheduler: public ISheduler {
public:
  Func func;
  par1_t p1;
  par2_t p2;
  typedef FuncResultType;
  //using FuncReturnType = typename std::invoke_result_t<Func, unwrap_t<par1_t>, unwrap_t<par2_t>>;
  //FuncReturnType res;

  Sheduler(Func func, par1_t p1, par2_t p2): func(func), p1(p1), p2(p2){} 

  void exec() override{
    get_res();
  }

  FuncReturnType get_res(){
    if (!has_res){
      has_res = true;



      // if constexpr (std::is_member_function_pointer_v<Func>) {
      //   auto pp2 = unwrap(p2); 
      //   if constexpr (std::is_pointer_v<std::remove_reference_t<par1_t>>) {
      //     res = (p1->*func)(pp2);     
      //   } else {
      //     res = (p1.*func)(pp2);      
      //   }
      // } else {
      //   auto pp1 = unwrap(p1);
      //   auto pp2 = unwrap(p2);
      //   res = func(pp1, pp2); 
      // }
    }

    return res;
  }
};

// TODO: Implement scheduler
class TTaskScheduler {
public:


  std::vector<std::unique_ptr<ISheduler>> objects;

  template <typename Func, typename par1_t, typename par2_t>
  Sheduler<Func, par1_t, par2_t>* add(Func func, par1_t p1, par2_t p2) {
    
    auto uptr = std::make_unique<Sheduler<Func, par1_t, par2_t>>(func, std::move(p1), std::move(p2));
    Sheduler<Func, par1_t, par2_t>* raw = uptr.get(); 

    objects.push_back(std::move(uptr));   
    return raw;   
  }

  template <typename res>
  auto getFutureResult(auto& id){
    return id;
  }

  template <typename res>
  res getResult(auto id){
    return id -> get_res();
  }

  void executeAll(){
    for (int i = 0; i < objects.size(); i++){
      if (!objects[i] -> has_res){
        objects[i] -> exec();
      }
    }
  }
};



