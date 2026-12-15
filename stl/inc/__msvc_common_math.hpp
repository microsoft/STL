// __msvc_common_math.hpp internal header (core)

// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// This file provides definitions that are shared by <__msvc_math.hpp> and <__msvc_stdlib.hpp>.

#ifndef __MSVC_COMMON_MATH_HPP
#define __MSVC_COMMON_MATH_HPP

#ifndef _STL_COMPILER_PREPROCESSOR
#if defined(RC_INVOKED) || defined(Q_MOC_RUN) || defined(__midl)
#define _STL_COMPILER_PREPROCESSOR 0
#else
#define _STL_COMPILER_PREPROCESSOR 1
#endif
#endif // ^^^ !defined(_STL_COMPILER_PREPROCESSOR) ^^^

#if _STL_COMPILER_PREPROCESSOR

#include <corecrt.h>

#pragma pack(push, _CRT_PACKING)
#pragma warning(push)
#pragma warning(disable : _UCRT_DISABLED_WARNINGS)
_UCRT_DISABLE_CLANG_WARNINGS
#pragma push_macro("new")
#undef new

// Math functions that became constexpr in C++23
#ifndef _CONSTEXPR_CMATH23
#if _HAS_CXX23 && defined(_MSVC_LIBC_MATH)
#define _CONSTEXPR_CMATH23 constexpr
#else // ^^^ constexpr in C++23 and later / inline when /Zc:cmath- opts out of constexpr, and in C++20 and earlier vvv
#define _CONSTEXPR_CMATH23 inline
#endif // ^^^ inline when /Zc:cmath- opts out of constexpr, and in C++20 and earlier ^^^
#endif // ^^^ !defined(_CONSTEXPR_CMATH23) ^^^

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
_UCRT_RESTORE_CLANG_WARNINGS
#pragma warning(pop)
#pragma pack(pop)
#endif // _STL_COMPILER_PREPROCESSOR

#endif // __MSVC_COMMON_MATH_HPP
