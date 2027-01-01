// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <benchmark/benchmark.h>

#include <numeric>

#include "skewed_allocator.hpp"
#include "utility.hpp"

template <class T>
void bm_partial_sum(benchmark::State& state) {
    const auto sz = static_cast<size_t>(state.range(0));
    auto source   = random_vector<T, not_highly_aligned_allocator>(sz);
    std::vector<T, not_highly_aligned_allocator<T>> dest(sz);
    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        std::partial_sum(source.begin(), source.end(), dest.begin());
        benchmark::DoNotOptimize(dest);
    }
}

template <class T>
void bm_partial_sum_in_place(benchmark::State& state) {
    const auto sz = static_cast<size_t>(state.range(0));
    auto source   = random_vector<T, not_highly_aligned_allocator>(sz);
    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        std::partial_sum(source.begin(), source.end(), source.begin());
    }
}

template <class T>
void bm_inclusive_scan(benchmark::State& state) {
    const auto sz = static_cast<size_t>(state.range(0));
    auto source   = random_vector<T, not_highly_aligned_allocator>(sz);
    std::vector<T, not_highly_aligned_allocator<T>> dest(sz);
    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        std::inclusive_scan(source.begin(), source.end(), dest.begin(), std::plus{}, T{0});
        benchmark::DoNotOptimize(dest);
    }
}

template <class T>
void bm_inclusive_scan_in_place(benchmark::State& state) {
    const auto sz = static_cast<size_t>(state.range(0));
    auto source   = random_vector<T, not_highly_aligned_allocator>(sz);
    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        std::inclusive_scan(source.begin(), source.end(), source.begin(), std::plus{}, T{0});
    }
}

template <class T>
void bm_exclusive_scan(benchmark::State& state) {
    const auto sz = static_cast<size_t>(state.range(0));
    auto source   = random_vector<T, not_highly_aligned_allocator>(sz);
    std::vector<T, not_highly_aligned_allocator<T>> dest(sz);
    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        std::exclusive_scan(source.begin(), source.end(), dest.begin(), T{0});
        benchmark::DoNotOptimize(dest);
    }
}

template <class T>
void bm_exclusive_scan_in_place(benchmark::State& state) {
    const auto sz = static_cast<size_t>(state.range(0));
    auto source   = random_vector<T, not_highly_aligned_allocator>(sz);
    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        std::exclusive_scan(source.begin(), source.end(), source.begin(), T{0});
    }
}

void common_args(benchmark::Benchmark* bm) {
    bm->Arg(1512);
}

// Use only unsigned types to avoid UB on overflow

#pragma warning(push)
#pragma warning(disable : 4244) // warning C4244: '=': conversion from 'int' to 'unsigned char', possible loss of data
BENCHMARK(bm_partial_sum<std::uint8_t>)->Apply(common_args);
BENCHMARK(bm_partial_sum_in_place<std::uint8_t>)->Apply(common_args);
BENCHMARK(bm_inclusive_scan<std::uint8_t>)->Apply(common_args);
BENCHMARK(bm_inclusive_scan_in_place<std::uint8_t>)->Apply(common_args);
BENCHMARK(bm_exclusive_scan<std::uint8_t>)->Apply(common_args);
BENCHMARK(bm_exclusive_scan_in_place<std::uint8_t>)->Apply(common_args);

BENCHMARK(bm_partial_sum<std::uint16_t>)->Apply(common_args);
BENCHMARK(bm_partial_sum_in_place<std::uint16_t>)->Apply(common_args);
BENCHMARK(bm_inclusive_scan<std::uint16_t>)->Apply(common_args);
BENCHMARK(bm_inclusive_scan_in_place<std::uint16_t>)->Apply(common_args);
BENCHMARK(bm_exclusive_scan<std::uint16_t>)->Apply(common_args);
BENCHMARK(bm_exclusive_scan_in_place<std::uint16_t>)->Apply(common_args);
#pragma warning(pop)

BENCHMARK(bm_partial_sum<std::uint32_t>)->Apply(common_args);
BENCHMARK(bm_partial_sum_in_place<std::uint32_t>)->Apply(common_args);
BENCHMARK(bm_inclusive_scan<std::uint32_t>)->Apply(common_args);
BENCHMARK(bm_inclusive_scan_in_place<std::uint32_t>)->Apply(common_args);
BENCHMARK(bm_exclusive_scan<std::uint32_t>)->Apply(common_args);
BENCHMARK(bm_exclusive_scan_in_place<std::uint32_t>)->Apply(common_args);

BENCHMARK(bm_partial_sum<std::uint64_t>)->Apply(common_args);
BENCHMARK(bm_partial_sum_in_place<std::uint64_t>)->Apply(common_args);
BENCHMARK(bm_inclusive_scan<std::uint64_t>)->Apply(common_args);
BENCHMARK(bm_inclusive_scan_in_place<std::uint64_t>)->Apply(common_args);
BENCHMARK(bm_exclusive_scan<std::uint64_t>)->Apply(common_args);
BENCHMARK(bm_exclusive_scan_in_place<std::uint64_t>)->Apply(common_args);

BENCHMARK_MAIN();
