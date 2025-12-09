#ifndef ARC_CACHE_HPP
#define ARC_CACHE_HPP

/*
 * Adaptive Replacement Cache (ARC)
 *
 *                      ┌─────────────────────────────────────────┐
 *                      │          Actual Cache (c entries)       │
 *                      ├───────────────────┬─────────────────────┤
 *                      │        T1         │         T2          │
 *                      │  (seen once)      │   (seen 2+ times)   │
 *                      │   target: p       │    target: c - p    │
 *                      └─────────┬─────────┴──────────┬──────────┘
 *                                │                    │
 *          ┌─────────────────────┼────────────────────┼─────────────────────┐
 *          │                     │   Ghost History    │                     │
 *          │         B1          │                    │         B2          │
 *          │   (evicted from T1) │                    │  (evicted from T2)  │
 *          └─────────────────────┴────────────────────┴─────────────────────┘
 *
 * Four lists:
 *   - T1: Pages accessed exactly once recently (recency-focused)
 *   - T2: Pages accessed two or more times recently (frequency-focused)
 *   - B1: Ghost entries of pages evicted from T1 (keys only)
 *   - B2: Ghost entries of pages evicted from T2 (keys only)
 */

#include <list>
#include <unordered_map>
#include <optional>
#include <cstddef>
#include <algorithm>

template <typename K, typename V>
class ARCCache {
protected:
  using Pair = std::pair<K, V>;
  using List = std::list<Pair>;
  using ListIter = typename List::iterator;

  using GhostList = std::list<K>;
  using GhostIter = typename GhostList::iterator;

  enum class Location { T1, T2, B1, B2 };

  struct Entry {

    Location location;
    ListIter data_iter;   // T1, T2
    GhostIter ghost_iter; // B1, B2
  };

  using Map = std::unordered_map<K, Entry>;

  std::size_t capacity_;
  std::size_t p_;

  List t1_;
  List t2_;
  GhostList b1_;
  GhostList b2_;

  Map map_;

public:
  explicit ARCCache(std::size_t capacicty) : capacity_(capacicty), p_(0) { }
  ARCCache(const ARCCache&) = delete;
  ARCCache& operator=(const ARCCache&) = delete;

  std::optional<V> get(const K& key) {

    if (this->map_.find(key) == this->map_.end()) {

      return std::nullopt;
    }

    struct Entry& entry = this->map_[key];

    // hit in T1 -> promote to T2
    if (entry.location == Location::T1) {

      V value = entry.data_iter->second;
      this->t1_.erase(entry.data_iter);
      this->t2_.push_front({key, value});
      this->map_[key] = {Location::T2, this->t2_.begin(), {}};
      return value;
    }

    // hit in T2 -> mode to MRU
    if (entry.location == Location::T2) {

      this->t2_.splice(this->t2_.begin(), this->t2_, entry.data_iter);
      return entry.data_iter->second;
    }

    return std::nullopt;
  }

  void put (const K& key, const V& value) {

    if (this->capacity_ == 0) return;

    // key exists in cache
    if (this->map_.find(key) != this->map_.end()) {

      struct Entry& entry = this->map_[key];
      switch (entry.location) {
      case Location::T1: // hit in T1 -> promote to T2
        this->t1_.erase(entry.data_iter);
        this->t2_.push_front({key, value});
        this->map_[key] = {Location::T2, this->t2_.begin(), {}};
        return;
      
      case Location::T2: // hit in T2 -> update value, move to MRU
        entry.data_iter->second = value;
        this->t2_.splice(this->t2_.begin(), this->t2_, entry.data_iter);
        return;

      case Location::B1: { // ghost hit in B1 -> adapt p, insert to T2
        std::size_t delta = std::max(1LLU, this->b2_.size() / this->b1_.size());
        this->p_ = std::min(this->capacity_, this->p_ + delta);
        this->replace(key, this->map_, this->t1_, this->t2_, this->b1_, this->b2_, this->p_);

        this->b1_.erase(entry.ghost_iter);
        this->t2_.push_front({key, value});
        this->map_[key] = {Location::T2, this->t2_.begin(), {}};
        return;
      }

      case Location::B2: { // ghost hit in B2 -> adapt p, insert to T2
        std::size_t delta = std::max(1LLU, this->b1_.size() / this->b2_.size());
        this->p_ = (delta > this->p_) ? 0 : this->p_ - delta;
        this->replace(key, this->map_, this->t1_, this->t2_, this->b1_, this->b2_, this->p_);

        this->b2_.erase(entry.ghost_iter);
        this->t2_.push_front({key, value});
        this->map_[key] = {Location::T2, this->t2_.begin(), {}};
        return;
      }
      }
    }

    // new key
    std::size_t L1_size = this->t1_.size() + this->b1_.size();

    // L1 is full
    if (L1_size == this->capacity_) {
      if (this->t1_.size() < this->capacity_) {
        // remove LRU from B1
        K victim = this->b1_.back();
        this->b1_.pop_back();
        this->map_.erase(victim);
        this->replace(key, this->map_, this->t1_, this->t2_, this->b1_, this->b2_, this->p_);
      }
      else {
        // T1 is full, remove LRU from T1 (no ghost)
        K victim = this->t1_.back().first;
        this->t1_.pop_back();
        this->map_.erase(victim);
      }
    }
    // L1 not full, but total may exceed
    else {

      std::size_t total = L1_size + this->t2_.size() + this->b2_.size();
      if (total >= this->capacity_) {
        if (total == 2 * this->capacity_) {
          // remove LRU from B2
          K victim = this->b2_.back();
          this->b2_.pop_back();
          this->map_.erase(victim);
        }
        this->replace(key, this->map_, this->t1_, this->t2_, this->b1_, this->b2_, this->p_);
      }
    }

    // insert new key to T1
    this->t1_.push_front({key, value});
    this->map_[key] = {Location::T1, this->t1_.begin(), {}};
    return;
  }

  std::size_t size() const {

    return this->t1_.size() + this->t2_.size();
  }

  bool empty() const {

    return this->size() == 0;
  }

private:
  void replace(const K& key, Map& hash, List& t1, List& t2, GhostList& b1, GhostList& b2, std::size_t p) {

    if (t1.empty()) {

      this->evict(hash, t2, b2, Location::B2);
      return;
    }

    bool t1_too_big = t1.size() > p;
    bool key_in_b2 = hash.find(key) != hash.end() && hash[key].location == Location::B2;
    bool t1_at_boundary = t1.size() == p && key_in_b2;

    if (t1_too_big || t1_at_boundary) evict(hash, t1, b1, Location::B1);
    else evict(hash, t2, b2, Location::B2);
    return;
  }

  void evict(Map& hash, List& from, GhostList& to, Location ghost_location) {

    K victim_key = from.back().first;
    from.pop_back();
    to.push_front(victim_key);
    hash[victim_key] = {ghost_location, {}, to.begin()};
    return;
  }
};

#endif