#include "DynamicArray.hpp"
#include <cassert>
#include <concepts>
#include <iostream>
#include <utility>
struct Tracker {
  inline static int default_ctor;
  inline static int value_ctor;
  inline static int copy_ctor;
  inline static int move_ctor;

  inline static int copy_assign;
  inline static int move_assign;

  inline static int destructor;

  int value;

  Tracker() : value(0) { ++default_ctor; }

  Tracker(int data) : value(data) { ++value_ctor; }

  Tracker(const Tracker &) { ++copy_ctor; }

  Tracker(Tracker &&) noexcept { ++move_ctor; }

  ~Tracker() { ++destructor; }

  Tracker &operator=(const Tracker &) {
    ++copy_assign;
    return *this;
  }

  Tracker &operator=(Tracker &&) {
    ++move_assign;
    return *this;
  }

  static void reset() {
    default_ctor = 0;
    value_ctor = 0;
    copy_ctor = 0;
    move_ctor = 0;

    copy_assign = 0;
    move_assign = 0;

    destructor = 0;
  }
};

void test_size_constructor() {
  Tracker::reset();
  {
    DynamicArray<Tracker> v(5);

    assert(Tracker::default_ctor == 5);
    assert(Tracker::destructor == 5);
  }
  assert(Tracker::destructor == 5);
}

// this introduces function pointers, the idea here is to point
// to the address of the function, to do this we use a void pointer
// because we do not care about type (its an address), then once the address is
// obtained, we simply call it, shifting execution to that block
void run_test(const std::string &name, void (*test)()) {
  std::cout << "[RUN] " << name << '\n';

  try {
    test();
    std::cout << "[PASS] " << name << '\n';
  } catch (...) {
    std::cout << "[FAILED]: " << '\n';
    throw;
  }
}

int main() {

  // tests
  run_test("Size Constructor test: ", test_size_constructor);
}
