#ifndef ARC_CACHE_EXTENSION_HPP
#define ARC_CACHE_EXTENSION_HPP

#include "arc_cache.hpp"
#include <iostream>

template <typename K, typename V>
class ARCCacheExtension : public ARCCache<K, V> {
public:
  explicit ARCCacheExtension(std::size_t capacity) : ARCCache<K, V>(capacity) {}

  void Display() const {
    std::cout << "=== ARC Cache Status ===" << std::endl;
    std::cout << "Capacity: " << this->capacity_ << std::endl;
    std::cout << "Size: " << this->size() << std::endl;
    std::cout << "Target p: " << this->p_ << std::endl;
    std::cout << std::endl;

    // T1: seen once
    std::cout << "[T1] (size: " << this->t1_.size() << ") ";
    for (const auto& pair : this->t1_) {
      std::cout << "(" << pair.first << ":" << pair.second << ") ";
    }
    std::cout << std::endl;

    // T2: seen 2+ times
    std::cout << "[T2] (size: " << this->t2_.size() << ") ";
    for (const auto& pair : this->t2_) {
      std::cout << "(" << pair.first << ":" << pair.second << ") ";
    }
    std::cout << std::endl;

    // B1: ghost from T1
    std::cout << "[B1] (size: " << this->b1_.size() << ") ";
    for (const auto& key : this->b1_) {
      std::cout << key << " ";
    }
    std::cout << std::endl;

    // B2: ghost from T2
    std::cout << "[B2] (size: " << this->b2_.size() << ") ";
    for (const auto& key : this->b2_) {
      std::cout << key << " ";
    }
    std::cout << std::endl;

    std::cout << "========================" << std::endl;
  }
};

#endif
