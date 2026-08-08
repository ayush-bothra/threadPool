#include <algorithm>
#include <cstddef> // provides: size_t, ptrdiff_t
#include <iostream>
#include <iterator>
#include <memory>           // provides: allocator<T>, construct_at, destroy_at
                            // uninitialized_move
#include <initializer_list> // provides: intializer_list<T>
#include <stdexcept>        // provides: out_of_range, length_error
#include <utility>          // provides: move, forward, swap

template <typename T> class DynamicArray {
private:
  T *data_;
  std::size_t size_;
  std::size_t capacity_;

  void grow() {
    // vector full, need to reassign buffer
    this->capacity_ *= 2;
    T *buffer = new T[this->capacity_];

    std::move(this->data_, this->data_ + this->size_, buffer);
    delete[] this->data_;
    this->data_ = buffer;
  }

public:
  DynamicArray() noexcept : data_(new T[1]), size_(0), capacity_(1) {}

  ~DynamicArray() noexcept {
    delete[] this->data_;
    this->data_ = nullptr;
    this->size_ = 0;
    this->capacity_ = 0;
  }

  DynamicArray(const DynamicArray &other)
      : data_(new T[other.capacity_]), size_(other.size_),
        capacity_(other.capacity_) {
    std::copy(other.data_, other.data_ + other.size_, this->data_);
  }

  DynamicArray(DynamicArray &&other) noexcept
      : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
  }

  DynamicArray &operator=(const DynamicArray &other) {
    if (this == &other) {
      return *this;
    }

    delete[] this->data_;
    this->data_ = new T[other.capacity_];
    this->size_ = other.size_;
    this->capacity_ = other.capacity_;
    std::copy(other.data_, other.data_ + other.size_, this->data_);

    return *this;
  }

  DynamicArray &operator=(DynamicArray &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    delete[] this->data_;
    // std::move does not move anything, its just there to change the
    // value type so that we can actually use move semantics
    // important thing is that the move actually happens when the
    // developer codes it out
    this->data_ = std::move(other.data_);
    this->size_ = other.size_;
    this->capacity_ = other.capacity_;

    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;

    return *this;
  }

  void push_back(const T &v) {
    if (this->size_ == this->capacity_) {
      grow();
    }
    this->data_[this->size_] = v;
    this->size_++;
  }

  void push_back(T &&v) {
    if (this->size_ == this->capacity_) {
      grow();
    }
    this->data_[this->size_] = std::move(v);
    this->size_++;
  }

  std::size_t size() const { return this->size_; }

  std::size_t capacity() const { return this->capacity_; }

  bool empty() const { return (this->size_ == 0); }

  void clear() {
    delete[] this->data_;
    this->data_ = new T[1];
    this->size_ = 0;
    this->capacity_ = 1;
  }

  void reserve(const int space) {
    if (this->capacity_ < space) {
      T *buffer = new T[space];
      std::move(this->data_, this->data_ + this->size_, buffer);
      delete[] this->data_;
      this->data_ = buffer;
      this->capacity_ = space;
    }
  }

  void resize(const int newSize) {
    reserve(newSize);

    for (int i = this->size_; i < newSize; i++) {
      // use brace initalization for making sure
      // that the data_ present in default assigned
      // memory blocks is not garbage
      this->data_[i] = T{};
    }
    this->size_ = newSize;
  }

  const T &operator[](const int index) const { return this->data_[index]; }

  T &operator[](const int index) { return this->data_[index]; }

  void pop_back() { --this->size_; }

  T &front() const { return this->data_[0]; }

  T &back() const { return this->data_[this->size_ - 1]; }

  T *data() const { return this->data_; }

  const T &at(std::size_t index) const {
    if (index < 0 || index > this->size_) {
      throw std::out_of_range(
          "in function DynamicArray::at(std::size_t index) --> std::size_t "
          "index is out of bounds, please recheck the indices");
    }
    return this->data_[index];
  }

  T &at(std::size_t index) {
    if (index < 0 || index > this->size_) {
      throw std::out_of_range(
          "in function DynamicArray::at(std::size_t index) --> std::size_t "
          "index is out of bounds, please recheck the indices");
    }
    return this->data_[index];
  }
};
