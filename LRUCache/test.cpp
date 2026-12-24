#include "LRUCache.hpp"

#include <cassert>
#include <iostream>
#include <list>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>

using lowlat::LRUCache;

void test_zero_capacity() {
  bool threw = false;
  try {
    LRUCache<int, int> cache(0);
  } catch (const std::invalid_argument &) {
    threw = true;
  }
  assert(threw);
}

void test_get_miss() {
  LRUCache<int, int> cache(2);
  assert(!cache.get(1)); // empty cache

  cache.put(1, 10);
  assert(!cache.get(2));

  // The misses must not have added junk keys that take up room.
  cache.put(2, 20);
  assert(cache.get(1) == 10);
  assert(cache.get(2) == 20);
}

void test_get_hit() {
  LRUCache<int, int> cache(2);
  cache.put(1, 10);
  assert(cache.get(1) == 10);
  assert(cache.get(1) == 10); // reading does not remove it
}

void test_put_below_capacity() {
  LRUCache<int, int> cache(3);
  cache.put(1, 10);
  cache.put(2, 20);
  cache.put(3, 30); // exactly full, so nothing is evicted yet
  assert(cache.get(1) == 10);
  assert(cache.get(2) == 20);
  assert(cache.get(3) == 30);
}

void test_put_evicts_oldest() {
  LRUCache<int, int> cache(2);
  cache.put(1, 10);
  cache.put(2, 20);
  cache.put(3, 30); // evicts 1
  assert(!cache.get(1));
  assert(cache.get(2) == 20);
  assert(cache.get(3) == 30);

  cache.put(1, 11); // an evicted key can come back, evicts 2
  assert(cache.get(1) == 11);
  assert(!cache.get(2));
}

void test_get_saves_from_eviction() {
  LRUCache<int, int> cache(2);
  cache.put(1, 10);
  cache.put(2, 20);
  assert(cache.get(1) == 10); // 2 is now the oldest
  cache.put(3, 30);
  assert(!cache.get(2));
  assert(cache.get(1) == 10);
  assert(cache.get(3) == 30);
}

void test_put_existing_key() {
  LRUCache<int, int> cache(2);
  cache.put(1, 10);
  cache.put(2, 20);
  cache.put(1, 11); // overwrites, and 2 is now the oldest
  cache.put(3, 30); // evicts 2
  assert(cache.get(1) == 11);
  assert(!cache.get(2));
  assert(cache.get(3) == 30);
}

// Overwriting while full must not evict anything.
void test_put_existing_key_when_full() {
  LRUCache<int, int> cache(2);
  cache.put(1, 10);
  cache.put(2, 20);
  cache.put(2, 21);
  assert(cache.get(1) == 10);
  assert(cache.get(2) == 21);
}

void test_capacity_one() {
  LRUCache<int, int> cache(1);
  cache.put(1, 10);
  cache.put(1, 11);
  assert(cache.get(1) == 11);
  cache.put(2, 20);
  assert(!cache.get(1));
  assert(cache.get(2) == 20);
}

void test_other_types() {
  LRUCache<std::string, std::string> names(2);
  names.put("a", std::string(40, 'x'));
  assert(names.get("a") == std::string(40, 'x'));
  assert(!names.get("b"));

  // -1 is a normal value here, not a sign of a miss.
  LRUCache<char, int> numbers(1);
  numbers.put('a', -1);
  assert(numbers.get('a').has_value());
  assert(numbers.get('a') == -1);
}

// Runs random operations against a slow but simple version: a plain list,
// newest first, searched from the start every time.
void test_random_against_simple_version() {
  const std::size_t capacity = 8;
  LRUCache<int, int> cache(capacity);
  std::list<std::pair<int, int>> simple;
  std::mt19937 rng(1); // fixed seed, so a failure can be repeated

  for (int i = 0; i < 100000; ++i) {
    int key = static_cast<int>(rng() % 20);
    auto it = simple.begin();
    while (it != simple.end() && it->first != key)
      ++it;

    if (rng() % 2 == 0) {
      auto result = cache.get(key);
      assert(result.has_value() == (it != simple.end()));
      if (result) {
        assert(*result == it->second);
        simple.splice(simple.begin(), simple, it);
      }
    } else {
      cache.put(key, i);
      if (it != simple.end())
        simple.erase(it);
      else if (simple.size() == capacity)
        simple.pop_back();
      simple.push_front({key, i});
    }
  }
}

int main() {
  test_zero_capacity();
  test_get_miss();
  test_get_hit();
  test_put_below_capacity();
  test_put_evicts_oldest();
  test_get_saves_from_eviction();
  test_put_existing_key();
  test_put_existing_key_when_full();
  test_capacity_one();
  test_other_types();
  test_random_against_simple_version();
  std::cout << "All tests passed\n";
}
