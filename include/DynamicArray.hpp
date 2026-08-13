#pragma once
#include <cstddef>          // provides: size_t, ptrdiff_t
#include <memory>           // provides: allocator<T>, construct_at, destroy_at
                            // uninitialized_move
#include <initializer_list> // provides: intializer_list<T>
#include <stdexcept>        // provides: out_of_range, length_error
#include <type_traits> // provides: is_nothrow checks for move copy and swap (not used here)
#include <utility> // provides: move, forward, swap

template <typename T> class DynamicArray {
private:
  T *data_;
  std::size_t size_;
  std::size_t capacity_;
  std::allocator<T> allocator_;

  void grow() {
    // vector full, need to reassign buffer
    T *old_data = this->data_;
    std::size_t old_capacity = this->capacity_;
    std::size_t new_capacity = this->capacity_ * 2;
    T *buffer = allocator_.allocate(new_capacity);

    // try moving/copying data (whichever is preferred)
    try {
      if constexpr (std::is_nothrow_move_constructible_v<T> ||
                    !std::is_copy_constructible_v<T>) {
        std::uninitialized_move(old_data, old_data + this->size_, buffer);
      } else {
        std::uninitialized_copy(old_data, old_data + this->size_, buffer);
      }
      // using an ellipsis handler to catch ANY possible error
    } catch (...) {
      allocator_.deallocate(buffer, new_capacity);
      throw;
    }

    // deallocate unnecessary memory
    for (std::size_t i = 0; i < this->size_; i++) {
      std::destroy_at(old_data + i);
    }
    allocator_.deallocate(old_data, old_capacity);

    // assign the new data and variables
    this->data_ = buffer;
    this->capacity_ = new_capacity;
  }

public:
  using iterator = T *;
  using const_iterator = const T *;

  DynamicArray() noexcept
      : data_(allocator_.allocate(1)), size_(0), capacity_(1) {}

  ~DynamicArray() noexcept {
    if (this->data_ != nullptr) {
      for (std::size_t i = 0; i < this->size_; i++) {
        std::destroy_at(this->data_ + i);
      }
      allocator_.deallocate(this->data_, this->capacity_);
      this->data_ = nullptr;
    }
    this->size_ = 0;
    this->capacity_ = 0;
  }

  DynamicArray(const DynamicArray &other)
      : data_(allocator_.allocate(other.capacity_)), size_(other.size_),
        capacity_(other.capacity_) {
    try {
      std::uninitialized_copy(other.data_, other.data_ + other.size_,
                              this->data_);
    } catch (...) {
      allocator_.deallocate(this->data_, this->capacity_);
      throw;
    }
  }

  DynamicArray(std::initializer_list<T> l)
      : data_(allocator_.allocate(l.size())), size_(l.size()),
        capacity_(l.size()) {
    try {
      std::uninitialized_copy(l.begin(), l.end(), this->data_);
    } catch (...) {
      allocator_.deallocate(this->data_, l.size());
      throw;
    }
  }

  DynamicArray(std::size_t size) : data_(nullptr), size_(0), capacity_(size) {
    this->resize(size);
  }

  // is this actually correct still, not sure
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
    DynamicArray temp(other);
    this->swap(temp);
    return *this;
  }

  DynamicArray &operator=(DynamicArray &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    for (int i = 0; i < this->size_; i++) {
      std::destroy_at(this->data_ + i);
    }
    allocator_.deallocate(this->data_, this->capacity_);
    // std::move does not move anything, its just there to change the
    // value type so that we can actually use move semantics
    // important thing is that the move actually happens when the
    // developer codes it out
    this->data_ = other.data_;
    this->size_ = other.size_;
    this->capacity_ = other.capacity_;

    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;

    return *this;
  }

  // this is a template function, the idea is to let type deduction be handled
  // by the template type instead of handling it using overloads (here U can
  // be both const T and T as well) this is helpful in remove redundant code,
  // since the forwarding handles the value type, so we do not need separate
  // copy() and move() calls in two overloaded functions
  template <typename U> void push_back(U &&v) {
    this->emplace_back(std::forward<U>(v));
  }

  template <typename... U> void emplace_back(U &&...v) {
    if (this->size_ == this->capacity_) {
      grow();
    }
    std::construct_at(this->data_ + this->size_, std::forward<U>(v)...);
    ++this->size_;
  }

  std::size_t size() const { return this->size_; }

  std::size_t capacity() const { return this->capacity_; }

  bool empty() const { return (this->size_ == 0); }

  void clear() {
    for (std::size_t i = 0; i < this->size_; i++) {
      std::destroy_at(this->data_ + i);
    }
    this->size_ = 0;
  }

  void swap(DynamicArray<T> &other) noexcept {
    std::swap(this->data_, other.data_);
    std::swap(this->size_, other.size_);
    std::swap(this->capacity_, other.capacity_);
  }

  void reserve(const std::size_t space) {
    if (this->capacity_ < space) {
      T *buffer = allocator_.allocate(space);

      if (this->data_ != nullptr) {
        try {
          if constexpr (std::is_nothrow_move_constructible_v<T> ||
                        !std::is_copy_constructible_v<T>) {
            std::uninitialized_move(this->data_, this->data_ + this->size_,
                                    buffer);
          } else {
            std::uninitialized_copy(this->data_, this->data_ + this->size_,
                                    buffer);
          }
        } catch (...) {
          allocator_.deallocate(buffer, space);
          throw;
        }

        for (std::size_t i = 0; i < this->size_; i++) {
          std::destroy_at(this->data_ + i);
        }
        allocator_.deallocate(this->data_, this->capacity_);
      }

      this->data_ = buffer;
      this->capacity_ = space;
    }
  }

  void resize(const std::size_t newSize) {
    reserve(newSize);
    if (newSize > this->size_) {
      for (std::size_t i = this->size_; i < newSize; i++) {
        // use brace initalization for making sure
        // that the data_ present in default assigned
        // memory blocks is not garbage
        try {
          std::construct_at(this->data_ + i, T{});
        } catch (...) {
          for (std::size_t j = this->size_; j < i; j++) {
            std::destroy_at(this->data_ + j);
          }
          throw;
        }
      }
    } else if (newSize < this->size_) {
      for (std::size_t i = this->size_; i > newSize; i--) {
        std::destroy_at(this->data_ + (i - 1));
      }
    }
    this->size_ = newSize;
  }

  const T &operator[](const int index) const { return this->data_[index]; }

  T &operator[](const int index) { return this->data_[index]; }

  void pop_back() noexcept {
    if (!this->empty()) {
      std::destroy_at(this->data_ + this->size_ - 1);
      --this->size_;
    }
  }

  const T &front() const {
    if (!this->empty()) {
      return this->data_[0];
    } else {
      throw std::out_of_range(
          "In function const DynamicArray::front() const ; index "
          "out of range, recheck indices");
    }
  }

  T &front() {
    if (!this->empty()) {
      return this->data_[0];
    } else {
      throw std::out_of_range("In function DynamicArray::front() ; index "
                              "out of range, recheck indices");
    }
  }

  const T &back() const {
    if (!this->empty()) {
      return this->data_[this->size_ - 1];
    } else {
      throw std::out_of_range(
          "In function const DynamicArray::back() const ; index "
          "out of range, recheck indices");
    }
  }

  T &back() {
    if (!this->empty()) {
      return this->data_[this->size_ - 1];
    } else {
      throw std::out_of_range("In function DynamicArray::back(); index "
                              "out of range, recheck indices");
    }
  }

  const T *data() const noexcept { return this->data_; }

  T *data() noexcept { return this->data_; }

  const T &at(std::size_t index) const {
    if (index >= this->size_) {
      throw std::out_of_range(
          "in function DynamicArray::at(std::size_t index) --> std::size_t "
          "index is out of bounds, please recheck the indices");
    }
    return this->data_[index];
  }

  T &at(std::size_t index) {
    if (index >= this->size_) {
      throw std::out_of_range(
          "in function DynamicArray::at(std::size_t index) --> std::size_t "
          "index is out of bounds, please recheck the indices");
    }
    return this->data_[index];
  }

  iterator begin() noexcept { return this->data_; }
  const_iterator begin() const noexcept { return this->data_; }
  const_iterator cbegin() const noexcept { return this->begin(); }
  iterator end() noexcept { return this->data_ + this->size_; }
  const_iterator end() const noexcept { return this->data_ + this->size_; }
  const_iterator cend() const noexcept { return this->end(); }
};
