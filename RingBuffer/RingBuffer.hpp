#include <cstddef>
#include <utility>
#include <vector>

namespace lowlat {

template <typename T> class RingBuffer {
  std::size_t head_{};
  std::size_t tail_{};
  std::size_t capacity_{};
  std::size_t count_{};
  std::vector<T> q_{};

public:
  RingBuffer(int capacity) : capacity_(capacity), q_(capacity) {};

  RingBuffer(RingBuffer &&other)
      : head_(std::exchange(other.head_, 0)),
        tail_(std::exchange(other.tail_, 0)),
        capacity_(std::exchange(other.capacity_, 0)),
        count_(std::exchange(other.count_, 0)), q_(std::move(other.q_)) {}

  T *front() {
    if (!count_)
      return nullptr;
    return &q_[head_];
  }

  bool pop() {
    if (!count_)
      return false;
    head_ = (head_ + 1) % capacity_; // next read is one back
    count_--;
    return true;
  }

  bool push(const T &value) {
    if (count_ == capacity_)
      return false;
    q_[tail_] = value; // insert
    tail_ = (tail_ + 1) % capacity_;
    count_++;
    return true;
  }

  bool push(T &&value) {
    if (count_ == capacity_)
      return false;
    q_[tail_] = std::move(value); // insert
    tail_ = (tail_ + 1) % capacity_;
    count_++;
    return true;
  }

  std::size_t size() const { return count_; }
};

} // namespace lowlat
