// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <benchmark/benchmark.h>

#include <ranges>

void bm_cartesian_product_distance(benchmark::State& state) {
    int x[200];
    int y[300];
    int z[400];

    auto pr       = std::views::cartesian_product(x, y, z);
    auto pr_begin = pr.begin();
    auto pr_end   = pr.end();

    for (auto _ : state) {
        benchmark::DoNotOptimize(pr_begin);
        benchmark::DoNotOptimize(pr_end);
        auto pr_size = pr_end - pr_begin;
        benchmark::DoNotOptimize(pr_size);
    }
}

BENCHMARK(bm_cartesian_product_distance);

BENCHMARK_MAIN();
