#include <utility>
#include <vector>

namespace lowlat {

enum class Side { Buy, Sell };

struct Order {
  std::size_t id_;
  Side side_;
  std::size_t price_;
  std::size_t quantity_;
};

struct Trade {
  std::size_t buy_id_;
  std::size_t sell_id_;
  std::size_t price_;
  std::size_t quantity_;
};

class OrderBook {

public:
  std::vector<Trade> add(const Order &o) {
    auto id = o.id_;
    auto px = o.price_;
    auto qx = o.quantity_;
  }

  bool cancel(std::size_t id) {}
  bool modify(std::size_t id, std::size_t newPrice, std::size_t newQuantity) {}
  std::size_t bestBid() {}
  std::size_t bestAsk() {}
  std::size_t volumeAt(const Side &side, std::size_t price) {}
  std::size_t depth(const Side &side, std::size_t n_levels) {}
};

}; // namespace lowlat
