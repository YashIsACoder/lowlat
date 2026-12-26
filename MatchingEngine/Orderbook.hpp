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
    Quantity qty{};
    auto it = levels.find(price);
    if (it != levels.end()) {
      for (const auto &ord : it->second) {
        qty += ord.quantity;
      }
    }
    return qty;
  }

  template <typename Levels>
  std::vector<Level> topLevels(const Levels &levels,
                               std::size_t n_levels) const {
    std::vector<Level> out{};

    for (auto it = levels.begin(); it != levels.end() && out.size() < n_levels;
         ++it) {
      Quantity qty{};
      for (const auto &o : it->second)
        qty += o.quantity;
      out.push_back({it->first, qty});
    }

    return out;
  }

public:
  OrderBook() = default;

  OrderBook(const OrderBook &) = delete;
  OrderBook &operator=(const OrderBook &) = delete;

  OrderBook(OrderBook &&) = default;
  OrderBook &operator=(OrderBook &&) = default;

  AddResult add(const Order &o) {
    auto qx = o.quantity;
    auto id = o.id;

    if (qx <= 0)
      return {Outcome::InvalidQuantity, {}};
    if (index_.find(id) != index_.end())
      return {Outcome::DuplicateId, {}};

    auto px = o.price;
    std::vector<Trade> res{};
    if (o.side == Side::Buy) {
      while (qx > 0 && asks_.size() && px >= bestAsk()) {
        auto &level = asks_.begin()->second;
        Order &front = level.front();
        Quantity qty = std::min(qx, front.quantity);
        res.push_back({o.id, front.id, front.price, qty});

        qx -= qty;
        front.quantity -= qty;

        if (!front.quantity) {
          index_.erase(front.id);
          level.pop_front();
          if (level.empty()) {
            asks_.erase(asks_.begin());
          }
        }
      }
    } else {
      while (qx > 0 && bids_.size() && px <= bestBid()) {
        auto &level = bids_.begin()->second;
        Order &front = level.front();
        Quantity qty = std::min(qx, front.quantity);
        res.push_back({front.id, o.id, front.price, qty});

        qx -= qty;
        front.quantity -= qty;

        if (!front.quantity) {
          index_.erase(front.id);
          level.pop_front();
          if (level.empty()) {
            bids_.erase(bids_.begin());
          }
        }
      }
    }

    if (qx > 0) {
      Order rest = o;
      rest.quantity = qx;
      auto &level = (o.side == Side::Buy) ? bids_[px] : asks_[px];
      level.push_back(rest);
      index_[id] = std::prev(level.end());
    }

    return {Outcome::Accepted, res};
  }

  bool cancel(OrderId id) {
    auto it = index_.find(id);
    if (it == index_.end())
      return false;
    auto side = it->second->side;
    auto px = it->second->price;

    std::list<Order> &level = (side == Side::Buy) ? bids_[px] : asks_[px];

    level.erase(it->second);
    index_.erase(it);

    if (level.empty()) {
      if (side == Side::Buy) {
        bids_.erase(px);
      } else {
        asks_.erase(px);
      }
    }

    return true;
  }

  AddResult modify(OrderId id, Price newPrice, Quantity newQuantity) {
    if (index_.find(id) == index_.end())
      return {Outcome::UnknownId, {}};

    if (newQuantity <= 0)
      return {Outcome::InvalidQuantity, {}};

    Order &o = *index_.find(id)->second;
    auto oldPrice = o.price;
    auto oldQty = o.quantity;

    if (newPrice == oldPrice && newQuantity <= oldQty) {
      o.quantity = newQuantity;
      return {Outcome::Accepted, {}};
    }
    Order newOrder = {id, o.side, newPrice, newQuantity};
    cancel(id);
    return add(newOrder);
  }

  std::optional<Price> bestBid() const {
    if (bids_.size()) {
      return bids_.begin()->first;
    }
    return std::nullopt;
  }

  std::optional<Price> bestAsk() const {
    if (asks_.size()) {

      return asks_.begin()->first;
    }
    return std::nullopt;
  }

  Quantity volumeAt(Side side, Price price) const {
    return side == Side::Buy ? levelVolume(bids_, price)
                             : levelVolume(asks_, price);
  }

  std::vector<Level> depth(Side side, std::size_t n_levels) const {
    return (side == Side::Buy) ? topLevels(bids_, n_levels)
                               : topLevels(asks_, n_levels);
  }
};

} // namespace lowlat
