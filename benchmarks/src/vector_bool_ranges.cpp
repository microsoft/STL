// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <vector>

#include "utility.hpp"

using namespace std;

enum class flavor { std_, ranges_ };

template <flavor Flavor>
void find_vb(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, false);
    v.back() = true;

    for (auto _ : state) {
        benchmark::DoNotOptimize(v);
        if constexpr (Flavor == flavor::std_) {
            benchmark::DoNotOptimize(find(v.cbegin(), v.cend(), true));
        } else {
            benchmark::DoNotOptimize(ranges::find(v, true));
        }
    }
}

template <flavor Flavor>
void count_vb(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v  = random_vector<bool>(size);

    for (auto _ : state) {
        benchmark::DoNotOptimize(v);
        if constexpr (Flavor == flavor::std_) {
            benchmark::DoNotOptimize(count(v.cbegin(), v.cend(), true));
        } else {
            benchmark::DoNotOptimize(ranges::count(v, true));
        }
    }
}

template <flavor Flavor>
void fill_vb(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, false);
    bool b = false;

    for (auto _ : state) {
        benchmark::DoNotOptimize(b);
        if constexpr (Flavor == flavor::std_) {
            fill(v.begin(), v.end(), b);
        } else {
            ranges::fill(v, b);
        }
        benchmark::DoNotOptimize(v);
        b = !b;
    }
}

template <flavor Flavor>
void fill_n_vb(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, false);
    bool b = false;

    for (auto _ : state) {
        benchmark::DoNotOptimize(b);
        if constexpr (Flavor == flavor::std_) {
            fill_n(v.begin(), v.size(), b);
        } else {
            ranges::fill_n(v.begin(), static_cast<ptrdiff_t>(v.size()), b);
        }
        benchmark::DoNotOptimize(v);
        b = !b;
    }
}

template <flavor Flavor, ptrdiff_t SrcOffset, ptrdiff_t DestOffset>
void copy_vb(benchmark::State& state) {
    const auto size     = static_cast<size_t>(state.range(0));
    vector<bool> source = random_vector<bool>(size);
    vector<bool> dest(size, false);

    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        if constexpr (Flavor == flavor::std_) {
            copy(source.cbegin() + SrcOffset, source.cend() - DestOffset, dest.begin() + DestOffset);
        } else {
            ranges::copy(source.cbegin() + SrcOffset, source.cend() - DestOffset, dest.begin() + DestOffset);
        }
        benchmark::DoNotOptimize(dest);
    }
}

template <flavor Flavor>
void copy_n_vb(benchmark::State& state) {
    const auto size     = static_cast<size_t>(state.range(0));
    vector<bool> source = random_vector<bool>(size);
    vector<bool> dest(size, false);

    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        if constexpr (Flavor == flavor::std_) {
            copy_n(source.cbegin(), source.size(), dest.begin());
        } else {
            ranges::copy_n(source.cbegin(), static_cast<ptrdiff_t>(source.size()), dest.begin());
        }
        benchmark::DoNotOptimize(dest);
    }
}

template <flavor Flavor>
void move_vb(benchmark::State& state) {
    const auto size     = static_cast<size_t>(state.range(0));
    vector<bool> source = random_vector<bool>(size);
    vector<bool> dest(size, false);

    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        if constexpr (Flavor == flavor::std_) {
            move(source.begin(), source.end(), dest.begin());
        } else {
            ranges::move(source, dest.begin());
        }
        benchmark::DoNotOptimize(dest);
    }
}

template <flavor Flavor>
void transform_one_input_vb(benchmark::State& state) {
    const auto size     = static_cast<size_t>(state.range(0));
    vector<bool> source = random_vector<bool>(size);
    vector<bool> dest(size, false);

    for (auto _ : state) {
        benchmark::DoNotOptimize(source);
        if constexpr (Flavor == flavor::std_) {
            transform(source.begin(), source.end(), dest.begin(), logical_not<>{});
        } else {
            ranges::transform(source, dest.begin(), logical_not<>{});
        }
        benchmark::DoNotOptimize(dest);
    }
}

template <flavor Flavor>
void transform_two_inputs_vb(benchmark::State& state) {
    const auto size      = static_cast<size_t>(state.range(0));
    vector<bool> source1 = random_vector<bool>(size);
    vector<bool> source2 = random_vector<bool>(size, 1729u);
    vector<bool> dest(size, false);

    for (auto _ : state) {
        benchmark::DoNotOptimize(source1);
        benchmark::DoNotOptimize(source2);
        if constexpr (Flavor == flavor::std_) {
            transform(source1.begin(), source1.end(), source2.begin(), dest.begin(), logical_and<>{});
        } else {
            ranges::transform(source1, source2, dest.begin(), logical_and<>{});
        }
        benchmark::DoNotOptimize(dest);
    }
}

void transform_two_inputs_unbounded_vb(benchmark::State& state) {
    const auto size      = static_cast<size_t>(state.range(0));
    vector<bool> source1 = random_vector<bool>(size);
    vector<bool> source2 = random_vector<bool>(size, 1729u);
    vector<bool> dest(size, false);

    for (auto _ : state) {
        benchmark::DoNotOptimize(source1);
        benchmark::DoNotOptimize(source2);
        ranges::transform(
            source1.begin(), source1.end(), source2.begin(), unreachable_sentinel, dest.begin(), logical_and<>{});
        benchmark::DoNotOptimize(dest);
    }
}

template <flavor Flavor>
void all_of_vb(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, true);

    for (auto _ : state) {
        benchmark::DoNotOptimize(v);
        if constexpr (Flavor == flavor::std_) {
            benchmark::DoNotOptimize(all_of(v.begin(), v.end(), identity{}));
        } else {
            benchmark::DoNotOptimize(ranges::all_of(v, identity{}));
        }
    }
}

template <flavor Flavor>
void any_of_vb(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, false);

    for (auto _ : state) {
        benchmark::DoNotOptimize(v);
        if constexpr (Flavor == flavor::std_) {
            benchmark::DoNotOptimize(any_of(v.begin(), v.end(), identity{}));
        } else {
            benchmark::DoNotOptimize(ranges::any_of(v, identity{}));
        }
    }
}

template <flavor Flavor>
void none_of_vb(benchmark::State& state) {
    const auto size = static_cast<size_t>(state.range(0));
    vector<bool> v(size, false);

    for (auto _ : state) {
        benchmark::DoNotOptimize(v);
        if constexpr (Flavor == flavor::std_) {
            benchmark::DoNotOptimize(none_of(v.begin(), v.end(), identity{}));
        } else {
            benchmark::DoNotOptimize(ranges::none_of(v, identity{}));
        }
    }
}

void common_args(benchmark::Benchmark* bm) {
    bm->RangeMultiplier(64)->Range(64, 64 << 10);
}

BENCHMARK(find_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(find_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(count_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(count_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(fill_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(fill_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(fill_n_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(fill_n_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(copy_vb<flavor::std_, 0, 0>)->Apply(common_args);
BENCHMARK(copy_vb<flavor::ranges_, 0, 0>)->Apply(common_args);
BENCHMARK(copy_vb<flavor::std_, 1, 0>)->Apply(common_args);
BENCHMARK(copy_vb<flavor::ranges_, 1, 0>)->Apply(common_args);
BENCHMARK(copy_vb<flavor::std_, 0, 1>)->Apply(common_args);
BENCHMARK(copy_vb<flavor::ranges_, 0, 1>)->Apply(common_args);
BENCHMARK(copy_n_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(copy_n_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(move_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(move_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(transform_one_input_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(transform_one_input_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(transform_two_inputs_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(transform_two_inputs_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(transform_two_inputs_unbounded_vb)->Apply(common_args);
BENCHMARK(all_of_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(all_of_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(any_of_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(any_of_vb<flavor::ranges_>)->Apply(common_args);
BENCHMARK(none_of_vb<flavor::std_>)->Apply(common_args);
BENCHMARK(none_of_vb<flavor::ranges_>)->Apply(common_args);

BENCHMARK_MAIN();
