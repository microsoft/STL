// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <algorithm>
#include <array>
#include <bitset>
#include <cassert>
#include <chrono>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <numeric>
#include <random>
#include <regex>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#if _HAS_CXX20
#include <compare>
#include <ranges>
#endif // _HAS_CXX20

#include <test_is_sorted_until_support.hpp>
#include <test_min_max_element_support.hpp>
#include <test_vector_algorithms_support.hpp>

using namespace std;
using chrono::steady_clock;

map<pair<int, string>, steady_clock::duration> elapsed_time;

#if defined(TEST_PART) && (TEST_PART < 1 || TEST_PART > 6)
static_assert(false, "If TEST_PART is defined, it must be within [1, 6].");
#endif

// Binpack the tests into roughly equal parts, according to how much time they take:
#define PART_ADJACENT_DIFFERENCE     1
#define PART_ADJACENT_FIND           1
#define PART_COUNT                   1
#define PART_FIND                    1
#define PART_FIND_LAST               1
#define PART_FIND_FIRST_OF           1
#define PART_SEARCH                  1
#define PART_MINMAX_ELEMENT          2
#define PART_IS_SORTED_UNTIL         1
#define PART_INCLUDES                2
#define PART_REPLACE                 2
#define PART_REVERSE                 4
#define PART_REVERSE_COPY            4
#define PART_ROTATE                  3
#define PART_REMOVE                  4
#define PART_UNIQUE                  6
#define PART_SWAP_RANGES             5
#define PART_TEST_SWAP_ARRAYS        5
#define PART_SEARCH_N                3
#define PART_TEST_MISMATCH_ONE       5
#define PART_TEST_MISMATCH_TWO       4
#define PART_TEST_MISMATCH_THREE     4
#define PART_TEST_MISMATCH_FOUR      4
#define PART_TEST_VARIOUS_CONTAINERS 6
#define PART_TEST_BITSET             6
#define PART_TEST_STRING             6
#define PART_TEST_REGEX              6

#pragma warning(disable : 4984) // 'if constexpr' is a C++17 language extension
#ifdef __clang__
#pragma clang diagnostic ignored "-Wc++17-extensions" // constexpr if is a C++17 extension
#endif // __clang__

template <class InIt, class OutIt, class BinOp>
OutIt last_known_good_adj_diff(InIt first, InIt last, OutIt dest, BinOp binop) {
    if (first == last) {
        return dest;
    }

    auto val = *first;
    *dest    = val;

    for (++first, ++dest; first != last; ++first, ++dest) {
        auto tmp = *first;
        *dest    = binop(tmp, val);
        val      = tmp;
    }

    return dest;
}

template <class T>
void test_case_adj_diff(const vector<T>& input, vector<T>& output_expected, vector<T>& output_actual) {
    // Avoid truncation warnings:
    const auto subtract = [](const T& left, const T& right) { return static_cast<T>(left - right); };
    const auto expected = last_known_good_adj_diff(input.begin(), input.end(), output_expected.begin(), subtract);
    const auto actual   = adjacent_difference(input.begin(), input.end(), output_actual.begin(), subtract);

    assert(actual - output_actual.begin() == expected - output_expected.begin());
    assert(output_actual == output_expected);
}

template <class T>
void test_adjacent_difference(mt19937_64& gen) {
    using Limits = numeric_limits<T>;

    uniform_int_distribution<conditional_t<sizeof(T) == 1, int, T>> dis(
        is_signed_v<T> ? static_cast<T>(Limits::min() / 2) : Limits::min(),
        is_signed_v<T> ? static_cast<T>(Limits::max() / 2) : Limits::max());

    vector<T> input;
    vector<T> output_expected;
    vector<T> output_actual;

    for (const auto& v : {&input, &output_expected, &output_actual}) {
        v->reserve(dataCount);
    }

    test_case_adj_diff(input, output_expected, output_actual);
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        input.push_back(static_cast<T>(dis(gen)));

        for (const auto& v : {&output_expected, &output_actual}) {
            v->assign(input.size(), 0);
        }

        test_case_adj_diff(input, output_expected, output_actual);
    }
}

void test_adjacent_difference_with_heterogeneous_types() {
    const vector<unsigned char> input = {10, 70, 20, 90};
    vector<int> output(4);

    const auto result = adjacent_difference(input.begin(), input.end(), output.begin());
    assert(result == output.end());

    const vector<int> expected = {10, 60, -50, 70};
    assert(output == expected);
}

template <class FwdIt>
FwdIt last_known_good_adj_find(FwdIt first, FwdIt last) {
    if (first == last) {
        return last;
    }

    auto next = first;
    for (++next; next != last; ++first, ++next) {
        if (*first == *next) {
            return first;
        }
    }

    return last;
}

template <class T>
void test_case_adj_find(const vector<T>& input) {
    const auto actual   = adjacent_find(input.begin(), input.end());
    const auto expected = last_known_good_adj_find(input.begin(), input.end());
    assert(actual == expected);

#if _HAS_CXX20
    const auto actual_r = ranges::adjacent_find(input);
    assert(actual_r == expected);
#endif // _HAS_CXX20
}

template <class T>
void test_adjacent_find(mt19937_64& gen) {
    constexpr size_t replicaCount = 4;

    using Limits = numeric_limits<T>;

    uniform_int_distribution<conditional_t<sizeof(T) == 1, int, T>> dis(Limits::min(), Limits::max());

    vector<T> original_input;
    vector<T> input;

    original_input.reserve(dataCount);
    input.reserve(dataCount);

    test_case_adj_find(input);
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        original_input.push_back(static_cast<T>(dis(gen)));
        input = original_input;

        test_case_adj_find(input);

        if (original_input.size() > 2) {
            uniform_int_distribution<size_t> pos_dis(0, original_input.size() - 2);

            for (size_t replicas = 0; replicas < replicaCount; ++replicas) {
                const size_t replica_pos = pos_dis(gen);
                input[replica_pos]       = input[replica_pos + 1];
                test_case_adj_find(input);
            }
        }
    }
}

template <class FwdIt, class T>
ptrdiff_t last_known_good_count(FwdIt first, FwdIt last, T v) {
    ptrdiff_t result = 0;
    for (; first != last; ++first) {
        if (*first == v) {
            ++result;
        }
    }
    return result;
}


template <class T>
void test_case_count(const vector<T>& input, T v) {
    auto expected = last_known_good_count(input.begin(), input.end(), v);
    auto actual   = count(input.begin(), input.end(), v);
    assert(expected == actual);
#if _HAS_CXX20
    auto actual_r = ranges::count(input, v);
    assert(actual_r == expected);
#endif // _HAS_CXX20
}

template <class T>
void test_count_zero(const vector<T>& input, const ptrdiff_t n) {
    const auto first = input.begin();
    const auto last  = first + n;

    assert(count(first, last, T{0}) == n);
#if _HAS_CXX20
    assert(ranges::count(first, last, T{0}) == n);
#endif // _HAS_CXX20
}

template <class T>
void test_count(mt19937_64& gen) {
    using TD = conditional_t<sizeof(T) == 1, int, T>;
    binomial_distribution<TD> dis(10);
    vector<T> input;
    input.reserve(dataCount);
    test_case_count(input, static_cast<T>(dis(gen)));
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        input.push_back(static_cast<T>(dis(gen)));
        test_case_count(input, static_cast<T>(dis(gen)));
    }

    {
        input.assign(1'000'000, T{0});

        // test that counters don't overflow
        test_count_zero(input, 1'000'000);

        // Test the AVX2 maximum portion followed by all possible tail lengths, for 1-byte and 2-byte elements.
        // It's okay to test these lengths for other elements, or other instruction sets.
        for (ptrdiff_t i = 8'160; i < 8'192; ++i) {
            test_count_zero(input, i);
        }

        for (ptrdiff_t i = 524'272; i < 524'288; ++i) {
            test_count_zero(input, i);
        }

        // Test a random length.
        uniform_int_distribution<ptrdiff_t> len(0, 999'999);
        test_count_zero(input, len(gen));
    }
}

template <class FwdIt, class T, class Pred = equal_to<>>
auto last_known_good_find(FwdIt first, FwdIt last, T v, Pred pred = {}) {
    for (; first != last; ++first) {
        if (pred(*first, v)) {
            break;
        }
    }
    return first;
}

template <class FwdIt, class T, class Pred = equal_to<>>
auto last_known_good_find_last(FwdIt first, FwdIt last, T v, Pred pred = {}) {
    FwdIt last_save = last;
    for (;;) {
        if (last == first) {
            return last_save;
        }
        --last;
        if (pred(*last, v)) {
            return last;
        }
    }
}

template <class FwdItH, class FwdItN>
auto last_known_good_find_first_of(FwdItH h_first, FwdItH h_last, FwdItN n_first, FwdItN n_last) {
    for (; h_first != h_last; ++h_first) {
        for (FwdItN n = n_first; n != n_last; ++n) {
            if (*h_first == *n) {
                return h_first;
            }
        }
    }
    return h_first;
}

template <class RanItH, class RanItN>
auto last_known_good_search(RanItH h_first, RanItH h_last, RanItN n_first, RanItN n_last) {
    const ptrdiff_t n_len = n_last - n_first;

    for (; h_last - h_first >= n_len; ++h_first) {
        bool is_equal = true;

        for (ptrdiff_t i = 0; i != n_len; ++i) {
            if (*(h_first + i) != *(n_first + i)) {
                is_equal = false;
                break;
            }
        }

        if (is_equal) {
            return h_first;
        }
    }

    return h_last;
}

template <class RanItH, class RanItN>
auto last_known_good_find_end(RanItH h_first, RanItH h_last, RanItN n_first, RanItN n_last) {
    const ptrdiff_t n_len = n_last - n_first;

    if (n_len > h_last - h_first) {
        return h_last;
    }

    auto h_mid = h_last - n_len;

    for (;;) {
        bool is_equal = true;

        for (ptrdiff_t i = 0; i != n_len; ++i) {
            if (*(h_mid + i) != *(n_first + i)) {
                is_equal = false;
                break;
            }
        }

        if (is_equal) {
            return h_mid;
        }

        if (h_mid == h_first) {
            return h_last;
        }

        --h_mid;
    }
}

template <class T>
void test_case_find(const vector<T>& input, T v) {
    auto expected = last_known_good_find(input.begin(), input.end(), v);
    auto actual   = find(input.begin(), input.end(), v);
    assert(expected == actual);
}

template <class T>
void test_find(mt19937_64& gen) {
    using TD = conditional_t<sizeof(T) == 1, int, T>;
    binomial_distribution<TD> dis(10);
    vector<T> input;
    input.reserve(dataCount);
    test_case_find(input, static_cast<T>(dis(gen)));
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        input.push_back(static_cast<T>(dis(gen)));
        test_case_find(input, static_cast<T>(dis(gen)));
    }
}

#if _HAS_CXX20
template <class T, size_t N>
struct NormalArrayWrapper {
    T m_arr[N];
};

// Also test GH-4454 "vector_algorithms.cpp: __std_find_trivial_unsized_impl assumes N-byte elements are N-aligned"
#pragma pack(push, 1)
template <class T, size_t N>
struct PackedArrayWrapper {
    uint8_t m_ignored; // to misalign the following array
    T m_arr[N];
};
#pragma pack(pop)

// GH-4449 <xutility>: ranges::find with unreachable_sentinel / __std_find_trivial_unsized_1 gives wrong result
template <class T, template <class, size_t> class ArrayWrapper>
void test_gh_4449_impl() {
    constexpr T desired_val{11};
    constexpr T unwanted_val{22};

    ArrayWrapper<T, 256> wrapper;
    auto& arr = wrapper.m_arr;

    constexpr int mid1 = 64;
    constexpr int mid2 = 192;

    ranges::fill(arr, arr + mid1, desired_val);
    ranges::fill(arr + mid1, arr + mid2, unwanted_val);
    ranges::fill(arr + mid2, end(arr), desired_val);

    for (int idx = mid1; idx <= mid2; ++idx) { // when idx == mid2, the value is immediately found
        const auto where = ranges::find(arr + idx, unreachable_sentinel, desired_val);

        assert(where == arr + mid2);

        arr[idx] = desired_val; // get ready for the next iteration
    }
}

template <class T>
void test_gh_4449() {
    test_gh_4449_impl<T, NormalArrayWrapper>();
    test_gh_4449_impl<T, PackedArrayWrapper>();
}
#endif // _HAS_CXX20

#if _HAS_CXX23
template <class T>
void test_case_find_last(const vector<T>& input, T v) {
    auto expected = last_known_good_find_last(input.begin(), input.end(), v);
    auto range    = ranges::find_last(input.begin(), input.end(), v);
    auto actual   = range.begin();
    assert(expected == actual);
    assert(range.end() == input.end());
}

template <class T>
void test_find_last(mt19937_64& gen) {
    using TD = conditional_t<sizeof(T) == 1, int, T>;
    binomial_distribution<TD> dis(10);
    vector<T> input;
    input.reserve(dataCount);
    test_case_find_last(input, static_cast<T>(dis(gen)));
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        input.push_back(static_cast<T>(dis(gen)));
        test_case_find_last(input, static_cast<T>(dis(gen)));
    }
}
#endif // _HAS_CXX23

template <class T>
void test_case_find_first_of(const vector<T>& input_haystack, const vector<T>& input_needle) {
    auto expected = last_known_good_find_first_of(
        input_haystack.begin(), input_haystack.end(), input_needle.begin(), input_needle.end());
    auto actual = find_first_of(input_haystack.begin(), input_haystack.end(), input_needle.begin(), input_needle.end());
    assert(expected == actual);
#if _HAS_CXX20
    auto ranges_actual = ranges::find_first_of(input_haystack, input_needle);
    assert(expected == ranges_actual);
#endif // _HAS_CXX20
}

constexpr size_t haystackDataCount = 200;
constexpr size_t needleDataCount   = 35;

template <class T>
void test_find_first_of(mt19937_64& gen) {
    using TD = conditional_t<sizeof(T) == 1, int, T>;
    uniform_int_distribution<TD> dis('a', 'z');
    vector<T> input_haystack;
    vector<T> input_needle;
    input_haystack.reserve(haystackDataCount);
    input_needle.reserve(needleDataCount);

    for (;;) {
        input_needle.clear();

        test_case_find_first_of(input_haystack, input_needle);
        for (size_t attempts = 0; attempts < needleDataCount; ++attempts) {
            input_needle.push_back(static_cast<T>(dis(gen)));
            test_case_find_first_of(input_haystack, input_needle);
        }

        if (input_haystack.size() == haystackDataCount) {
            break;
        }

        input_haystack.push_back(static_cast<T>(dis(gen)));
    }
}

template <class C1, class C2>
void test_find_first_of_containers() {
    C1 haystack{'m', 'e', 'o', 'w', 'C', 'A', 'T', 'S'};
    C2 needle{'R', 'S', 'T'};
    const auto result = find_first_of(haystack.begin(), haystack.end(), needle.begin(), needle.end());
    assert(result == haystack.begin() + 6);
#if _HAS_CXX20
    const auto ranges_result = ranges::find_first_of(haystack, needle);
    assert(ranges_result == haystack.begin() + 6);
#endif // _HAS_CXX20
}

template <class T>
void test_case_search(const vector<T>& input_haystack, const vector<T>& input_needle) {
    auto expected_search =
        last_known_good_search(input_haystack.begin(), input_haystack.end(), input_needle.begin(), input_needle.end());
    auto actual_search = search(input_haystack.begin(), input_haystack.end(), input_needle.begin(), input_needle.end());
    assert(expected_search == actual_search);

    auto expected_find_end = last_known_good_find_end(
        input_haystack.begin(), input_haystack.end(), input_needle.begin(), input_needle.end());
    auto actual_find_end =
        find_end(input_haystack.begin(), input_haystack.end(), input_needle.begin(), input_needle.end());
    assert(expected_find_end == actual_find_end);
#if _HAS_CXX17
    auto searcher_actual = search(
        input_haystack.begin(), input_haystack.end(), default_searcher{input_needle.begin(), input_needle.end()});
    assert(expected_search == searcher_actual);
#endif // _HAS_CXX17
#if _HAS_CXX20
    auto ranges_actual_search = ranges::search(input_haystack, input_needle);
    assert(expected_search == begin(ranges_actual_search));
    if (expected_search != input_haystack.end()) {
        assert(expected_search + static_cast<ptrdiff_t>(input_needle.size()) == end(ranges_actual_search));
    } else {
        assert(expected_search == end(ranges_actual_search));
    }

    auto ranges_actual_find_end = ranges::find_end(input_haystack, input_needle);
    assert(expected_find_end == begin(ranges_actual_find_end));
    if (expected_find_end != input_haystack.end()) {
        assert(expected_find_end + static_cast<ptrdiff_t>(input_needle.size()) == end(ranges_actual_find_end));
    } else {
        assert(expected_find_end == end(ranges_actual_find_end));
    }
#endif // _HAS_CXX20
}

template <class T>
void test_search(mt19937_64& gen) {
    using TD = conditional_t<sizeof(T) == 1, int, T>;
    uniform_int_distribution<TD> dis('0', '9');
    vector<T> input_haystack;
    vector<T> input_needle;
    vector<T> temp;
    input_haystack.reserve(haystackDataCount);
    input_needle.reserve(needleDataCount);
    temp.reserve(needleDataCount);

    for (;;) {
        input_needle.clear();

        test_case_search(input_haystack, input_needle);
        for (size_t attempts = 0; attempts < needleDataCount; ++attempts) {
            input_needle.push_back(static_cast<T>(dis(gen)));
            test_case_search(input_haystack, input_needle);

            // For large needles the chance of a match is low, so test a guaranteed match
            if (input_haystack.size() > input_needle.size() * 2) {
                uniform_int_distribution<size_t> pos_dis(0, input_haystack.size() - input_needle.size());
                const size_t pos             = pos_dis(gen);
                const auto overwritten_first = input_haystack.begin() + static_cast<ptrdiff_t>(pos);
                temp.assign(overwritten_first, overwritten_first + static_cast<ptrdiff_t>(input_needle.size()));
                copy(input_needle.begin(), input_needle.end(), overwritten_first);
                test_case_search(input_haystack, input_needle);
                copy(temp.begin(), temp.end(), overwritten_first);
            }
        }

        if (input_haystack.size() == haystackDataCount) {
            break;
        }

        input_haystack.push_back(static_cast<T>(dis(gen)));
    }
}

template <class T>
void test_min_max_element(mt19937_64& gen) {
    using Limits = numeric_limits<T>;

    uniform_int_distribution<conditional_t<sizeof(T) == 1, int, T>> dis(Limits::min(), Limits::max());

    vector<T> input;
    input.reserve(dataCount);
    test_case_min_max_element(input);
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        input.push_back(static_cast<T>(dis(gen)));
        test_case_min_max_element(input);
    }
}

void test_min_max_element_pointers(mt19937_64& gen) {
    const short arr[20]{};

    uniform_int_distribution<size_t> dis(0, size(arr) - 1);

    vector<const short*> input;
    input.reserve(dataCount);
    test_case_min_max_element(input);
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        input.push_back(arr + dis(gen));
        test_case_min_max_element(input);
    }
}

template <class ElementType, size_t VectorSize>
void test_min_max_element_special_cases() {
    constexpr size_t block_size_in_vectors  = 1 << (sizeof(ElementType) * CHAR_BIT);
    constexpr size_t block_size_in_elements = block_size_in_vectors * VectorSize;
    constexpr size_t num_blocks             = 4;
    constexpr size_t tail_size              = 13;
    constexpr size_t array_size             = num_blocks * block_size_in_elements + tail_size;
    constexpr size_t last_block_first_elem  = (num_blocks - 1) * block_size_in_elements;
    constexpr size_t last_vector_first_elem = (block_size_in_vectors - 1) * VectorSize;

    vector<ElementType> v(array_size); // not array to avoid large data on stack

    // all equal
    fill(v.begin(), v.end(), ElementType{1});
    assert(min_element(v.begin(), v.end()) == v.begin());
    assert(max_element(v.begin(), v.end()) == v.begin());
    assert(minmax_element(v.begin(), v.end()).first == v.begin());
    assert(minmax_element(v.begin(), v.end()).second == v.end() - 1);

    // same position in different blocks
    fill(v.begin(), v.end(), ElementType{1});
    for (size_t block_pos = 0; block_pos != num_blocks; ++block_pos) {
        v[block_pos * block_size_in_elements + 20 * VectorSize + 2] = 0;
        v[block_pos * block_size_in_elements + 20 * VectorSize + 5] = 0;
        v[block_pos * block_size_in_elements + 25 * VectorSize + 6] = 2;
        v[block_pos * block_size_in_elements + 25 * VectorSize + 9] = 2;
    }
    assert(min_element(v.begin(), v.end()) == v.begin() + 20 * VectorSize + 2);
    assert(max_element(v.begin(), v.end()) == v.begin() + 25 * VectorSize + 6);
    assert(minmax_element(v.begin(), v.end()).first == v.begin() + 20 * VectorSize + 2);
    assert(minmax_element(v.begin(), v.end()).second == v.begin() + last_block_first_elem + 25 * VectorSize + 9);


    // same block in different vectors
    fill(v.begin(), v.end(), ElementType{1});
    for (size_t vector_pos = 0; vector_pos != block_size_in_vectors; ++vector_pos) {
        v[2 * block_size_in_elements + vector_pos * VectorSize + 2] = 0;
        v[2 * block_size_in_elements + vector_pos * VectorSize + 5] = 0;
        v[2 * block_size_in_elements + vector_pos * VectorSize + 6] = 2;
        v[2 * block_size_in_elements + vector_pos * VectorSize + 9] = 2;
    }
    assert(min_element(v.begin(), v.end()) == v.begin() + 2 * block_size_in_elements + 2);
    assert(max_element(v.begin(), v.end()) == v.begin() + 2 * block_size_in_elements + 6);
    assert(minmax_element(v.begin(), v.end()).first == v.begin() + 2 * block_size_in_elements + 2);
    assert(minmax_element(v.begin(), v.end()).second
           == v.begin() + 2 * block_size_in_elements + last_vector_first_elem + 9);
}

// GH-6373 ARM64/ARM64EC vectorized minmax_element() family mishandles unsigned elements
void test_gh_6373() {
    // These test cases are 16 bytes, to reach the vectorization threshold.

    // In these cases, the minimum is 2^(N-1) - 1 and is located after index 0.
    test_case_min_max_element(
        vector<uint8_t>{155, 153, 248, 150, 189, 140, 247, 178, 244, 164, 226, 214, 239, 215, 176, 127});
    test_case_min_max_element(vector<uint16_t>{0x8011, 0x8022, 0x8033, 0x8044, 0x8055, 0x8066, 0x8077, 0x7FFF});
    test_case_min_max_element(vector<uint32_t>{0x8000'0011UL, 0x8000'0022UL, 0x8000'0033UL, 0x7FFF'FFFFUL});
    test_case_min_max_element(vector<uint64_t>{0x8000'0000'0000'0011ULL, 0x7FFF'FFFF'FFFF'FFFFULL});

    // In these cases, the maximum is 2^(N-1) and is located after index 0.
    test_case_min_max_element(vector<uint8_t>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 128});
    test_case_min_max_element(vector<uint16_t>{1, 2, 3, 4, 5, 6, 7, 0x8000});
    test_case_min_max_element(vector<uint32_t>{1, 2, 3, 0x8000'0000UL});
    test_case_min_max_element(vector<uint64_t>{1, 0x8000'0000'0000'0000ULL});

    {
        // This is an extra test case to exercise an additional failure mode that was resolved by the same fix.
        // For uint8_t, _Max_portion_byte_size = _Portion_max * _Vec_size = 256 * 16 = 4096.
        // This test case has 4112 = 4096 + 16 bytes, which is a max portion followed by a single vector.
        // The scenario is when all of the first 4096 bytes are >= 128, then any of the last 16 bytes are < 128.
        vector<uint8_t> v(4112, 200);
        v[1729] = 222;
        v[3000] = 222;
        v[4100] = 11;
        v[4105] = 11;
        test_case_min_max_element(v);
    }
}

// GH-6520 <algorithm>: x64 AVX2 vectorized minmax_element() family returns incorrect results
void test_gh_6520() {
    constexpr size_t prefix_size = 8192 * 2; // For 1-byte elements, AVX2 uses 8192-byte portions; use 2 portions here.
    static constexpr array<uint8_t, 12> tail = {'o', 'f', 'l', 'u', 'f', 'f', 'y', 'k', 'i', 't', 't', 'y'};
    // The tail size is important. It must be smaller than AVX2's 256-bit (32-byte) vector size.
    // The tail size must also be a multiple of 4 because we want to exercise the vectorized tail code.
    // The tail is consumed in 32-bit (4-byte) chunks; any remaining bytes are processed by the scalar loop.

    // Form v as:
    // a prefix of alternating 'p' and 's', followed by
    // a tail where 'f' is smallest and 'y' is largest.

    // The prefix's contents don't matter, as long as it doesn't contain v's minimum or maximum values.
    // The tail contains multiple smallest and largest elements, so we can distinguish first from last occurrences.

    vector<uint8_t> v(prefix_size + tail.size());
    for (size_t i = 0; i < prefix_size; ++i) {
        v[i] = (i % 2 == 0) ? 'p' : 's';
    }
    copy(tail.begin(), tail.end(), v.begin() + prefix_size);

    const auto mn_mx   = minmax_element(v.cbegin(), v.cend());
    const auto mn_only = min_element(v.cbegin(), v.cend());
    const auto mx_only = max_element(v.cbegin(), v.cend());
    const auto v_tail  = v.cbegin() + prefix_size;

    assert(mn_mx.first == v_tail + 1);
    assert(*mn_mx.first == 'f');
    assert(mn_mx.second == v_tail + 11); // last largest
    assert(*mn_mx.second == 'y');
    assert(mn_only == v_tail + 1);
    assert(*mn_only == 'f');
    assert(mx_only == v_tail + 6); // first largest
    assert(*mx_only == 'y');
}

template <class T>
void test_is_sorted_until(mt19937_64& gen) {
    using Limits = numeric_limits<T>;

    uniform_int_distribution<conditional_t<sizeof(T) == 1, int, T>> dis(Limits::min(), Limits::max());

    vector<T> original_input;
    vector<T> input;
    original_input.reserve(dataCount);
    input.reserve(dataCount);

    test_case_is_sorted_until(input, less<>{});
    test_case_is_sorted_until(input, greater<>{});

    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        original_input.push_back(static_cast<T>(dis(gen)));
        input = original_input;

        uniform_int_distribution<ptrdiff_t> pos_dis{0, static_cast<ptrdiff_t>(input.size() - 1)};
        auto it = input.begin() + pos_dis(gen);

        sort(input.begin(), it, less<>{});
        test_case_is_sorted_until(input, less<>{});

        reverse(input.begin(), it);
        test_case_is_sorted_until(input, greater<>{});
    }
}

#if _HAS_CXX17
template <class InIt1, class InIt2>
bool last_known_good_includes(InIt1 first1, InIt1 last1, InIt2 first2, InIt2 last2) {
    while (first2 != last2) {
        if (first1 == last1 || *first2 < *first1) {
            return false;
        }

        if (!(*first1 < *first2)) {
            ++first2;
        }

        ++first1;
    }

    return true;
}

template <class T>
void test_case_includes(const vector<T>& hay, const vector<T>& needle) {
    const bool expected = last_known_good_includes(hay.begin(), hay.end(), needle.begin(), needle.end());
    const bool actual   = includes(hay.begin(), hay.end(), needle.begin(), needle.end());
    assert(expected == actual);
#if _HAS_CXX20
    const bool actual_r = ranges::includes(hay, needle);
    assert(expected == actual_r);
#endif // _HAS_CXX20
}

template <class T>
void test_includes(mt19937_64& gen) {
    using Limits = numeric_limits<T>;

    uniform_int_distribution<conditional_t<sizeof(T) == 1, int, T>> dis(Limits::min(), Limits::max());

    vector<T> sorted_random_data(dataCount);
    generate(sorted_random_data.begin(), sorted_random_data.end(), [&dis, &gen] { return static_cast<T>(dis(gen)); });
    sort(sorted_random_data.begin(), sorted_random_data.end());

    vector<T> hay;
    vector<T> needle;
    hay.reserve(dataCount);
    needle.reserve(dataCount + 1);

    test_case_includes(hay, needle);

    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        hay.push_back(sorted_random_data[attempts]);

        uniform_int_distribution<size_t> len_dis(0, hay.size());

        for (size_t needle_length = 0; needle_length < 4; ++needle_length) {
            needle.resize(len_dis(gen));
            sample(hay.begin(), hay.end(), needle.begin(), needle.size(), gen);
            test_case_includes(hay, needle);

            // Look for an additional random element, typically (but not always) resulting in a negative test.
            needle.push_back(static_cast<T>(dis(gen)));
            sort(needle.begin(), needle.end());
            test_case_includes(hay, needle);
        }
    }
}
#endif // _HAS_CXX17

template <class FwdIt, class T>
void last_known_good_replace(FwdIt first, FwdIt last, const T old_val, const T new_val) {
    for (; first != last; ++first) {
        if (*first == old_val) {
            *first = new_val;
        }
    }
}

template <class FwdIt, class OutIt, class T>
void last_known_good_replace_copy(FwdIt first, FwdIt last, OutIt dest, const T old_val, const T new_val) {
    for (; first != last; ++first, ++dest) {
        if (*first == old_val) {
            *dest = new_val;
        } else {
            *dest = *first;
        }
    }
}

template <class T>
void test_case_replace(vector<T>& in_out_expected, vector<T>& in_out_actual, vector<T>& in_out_actual_r,
    const T old_val, const T new_val) {
    replace(in_out_actual.begin(), in_out_actual.end(), old_val, new_val);
    last_known_good_replace(in_out_expected.begin(), in_out_expected.end(), old_val, new_val);
    assert(in_out_expected == in_out_actual);

#if _HAS_CXX20
    ranges::replace(in_out_actual_r, old_val, new_val);
    assert(in_out_expected == in_out_actual_r);
#else // ^^^ _HAS_CXX20 / !_HAS_CXX20 vvv
    (void) in_out_actual_r;
#endif // ^^^ !_HAS_CXX20 ^^^
}

template <class T>
void test_case_replace_copy(const vector<T>& input, vector<T>& out_expected, vector<T>& out_actual,
    vector<T>& out_actual_r, const T old_val, const T new_val) {

    replace_copy(input.begin(), input.end(), out_actual.begin(), old_val, new_val);
    last_known_good_replace_copy(input.begin(), input.end(), out_expected.begin(), old_val, new_val);
    assert(out_expected == out_actual);

#if _HAS_CXX20
    ranges::replace_copy(input, out_actual_r.begin(), old_val, new_val);
    assert(out_expected == out_actual_r);
#else // ^^^ _HAS_CXX20 / !_HAS_CXX20 vvv
    (void) out_actual_r;
#endif // ^^^ !_HAS_CXX20 ^^^
}

template <class T>
void test_replace(mt19937_64& gen) {
#if defined(_M_ARM64)
    // For ARM64, replace() is always vectorized.
    constexpr bool replace_is_vectorized = true;
#else
    // For x64/x86, replace() is vectorized for 4 and 8 bytes only.
    constexpr bool replace_is_vectorized = sizeof(T) >= 4;
#endif

    using TD = conditional_t<sizeof(T) == 1, int, T>;
    uniform_int_distribution<TD> dis(0, 9);

    vector<T> source;
    vector<T> out_expected;
    vector<T> out_actual;
    vector<T> out_actual_r;
    vector<T> in_out_expected;
    vector<T> in_out_actual;
    vector<T> in_out_actual_r;

    for (const auto& v : {&source, &out_expected, &out_actual, &out_actual_r}) {
        v->reserve(dataCount);
    }

    if constexpr (replace_is_vectorized) {
        for (const auto& v : {&in_out_expected, &in_out_actual, &in_out_actual_r}) {
            v->reserve(dataCount);
        }
    }

    {
        const T old_val = static_cast<T>(dis(gen));
        const T new_val = static_cast<T>(dis(gen));

        if constexpr (replace_is_vectorized) {
            test_case_replace(in_out_expected, in_out_actual, in_out_actual_r, old_val, new_val);
        }
        test_case_replace_copy(source, out_expected, out_actual, out_actual_r, old_val, new_val);
    }

    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        source.push_back(static_cast<T>(dis(gen)));
        const T old_val = static_cast<T>(dis(gen));
        const T new_val = static_cast<T>(dis(gen));

        for (const auto& v : {&in_out_expected, &in_out_actual, &in_out_actual_r}) {
            *v = source;
        }

        for (const auto& v : {&out_expected, &out_actual, &out_actual_r}) {
            v->assign(source.size(), T{0});
        }

        if constexpr (replace_is_vectorized) {
            test_case_replace(in_out_expected, in_out_actual, in_out_actual_r, old_val, new_val);
        }
        test_case_replace_copy(source, out_expected, out_actual, out_actual_r, old_val, new_val);
    }
}

template <class BidIt>
void last_known_good_reverse(BidIt first, BidIt last) {
    for (; first != last && first != --last; ++first) {
        iter_swap(first, last);
    }
}

template <class T>
void test_case_reverse(vector<T>& actual, vector<T>& expected) {
    expected = actual;
    last_known_good_reverse(expected.begin(), expected.end());
    reverse(actual.begin(), actual.end());
    assert(expected == actual);
}

template <class T>
void test_reverse(mt19937_64& gen) {
    vector<T> actual;
    vector<T> expected;
    actual.reserve(dataCount);
    expected.reserve(dataCount);
    test_case_reverse(actual, expected);
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        actual.push_back(static_cast<T>(gen())); // intentionally narrows
        test_case_reverse(actual, expected);
    }
}

template <class T>
void test_case_reverse_copy(vector<T>& input) {
    auto expected = input;
    last_known_good_reverse(expected.begin(), expected.end());
    vector<T> output(input.size(), T{});
    assert(reverse_copy(input.begin(), input.end(), output.begin()) == output.end());
    assert(expected == output);
}

template <class T>
void test_reverse_copy(mt19937_64& gen) {
    vector<T> input;
    input.reserve(dataCount);
    test_case_reverse_copy(input);
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        input.push_back(static_cast<T>(gen())); // intentionally narrows
        test_case_reverse_copy(input);
    }
}

template <class RanIt>
void last_known_good_rotate(
    RanIt first, RanIt mid, RanIt last, vector<typename iterator_traits<RanIt>::value_type>& tmp) {
    const auto size_left  = mid - first;
    const auto size_right = last - mid;
    if (size_left <= size_right) {
        tmp.assign(first, mid);
        move_backward(mid, last, last - size_left);
        move(tmp.begin(), tmp.end(), last - size_left);
    } else {
        tmp.assign(mid, last);
        move(first, mid, first + size_right);
        move(tmp.begin(), tmp.end(), first);
    }
}

template <class T>
void test_case_rotate(
    vector<T>& actual, vector<T>& actual_r, vector<T>& expected, const ptrdiff_t pos, vector<T>& tmp) {
    const ptrdiff_t shift = static_cast<ptrdiff_t>(expected.size()) - pos;
    last_known_good_rotate(expected.begin(), expected.begin() + pos, expected.end(), tmp);
    const auto it = rotate(actual.begin(), actual.begin() + pos, actual.end());
    assert(expected == actual);
    assert(it == actual.begin() + shift);
#if _HAS_CXX20
    const auto rng = ranges::rotate(actual_r.begin(), actual_r.begin() + pos, actual_r.end());
    assert(expected == actual_r);
    assert(begin(rng) == actual_r.begin() + shift);
    assert(end(rng) == actual_r.end());
#else // ^^^ _HAS_CXX20 / !_HAS_CXX20 vvv
    (void) actual_r;
#endif // ^^^ !_HAS_CXX20 ^^^
}

template <class T>
void test_rotate(mt19937_64& gen, const size_t data_count = dataCount) {
    vector<T> actual;
    vector<T> actual_r;
    vector<T> expected;
    vector<T> tmp;
    actual.reserve(data_count);
    actual_r.reserve(data_count);
    expected.reserve(data_count);
    tmp.reserve(data_count);
    test_case_rotate(actual, actual_r, expected, 0, tmp);
    for (size_t attempts = 0; attempts < data_count; ++attempts) {
        const T val = static_cast<T>(gen()); // intentionally narrows
        actual.push_back(val);
        actual_r.push_back(val);
        expected.push_back(val);

        uniform_int_distribution<ptrdiff_t> dis_pos(0, static_cast<ptrdiff_t>(attempts) + 1);

        for (size_t pos_count = 0; pos_count != 5; ++pos_count) {
            test_case_rotate(actual, actual_r, expected, dis_pos(gen), tmp);
        }
    }
}

template <class FwdIt1, class FwdIt2>
FwdIt2 last_known_good_swap_ranges(FwdIt1 first1, const FwdIt1 last1, FwdIt2 dest) {
    for (; first1 != last1; ++first1, ++dest) {
        iter_swap(first1, dest);
    }

    return dest;
}

template <class FwdIt, class T>
FwdIt last_known_good_remove(FwdIt first, FwdIt last, T val) {
    FwdIt dest = first;

    while (first != last) {
        if (*first != val) {
            *dest = *first;
            ++dest;
        }

        ++first;
    }

    return dest;
}

template <class InIt, class OutIt, class T>
OutIt last_known_good_remove_copy(InIt first, InIt last, OutIt dest, T val) {
    while (first != last) {
        if (*first != val) {
            *dest = *first;
            ++dest;
        }

        ++first;
    }

    return dest;
}

template <class T>
void test_case_remove(vector<T>& in_out_expected, vector<T>& in_out_actual, vector<T>& in_out_actual_r, const T val) {
    auto rem_expected = last_known_good_remove(in_out_expected.begin(), in_out_expected.end(), val);
    auto rem_actual   = remove(in_out_actual.begin(), in_out_actual.end(), val);
    assert(equal(in_out_expected.begin(), rem_expected, in_out_actual.begin(), rem_actual));

#if _HAS_CXX20
    auto rem_actual_r = ranges::remove(in_out_actual_r, val);
    assert(equal(in_out_expected.begin(), rem_expected, begin(in_out_actual_r), begin(rem_actual_r)));
    assert(end(rem_actual_r) == in_out_actual_r.end());
#else // ^^^ _HAS_CXX20 / !_HAS_CXX20 vvv
    (void) in_out_actual_r;
#endif // ^^^ !_HAS_CXX20 ^^^
}

template <class T>
void test_case_remove_copy(
    const vector<T>& source, vector<T>& out_expected, vector<T>& out_actual, vector<T>& out_actual_r, const T val) {
    auto rem_expected = last_known_good_remove_copy(source.begin(), source.end(), out_expected.begin(), val);
    auto rem_actual   = remove_copy(source.begin(), source.end(), out_actual.begin(), val);
    assert(equal(out_expected.begin(), rem_expected, out_actual.begin(), rem_actual));
    assert(equal(rem_expected, out_expected.end(), rem_actual, out_actual.end()));

#if _HAS_CXX20
    auto rem_actual_r = ranges::remove_copy(source, out_actual_r.begin(), val);
    assert(equal(out_expected.begin(), rem_expected, out_actual_r.begin(), rem_actual_r.out));
    assert(equal(rem_expected, out_expected.end(), rem_actual_r.out, out_actual_r.end()));
    assert(rem_actual_r.in == source.end());
#else // ^^^ _HAS_CXX20 / !_HAS_CXX20 vvv
    (void) out_actual_r;
#endif // ^^^ !_HAS_CXX20 ^^^
}

template <class T>
void test_remove(mt19937_64& gen) {
    using TD = conditional_t<sizeof(T) == 1, int, T>;
    binomial_distribution<TD> dis(10);

    vector<T> source;
    vector<T> out_expected;
    vector<T> out_actual;
    vector<T> out_actual_r;
    vector<T> in_out_expected;
    vector<T> in_out_actual;
    vector<T> in_out_actual_r;

    for (const auto& v :
        {&source, &in_out_expected, &in_out_actual, &in_out_actual_r, &out_expected, &out_actual, &out_actual_r}) {
        v->reserve(dataCount);
    }

    test_case_remove(in_out_expected, in_out_actual, in_out_actual_r, static_cast<T>(dis(gen)));
    test_case_remove_copy(source, out_expected, out_actual, out_actual_r, static_cast<T>(dis(gen)));

    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        source.push_back(static_cast<T>(dis(gen)));

        for (const auto& v : {&in_out_expected, &in_out_actual, &in_out_actual_r}) {
            *v = source;
        }

        for (const auto& v : {&out_expected, &out_actual, &out_actual_r}) {
            v->assign(source.size(), T{0});
        }

        test_case_remove(in_out_expected, in_out_actual, in_out_actual_r, static_cast<T>(dis(gen)));
        test_case_remove_copy(source, out_expected, out_actual, out_actual_r, static_cast<T>(dis(gen)));
    }
}

template <class FwdIt>
FwdIt last_known_good_unique(FwdIt first, FwdIt last) {
    if (first == last) {
        return first;
    }

    FwdIt dest = first;
    ++first;

    while (first != last) {
        if (*first != *dest) {
            ++dest;
            *dest = *first;
        }

        ++first;
    }

    ++dest;
    return dest;
}

template <class FwdItIn, class FwdItOut>
FwdItOut last_known_good_unique_copy(FwdItIn first, FwdItIn last, FwdItOut dest) {
    if (first == last) {
        return dest;
    }

    *dest = *first;
    ++first;

    while (first != last) {
        if (*first != *dest) {
            ++dest;
            *dest = *first;
        }

        ++first;
    }

    ++dest;
    return dest;
}

template <class T>
void test_case_unique(vector<T>& in_out_expected, vector<T>& in_out_actual, vector<T>& in_out_actual_r) {
    auto un_expected = last_known_good_unique(in_out_expected.begin(), in_out_expected.end());
    auto un_actual   = unique(in_out_actual.begin(), in_out_actual.end());
    assert(equal(in_out_expected.begin(), un_expected, in_out_actual.begin(), un_actual));

#if _HAS_CXX20
    auto un_actual_r = ranges::unique(in_out_actual_r);
    assert(equal(in_out_expected.begin(), un_expected, begin(in_out_actual_r), begin(un_actual_r)));
    assert(end(un_actual_r) == in_out_actual_r.end());
#else // ^^^ _HAS_CXX20 / !_HAS_CXX20 vvv
    (void) in_out_actual_r;
#endif // ^^^ !_HAS_CXX20 ^^^
}

template <class T>
void test_case_unique_copy(
    const vector<T>& source, vector<T>& out_expected, vector<T>& out_actual, vector<T>& out_actual_r) {
    auto un_expected = last_known_good_unique_copy(source.begin(), source.end(), out_expected.begin());
    auto un_actual   = unique_copy(source.begin(), source.end(), out_actual.begin());
    assert(equal(out_expected.begin(), un_expected, out_actual.begin(), un_actual));
    assert(equal(un_expected, out_expected.end(), un_actual, out_actual.end()));

#if _HAS_CXX20
    auto un_actual_r = ranges::unique_copy(source, out_actual_r.begin());
    assert(equal(out_expected.begin(), un_expected, out_actual_r.begin(), un_actual_r.out));
    assert(equal(un_expected, out_expected.end(), un_actual_r.out, out_actual_r.end()));
    assert(un_actual_r.in == source.end());
#else // ^^^ _HAS_CXX20 / !_HAS_CXX20 vvv
    (void) out_actual_r;
#endif // ^^^ !_HAS_CXX20 ^^^
}

template <class T>
void test_unique(mt19937_64& gen) {
    constexpr int number_of_values = 5;

    struct unused_t {};

    conditional_t<is_pointer_v<T>, array<remove_pointer_t<T>, number_of_values>, unused_t> ptr_val_array{};

    using TD = conditional_t<sizeof(T) == 1 || is_pointer_v<T>, int, T>;
    binomial_distribution<TD> dis(number_of_values);

    vector<T> source;
    vector<T> out_expected;
    vector<T> out_actual;
    vector<T> out_actual_r;
    vector<T> in_out_expected;
    vector<T> in_out_actual;
    vector<T> in_out_actual_r;

    for (const auto& v :
        {&source, &in_out_expected, &in_out_actual, &in_out_actual_r, &out_expected, &out_actual, &out_actual_r}) {
        v->reserve(dataCount);
    }

    test_case_unique(in_out_expected, in_out_actual, in_out_actual_r);
    test_case_unique_copy(source, out_expected, out_actual, out_actual_r);
    for (size_t attempts = 0; attempts < dataCount; ++attempts) {
        if constexpr (is_pointer_v<T>) {
            source.push_back(ptr_val_array.data() + dis(gen));
        } else {
            source.push_back(static_cast<T>(dis(gen)));
        }

        for (const auto& v : {&in_out_expected, &in_out_actual, &in_out_actual_r}) {
            *v = source;
        }

        for (const auto& v : {&out_expected, &out_actual, &out_actual_r}) {
            v->assign(source.size(), T{0});
        }

        test_case_unique(in_out_expected, in_out_actual, in_out_actual_r);
        test_case_unique_copy(source, out_expected, out_actual, out_actual_r);
    }
}

template <class T>
void test_swap_ranges(mt19937_64& gen) {
    const auto fn = [&]() { return static_cast<T>(gen()); };
    vector<T> left(dataCount);
    vector<T> right(dataCount);
    generate(left.begin(), left.end(), fn);
    generate(right.begin(), right.end(), fn);

    auto leftCopy  = left;
    auto rightCopy = right;

    for (ptrdiff_t attempts = 0; attempts < static_cast<ptrdiff_t>(dataCount); ++attempts) {
        assert(right.begin() + attempts == swap_ranges(left.begin(), left.begin() + attempts, right.begin()));
        last_known_good_swap_ranges(leftCopy.begin(), leftCopy.begin() + attempts, rightCopy.begin());
        assert(left == leftCopy);
        assert(right == rightCopy);

        // also test unaligned input
        const auto endOffset = min(static_cast<ptrdiff_t>(dataCount), attempts + 1);
        assert(
            right.begin() + (endOffset - 1) == swap_ranges(left.begin() + 1, left.begin() + endOffset, right.begin()));
        last_known_good_swap_ranges(leftCopy.begin() + 1, leftCopy.begin() + endOffset, rightCopy.begin());
        assert(left == leftCopy);
        assert(right == rightCopy);
    }
}

// GH-2683 "std::swap of arrays, why is there no specialization for trivial types"
template <class T, size_t N>
void test_swap_arrays(mt19937_64& gen) {
    const auto fn = [&]() { return static_cast<T>(gen()); };
    T left[N];
    T right[N];
    generate(begin(left), end(left), fn);
    generate(begin(right), end(right), fn);

    const vector<T> origLeft(begin(left), end(left));
    const vector<T> origRight(begin(right), end(right));

    swap(left, right);

    assert(equal(begin(left), end(left), origRight.begin(), origRight.end()));
    assert(equal(begin(right), end(right), origLeft.begin(), origLeft.end()));

#if _HAS_CXX20
    ranges::swap(left, right);

    assert(equal(begin(left), end(left), origLeft.begin(), origLeft.end()));
    assert(equal(begin(right), end(right), origRight.begin(), origRight.end()));
#endif // _HAS_CXX20
}

template <class UnderlyingIt>
struct forward_iter_adaptor {
    using iterator_category = forward_iterator_tag;
    using reference         = typename UnderlyingIt::reference;
    using value_type        = typename UnderlyingIt::value_type;
    using pointer           = typename UnderlyingIt::pointer;
    using difference_type   = ptrdiff_t;

    constexpr forward_iter_adaptor() : ptr{} {}
    constexpr explicit forward_iter_adaptor(const UnderlyingIt ptr_) : ptr(ptr_) {}

    constexpr reference operator*() const {
        return *ptr;
    }
    constexpr pointer operator->() const {
        return ptr;
    }
    constexpr forward_iter_adaptor& operator++() {
        ++ptr;
        return *this;
    }
    constexpr forward_iter_adaptor operator++(int) {
        forward_iter_adaptor old = *this;
        ++ptr;
        return old;
    }
    constexpr bool operator==(const forward_iter_adaptor& o) const {
        return ptr == o.ptr;
    }
    constexpr bool operator!=(const forward_iter_adaptor& o) const {
        return ptr != o.ptr;
    }

    UnderlyingIt ptr;
};

template <class FwdIt, class T>
auto last_known_good_search_n(FwdIt first, const FwdIt last, const size_t count, const T val) {
    // Deliberately using simple approach, not smart bidi/random iterators "check from the other end" stuff
    if (count == 0) {
        return first;
    }

    size_t found = 0;
    FwdIt match{};
    for (; first != last; ++first) {
        if (*first == val) {
            ++found;
            if (found == 1) {
                match = first;
            }

            if (found == count) {
                return match;
            }
        } else {
            found = 0;
        }
    }
    return last;
}

template <bool forward_only_iterators, class It, class T>
void test_case_search_n(const It first, const It last, const size_t count, const T val) {
    if constexpr (forward_only_iterators) {
        using iter_type = forward_iter_adaptor<It>;
        test_case_search_n<false>(iter_type(first), iter_type(last), count, val);
    } else {
        const auto expected = last_known_good_search_n(first, last, count, val);
        const auto actual   = search_n(first, last, count, val);
        assert(expected == actual);

#if _HAS_CXX20
        const auto ranges_actual = ranges::search_n(first, last, static_cast<ptrdiff_t>(count), val);
        assert(expected == begin(ranges_actual));
        if (expected == last) {
            assert(end(ranges_actual) == last);
        } else {
            assert(distance(expected, end(ranges_actual)) == static_cast<ptrdiff_t>(count));
        }
#endif // _HAS_CXX20
    }
}

template <class T, bool forward_only_iterators = false>
void test_search_n(mt19937_64& gen) {
    constexpr size_t countBound    = 70;
    constexpr size_t countTrials   = 10;
    constexpr size_t patternTrials = 2;
    using TD                       = conditional_t<sizeof(T) == 1, int, T>;
    uniform_int_distribution<TD> dis((numeric_limits<T>::min)(), (numeric_limits<T>::max)());
    vector<T> input_src;
    vector<T> input;
    input_src.reserve(dataCount);
    input.reserve(dataCount);

    vector<size_t> count_vec(countBound);
    iota(count_vec.begin(), count_vec.end(), size_t{0});

    for (;;) {
        shuffle(count_vec.begin(), count_vec.end(), gen); // shuffle before each round of trials

        for (size_t trial = 0; trial != countTrials; ++trial) {
            assert(trial < count_vec.size());
            const size_t count = count_vec[trial]; // sample a value in [0, countBound) without reuse

            input = input_src;

            const T val = static_cast<T>(dis(gen));

            test_case_search_n<forward_only_iterators>(input.begin(), input.end(), count, val);

            if (input.empty()) {
                continue;
            }

            binomial_distribution<size_t> pattern_length_dis(count * 2, 0.5);
            uniform_int_distribution<size_t> pos_dis(0, input.size() - 1);

            for (size_t pattern = 0; pattern != patternTrials; ++pattern) {
                const size_t pattern_length = pattern_length_dis(gen);
                const size_t pattern_pos    = pos_dis(gen);

                if (pattern_length + pattern_pos <= input.size()) {
                    fill_n(input.begin() + static_cast<ptrdiff_t>(pattern_pos), pattern_length, val);

                    test_case_search_n<forward_only_iterators>(input.begin(), input.end(), count, val);
                }
            }
        }

        if (input.size() == dataCount) {
            break;
        }

        input_src.push_back(static_cast<T>(dis(gen)));
    }
}

template <class FwdIt>
auto last_known_good_mismatch(FwdIt first1, FwdIt last1, FwdIt first2, FwdIt last2) {
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (*first1 != *first2) {
            break;
        }
    }

    return make_pair(first1, first2);
}

template <class FwdIt>
bool last_known_good_lex_compare(pair<FwdIt, FwdIt> expected_mismatch, FwdIt last1, FwdIt last2) {
    if (expected_mismatch.second == last2) {
        return false;
    } else if (expected_mismatch.first == last1) {
        return true;
    } else if (*expected_mismatch.first < *expected_mismatch.second) {
        return true;
    } else {
        assert(*expected_mismatch.second < *expected_mismatch.first);
        return false;
    }
}

#if _HAS_CXX20
template <class FwdIt>
auto last_known_good_lex_compare_3way(pair<FwdIt, FwdIt> expected_mismatch, FwdIt last1, FwdIt last2) {
    if (expected_mismatch.second == last2) {
        if (expected_mismatch.first == last1) {
            return strong_ordering::equal;
        } else {
            return strong_ordering::greater;
        }
    } else if (expected_mismatch.first == last1) {
        return strong_ordering::less;
    } else {
        auto order = *expected_mismatch.first <=> *expected_mismatch.second;
        assert(order != 0);
        return order;
    }
}
#endif // _HAS_CXX20

template <class T>
auto test_case_mismatch_only(const vector<T>& a, const vector<T>& b) {
    auto expected_mismatch = last_known_good_mismatch(a.begin(), a.end(), b.begin(), b.end());
    auto actual_mismatch   = mismatch(a.begin(), a.end(), b.begin(), b.end());
    assert(expected_mismatch == actual_mismatch);

#if _HAS_CXX20
    auto ranges_actual_mismatch = ranges::mismatch(a, b);
    assert(get<0>(expected_mismatch) == ranges_actual_mismatch.in1);
    assert(get<1>(expected_mismatch) == ranges_actual_mismatch.in2);
#endif // _HAS_CXX20
    return expected_mismatch;
}

template <class T>
void test_case_mismatch_and_lex_compare_family(const vector<T>& a, const vector<T>& b) {
    auto expected_mismatch = test_case_mismatch_only(a, b);

    auto expected_lex = last_known_good_lex_compare(expected_mismatch, a.end(), b.end());
    auto actual_lex   = lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
    assert(expected_lex == actual_lex);

#if _HAS_CXX20
    auto ranges_actual_lex = ranges::lexicographical_compare(a, b);
    assert(expected_lex == ranges_actual_lex);

    auto expected_lex_3way = last_known_good_lex_compare_3way(expected_mismatch, a.end(), b.end());
    auto actual_lex_3way   = lexicographical_compare_three_way(a.begin(), a.end(), b.begin(), b.end());
    assert(expected_lex_3way == actual_lex_3way);
#endif // _HAS_CXX20
}

template <class T>
void test_mismatch_and_lex_compare_family(mt19937_64& gen) {
    constexpr size_t shrinkCount   = 4;
    constexpr size_t mismatchCount = 10;
    using TD                       = conditional_t<sizeof(T) == 1, int, T>;
    uniform_int_distribution<TD> dis('a', 'z');
    vector<T> input_a;
    vector<T> input_b;
    input_a.reserve(dataCount);
    input_b.reserve(dataCount);

    for (;;) {
        // equal
        test_case_mismatch_and_lex_compare_family(input_a, input_b);

        // different sizes
        for (size_t i = 0; i != shrinkCount && !input_b.empty(); ++i) {
            input_b.pop_back();
            test_case_mismatch_and_lex_compare_family(input_a, input_b);
            test_case_mismatch_and_lex_compare_family(input_b, input_a);
        }

        // actual mismatch (or maybe not, depending on random)
        if (!input_b.empty()) {
            uniform_int_distribution<size_t> mismatch_dis(0, input_a.size() - 1);

            for (size_t attempts = 0; attempts < mismatchCount; ++attempts) {
                const size_t possible_mismatch_pos = mismatch_dis(gen);
                input_a[possible_mismatch_pos]     = static_cast<T>(dis(gen));
                test_case_mismatch_and_lex_compare_family(input_a, input_b);
                test_case_mismatch_and_lex_compare_family(input_b, input_a);
            }
        }

        if (input_a.size() == dataCount) {
            break;
        }

        input_a.push_back(static_cast<T>(dis(gen)));
        input_b = input_a;
    }
}

#if _HAS_CXX20
template <class T>
struct triplet {
    T x;
    T y;
    T z;

    bool operator==(const triplet&) const = default;
};

template <class T>
void test_mismatch_only_triplets(mt19937_64& gen) {
    constexpr size_t shrinkCount   = 4;
    constexpr size_t mismatchCount = 10;
    using TD                       = conditional_t<sizeof(T) == 1, int, T>;
    uniform_int_distribution<TD> dis('a', 'z');
    vector<triplet<T>> input_a;
    vector<triplet<T>> input_b;
    input_a.reserve(dataCount);
    input_b.reserve(dataCount);

    for (;;) {
        // equal
        test_case_mismatch_only(input_a, input_b);

        // different sizes
        for (size_t i = 0; i != shrinkCount && !input_b.empty(); ++i) {
            input_b.pop_back();
            test_case_mismatch_only(input_a, input_b);
            test_case_mismatch_only(input_b, input_a);
        }

        // actual mismatch (or maybe not, depending on random)
        if (!input_b.empty()) {
            uniform_int_distribution<size_t> mismatch_dis(0, input_a.size() - 1);

            for (size_t attempts = 0; attempts < mismatchCount; ++attempts) {
                const size_t possible_mismatch_pos = mismatch_dis(gen);
                input_a[possible_mismatch_pos].x   = static_cast<T>(dis(gen));
                input_a[possible_mismatch_pos].y   = static_cast<T>(dis(gen));
                input_a[possible_mismatch_pos].z   = static_cast<T>(dis(gen));
                test_case_mismatch_only(input_a, input_b);
                test_case_mismatch_only(input_b, input_a);
            }
        }

        if (input_a.size() == dataCount) {
            break;
        }

        input_a.emplace_back();
        input_a.back().x = static_cast<T>(dis(gen));
        input_a.back().y = static_cast<T>(dis(gen));
        input_a.back().z = static_cast<T>(dis(gen));
        input_b          = input_a;
    }
}
#endif // _HAS_CXX20

template <class C1, class C2>
void test_mismatch_and_lex_compare_family_containers() {
    C1 a{'m', 'e', 'o', 'w', ' ', 'C', 'A', 'T', 'S'};
    C2 b{'m', 'e', 'o', 'w', ' ', 'K', 'I', 'T', 'T', 'E', 'N', 'S'};

    const auto result_mismatch_4 = mismatch(a.begin(), a.end(), b.begin(), b.end());
    const auto result_mismatch_3 = mismatch(a.begin(), a.end(), b.begin());
    assert(get<0>(result_mismatch_4) == a.begin() + 5);
    assert(get<1>(result_mismatch_4) == b.begin() + 5);
    assert(get<0>(result_mismatch_3) == a.begin() + 5);
    assert(get<1>(result_mismatch_3) == b.begin() + 5);

    const auto result_lex = lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
    assert(result_lex == true);

#if _HAS_CXX20
    const auto result_mismatch_r = ranges::mismatch(a, b);
    assert(result_mismatch_r.in1 == a.begin() + 5);
    assert(result_mismatch_r.in2 == b.begin() + 5);

    const auto result_lex_r = ranges::lexicographical_compare(a, b);
    assert(result_lex_r == true);

    const auto result_lex_3way = lexicographical_compare_three_way(a.begin(), a.end(), b.begin(), b.end());
    assert(result_lex_3way == strong_ordering::less);
#endif // _HAS_CXX20
}

namespace test_mismatch_sizes_and_alignments {
    constexpr size_t range     = 33;
    constexpr size_t alignment = 32;

#pragma pack(push, 1)
    template <class T, size_t Size, size_t PadSize>
    struct with_pad {
        char p[PadSize];
        T v[Size];
    };
#pragma pack(pop)

    template <class T, size_t Size, size_t PadSize>
    char stack_array_various_alignments_impl() {
#ifdef __clang__
#if __has_feature(undefined_behavior_sanitizer)
#define TESTING_UBSAN
#endif
#endif

#ifdef TESTING_UBSAN
        // Avoid testing misaligned inputs, which UBSan would reject.
#else // ^^^ UBSan / no UBSan vvv
        with_pad<T, Size + 1, PadSize + 1> a = {};
        with_pad<T, Size + 1, PadSize + 1> b = {};
        assert(mismatch(begin(a.v), end(a.v), begin(b.v), end(b.v)) == make_pair(end(a.v), end(b.v)));
#endif // ^^^ no UBSan ^^^
        return 0;
    }

    template <class T, size_t Size, size_t... PadSizes>
    void stack_array_various_alignments(index_sequence<PadSizes...>) {
        char ignored[] = {stack_array_various_alignments_impl<T, Size, PadSizes>()...};
        (void) ignored;
    }

    template <class T, size_t Size>
    char stack_array_impl() {
        T a[Size + 1] = {};
        T b[Size + 1] = {};
        assert(mismatch(begin(a), end(a), begin(b), end(b)) == make_pair(end(a), end(b)));
        stack_array_various_alignments<T, Size>(make_index_sequence<alignment>{});
        return 0;
    }

    template <class T, size_t... Sizes>
    void stack_array(index_sequence<Sizes...>) {
        char ignored[] = {stack_array_impl<T, Sizes>()...};
        (void) ignored;
    }

    template <class T>
    void test() {
        // stack with different sizes and alignments. ASan would catch out-of-range reads
        stack_array<T>(make_index_sequence<range>{});

        // vector with different sizes. ASan vector annotations would catch out-of-range reads
        for (size_t i = 0; i != range; ++i) {
            vector<T> a(i, 0);
            vector<T> b(i, 0);
            assert(mismatch(begin(a), end(a), begin(b), end(b)) == make_pair(end(a), end(b)));
        }

        // heap with different sizes. ASan would catch out-of-range reads
        for (size_t i = 0; i != range; ++i) {
            T* a = static_cast<T*>(calloc(i, sizeof(T)));
            T* b = static_cast<T*>(calloc(i, sizeof(T)));
            assert(mismatch(a, a + i, b, b + i) == make_pair(a + i, b + i));
            free(a);
            free(b);
        }

        // subarray from stack array. We would have wrong results if we run out of the range.
        T a[range + 1] = {};
        T b[range + 1] = {};
        for (size_t i = 0; i != range; ++i) {
            a[i + 1] = 1;
            // whole range mismatch finds mismatch after past-the-end of the subarray
            assert(mismatch(a, a + range + 1, b, b + range + 1) == make_pair(a + i + 1, b + i + 1));
            // limited range mismatch gets to past-the-end of the subarray
            assert(mismatch(a, a + i, b, b + i) == make_pair(a + i, b + i));
            a[i + 1] = 0;
        }
    }
} // namespace test_mismatch_sizes_and_alignments

void test_vector_algorithms(mt19937_64& gen, const IsaLevel level) {
    (void) gen;
    (void) level;

#if !defined(TEST_PART) || TEST_PART == PART_ADJACENT_DIFFERENCE
    {
        const auto start_time = steady_clock::now();
        test_adjacent_difference<int8_t>(gen);
        test_adjacent_difference<uint8_t>(gen);
        test_adjacent_difference<int16_t>(gen);
        test_adjacent_difference<uint16_t>(gen);
        test_adjacent_difference<int32_t>(gen);
        test_adjacent_difference<uint32_t>(gen);
        test_adjacent_difference<int64_t>(gen);
        test_adjacent_difference<uint64_t>(gen);

        test_adjacent_difference_with_heterogeneous_types();
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(0, "adjacent_difference")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_ADJACENT_DIFFERENCE ^^^

#if !defined(TEST_PART) || TEST_PART == PART_ADJACENT_FIND
    {
        const auto start_time = steady_clock::now();
        test_adjacent_find<int8_t>(gen);
        test_adjacent_find<uint8_t>(gen);
        test_adjacent_find<int16_t>(gen);
        test_adjacent_find<uint16_t>(gen);
        test_adjacent_find<int32_t>(gen);
        test_adjacent_find<uint32_t>(gen);
        test_adjacent_find<int64_t>(gen);
        test_adjacent_find<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(10, "adjacent_find")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_ADJACENT_FIND ^^^

#if !defined(TEST_PART) || TEST_PART == PART_COUNT
    {
        const auto start_time = steady_clock::now();
        test_count<int8_t>(gen);
        test_count<uint8_t>(gen);
        test_count<int16_t>(gen);
        test_count<uint16_t>(gen);
        test_count<int32_t>(gen);
        test_count<uint32_t>(gen);
        test_count<int64_t>(gen);
        test_count<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(20, "count")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_COUNT ^^^

#if !defined(TEST_PART) || TEST_PART == PART_FIND
    {
        const auto start_time = steady_clock::now();
        test_find<int8_t>(gen);
        test_find<uint8_t>(gen);
        test_find<int16_t>(gen);
        test_find<uint16_t>(gen);
        test_find<int32_t>(gen);
        test_find<uint32_t>(gen);
        test_find<int64_t>(gen);
        test_find<uint64_t>(gen);

#if _HAS_CXX20
        test_gh_4449<uint8_t>();
        test_gh_4449<uint16_t>();
        test_gh_4449<uint32_t>();
        test_gh_4449<uint64_t>();
#endif // _HAS_CXX20
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(30, "find")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_FIND ^^^

#if !defined(TEST_PART) || TEST_PART == PART_FIND_LAST
#if _HAS_CXX23
    {
        const auto start_time = steady_clock::now();
        test_find_last<int8_t>(gen);
        test_find_last<uint8_t>(gen);
        test_find_last<int16_t>(gen);
        test_find_last<uint16_t>(gen);
        test_find_last<int32_t>(gen);
        test_find_last<uint32_t>(gen);
        test_find_last<int64_t>(gen);
        test_find_last<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(40, "find_last")] += finish_time - start_time;
    }
#endif // _HAS_CXX23
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_FIND_LAST ^^^

#if !defined(TEST_PART) || TEST_PART == PART_FIND_FIRST_OF
    {
        const auto start_time = steady_clock::now();
        test_find_first_of<int8_t>(gen);
        test_find_first_of<uint8_t>(gen);
        test_find_first_of<int16_t>(gen);
        test_find_first_of<uint16_t>(gen);
        test_find_first_of<int32_t>(gen);
        test_find_first_of<uint32_t>(gen);
        test_find_first_of<int64_t>(gen);
        test_find_first_of<uint64_t>(gen);

        test_find_first_of_containers<vector<char>, vector<signed char>>();
        test_find_first_of_containers<vector<char>, vector<unsigned char>>();
        test_find_first_of_containers<vector<wchar_t>, vector<char>>();
        test_find_first_of_containers<const vector<char>, const vector<char>>();
        test_find_first_of_containers<vector<char>, const vector<char>>();
        test_find_first_of_containers<const vector<wchar_t>, vector<wchar_t>>();
        test_find_first_of_containers<vector<char>, vector<int>>();
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(50, "find_first_of")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_FIND_FIRST_OF ^^^

#if !defined(TEST_PART) || TEST_PART == PART_SEARCH
    {
        const auto start_time = steady_clock::now();
        test_search<int8_t>(gen);
        test_search<uint8_t>(gen);
        test_search<int16_t>(gen);
        test_search<uint16_t>(gen);
        test_search<int32_t>(gen);
        test_search<uint32_t>(gen);
        test_search<int64_t>(gen);
        test_search<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(60, "search")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_SEARCH ^^^

#if !defined(TEST_PART) || TEST_PART == PART_MINMAX_ELEMENT
    {
        const auto start_time = steady_clock::now();
        test_min_max_element<int8_t>(gen);
        test_min_max_element<uint8_t>(gen);
        test_min_max_element<int16_t>(gen);
        test_min_max_element<uint16_t>(gen);
        test_min_max_element<int32_t>(gen);
        test_min_max_element<uint32_t>(gen);
        test_min_max_element<int64_t>(gen);
        test_min_max_element<uint64_t>(gen);

        test_min_max_element_pointers(gen);

        test_min_max_element_special_cases<int8_t, 16>(); // SSE2 vectors
        test_min_max_element_special_cases<int8_t, 32>(); // AVX2 vectors
        test_min_max_element_special_cases<int8_t, 64>(); // AVX512 vectors

        // Test VSO-1558536, a regression caused by GH-2447 that was specific to 64-bit types on x86.
        test_case_min_max_element(vector<uint64_t>{10, 0x8000'0000ULL, 20, 30});
        test_case_min_max_element(vector<uint64_t>{10, 20, 0xD000'0000'B000'0000ULL, 30, 0xC000'0000'A000'0000ULL});
        test_case_min_max_element(vector<int64_t>{10, 0x8000'0000LL, 20, 30});
        test_case_min_max_element(
            vector<int64_t>{-6604286336755016904, -4365366089374418225, 6104371530830675888, -8582621853879131834});

        test_gh_6373();
        test_gh_6520();
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(70, "minmax_element")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_MINMAX_ELEMENT ^^^

#if !defined(TEST_PART) || TEST_PART == PART_IS_SORTED_UNTIL
    {
        const auto start_time = steady_clock::now();
        test_is_sorted_until<int8_t>(gen);
        test_is_sorted_until<uint8_t>(gen);
        test_is_sorted_until<int16_t>(gen);
        test_is_sorted_until<uint16_t>(gen);
        test_is_sorted_until<int32_t>(gen);
        test_is_sorted_until<uint32_t>(gen);
        test_is_sorted_until<int64_t>(gen);
        test_is_sorted_until<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(80, "is_sorted_until")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_IS_SORTED_UNTIL ^^^

#if !defined(TEST_PART) || TEST_PART == PART_INCLUDES
    // std::includes has been there forever, but we use std::sample in the test, and that one is C++17
#if _HAS_CXX17
    {
        const auto start_time = steady_clock::now();
        test_includes<int8_t>(gen);
        test_includes<uint8_t>(gen);
        test_includes<int16_t>(gen);
        test_includes<uint16_t>(gen);
        test_includes<int32_t>(gen);
        test_includes<uint32_t>(gen);
        test_includes<int64_t>(gen);
        test_includes<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(90, "includes")] += finish_time - start_time;
    }
#endif // _HAS_CXX17
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_INCLUDES ^^^

#if !defined(TEST_PART) || TEST_PART == PART_REPLACE
    {
        const auto start_time = steady_clock::now();
        test_replace<int8_t>(gen);
        test_replace<uint8_t>(gen);
        test_replace<int16_t>(gen);
        test_replace<uint16_t>(gen);
        test_replace<int32_t>(gen);
        test_replace<uint32_t>(gen);
        test_replace<int64_t>(gen);
        test_replace<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(100, "replace")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_REPLACE ^^^

#if !defined(TEST_PART) || TEST_PART == PART_REVERSE
    {
        const auto start_time = steady_clock::now();
        test_reverse<int8_t>(gen);
        test_reverse<uint8_t>(gen);
        test_reverse<int16_t>(gen);
        test_reverse<uint16_t>(gen);
        test_reverse<int32_t>(gen);
        test_reverse<uint32_t>(gen);
        test_reverse<int64_t>(gen);
        test_reverse<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(110, "reverse")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_REVERSE ^^^

#if !defined(TEST_PART) || TEST_PART == PART_REVERSE_COPY
    {
        const auto start_time = steady_clock::now();
        test_reverse_copy<int8_t>(gen);
        test_reverse_copy<uint8_t>(gen);
        test_reverse_copy<int16_t>(gen);
        test_reverse_copy<uint16_t>(gen);
        test_reverse_copy<int32_t>(gen);
        test_reverse_copy<uint32_t>(gen);
        test_reverse_copy<int64_t>(gen);
        test_reverse_copy<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(120, "reverse_copy")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_REVERSE_COPY ^^^

#if !defined(TEST_PART) || TEST_PART == PART_ROTATE
    {
        const auto start_time = steady_clock::now();
#if _VECTORIZED_ROTATE
        test_rotate<int8_t>(gen, 20000); // one very long rotate run to exercise some strategies
#else // ^^^ _VECTORIZED_ROTATE / !_VECTORIZED_ROTATE vvv
        test_rotate<int8_t>(gen);
#endif // ^^^ !_VECTORIZED_ROTATE ^^^
        test_rotate<uint8_t>(gen);
        test_rotate<int16_t>(gen);
        test_rotate<uint16_t>(gen);
        test_rotate<int32_t>(gen);
        test_rotate<uint32_t>(gen);
        test_rotate<int64_t>(gen);
        test_rotate<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(130, "rotate")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_ROTATE ^^^

#if !defined(TEST_PART) || TEST_PART == PART_REMOVE
    {
        const auto start_time = steady_clock::now();
        test_remove<int8_t>(gen);
        test_remove<uint8_t>(gen);
        test_remove<int16_t>(gen);
        test_remove<uint16_t>(gen);
        test_remove<int32_t>(gen);
        test_remove<uint32_t>(gen);
        test_remove<int64_t>(gen);
        test_remove<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(140, "remove")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_REMOVE ^^^

#if !defined(TEST_PART) || TEST_PART == PART_UNIQUE
    {
        const auto start_time = steady_clock::now();
        test_unique<int8_t>(gen);
        test_unique<uint8_t>(gen);
        test_unique<int16_t>(gen);
        test_unique<uint16_t>(gen);
        test_unique<int32_t>(gen);
        test_unique<uint32_t>(gen);
        test_unique<int64_t>(gen);
        test_unique<uint64_t>(gen);

        test_unique<long*>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(150, "unique")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_UNIQUE ^^^

#if !defined(TEST_PART) || TEST_PART == PART_SWAP_RANGES
    {
        const auto start_time = steady_clock::now();
        test_swap_ranges<int8_t>(gen);
        test_swap_ranges<uint8_t>(gen);
        test_swap_ranges<int16_t>(gen);
        test_swap_ranges<uint16_t>(gen);
        test_swap_ranges<int32_t>(gen);
        test_swap_ranges<uint32_t>(gen);
        test_swap_ranges<int64_t>(gen);
        test_swap_ranges<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(160, "swap_ranges")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_SWAP_RANGES ^^^

#if !defined(TEST_PART) || TEST_PART == PART_TEST_SWAP_ARRAYS
    {
        const auto start_time = steady_clock::now();
        test_swap_arrays<uint8_t, 1>(gen);
        test_swap_arrays<uint16_t, 1>(gen);
        test_swap_arrays<uint32_t, 1>(gen);
        test_swap_arrays<uint64_t, 1>(gen);

        test_swap_arrays<uint8_t, 47>(gen);
        test_swap_arrays<uint16_t, 47>(gen);
        test_swap_arrays<uint32_t, 47>(gen);
        test_swap_arrays<uint64_t, 47>(gen);

        test_swap_arrays<uint8_t, 512>(gen);
        test_swap_arrays<uint16_t, 512>(gen);
        test_swap_arrays<uint32_t, 512>(gen);
        test_swap_arrays<uint64_t, 512>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(170, "test_swap_arrays")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_SWAP_ARRAYS ^^^

#if !defined(TEST_PART) || TEST_PART == PART_SEARCH_N
    {
        const auto start_time = steady_clock::now();
        test_search_n<int8_t>(gen);
        test_search_n<uint8_t>(gen);
        test_search_n<int16_t>(gen);
        test_search_n<uint16_t>(gen);
        test_search_n<int32_t>(gen);
        test_search_n<uint32_t>(gen);
        test_search_n<int64_t>(gen);
        test_search_n<uint64_t>(gen);

        if (level == IsaLevel::Original) {
            // Test only one case with forward iterators. It is a different and complex code path,
            // hence it's worth testing, but it is not vectorized, so there's no point in trying different types.
            test_search_n<short, true>(gen);
        }

        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(180, "search_n")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_SEARCH_N ^^^

#if !defined(TEST_PART) || TEST_PART == PART_TEST_MISMATCH_ONE
    {
        const auto start_time = steady_clock::now();
        test_mismatch_and_lex_compare_family<int8_t>(gen);
        test_mismatch_and_lex_compare_family<uint8_t>(gen);
        test_mismatch_and_lex_compare_family<int16_t>(gen);
        test_mismatch_and_lex_compare_family<uint16_t>(gen);
        test_mismatch_and_lex_compare_family<int32_t>(gen);
        test_mismatch_and_lex_compare_family<uint32_t>(gen);
        test_mismatch_and_lex_compare_family<int64_t>(gen);
        test_mismatch_and_lex_compare_family<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(190, "test_mismatch_one")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_MISMATCH_ONE ^^^

#if !defined(TEST_PART) || TEST_PART == PART_TEST_MISMATCH_TWO
#if _HAS_CXX20
    {
        const auto start_time = steady_clock::now();
        test_mismatch_only_triplets<int8_t>(gen);
        test_mismatch_only_triplets<uint8_t>(gen);
        test_mismatch_only_triplets<int16_t>(gen);
        test_mismatch_only_triplets<uint16_t>(gen);
        test_mismatch_only_triplets<int32_t>(gen);
        test_mismatch_only_triplets<uint32_t>(gen);
        test_mismatch_only_triplets<int64_t>(gen);
        test_mismatch_only_triplets<uint64_t>(gen);
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(200, "test_mismatch_two")] += finish_time - start_time;
    }
#endif // _HAS_CXX20
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_MISMATCH_TWO ^^^

#if !defined(TEST_PART) || TEST_PART == PART_TEST_MISMATCH_THREE
    {
        const auto start_time = steady_clock::now();
        test_mismatch_and_lex_compare_family_containers<vector<char>, vector<signed char>>();
        test_mismatch_and_lex_compare_family_containers<vector<char>, vector<unsigned char>>();
        test_mismatch_and_lex_compare_family_containers<vector<wchar_t>, vector<char>>();
        test_mismatch_and_lex_compare_family_containers<const vector<char>, const vector<char>>();
        test_mismatch_and_lex_compare_family_containers<vector<char>, const vector<char>>();
        test_mismatch_and_lex_compare_family_containers<const vector<wchar_t>, vector<wchar_t>>();
        test_mismatch_and_lex_compare_family_containers<vector<char>, vector<int>>();
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(210, "test_mismatch_three")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_MISMATCH_THREE ^^^

#if !defined(TEST_PART) || TEST_PART == PART_TEST_MISMATCH_FOUR
    {
        const auto start_time = steady_clock::now();
        test_mismatch_sizes_and_alignments::test<int8_t>();
        test_mismatch_sizes_and_alignments::test<int16_t>();
        test_mismatch_sizes_and_alignments::test<int32_t>();
        test_mismatch_sizes_and_alignments::test<int64_t>();
        const auto finish_time = steady_clock::now();
        elapsed_time[make_pair(220, "test_mismatch_four")] += finish_time - start_time;
    }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_MISMATCH_FOUR ^^^
}

template <typename Container1, typename Container2>
void test_two_containers() {
    Container1 one                  = {10, 20, 30, 40, 50};
    Container2 two                  = {-1, -1, -1, -1, -1};
    static constexpr int reversed[] = {50, 40, 30, 20, 10};

    assert(reverse_copy(one.begin(), one.end(), two.begin()) == two.end());
    assert(equal(two.begin(), two.end(), begin(reversed), end(reversed)));

    static constexpr int squares[] = {1, 4, 9, 16, 25};
    static constexpr int cubes[]   = {1, 8, 27, 64, 125};
    one.assign(begin(squares), end(squares));
    two.assign(begin(cubes), end(cubes));

    assert(swap_ranges(one.begin(), one.end(), two.begin()) == two.end());
    assert(equal(one.begin(), one.end(), begin(cubes), end(cubes)));
    assert(equal(two.begin(), two.end(), begin(squares), end(squares)));
}

template <typename Container>
void test_one_container() {
    Container x                     = {10, 20, 30, 40, 50};
    static constexpr int reversed[] = {50, 40, 30, 20, 10};

    reverse(x.begin(), x.end());
    assert(equal(x.begin(), x.end(), begin(reversed), end(reversed)));

    test_two_containers<Container, vector<int>>();
    test_two_containers<Container, deque<int>>();
    test_two_containers<Container, list<int>>();
}

template <size_t N>
bool test_randomized_bitset(mt19937_64& gen) {
    string str;
    wstring wstr;
    str.reserve(N);
    wstr.reserve(N);

    while (str.size() != N) {
        uint64_t random_value = gen();

        for (int bits = 0; bits < 64 && str.size() != N; ++bits) {
            const auto character = '0' + (random_value & 1);
            str.push_back(static_cast<char>(character));
            wstr.push_back(static_cast<wchar_t>(character));
            random_value >>= 1;
        }
    }

    const bitset<N> b(str);

    assert(b.to_string() == str);
    assert(b.template to_string<wchar_t>() == wstr);

    return true;
}

template <size_t Base, size_t... Vals>
void test_randomized_bitset_base(index_sequence<Vals...>, mt19937_64& gen) {
    bool ignored[] = {test_randomized_bitset<Base + Vals>(gen)...};
    (void) ignored;
}

template <size_t Base, size_t Count>
void test_randomized_bitset_base_count(mt19937_64& gen) {
    test_randomized_bitset_base<Base>(make_index_sequence<Count>{}, gen);
}

template <class F>
void assert_throws_inv(F f) {
    try {
        f();
        assert(false);
    } catch (const invalid_argument&) {
    }
}

void test_bitset(mt19937_64& gen) {
    assert(bitset<0>(0x0ULL).to_string() == "");
    assert(bitset<0>(0xFEDCBA9876543210ULL).to_string() == "");
    assert(bitset<15>(0x6789ULL).to_string() == "110011110001001");
    assert(bitset<15>(0xFEDCBA9876543210ULL).to_string() == "011001000010000");
    assert(bitset<32>(0xABCD1234ULL).to_string() == "10101011110011010001001000110100");
    assert(bitset<32>(0xFEDCBA9876543210ULL).to_string() == "01110110010101000011001000010000");
    assert(bitset<45>(0x1701D1729FFFULL).to_string() == "101110000000111010001011100101001111111111111");
    assert(bitset<45>(0xFEDCBA9876543210ULL).to_string() == "110101001100001110110010101000011001000010000");
    assert(bitset<64>(0xFEDCBA9876543210ULL).to_string()
           == "1111111011011100101110101001100001110110010101000011001000010000");
    assert(bitset<75>(0xFEDCBA9876543210ULL).to_string()
           == "000000000001111111011011100101110101001100001110110010101000011001000010000");

    assert(bitset<0>(0x0ULL).to_string<wchar_t>() == L"");
    assert(bitset<0>(0xFEDCBA9876543210ULL).to_string<wchar_t>() == L"");
    assert(bitset<15>(0x6789ULL).to_string<wchar_t>() == L"110011110001001");
    assert(bitset<15>(0xFEDCBA9876543210ULL).to_string<wchar_t>() == L"011001000010000");
    assert(bitset<32>(0xABCD1234ULL).to_string<wchar_t>() == L"10101011110011010001001000110100");
    assert(bitset<32>(0xFEDCBA9876543210ULL).to_string<wchar_t>() == L"01110110010101000011001000010000");
    assert(bitset<45>(0x1701D1729FFFULL).to_string<wchar_t>() == L"101110000000111010001011100101001111111111111");
    assert(bitset<45>(0xFEDCBA9876543210ULL).to_string<wchar_t>() == L"110101001100001110110010101000011001000010000");
    assert(bitset<64>(0xFEDCBA9876543210ULL).to_string<wchar_t>()
           == L"1111111011011100101110101001100001110110010101000011001000010000");
    assert(bitset<75>(0xFEDCBA9876543210ULL).to_string<wchar_t>()
           == L"000000000001111111011011100101110101001100001110110010101000011001000010000");

    assert(bitset<64>(0xFEDCBA9876543210ULL).to_string('o', 'x')
           == "xxxxxxxoxxoxxxooxoxxxoxoxooxxooooxxxoxxooxoxoxooooxxooxooooxoooo");
    assert(bitset<64>(0xFEDCBA9876543210ULL).to_string<wchar_t>(L'o', L'x')
           == L"xxxxxxxoxxoxxxooxoxxxoxoxooxxooooxxxoxxooxoxoxooooxxooxooooxoooo");

#ifdef __cpp_lib_char8_t
    assert(bitset<75>(0xFEDCBA9876543210ULL).to_string<char8_t>()
           == u8"000000000001111111011011100101110101001100001110110010101000011001000010000");
#endif // __cpp_lib_char8_t
    assert(bitset<75>(0xFEDCBA9876543210ULL).to_string<char16_t>()
           == u"000000000001111111011011100101110101001100001110110010101000011001000010000");
    assert(bitset<75>(0xFEDCBA9876543210ULL).to_string<char32_t>()
           == U"000000000001111111011011100101110101001100001110110010101000011001000010000"); // not vectorized

    assert(bitset<0>("").to_ullong() == 0);
    assert(bitset<0>("1").to_ullong() == 0);
    assert_throws_inv([] { (void) bitset<0>("x"); });

    assert(bitset<45>("101110000000111010001011100101001111111111111").to_ullong() == 0x1701D1729FFFULL);
    assert(bitset<45>("110101001100001110110010101000011001000010000").to_ullong() == 0x1A9876543210ULL);
    assert(bitset<45>("111").to_ullong() == 0x7);
    assert_throws_inv([] { (void) bitset<45>("11x11"); });
    assert_throws_inv([] { (void) bitset<45>("111111111111111111111111111111111111111111111x"); });
    assert_throws_inv([] { (void) bitset<45>("x111111111111111111111111111111111111111111111"); });

    assert(bitset<64>("xxxxxxxoxxoxxxooxoxxxoxoxooxxooooxxxoxxooxoxoxooooxxooxooooxoooo", string::npos, 'o', 'x')
               .to_ullong()
           == 0xFEDCBA9876543210ULL);
    assert(bitset<64>(L"xxxxxxxoxxoxxxooxoxxxoxoxooxxooooxxxoxxooxoxoxooooxxooxooooxoooo", wstring::npos, L'o', L'x')
               .to_ullong()
           == 0xFEDCBA9876543210ULL);

#ifdef __cpp_lib_char8_t
    assert(bitset<75>(u8"000000000001111111011011100101110101001100001110110010101000011001000010000").to_ullong()
           == 0xFEDCBA9876543210ULL);
#endif // __cpp_lib_char8_t
    assert(bitset<75>(u"000000000001111111011011100101110101001100001110110010101000011001000010000").to_ullong()
           == 0xFEDCBA9876543210ULL);
    assert(bitset<75>(U"000000000001111111011011100101110101001100001110110010101000011001000010000").to_ullong()
           == 0xFEDCBA9876543210ULL); // not vectorized

    test_randomized_bitset_base_count<512 - 5, 32 + 10>(gen);
}

template <class T>
size_t last_known_good_find_first_of(const basic_string<T>& h, const basic_string<T>& n) {
    for (size_t pos = 0, pos_max = h.size(); pos != pos_max; ++pos) {
        if (n.find(h[pos]) != basic_string<T>::npos) {
            return pos;
        }
    }

    return basic_string<T>::npos;
}

template <class T>
size_t last_known_good_find_first_not_of(const basic_string<T>& h, const basic_string<T>& n) {
    for (size_t pos = 0, pos_max = h.size(); pos != pos_max; ++pos) {
        if (n.find(h[pos]) == basic_string<T>::npos) {
            return pos;
        }
    }

    return basic_string<T>::npos;
}

template <class T>
size_t last_known_good_find_last_of(const basic_string<T>& h, const basic_string<T>& n) {
    size_t pos = h.size();
    while (pos != 0) {
        --pos;
        if (n.find(h[pos]) != basic_string<T>::npos) {
            return pos;
        }
    }

    return basic_string<T>::npos;
}

template <class T>
size_t last_known_good_find_last_not_of(const basic_string<T>& h, const basic_string<T>& n) {
    size_t pos = h.size();
    while (pos != 0) {
        --pos;
        if (n.find(h[pos]) == basic_string<T>::npos) {
            return pos;
        }
    }

    return basic_string<T>::npos;
}

template <class T>
void test_case_string_find_first_of(const basic_string<T>& input_haystack, const basic_string<T>& input_needle) {
    size_t expected = last_known_good_find_first_of(input_haystack, input_needle);
    size_t actual   = input_haystack.find_first_of(input_needle);
    assert(expected == actual);
}

template <class T>
void test_case_string_find_first_not_of(const basic_string<T>& input_haystack, const basic_string<T>& input_needle) {
    size_t expected = last_known_good_find_first_not_of(input_haystack, input_needle);
    size_t actual   = input_haystack.find_first_not_of(input_needle);
    assert(expected == actual);
}

template <class T>
void test_case_string_find_last_of(const basic_string<T>& input_haystack, const basic_string<T>& input_needle) {
    size_t expected = last_known_good_find_last_of(input_haystack, input_needle);
    size_t actual   = input_haystack.find_last_of(input_needle);
    assert(expected == actual);
}

template <class T>
void test_case_string_find_last_not_of(const basic_string<T>& input_haystack, const basic_string<T>& input_needle) {
    size_t expected = last_known_good_find_last_not_of(input_haystack, input_needle);
    size_t actual   = input_haystack.find_last_not_of(input_needle);
    assert(expected == actual);
}

template <class T>
void test_case_string_find_ch(const basic_string<T>& input_haystack, const T value) {
    ptrdiff_t expected;

    const auto expected_iter = last_known_good_find(input_haystack.begin(), input_haystack.end(), value);

    if (expected_iter != input_haystack.end()) {
        expected = expected_iter - input_haystack.begin();
    } else {
        expected = -1;
    }

    const auto actual = static_cast<ptrdiff_t>(input_haystack.find(value));
    assert(expected == actual);
}

template <class T>
void test_case_string_rfind_ch(const basic_string<T>& input_haystack, const T value) {
    ptrdiff_t expected;

    const auto expected_iter = last_known_good_find_last(input_haystack.begin(), input_haystack.end(), value);

    if (expected_iter != input_haystack.end()) {
        expected = expected_iter - input_haystack.begin();
    } else {
        expected = -1;
    }

    const auto actual = static_cast<ptrdiff_t>(input_haystack.rfind(value));
    assert(expected == actual);
}

template <class T>
void test_case_string_find_str(const basic_string<T>& input_haystack, const basic_string<T>& input_needle) {
    ptrdiff_t expected;
    if (input_needle.empty()) {
        expected = 0;
    } else {
        const auto expected_iter = last_known_good_search(
            input_haystack.begin(), input_haystack.end(), input_needle.begin(), input_needle.end());

        if (expected_iter != input_haystack.end()) {
            expected = expected_iter - input_haystack.begin();
        } else {
            expected = -1;
        }
    }
    const auto actual = static_cast<ptrdiff_t>(input_haystack.find(input_needle));
    assert(expected == actual);
}

template <class T>
void test_case_string_rfind_str(const basic_string<T>& input_haystack, const basic_string<T>& input_needle) {
    ptrdiff_t expected;
    if (input_needle.empty()) {
        expected = static_cast<ptrdiff_t>(input_haystack.size());
    } else {
        const auto expected_iter = last_known_good_find_end(
            input_haystack.begin(), input_haystack.end(), input_needle.begin(), input_needle.end());

        if (expected_iter != input_haystack.end()) {
            expected = expected_iter - input_haystack.begin();
        } else {
            expected = -1;
        }
    }
    const auto actual = static_cast<ptrdiff_t>(input_haystack.rfind(input_needle));
    assert(expected == actual);
}

template <class T>
void test_case_string_find_not_ch(const basic_string<T>& input_haystack, const T value) {
    ptrdiff_t expected;

    const auto expected_iter =
        last_known_good_find(input_haystack.begin(), input_haystack.end(), value, not_equal_to<>{});

    if (expected_iter != input_haystack.end()) {
        expected = expected_iter - input_haystack.begin();
    } else {
        expected = -1;
    }

    const auto actual = static_cast<ptrdiff_t>(input_haystack.find_first_not_of(value));
    assert(expected == actual);
}

template <class T>
void test_case_string_rfind_not_ch(const basic_string<T>& input_haystack, const T value) {
    ptrdiff_t expected;

    const auto expected_iter =
        last_known_good_find_last(input_haystack.begin(), input_haystack.end(), value, not_equal_to<>{});

    if (expected_iter != input_haystack.end()) {
        expected = expected_iter - input_haystack.begin();
    } else {
        expected = -1;
    }

    const auto actual = static_cast<ptrdiff_t>(input_haystack.find_last_not_of(value));
    assert(expected == actual);
}

template <class T, class D>
void test_basic_string_dis(mt19937_64& gen, D& dis) {
    basic_string<T> input_haystack;
    basic_string<T> input_haystack_not;
    basic_string<T> input_needle;
    basic_string<T> temp;
    input_haystack.reserve(haystackDataCount);
    input_haystack_not.reserve(haystackDataCount);
    input_needle.reserve(needleDataCount);
    temp.reserve(needleDataCount);

    for (;;) {
        const auto input_element = static_cast<T>(dis(gen));
        test_case_string_find_ch(input_haystack, input_element);
        test_case_string_rfind_ch(input_haystack, input_element);

        input_needle.clear();

        test_case_string_find_first_of(input_haystack, input_needle);
        test_case_string_find_last_of(input_haystack, input_needle);
        test_case_string_find_first_not_of(input_haystack, input_needle);
        test_case_string_find_last_not_of(input_haystack, input_needle);
        test_case_string_find_str(input_haystack, input_needle);
        test_case_string_rfind_str(input_haystack, input_needle);

        for (size_t attempts = 0; attempts < needleDataCount; ++attempts) {
            input_needle.push_back(static_cast<T>(dis(gen)));
            test_case_string_find_first_of(input_haystack, input_needle);
            test_case_string_find_last_of(input_haystack, input_needle);
            test_case_string_find_first_not_of(input_haystack, input_needle);
            test_case_string_find_last_not_of(input_haystack, input_needle);
            test_case_string_find_str(input_haystack, input_needle);
            test_case_string_rfind_str(input_haystack, input_needle);

            // For large needles the chance of a match is low, so test a guaranteed match
            if (input_haystack.size() > input_needle.size() * 2) {
                uniform_int_distribution<size_t> pos_dis(0, input_haystack.size() - input_needle.size());
                const size_t pos             = pos_dis(gen);
                const auto overwritten_first = input_haystack.begin() + static_cast<ptrdiff_t>(pos);
                temp.assign(overwritten_first, overwritten_first + static_cast<ptrdiff_t>(input_needle.size()));
                copy(input_needle.begin(), input_needle.end(), overwritten_first);
                test_case_string_find_str(input_haystack, input_needle);
                test_case_string_rfind_str(input_haystack, input_needle);
                copy(temp.begin(), temp.end(), overwritten_first);
            }
        }

        const auto input_not_ch = static_cast<T>(dis(gen));
        input_haystack_not.assign(input_haystack.size(), input_not_ch);

        test_case_string_find_not_ch(input_haystack_not, input_not_ch);
        test_case_string_rfind_not_ch(input_haystack_not, input_not_ch);
        if (!input_haystack_not.empty()) {
            uniform_int_distribution<size_t> not_pos_dis(0, input_haystack_not.size() - 1);

            for (size_t attempts = 0; attempts < needleDataCount; ++attempts) {
                const size_t pos        = not_pos_dis(gen);
                input_haystack_not[pos] = input_haystack[pos];
                test_case_string_find_not_ch(input_haystack_not, input_not_ch);
                test_case_string_rfind_not_ch(input_haystack_not, input_not_ch);
            }
        }

        if (input_haystack.size() == haystackDataCount) {
            break;
        }

        input_haystack.push_back(static_cast<T>(dis(gen)));
    }
}

template <class T>
void test_basic_string(mt19937_64& gen) {
    using dis_int_type = conditional_t<is_signed_v<T>, int32_t, uint32_t>;

    uniform_int_distribution<dis_int_type> dis_latin('a', 'z');
    test_basic_string_dis<T>(gen, dis_latin);
    if constexpr (sizeof(T) >= 2) {
        uniform_int_distribution<dis_int_type> dis_greek(0x391, 0x3C9);
        test_basic_string_dis<T>(gen, dis_greek);
    }
}

// GH-5757 <string>: wstring::find_first_of crashes on some inputs
void test_gh_5757_find_first_of() {
    const wstring hay(40, L'e');
    wstring needle;
    needle.resize(32);

    for (unsigned int k = 0; k != 32; k += 16) {
        for (unsigned int i = 0; i != 8; ++i) {
            needle[i + k] = static_cast<wchar_t>(L'a' + i);
        }

        for (unsigned int i = 8; i != 16; ++i) {
            needle[i + k] = static_cast<wchar_t>(0xFF00 + i);
        }
    }

    const auto pos = hay.find_first_of(needle);
    assert(pos == 0);
}

// GH-6342 <string>: wstring::find_first_of infinite-loops on ARM64
void test_gh_6342_find_first_of() {
    const wstring needle{L"abcd"}; // Important size: 4-element needle
    wstring haystack(150, L'x'); // Important size: 150-element haystack

    // See _Find_meow_of::_Bitmap_impl::_Use_bitmap_neon() in vector_algorithms.cpp.
    // For 2-byte wchar_t, when the haystack is >= 96 elements and the needle is >= 4 elements, the bitmap is used.
    // The vectorized code consumes 16-element chunks. 150 % 16 is 6, so the scalar tail is [144, 150).
    // No matching elements are present in [0, 144), so we'll look at the scalar tail.

    constexpr wchar_t non_ascii_character{L'\u044F'}; // U+044F CYRILLIC SMALL LETTER YA, any value >= 256 works

    {
        const auto pos1{haystack.find_first_of(needle)};
        assert(pos1 == wstring::npos);
    }
    {
        haystack[146] = non_ascii_character;
        const auto pos2{haystack.find_first_of(needle)};
        assert(pos2 == wstring::npos);
        haystack[146] = L'x';
    }
    {
        haystack[148] = L'b';
        const auto pos3{haystack.find_first_of(needle)};
        assert(pos3 == 148);
        haystack[148] = L'x';
    }
    {
        haystack[146] = non_ascii_character;
        haystack[148] = L'b';
        const auto pos4{haystack.find_first_of(needle)};
        assert(pos4 == 148);
        haystack[146] = L'x';
        haystack[148] = L'x';
    }
}

void test_string(mt19937_64& gen) {
    test_basic_string<char>(gen);
    test_basic_string<wchar_t>(gen);
#ifdef __cpp_lib_char8_t
    test_basic_string<char8_t>(gen);
#endif // __cpp_lib_char8_t
    test_basic_string<char16_t>(gen);
    test_basic_string<char32_t>(gen);
    test_basic_string<unsigned long long>(gen);

    test_gh_5757_find_first_of();
    test_gh_6342_find_first_of();
}

template <bool Negated, class Elem, class FwdIt, class UnaryOp>
FwdIt last_known_good_first_char_not_in_char_class(FwdIt first, FwdIt last, UnaryOp translator, const _Bitmap* small) {
    const auto pred = [small](const Elem& ch, const unsigned char uchar) {
        if constexpr (sizeof(Elem) == 1) {
            (void) ch;
            return small->_Find(uchar);
        } else {
            return static_cast<Elem>(uchar) == ch && small->_Find(uchar);
        }
    };

    for (; first != last; ++first) {
        const Elem ch    = translator(*first);
        const auto uchar = static_cast<unsigned char>(ch);
        if (pred(ch, uchar) == Negated) {
            break;
        }
    }

    return first;
}

template <bool Negated, class T>
void test_case_first_char_not_in_char_class(const basic_string<T>& input_haystack, const _Bitmap& bm) {
    // We are testing internal functiuon that is expected to be called with unwrapped iterators
    // So we call it with pointers instead of basic_string iterators
    const auto input_begin = input_haystack.data();
    const auto input_end   = input_begin + input_haystack.size();

    const auto actual =
        _Find_first_char_not_in_char_class<Negated, T>(input_begin, input_end, _Rx_translate_identity{}, &bm);
    const auto expected =
        last_known_good_first_char_not_in_char_class<Negated, T>(input_begin, input_end, _Rx_translate_identity{}, &bm);
    assert(actual == expected);
}

template <class T, class D>
void test_regex_helper_function_dis(mt19937_64& gen, D& dis_hay) {
    basic_string<T> input_haystack;
    input_haystack.reserve(haystackDataCount);

    using uchar = unsigned char;
    array<uchar, 256> needle_elements;
    iota(needle_elements.begin(), needle_elements.end(), uchar{0});

    for (;;) {
        shuffle(needle_elements.begin(), needle_elements.end(), gen);

        _Bitmap bm{};

        test_case_first_char_not_in_char_class<true, T>(input_haystack, bm);
        test_case_first_char_not_in_char_class<false, T>(input_haystack, bm);

        for (size_t attempts = 0; attempts < 256; ++attempts) {
            bm._Mark(needle_elements[attempts]);
            test_case_first_char_not_in_char_class<true, T>(input_haystack, bm);
            test_case_first_char_not_in_char_class<false, T>(input_haystack, bm);
        }

        if (input_haystack.size() == haystackDataCount) {
            break;
        }

        input_haystack.push_back(static_cast<T>(dis_hay(gen)));
    }
}

template <class T>
void test_regex_helper_function(mt19937_64& gen) {
    using dis_int_type = conditional_t<is_signed_v<T>, int32_t, uint32_t>;

    uniform_int_distribution<dis_int_type> dis_in_small_class('\0', 0xFF);
    test_regex_helper_function_dis<T>(gen, dis_in_small_class);
    if constexpr (sizeof(T) >= 2) {
        uniform_int_distribution<dis_int_type> dis_out_of_small_class('\0', 0x1FF);
        test_regex_helper_function_dis<T>(gen, dis_out_of_small_class);
    }
}

template <class T>
bool regex_class_contains(const bitset<256>& bits, const bool negated, const T ch) {
    const auto uch = static_cast<make_unsigned_t<T>>(ch);
    if constexpr (sizeof(T) > 1) {
        if (uch >= 256) {
            return negated;
        }
    }

    return bits[uch] != negated;
}

template <class T>
void append_regex_hex_escape(basic_string<T>& pattern, const size_t value) {
    static constexpr char hex_digits[] = "0123456789ABCDEF";
    pattern.push_back(static_cast<T>('\\'));
    pattern.push_back(static_cast<T>('x'));
    pattern.push_back(static_cast<T>(hex_digits[value >> 4]));
    pattern.push_back(static_cast<T>(hex_digits[value & 0xF]));
}

template <class T>
basic_string<T> make_regex_class_rep_pattern(const bitset<256>& bits, const bool negated, const bool use_ranges) {
    basic_string<T> pattern;

    // 123 -> [^\x31\x32\x33]*
    // [^]* is four characters, any class character is encoded in another four characters.
    // Fewer without negation, with ranges and escapes, but we use just one pass and reserve maximum.
    pattern.reserve(4 * bits.size() + 4);

    pattern.push_back(static_cast<T>('['));
    if (negated) {
        pattern.push_back(static_cast<T>('^'));
    }

    for (size_t first = 0; first != bits.size();) {
        if (!bits[first]) {
            ++first;
            continue;
        }

        size_t last = first + 1;
        while (last != bits.size() && bits[last]) {
            ++last;
        }

        if (use_ranges && last - first >= 3) {
            append_regex_hex_escape(pattern, first);
            pattern.push_back(static_cast<T>('-'));
            append_regex_hex_escape(pattern, last - 1);
        } else {
            for (size_t i = first; i != last; ++i) {
                append_regex_hex_escape(pattern, i);
            }
        }

        first = last;
    }

    pattern.push_back(static_cast<T>(']'));
    pattern.push_back(static_cast<T>('*'));
    return pattern;
}

template <class T>
void test_case_regex_class_rep(const basic_string<T>& input_haystack, const basic_regex<T>& re, const size_t expected) {
    match_results<typename basic_string<T>::const_iterator> str_match;
    assert(regex_search(input_haystack, str_match, re));
    assert(str_match.position(0) == 0);
    assert(static_cast<size_t>(str_match.length(0)) == expected);

    const T* const first = input_haystack.data();
    const T* const last  = first + input_haystack.size();
    match_results<const T*> ptr_match;
    assert(regex_search(first, last, ptr_match, re));
    assert(ptr_match[0].first == first);
    assert(ptr_match[0].second == first + expected);
}

template <class T>
void test_regex_class_rep_with_bits(mt19937_64& gen, const bitset<256>& bits, const bool negated,
    const regex_constants::syntax_option_type flags, const vector<T>& candidates) {
    // collate translates range endpoints through regex_traits::transform; keep the pattern to single characters
    const bool use_ranges = (flags & regex_constants::collate) == 0;
    const basic_regex<T> re(make_regex_class_rep_pattern<T>(bits, negated, use_ranges), flags);

    vector<T> matching;
    vector<T> mismatching;
    matching.reserve(256);
    mismatching.reserve(256);

    for (const T ch : candidates) {
        (regex_class_contains(bits, negated, ch) ? matching : mismatching).push_back(ch);
    }

    if (matching.empty()) {
        return;
    }

    uniform_int_distribution<size_t> matching_dis(0, matching.size() - 1);
    uniform_int_distribution<size_t> mismatching_dis(0, mismatching.empty() ? 0 : mismatching.size() - 1);

    basic_string<T> input_haystack;
    input_haystack.reserve(haystackDataCount);

    for (;;) {
        test_case_regex_class_rep(input_haystack, re, input_haystack.size());

        if (!mismatching.empty() && !input_haystack.empty()) {
            uniform_int_distribution<size_t> pos_dis(0, input_haystack.size() - 1);
            const size_t pos    = pos_dis(gen);
            const T saved       = input_haystack[pos];
            input_haystack[pos] = mismatching[mismatching_dis(gen)];
            test_case_regex_class_rep(input_haystack, re, pos);
            input_haystack[pos] = saved;
        }

        if (input_haystack.size() == haystackDataCount) {
            break;
        }

        input_haystack.push_back(matching[matching_dis(gen)]);
    }
}

template <class T>
void test_regex_class_rep_with_bits(mt19937_64& gen, const bitset<256>& bits, const vector<T>& candidates) {
    test_regex_class_rep_with_bits(gen, bits, false, regex_constants::ECMAScript, candidates);
    test_regex_class_rep_with_bits(gen, bits, true, regex_constants::ECMAScript, candidates);
    test_regex_class_rep_with_bits(
        gen, bits, false, regex_constants::ECMAScript | regex_constants::collate, candidates);
}

template <class T>
void test_regex_class_rep(mt19937_64& gen) {
    // Exercises the bitmap-based search used for simple loops over bracket expressions, like [abc]* or [^abc]*.
    // For wider character types, also test values outside of the bitmap that alias bitmap values modulo 256.
    vector<T> candidates;
    candidates.reserve((sizeof(T) > 1) ? 256 * 3 : 256);
    for (size_t i = 0; i != 256; ++i) {
        candidates.push_back(static_cast<T>(i));
        if constexpr (sizeof(T) > 1) {
            candidates.push_back(static_cast<T>(i + 0x100));
            candidates.push_back(static_cast<T>(i + 0xFF00));
        }
    }

    const bitset<256> no_bits{};
    bitset<256> all_bits{};
    all_bits.flip();

    test_regex_class_rep_with_bits(gen, no_bits, candidates);
    test_regex_class_rep_with_bits(gen, all_bits, candidates);

    uniform_real_distribution<double> density_dis(0.0, 1.0);

    for (int sets = 0; sets != 8; ++sets) {
        bitset<256> bits;
        bernoulli_distribution set_bit_dis(density_dis(gen));
        for (size_t i = 0; i != bits.size(); ++i) {
            bits[i] = set_bit_dis(gen);
        }

        test_regex_class_rep_with_bits(gen, bits, candidates);
    }
}

void test_regex(mt19937_64& gen) {
    test_regex_helper_function<char>(gen);
    test_regex_helper_function<wchar_t>(gen);
    test_regex_class_rep<char>(gen);
    test_regex_class_rep<wchar_t>(gen);
}

void test_various_containers() {
    test_one_container<vector<int>>(); // contiguous, vectorizable
    test_one_container<deque<int>>(); // random-access, not vectorizable
    test_one_container<list<int>>(); // bidi, not vectorizable
}

#if _HAS_CXX20
constexpr bool test_constexpr() {
    const int a[] = {20, 10, 30, 30, 30, 30, 40, 60, 50};

    assert(count(begin(a), end(a), 30) == 4);
    assert(ranges::count(a, 30) == 4);

    assert(find(begin(a), end(a), 30) == begin(a) + 2);
    assert(ranges::find(a, 30) == begin(a) + 2);

#if _HAS_CXX23
    assert(begin(ranges::find_last(a, 30)) == begin(a) + 5);
    assert(end(ranges::find_last(a, 30)) == end(a));
#endif // _HAS_CXX23

    assert(min_element(begin(a), end(a)) == begin(a) + 1);
    assert(max_element(begin(a), end(a)) == end(a) - 2);
    assert(get<0>(minmax_element(begin(a), end(a))) == begin(a) + 1);
    assert(get<1>(minmax_element(begin(a), end(a))) == end(a) - 2);

    assert(ranges::min_element(a) == begin(a) + 1);
    assert(ranges::max_element(a) == end(a) - 2);
    assert(ranges::minmax_element(a).min == begin(a) + 1);
    assert(ranges::minmax_element(a).max == end(a) - 2);

    assert(ranges::min(a) == 10);
    assert(ranges::max(a) == 60);
    assert(ranges::minmax(a).min == 10);
    assert(ranges::minmax(a).max == 60);

    int b[size(a)];
    reverse_copy(begin(a), end(a), begin(b));
    assert(equal(rbegin(a), rend(a), begin(b), end(b)));

    int c[size(a)];
    ranges::reverse_copy(a, c);
    assert(equal(rbegin(a), rend(a), begin(c), end(c)));

    reverse(begin(b), end(b));
    assert(equal(begin(a), end(a), begin(b), end(b)));

    swap_ranges(begin(b), end(b), begin(c));
    assert(equal(rbegin(a), rend(a), begin(b), end(b)));
    assert(equal(begin(a), end(a), begin(c), end(c)));

    ranges::swap_ranges(b, c);
    assert(equal(begin(a), end(a), begin(b), end(b)));
    assert(equal(rbegin(a), rend(a), begin(c), end(c)));

    ranges::reverse(c);
    assert(equal(begin(a), end(a), begin(c), end(c)));

    return true;
}

static_assert(test_constexpr());
#endif // _HAS_CXX20

int main() {
#if _HAS_CXX20
    assert(test_constexpr());
#endif // _HAS_CXX20
    run_randomized_tests_with_different_isa_levels([](mt19937_64& gen, const IsaLevel level) {
        (void) level;
#ifdef _CALL_ALL_X64_VECTOR_ALGORITHMS_ON_ARM64EC
        // Test the algorithms that *aren't* vectorized for ARM64EC:
        test_min_max_element<int64_t>(gen);
        test_min_max_element<uint64_t>(gen);

        test_min_max_element_pointers(gen);

        test_replace<int32_t>(gen);
        test_replace<uint32_t>(gen);
        test_replace<int64_t>(gen);
        test_replace<uint64_t>(gen);

        test_regex(gen);
#else // ^^^ defined(_CALL_ALL_X64_VECTOR_ALGORITHMS_ON_ARM64EC) / normal test coverage vvv
        test_vector_algorithms(gen, level);

#if !defined(TEST_PART) || TEST_PART == PART_TEST_VARIOUS_CONTAINERS
        {
            const auto start_time = steady_clock::now();
            test_various_containers();
            const auto finish_time = steady_clock::now();
            elapsed_time[make_pair(1000, "test_various_containers")] += finish_time - start_time;
        }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_VARIOUS_CONTAINERS ^^^

#if !defined(TEST_PART) || TEST_PART == PART_TEST_BITSET
        {
            const auto start_time = steady_clock::now();
            test_bitset(gen);
            const auto finish_time = steady_clock::now();
            elapsed_time[make_pair(1010, "test_bitset")] += finish_time - start_time;
        }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_BITSET ^^^

#if !defined(TEST_PART) || TEST_PART == PART_TEST_STRING
        {
            const auto start_time = steady_clock::now();
            test_string(gen);
            const auto finish_time = steady_clock::now();
            elapsed_time[make_pair(1020, "test_string")] += finish_time - start_time;
        }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_STRING ^^^

#if !defined(TEST_PART) || TEST_PART == PART_TEST_REGEX
        {
            const auto start_time = steady_clock::now();
            test_regex(gen);
            const auto finish_time = steady_clock::now();
            elapsed_time[make_pair(1030, "test_regex")] += finish_time - start_time;
        }
#endif // ^^^ !defined(TEST_PART) || TEST_PART == PART_TEST_REGEX ^^^
#endif // ^^^ normal test coverage ^^^
    });

    {
        cout << endl;
        steady_clock::duration total_time{};
        for (const auto& pair_dur : elapsed_time) {
            total_time += pair_dur.second;
            const auto ms = chrono::duration_cast<chrono::milliseconds>(pair_dur.second);
            cout << pair_dur.first.second << ": " << ms.count() << " ms" << endl;
        }
        cout << endl;
        cout << "Total: " << chrono::duration_cast<chrono::milliseconds>(total_time).count() << " ms" << endl;
    }
}
