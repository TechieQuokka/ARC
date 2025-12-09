#include <iostream>
#include <string>
#include "arc_cache/include/arc_cache_extension.hpp"

int main() {
    std::cout << "=== ARC Cache Demo ===" << std::endl << std::endl;

    // Create cache with capacity 4
    ARCCacheExtension<int, std::string> cache(4);

    // 1. Basic insertion
    std::cout << "[Step 1] Insert keys 1, 2, 3, 4" << std::endl;
    cache.put(1, "one");
    cache.put(2, "two");
    cache.put(3, "three");
    cache.put(4, "four");
    cache.Display();
    std::cout << std::endl;

    // 2. Access key 2 again -> promotes from T1 to T2
    std::cout << "[Step 2] Access key 2 -> promotes T1 to T2" << std::endl;
    auto val = cache.get(2);
    if (val) std::cout << "get(2) = " << *val << std::endl;
    cache.Display();
    std::cout << std::endl;

    // 3. Access key 1 again -> promotes from T1 to T2
    std::cout << "[Step 3] Access key 1 -> promotes T1 to T2" << std::endl;
    val = cache.get(1);
    if (val) std::cout << "get(1) = " << *val << std::endl;
    cache.Display();
    std::cout << std::endl;

    // 4. Insert new key 5 -> eviction occurs
    std::cout << "[Step 4] Insert key 5 -> eviction occurs" << std::endl;
    cache.put(5, "five");
    cache.Display();
    std::cout << std::endl;

    // 5. Insert new key 6
    std::cout << "[Step 5] Insert key 6" << std::endl;
    cache.put(6, "six");
    cache.Display();
    std::cout << std::endl;

    // 6. Ghost hit test - re-insert key from B1
    std::cout << "[Step 6] Re-insert evicted key (ghost hit test)" << std::endl;
    cache.put(3, "three-again");
    cache.Display();
    std::cout << std::endl;

    // 7. Access non-existent key
    std::cout << "[Step 7] Access non-existent key 99" << std::endl;
    val = cache.get(99);
    if (val) std::cout << "get(99) = " << *val << std::endl;
    else std::cout << "get(99) = nullopt (cache miss)" << std::endl;
    std::cout << std::endl;

    std::cout << "=== Demo Complete ===" << std::endl;
    return 0;
}
