# ARC (Adaptive Replacement Cache)

A C++17 header-only implementation of the Adaptive Replacement Cache algorithm.

## Overview

ARC is a cache replacement algorithm developed by IBM that combines the benefits of both LRU (Least Recently Used) and LFU (Least Frequently Used) policies. It dynamically adjusts between recency and frequency based on workload patterns.

## Architecture

```
                  +-------------------------------------------+
                  |          Actual Cache (c entries)         |
                  +-------------------+-----------------------+
                  |        T1         |          T2           |
                  |   (seen once)     |    (seen 2+ times)    |
                  |    target: p      |     target: c - p     |
                  +---------+---------+-----------+-----------+
                            |                     |
      +---------------------+---------------------+---------------------+
      |         B1          |                     |         B2          |
      |  (evicted from T1)  |    Ghost History    |  (evicted from T2)  |
      +---------------------+---------------------+---------------------+
```

### Four Lists

| List | Description |
|------|-------------|
| **T1** | Pages accessed exactly once recently (recency-focused) |
| **T2** | Pages accessed two or more times recently (frequency-focused) |
| **B1** | Ghost entries of pages evicted from T1 (keys only) |
| **B2** | Ghost entries of pages evicted from T2 (keys only) |

## Features

- Header-only library
- Template-based for any key-value types
- O(1) lookup, insertion, and deletion
- Self-tuning parameter `p` for adaptive behavior
- Ghost lists for learning access patterns

## Requirements

- C++17 or later
- CMake 3.10+

## Building

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

## Usage

```cpp
#include "arc_cache/include/arc_cache.hpp"

// Create cache with capacity 100
ARCCache<int, std::string> cache(100);

// Insert
cache.put(1, "value1");

// Retrieve
auto val = cache.get(1);
if (val) {
    std::cout << *val << std::endl;
}
```

### Extended Version with Display

```cpp
#include "arc_cache/include/arc_cache_extension.hpp"

ARCCacheExtension<int, std::string> cache(100);
cache.put(1, "value1");
cache.Display();  // Print cache status
```

## API Reference

### ARCCache<K, V>

| Method | Description |
|--------|-------------|
| `ARCCache(size_t capacity)` | Constructor with cache capacity |
| `std::optional<V> get(const K& key)` | Retrieve value (promotes T1 to T2 on hit) |
| `void put(const K& key, const V& value)` | Insert or update key-value pair |
| `size_t size() const` | Current number of cached entries |
| `bool empty() const` | Check if cache is empty |

### ARCCacheExtension<K, V>

Inherits from `ARCCache<K, V>` with additional:

| Method | Description |
|--------|-------------|
| `void Display() const` | Print current cache status (T1, T2, B1, B2) |

## Algorithm Details

1. **Cache Hit in T1**: Move to T2 (MRU position)
2. **Cache Hit in T2**: Move to MRU position in T2
3. **Ghost Hit in B1**: Increase `p`, insert to T2
4. **Ghost Hit in B2**: Decrease `p`, insert to T2
5. **Cache Miss**: Insert to T1, evict based on `p`

## License

MIT License
