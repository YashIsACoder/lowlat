#include "Orderbook.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <vector>

using lowlat::Order;
using lowlat::OrderBook;
using lowlat::Outcome;
using lowlat::Side;
using lowlat::Trade;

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

void test_volume_at() {
  OrderBook book;
  book.add({1, Side::Buy, 100, 5});
  book.add({2, Side::Buy, 99, 4});
  book.add({3, Side::Buy, 100, 3});
  book.add({4, Side::Sell, 101, 7});
  assert(book.volumeAt(Side::Buy, 100) == 8);
  assert(book.volumeAt(Side::Buy, 99) == 4);
  assert(book.volumeAt(Side::Sell, 101) == 7);

  assert(book.volumeAt(Side::Buy, 98) == 0);   // no such level
  assert(book.volumeAt(Side::Sell, 100) == 0); // level is on the other side
  assert(book.bestBid() == 100); // looking up a price doesn't create it
}

void test_depth() {
  OrderBook book;
  assert(book.depth(Side::Buy, 5).empty());

  book.add({1, Side::Buy, 99, 4});
  book.add({2, Side::Buy, 100, 5});
  book.add({3, Side::Buy, 97, 6});
  book.add({4, Side::Buy, 100, 3});
  book.add({5, Side::Sell, 103, 2});
  book.add({6, Side::Sell, 101, 1});

  assert(book.depth(Side::Buy, 0).empty());

  auto bids = book.depth(Side::Buy, 2);
  assert(bids.size() == 2);
  assert(bids[0].price == 100 && bids[0].volume == 8);
  assert(bids[1].price == 99 && bids[1].volume == 4);

  // Asking for more levels than there are returns what's there.
  assert(book.depth(Side::Buy, 10).size() == 3);

  auto asks = book.depth(Side::Sell, 10);
  assert(asks.size() == 2);
  assert(asks[0].price == 101 && asks[0].volume == 1);
  assert(asks[1].price == 103 && asks[1].volume == 2);
}

void test_sell_side_volume_and_depth() {
  OrderBook book;
  assert(book.depth(Side::Sell, 5).empty());
  assert(book.volumeAt(Side::Sell, 101) == 0);

  book.add({1, Side::Sell, 101, 5});
  book.add({2, Side::Sell, 101, 3});
  book.add({3, Side::Sell, 102, 4});
  book.add({4, Side::Sell, 104, 6});
  assert(book.volumeAt(Side::Sell, 101) == 8);

  // Stops at n levels, lowest price first.
  auto asks = book.depth(Side::Sell, 2);
  assert(asks.size() == 2);
  assert(asks[0].price == 101 && asks[0].volume == 8);
  assert(asks[1].price == 102 && asks[1].volume == 4);

  // Both follow a partial fill, then a cancel that empties the level.
  book.add({5, Side::Buy, 101, 6});
  assert(book.volumeAt(Side::Sell, 101) == 2);
  assert(book.depth(Side::Sell, 1)[0].volume == 2);
  assert(book.cancel(2));
  assert(book.volumeAt(Side::Sell, 101) == 0);
  assert(book.depth(Side::Sell, 1)[0].price == 102);
}

void test_cancel_unknown_id() {
  OrderBook book;
  assert(!book.cancel(1)); // empty book

  book.add({1, Side::Buy, 100, 5});
  assert(!book.cancel(2));
  assert(book.volumeAt(Side::Buy, 100) == 5);

  // The failed cancel must not have made id 2 look taken.
  assert(book.add({2, Side::Buy, 100, 1}).outcome == Outcome::Accepted);
}

void test_cancel_from_middle_of_level() {
  OrderBook book;
  book.add({1, Side::Buy, 100, 5});
  book.add({2, Side::Buy, 100, 3});
  book.add({3, Side::Buy, 100, 2});
  assert(book.cancel(2));
  assert(book.volumeAt(Side::Buy, 100) == 7);
  assert(book.bestBid() == 100);

  assert(!book.cancel(2)); // already gone
  assert(book.volumeAt(Side::Buy, 100) == 7);
}

// The level has to go with its last order, or the best price is wrong.
void test_cancel_last_order_at_level() {
  OrderBook book;
  book.add({1, Side::Buy, 100, 5});
  book.add({2, Side::Buy, 99, 4});
  assert(book.cancel(1));
  assert(book.bestBid() == 99);
  assert(book.depth(Side::Buy, 10).size() == 1);
  assert(book.cancel(2));
  assert(book.bestBid() == std::nullopt);

  book.add({3, Side::Sell, 101, 5});
  book.add({4, Side::Sell, 102, 4});
  assert(book.cancel(3));
  assert(book.bestAsk() == 102);
  assert(book.cancel(4));
  assert(book.bestAsk() == std::nullopt);
}

void test_id_can_be_reused_after_cancel() {
  OrderBook book;
  book.add({1, Side::Buy, 100, 5});
  assert(book.cancel(1));
  assert(book.add({1, Side::Sell, 105, 2}).outcome == Outcome::Accepted);
  assert(book.bestBid() == std::nullopt);
  assert(book.volumeAt(Side::Sell, 105) == 2);
}

bool same(const Trade &t, const Trade &expected) {
  return t.buy_id == expected.buy_id && t.sell_id == expected.sell_id &&
         t.price == expected.price && t.quantity == expected.quantity;
}

void test_no_trade_when_prices_do_not_cross() {
  OrderBook book;
  book.add({1, Side::Sell, 101, 5});
  assert(book.add({2, Side::Buy, 100, 5}).trades.empty());
  assert(book.bestBid() == 100);
  assert(book.bestAsk() == 101);
}

void test_equal_prices_trade() {
  OrderBook book;
  book.add({1, Side::Sell, 100, 5});
  auto result = book.add({2, Side::Buy, 100, 5});
  assert(result.outcome == Outcome::Accepted);
  assert(result.trades.size() == 1);
  assert(same(result.trades[0], {2, 1, 100, 5}));

  // Both orders are gone, with no empty levels left behind.
  assert(book.bestBid() == std::nullopt);
  assert(book.bestAsk() == std::nullopt);
  assert(!book.cancel(1));
  assert(!book.cancel(2));
}

// The worked example: BUY 12 @ 100 fills two orders and rests 2.
void test_buy_fills_in_time_order_and_rests() {
  OrderBook book;
  book.add({1, Side::Sell, 101, 5});
  book.add({2, Side::Sell, 100, 5});
  book.add({3, Side::Sell, 100, 5});
  auto trades = book.add({4, Side::Buy, 100, 12}).trades;
  assert(trades.size() == 2);
  assert(same(trades[0], {4, 2, 100, 5}));
  assert(same(trades[1], {4, 3, 100, 5}));
  assert(book.volumeAt(Side::Buy, 100) == 2);
  assert(book.bestAsk() == 101);

  assert(book.cancel(4)); // the remainder can be cancelled
  assert(book.bestBid() == std::nullopt);
}

void test_sell_fills_in_time_order_and_rests() {
  OrderBook book;
  book.add({1, Side::Buy, 99, 5});
  book.add({2, Side::Buy, 100, 5});
  book.add({3, Side::Buy, 100, 5});
  auto trades = book.add({4, Side::Sell, 100, 12}).trades;
  assert(trades.size() == 2);
  assert(same(trades[0], {2, 4, 100, 5}));
  assert(same(trades[1], {3, 4, 100, 5}));
  assert(book.volumeAt(Side::Sell, 100) == 2);
  assert(book.bestBid() == 99);
}

void test_partly_filled_resting_order_keeps_its_place() {
  OrderBook book;
  book.add({1, Side::Sell, 100, 5});
  book.add({2, Side::Sell, 100, 5});
  book.add({3, Side::Buy, 100, 3});
  assert(book.volumeAt(Side::Sell, 100) == 7);
  assert(book.bestBid() == std::nullopt); // fully filled, so nothing rests

  auto trades = book.add({4, Side::Buy, 100, 3}).trades;
  assert(trades.size() == 2);
  assert(same(trades[0], {4, 1, 100, 2}));
  assert(same(trades[1], {4, 2, 100, 1}));
}

// Trades use the resting price, best price first, and stop at the limit.
void test_sweeps_several_levels() {
  OrderBook asks;
  asks.add({1, Side::Sell, 102, 5});
  asks.add({2, Side::Sell, 100, 5});
  asks.add({3, Side::Sell, 101, 5});
  auto trades = asks.add({4, Side::Buy, 101, 20}).trades;
  assert(trades.size() == 2);
  assert(same(trades[0], {4, 2, 100, 5}));
  assert(same(trades[1], {4, 3, 101, 5}));
  assert(asks.volumeAt(Side::Buy, 101) == 10);
  assert(asks.bestAsk() == 102);

  OrderBook bids;
  bids.add({1, Side::Buy, 98, 5});
  bids.add({2, Side::Buy, 100, 5});
  bids.add({3, Side::Buy, 99, 5});
  trades = bids.add({4, Side::Sell, 99, 20}).trades;
  assert(trades.size() == 2);
  assert(same(trades[0], {2, 4, 100, 5}));
  assert(same(trades[1], {3, 4, 99, 5}));
  assert(bids.volumeAt(Side::Sell, 99) == 10);
  assert(bids.bestBid() == 98);
}

void test_modify_unknown_id() {
  OrderBook book;
  assert(book.modify(1, 100, 5).outcome == Outcome::UnknownId);
  assert(book.bestBid() == std::nullopt);
  book.add({1, Side::Buy, 100, 5});
  book.cancel(1);
  assert(book.modify(1, 100, 5).outcome == Outcome::UnknownId);
}

// A rejected modify must leave the order exactly as it was.
void test_modify_invalid_quantity() {
  OrderBook book;
  book.add({1, Side::Buy, 100, 5});
  assert(book.modify(1, 100, 0).outcome == Outcome::InvalidQuantity);
  assert(book.modify(1, 100, -5).outcome == Outcome::InvalidQuantity);
  assert(book.modify(1, 99, 0).outcome == Outcome::InvalidQuantity);
  assert(book.volumeAt(Side::Buy, 100) == 5);
  assert(book.bestBid() == 100);
}

void test_modify_smaller_quantity_keeps_place() {
  OrderBook book;
  book.add({1, Side::Sell, 100, 5});
  book.add({2, Side::Sell, 100, 5});
  auto result = book.modify(1, 100, 2);
  assert(result.outcome == Outcome::Accepted);
  assert(result.trades.empty());
  assert(book.volumeAt(Side::Sell, 100) == 7);

  auto trades = book.add({3, Side::Buy, 100, 3}).trades;
  assert(trades.size() == 2);
  assert(same(trades[0], {3, 1, 100, 2})); // still first
  assert(same(trades[1], {3, 2, 100, 1}));
}

void test_modify_with_no_change_keeps_place() {
  OrderBook book;
  book.add({1, Side::Sell, 100, 5});
  book.add({2, Side::Sell, 100, 5});
  assert(book.modify(1, 100, 5).outcome == Outcome::Accepted);
  auto trades = book.add({3, Side::Buy, 100, 1}).trades;
  assert(trades.size() == 1 && same(trades[0], {3, 1, 100, 1}));
}

void test_modify_larger_quantity_loses_place() {
  OrderBook book;
  book.add({1, Side::Sell, 100, 5});
  book.add({2, Side::Sell, 100, 5});
  assert(book.modify(1, 100, 6).outcome == Outcome::Accepted);
  assert(book.volumeAt(Side::Sell, 100) == 11);
  auto trades = book.add({3, Side::Buy, 100, 6}).trades;
  assert(trades.size() == 2);
  assert(same(trades[0], {3, 2, 100, 5})); // 2 is now first
  assert(same(trades[1], {3, 1, 100, 1}));
}

void test_modify_price_both_ways() {
  OrderBook book;
  book.add({1, Side::Buy, 100, 5});
  assert(book.modify(1, 99, 5).outcome == Outcome::Accepted); // down
  assert(book.bestBid() == 99);
  assert(book.volumeAt(Side::Buy, 100) == 0);
  assert(book.depth(Side::Buy, 10).size() == 1); // old level is gone

  assert(book.modify(1, 101, 3).outcome == Outcome::Accepted); // up, smaller
  assert(book.bestBid() == 101);
  assert(book.volumeAt(Side::Buy, 101) == 3);

  assert(book.cancel(1)); // the index followed the order
  assert(book.bestBid() == std::nullopt);
}

// Moving to a price that already has orders joins the back of that queue.
void test_modify_price_joins_back_of_level() {
  OrderBook book;
  book.add({1, Side::Sell, 101, 5});
  book.add({2, Side::Sell, 100, 5});
  book.modify(1, 100, 5);
  auto trades = book.add({3, Side::Buy, 100, 6}).trades;
  assert(trades.size() == 2);
  assert(same(trades[0], {3, 2, 100, 5}));
  assert(same(trades[1], {3, 1, 100, 1}));
}

void test_modify_can_trade() {
  OrderBook book;
  book.add({1, Side::Buy, 99, 8});
  book.add({2, Side::Sell, 101, 5});
  auto result = book.modify(1, 101, 8);
  assert(result.outcome == Outcome::Accepted);
  assert(result.trades.size() == 1);
  assert(same(result.trades[0], {1, 2, 101, 5}));
  assert(book.volumeAt(Side::Buy, 101) == 3); // the rest stays in the book
  assert(book.bestAsk() == std::nullopt);

  result = book.add({3, Side::Sell, 105, 3});
  result = book.modify(3, 101, 3); // fills completely
  assert(result.trades.size() == 1);
  assert(same(result.trades[0], {1, 3, 101, 3}));
  assert(!book.cancel(1));
  assert(!book.cancel(3));
}

// After a partial fill, "smaller" means smaller than what is left.
void test_modify_after_partial_fill() {
  OrderBook book;
  book.add({1, Side::Sell, 100, 10});
  book.add({2, Side::Sell, 100, 5});
  book.add({3, Side::Buy, 100, 6}); // 4 left on id 1
  book.modify(1, 100, 5);           // bigger than 4, so it goes to the back
  auto trades = book.add({4, Side::Buy, 100, 1}).trades;
  assert(trades.size() == 1 && same(trades[0], {4, 2, 100, 1}));
}

// A slow but simple book: one vector in arrival order, searched every time.
struct SimpleBook {
  std::vector<Order> orders;

  std::vector<Trade> add(Order o) {
    std::vector<Trade> trades;
    while (o.quantity > 0) {
      auto best = orders.end();
      for (auto it = orders.begin(); it != orders.end(); ++it) {
        bool buying = o.side == Side::Buy;
        if (it->side == o.side ||
            (buying ? it->price > o.price : it->price < o.price))
          continue;
        // Strictly better only, so the earliest wins a tie.
        if (best == orders.end() ||
            (buying ? it->price < best->price : it->price > best->price))
          best = it;
      }
      if (best == orders.end())
        break;
      auto qty = std::min(o.quantity, best->quantity);
      if (o.side == Side::Buy)
        trades.push_back({o.id, best->id, best->price, qty});
      else
        trades.push_back({best->id, o.id, best->price, qty});
      o.quantity -= qty;
      best->quantity -= qty;
      if (best->quantity == 0)
        orders.erase(best);
    }
    if (o.quantity > 0)
      orders.push_back(o);
    return trades;
  }

  bool cancel(lowlat::OrderId id) {
    for (auto it = orders.begin(); it != orders.end(); ++it) {
      if (it->id == id) {
        orders.erase(it);
        return true;
      }
    }
    return false;
  }

  // Only called with an id that is resting and a quantity above 0.
  std::vector<Trade> modify(lowlat::OrderId id, lowlat::Price price,
                            lowlat::Quantity quantity) {
    auto it = std::find_if(orders.begin(), orders.end(),
                           [&](const Order &o) { return o.id == id; });
    if (it->price == price && quantity <= it->quantity) {
      it->quantity = quantity;
      return {};
    }
    Order moved{id, it->side, price, quantity};
    orders.erase(it);
    return add(moved);
  }

  bool has(lowlat::OrderId id) const {
    return std::any_of(orders.begin(), orders.end(),
                       [&](const Order &o) { return o.id == id; });
  }

  std::map<lowlat::Price, lowlat::Quantity> levels(Side side) const {
    std::map<lowlat::Price, lowlat::Quantity> out;
    for (const auto &o : orders)
      if (o.side == side)
        out[o.price] += o.quantity;
    return out;
  }
};

void test_random_against_simple_version() {
  OrderBook book;
  SimpleBook simple;
  std::mt19937 rng(1); // fixed seed, so a failure can be repeated

  for (int i = 1; i <= 20000; ++i) {
    auto action = rng() % 4;
    lowlat::OrderId id = static_cast<int>(rng() % 100) + i - 100;
    if (action == 0) {
      assert(book.cancel(id) == simple.cancel(id));
    } else if (action == 1) {
      lowlat::Price price = static_cast<int>(rng() % 10) + 95;
      lowlat::Quantity quantity = static_cast<int>(rng() % 21); // 0 is invalid
      auto got = book.modify(id, price, quantity);
      if (!simple.has(id)) {
        assert(got.outcome == Outcome::UnknownId);
      } else if (quantity == 0) {
        assert(got.outcome == Outcome::InvalidQuantity);
      } else {
        assert(got.outcome == Outcome::Accepted);
        auto want = simple.modify(id, price, quantity);
        assert(got.trades.size() == want.size());
        for (std::size_t t = 0; t < want.size(); ++t)
          assert(same(got.trades[t], want[t]));
      }
    } else {
      Order o{i, rng() % 2 ? Side::Buy : Side::Sell,
              static_cast<int>(rng() % 10) + 95,
              static_cast<int>(rng() % 20) + 1};
      auto got = book.add(o).trades;
      auto want = simple.add(o);
      assert(got.size() == want.size());
      for (std::size_t t = 0; t < got.size(); ++t)
        assert(same(got[t], want[t]));
    }

    auto bids = simple.levels(Side::Buy);
    auto got_bids = book.depth(Side::Buy, 100);
    assert(got_bids.size() == bids.size());
    auto bid = bids.rbegin();
    for (const auto &level : got_bids) {
      assert(level.price == bid->first && level.volume == bid->second);
      ++bid;
    }

    auto asks = simple.levels(Side::Sell);
    auto got_asks = book.depth(Side::Sell, 100);
    assert(got_asks.size() == asks.size());
    auto ask = asks.begin();
    for (const auto &level : got_asks) {
      assert(level.price == ask->first && level.volume == ask->second);
      ++ask;
    }
  }
}

void test_move() {
  OrderBook a;
  a.add({1, Side::Buy, 100, 10});
  OrderBook b = std::move(a);
  assert(b.bestBid() == 100);
  assert(b.volumeAt(Side::Buy, 100) == 10);
  OrderBook c;
  c.add({2, Side::Buy, 90, 19});
  assert(c.volumeAt(Side::Buy, 90) == 19);
  assert(c.bestBid() == 90);
  c = std::move(b);
  assert(c.bestBid() == 100);
  assert(c.volumeAt(Side::Buy, 100) == 10);
  assert(c.volumeAt(Side::Buy, 90) == 0);
  assert(c.cancel(1));
  assert(!c.cancel(2));
}

int main() {
  test_empty_book();
  test_best_bid_is_highest();
  test_best_ask_is_lowest();
  test_add_accepted();
  test_duplicate_id();
  test_invalid_quantity();
  test_negative_and_zero_prices();
  test_volume_at();
  test_depth();
  test_sell_side_volume_and_depth();
  test_cancel_unknown_id();
  test_cancel_from_middle_of_level();
  test_cancel_last_order_at_level();
  test_id_can_be_reused_after_cancel();
  test_no_trade_when_prices_do_not_cross();
  test_equal_prices_trade();
  test_buy_fills_in_time_order_and_rests();
  test_sell_fills_in_time_order_and_rests();
  test_partly_filled_resting_order_keeps_its_place();
  test_sweeps_several_levels();
  test_modify_unknown_id();
  test_modify_invalid_quantity();
  test_modify_smaller_quantity_keeps_place();
  test_modify_with_no_change_keeps_place();
  test_modify_larger_quantity_loses_place();
  test_modify_price_both_ways();
  test_modify_price_joins_back_of_level();
  test_modify_can_trade();
  test_modify_after_partial_fill();
  test_random_against_simple_version();
  test_move();
  std::cout << "All tests passed\n";
}
