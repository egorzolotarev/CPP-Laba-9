#include <iostream>

#include "scheduler.h"

struct AddNumber {
    float add(float a) const {
        return a + number;
    }

    float number;
};

int main(int argc, char** argv) {
  float a = 1;
  float b = -2;
  float c = -1;

  AddNumber add{
    .number = 3
  };

  TTaskScheduler scheduler;

  auto id1 = scheduler.add([](float a, float c) {return -4 * a * c;}, a, c);
  float res = scheduler.getResult<float>(id1);

  std::cout << res << "\n";

  auto id2 = scheduler.add(&AddNumber::add, add, scheduler.getFutureResult<float>(id1));
  float res1 = scheduler.getResult<float>(id2);

  std::cout << res1;

}