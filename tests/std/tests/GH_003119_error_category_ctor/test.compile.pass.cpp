// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

#define STATIC_ASSERT(...) static_assert(__VA_ARGS__, #__VA_ARGS__)

using namespace std;

struct meow_category : error_category {
    constexpr meow_category() = default;

    const char* name() const noexcept override {
        return "meow";
    }

    string message(int) const override {
        return "meow";
    }

    // TRANSITION: As of Boost 1.80.0, boost::system::detail::std_category assigns to _Addr.
    void test_workaround_for_non_standard_code(const unsigned int val) noexcept {
        _Addr = val;
    }
};

#if _HAS_CXX20
[[maybe_unused]] constexpr meow_category meowing_cat;
#endif // _HAS_CXX20

// LWG-3053: Prohibit error_code and error_condition from storing the address of a temporary category.
template <class Error, class Category, class = void>
constexpr bool can_assign_category = false;

template <class Error, class Category>
constexpr bool
    can_assign_category<Error, Category, void_t<decltype(declval<Error&>().assign(0, declval<Category>()))>> = true;

template <class Error>
void test_lwg_3053() {
    STATIC_ASSERT(is_constructible_v<Error, int, meow_category&>);
    STATIC_ASSERT(is_constructible_v<Error, int, const meow_category&>);
    STATIC_ASSERT(!is_constructible_v<Error, int, meow_category&&>);
    STATIC_ASSERT(!is_constructible_v<Error, int, const meow_category&&>);

    STATIC_ASSERT(can_assign_category<Error, meow_category&>);
    STATIC_ASSERT(can_assign_category<Error, const meow_category&>);
    STATIC_ASSERT(!can_assign_category<Error, meow_category&&>);
    STATIC_ASSERT(!can_assign_category<Error, const meow_category&&>);
}

void test_lwg_3053() { // COMPILE-ONLY
    test_lwg_3053<error_code>();
    test_lwg_3053<error_condition>();
}
