// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#if defined(INCLUDE_MATH_H)
#include <math.h> // NOT <cmath>
#elif defined(INCLUDE_STDLIB_H)
#include <stdlib.h> // NOT <cstdlib>
#elif defined(INCLUDE_CMATH)
#include <cmath>
#elif defined(INCLUDE_CSTDLIB)
#include <cstdlib>
#else
#error Select a test mode.
#endif

// GH-6533 <math.h> doesn't declare abs under /Zc:cmath
void test_gh_6533() {
    // Use variables instead of literals for arguments to reveal any truncation warnings.
    int i                            = 1729;
    [[maybe_unused]] long l          = 1729L;
    [[maybe_unused]] long long ll    = 1729LL;
    [[maybe_unused]] float flt       = 3.14f;
    [[maybe_unused]] double dbl      = 3.14;
    [[maybe_unused]] long double ldb = 3.14l;

    // According to N5054 [c.math.abs] and [support.c.headers.other],
    // all abs() overloads should be available in all configurations here.
    // Our current implementation falls short of that ideal, but /Zc:cmath gets us closer.

    // abs(int) is always available.
    (void) abs(i);

    // The UCRT's <math.h> (in <corecrt_math.h>) doesn't provide abs(long) and abs(long long).
    // The STL's <__msvc_math.hpp> (in <__msvc_common_math.hpp>) fixes that deficiency.
#if defined(_MSVC_LIBC_MATH) || defined(INCLUDE_STDLIB_H) || defined(INCLUDE_CMATH) || defined(INCLUDE_CSTDLIB)
    (void) abs(l);
    (void) abs(ll);
#endif

    // In our current implementation, only <cmath> and <cstdlib> provide the floating-point overloads.
#if defined(INCLUDE_CMATH) || defined(INCLUDE_CSTDLIB)
    (void) abs(flt);
    (void) abs(dbl);
    (void) abs(ldb);
#endif
}
