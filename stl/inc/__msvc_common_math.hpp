// __msvc_common_math.hpp internal header (core)

// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// This file provides definitions that are shared by <__msvc_math.hpp> and <__msvc_stdlib.hpp>.

#ifndef __MSVC_COMMON_MATH_HPP
#define __MSVC_COMMON_MATH_HPP

#include <yvals_core.h>

#if _STL_COMPILER_PREPROCESSOR
#pragma pack(push, _CRT_PACKING)
#pragma warning(push, _STL_WARNING_LEVEL)
#pragma warning(disable : _STL_DISABLED_WARNINGS)
_STL_DISABLE_CLANG_WARNINGS
#pragma push_macro("new")
#undef new

extern "C++" {
inline namespace _Msvc_math {
    [[nodiscard]] _CONSTEXPR_CMATH23 int __cdecl abs(const int _Xx) noexcept /* strengthened */ {
        return _Xx >= 0 ? _Xx : -_Xx;
    }

    [[nodiscard]] _CONSTEXPR_CMATH23 long __cdecl abs(const long _Xx) noexcept /* strengthened */ {
        return _Xx >= 0 ? _Xx : -_Xx;
    }

    [[nodiscard]] _CONSTEXPR_CMATH23 long long __cdecl abs(const long long _Xx) noexcept /* strengthened */ {
        return _Xx >= 0 ? _Xx : -_Xx;
    }
} // namespace _Msvc_math
} // extern "C++"

#pragma pop_macro("new")
_STL_RESTORE_CLANG_WARNINGS
#pragma warning(pop)
#pragma pack(pop)
#endif // _STL_COMPILER_PREPROCESSOR

#endif // __MSVC_COMMON_MATH_HPP
