// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstddef>
#include <vector>

using namespace std;

enum class api { std_, ranges_ };

template <api Api>
void find_aligned(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, false);
    v.back() = true;

    bool b = true;

    for (auto _ : state) {
        benchmark::DoNotOptimize(b);
        benchmark::DoNotOptimize(v);
        if constexpr (Api == api::ranges_) {
            auto r = ranges::find(v, b);
            benchmark::DoNotOptimize(r);
        } else {
            auto r = find(v.begin(), v.end(), b);
            benchmark::DoNotOptimize(r);
        }
    }
}

void common_args(benchmark::Benchmark* bm) {
    bm->RangeMultiplier(64)->Range(64, 64 << 10);
}

BENCHMARK(find_aligned<api::std_>)->Apply(common_args);
BENCHMARK(find_aligned<api::ranges_>)->Apply(common_args);

BENCHMARK_MAIN();
