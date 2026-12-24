#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace lowlat {

template <typename T> class vector {
  std::size_t size_{};
  std::size_t capacity_{};
  T *data_ = nullptr;

public:
  constexpr vector() noexcept = default;

  explicit vector(std::size_t capacity)
      : capacity_(capacity), data_(new T[capacity]) {};

  vector(const vector &other) {
    size_ = other.size_;
    capacity_ = other.capacity_;
    T *new_data = new T[other.capacity_];
    for (std::size_t i{}; i < size_; ++i)
      new_data[i] = other.data_[i];
    data_ = new_data;
  }

  vector &operator=(const vector &other) {
    if (this == &other)
      return *this;

    T *new_data = new T[other.capacity_];
    for (std::size_t i{}; i < other.size_; ++i)
      new_data[i] = other.data_[i];

    delete[] data_;

    data_ = new_data;
    size_ = other.size_;
    capacity_ = other.capacity_;

    return *this;
  }

  vector(vector &&other) noexcept
      : size_(std::exchange(other.size_, 0)),
        capacity_(std::exchange(other.capacity_, 0)),
        data_(std::exchange(other.data_, nullptr)) {}

  vector &operator=(vector &&other) noexcept {
    if (this == &other)
      return *this;
    delete[] data_;
    data_ = std::exchange(other.data_, nullptr);
    size_ = std::exchange(other.size_, 0);
    capacity_ = std::exchange(other.capacity_, 0);
    return *this;
  }

  ~vector() noexcept { delete[] data_; }

  T &operator[](std::size_t idx) { return data_[idx]; }

  void pop_back() {
    if (size_ == 0)
      return;
    --size_;
  }

  std::size_t size() const { return size_; }

  T &at(std::size_t idx) {
    if (idx >= size_)
      throw std::out_of_range("Out of bounds");
    return data_[idx];
  }

  T &back() { return data_[size_ - 1]; }

  T &front() { return data_[0]; }

  void reserve(std::size_t new_capacity) {
    if (new_capacity > capacity_) {
      T *new_data = new T[new_capacity];
      for (std::size_t i{}; i < size_; ++i)
        new_data[i] = data_[i];
      delete[] data_;
      data_ = new_data;
      capacity_ = new_capacity;
    }
  }

  void push_back(const T &value) {
    if (size_ == capacity_) {
      T item = value;
      reserve((capacity_ == 0) ? 1 : capacity_ * 2);
      data_[size_] = item;
    } else {
      data_[size_] = value;
    }
    ++size_;
  }

  void push_back(T &&value) {
    if (size_ == capacity_) {
      T item = std::move(value);
      reserve((capacity_ == 0) ? 1 : capacity_ * 2);
      data_[size_] = std::move(item);
    } else {
      data_[size_] = std::move(value);
    }
    ++size_;
  }
};

}; // namespace lowlat
