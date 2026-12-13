// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstddef>
#include <vector>

using namespace std;

enum class api { std_, ranges_ };

template <api Api>
void fill_aligned(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, false);

    bool b = true;

    for (auto _ : state) {
        benchmark::DoNotOptimize(b);
        if constexpr (Api == api::ranges_) {
            ranges::fill(v, b);
        } else {
            fill(v.begin(), v.end(), b);
        }
        benchmark::DoNotOptimize(v);
        b = !b;
    }
}

template <api Api>
void fill_n_aligned(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, false);

    bool b = true;

    for (auto _ : state) {
        benchmark::DoNotOptimize(b);
        if constexpr (Api == api::ranges_) {
            ranges::fill_n(v.begin(), static_cast<ptrdiff_t>(size), b);
        } else {
            fill_n(v.begin(), size, b);
        }
        benchmark::DoNotOptimize(v);
        b = !b;
    }
}

void common_args(benchmark::Benchmark* bm) {
    bm->RangeMultiplier(64)->Range(64, 64 << 10);
}

BENCHMARK(fill_aligned<api::std_>)->Apply(common_args);
BENCHMARK(fill_aligned<api::ranges_>)->Apply(common_args);
BENCHMARK(fill_n_aligned<api::std_>)->Apply(common_args);
BENCHMARK(fill_n_aligned<api::ranges_>)->Apply(common_args);

BENCHMARK_MAIN();
