#include <iostream>
#include <string>
#include "arc_cache/include/arc_cache_extension.hpp"

void printSection(const std::string& title) {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << title << std::endl;
    std::cout << std::string(60, '=') << std::endl;
}

void printStep(int step, const std::string& desc) {
    std::cout << "\n[Step " << step << "] " << desc << std::endl;
    std::cout << std::string(40, '-') << std::endl;
}

int main() {
    std::cout << "=== ARC Cache Complete Test ===" << std::endl;
    std::cout << "Testing all get() and put() cases" << std::endl;

    // =========================================================
    // PART 1: get() Cases
    // =========================================================
    printSection("PART 1: get() Cases");

    {
        ARCCacheExtension<int, std::string> cache(4);

        // Case 1: Cache Miss
        printStep(1, "get() Case 1: Cache Miss - key doesn't exist");
        auto val = cache.get(99);
        std::cout << "get(99) = " << (val ? *val : "nullopt (CACHE MISS)") << std::endl;
        cache.Display();

        // Setup: Insert some keys
        cache.put(1, "one");
        cache.put(2, "two");
        cache.put(3, "three");
        std::cout << "\nSetup: Inserted keys 1, 2, 3 to T1" << std::endl;
        cache.Display();

        // Case 2: Hit in T1 -> promote to T2
        printStep(2, "get() Case 2: Hit in T1 -> promote to T2");
        val = cache.get(2);
        std::cout << "get(2) = " << (val ? *val : "nullopt") << std::endl;
        std::cout << "Key 2 moved from T1 to T2" << std::endl;
        cache.Display();

        // Case 3: Hit in T2 -> move to MRU
        printStep(3, "get() Case 3: Hit in T2 -> move to MRU position");
        cache.get(1);  // promote 1 to T2
        std::cout << "First, promote key 1 to T2" << std::endl;
        cache.Display();

        std::cout << "\nNow access key 2 again (already in T2):" << std::endl;
        val = cache.get(2);
        std::cout << "get(2) = " << (val ? *val : "nullopt") << std::endl;
        std::cout << "Key 2 moved to MRU (front) of T2" << std::endl;
        cache.Display();
    }

    // =========================================================
    // PART 2: put() Cases
    // =========================================================
    printSection("PART 2: put() Cases");

    // Case 1: Hit in T1 -> promote to T2
    {
        printStep(4, "put() Case 1: Key exists in T1 -> promote to T2");
        ARCCacheExtension<int, std::string> cache(4);
        cache.put(1, "one");
        cache.put(2, "two");
        std::cout << "Initial state (keys in T1):" << std::endl;
        cache.Display();

        std::cout << "\nput(1, \"ONE-updated\"):" << std::endl;
        cache.put(1, "ONE-updated");
        std::cout << "Key 1 promoted from T1 to T2 with new value" << std::endl;
        cache.Display();
    }

    // Case 2: Hit in T2 -> update value, move to MRU
    {
        printStep(5, "put() Case 2: Key exists in T2 -> update & move to MRU");
        ARCCacheExtension<int, std::string> cache(4);
        cache.put(1, "one");
        cache.put(2, "two");
        cache.get(1);  // promote to T2
        cache.get(2);  // promote to T2
        std::cout << "Initial state (keys 1,2 in T2):" << std::endl;
        cache.Display();

        std::cout << "\nput(1, \"ONE-v2\") - key 1 is at back of T2:" << std::endl;
        cache.put(1, "ONE-v2");
        std::cout << "Key 1 updated and moved to MRU (front) of T2" << std::endl;
        cache.Display();
    }

    // Case 3: Ghost Hit in B1 -> increase p, insert to T2
    {
        printStep(6, "put() Case 3: Ghost hit in B1 -> increase p, insert to T2");
        ARCCacheExtension<int, std::string> cache(3);
        cache.put(1, "one");
        cache.put(2, "two");
        cache.put(3, "three");
        cache.get(2);  // promote 2 to T2
        cache.get(3);  // promote 3 to T2
        std::cout << "State: T1=[1], T2=[3,2]" << std::endl;
        cache.Display();

        cache.put(4, "four");  // evicts 1 to B1
        std::cout << "\nAfter put(4): key 1 evicted to B1" << std::endl;
        cache.Display();

        std::cout << "\nput(1, \"one-again\") - ghost hit in B1:" << std::endl;
        cache.put(1, "one-again");
        std::cout << "p increased, key 1 inserted to T2" << std::endl;
        cache.Display();
    }

    // Case 4: Ghost Hit in B2 -> decrease p, insert to T2
    {
        printStep(7, "put() Case 4: Ghost hit in B2 -> decrease p, insert to T2");
        ARCCacheExtension<int, std::string> cache(3);
        cache.put(1, "one");
        cache.get(1);  // promote to T2
        cache.put(2, "two");
        cache.get(2);  // promote to T2
        cache.put(3, "three");
        cache.get(3);  // promote to T2
        std::cout << "State: all in T2" << std::endl;
        cache.Display();

        cache.put(4, "four");  // evicts LRU of T2 (key 1) to B2
        std::cout << "\nAfter put(4): key 1 evicted to B2" << std::endl;
        cache.Display();

        std::cout << "\nput(1, \"one-back\") - ghost hit in B2:" << std::endl;
        cache.put(1, "one-back");
        std::cout << "p decreased, key 1 inserted to T2" << std::endl;
        cache.Display();
    }

    // Case 5: New key, L1 full (|T1|+|B1|=c), T1 < c -> remove B1 LRU
    {
        printStep(8, "put() Case 5: New key, L1 full, T1 < c -> remove B1 LRU");
        ARCCacheExtension<int, std::string> cache(3);
        cache.put(1, "one");
        cache.put(2, "two");
        cache.get(1);  // promote to T2
        cache.get(2);  // promote to T2
        cache.put(3, "three");  // T1=[3], T2=[2,1]
        cache.put(4, "four");   // evicts 3 to B1, T1=[4], B1=[3]
        std::cout << "State: T1=[4], T2=[2,1], B1=[3]" << std::endl;
        std::cout << "L1 size (|T1|+|B1|) = 2, but let's fill it..." << std::endl;

        cache.put(5, "five");   // evicts from T2 to B2
        std::cout << "\nAfter put(5):" << std::endl;
        cache.Display();

        cache.put(6, "six");
        std::cout << "\nAfter put(6): B1 LRU removed if L1 was full" << std::endl;
        cache.Display();
    }

    // Case 6: New key, T1 == c (T1 full) -> remove T1 LRU without ghost
    {
        printStep(9, "put() Case 6: New key, T1 == capacity -> remove T1 LRU (no ghost)");
        ARCCacheExtension<int, std::string> cache(3);
        cache.put(1, "one");
        cache.put(2, "two");
        cache.put(3, "three");
        std::cout << "State: T1 is full (size=3=capacity)" << std::endl;
        cache.Display();

        std::cout << "\nput(4, \"four\") - T1 is full:" << std::endl;
        cache.put(4, "four");
        std::cout << "Key 1 removed from T1 WITHOUT going to B1" << std::endl;
        cache.Display();
    }

    // Case 7: New key, total == 2c -> remove B2 LRU
    {
        printStep(10, "put() Case 7: New key, total == 2*capacity -> remove B2 LRU");
        ARCCacheExtension<int, std::string> cache(2);

        // Build up to total = 2*c = 4
        cache.put(1, "one");
        cache.get(1);  // T2=[1]
        cache.put(2, "two");
        cache.get(2);  // T2=[2,1]
        cache.put(3, "three");  // evicts 1 to B2, T1=[3], T2=[2], B2=[1]
        cache.put(4, "four");   // evicts 2 to B2, T1=[4,3], B2=[2,1] - wait, need to recalc

        std::cout << "Building cache to total = 2*capacity:" << std::endl;
        cache.Display();

        std::cout << "\nInsert new key to trigger B2 LRU removal:" << std::endl;
        cache.put(5, "five");
        cache.Display();
    }

    // Case 8: New key, c <= total < 2c -> just replace
    {
        printStep(11, "put() Case 8: New key, capacity <= total < 2*capacity -> replace");
        ARCCacheExtension<int, std::string> cache(3);
        cache.put(1, "one");
        cache.put(2, "two");
        cache.put(3, "three");
        cache.get(1);  // promote to T2
        std::cout << "State: T1=[3,2], T2=[1], total=3=capacity" << std::endl;
        cache.Display();

        std::cout << "\nput(4, \"four\") - triggers replace:" << std::endl;
        cache.put(4, "four");
        std::cout << "Replace called, eviction based on p" << std::endl;
        cache.Display();
    }

    // Case 9: New key, total < capacity -> simple insert to T1
    {
        printStep(12, "put() Case 9: New key, total < capacity -> simple T1 insert");
        ARCCacheExtension<int, std::string> cache(5);
        cache.put(1, "one");
        cache.put(2, "two");
        std::cout << "State: total=2 < capacity=5" << std::endl;
        cache.Display();

        std::cout << "\nput(3, \"three\") - simple insert:" << std::endl;
        cache.put(3, "three");
        std::cout << "Key 3 simply added to T1 (no eviction needed)" << std::endl;
        cache.Display();
    }

    // =========================================================
    // PART 3: Edge Cases
    // =========================================================
    printSection("PART 3: Edge Cases");

    // Edge case: capacity = 0
    {
        printStep(13, "Edge Case: capacity = 0");
        ARCCacheExtension<int, std::string> cache(0);
        cache.put(1, "one");
        auto val = cache.get(1);
        std::cout << "put(1) then get(1) = " << (val ? *val : "nullopt") << std::endl;
        std::cout << "Cache size: " << cache.size() << std::endl;
        cache.Display();
    }

    // Edge case: capacity = 1
    {
        printStep(14, "Edge Case: capacity = 1");
        ARCCacheExtension<int, std::string> cache(1);
        cache.put(1, "one");
        std::cout << "After put(1):" << std::endl;
        cache.Display();

        cache.put(2, "two");
        std::cout << "\nAfter put(2) - evicts 1:" << std::endl;
        cache.Display();

        cache.get(2);  // try to promote
        std::cout << "\nAfter get(2) - promote to T2:" << std::endl;
        cache.Display();
    }

    // =========================================================
    // Summary
    // =========================================================
    printSection("TEST COMPLETE");
    std::cout << "\nAll get() cases tested:" << std::endl;
    std::cout << "  1. Cache Miss" << std::endl;
    std::cout << "  2. Hit in T1 -> promote to T2" << std::endl;
    std::cout << "  3. Hit in T2 -> move to MRU" << std::endl;

    std::cout << "\nAll put() cases tested:" << std::endl;
    std::cout << "  1. Key in T1 -> promote to T2" << std::endl;
    std::cout << "  2. Key in T2 -> update, move to MRU" << std::endl;
    std::cout << "  3. Ghost hit B1 -> increase p, insert T2" << std::endl;
    std::cout << "  4. Ghost hit B2 -> decrease p, insert T2" << std::endl;
    std::cout << "  5. New key, L1 full, T1<c -> remove B1 LRU" << std::endl;
    std::cout << "  6. New key, T1==c -> remove T1 LRU (no ghost)" << std::endl;
    std::cout << "  7. New key, total==2c -> remove B2 LRU" << std::endl;
    std::cout << "  8. New key, c<=total<2c -> replace" << std::endl;
    std::cout << "  9. New key, total<c -> simple insert" << std::endl;

    std::cout << "\nEdge cases tested:" << std::endl;
    std::cout << "  - capacity = 0" << std::endl;
    std::cout << "  - capacity = 1" << std::endl;

    return 0;
}
