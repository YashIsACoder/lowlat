#include "Orderbook.hpp"

#include <cassert>
#include <iostream>
#include <optional>

using lowlat::OrderBook;
using lowlat::Outcome;
using lowlat::Side;

void test_empty_book() {
  OrderBook book;
  assert(book.bestBid() == std::nullopt);
  assert(book.bestAsk() == std::nullopt);
}

void test_best_bid_is_highest() {
  OrderBook book;
  book.add({1, Side::Buy, 99, 5});
  assert(book.bestBid() == 99);
  book.add({2, Side::Buy, 97, 5}); // worse price, best doesn't move
  assert(book.bestBid() == 99);
  book.add({3, Side::Buy, 100, 5});
  assert(book.bestBid() == 100);
  assert(book.bestAsk() == std::nullopt); // the other side is untouched
}

void test_best_ask_is_lowest() {
  OrderBook book;
  book.add({1, Side::Sell, 103, 5});
  assert(book.bestAsk() == 103);
  book.add({2, Side::Sell, 101, 5});
  assert(book.bestAsk() == 101);
  book.add({3, Side::Sell, 106, 5}); // worse price, best doesn't move
  assert(book.bestAsk() == 101);
  assert(book.bestBid() == std::nullopt);
}

void test_add_accepted() {
  OrderBook book;
  auto result = book.add({1, Side::Buy, 100, 5});
  assert(result.outcome == Outcome::Accepted);
  assert(result.trades.empty());

  // A second order at the same price joins the level.
  result = book.add({2, Side::Buy, 100, 3});
  assert(result.outcome == Outcome::Accepted);
  assert(book.bestBid() == 100);
}

void test_duplicate_id() {
  OrderBook book;
  book.add({1, Side::Buy, 99, 5});

  auto result = book.add({1, Side::Buy, 100, 5});
  assert(result.outcome == Outcome::DuplicateId);
  assert(result.trades.empty());
  assert(book.bestBid() == 99); // the rejected order never reached the book

  // Ids are shared by both sides.
  result = book.add({1, Side::Sell, 105, 5});
  assert(result.outcome == Outcome::DuplicateId);
  assert(book.bestAsk() == std::nullopt);
}

void test_invalid_quantity() {
  OrderBook book;
  assert(book.add({1, Side::Buy, 100, 0}).outcome == Outcome::InvalidQuantity);
  assert(book.add({2, Side::Sell, 101, -5}).outcome ==
         Outcome::InvalidQuantity);
  assert(book.bestBid() == std::nullopt);
  assert(book.bestAsk() == std::nullopt);

  // A rejected order doesn't use up its id.
  assert(book.add({1, Side::Buy, 100, 5}).outcome == Outcome::Accepted);
  assert(book.bestBid() == 100);
}

void test_negative_and_zero_prices() {
  OrderBook book;
  book.add({1, Side::Buy, -5, 1});
  book.add({2, Side::Buy, -2, 1});
  book.add({3, Side::Sell, 0, 1});
  assert(book.bestBid() == -2);
  assert(book.bestAsk() == 0);
}

int main() {
  test_empty_book();
  test_best_bid_is_highest();
  test_best_ask_is_lowest();
  test_add_accepted();
  test_duplicate_id();
  test_invalid_quantity();
  test_negative_and_zero_prices();
  std::cout << "All tests passed\n";
}
