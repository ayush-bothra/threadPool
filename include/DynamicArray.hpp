#include <cstddef> // provides: size_t, ptrdiff_t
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
  std::allocator<T> allocator_;

  void grow() {
    // vector full, need to reassign buffer
    T *old_data = this->data_;
    std::size_t old_capacity = this->capacity_;
    this->capacity_ *= 2;
    T *buffer = allocator_.allocate(this->capacity_);

    std::uninitialized_move(old_data, old_data + this->size_, buffer);
    for (int i = 0; i < this->size_; i++) {
      allocator_.destroy_at(old_data + i);
    }
    allocator_.deallocate(old_data, old_capacity);
    this->data_ = buffer;
  }

public:
  DynamicArray() noexcept
      : data_(allocator_.allocate(1)), size_(0), capacity_(1) {}

  ~DynamicArray() noexcept {
    if (this->data_ != nullptr) {
      for (int i = 0; i < this->size_; i++) {
        allocator_.destroy_at(this->data_ + i);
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
    std::uninitialized_copy(other.data_, other.data_ + other.size_,
                            this->data_);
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

    for (int i = 0; i < this->size_; i++) {
      allocator_.destroy_at(this->data_ + i);
    }
    allocator_.deallocate(this->data_, this->capacity_);
    this->data_ = allocator_.allocate(other.capacity_);
    this->size_ = other.size_;
    this->capacity_ = other.capacity_;
    std::uninitialized_copy(other.data_, other.data_ + other.size_,
                            this->data_);

    return *this;
  }

  DynamicArray &operator=(DynamicArray &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    for (int i = 0; i < this->size_; i++) {
      allocator_.destroy_at(this->data_ + i);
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
  // by the template type instead of handling it using overloads (here U can be
  // both const T and T as well) this is helpful in remove redundant code, since
  // the forwarding handles the value type, so we do not need separate copy()
  // and move() calls in two overloaded functions
  template <typename U> void push_back(U &&v) {
    if (this->size_ == this->capacity_) {
      grow();
    }
    allocator_.construct_at(this->data_ + this->size_, std::forward<U>(v));
    ++this->size_;
  }

  std::size_t size() const { return this->size_; }

  std::size_t capacity() const { return this->capacity_; }

  bool empty() const { return (this->size_ == 0); }

  void clear() {
    for (int i = 0; i < this->size_; i++) {
      allocator_.destroy_at(this->data_ + i);
    }
    this->size_ = 0;
  }

  void reserve(const std::size_t space) {
    if (this->capacity_ < space) {
      T *buffer = allocator_.allocate(space);
      std::uninitialized_move(this->data_, this->data_ + this->size_, buffer);
      for (std::size_t i = 0; i < this->size_; i++) {
        allocator_.destroy_at(this->data_ + i);
      }
      allocator_.deallocate(this->data_, this->capacity_);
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
        allocator_.construct_at(this->data_ + i, T{});
      }
    } else if (newSize < this->size_) {
      for (std::size_t i = this->size_; i > newSize; i--) {
        allocator_.destroy_at(this->data_ + (i - 1));
      }
    }
    this->size_ = newSize;
  }

  const T &operator[](const int index) const { return this->data_[index]; }

  T &operator[](const int index) { return this->data_[index]; }

  void pop_back() {
    if (!this->empty()) {
      allocator_.destroy_at(this->data_ + this->size_ - 1);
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

  const T *data() const { return this->data_; }

  T *data() { return this->data_; }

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
};
