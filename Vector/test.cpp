#include "vector.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

using lowlat::vector;

// Builds {start, start + 1, ...} with n items.
vector<int> make(int n, int start) {
  vector<int> v;
  for (int i = 0; i < n; ++i)
    v.push_back(start + i);
  return v;
}

void check(vector<int> &v, std::size_t n, int start) {
  assert(v.size() == n);
  for (std::size_t i = 0; i < n; ++i)
    assert(v[i] == start + static_cast<int>(i));
}

void test_push_and_growth() {
  vector<int> v = make(20, 0); // grows from 0 several times
  check(v, 20, 0);
  assert(v.front() == 0);
  assert(v.back() == 19);
  assert(v.size() == 20); // back() must not change the size
}

void test_at_bounds() {
  vector<int> v = make(3, 10);
  assert(v.at(2) == 12);
  bool threw = false;
  try {
    v.at(3);
  } catch (const std::out_of_range &) {
    threw = true;
  }
  assert(threw);
}

void test_pop_back() {
  vector<int> v = make(2, 10);
  v.pop_back();
  check(v, 1, 10);
  v.pop_back();
  v.pop_back(); // already empty, does nothing
  assert(v.size() == 0);
}

void test_reserve() {
  vector<int> v = make(3, 10);
  v.reserve(100);
  check(v, 3, 10);

  int *before = &v[0];
  for (int i = 3; i < 100; ++i)
    v.push_back(10 + i);
  assert(&v[0] == before); // there was room, so nothing was reallocated
  v.reserve(1);            // never shrinks
  check(v, 100, 10);
}

void test_copy() {
  vector<int> a = make(3, 10);
  vector<int> b = a;
  b[0] = 99;
  check(a, 3, 10); // deep copy, so a is untouched

  vector<int> empty;
  empty = a;
  check(empty, 3, 10);

  vector<int> bigger = make(5, 50);
  bigger = a;
  check(bigger, 3, 10);
  check(a, 3, 10);

  vector<int> &same = a;
  a = same; // self-assignment
  check(a, 3, 10);
}

void test_move() {
  vector<int> a = make(3, 10);
  vector<int> b = std::move(a);
  check(b, 3, 10);
  assert(a.size() == 0);
  a.push_back(7); // still usable after being moved from
  check(a, 1, 7);

  vector<int> c = make(5, 50);
  c = std::move(b);
  check(c, 3, 10);
  assert(b.size() == 0);
}

void test_push_own_element() {
  const std::string x(40, 'x');
  vector<std::string> v;
  v.push_back(x);
  for (int i = 0; i < 9; ++i)
    v.push_back(v[0]); // v[0] lives in the array that growth deletes
  for (std::size_t i = 0; i < v.size(); ++i)
    assert(v[i] == x);
}

void test_push_copy_and_move() {
  vector<std::string> v;
  std::string s(40, 'x');
  v.push_back(s);
  assert(s.size() == 40); // copied

  v.push_back(std::move(s)); // full, so this one grows
  assert(s.empty());         // moved

  std::string t(40, 't');
  v.reserve(10);
  v.push_back(std::move(t)); // has room
  assert(t.empty());
  assert(v.size() == 3);
  assert(v[1] == std::string(40, 'x'));
  assert(v[2] == std::string(40, 't'));
}

int main() {
  test_push_and_growth();
  test_at_bounds();
  test_pop_back();
  test_reserve();
  test_copy();
  test_move();
  test_push_own_element();
  test_push_copy_and_move();
  std::cout << "All tests passed\n";
}
