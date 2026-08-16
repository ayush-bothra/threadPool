#include "DynamicArray.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

void check(bool condition, const std::string &message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

void check_count(int actual, int expected, const std::string &name) {
  if (actual != expected) {
    throw std::runtime_error(name + ": expected " + std::to_string(expected) +
                             ", got " + std::to_string(actual));
  }
}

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

  Tracker(const Tracker &other) : value(other.value) { ++copy_ctor; }

  Tracker(Tracker &&other) noexcept : value(other.value) { ++move_ctor; }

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

void test_basic_constructors() {
  Tracker::reset();
  {
    DynamicArray<Tracker> v(5);

    check_count(Tracker::default_ctor, 5, "default constructor count");

    for (int i = 0; i < static_cast<int>(v.size()); i++) {
      check(v[i].value == 0, "default constructed value incorrect");
    }
  }

  check_count(Tracker::destructor, 5, "destructor count");

  Tracker::reset();
  {
    DynamicArray<Tracker> v{Tracker(10), Tracker(20), Tracker(30)};

    check_count(Tracker::value_ctor, 3, "value constructor count");
    check_count(Tracker::copy_ctor, 3, "copy constructor count");
    check_count(Tracker::move_ctor, 0, "move constructor count");

    check(v[0].value == 10, "first value false");
    check(v[1].value == 20, "second value false");
    check(v[2].value == 30, "third value false");
  }

  check_count(Tracker::destructor, 6, "destructor count");
}

void test_copy_move_constructors() {
  Tracker::reset();
  {
    DynamicArray<Tracker> original{Tracker(10), Tracker(20), Tracker(30)};
    DynamicArray<Tracker> copy(original);

    check_count(Tracker::copy_ctor, 6, "copy constructor count");
    check_count(Tracker::value_ctor, 3, "value constructor count");

    check(original.size() == copy.size(), "copy size incorrect");
    check(original.data() != copy.data(), "independent storage invalidated");

    check(copy[0].value == original[0].value, "first copied value incorrect");
    check(copy[1].value == original[1].value, "second copied value incorrect");
    check(copy[2].value == original[2].value, "third copied value incorrect");
  }

  check_count(Tracker::destructor, 9, "copy destructor count");

  Tracker::reset();
  {
    DynamicArray<Tracker> source{Tracker(10), Tracker(20), Tracker(30)};
    auto *old_data = source.data();

    DynamicArray<Tracker> destination(std::move(source));

    check_count(Tracker::move_ctor, 0, "move constructor count");
    check_count(Tracker::value_ctor, 3, "value constructor count");
    check_count(Tracker::copy_ctor, 3, "copy constructor count");

    check(old_data == destination.data(),
          "buffer ownership transfer invalidated");
    check(source.data() == nullptr, "moved-from data not pointing to NULL");
    check(source.size() == 0, "moved-from size not empty");
    check(source.capacity() == 0, "moved-from capacity not empty");

    check(destination[0].value == old_data[0].value,
          "first moved value not matching");
    check(destination[1].value == old_data[1].value,
          "second moved value not matching");
    check(destination[2].value == old_data[2].value,
          "third moved value not matching");
  }

  check_count(Tracker::destructor, 6, "move destructor count");
}

void test_insertion() { Tracker::reset(); }

// this introduces function pointers, the idea here is to point
// to the address of the function, to do this we use a void pointer
// because we do not care about type (its an address), then once the address is
// obtained, we simply call it, shifting execution to that block
void run_test(const std::string &name, void (*test)()) {
  std::cout << "[RUN] " << name << '\n';

  try {
    test();
    std::cout << "[PASS] " << name << '\n';
  } catch (const std::exception &e) {
    std::cout << "[FAILED]: " << e.what() << '\n';
  }
}

int main() {
  run_test("Basic Constructor tests", test_basic_constructors);
  run_test("Copy/Move Constructor tests", test_copy_move_constructors);
}
