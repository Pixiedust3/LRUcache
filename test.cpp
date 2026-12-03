#include <catch2/catch_test_macros.hpp>
#include <random>

#include "main.cpp"

TEST_CASE("basic put/get and missing key") {
    LRUCache c(2);
    c.put(1, 10);
    c.put(2, 20);
    REQUIRE(c.get(1) == 10);
    REQUIRE(c.get(42) == -1);
}

TEST_CASE("get refreshes recency") {
    LRUCache c(2);
    c.put(1, 1);
    c.put(2, 2);
    c.get(1);            
    c.put(3, 3);         
    REQUIRE(c.get(1) == 1);
    REQUIRE(c.get(2) == -1);
    REQUIRE(c.get(3) == 3);
}

TEST_CASE("updating a key refreshes it too") {
    LRUCache c(2);
    c.put(1, 1);
    c.put(2, 2);
    c.put(1, 99);
    c.put(3, 3);        
    REQUIRE(c.get(1) == 99);
    REQUIRE(c.get(2) == -1);
}

TEST_CASE("capacity 1 evicts immediately") {
    LRUCache c(1);
    c.put(1, 1);
    c.put(2, 2);
    REQUIRE(c.get(1) == -1);
    REQUIRE(c.get(2) == 2);
}

TEST_CASE("capacity 0 does not crash") {
    LRUCache c(0);
    c.put(1, 1);
    REQUIRE(c.get(1) == -1);
}

// Differential fuzz: compare against a naive model
TEST_CASE("matches naive reference model") {
    for (int cap = 1; cap <= 4; ++cap) {
        LRUCache lru(cap);
        std::vector<std::pair<int,int>> ref;   
        auto ref_get = [&](int k) {
            for (size_t i = 0; i < ref.size(); ++i)
                if (ref[i].first == k) {
                    auto item = ref[i];
                    ref.erase(ref.begin() + i);
                    ref.insert(ref.begin(), item);
                    return item.second;
                }
            return -1;
        };

        std::mt19937 rng(1234);
        std::uniform_int_distribution<int> key(1, 6), val(0, 999), op(0, 9);
        for (int i = 0; i < 50000; ++i) {
            int k = key(rng);
            if (op(rng) < 4) {
                REQUIRE(lru.get(k) == ref_get(k));
            } else {
                int v = val(rng);
                lru.put(k, v);
                // ref put
                bool found = false;
                for (auto& p : ref) if (p.first == k) { p.second = v; found = true; }
                if (!found) {
                    ref.insert(ref.begin(), {k, v});
                    if ((int)ref.size() > cap) ref.pop_back();
                } else {
                    for (size_t i = 0; i < ref.size(); ++i)
                        if (ref[i].first == k) {
                            auto item = ref[i];
                            ref.erase(ref.begin() + i);
                            ref.insert(ref.begin(), item);
                            break;
                        }
                }
            }
        }
    }
}