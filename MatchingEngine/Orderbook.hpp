#include <utility>
#include <vector>

namespace lowlat {

enum class Side { Buy, Sell };

struct Order {
  std::size_t id;
  std::size_t price;
  std::size_t quantity;
};

struct Trade {
  std::size_t buy_id;
  std::size_t sell_id;
  std::size_t price;
  std::size_t quantity;
};

class OrderBook {

public:
  std::vector<Trade> add() {}
  void cancel(std::size_t id) {}
};

}; // namespace lowlat
