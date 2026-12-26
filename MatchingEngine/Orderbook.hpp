#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

namespace lowlat {

using Price = std::int64_t;
using OrderId = std::int64_t;
using Quantity = std::int64_t;

enum class Side { Buy, Sell };

enum class Outcome { Accepted, DuplicateId, InvalidQuantity, UnknownId };

struct Order {
  OrderId id;
  Side side;
  Price price;
  Quantity quantity;
};

struct Trade {
  OrderId buy_id;
  OrderId sell_id;
  Price price;
  Quantity quantity;
};

struct AddResult {
  Outcome outcome;
  std::vector<Trade> trades;
};

struct Level {
  Price price;
  Quantity volume;
};

class OrderBook {
  std::map<Price, std::list<Order>, std::greater<Price>> bids_;
  std::map<Price, std::list<Order>> asks_;
  std::unordered_map<OrderId, std::list<Order>::iterator> index_;

  template <typename Levels>
  Quantity levelVolume(const Levels &levels, Price price) const {
    Quantity volume{};
    auto it = levels.find(price);
    if (it != levels.end()) {
      for (const auto &order : it->second) {
        volume += order.quantity;
      }
    }
    return volume;
  }

  template <typename Levels>
  std::vector<Level> topLevels(const Levels &levels,
                               std::size_t n_levels) const {
    std::vector<Level> out{};

    for (auto it = levels.begin(); it != levels.end() && out.size() < n_levels;
         ++it) {
      Quantity volume{};
      for (const auto &order : it->second) {
        volume += order.quantity;
      }
      out.push_back({it->first, volume});
    }

    return out;
  }

  // Trades the incoming order against the other side's levels, best price
  // first. Takes what it fills off `remaining`.
  template <typename Levels>
  std::vector<Trade> matchAgainst(Levels &levels, Quantity &remaining,
                                  const Order &order) {
    std::vector<Trade> trades{};
    auto comp = levels.key_comp();
    while (remaining > 0 && !levels.empty() &&
           !comp(order.price, levels.begin()->first)) {
      auto &level = levels.begin()->second;
      Order &front = level.front();
      Quantity fill = std::min(remaining, front.quantity);

      auto buy_id = order.side == Side::Buy ? order.id : front.id;
      auto sell_id = order.side == Side::Buy ? front.id : order.id;
      trades.push_back({buy_id, sell_id, front.price, fill});

      remaining -= fill;
      front.quantity -= fill;

      if (front.quantity == 0) {
        index_.erase(front.id);
        level.pop_front();
        if (level.empty()) {
          levels.erase(levels.begin());
        }
      }
    }

    return trades;
  }

public:
  OrderBook() = default;

  OrderBook(const OrderBook &) = delete;
  OrderBook &operator=(const OrderBook &) = delete;

  OrderBook(OrderBook &&) = default;
  OrderBook &operator=(OrderBook &&) = default;

  AddResult add(const Order &order) {
    auto remaining = order.quantity;

    if (remaining <= 0)
      return {Outcome::InvalidQuantity, {}};
    if (index_.find(order.id) != index_.end())
      return {Outcome::DuplicateId, {}};

    std::vector<Trade> trades = order.side == Side::Buy
                                    ? matchAgainst(asks_, remaining, order)
                                    : matchAgainst(bids_, remaining, order);

    if (remaining > 0) {
      Order rest = order;
      rest.quantity = remaining;
      auto &level =
          order.side == Side::Buy ? bids_[order.price] : asks_[order.price];
      level.push_back(rest);
      index_[order.id] = std::prev(level.end());
    }

    return {Outcome::Accepted, trades};
  }

  bool cancel(OrderId id) {
    auto it = index_.find(id);
    if (it == index_.end())
      return false;
    auto side = it->second->side;
    auto price = it->second->price;

    auto &level = side == Side::Buy ? bids_[price] : asks_[price];

    level.erase(it->second);
    index_.erase(it);

    if (level.empty()) {
      if (side == Side::Buy) {
        bids_.erase(price);
      } else {
        asks_.erase(price);
      }
    }

    return true;
  }

  AddResult modify(OrderId id, Price new_price, Quantity new_quantity) {
    auto it = index_.find(id);
    if (it == index_.end())
      return {Outcome::UnknownId, {}};

    if (new_quantity <= 0)
      return {Outcome::InvalidQuantity, {}};

    Order &order = *it->second;

    if (new_price == order.price && new_quantity <= order.quantity) {
      order.quantity = new_quantity;
      return {Outcome::Accepted, {}};
    }
    Order new_order = {id, order.side, new_price, new_quantity};
    cancel(id);
    return add(new_order);
  }

  std::optional<Price> bestBid() const {
    if (!bids_.empty()) {
      return bids_.begin()->first;
    }
    return std::nullopt;
  }

  std::optional<Price> bestAsk() const {
    if (!asks_.empty()) {
      return asks_.begin()->first;
    }
    return std::nullopt;
  }

  Quantity volumeAt(Side side, Price price) const {
    return side == Side::Buy ? levelVolume(bids_, price)
                             : levelVolume(asks_, price);
  }

  std::vector<Level> depth(Side side, std::size_t n_levels) const {
    return side == Side::Buy ? topLevels(bids_, n_levels)
                             : topLevels(asks_, n_levels);
  }
};

} // namespace lowlat
