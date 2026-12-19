// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <benchmark/benchmark.h>

#include <algorithm>
#include <regex>
#include <vector>

using namespace std;

enum class match_type { in_class, not_in_class };

template <class RegexChar, match_type MatchType>
void bm_not_in_class(benchmark::State& state) {
    const size_t regex_size = static_cast<size_t>(state.range(0));
    const size_t match_pos  = regex_size / 2;

    constexpr RegexChar found_char = 'a';
    constexpr RegexChar other_char = 'b';

    _Bitmap bm{};

    if constexpr (MatchType == match_type::not_in_class) {
        bm._Mark(static_cast<unsigned int>(other_char));
    } else {
        bm._Mark(static_cast<unsigned int>(found_char));
    }

    vector<RegexChar> haystack(regex_size, other_char);
    haystack.at(match_pos) = found_char;

    constexpr bool negated = MatchType == match_type::in_class;

    for (auto _ : state) {
        benchmark::DoNotOptimize(haystack);
        auto res = _Find_first_char_not_in_bitmap<negated, RegexChar>(
            haystack.begin(), haystack.end(), _Rx_translate_identity{}, &bm);
        benchmark::DoNotOptimize(res);
    }
}

void common_args(benchmark::Benchmark* bm) {
    bm->Arg(5)->Arg(10)->Arg(20)->Arg(30)->Arg(40)->Arg(100)->Arg(300)->Arg(1000);
}

BENCHMARK(bm_not_in_class<char, match_type::in_class>)->Apply(common_args);
BENCHMARK(bm_not_in_class<char, match_type::not_in_class>)->Apply(common_args);
BENCHMARK(bm_not_in_class<wchar_t, match_type::in_class>)->Apply(common_args);
BENCHMARK(bm_not_in_class<wchar_t, match_type::not_in_class>)->Apply(common_args);

BENCHMARK_MAIN();
