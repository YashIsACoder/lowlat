
#include <list>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace lowlat {

template <typename K, typename V> class LRUCache {
  using Node = std::pair<K, V>;
  using It = typename std::list<Node>::iterator;

  std::size_t capacity_;
  std::list<std::pair<K, V>> cache_;
  std::unordered_map<K, It> mp_;

public:
  LRUCache(std::size_t capacity) : capacity_(capacity), mp_(capacity) {
    if (!capacity_)
      throw std::invalid_argument("Can't build a 0 size LRU Cache");
  }

  std::optional<V> get(const K &key) {
    auto it = mp_.find(key);
    if (it != mp_.end()) {
      cache_.splice(cache_.begin(), cache_, it->second);
      return it->second->second;
    } else {
      return std::nullopt;
    }
  }

  void put(const K &key, const V &value) {
    auto it = mp_.find(key);
    if (it != mp_.end()) {
      it->second->second = value;
      cache_.splice(cache_.begin(), cache_, it->second);
    } else {
      if (mp_.size() == capacity_) {
        mp_.erase(cache_.back().first);
        cache_.pop_back();
      }
      cache_.push_front({key, value});
      mp_[key] = cache_.begin();
    }
  }
};

}; // namespace lowlat
