// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <new>
#include <unordered_map>
#include <unordered_set>
#include <utility>

using namespace std;

// Fail each allocation during construction in turn. This covers both GH-2789 (deallocating nullptr
// when _Hash_vec::_Assign_grow throws) and GH-6597 (terminating when _Hash_vec's proxy allocation throws).
static size_t alloc_count;

template <class T>
struct countdown_alloc {
    using value_type = T;

    countdown_alloc() = default;
    template <class U>
    countdown_alloc(const countdown_alloc<U>&) {}

    T* allocate(const size_t n) {
        if (n == 0) { // allocate never returns nullptr...
            return allocator<T>{}.allocate(1);
        } else if (alloc_count > 0) {
            --alloc_count;
            return allocator<T>{}.allocate(n);
        }

        throw bad_alloc{};
    }

    void deallocate(T* const p, const size_t n) {
        assert(p != nullptr); // ... so deallocate need not tolerate nullptr.
        if (n == 0) {
            allocator<T>{}.deallocate(p, 1);
        } else {
            allocator<T>{}.deallocate(p, n);
        }
    }

    template <class B>
    friend bool operator==(const countdown_alloc&, const countdown_alloc<B>&) noexcept {
        return true;
    }
    template <class B>
    friend bool operator!=(const countdown_alloc&, const countdown_alloc<B>&) noexcept {
        return false;
    }
};

template <class Container>
void test_construction() {
    // Measure the number of allocations instead of depending on the iterator debug level or allocation order.
    alloc_count = SIZE_MAX;
    (void) Container{};
    const size_t allocations = SIZE_MAX - alloc_count;
    assert(allocations != 0);

    for (size_t limit = 0; limit < allocations; ++limit) {
        alloc_count = limit;
        try {
            (void) Container{};
            assert(false);
        } catch (const bad_alloc&) {
            assert(alloc_count == 0);
        }
    }
}

int main() {
    using MapAlloc = countdown_alloc<pair<const int, int>>;
    test_construction<unordered_map<int, int, hash<int>, equal_to<int>, MapAlloc>>();
    test_construction<unordered_multimap<int, int, hash<int>, equal_to<int>, MapAlloc>>();
    test_construction<unordered_set<int, hash<int>, equal_to<int>, countdown_alloc<int>>>();
    test_construction<unordered_multiset<int, hash<int>, equal_to<int>, countdown_alloc<int>>>();
}
