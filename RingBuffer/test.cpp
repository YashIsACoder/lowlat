#include "RingBuffer.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <utility>

using lowlat::RingBuffer;

// Checks the front value, then pops it.
void expect_pop(RingBuffer<int> &rb, int expected) {
  int *value = rb.front();
  assert(value != nullptr);
  assert(*value == expected);
  bool popped = rb.pop();
  assert(popped);
}

void test_empty() {
  RingBuffer<int> rb(3);
  assert(rb.size() == 0);
  assert(rb.front() == nullptr);
  assert(!rb.pop());

  // The failed pop must not have moved head_.
  assert(rb.size() == 0);
  assert(rb.push(10));
  expect_pop(rb, 10);
}

void test_full() {
  RingBuffer<int> rb(3);
  assert(rb.push(10));
  assert(rb.push(20));
  assert(rb.push(30));
  assert(!rb.push(40)); // rejected

  // The failed push must not have changed anything.
  assert(rb.size() == 3);
  expect_pop(rb, 10);
  expect_pop(rb, 20);
  expect_pop(rb, 30);
  assert(rb.size() == 0);
}

void test_wraparound() {
  RingBuffer<int> rb(3);
  assert(rb.push(10));
  assert(rb.push(20));
  assert(rb.push(30));
  expect_pop(rb, 10);
  assert(rb.push(40)); // reuses slot 0

  assert(rb.size() == 3);
  expect_pop(rb, 20);
  expect_pop(rb, 30);
  expect_pop(rb, 40);
  assert(rb.front() == nullptr);
}

void test_zero_capacity() {
  RingBuffer<int> rb(0);
  assert(rb.size() == 0);
  assert(!rb.push(10));
  assert(!rb.pop());
  assert(rb.front() == nullptr);
}

// Moving the whole buffer: b takes everything, a is a valid empty buffer.
void test_move_buffer() {
  RingBuffer<int> a(3);
  assert(a.push(10));
  RingBuffer<int> b = std::move(a);

  assert(b.size() == 1);
  expect_pop(b, 10);
  assert(a.size() == 0);
  assert(a.front() == nullptr);
  assert(!a.push(20)); // a has no slots left
}

// Pushing an element: a named variable is copied, std::move(...) is moved.
void test_push_copy_and_move() {
  RingBuffer<std::string> rb(2);
  std::string s(40, 'x');

  assert(rb.push(s));
  assert(s.size() == 40); // copied, so s is untouched

  assert(rb.push(std::move(s)));
  assert(s.empty()); // moved, so the slot took s's memory

  assert(rb.size() == 2);
  assert(*rb.front() == std::string(40, 'x'));
}

int main() {
  test_empty();
  test_full();
  test_wraparound();
  test_zero_capacity();
  test_move_buffer();
  test_push_copy_and_move();
  std::cout << "All tests passed\n";
}
