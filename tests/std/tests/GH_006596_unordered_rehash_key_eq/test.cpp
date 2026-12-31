// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace std;

struct constant_hash {
    size_t operator()(int) const noexcept {
        return 0;
    }
};

struct comparison_error {};

struct throwing_equal {
    static int countdown;

    bool operator()(const int lhs, const int rhs) const {
        if (countdown != 0 && --countdown == 0) {
            throw comparison_error{};
        }

        return lhs == rhs;
    }
};

int throwing_equal::countdown = 0;

template <class Container, class Insert>
void test_insert(Container c, Insert insert) {
    c.max_load_factor(c.load_factor()); // Force the next insertion to rehash.
    const auto buckets = c.bucket_count();
    const vector<typename Container::value_type> original(c.begin(), c.end());

    // [unord.req.except]/2 requires that a single-element insertion have no effect if key_eq throws.
    // Try every possible throw point, including comparisons made during or after the rehash.
    for (int n = 1;; ++n) {
        throwing_equal::countdown = n;
        try {
            insert(c);
            throwing_equal::countdown = 0;
            break;
        } catch (const comparison_error&) {
            assert(c.bucket_count() == buckets);
            assert(equal(c.begin(), c.end(), original.begin(), original.end()));
            assert(c.count(42) == 0);
        }
    }

    assert(c.bucket_count() > buckets);
    assert(c.size() == original.size() + 1);
    assert(c.count(42) == 1);
}

struct split_hash {
    size_t operator()(const int key) const noexcept {
        return key == 1 ? 8 : 0;
    }
};

void test_equivalent_keys() {
    // Rehash splits the original bucket, changing the successor of the last 0.
    unordered_multimap<int, int, split_hash> m{{2, 20}, {1, 10}, {0, 0}, {0, 1}};
    assert(m.bucket(0) == m.bucket(1));
    m.max_load_factor(m.load_factor());
    m.emplace(0, 2);
    assert(m.bucket(0) != m.bucket(1));
    assert(m.count(1) == 1);
    assert(m.count(2) == 1);

    const auto range = m.equal_range(0);
    vector<int> values;
    for (auto it = range.first; it != range.second; ++it) {
        values.push_back(it->second);
    }
    assert((values == vector<int>{0, 1, 2}));
}

int main() {
    using Set      = unordered_set<int, constant_hash, throwing_equal>;
    using Multiset = unordered_multiset<int, constant_hash, throwing_equal>;
    using Map      = unordered_map<int, int, constant_hash, throwing_equal>;
    using Multimap = unordered_multimap<int, int, constant_hash, throwing_equal>;

    test_insert(Set{1, 2, 3}, [](auto& c) { c.insert(42); });
    test_insert(Multiset{1, 2, 2}, [](auto& c) { c.emplace(42); });
    test_insert(Map{{1, 1}, {2, 2}}, [](auto& c) { c.emplace_hint(c.begin(), 42, 0); });
    test_insert(Multimap{{1, 1}, {2, 2}, {2, 3}}, [](auto& c) { c.emplace_hint(c.begin(), 42, 0); });

#if _HAS_CXX17
    test_insert(Map{{1, 1}, {2, 2}}, [](auto& c) { c.try_emplace(42, 0); });
    test_insert(Map{{1, 1}, {2, 2}}, [](auto& c) { c.insert_or_assign(c.begin(), 42, 0); });

    auto node = Set{42}.extract(42);
    test_insert(Set{1, 2, 3}, [&](auto& c) { c.insert(move(node)); });
    assert(node.empty());
#endif // _HAS_CXX17

    test_equivalent_keys();
}
