// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#define _SILENCE_CXX20_VOLATILE_DEPRECATION_WARNING

#include <atomic>
#include <cstdint>
using namespace std;

struct Big {
    uint64_t a{};
    uint64_t b{};
    uint64_t c{};
    uint64_t d{};
};

void test_volatile_wait_notify() {
    static_assert(!atomic<Big>::is_always_lock_free); // Needed to inspect [depr.atomics.volatile]

    volatile atomic<Big> atom{};
    atom.wait(Big{});
    atom.notify_one();
    atom.notify_all();
}
