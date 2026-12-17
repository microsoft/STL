// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// GH-6601: erase(key) on a container of unique keys must not be noexcept when key_equal can throw.

#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

using namespace std;

bool throw_on_call = false;

struct Key {
    int v;
};

struct Nothrow_hash {
    size_t operator()(const Key& k) const noexcept {
        return static_cast<size_t>(k.v);
    }
};

struct Throwing_hash {
    size_t operator()(const Key& k) const {
        if (throw_on_call) {
            throw runtime_error("hash failed");
        }
        return static_cast<size_t>(k.v);
    }
};

struct Nothrow_eq {
    bool operator()(const Key& lhs, const Key& rhs) const noexcept {
        return lhs.v == rhs.v;
    }
};

struct Throwing_eq {
    bool operator()(const Key& lhs, const Key& rhs) const {
        if (throw_on_call) {
            throw runtime_error("key_equal failed");
        }
        return lhs.v == rhs.v;
    }
};

template <class Container, class KeyArg>
void check_throwing_erase(Container& c, const KeyArg& key) {
    const auto old_size = c.size();
    throw_on_call       = true;
    bool caught         = false;
    try {
        c.erase(key);
    } catch (const runtime_error&) {
        caught = true;
    }
    throw_on_call = false;

    assert(caught);
    assert(c.size() == old_size);
    assert(c.find(key) != c.end());
}

void test_noexcept_properties() {
    using Set      = unordered_set<Key, Nothrow_hash, Throwing_eq>;
    using Map      = unordered_map<Key, int, Nothrow_hash, Throwing_eq>;
    using MultiSet = unordered_multiset<Key, Nothrow_hash, Throwing_eq>;
    using MultiMap = unordered_multimap<Key, int, Nothrow_hash, Throwing_eq>;

    static_assert(!noexcept(declval<Set&>().erase(declval<const Key&>())), "Throwing key_equal");
    static_assert(!noexcept(declval<Map&>().erase(declval<const Key&>())), "Throwing key_equal");
    static_assert(!noexcept(declval<MultiSet&>().erase(declval<const Key&>())), "Throwing key_equal");
    static_assert(!noexcept(declval<MultiMap&>().erase(declval<const Key&>())), "Throwing key_equal");

    using NothrowSet      = unordered_set<Key, Nothrow_hash, Nothrow_eq>;
    using NothrowMap      = unordered_map<Key, int, Nothrow_hash, Nothrow_eq>;
    using NothrowMultiSet = unordered_multiset<Key, Nothrow_hash, Nothrow_eq>;
    using NothrowMultiMap = unordered_multimap<Key, int, Nothrow_hash, Nothrow_eq>;

    static_assert(noexcept(declval<NothrowSet&>().erase(declval<const Key&>())), "Strengthened noexcept");
    static_assert(noexcept(declval<NothrowMap&>().erase(declval<const Key&>())), "Strengthened noexcept");
    static_assert(noexcept(declval<NothrowMultiSet&>().erase(declval<const Key&>())), "Strengthened noexcept");
    static_assert(noexcept(declval<NothrowMultiMap&>().erase(declval<const Key&>())), "Strengthened noexcept");

    using ThrowingHashSet = unordered_set<Key, Throwing_hash, Nothrow_eq>;
    using ThrowingHashMap = unordered_map<Key, int, Throwing_hash, Nothrow_eq>;

    static_assert(!noexcept(declval<ThrowingHashSet&>().erase(declval<const Key&>())), "Throwing hash");
    static_assert(!noexcept(declval<ThrowingHashMap&>().erase(declval<const Key&>())), "Throwing hash");
}

#if _HAS_CXX23
struct Transparent_nothrow_hash {
    using is_transparent = void;

    size_t operator()(const Key& k) const noexcept {
        return static_cast<size_t>(k.v);
    }

    size_t operator()(int v) const noexcept {
        return static_cast<size_t>(v);
    }
};

// Hashing Key can throw, but hashing int cannot. Multi-key erase hashes elements by key_type.
struct Transparent_key_throwing_hash {
    using is_transparent = void;

    size_t operator()(const Key& k) const {
        if (throw_on_call) {
            throw runtime_error("hash failed");
        }
        return static_cast<size_t>(k.v);
    }

    size_t operator()(int v) const noexcept {
        return static_cast<size_t>(v);
    }
};

struct Transparent_nothrow_eq {
    using is_transparent = void;

    bool operator()(const Key& lhs, const Key& rhs) const noexcept {
        return lhs.v == rhs.v;
    }

    bool operator()(const Key& lhs, int rhs) const noexcept {
        return lhs.v == rhs;
    }

    bool operator()(int lhs, const Key& rhs) const noexcept {
        return lhs == rhs.v;
    }
};

struct Transparent_throwing_eq {
    using is_transparent = void;

    bool compare(const Key& lhs, int rhs) const {
        if (throw_on_call) {
            throw runtime_error("key_equal failed");
        }
        return lhs.v == rhs;
    }

    bool operator()(const Key& lhs, const Key& rhs) const {
        return compare(lhs, rhs.v);
    }

    bool operator()(const Key& lhs, int rhs) const {
        return compare(lhs, rhs);
    }

    bool operator()(int lhs, const Key& rhs) const {
        return compare(rhs, lhs);
    }
};

// Unique-key erase only calls key_equal(lookup_key, element_key), so the reverse direction may throw.
struct Transparent_reverse_throwing_eq {
    using is_transparent = void;

    bool operator()(const Key& lhs, const Key& rhs) const noexcept {
        return lhs.v == rhs.v;
    }

    bool operator()(int lhs, const Key& rhs) const noexcept {
        return lhs == rhs.v;
    }

    bool operator()(const Key&, int) const {
        throw runtime_error("key_equal failed");
    }
};

void test_noexcept_heterogeneous() {
    using Set      = unordered_set<Key, Transparent_nothrow_hash, Transparent_throwing_eq>;
    using Map      = unordered_map<Key, int, Transparent_nothrow_hash, Transparent_throwing_eq>;
    using MultiSet = unordered_multiset<Key, Transparent_nothrow_hash, Transparent_throwing_eq>;
    using MultiMap = unordered_multimap<Key, int, Transparent_nothrow_hash, Transparent_throwing_eq>;

    static_assert(!noexcept(declval<Set&>().erase(1)), "Throwing key_equal");
    static_assert(!noexcept(declval<Map&>().erase(1)), "Throwing key_equal");
    static_assert(!noexcept(declval<MultiSet&>().erase(1)), "Throwing key_equal");
    static_assert(!noexcept(declval<MultiMap&>().erase(1)), "Throwing key_equal");

    using NothrowSet      = unordered_set<Key, Transparent_nothrow_hash, Transparent_nothrow_eq>;
    using NothrowMap      = unordered_map<Key, int, Transparent_nothrow_hash, Transparent_nothrow_eq>;
    using NothrowMultiSet = unordered_multiset<Key, Transparent_nothrow_hash, Transparent_nothrow_eq>;
    using NothrowMultiMap = unordered_multimap<Key, int, Transparent_nothrow_hash, Transparent_nothrow_eq>;

    static_assert(noexcept(declval<NothrowSet&>().erase(1)), "Strengthened noexcept");
    static_assert(noexcept(declval<NothrowMap&>().erase(1)), "Strengthened noexcept");
    static_assert(noexcept(declval<NothrowMultiSet&>().erase(1)), "Strengthened noexcept");
    static_assert(noexcept(declval<NothrowMultiMap&>().erase(1)), "Strengthened noexcept");

    // Unique-key erase only hashes the lookup key, so a throwing key_type hash does not affect it.
    using KeyThrowingHashSet      = unordered_set<Key, Transparent_key_throwing_hash, Transparent_nothrow_eq>;
    using KeyThrowingHashMap      = unordered_map<Key, int, Transparent_key_throwing_hash, Transparent_nothrow_eq>;
    using KeyThrowingHashMultiSet = unordered_multiset<Key, Transparent_key_throwing_hash, Transparent_nothrow_eq>;
    using KeyThrowingHashMultiMap = unordered_multimap<Key, int, Transparent_key_throwing_hash, Transparent_nothrow_eq>;

    static_assert(noexcept(declval<KeyThrowingHashSet&>().erase(1)), "Unique-key erase hashes only the lookup key");
    static_assert(noexcept(declval<KeyThrowingHashMap&>().erase(1)), "Unique-key erase hashes only the lookup key");
    static_assert(
        !noexcept(declval<KeyThrowingHashMultiSet&>().erase(1)), "Multi-key erase hashes elements by key_type");
    static_assert(
        !noexcept(declval<KeyThrowingHashMultiMap&>().erase(1)), "Multi-key erase hashes elements by key_type");

    using ReverseThrowingSet      = unordered_set<Key, Transparent_nothrow_hash, Transparent_reverse_throwing_eq>;
    using ReverseThrowingMultiSet = unordered_multiset<Key, Transparent_nothrow_hash, Transparent_reverse_throwing_eq>;

    static_assert(noexcept(declval<ReverseThrowingSet&>().erase(1)),
        "Unique-key erase compares only the lookup key with the element key");
    static_assert(
        !noexcept(declval<ReverseThrowingMultiSet&>().erase(1)), "Multi-key erase compares in both directions");
}
#endif // _HAS_CXX23

int main() {
    test_noexcept_properties();

    {
        unordered_set<Key, Nothrow_hash, Throwing_eq> s{Key{1}, Key{2}};
        check_throwing_erase(s, Key{1});
    }

    {
        unordered_map<Key, int, Nothrow_hash, Throwing_eq> m{{Key{1}, 10}, {Key{2}, 20}};
        check_throwing_erase(m, Key{1});
    }

    {
        unordered_multiset<Key, Nothrow_hash, Throwing_eq> s{Key{1}, Key{2}};
        check_throwing_erase(s, Key{1});
    }

    {
        unordered_multimap<Key, int, Nothrow_hash, Throwing_eq> m{{Key{1}, 10}, {Key{2}, 20}};
        check_throwing_erase(m, Key{1});
    }

#if _HAS_CXX23
    test_noexcept_heterogeneous();

    {
        unordered_set<Key, Transparent_nothrow_hash, Transparent_throwing_eq> s{Key{1}, Key{2}};
        check_throwing_erase(s, 1);
    }

    {
        unordered_map<Key, int, Transparent_nothrow_hash, Transparent_throwing_eq> m{{Key{1}, 10}, {Key{2}, 20}};
        check_throwing_erase(m, 1);
    }

    {
        unordered_multiset<Key, Transparent_nothrow_hash, Transparent_throwing_eq> s{Key{1}, Key{2}};
        check_throwing_erase(s, 1);
    }

    {
        unordered_multimap<Key, int, Transparent_nothrow_hash, Transparent_throwing_eq> m{{Key{1}, 10}, {Key{2}, 20}};
        check_throwing_erase(m, 1);
    }

    {
        unordered_multiset<Key, Transparent_key_throwing_hash, Transparent_nothrow_eq> s{Key{1}, Key{2}};
        check_throwing_erase(s, 1);
    }

    {
        unordered_multimap<Key, int, Transparent_key_throwing_hash, Transparent_nothrow_eq> m{
            {Key{1}, 10}, {Key{2}, 20}};
        check_throwing_erase(m, 1);
    }
#endif // _HAS_CXX23
}
