#include <iostream>
#include <string>
#include <cassert>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>

#include <customObj/files/ObjectPool.h>

using namespace customObj::files;

struct Heavy {
    std::string s;
    int n;
    explicit Heavy(int v) : s(std::to_string(v)), n(v) {}
};

int main() {
    constexpr int N = 100000; // 100k operations
    ObjectPool<Heavy> pool(100);

    std::vector<Heavy*> allocated;
    allocated.reserve(N);

    std::mt19937 rng(123);
    std::uniform_int_distribution<int> dist(1, 100);

    auto start = std::chrono::high_resolution_clock::now();

    // Stress: allocate N objects
    for (int i = 0; i < N; i++) {
        Heavy& h = pool.alloc(i);
        assert(h.n == i);
        allocated.push_back(&h);
    }
    std::cout << "After alloc: numAllocated = " << pool.numAllocated()
              << " capacity = " << pool.capacity() << "\n";
    assert(pool.numAllocated() == N);

    // Free all in random order
    std::shuffle(allocated.begin(), allocated.end(), rng);
    for (Heavy* p : allocated) {
        pool.free(*p);
    }
    std::cout << "After free: numAllocated = " << pool.numAllocated() << "\n";
    assert(pool.numAllocated() == 0);

    // Reuse pool: allocate again
    for (int i = 0; i < N; i++) {
        Heavy& h = pool.alloc(i * 2);
        assert(h.n == i * 2);
        pool.free(h);
    }
    assert(pool.numAllocated() == 0);

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;

    std::cout << "Stress test passed in " << elapsed.count() << " seconds\n";
    return 0;
}
