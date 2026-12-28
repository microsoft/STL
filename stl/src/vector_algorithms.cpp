// Copyright (c) Microsoft Corporation.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifdef _M_CEE_PURE
#error _M_CEE_PURE should not be defined when compiling vector_algorithms.cpp.
#endif

#include <__msvc_minmax.hpp>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <limits>
#include <type_traits>

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
#include <arm_sve.h>
#include <isa_availability.h>
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
#include <arm64_neon.h>
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
#include <intrin.h>
#include <isa_availability.h>
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

namespace {
#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
    [[nodiscard]] bool _Use_avx2() noexcept {
        return __check_arch_support(__IA_SUPPORT_VECTOR256, 0) || (__isa_enabled & (1 << __ISA_AVAILABLE_AVX2));
    }

    [[nodiscard]] bool _Use_sse42() noexcept {
        return __check_arch_support(__IA_SUPPORT_SSE42, 0) || (__isa_enabled & (1 << __ISA_AVAILABLE_SSE42));
    }

    struct [[nodiscard]] _Zeroupper_on_exit { // TRANSITION, DevCom-10331414
        _Zeroupper_on_exit() = default;

        _Zeroupper_on_exit(const _Zeroupper_on_exit&)            = delete;
        _Zeroupper_on_exit& operator=(const _Zeroupper_on_exit&) = delete;

        ~_Zeroupper_on_exit() {
            _mm256_zeroupper();
        }
    };

    __m256i _Avx2_tail_mask_32(const size_t _Count_in_bytes) noexcept {
        // _Count_in_bytes must be within [0, 32].
        static constexpr unsigned int _Tail_masks[16] = {
            ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, 0, 0, 0, 0, 0, 0, 0, 0};
        return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(
            reinterpret_cast<const unsigned char*>(_Tail_masks) + (32 - _Count_in_bytes)));
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    bool _Use_FEAT_SVE() noexcept {
        constexpr int _Idx_sve   = 46; // PF_ARM_SVE_INSTRUCTIONS_AVAILABLE in <winnt.h>
        constexpr auto _Mask_sve = 1ull << _Idx_sve;
        return (__processor_features_0_63 & _Mask_sve) != 0;
    }

    bool _Use_FEAT_SVE2() noexcept {
        constexpr int _Idx_sve2   = 47; // PF_ARM_SVE2_INSTRUCTIONS_AVAILABLE in <winnt.h>
        constexpr auto _Mask_sve2 = 1ull << _Idx_sve2;
        return (__processor_features_0_63 & _Mask_sve2) != 0;
    }

    // If _Use_FEAT_SVE() is false, _Get_sve_vl_bytes() is zero.
    // Otherwise, the SVE vector length is always a power of two.
    // Arm Architecture Reference Manual for A-profile architecture, B1.4.2 "Configurable SVE vector lengths":
    // "The architecturally defined SVL set is all powers of two from 128 to 2048 bits inclusive."
    size_t _Get_sve_vl_bytes() noexcept {
        return __arm64_sve_vl; // records the result of svcntb()
    }
#endif // ^^^ defined(_M_ARM64) ^^^

    size_t _Byte_length(const void* const _First, const void* const _Last) noexcept {
        return static_cast<const unsigned char*>(_Last) - static_cast<const unsigned char*>(_First);
    }

    void _Rewind_bytes(void*& _Target, const size_t _Offset) noexcept {
        _Target = static_cast<unsigned char*>(_Target) - _Offset;
    }

    void _Rewind_bytes(const void*& _Target, const size_t _Offset) noexcept {
        _Target = static_cast<const unsigned char*>(_Target) - _Offset;
    }

    template <class _Integral>
    void _Advance_bytes(void*& _Target, const _Integral _Offset) noexcept {
        _Target = static_cast<unsigned char*>(_Target) + _Offset;
    }

    template <class _Integral>
    void _Advance_bytes(const void*& _Target, const _Integral _Offset) noexcept {
        _Target = static_cast<const unsigned char*>(_Target) + _Offset;
    }
} // unnamed namespace

extern "C" {

#if defined(_M_ARM64) || defined(_M_ARM64EC)
__declspec(noalias) void __cdecl __std_swap_ranges_trivially_swappable_noalias(
    void* _First1, void* const _Last1, void* _First2) noexcept {
    if (_Byte_length(_First1, _Last1) >= 64) {
        constexpr size_t _Mask_64 = ~((static_cast<size_t>(1) << 6) - 1);
        const void* _Stop_at      = _First1;
        _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_64);
        do {
            const uint8x16_t _Left1  = vld1q_u8(static_cast<uint8_t*>(_First1) + 0);
            const uint8x16_t _Left2  = vld1q_u8(static_cast<uint8_t*>(_First1) + 16);
            const uint8x16_t _Left3  = vld1q_u8(static_cast<uint8_t*>(_First1) + 32);
            const uint8x16_t _Left4  = vld1q_u8(static_cast<uint8_t*>(_First1) + 48);
            const uint8x16_t _Right1 = vld1q_u8(static_cast<uint8_t*>(_First2) + 0);
            const uint8x16_t _Right2 = vld1q_u8(static_cast<uint8_t*>(_First2) + 16);
            const uint8x16_t _Right3 = vld1q_u8(static_cast<uint8_t*>(_First2) + 32);
            const uint8x16_t _Right4 = vld1q_u8(static_cast<uint8_t*>(_First2) + 48);
            vst1q_u8(static_cast<uint8_t*>(_First1) + 0, _Right1);
            vst1q_u8(static_cast<uint8_t*>(_First1) + 16, _Right2);
            vst1q_u8(static_cast<uint8_t*>(_First1) + 32, _Right3);
            vst1q_u8(static_cast<uint8_t*>(_First1) + 48, _Right4);
            vst1q_u8(static_cast<uint8_t*>(_First2) + 0, _Left1);
            vst1q_u8(static_cast<uint8_t*>(_First2) + 16, _Left2);
            vst1q_u8(static_cast<uint8_t*>(_First2) + 32, _Left3);
            vst1q_u8(static_cast<uint8_t*>(_First2) + 48, _Left4);
            _Advance_bytes(_First1, 64);
            _Advance_bytes(_First2, 64);
        } while (_First1 != _Stop_at);
    }

    if (_Byte_length(_First1, _Last1) >= 32) {
        const uint8x16_t _Left1  = vld1q_u8(static_cast<uint8_t*>(_First1) + 0);
        const uint8x16_t _Left2  = vld1q_u8(static_cast<uint8_t*>(_First1) + 16);
        const uint8x16_t _Right1 = vld1q_u8(static_cast<uint8_t*>(_First2) + 0);
        const uint8x16_t _Right2 = vld1q_u8(static_cast<uint8_t*>(_First2) + 16);
        vst1q_u8(static_cast<uint8_t*>(_First1) + 0, _Right1);
        vst1q_u8(static_cast<uint8_t*>(_First1) + 16, _Right2);
        vst1q_u8(static_cast<uint8_t*>(_First2) + 0, _Left1);
        vst1q_u8(static_cast<uint8_t*>(_First2) + 16, _Left2);
        _Advance_bytes(_First1, 32);
        _Advance_bytes(_First2, 32);
    }

    if (_Byte_length(_First1, _Last1) >= 16) {
        const uint8x16_t _Left  = vld1q_u8(static_cast<uint8_t*>(_First1));
        const uint8x16_t _Right = vld1q_u8(static_cast<uint8_t*>(_First2));
        vst1q_u8(static_cast<uint8_t*>(_First1), _Right);
        vst1q_u8(static_cast<uint8_t*>(_First2), _Left);
        _Advance_bytes(_First1, 16);
        _Advance_bytes(_First2, 16);
    }

    if (_Byte_length(_First1, _Last1) >= 8) {
        const uint8x8_t _Left  = vld1_u8(static_cast<uint8_t*>(_First1));
        const uint8x8_t _Right = vld1_u8(static_cast<uint8_t*>(_First2));
        vst1_u8(static_cast<uint8_t*>(_First1), _Right);
        vst1_u8(static_cast<uint8_t*>(_First2), _Left);
        _Advance_bytes(_First1, 8);
        _Advance_bytes(_First2, 8);
    }

    if (_Byte_length(_First1, _Last1) >= 4) {
        uint32x2_t _Left  = vdup_n_u32(0);
        uint32x2_t _Right = vdup_n_u32(0);
        _Left             = vld1_lane_u32(static_cast<uint32_t*>(_First1), _Left, 0);
        _Right            = vld1_lane_u32(static_cast<uint32_t*>(_First2), _Right, 0);
        vst1_lane_u32(static_cast<uint32_t*>(_First1), _Right, 0);
        vst1_lane_u32(static_cast<uint32_t*>(_First2), _Left, 0);
        _Advance_bytes(_First1, 4);
        _Advance_bytes(_First2, 4);
    }

    auto _First1c = static_cast<unsigned char*>(_First1);
    auto _First2c = static_cast<unsigned char*>(_First2);
    for (; _First1c != _Last1; ++_First1c, ++_First2c) {
        const unsigned char _Ch = *_First1c;
        *_First1c               = *_First2c;
        *_First2c               = _Ch;
    }
}
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
__declspec(noalias) void __cdecl __std_swap_ranges_trivially_swappable_noalias(
    void* _First1, void* const _Last1, void* _First2) noexcept {
    constexpr size_t _Mask_32 = ~((static_cast<size_t>(1) << 5) - 1);
    if (_Byte_length(_First1, _Last1) >= 32 && _Use_avx2()) {
        const void* _Stop_at = _First1;
        _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_32);
        do {
            const __m256i _Left  = _mm256_loadu_si256(static_cast<__m256i*>(_First1));
            const __m256i _Right = _mm256_loadu_si256(static_cast<__m256i*>(_First2));
            _mm256_storeu_si256(static_cast<__m256i*>(_First1), _Right);
            _mm256_storeu_si256(static_cast<__m256i*>(_First2), _Left);
            _Advance_bytes(_First1, 32);
            _Advance_bytes(_First2, 32);
        } while (_First1 != _Stop_at);

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    }

    constexpr size_t _Mask_16 = ~((static_cast<size_t>(1) << 4) - 1);
    if (_Byte_length(_First1, _Last1) >= 16 && _Use_sse42()) {
        const void* _Stop_at = _First1;
        _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_16);
        do {
            const __m128i _Left  = _mm_loadu_si128(static_cast<__m128i*>(_First1));
            const __m128i _Right = _mm_loadu_si128(static_cast<__m128i*>(_First2));
            _mm_storeu_si128(static_cast<__m128i*>(_First1), _Right);
            _mm_storeu_si128(static_cast<__m128i*>(_First2), _Left);
            _Advance_bytes(_First1, 16);
            _Advance_bytes(_First2, 16);
        } while (_First1 != _Stop_at);
    }

#ifdef _WIN64
    constexpr size_t _Mask_8 = ~((static_cast<size_t>(1) << 3) - 1);
    if (_Byte_length(_First1, _Last1) >= 8) {
        const void* _Stop_at = _First1;
        _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_8);
        do {
            unsigned long long _Left;
            unsigned long long _Right;
            memcpy(&_Left, _First1, 8);
            memcpy(&_Right, _First2, 8);
            memcpy(_First1, &_Right, 8);
            memcpy(_First2, &_Left, 8);
            _Advance_bytes(_First1, 8);
            _Advance_bytes(_First2, 8);
        } while (_First1 != _Stop_at);
    }
#else // ^^^ 64-bit / 32-bit vvv
    constexpr size_t _Mask_4 = ~((static_cast<size_t>(1) << 2) - 1);
    if (_Byte_length(_First1, _Last1) >= 4) {
        const void* _Stop_at = _First1;
        _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_4);
        do {
            unsigned long _Left;
            unsigned long _Right;
            memcpy(&_Left, _First1, 4);
            memcpy(&_Right, _First2, 4);
            memcpy(_First1, &_Right, 4);
            memcpy(_First2, &_Left, 4);
            _Advance_bytes(_First1, 4);
            _Advance_bytes(_First2, 4);
        } while (_First1 != _Stop_at);
    }
#endif // ^^^ 32-bit ^^^

    auto _First1c = static_cast<unsigned char*>(_First1);
    auto _First2c = static_cast<unsigned char*>(_First2);
    for (; _First1c != _Last1; ++_First1c, ++_First2c) {
        const unsigned char _Ch = *_First1c;
        *_First1c               = *_First2c;
        *_First2c               = _Ch;
    }
}

#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

#ifndef _M_ARM64
// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
void* __cdecl __std_swap_ranges_trivially_swappable(
    void* const _First1, void* const _Last1, void* const _First2) noexcept {
    __std_swap_ranges_trivially_swappable_noalias(_First1, _Last1, _First2);
    return static_cast<char*>(_First2) + (static_cast<char*>(_Last1) - static_cast<char*>(_First1));
}
#endif // ^^^ !defined(_M_ARM64) ^^^

} // extern "C"

namespace {
    namespace _Rotating {
        // The 'rotate' algorithm can be implemented:
        //  - using 'reverse' on the parts and the whole
        //  - using 'swap_ranges' repeatedly
        // If both are vectorized, the latter is generally faster, due to avoiding extra swizzling.
        //
        // On top of 'swap_ranges' the following optimizations are made:
        //  - using a temporary buffer (on the stack), if one of the parts is small enough
        //  - 'swap_ranges' with more than two ranges
        //
        // When swapping multiple ranges, the more ranges the fewer operations, however:
        //  - determining the number of ranges at runtime will require more instructions to manage it
        //  - adding more code paths will spend more instruction cache and will fail branch prediction more often
        //  - going way too far with the number of ranges may interfere with prefetching
        //
        // We implement the 'swap_ranges' approach with a small temporary buffer and swapping three ranges.

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        void __forceinline _Swap_3_ranges(void* _First1, void* const _Last1, void* _First2, void* _First3) noexcept {
            if (_Byte_length(_First1, _Last1) >= 64) {
                constexpr size_t _Mask_64 = ~((static_cast<size_t>(1) << 6) - 1);
                const void* _Stop_at      = _First1;
                _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_64);
                do {
                    const uint8x16_t _Val1Lo1 = vld1q_u8(static_cast<uint8_t*>(_First1) + 0);
                    const uint8x16_t _Val1Lo2 = vld1q_u8(static_cast<uint8_t*>(_First1) + 16);
                    const uint8x16_t _Val1Hi1 = vld1q_u8(static_cast<uint8_t*>(_First1) + 32);
                    const uint8x16_t _Val1Hi2 = vld1q_u8(static_cast<uint8_t*>(_First1) + 48);
                    const uint8x16_t _Val2Lo1 = vld1q_u8(static_cast<uint8_t*>(_First2) + 0);
                    const uint8x16_t _Val2Lo2 = vld1q_u8(static_cast<uint8_t*>(_First2) + 16);
                    const uint8x16_t _Val2Hi1 = vld1q_u8(static_cast<uint8_t*>(_First2) + 32);
                    const uint8x16_t _Val2Hi2 = vld1q_u8(static_cast<uint8_t*>(_First2) + 48);
                    const uint8x16_t _Val3Lo1 = vld1q_u8(static_cast<uint8_t*>(_First3) + 0);
                    const uint8x16_t _Val3Lo2 = vld1q_u8(static_cast<uint8_t*>(_First3) + 16);
                    const uint8x16_t _Val3Hi1 = vld1q_u8(static_cast<uint8_t*>(_First3) + 32);
                    const uint8x16_t _Val3Hi2 = vld1q_u8(static_cast<uint8_t*>(_First3) + 48);
                    vst1q_u8(static_cast<uint8_t*>(_First1) + 0, _Val2Lo1);
                    vst1q_u8(static_cast<uint8_t*>(_First1) + 16, _Val2Lo2);
                    vst1q_u8(static_cast<uint8_t*>(_First1) + 32, _Val2Hi1);
                    vst1q_u8(static_cast<uint8_t*>(_First1) + 48, _Val2Hi2);
                    vst1q_u8(static_cast<uint8_t*>(_First2) + 0, _Val3Lo1);
                    vst1q_u8(static_cast<uint8_t*>(_First2) + 16, _Val3Lo2);
                    vst1q_u8(static_cast<uint8_t*>(_First2) + 32, _Val3Hi1);
                    vst1q_u8(static_cast<uint8_t*>(_First2) + 48, _Val3Hi2);
                    vst1q_u8(static_cast<uint8_t*>(_First3) + 0, _Val1Lo1);
                    vst1q_u8(static_cast<uint8_t*>(_First3) + 16, _Val1Lo2);
                    vst1q_u8(static_cast<uint8_t*>(_First3) + 32, _Val1Hi1);
                    vst1q_u8(static_cast<uint8_t*>(_First3) + 48, _Val1Hi2);
                    _Advance_bytes(_First1, 64);
                    _Advance_bytes(_First2, 64);
                    _Advance_bytes(_First3, 64);
                } while (_First1 != _Stop_at);
            }

            if (_Byte_length(_First1, _Last1) >= 32) {
                const uint8x16_t _Val1Lo = vld1q_u8(static_cast<uint8_t*>(_First1) + 0);
                const uint8x16_t _Val1Hi = vld1q_u8(static_cast<uint8_t*>(_First1) + 16);
                const uint8x16_t _Val2Lo = vld1q_u8(static_cast<uint8_t*>(_First2) + 0);
                const uint8x16_t _Val2Hi = vld1q_u8(static_cast<uint8_t*>(_First2) + 16);
                const uint8x16_t _Val3Lo = vld1q_u8(static_cast<uint8_t*>(_First3) + 0);
                const uint8x16_t _Val3Hi = vld1q_u8(static_cast<uint8_t*>(_First3) + 16);
                vst1q_u8(static_cast<uint8_t*>(_First1) + 0, _Val2Lo);
                vst1q_u8(static_cast<uint8_t*>(_First1) + 16, _Val2Hi);
                vst1q_u8(static_cast<uint8_t*>(_First2) + 0, _Val3Lo);
                vst1q_u8(static_cast<uint8_t*>(_First2) + 16, _Val3Hi);
                vst1q_u8(static_cast<uint8_t*>(_First3) + 0, _Val1Lo);
                vst1q_u8(static_cast<uint8_t*>(_First3) + 16, _Val1Hi);
                _Advance_bytes(_First1, 32);
                _Advance_bytes(_First2, 32);
                _Advance_bytes(_First3, 32);
            }

            if (_Byte_length(_First1, _Last1) >= 16) {
                const uint8x16_t _Val1 = vld1q_u8(static_cast<uint8_t*>(_First1));
                const uint8x16_t _Val2 = vld1q_u8(static_cast<uint8_t*>(_First2));
                const uint8x16_t _Val3 = vld1q_u8(static_cast<uint8_t*>(_First3));
                vst1q_u8(static_cast<uint8_t*>(_First1), _Val2);
                vst1q_u8(static_cast<uint8_t*>(_First2), _Val3);
                vst1q_u8(static_cast<uint8_t*>(_First3), _Val1);
                _Advance_bytes(_First1, 16);
                _Advance_bytes(_First2, 16);
                _Advance_bytes(_First3, 16);
            }

            if (_Byte_length(_First1, _Last1) >= 8) {
                const uint8x8_t _Val1 = vld1_u8(static_cast<uint8_t*>(_First1));
                const uint8x8_t _Val2 = vld1_u8(static_cast<uint8_t*>(_First2));
                const uint8x8_t _Val3 = vld1_u8(static_cast<uint8_t*>(_First3));
                vst1_u8(static_cast<uint8_t*>(_First1), _Val2);
                vst1_u8(static_cast<uint8_t*>(_First2), _Val3);
                vst1_u8(static_cast<uint8_t*>(_First3), _Val1);
                _Advance_bytes(_First1, 8);
                _Advance_bytes(_First2, 8);
                _Advance_bytes(_First3, 8);
            }

            if (_Byte_length(_First1, _Last1) >= 4) {
                uint32x2_t _Val1 = vdup_n_u32(0);
                uint32x2_t _Val2 = vdup_n_u32(0);
                uint32x2_t _Val3 = vdup_n_u32(0);
                _Val1            = vld1_lane_u32(static_cast<uint32_t*>(_First1), _Val1, 0);
                _Val2            = vld1_lane_u32(static_cast<uint32_t*>(_First2), _Val2, 0);
                _Val3            = vld1_lane_u32(static_cast<uint32_t*>(_First3), _Val3, 0);
                vst1_lane_u32(static_cast<uint32_t*>(_First1), _Val2, 0);
                vst1_lane_u32(static_cast<uint32_t*>(_First2), _Val3, 0);
                vst1_lane_u32(static_cast<uint32_t*>(_First3), _Val1, 0);
                _Advance_bytes(_First1, 4);
                _Advance_bytes(_First2, 4);
                _Advance_bytes(_First3, 4);
            }

            auto _First1c = static_cast<unsigned char*>(_First1);
            auto _First2c = static_cast<unsigned char*>(_First2);
            auto _First3c = static_cast<unsigned char*>(_First3);
            for (; _First1c != _Last1; ++_First1c, ++_First2c, ++_First3c) {
                const unsigned char _Ch = *_First1c;
                *_First1c               = *_First2c;
                *_First2c               = *_First3c;
                *_First3c               = _Ch;
            }
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        void _Swap_3_ranges(void* _First1, void* const _Last1, void* _First2, void* _First3) noexcept {
            constexpr size_t _Mask_32 = ~((static_cast<size_t>(1) << 5) - 1);
            if (_Byte_length(_First1, _Last1) >= 32 && _Use_avx2()) {
                const void* _Stop_at = _First1;
                _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_32);
                do {
                    const __m256i _Val1 = _mm256_loadu_si256(static_cast<__m256i*>(_First1));
                    const __m256i _Val2 = _mm256_loadu_si256(static_cast<__m256i*>(_First2));
                    const __m256i _Val3 = _mm256_loadu_si256(static_cast<__m256i*>(_First3));
                    _mm256_storeu_si256(static_cast<__m256i*>(_First1), _Val2);
                    _mm256_storeu_si256(static_cast<__m256i*>(_First2), _Val3);
                    _mm256_storeu_si256(static_cast<__m256i*>(_First3), _Val1);
                    _Advance_bytes(_First1, 32);
                    _Advance_bytes(_First2, 32);
                    _Advance_bytes(_First3, 32);
                } while (_First1 != _Stop_at);

                _mm256_zeroupper(); // TRANSITION, DevCom-10331414
            }

            constexpr size_t _Mask_16 = ~((static_cast<size_t>(1) << 4) - 1);
            if (_Byte_length(_First1, _Last1) >= 16 && _Use_sse42()) {
                const void* _Stop_at = _First1;
                _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_16);
                do {
                    const __m128i _Val1 = _mm_loadu_si128(static_cast<__m128i*>(_First1));
                    const __m128i _Val2 = _mm_loadu_si128(static_cast<__m128i*>(_First2));
                    const __m128i _Val3 = _mm_loadu_si128(static_cast<__m128i*>(_First3));
                    _mm_storeu_si128(static_cast<__m128i*>(_First1), _Val2);
                    _mm_storeu_si128(static_cast<__m128i*>(_First2), _Val3);
                    _mm_storeu_si128(static_cast<__m128i*>(_First3), _Val1);
                    _Advance_bytes(_First1, 16);
                    _Advance_bytes(_First2, 16);
                    _Advance_bytes(_First3, 16);
                } while (_First1 != _Stop_at);
            }

#ifdef _WIN64
            constexpr size_t _Mask_8 = ~((static_cast<size_t>(1) << 3) - 1);
            if (_Byte_length(_First1, _Last1) >= 8) {
                const void* _Stop_at = _First1;
                _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_8);
                do {
                    unsigned long long _Val1;
                    unsigned long long _Val2;
                    unsigned long long _Val3;
                    memcpy(&_Val1, _First1, 8);
                    memcpy(&_Val2, _First2, 8);
                    memcpy(&_Val3, _First3, 8);
                    memcpy(_First1, &_Val2, 8);
                    memcpy(_First2, &_Val3, 8);
                    memcpy(_First3, &_Val1, 8);
                    _Advance_bytes(_First1, 8);
                    _Advance_bytes(_First2, 8);
                    _Advance_bytes(_First3, 8);
                } while (_First1 != _Stop_at);
            }
#else // ^^^ 64-bit / 32-bit vvv
            constexpr size_t _Mask_4 = ~((static_cast<size_t>(1) << 2) - 1);
            if (_Byte_length(_First1, _Last1) >= 4) {
                const void* _Stop_at = _First1;
                _Advance_bytes(_Stop_at, _Byte_length(_First1, _Last1) & _Mask_4);
                do {
                    unsigned long _Val1;
                    unsigned long _Val2;
                    unsigned long _Val3;
                    memcpy(&_Val1, _First1, 4);
                    memcpy(&_Val2, _First2, 4);
                    memcpy(&_Val3, _First3, 4);
                    memcpy(_First1, &_Val2, 4);
                    memcpy(_First2, &_Val3, 4);
                    memcpy(_First3, &_Val1, 4);
                    _Advance_bytes(_First1, 4);
                    _Advance_bytes(_First2, 4);
                    _Advance_bytes(_First3, 4);
                } while (_First1 != _Stop_at);
            }
#endif // ^^^ 32-bit ^^^

            auto _First1c = static_cast<unsigned char*>(_First1);
            auto _First2c = static_cast<unsigned char*>(_First2);
            auto _First3c = static_cast<unsigned char*>(_First3);
            for (; _First1c != _Last1; ++_First1c, ++_First2c, ++_First3c) {
                const unsigned char _Ch = *_First1c;
                *_First1c               = *_First2c;
                *_First2c               = *_First3c;
                *_First3c               = _Ch;
            }
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        constexpr size_t _Buf_size = 512;

        bool _Use_buffer(const size_t _Smaller, const size_t _Larger) noexcept {
            return _Smaller <= _Buf_size && (_Smaller <= 128 || _Larger >= _Smaller * 2);
        }
    } // namespace _Rotating
} // unnamed namespace

extern "C" {

__declspec(noalias) void __stdcall __std_rotate(void* _First, void* const _Mid, void* _Last) noexcept {
    unsigned char _Buf[_Rotating::_Buf_size];

    for (;;) {
        const size_t _Left  = _Byte_length(_First, _Mid);
        const size_t _Right = _Byte_length(_Mid, _Last);

        if (_Left <= _Right) {
            if (_Left == 0) {
                break;
            }

            if (_Rotating::_Use_buffer(_Left, _Right)) {
                memcpy(_Buf, _First, _Left);
                memmove(_First, _Mid, _Right);
                _Advance_bytes(_First, _Right);
                memcpy(_First, _Buf, _Left);
                break;
            }

            void* _Mid2 = _Last;
            _Rewind_bytes(_Mid2, _Left);
            if (_Left * 2 > _Right) {
                __std_swap_ranges_trivially_swappable_noalias(_Mid2, _Last, _First);
                _Last = _Mid2;
            } else {
                void* _Mid3 = _Mid2;
                _Rewind_bytes(_Mid3, _Left);
                _Rotating::_Swap_3_ranges(_Mid2, _Last, _First, _Mid3);
                _Last = _Mid3;
            }
        } else {
            if (_Right == 0) {
                break;
            }

            if (_Rotating::_Use_buffer(_Right, _Left)) {
                _Rewind_bytes(_Last, _Right);
                memcpy(_Buf, _Last, _Right);
                void* _Mid2 = _First;
                _Advance_bytes(_Mid2, _Right);
                memmove(_Mid2, _First, _Left);
                memcpy(_First, _Buf, _Right);
                break;
            }

            if (_Right * 2 > _Left) {
                __std_swap_ranges_trivially_swappable_noalias(_Mid, _Last, _First);
                _Advance_bytes(_First, _Right);
            } else {
                void* _Mid2 = _First;
                _Advance_bytes(_Mid2, _Right);
                _Rotating::_Swap_3_ranges(_Mid, _Last, _Mid2, _First);
                _Advance_bytes(_First, _Right * 2);
            }
        }
    }
}

} // extern "C"

namespace {
    namespace _Reversing {
        template <class _BidIt>
        void _Reverse_tail(_BidIt _First, _BidIt _Last) noexcept {
            for (; _First != _Last && _First != --_Last; ++_First) {
                const auto _Temp = *_First;
                *_First          = *_Last;
                *_Last           = _Temp;
            }
        }

        template <class _BidIt, class _OutIt>
        void _Reverse_copy_tail(const _BidIt _First, _BidIt _Last, _OutIt _Dest) noexcept {
            while (_First != _Last) {
                *_Dest++ = *--_Last;
            }
        }

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_1 {
            static uint8x8_t _Rev(const uint8x8_t _Val) noexcept {
                return vrev64_u8(_Val);
            }

            static uint8x16_t _Rev(const uint8x16_t _Val) noexcept {
                static constexpr uint8_t _Idx_arr[16] = {15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
                const auto _Idx                       = vld1q_u8(_Idx_arr);
                return vqtbl1q_u8(_Val, _Idx);
            }
        };

        struct _Traits_2 {
            static uint8x8_t _Rev(const uint8x8_t _Val) noexcept {
                return vreinterpret_u8_u16(vrev64_u16(vreinterpret_u16_u8(_Val)));
            }

            static uint8x16_t _Rev(const uint8x16_t _Val) noexcept {
                static constexpr uint8_t _Idx_arr[16] = {14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3, 0, 1};
                const auto _Idx                       = vld1q_u8(_Idx_arr);
                return vqtbl1q_u8(_Val, _Idx);
            }
        };

        struct _Traits_4 {
            static uint8x8_t _Rev(const uint8x8_t _Val) noexcept {
                return vreinterpret_u8_u32(vrev64_u32(vreinterpret_u32_u8(_Val)));
            }

            static uint8x16_t _Rev(const uint8x16_t _Val) noexcept {
                static constexpr uint8_t _Idx_arr[16] = {12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3};
                const auto _Idx                       = vld1q_u8(_Idx_arr);
                return vqtbl1q_u8(_Val, _Idx);
            }
        };

        struct _Traits_8 {
            static uint8x8_t _Rev(const uint8x8_t _Val) noexcept {
                return _Val;
            }

            static uint8x16_t _Rev(const uint8x16_t _Val) noexcept {
                return vextq_u8(_Val, _Val, 8);
            }
        };

        template <class _Traits, class _Ty>
        __declspec(noalias) void __cdecl _Reverse_impl(void* _First, void* _Last) noexcept {
            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 64) {
                const void* _Stop_at      = _First;
                constexpr size_t _Mask_32 = ~((static_cast<size_t>(1) << 5) - 1);
                _Advance_bytes(_Stop_at, (_Length >> 1) & _Mask_32);
                do {
                    _Advance_bytes(_Last, -32);

                    const uint8x16_t _Left1  = vld1q_u8(static_cast<uint8_t*>(_First) + 0);
                    const uint8x16_t _Left2  = vld1q_u8(static_cast<uint8_t*>(_First) + 16);
                    const uint8x16_t _Right1 = vld1q_u8(static_cast<uint8_t*>(_Last) + 0);
                    const uint8x16_t _Right2 = vld1q_u8(static_cast<uint8_t*>(_Last) + 16);

                    const uint8x16_t _Left1_reversed  = _Traits::_Rev(_Left1);
                    const uint8x16_t _Left2_reversed  = _Traits::_Rev(_Left2);
                    const uint8x16_t _Right1_reversed = _Traits::_Rev(_Right1);
                    const uint8x16_t _Right2_reversed = _Traits::_Rev(_Right2);

                    vst1q_u8(static_cast<uint8_t*>(_First) + 0, _Right2_reversed);
                    vst1q_u8(static_cast<uint8_t*>(_First) + 16, _Right1_reversed);
                    vst1q_u8(static_cast<uint8_t*>(_Last) + 0, _Left2_reversed);
                    vst1q_u8(static_cast<uint8_t*>(_Last) + 16, _Left1_reversed);

                    _Advance_bytes(_First, 32);
                } while (_First != _Stop_at);
            }

            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 32) {
                _Advance_bytes(_Last, -16);
                const uint8x16_t _Left  = vld1q_u8(static_cast<uint8_t*>(_First));
                const uint8x16_t _Right = vld1q_u8(static_cast<uint8_t*>(_Last));

                const uint8x16_t _Left_reversed  = _Traits::_Rev(_Left);
                const uint8x16_t _Right_reversed = _Traits::_Rev(_Right);

                vst1q_u8(static_cast<uint8_t*>(_First), _Right_reversed);
                vst1q_u8(static_cast<uint8_t*>(_Last), _Left_reversed);
                _Advance_bytes(_First, 16);
            }

            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 16) {
                _Advance_bytes(_Last, -8);
                const uint8x8_t _Left  = vld1_u8(static_cast<uint8_t*>(_First));
                const uint8x8_t _Right = vld1_u8(static_cast<uint8_t*>(_Last));

                const uint8x8_t _Left_reversed  = _Traits::_Rev(_Left);
                const uint8x8_t _Right_reversed = _Traits::_Rev(_Right);

                vst1_u8(static_cast<uint8_t*>(_First), _Right_reversed);
                vst1_u8(static_cast<uint8_t*>(_Last), _Left_reversed);
                _Advance_bytes(_First, 8);
            }

            if constexpr (sizeof(_Ty) < 8) {
                if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 8) {
                    _Advance_bytes(_Last, -8);

                    // Intentional overlapped loads/stores: read both sides first, then write.
                    const uint8x8_t _Left  = vld1_u8(static_cast<uint8_t*>(_First));
                    const uint8x8_t _Right = vld1_u8(static_cast<uint8_t*>(_Last));

                    const uint8x8_t _Left_reversed  = _Traits::_Rev(_Left);
                    const uint8x8_t _Right_reversed = _Traits::_Rev(_Right);

                    vst1_u8(static_cast<uint8_t*>(_First), _Right_reversed);
                    vst1_u8(static_cast<uint8_t*>(_Last), _Left_reversed);

                    // Overlapped stores cover any 8-15B remainder, so do not fall through to scalar tail.
                    return;
                }
            }

            if constexpr (sizeof(_Ty) < 4) {
                _Reverse_tail(static_cast<_Ty*>(_First), static_cast<_Ty*>(_Last));
            }
        }

        template <class _Traits, class _Ty>
        __declspec(noalias) void __cdecl _Reverse_copy_impl(
            const void* _First, const void* _Last, void* _Dest) noexcept {
            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 64) {
                const void* _Stop_at      = _Dest;
                constexpr size_t _Mask_64 = ~((static_cast<size_t>(1) << 6) - 1);
                _Advance_bytes(_Stop_at, _Length & _Mask_64);
                do {
                    _Advance_bytes(_Last, -64);
                    const uint8x16_t _Block1 = vld1q_u8(static_cast<const uint8_t*>(_Last) + 0);
                    const uint8x16_t _Block2 = vld1q_u8(static_cast<const uint8_t*>(_Last) + 16);
                    const uint8x16_t _Block3 = vld1q_u8(static_cast<const uint8_t*>(_Last) + 32);
                    const uint8x16_t _Block4 = vld1q_u8(static_cast<const uint8_t*>(_Last) + 48);

                    const uint8x16_t _Block1_reversed = _Traits::_Rev(_Block1);
                    const uint8x16_t _Block2_reversed = _Traits::_Rev(_Block2);
                    const uint8x16_t _Block3_reversed = _Traits::_Rev(_Block3);
                    const uint8x16_t _Block4_reversed = _Traits::_Rev(_Block4);

                    vst1q_u8(static_cast<uint8_t*>(_Dest) + 0, _Block4_reversed);
                    vst1q_u8(static_cast<uint8_t*>(_Dest) + 16, _Block3_reversed);
                    vst1q_u8(static_cast<uint8_t*>(_Dest) + 32, _Block2_reversed);
                    vst1q_u8(static_cast<uint8_t*>(_Dest) + 48, _Block1_reversed);
                    _Advance_bytes(_Dest, 64);
                } while (_Dest != _Stop_at);
            }

            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 32) {
                _Advance_bytes(_Last, -32);
                const uint8x16_t _Block1 = vld1q_u8(static_cast<const uint8_t*>(_Last) + 0);
                const uint8x16_t _Block2 = vld1q_u8(static_cast<const uint8_t*>(_Last) + 16);

                const uint8x16_t _Block1_reversed = _Traits::_Rev(_Block1);
                const uint8x16_t _Block2_reversed = _Traits::_Rev(_Block2);

                vst1q_u8(static_cast<uint8_t*>(_Dest) + 0, _Block2_reversed);
                vst1q_u8(static_cast<uint8_t*>(_Dest) + 16, _Block1_reversed);
                _Advance_bytes(_Dest, 32);
            }

            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 16) {
                _Advance_bytes(_Last, -16);
                const uint8x16_t _Block          = vld1q_u8(static_cast<const uint8_t*>(_Last));
                const uint8x16_t _Block_reversed = _Traits::_Rev(_Block);
                vst1q_u8(static_cast<uint8_t*>(_Dest), _Block_reversed);
                _Advance_bytes(_Dest, 16);
            }

            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 8) {
                _Advance_bytes(_Last, -8);
                const uint8x8_t _Block          = vld1_u8(static_cast<const uint8_t*>(_Last));
                const uint8x8_t _Block_reversed = _Traits::_Rev(_Block);
                vst1_u8(static_cast<uint8_t*>(_Dest), _Block_reversed);
                _Advance_bytes(_Dest, 8);
            }

            if constexpr (sizeof(_Ty) < 8) {
                _Reverse_copy_tail(
                    static_cast<const _Ty*>(_First), static_cast<const _Ty*>(_Last), static_cast<_Ty*>(_Dest));
            }
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_1 {
            static __m256i _Rev_avx(const __m256i _Val) noexcept {
                const __m256i _Reverse_char_lanes_avx = _mm256_set_epi8( //
                    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, //
                    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);

                const __m256i _Perm = _mm256_permute4x64_epi64(_Val, _MM_SHUFFLE(1, 0, 3, 2));
                return _mm256_shuffle_epi8(_Perm, _Reverse_char_lanes_avx);
            }

            static __m128i _Rev_sse(const __m128i _Val) noexcept {
                const __m128i _Reverse_char_sse = _mm_set_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
                return _mm_shuffle_epi8(_Val, _Reverse_char_sse);
            }
        };

        struct _Traits_2 {
            static __m256i _Rev_avx(const __m256i _Val) noexcept {
                const __m256i _Reverse_short_lanes_avx = _mm256_set_epi8( //
                    1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14, //
                    1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14);

                const __m256i _Perm = _mm256_permute4x64_epi64(_Val, _MM_SHUFFLE(1, 0, 3, 2));
                return _mm256_shuffle_epi8(_Perm, _Reverse_short_lanes_avx);
            }

            static __m128i _Rev_sse(const __m128i _Val) noexcept {
                const __m128i _Reverse_short_sse = _mm_set_epi8(1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14);
                return _mm_shuffle_epi8(_Val, _Reverse_short_sse);
            }
        };

        struct _Traits_4 {
            static __m256i _Rev_avx(const __m256i _Val) noexcept {
                const __m256i _Shuf = _mm256_set_epi32(0, 1, 2, 3, 4, 5, 6, 7);
                return _mm256_permutevar8x32_epi32(_Val, _Shuf);
            }

            static __m128i _Rev_sse(const __m128i _Val) noexcept {
                return _mm_shuffle_epi32(_Val, _MM_SHUFFLE(0, 1, 2, 3));
            }
        };

        struct _Traits_8 {
            static __m256i _Rev_avx(const __m256i _Val) noexcept {
                return _mm256_permute4x64_epi64(_Val, _MM_SHUFFLE(0, 1, 2, 3));
            }

            static __m128i _Rev_sse(const __m128i _Val) noexcept {
                return _mm_shuffle_epi32(_Val, _MM_SHUFFLE(1, 0, 3, 2));
            }
        };

        __m256i _Avx2_rev_tail_mask_32(const size_t _Count_in_bytes) noexcept {
            // _Count_in_bytes must be within [0, 32].
            static constexpr unsigned int _Tail_masks[16] = {
                0, 0, 0, 0, 0, 0, 0, 0, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u};
            return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(
                reinterpret_cast<const unsigned char*>(_Tail_masks) + _Count_in_bytes));
        }

        template <class _Traits, class _Ty>
        __declspec(noalias) void __cdecl _Reverse_impl(void* _First, void* _Last) noexcept {
            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 64 && _Use_avx2()) {
                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, (_Length >> 1) & ~size_t{0x1F});
                do {
                    _Advance_bytes(_Last, -32);
                    const __m256i _Left           = _mm256_loadu_si256(static_cast<__m256i*>(_First));
                    const __m256i _Right          = _mm256_loadu_si256(static_cast<__m256i*>(_Last));
                    const __m256i _Left_reversed  = _Traits::_Rev_avx(_Left);
                    const __m256i _Right_reversed = _Traits::_Rev_avx(_Right);
                    _mm256_storeu_si256(static_cast<__m256i*>(_First), _Right_reversed);
                    _mm256_storeu_si256(static_cast<__m256i*>(_Last), _Left_reversed);
                    _Advance_bytes(_First, 32);
                } while (_First != _Stop_at);

                _mm256_zeroupper(); // TRANSITION, DevCom-10331414
            }

            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 32 && _Use_sse42()) {
                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, (_Length >> 1) & ~size_t{0xF});
                do {
                    _Advance_bytes(_Last, -16);
                    const __m128i _Left           = _mm_loadu_si128(static_cast<__m128i*>(_First));
                    const __m128i _Right          = _mm_loadu_si128(static_cast<__m128i*>(_Last));
                    const __m128i _Left_reversed  = _Traits::_Rev_sse(_Left);
                    const __m128i _Right_reversed = _Traits::_Rev_sse(_Right);
                    _mm_storeu_si128(static_cast<__m128i*>(_First), _Right_reversed);
                    _mm_storeu_si128(static_cast<__m128i*>(_Last), _Left_reversed);
                    _Advance_bytes(_First, 16);
                } while (_First != _Stop_at);
            }

            _Reverse_tail(static_cast<_Ty*>(_First), static_cast<_Ty*>(_Last));
        }

        template <class _Traits, class _Ty>
        __declspec(noalias) void __cdecl _Reverse_copy_impl(
            const void* _First, const void* _Last, void* _Dest) noexcept {
            if (const size_t _Length = _Byte_length(_First, _Last); _Length >= 32 && _Use_avx2()) {
                const void* _Stop_at = _Dest;
                _Advance_bytes(_Stop_at, _Length & ~size_t{0x1F});
                do {
                    _Advance_bytes(_Last, -32);
                    const __m256i _Block          = _mm256_loadu_si256(static_cast<const __m256i*>(_Last));
                    const __m256i _Block_reversed = _Traits::_Rev_avx(_Block);
                    _mm256_storeu_si256(static_cast<__m256i*>(_Dest), _Block_reversed);
                    _Advance_bytes(_Dest, 32);
                } while (_Dest != _Stop_at);

                if (const size_t _Avx_tail = _Length & 0x1C; _Avx_tail != 0) {
                    _Advance_bytes(_Last, -32);
                    const __m256i _Mask           = _Avx2_tail_mask_32(_Avx_tail);
                    const __m256i _Rev_mask       = _Avx2_rev_tail_mask_32(_Avx_tail);
                    const __m256i _Block          = _mm256_maskload_epi32(static_cast<const int*>(_Last), _Rev_mask);
                    const __m256i _Block_reversed = _Traits::_Rev_avx(_Block);
                    _mm256_maskstore_epi32(static_cast<int*>(_Dest), _Mask, _Block_reversed);
                    if constexpr (sizeof(_Ty) < 4) {
                        _Advance_bytes(_Dest, _Avx_tail);
                        _Advance_bytes(_Last, 32 - _Avx_tail);
                    }
                }

                _mm256_zeroupper(); // TRANSITION, DevCom-10331414

                if constexpr (sizeof(_Ty) >= 4) {
                    return;
                }
            } else if (_Length >= 16 && _Use_sse42()) {
                const void* _Stop_at = _Dest;
                _Advance_bytes(_Stop_at, _Length & ~size_t{0xF});
                do {
                    _Advance_bytes(_Last, -16);
                    const __m128i _Block          = _mm_loadu_si128(static_cast<const __m128i*>(_Last));
                    const __m128i _Block_reversed = _Traits::_Rev_sse(_Block);
                    _mm_storeu_si128(static_cast<__m128i*>(_Dest), _Block_reversed);
                    _Advance_bytes(_Dest, 16);
                } while (_Dest != _Stop_at);
            }

            _Reverse_copy_tail(
                static_cast<const _Ty*>(_First), static_cast<const _Ty*>(_Last), static_cast<_Ty*>(_Dest));
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
    } // namespace _Reversing
} // unnamed namespace

extern "C" {

__declspec(noalias) void __cdecl __std_reverse_trivially_swappable_1(void* _First, void* _Last) noexcept {
    _Reversing::_Reverse_impl<_Reversing::_Traits_1, uint8_t>(_First, _Last);
}

__declspec(noalias) void __cdecl __std_reverse_trivially_swappable_2(void* _First, void* _Last) noexcept {
    _Reversing::_Reverse_impl<_Reversing::_Traits_2, uint16_t>(_First, _Last);
}

__declspec(noalias) void __cdecl __std_reverse_trivially_swappable_4(void* _First, void* _Last) noexcept {
    _Reversing::_Reverse_impl<_Reversing::_Traits_4, uint32_t>(_First, _Last);
}

__declspec(noalias) void __cdecl __std_reverse_trivially_swappable_8(void* _First, void* _Last) noexcept {
    _Reversing::_Reverse_impl<_Reversing::_Traits_8, uint64_t>(_First, _Last);
}

__declspec(noalias) void __cdecl __std_reverse_copy_trivially_copyable_1(
    const void* _First, const void* _Last, void* _Dest) noexcept {
    _Reversing::_Reverse_copy_impl<_Reversing::_Traits_1, uint8_t>(_First, _Last, _Dest);
}

__declspec(noalias) void __cdecl __std_reverse_copy_trivially_copyable_2(
    const void* _First, const void* _Last, void* _Dest) noexcept {
    _Reversing::_Reverse_copy_impl<_Reversing::_Traits_2, uint16_t>(_First, _Last, _Dest);
}

__declspec(noalias) void __cdecl __std_reverse_copy_trivially_copyable_4(
    const void* _First, const void* _Last, void* _Dest) noexcept {
    _Reversing::_Reverse_copy_impl<_Reversing::_Traits_4, uint32_t>(_First, _Last, _Dest);
}

__declspec(noalias) void __cdecl __std_reverse_copy_trivially_copyable_8(
    const void* _First, const void* _Last, void* _Dest) noexcept {
    _Reversing::_Reverse_copy_impl<_Reversing::_Traits_8, uint64_t>(_First, _Last, _Dest);
}

} // extern "C"

namespace {
    namespace _Sorting {
        // The 'minmax' and 'minmax_element' algorithms first compare vectors against other vectors
        // ("vertical" comparisons), then elements of the same vector ("horizontal" comparisons).
        // For 'minmax' that's it.
        //
        // 'minmax_element' needs to track element positions, so it has a vector of integers that is incremented,
        // and min/max indices vectors.
        // Since small integer indices for small elements may overflow, we sometimes have to do the horizontal part
        // more often than just once at the end.

        enum _Min_max_mode {
            _Mode_min  = 1 << 0,
            _Mode_max  = 1 << 1,
            _Mode_both = _Mode_min | _Mode_max,
        };

        template <class _Base>
        struct _Traits_scalar : _Base {
            static constexpr bool _Vectorized       = false;
            static constexpr size_t _Tail_mask      = 0;
            static constexpr bool _Has_unsigned_cmp = true;
            using _Vec_t                            = void;
        };

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_neon_base {
            using _Guard                            = char;
            static constexpr bool _Vectorized       = true;
            static constexpr size_t _Vec_size       = 16;
            static constexpr size_t _Vec_mask       = 0xF;
            static constexpr size_t _Tail_mask      = 0;
            static constexpr bool _Has_unsigned_cmp = true;

            static void _Exit_vectorized() noexcept {}
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_sse_base {
            using _Guard                            = char;
            static constexpr bool _Vectorized       = true;
            static constexpr size_t _Vec_size       = 16;
            static constexpr size_t _Vec_mask       = 0xF;
            static constexpr size_t _Tail_mask      = 0;
            static constexpr bool _Has_unsigned_cmp = false;
            using _Vec_t                            = __m128i;

            static __m128i _Zero() noexcept {
                return _mm_setzero_si128();
            }

            static __m128i _All_ones() noexcept {
                return _mm_set1_epi8(static_cast<char>(0xFF));
            }

            static __m128i _Blend(const __m128i _Px1, const __m128i _Px2, const __m128i _Msk) noexcept {
                return _mm_blendv_epi8(_Px1, _Px2, _Msk);
            }

            static unsigned long _Mask(const __m128i _Val) noexcept {
                return _mm_movemask_epi8(_Val);
            }

            static void _Exit_vectorized() noexcept {}

            static unsigned long _Get_first_h_pos(const unsigned long _Mask) noexcept {
                unsigned long _H_pos;
                // CodeQL [SM02313] _H_pos is always initialized: element exists, so _Mask != 0.
                _BitScanForward(&_H_pos, _Mask);
                return _H_pos;
            }

            static unsigned long _Get_last_h_pos(const unsigned long _Mask) noexcept {
                unsigned long _H_pos;
                // CodeQL [SM02313] _H_pos is always initialized: element exists, so _Mask != 0.
                _BitScanReverse(&_H_pos, _Mask);
                return _H_pos;
            }
        };

        struct _Traits_avx_base {
            using _Guard                            = _Zeroupper_on_exit;
            static constexpr bool _Vectorized       = true;
            static constexpr size_t _Vec_size       = 32;
            static constexpr size_t _Vec_mask       = 0x1F;
            static constexpr bool _Has_unsigned_cmp = false;

            static __m256i _Zero() noexcept {
                return _mm256_setzero_si256();
            }

            static __m256i _All_ones() noexcept {
                return _mm256_set1_epi8(static_cast<char>(0xFF));
            }

            static __m256i _Blend(const __m256i _Px1, const __m256i _Px2, const __m256i _Msk) noexcept {
                return _mm256_blendv_epi8(_Px1, _Px2, _Msk);
            }

            static unsigned long _Mask(const __m256i _Val) noexcept {
                return _mm256_movemask_epi8(_Val);
            }

            static void _Exit_vectorized() noexcept {
                _mm256_zeroupper();
            }

            static unsigned long _Get_first_h_pos(const unsigned long _Mask) noexcept {
                return _tzcnt_u32(_Mask);
            }

            static unsigned long _Get_last_h_pos(const unsigned long _Mask) noexcept {
                return 31 - _lzcnt_u32(_Mask);
            }
        };

        struct _Traits_avx_i_base : _Traits_avx_base {
            static constexpr size_t _Tail_mask = 0x1C;
            using _Vec_t                       = __m256i;

            static __m256i _Blendval(const __m256i _Px1, const __m256i _Px2, const __m256i _Msk) noexcept {
                return _mm256_blendv_epi8(_Px1, _Px2, _Msk);
            }

            static __m256i _Load_mask(const void* const _Src, const __m256i _Mask) noexcept {
                return _mm256_maskload_epi32(reinterpret_cast<const int*>(_Src), _Mask);
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        struct _Traits_1_base {
            using _Signed_t   = int8_t;
            using _Unsigned_t = uint8_t;

            using _Minmax_i_t = _Min_max_1i;
            using _Minmax_u_t = _Min_max_1u;

            static constexpr bool _Has_portion_max = true;
            static constexpr size_t _Portion_max   = 256;
        };

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_1_neon : _Traits_1_base, _Traits_neon_base {
            using _Vec_t                       = int8x16_t;
            static constexpr bool _Has_min_max = true;

            static _Vec_t _Zero() noexcept {
                return vdupq_n_s8(0);
            }

            static _Vec_t _All_ones() noexcept {
                return vdupq_n_s8(static_cast<int8_t>(0xFF));
            }

            static _Vec_t _Blend(const _Vec_t _Px1, const _Vec_t _Px2, const _Vec_t _Msk) noexcept {
                return vbslq_s8(vreinterpretq_u8_s8(_Msk), _Px2, _Px1);
            }

            // Compresses a 128-bit Mask of 16 8-bit values into a 64-bit Mask of 16 4-bit values.
            static uint64_t _Mask(const _Vec_t _Val) noexcept {
                const uint8x8_t _Res = vshrn_n_u16(vreinterpretq_u16_s8(_Val), 4);
                return vget_lane_u64(vreinterpret_u64_u8(_Res), 0);
            }

            static uint64_t _Match_mask(const _Vec_t _Val_lo, const _Vec_t _Val_hi) noexcept {
                const uint64x2_t _Val = vreinterpretq_u64_s8(vorrq_s8(_Val_lo, _Val_hi));
                return vgetq_lane_u64(vpaddq_u64(_Val, _Val), 0);
            }

            static unsigned long _Get_first_h_pos(const uint64_t _Mask) noexcept {
                return _CountTrailingZeros64(_Mask) >> 2;
            }

            static unsigned long _Get_last_h_pos(const uint64_t _Mask) noexcept {
                return 15 - (_CountLeadingZeros64(_Mask) >> 2);
            }

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_s8(reinterpret_cast<const int8_t*>(_Src));
            }

            static _Vec_t _Inc(const _Vec_t _Idx) noexcept {
                return vaddq_s8(_Idx, vdupq_n_s8(1));
            }

            static _Vec_t _H_min(const _Vec_t _Cur) noexcept {
                return vdupq_n_s8(vminvq_s8(_Cur));
            }

            static _Vec_t _H_max(const _Vec_t _Cur) noexcept {
                return vdupq_n_s8(vmaxvq_s8(_Cur));
            }

            static _Vec_t _H_min_u(const _Vec_t _Cur) noexcept {
                const uint8_t _Mx = vminvq_u8(vreinterpretq_u8_s8(_Cur));
                return vreinterpretq_s8_u8(vdupq_n_u8(_Mx));
            }

            static _Vec_t _H_max_u(const _Vec_t _Cur) noexcept {
                const uint8_t _Mx = vmaxvq_u8(vreinterpretq_u8_s8(_Cur));
                return vreinterpretq_s8_u8(vdupq_n_u8(_Mx));
            }

            static _Signed_t _Get_any(const _Vec_t _Cur) noexcept {
                return static_cast<_Signed_t>(vgetq_lane_s8(_Cur, 0));
            }

            static _Unsigned_t _Get_v_pos(const _Vec_t _Cur) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Cur));
            }

            static _Vec_t _Cmp_eq(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s8_u8(vceqq_s8(_First, _Second));
            }

            static _Vec_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s8_u8(vcgtq_s8(_First, _Second));
            }

            static _Vec_t _Cmp_gt_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s8_u8(vcgtq_u8(vreinterpretq_u8_s8(_First), vreinterpretq_u8_s8(_Second)));
            }

            static _Vec_t _Cmp_eq_idx(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Cmp_eq(_First, _Second);
            }

            static _Vec_t _Min(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vminq_s8(_First, _Second);
            }

            static _Vec_t _Max(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vmaxq_s8(_First, _Second);
            }

            static _Vec_t _Min_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                const uint8x16_t _Rx = vminq_u8(vreinterpretq_u8_s8(_First), vreinterpretq_u8_s8(_Second));
                return vreinterpretq_s8_u8(_Rx);
            }

            static _Vec_t _Max_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                const uint8x16_t _Rx = vmaxq_u8(vreinterpretq_u8_s8(_First), vreinterpretq_u8_s8(_Second));
                return vreinterpretq_s8_u8(_Rx);
            }

            static _Vec_t _Mask_cast(const _Vec_t _Mask) noexcept {
                return _Mask;
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_1_sse : _Traits_1_base, _Traits_sse_base {
            static constexpr bool _Has_min_max = true;

            static __m128i _Load(const void* const _Src) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Src));
            }

            static __m128i _Sign_correction(const __m128i _Val) noexcept {
                return _mm_sub_epi8(_Val, _mm_set1_epi8(static_cast<char>(0x80)));
            }

            static __m128i _Inc(const __m128i _Idx) noexcept {
                return _mm_add_epi8(_Idx, _mm_set1_epi8(1));
            }

            template <class _Fn>
            static __m128i _H_func(const __m128i _Cur, const _Fn _Funct) noexcept {
                const __m128i _Shuf_b = _mm_set_epi8(14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3, 0, 1);
                const __m128i _Shuf_w = _mm_set_epi8(13, 12, 15, 14, 9, 8, 11, 10, 5, 4, 7, 6, 1, 0, 3, 2);

                __m128i _H_min_val = _Cur;
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi32(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi32(_H_min_val, _MM_SHUFFLE(2, 3, 0, 1)));
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi8(_H_min_val, _Shuf_w));
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi8(_H_min_val, _Shuf_b));
                return _H_min_val;
            }

            static __m128i _H_min(const __m128i _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_min_epi8(_Val1, _Val2); });
            }

            static __m128i _H_max(const __m128i _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_max_epi8(_Val1, _Val2); });
            }

            static __m128i _H_min_u(const __m128i _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_min_epu8(_Val1, _Val2); });
            }

            static __m128i _H_max_u(const __m128i _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_max_epu8(_Val1, _Val2); });
            }

            static _Signed_t _Get_any(const __m128i _Cur) noexcept {
                return static_cast<_Signed_t>(_mm_cvtsi128_si32(_Cur));
            }

            static _Unsigned_t _Get_v_pos(const __m128i _Idx) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Idx));
            }

            static __m128i _Cmp_eq(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi8(_First, _Second);
            }

            static __m128i _Cmp_gt(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpgt_epi8(_First, _Second);
            }

            static __m128i _Cmp_eq_idx(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi8(_First, _Second);
            }

            static __m128i _Min(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_min_epi8(_First, _Second);
            }

            static __m128i _Max(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_max_epi8(_First, _Second);
            }

            static __m128i _Min_u(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_min_epu8(_First, _Second);
            }

            static __m128i _Max_u(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_max_epu8(_First, _Second);
            }

            static __m128i _Mask_cast(const __m128i _Mask) noexcept {
                return _Mask;
            }
        };

        struct _Traits_1_avx : _Traits_1_base, _Traits_avx_i_base {
            static constexpr bool _Has_min_max = true;

            static __m256i _Load(const void* const _Src) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
            }

            static __m256i _Sign_correction(const __m256i _Val) noexcept {
                return _mm256_sub_epi8(_Val, _mm256_set1_epi8(static_cast<char>(0x80)));
            }

            static __m256i _Inc(const __m256i _Idx) noexcept {
                return _mm256_add_epi8(_Idx, _mm256_set1_epi8(1));
            }

            template <class _Fn>
            static __m256i _H_func(const __m256i _Cur, const _Fn _Funct) noexcept {
                const __m128i _Shuf_b = _mm_set_epi8(14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3, 0, 1);
                const __m128i _Shuf_w = _mm_set_epi8(13, 12, 15, 14, 9, 8, 11, 10, 5, 4, 7, 6, 1, 0, 3, 2);

                __m256i _H_min_val = _Cur;
                _H_min_val         = _Funct(_H_min_val, _mm256_permute4x64_epi64(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm256_shuffle_epi32(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm256_shuffle_epi32(_H_min_val, _MM_SHUFFLE(2, 3, 0, 1)));
                _H_min_val = _Funct(_H_min_val, _mm256_shuffle_epi8(_H_min_val, _mm256_broadcastsi128_si256(_Shuf_w)));
                _H_min_val = _Funct(_H_min_val, _mm256_shuffle_epi8(_H_min_val, _mm256_broadcastsi128_si256(_Shuf_b)));
                return _H_min_val;
            }

            static __m256i _H_min(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_min_epi8(_Val1, _Val2); });
            }

            static __m256i _H_max(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_max_epi8(_Val1, _Val2); });
            }

            static __m256i _H_min_u(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_min_epu8(_Val1, _Val2); });
            }

            static __m256i _H_max_u(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_max_epu8(_Val1, _Val2); });
            }

            static _Signed_t _Get_any(const __m256i _Cur) noexcept {
                return static_cast<_Signed_t>(_mm256_cvtsi256_si32(_Cur));
            }

            static _Unsigned_t _Get_v_pos(const __m256i _Idx) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Idx));
            }

            static __m256i _Cmp_eq(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi8(_First, _Second);
            }

            static __m256i _Cmp_gt(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpgt_epi8(_First, _Second);
            }

            static __m256i _Cmp_eq_idx(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi8(_First, _Second);
            }

            static __m256i _Min(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_min_epi8(_First, _Second);
            }

            static __m256i _Max(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_max_epi8(_First, _Second);
            }

            static __m256i _Min_u(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_min_epu8(_First, _Second);
            }

            static __m256i _Max_u(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_max_epu8(_First, _Second);
            }

            static __m256i _Mask_cast(const __m256i _Mask) noexcept {
                return _Mask;
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        struct _Traits_2_base {
            using _Signed_t   = int16_t;
            using _Unsigned_t = uint16_t;

            using _Minmax_i_t = _Min_max_2i;
            using _Minmax_u_t = _Min_max_2u;

            static constexpr bool _Has_portion_max = true;
            static constexpr size_t _Portion_max   = 65536;
        };

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_2_neon : _Traits_2_base, _Traits_neon_base {
            using _Vec_t                       = int16x8_t;
            static constexpr bool _Has_min_max = true;

            static _Vec_t _Zero() noexcept {
                return vdupq_n_s16(0);
            }

            static _Vec_t _All_ones() noexcept {
                return vreinterpretq_s16_s8(vdupq_n_s8(static_cast<int8_t>(0xFF)));
            }

            static _Vec_t _Blend(const _Vec_t _Px1, const _Vec_t _Px2, const _Vec_t _Msk) noexcept {
                return vbslq_s16(vreinterpretq_u16_s16(_Msk), _Px2, _Px1);
            }

            // Compresses a 128-bit Mask of 8 16-bit values into a 64-bit Mask of 8 8-bit values.
            static uint64_t _Mask(const _Vec_t _Val) noexcept {
                const uint16x4_t _Res = vshrn_n_u32(vreinterpretq_u32_s16(_Val), 8);
                return vget_lane_u64(vreinterpret_u64_u16(_Res), 0);
            }

            static uint64_t _Match_mask(const _Vec_t _Val_lo, const _Vec_t _Val_hi) noexcept {
                const int8x8_t _Val = vaddhn_s16(_Val_lo, _Val_hi);
                return vget_lane_u64(vreinterpret_u64_s8(_Val), 0);
            }

            static unsigned long _Get_first_h_pos(const uint64_t _Mask) noexcept {
                return _CountTrailingZeros64(_Mask) >> 2;
            }

            static unsigned long _Get_last_h_pos(const uint64_t _Mask) noexcept {
                return 15 - (_CountLeadingZeros64(_Mask) >> 2);
            }

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_s16(reinterpret_cast<const int16_t*>(_Src));
            }

            static _Vec_t _Inc(const _Vec_t _Idx) noexcept {
                return vaddq_s16(_Idx, vdupq_n_s16(1));
            }

            static _Vec_t _H_min(const _Vec_t _Cur) noexcept {
                return vdupq_n_s16(vminvq_s16(_Cur));
            }

            static _Vec_t _H_max(const _Vec_t _Cur) noexcept {
                return vdupq_n_s16(vmaxvq_s16(_Cur));
            }

            static _Vec_t _H_min_u(const _Vec_t _Cur) noexcept {
                const uint16_t _Mx = vminvq_u16(vreinterpretq_u16_s16(_Cur));
                return vreinterpretq_s16_u16(vdupq_n_u16(_Mx));
            }

            static _Vec_t _H_max_u(const _Vec_t _Cur) noexcept {
                const uint16_t _Mx = vmaxvq_u16(vreinterpretq_u16_s16(_Cur));
                return vreinterpretq_s16_u16(vdupq_n_u16(_Mx));
            }

            static _Signed_t _Get_any(const _Vec_t _Cur) noexcept {
                return static_cast<_Signed_t>(vgetq_lane_s16(_Cur, 0));
            }

            static _Unsigned_t _Get_v_pos(const _Vec_t _Cur) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Cur));
            }

            static _Vec_t _Cmp_eq(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s16_u16(vceqq_s16(_First, _Second));
            }

            static _Vec_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s16_u16(vcgtq_s16(_First, _Second));
            }

            static _Vec_t _Cmp_gt_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s16_u16(vcgtq_u16(vreinterpretq_u16_s16(_First), vreinterpretq_u16_s16(_Second)));
            }

            static _Vec_t _Cmp_eq_idx(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Cmp_eq(_First, _Second);
            }

            static _Vec_t _Min(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vminq_s16(_First, _Second);
            }

            static _Vec_t _Max(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vmaxq_s16(_First, _Second);
            }

            static _Vec_t _Min_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                const uint16x8_t _Rx = vminq_u16(vreinterpretq_u16_s16(_First), vreinterpretq_u16_s16(_Second));
                return vreinterpretq_s16_u16(_Rx);
            }

            static _Vec_t _Max_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                const uint16x8_t _Rx = vmaxq_u16(vreinterpretq_u16_s16(_First), vreinterpretq_u16_s16(_Second));
                return vreinterpretq_s16_u16(_Rx);
            }

            static _Vec_t _Mask_cast(const _Vec_t _Mask) noexcept {
                return _Mask;
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_2_sse : _Traits_2_base, _Traits_sse_base {
            static constexpr bool _Has_min_max = true;

            static __m128i _Load(const void* const _Src) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Src));
            }

            static __m128i _Sign_correction(const __m128i _Val) noexcept {
                return _mm_sub_epi16(_Val, _mm_set1_epi16(static_cast<short>(0x8000)));
            }

            static __m128i _Inc(const __m128i _Idx) noexcept {
                return _mm_add_epi16(_Idx, _mm_set1_epi16(1));
            }

            template <class _Fn>
            static __m128i _H_func(const __m128i _Cur, const _Fn _Funct) noexcept {
                const __m128i _Shuf_w = _mm_set_epi8(13, 12, 15, 14, 9, 8, 11, 10, 5, 4, 7, 6, 1, 0, 3, 2);

                __m128i _H_min_val = _Cur;
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi32(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi32(_H_min_val, _MM_SHUFFLE(2, 3, 0, 1)));
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi8(_H_min_val, _Shuf_w));
                return _H_min_val;
            }

            static __m128i _H_min(const __m128i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_min_epi16(_Val1, _Val2); });
            }

            static __m128i _H_max(const __m128i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_max_epi16(_Val1, _Val2); });
            }

            static __m128i _H_min_u(const __m128i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_min_epu16(_Val1, _Val2); });
            }

            static __m128i _H_max_u(const __m128i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_max_epu16(_Val1, _Val2); });
            }

            static _Signed_t _Get_any(const __m128i _Cur) noexcept {
                return static_cast<_Signed_t>(_mm_cvtsi128_si32(_Cur));
            }

            static _Unsigned_t _Get_v_pos(const __m128i _Idx) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Idx));
            }

            static __m128i _Cmp_eq(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi16(_First, _Second);
            }

            static __m128i _Cmp_gt(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpgt_epi16(_First, _Second);
            }

            static __m128i _Cmp_eq_idx(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi16(_First, _Second);
            }

            static __m128i _Min(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_min_epi16(_First, _Second);
            }

            static __m128i _Max(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_max_epi16(_First, _Second);
            }

            static __m128i _Min_u(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_min_epu16(_First, _Second);
            }

            static __m128i _Max_u(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_max_epu16(_First, _Second);
            }

            static __m128i _Mask_cast(const __m128i _Mask) noexcept {
                return _Mask;
            }
        };

        struct _Traits_2_avx : _Traits_2_base, _Traits_avx_i_base {
            static constexpr bool _Has_min_max = true;

            static __m256i _Load(const void* const _Src) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
            }

            static __m256i _Sign_correction(const __m256i _Val) noexcept {
                return _mm256_sub_epi16(_Val, _mm256_set1_epi16(static_cast<short>(0x8000)));
            }

            static __m256i _Inc(const __m256i _Idx) noexcept {
                return _mm256_add_epi16(_Idx, _mm256_set1_epi16(1));
            }

            template <class _Fn>
            static __m256i _H_func(const __m256i _Cur, const _Fn _Funct) noexcept {
                const __m128i _Shuf_w = _mm_set_epi8(13, 12, 15, 14, 9, 8, 11, 10, 5, 4, 7, 6, 1, 0, 3, 2);

                __m256i _H_min_val = _Cur;
                _H_min_val         = _Funct(_H_min_val, _mm256_permute4x64_epi64(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm256_shuffle_epi32(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm256_shuffle_epi32(_H_min_val, _MM_SHUFFLE(2, 3, 0, 1)));
                _H_min_val = _Funct(_H_min_val, _mm256_shuffle_epi8(_H_min_val, _mm256_broadcastsi128_si256(_Shuf_w)));
                return _H_min_val;
            }

            static __m256i _H_min(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_min_epi16(_Val1, _Val2); });
            }

            static __m256i _H_max(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_max_epi16(_Val1, _Val2); });
            }

            static __m256i _H_min_u(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_min_epu16(_Val1, _Val2); });
            }

            static __m256i _H_max_u(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_max_epu16(_Val1, _Val2); });
            }

            static _Signed_t _Get_any(const __m256i _Cur) noexcept {
                return static_cast<_Signed_t>(_mm256_cvtsi256_si32(_Cur));
            }

            static _Unsigned_t _Get_v_pos(const __m256i _Idx) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Idx));
            }

            static __m256i _Cmp_eq(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi16(_First, _Second);
            }

            static __m256i _Cmp_gt(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpgt_epi16(_First, _Second);
            }

            static __m256i _Cmp_eq_idx(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi16(_First, _Second);
            }

            static __m256i _Min(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_min_epi16(_First, _Second);
            }

            static __m256i _Max(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_max_epi16(_First, _Second);
            }

            static __m256i _Min_u(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_min_epu16(_First, _Second);
            }

            static __m256i _Max_u(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_max_epu16(_First, _Second);
            }

            static __m256i _Mask_cast(const __m256i _Mask) noexcept {
                return _Mask;
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        struct _Traits_4_base {
            using _Signed_t   = int32_t;
            using _Unsigned_t = uint32_t;

            using _Minmax_i_t = _Min_max_4i;
            using _Minmax_u_t = _Min_max_4u;

#ifdef _WIN64
            static constexpr bool _Has_portion_max = true;
            static constexpr size_t _Portion_max   = 0x1'0000'0000ULL;
#else // ^^^ 64-bit / 32-bit vvv
            static constexpr bool _Has_portion_max = false;
#endif // ^^^ 32-bit ^^^
        };

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_4_neon : _Traits_4_base, _Traits_neon_base {
            using _Vec_t                       = int32x4_t;
            static constexpr bool _Has_min_max = true;

            static _Vec_t _Zero() noexcept {
                return vdupq_n_s32(0);
            }

            static _Vec_t _All_ones() noexcept {
                return vreinterpretq_s32_s8(vdupq_n_s8(static_cast<int8_t>(0xFF)));
            }

            static _Vec_t _Blend(const _Vec_t _Px1, const _Vec_t _Px2, const _Vec_t _Msk) noexcept {
                return vbslq_s32(vreinterpretq_u32_s32(_Msk), _Px2, _Px1);
            }

            // Compresses a 128-bit Mask of 4 32-bit values into a 64-bit Mask of 4 16-bit values.
            static uint64_t _Mask(const int32x4_t _Val) noexcept {
                const uint32x2_t _Res = vshrn_n_u64(vreinterpretq_u64_s32(_Val), 16);
                return vget_lane_u64(vreinterpret_u64_u32(_Res), 0);
            }

            static uint64_t _Match_mask(const _Vec_t _Val_lo, const _Vec_t _Val_hi) noexcept {
                const int8x8_t _Val = vaddhn_s16(vreinterpretq_s16_s32(_Val_lo), vreinterpretq_s16_s32(_Val_hi));
                return vget_lane_u64(vreinterpret_u64_s8(_Val), 0);
            }

            static unsigned long _Get_first_h_pos(const uint64_t _Mask) noexcept {
                return _CountTrailingZeros64(_Mask) >> 2;
            }

            static unsigned long _Get_last_h_pos(const uint64_t _Mask) noexcept {
                return 15 - (_CountLeadingZeros64(_Mask) >> 2);
            }

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_s32(reinterpret_cast<const int32_t*>(_Src));
            }

            static _Vec_t _Inc(const _Vec_t _Idx) noexcept {
                return vaddq_s32(_Idx, vdupq_n_s32(1));
            }

            static _Vec_t _H_min(const _Vec_t _Cur) noexcept {
                return vdupq_n_s32(vminvq_s32(_Cur));
            }

            static _Vec_t _H_max(const _Vec_t _Cur) noexcept {
                return vdupq_n_s32(vmaxvq_s32(_Cur));
            }

            static _Vec_t _H_min_u(const _Vec_t _Cur) noexcept {
                const uint32_t _Mx = vminvq_u32(vreinterpretq_u32_s32(_Cur));
                return vreinterpretq_s32_u32(vdupq_n_u32(_Mx));
            }

            static _Vec_t _H_max_u(const _Vec_t _Cur) noexcept {
                const uint32_t _Mx = vmaxvq_u32(vreinterpretq_u32_s32(_Cur));
                return vreinterpretq_s32_u32(vdupq_n_u32(_Mx));
            }

            static _Signed_t _Get_any(const _Vec_t _Cur) noexcept {
                return static_cast<_Signed_t>(vgetq_lane_s32(_Cur, 0));
            }

            static _Unsigned_t _Get_v_pos(const _Vec_t _Cur) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Cur));
            }

            static _Vec_t _Cmp_eq(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s32_u32(vceqq_s32(_First, _Second));
            }

            static _Vec_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s32_u32(vcgtq_s32(_First, _Second));
            }

            static _Vec_t _Cmp_gt_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s32_u32(vcgtq_u32(vreinterpretq_u32_s32(_First), vreinterpretq_u32_s32(_Second)));
            }

            static _Vec_t _Cmp_eq_idx(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Cmp_eq(_First, _Second);
            }

            static _Vec_t _Min(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vminq_s32(_First, _Second);
            }

            static _Vec_t _Max(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vmaxq_s32(_First, _Second);
            }

            static _Vec_t _Min_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                const uint32x4_t _Rx = vminq_u32(vreinterpretq_u32_s32(_First), vreinterpretq_u32_s32(_Second));
                return vreinterpretq_s32_u32(_Rx);
            }

            static _Vec_t _Max_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                const uint32x4_t _Rx = vmaxq_u32(vreinterpretq_u32_s32(_First), vreinterpretq_u32_s32(_Second));
                return vreinterpretq_s32_u32(_Rx);
            }

            static _Vec_t _Mask_cast(const _Vec_t _Mask) noexcept {
                return _Mask;
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_4_sse : _Traits_4_base, _Traits_sse_base {
            static constexpr bool _Has_min_max = true;

            static __m128i _Load(const void* const _Src) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Src));
            }

            static __m128i _Sign_correction(const __m128i _Val) noexcept {
                return _mm_sub_epi32(_Val, _mm_set1_epi32(static_cast<int>(0x8000'0000)));
            }

            static __m128i _Inc(const __m128i _Idx) noexcept {
                return _mm_add_epi32(_Idx, _mm_set1_epi32(1));
            }

            template <class _Fn>
            static __m128i _H_func(const __m128i _Cur, const _Fn _Funct) noexcept {
                __m128i _H_min_val = _Cur;
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi32(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm_shuffle_epi32(_H_min_val, _MM_SHUFFLE(2, 3, 0, 1)));
                return _H_min_val;
            }

            static __m128i _H_min(const __m128i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_min_epi32(_Val1, _Val2); });
            }

            static __m128i _H_max(const __m128i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_max_epi32(_Val1, _Val2); });
            }

            static __m128i _H_min_u(const __m128i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_min_epu32(_Val1, _Val2); });
            }

            static __m128i _H_max_u(const __m128i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m128i _Val1, const __m128i _Val2) noexcept { return _mm_max_epu32(_Val1, _Val2); });
            }

            static _Signed_t _Get_any(const __m128i _Cur) noexcept {
                return static_cast<_Signed_t>(_mm_cvtsi128_si32(_Cur));
            }

            static _Unsigned_t _Get_v_pos(const __m128i _Idx) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Idx));
            }

            static __m128i _Cmp_eq(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi32(_First, _Second);
            }

            static __m128i _Cmp_gt(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpgt_epi32(_First, _Second);
            }

            static __m128i _Cmp_eq_idx(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi32(_First, _Second);
            }

            static __m128i _Min(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_min_epi32(_First, _Second);
            }

            static __m128i _Max(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_max_epi32(_First, _Second);
            }

            static __m128i _Min_u(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_min_epu32(_First, _Second);
            }

            static __m128i _Max_u(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_max_epu32(_First, _Second);
            }

            static __m128i _Mask_cast(const __m128i _Mask) noexcept {
                return _Mask;
            }
        };

        struct _Traits_4_avx : _Traits_4_base, _Traits_avx_i_base {
            static constexpr bool _Has_min_max = true;

            static __m256i _Load(const void* const _Src) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
            }

            static __m256i _Sign_correction(const __m256i _Val) noexcept {
                return _mm256_sub_epi32(_Val, _mm256_set1_epi32(static_cast<int>(0x8000'0000)));
            }

            static __m256i _Inc(const __m256i _Idx) noexcept {
                return _mm256_add_epi32(_Idx, _mm256_set1_epi32(1));
            }

            template <class _Fn>
            static __m256i _H_func(const __m256i _Cur, const _Fn _Funct) noexcept {
                __m256i _H_min_val = _Cur;
                _H_min_val         = _Funct(_H_min_val, _mm256_permute4x64_epi64(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm256_shuffle_epi32(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)));
                _H_min_val         = _Funct(_H_min_val, _mm256_shuffle_epi32(_H_min_val, _MM_SHUFFLE(2, 3, 0, 1)));
                return _H_min_val;
            }

            static __m256i _H_min(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_min_epi32(_Val1, _Val2); });
            }

            static __m256i _H_max(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_max_epi32(_Val1, _Val2); });
            }

            static __m256i _H_min_u(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_min_epu32(_Val1, _Val2); });
            }

            static __m256i _H_max_u(const __m256i _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256i _Val1, const __m256i _Val2) noexcept { return _mm256_max_epu32(_Val1, _Val2); });
            }

            static _Signed_t _Get_any(const __m256i _Cur) noexcept {
                return static_cast<_Signed_t>(_mm256_cvtsi256_si32(_Cur));
            }

            static _Unsigned_t _Get_v_pos(const __m256i _Idx) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Idx));
            }

            static __m256i _Cmp_eq(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi32(_First, _Second);
            }

            static __m256i _Cmp_gt(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpgt_epi32(_First, _Second);
            }

            static __m256i _Cmp_eq_idx(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi32(_First, _Second);
            }

            static __m256i _Min(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_min_epi32(_First, _Second);
            }

            static __m256i _Max(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_max_epi32(_First, _Second);
            }

            static __m256i _Min_u(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_min_epu32(_First, _Second);
            }

            static __m256i _Max_u(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_max_epu32(_First, _Second);
            }

            static __m256i _Mask_cast(const __m256i _Mask) noexcept {
                return _Mask;
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        struct _Traits_8_base {
            using _Signed_t   = int64_t;
            using _Unsigned_t = uint64_t;

            using _Minmax_i_t = _Min_max_8i;
            using _Minmax_u_t = _Min_max_8u;

            static constexpr bool _Has_portion_max = false;
        };

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_8_neon : _Traits_8_base, _Traits_neon_base {
            using _Vec_t                       = int64x2_t;
            static constexpr bool _Has_min_max = false;

            // Compresses a 128-bit Mask of 2 64-bit values into a 64-bit Mask of 2 32-bit values.
            static uint64_t _Mask(const _Vec_t _Val) noexcept {
                const uint32x2_t _Res = vreinterpret_u32_s32(vmovn_s64(_Val));
                return vget_lane_u64(vreinterpret_u64_u32(_Res), 0);
            }

            static uint64_t _Match_mask(const _Vec_t _Val_lo, const _Vec_t _Val_hi) noexcept {
                const int8x8_t _Val = vaddhn_s16(vreinterpretq_s16_s64(_Val_lo), vreinterpretq_s16_s64(_Val_hi));
                return vget_lane_u64(vreinterpret_u64_s8(_Val), 0);
            }

            static unsigned long _Get_first_h_pos(const uint64_t _Mask) noexcept {
                return _CountTrailingZeros64(_Mask) >> 2;
            }

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_s64(reinterpret_cast<const int64_t*>(_Src));
            }

            static _Vec_t _H_min(const _Vec_t _Cur) noexcept {
                const int64x2_t _Swapped  = vextq_s64(_Cur, _Cur, 1);
                const uint64x2_t _Mask_lt = vcltq_s64(_Swapped, _Cur);
                return vbslq_s64(_Mask_lt, _Swapped, _Cur);
            }

            static _Vec_t _H_max(const _Vec_t _Cur) noexcept {
                const int64x2_t _Swapped  = vextq_s64(_Cur, _Cur, 1);
                const uint64x2_t _Mask_gt = vcgtq_s64(_Swapped, _Cur);
                return vbslq_s64(_Mask_gt, _Swapped, _Cur);
            }

            static _Vec_t _H_min_u(const _Vec_t _Cur) noexcept {
                const uint64x2_t _Cur_u   = vreinterpretq_u64_s64(_Cur);
                const uint64x2_t _Swapped = vextq_u64(_Cur_u, _Cur_u, 1);
                const uint64x2_t _Mask_lt = vcltq_u64(_Swapped, _Cur_u);
                return vreinterpretq_s64_u64(vbslq_u64(_Mask_lt, _Swapped, _Cur_u));
            }

            static _Vec_t _H_max_u(const _Vec_t _Cur) noexcept {
                const uint64x2_t _Cur_u   = vreinterpretq_u64_s64(_Cur);
                const uint64x2_t _Swapped = vextq_u64(_Cur_u, _Cur_u, 1);
                const uint64x2_t _Mask_gt = vcgtq_u64(_Swapped, _Cur_u);
                return vreinterpretq_s64_u64(vbslq_u64(_Mask_gt, _Swapped, _Cur_u));
            }

            static _Signed_t _Get_any(const _Vec_t _Cur) noexcept {
                return static_cast<_Signed_t>(vgetq_lane_s64(_Cur, 0));
            }

            static _Vec_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s64_u64(vcgtq_s64(_First, _Second));
            }

            static _Vec_t _Cmp_gt_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s64_u64(vcgtq_u64(vreinterpretq_u64_s64(_First), vreinterpretq_u64_s64(_Second)));
            }

            static _Vec_t _Blendval(const _Vec_t _First, const _Vec_t _Second, const _Vec_t _Mask) noexcept {
                return vbslq_s64(vreinterpretq_u64_s64(_Mask), _Second, _First);
            }

            static _Vec_t _Mask_cast(const _Vec_t _Mask) noexcept {
                return _Mask;
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_8_sse : _Traits_8_base, _Traits_sse_base {
            static constexpr bool _Has_min_max = false;

            static __m128i _Load(const void* const _Src) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Src));
            }

            static __m128i _Sign_correction(const __m128i _Val) noexcept {
                return _mm_sub_epi64(_Val, _mm_set1_epi64x(static_cast<long long>(0x8000'0000'0000'0000ULL)));
            }

            static __m128i _Inc(const __m128i _Idx) noexcept {
                return _mm_add_epi64(_Idx, _mm_set1_epi64x(1));
            }

            template <class _Fn>
            static __m128i _H_func(const __m128i _Cur, const _Fn _Funct) noexcept {
                _Signed_t _H_min_a       = _Get_any(_Cur);
                const _Signed_t _H_min_b = _Get_any(_mm_bsrli_si128(_Cur, 8));
                if (_Funct(_H_min_b, _H_min_a)) {
                    _H_min_a = _H_min_b;
                }
                return _mm_set1_epi64x(_H_min_a);
            }

            static __m128i _Blendval(const __m128i _Px1, const __m128i _Px2, const __m128i _Msk) noexcept {
                return _mm_blendv_epi8(_Px1, _Px2, _Msk);
            }

            static __m128i _H_min(const __m128i _Cur) noexcept {
                return _H_func(_Cur, [](const _Signed_t _Lhs, const _Signed_t _Rhs) noexcept { return _Lhs < _Rhs; });
            }

            static __m128i _H_max(const __m128i _Cur) noexcept {
                return _H_func(_Cur, [](const _Signed_t _Lhs, const _Signed_t _Rhs) noexcept { return _Lhs > _Rhs; });
            }

            static __m128i _H_min_u(const __m128i _Cur) noexcept {
                return _H_func(
                    _Cur, [](const _Unsigned_t _Lhs, const _Unsigned_t _Rhs) noexcept { return _Lhs < _Rhs; });
            }

            static __m128i _H_max_u(const __m128i _Cur) noexcept {
                return _H_func(
                    _Cur, [](const _Unsigned_t _Lhs, const _Unsigned_t _Rhs) noexcept { return _Lhs > _Rhs; });
            }

            static _Signed_t _Get_any(const __m128i _Cur) noexcept {
                // With optimizations enabled, compiles into register movement, rather than an actual stack spill.
                // Works around the absence of _mm_cvtsi128_si64 on 32-bit.
                _Signed_t _Array[2];
                _mm_storeu_si128(reinterpret_cast<__m128i*>(&_Array), _Cur);
                return _Array[0];
            }

            static _Unsigned_t _Get_v_pos(const __m128i _Idx) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Idx));
            }

            static __m128i _Cmp_eq(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi64(_First, _Second);
            }

            static __m128i _Cmp_gt(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpgt_epi64(_First, _Second);
            }

            static __m128i _Cmp_eq_idx(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi64(_First, _Second);
            }

            static __m128i _Mask_cast(const __m128i _Mask) noexcept {
                return _Mask;
            }
        };

        struct _Traits_8_avx : _Traits_8_base, _Traits_avx_i_base {
            static constexpr bool _Has_min_max = false;

            static __m256i _Load(const void* const _Src) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
            }

            static __m256i _Sign_correction(const __m256i _Val) noexcept {
                return _mm256_sub_epi64(_Val, _mm256_set1_epi64x(static_cast<long long>(0x8000'0000'0000'0000ULL)));
            }

            static __m256i _Inc(const __m256i _Idx) noexcept {
                return _mm256_add_epi64(_Idx, _mm256_set1_epi64x(1));
            }

            template <class _Fn>
            static __m256i _H_func(const __m256i _Cur, const _Fn _Funct) noexcept {
                alignas(32) _Signed_t _Array[4];
                _mm256_store_si256(reinterpret_cast<__m256i*>(_Array), _Cur);

                _Signed_t _H_min_v = _Array[0];

                if (_Funct(_Array[1], _H_min_v)) {
                    _H_min_v = _Array[1];
                }

                if (_Funct(_Array[2], _H_min_v)) {
                    _H_min_v = _Array[2];
                }

                if (_Funct(_Array[3], _H_min_v)) {
                    _H_min_v = _Array[3];
                }

                return _mm256_set1_epi64x(_H_min_v);
            }

            static __m256i _H_min(const __m256i _Cur) noexcept {
                return _H_func(_Cur, [](const _Signed_t _Lhs, const _Signed_t _Rhs) noexcept { return _Lhs < _Rhs; });
            }

            static __m256i _H_max(const __m256i _Cur) noexcept {
                return _H_func(_Cur, [](const _Signed_t _Lhs, const _Signed_t _Rhs) noexcept { return _Lhs > _Rhs; });
            }

            static __m256i _H_min_u(const __m256i _Cur) noexcept {
                return _H_func(
                    _Cur, [](const _Unsigned_t _Lhs, const _Unsigned_t _Rhs) noexcept { return _Lhs < _Rhs; });
            }

            static __m256i _H_max_u(const __m256i _Cur) noexcept {
                return _H_func(
                    _Cur, [](const _Unsigned_t _Lhs, const _Unsigned_t _Rhs) noexcept { return _Lhs > _Rhs; });
            }

            static _Signed_t _Get_any(const __m256i _Cur) noexcept {
                return _Traits_8_sse::_Get_any(_mm256_castsi256_si128(_Cur));
            }

            static _Unsigned_t _Get_v_pos(const __m256i _Idx) noexcept {
                return static_cast<_Unsigned_t>(_Get_any(_Idx));
            }

            static __m256i _Cmp_eq(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi64(_First, _Second);
            }

            static __m256i _Cmp_gt(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpgt_epi64(_First, _Second);
            }

            static __m256i _Cmp_eq_idx(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi64(_First, _Second);
            }

            static __m256i _Mask_cast(const __m256i _Mask) noexcept {
                return _Mask;
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        struct _Traits_f_base {
            using _Signed_t   = float;
            using _Unsigned_t = void;

            using _Minmax_i_t = _Min_max_f;
            using _Minmax_u_t = void;

#ifdef _WIN64
            static constexpr bool _Has_portion_max = true;
            static constexpr size_t _Portion_max   = 0x1'0000'0000ULL;
#else // ^^^ 64-bit / 32-bit vvv
            static constexpr bool _Has_portion_max = false;
#endif // ^^^ 32-bit ^^^
        };

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_f_neon : _Traits_f_base, _Traits_neon_base {
            using _Vec_t                            = float32x4_t;
            using _Idx_t                            = int32x4_t;
            static constexpr bool _Has_unsigned_cmp = false;
            static constexpr bool _Has_min_max      = true;

            static _Idx_t _Zero() noexcept {
                return vdupq_n_s32(0);
            }

            static _Idx_t _All_ones() noexcept {
                return vreinterpretq_s32_s8(vdupq_n_s8(static_cast<int8_t>(0xFF)));
            }

            static _Idx_t _Blend(const _Idx_t _Px1, const _Idx_t _Px2, const _Idx_t _Msk) noexcept {
                return vbslq_s32(vreinterpretq_u32_s32(_Msk), _Px2, _Px1);
            }

            static uint64_t _Mask(const _Idx_t _Val) noexcept {
                return _Traits_4_neon::_Mask(_Val);
            }

            static uint64_t _Match_mask(const _Idx_t _Val_lo, const _Idx_t _Val_hi) noexcept {
                return _Traits_4_neon::_Match_mask(_Val_lo, _Val_hi);
            }

            static unsigned long _Get_first_h_pos(const uint64_t _Mask) noexcept {
                return _Traits_4_neon::_Get_first_h_pos(_Mask);
            }

            static unsigned long _Get_last_h_pos(const uint64_t _Mask) noexcept {
                return _Traits_4_neon::_Get_last_h_pos(_Mask);
            }

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_f32(reinterpret_cast<const float32_t*>(_Src));
            }

            static _Idx_t _Inc(const _Idx_t _Idx) noexcept {
                return _Traits_4_neon::_Inc(_Idx);
            }

            static _Vec_t _H_min(const _Vec_t _Cur) noexcept {
                return vdupq_n_f32(vminvq_f32(_Cur));
            }

            static _Vec_t _H_max(const _Vec_t _Cur) noexcept {
                return vdupq_n_f32(vmaxvq_f32(_Cur));
            }

            static _Idx_t _H_min_u(const _Idx_t _Cur) noexcept {
                return _Traits_4_neon::_H_min_u(_Cur);
            }

            static _Idx_t _H_max_u(const _Idx_t _Cur) noexcept {
                return _Traits_4_neon::_H_max_u(_Cur);
            }

            static float _Get_any(const _Vec_t _Cur) noexcept {
                return vgetq_lane_f32(_Cur, 0);
            }

            static _Traits_4_neon::_Unsigned_t _Get_v_pos(const _Idx_t _Cur) noexcept {
                return _Traits_4_neon::_Get_v_pos(_Cur);
            }

            static _Idx_t _Cmp_eq(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s32_u32(vceqq_f32(_First, _Second));
            }

            static _Idx_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s32_u32(vcgtq_f32(_First, _Second));
            }

            static _Idx_t _Cmp_eq_idx(const _Idx_t _First, const _Idx_t _Second) noexcept {
                return _Traits_4_neon::_Cmp_eq_idx(_First, _Second);
            }

            static _Vec_t _Min(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vminq_f32(_First, _Second);
            }

            static _Vec_t _Max(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vmaxq_f32(_First, _Second);
            }

            static _Idx_t _Mask_cast(const _Idx_t _Mask) noexcept {
                return _Mask;
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_f_sse : _Traits_f_base, _Traits_sse_base {
            using _Vec_t                       = __m128;
            static constexpr bool _Has_min_max = true;

            static __m128 _Load(const void* const _Src) noexcept {
                return _mm_loadu_ps(reinterpret_cast<const float*>(_Src));
            }

            static __m128i _Inc(const __m128i _Idx) noexcept {
                return _mm_add_epi32(_Idx, _mm_set1_epi32(1));
            }

            template <class _Fn>
            static __m128 _H_func(const __m128 _Cur, const _Fn _Funct) noexcept {
                __m128 _H_min_val = _Cur;
                _H_min_val        = _Funct(_mm_shuffle_ps(_H_min_val, _H_min_val, _MM_SHUFFLE(2, 3, 0, 1)), _H_min_val);
                _H_min_val        = _Funct(_mm_shuffle_ps(_H_min_val, _H_min_val, _MM_SHUFFLE(1, 0, 3, 2)), _H_min_val);
                return _H_min_val;
            }

            static __m128 _H_min(const __m128 _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m128 _Val1, const __m128 _Val2) noexcept { return _mm_min_ps(_Val1, _Val2); });
            }

            static __m128 _H_max(const __m128 _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m128 _Val1, const __m128 _Val2) noexcept { return _mm_max_ps(_Val1, _Val2); });
            }

            static __m128i _H_min_u(const __m128i _Cur) noexcept {
                return _Traits_4_sse::_H_min_u(_Cur);
            }

            static __m128i _H_max_u(const __m128i _Cur) noexcept {
                return _Traits_4_sse::_H_max_u(_Cur);
            }

            static float _Get_any(const __m128 _Cur) noexcept {
                return _mm_cvtss_f32(_Cur);
            }

            static uint32_t _Get_v_pos(const __m128i _Idx) noexcept {
                return _Traits_4_sse::_Get_v_pos(_Idx);
            }

            static __m128 _Cmp_eq(const __m128 _First, const __m128 _Second) noexcept {
                return _mm_cmpeq_ps(_First, _Second);
            }

            static __m128 _Cmp_gt(const __m128 _First, const __m128 _Second) noexcept {
                return _mm_cmpgt_ps(_First, _Second);
            }

            static __m128i _Cmp_eq_idx(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi32(_First, _Second);
            }

            static __m128 _Min(const __m128 _First, const __m128 _Second) noexcept {
                return _mm_min_ps(_Second, _First);
            }

            static __m128 _Max(const __m128 _First, const __m128 _Second) noexcept {
                return _mm_max_ps(_Second, _First);
            }

            static __m128i _Mask_cast(const __m128 _Mask) noexcept {
                return _mm_castps_si128(_Mask);
            }
        };

        struct _Traits_f_avx : _Traits_f_base, _Traits_avx_base {
            static constexpr size_t _Tail_mask = 0x1C;
            using _Vec_t                       = __m256;
            static constexpr bool _Has_min_max = true;

            static __m256 _Blendval(const __m256 _Px1, const __m256 _Px2, const __m256i _Msk) noexcept {
                return _mm256_blendv_ps(_Px1, _Px2, _mm256_castsi256_ps(_Msk));
            }

            static __m256 _Load(const void* const _Src) noexcept {
                return _mm256_loadu_ps(reinterpret_cast<const float*>(_Src));
            }

            static __m256 _Load_mask(const void* const _Src, const __m256i _Mask) noexcept {
                return _mm256_maskload_ps(reinterpret_cast<const float*>(_Src), _Mask);
            }

            static __m256i _Inc(const __m256i _Idx) noexcept {
                return _mm256_add_epi32(_Idx, _mm256_set1_epi32(1));
            }

            template <class _Fn>
            static __m256 _H_func(const __m256 _Cur, const _Fn _Funct) noexcept {
                __m256 _H_min_val = _Cur;
                _H_min_val = _Funct(_mm256_shuffle_ps(_H_min_val, _H_min_val, _MM_SHUFFLE(2, 3, 0, 1)), _H_min_val);
                _H_min_val = _Funct(_mm256_shuffle_ps(_H_min_val, _H_min_val, _MM_SHUFFLE(1, 0, 3, 2)), _H_min_val);
                _H_min_val = _Funct(_mm256_permute2f128_ps(_H_min_val, _mm256_undefined_ps(), 0x01), _H_min_val);
                return _H_min_val;
            }

            static __m256 _H_min(const __m256 _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m256 _Val1, const __m256 _Val2) noexcept { return _mm256_min_ps(_Val1, _Val2); });
            }

            static __m256 _H_max(const __m256 _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m256 _Val1, const __m256 _Val2) noexcept { return _mm256_max_ps(_Val1, _Val2); });
            }

            static __m256i _H_min_u(const __m256i _Cur) noexcept {
                return _Traits_4_avx::_H_min_u(_Cur);
            }

            static __m256i _H_max_u(const __m256i _Cur) noexcept {
                return _Traits_4_avx::_H_max_u(_Cur);
            }

            static float _Get_any(const __m256 _Cur) noexcept {
                return _mm256_cvtss_f32(_Cur);
            }

            static uint32_t _Get_v_pos(const __m256i _Idx) noexcept {
                return _Traits_4_avx::_Get_v_pos(_Idx);
            }

            static __m256 _Cmp_eq(const __m256 _First, const __m256 _Second) noexcept {
                return _mm256_cmp_ps(_First, _Second, _CMP_EQ_OQ);
            }

            static __m256 _Cmp_gt(const __m256 _First, const __m256 _Second) noexcept {
                return _mm256_cmp_ps(_First, _Second, _CMP_GT_OQ);
            }

            static __m256i _Cmp_eq_idx(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi32(_First, _Second);
            }

            static __m256 _Min(const __m256 _First, const __m256 _Second) noexcept {
                return _mm256_min_ps(_Second, _First);
            }

            static __m256 _Max(const __m256 _First, const __m256 _Second) noexcept {
                return _mm256_max_ps(_Second, _First);
            }

            static __m256i _Mask_cast(const __m256 _Mask) noexcept {
                return _mm256_castps_si256(_Mask);
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        struct _Traits_d_base {
            using _Signed_t   = double;
            using _Unsigned_t = void;

            using _Minmax_i_t = _Min_max_d;
            using _Minmax_u_t = void;

            static constexpr bool _Has_portion_max = false;
        };

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_d_neon : _Traits_d_base, _Traits_neon_base {
            using _Vec_t                            = float64x2_t;
            using _Idx_t                            = int64x2_t;
            static constexpr bool _Has_unsigned_cmp = false;
            static constexpr bool _Has_min_max      = true;

            static _Idx_t _Zero() noexcept {
                return vdupq_n_s64(0);
            }

            static _Idx_t _All_ones() noexcept {
                return vreinterpretq_s64_s8(vdupq_n_s8(static_cast<int8_t>(0xFF)));
            }

            static _Idx_t _Blend(const _Idx_t _Px1, const _Idx_t _Px2, const _Idx_t _Msk) noexcept {
                return vbslq_s64(vreinterpretq_u64_s64(_Msk), _Px2, _Px1);
            }

            // Compresses a 128-bit Mask of 2 64-bit values into a 64-bit Mask of 2 32-bit values.
            static uint64_t _Mask(const int64x2_t _Val) noexcept {
                return _Traits_8_neon::_Mask(_Val);
            }

            static uint64_t _Match_mask(const _Idx_t _Val_lo, const _Idx_t _Val_hi) noexcept {
                return _Traits_8_neon::_Match_mask(_Val_lo, _Val_hi);
            }

            static unsigned long _Get_first_h_pos(const uint64_t _Mask) noexcept {
                return _Traits_8_neon::_Get_first_h_pos(_Mask);
            }

            static unsigned long _Get_last_h_pos(const uint64_t _Mask) noexcept {
                return 15 - (_CountLeadingZeros64(_Mask) >> 2);
            }

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_f64(reinterpret_cast<const float64_t*>(_Src));
            }

            static _Idx_t _Inc(const _Idx_t _Idx) noexcept {
                return vaddq_s64(_Idx, vdupq_n_s64(1));
            }

            static _Vec_t _H_min(const _Vec_t _Cur) noexcept {
                return vdupq_n_f64(vminvq_f64(_Cur));
            }

            static _Vec_t _H_max(const _Vec_t _Cur) noexcept {
                return vdupq_n_f64(vmaxvq_f64(_Cur));
            }

            static _Idx_t _H_min_u(const _Idx_t _Cur) noexcept {
                return _Traits_8_neon::_H_min_u(_Cur);
            }

            static _Idx_t _H_max_u(const _Idx_t _Cur) noexcept {
                return _Traits_8_neon::_H_max_u(_Cur);
            }

            static double _Get_any(const _Vec_t _Cur) noexcept {
                return vgetq_lane_f64(_Cur, 0);
            }

            static _Traits_8_base::_Unsigned_t _Get_v_pos(const _Idx_t _Cur) noexcept {
                return static_cast<_Traits_8_base::_Unsigned_t>(vgetq_lane_s64(_Cur, 0));
            }

            static _Idx_t _Cmp_eq(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s64_u64(vceqq_f64(_First, _Second));
            }

            static _Idx_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vreinterpretq_s64_u64(vcgtq_f64(_First, _Second));
            }

            static _Idx_t _Cmp_eq_idx(const _Idx_t _First, const _Idx_t _Second) noexcept {
                return vreinterpretq_s64_u64(vceqq_s64(_First, _Second));
            }

            static _Vec_t _Min(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vminq_f64(_First, _Second);
            }

            static _Vec_t _Max(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return vmaxq_f64(_First, _Second);
            }

            static _Idx_t _Mask_cast(const _Idx_t _Mask) noexcept {
                return _Mask;
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_d_sse : _Traits_d_base, _Traits_sse_base {
            using _Vec_t                       = __m128d;
            static constexpr bool _Has_min_max = true;

            static __m128d _Load(const void* const _Src) noexcept {
                return _mm_loadu_pd(reinterpret_cast<const double*>(_Src));
            }

            static __m128i _Inc(const __m128i _Idx) noexcept {
                return _mm_add_epi64(_Idx, _mm_set1_epi64x(1));
            }

            template <class _Fn>
            static __m128d _H_func(const __m128d _Cur, const _Fn _Funct) noexcept {
                __m128d _H_min_val = _Cur;
                _H_min_val         = _Funct(_mm_shuffle_pd(_H_min_val, _H_min_val, 1), _H_min_val);
                return _H_min_val;
            }

            static __m128d _H_min(const __m128d _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m128d _Val1, const __m128d _Val2) noexcept { return _mm_min_pd(_Val1, _Val2); });
            }

            static __m128d _H_max(const __m128d _Cur) noexcept {
                return _H_func(
                    _Cur, [](const __m128d _Val1, const __m128d _Val2) noexcept { return _mm_max_pd(_Val1, _Val2); });
            }

            static __m128i _H_min_u(const __m128i _Cur) noexcept {
                return _Traits_8_sse::_H_min_u(_Cur);
            }

            static __m128i _H_max_u(const __m128i _Cur) noexcept {
                return _Traits_8_sse::_H_max_u(_Cur);
            }
            static double _Get_any(const __m128d _Cur) noexcept {
                return _mm_cvtsd_f64(_Cur);
            }

            static uint64_t _Get_v_pos(const __m128i _Idx) noexcept {
                return _Traits_8_sse::_Get_v_pos(_Idx);
            }

            static __m128d _Cmp_eq(const __m128d _First, const __m128d _Second) noexcept {
                return _mm_cmpeq_pd(_First, _Second);
            }

            static __m128d _Cmp_gt(const __m128d _First, const __m128d _Second) noexcept {
                return _mm_cmpgt_pd(_First, _Second);
            }

            static __m128i _Cmp_eq_idx(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpeq_epi64(_First, _Second);
            }

            static __m128d _Min(const __m128d _First, const __m128d _Second) noexcept {
                return _mm_min_pd(_Second, _First);
            }

            static __m128d _Max(const __m128d _First, const __m128d _Second) noexcept {
                return _mm_max_pd(_Second, _First);
            }

            static __m128i _Mask_cast(const __m128d _Mask) noexcept {
                return _mm_castpd_si128(_Mask);
            }
        };

        struct _Traits_d_avx : _Traits_d_base, _Traits_avx_base {
            static constexpr size_t _Tail_mask = 0x18;
            using _Vec_t                       = __m256d;
            static constexpr bool _Has_min_max = true;

            static __m256d _Blendval(const __m256d _Px1, const __m256d _Px2, const __m256i _Msk) noexcept {
                return _mm256_blendv_pd(_Px1, _Px2, _mm256_castsi256_pd(_Msk));
            }

            static __m256d _Load(const void* const _Src) noexcept {
                return _mm256_loadu_pd(reinterpret_cast<const double*>(_Src));
            }

            static __m256d _Load_mask(const void* const _Src, const __m256i _Mask) noexcept {
                return _mm256_maskload_pd(reinterpret_cast<const double*>(_Src), _Mask);
            }

            static __m256i _Inc(const __m256i _Idx) noexcept {
                return _mm256_add_epi64(_Idx, _mm256_set1_epi64x(1));
            }

            template <class _Fn>
            static __m256d _H_func(const __m256d _Cur, const _Fn _Funct) noexcept {
                __m256d _H_min_val = _Cur;
                _H_min_val         = _Funct(_mm256_shuffle_pd(_H_min_val, _H_min_val, 0b0101), _H_min_val);
                _H_min_val         = _Funct(_mm256_permute4x64_pd(_H_min_val, _MM_SHUFFLE(1, 0, 3, 2)), _H_min_val);
                return _H_min_val;
            }

            static __m256d _H_min(const __m256d _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256d _Val1, const __m256d _Val2) noexcept { return _mm256_min_pd(_Val1, _Val2); });
            }

            static __m256d _H_max(const __m256d _Cur) noexcept {
                return _H_func(_Cur,
                    [](const __m256d _Val1, const __m256d _Val2) noexcept { return _mm256_max_pd(_Val1, _Val2); });
            }

            static __m256i _H_min_u(const __m256i _Cur) noexcept {
                return _Traits_8_avx::_H_min_u(_Cur);
            }

            static __m256i _H_max_u(const __m256i _Cur) noexcept {
                return _Traits_8_avx::_H_max_u(_Cur);
            }

            static double _Get_any(const __m256d _Cur) noexcept {
                return _mm256_cvtsd_f64(_Cur);
            }

            static uint64_t _Get_v_pos(const __m256i _Idx) noexcept {
                return _Traits_8_avx::_Get_v_pos(_Idx);
            }

            static __m256d _Cmp_eq(const __m256d _First, const __m256d _Second) noexcept {
                return _mm256_cmp_pd(_First, _Second, _CMP_EQ_OQ);
            }

            static __m256d _Cmp_gt(const __m256d _First, const __m256d _Second) noexcept {
                return _mm256_cmp_pd(_First, _Second, _CMP_GT_OQ);
            }

            static __m256i _Cmp_eq_idx(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpeq_epi64(_First, _Second);
            }

            static __m256d _Min(const __m256d _First, const __m256d _Second) noexcept {
                return _mm256_min_pd(_Second, _First);
            }

            static __m256d _Max(const __m256d _First, const __m256d _Second) noexcept {
                return _mm256_max_pd(_Second, _First);
            }

            static __m256i _Mask_cast(const __m256d _Mask) noexcept {
                return _mm256_castpd_si256(_Mask);
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        struct _Traits_1 {
            using _Scalar = _Traits_scalar<_Traits_1_base>;
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_1_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_1_sse;
            using _Avx = _Traits_1_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        struct _Traits_2 {
            using _Scalar = _Traits_scalar<_Traits_2_base>;
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_2_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_2_sse;
            using _Avx = _Traits_2_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        struct _Traits_4 {
            using _Scalar = _Traits_scalar<_Traits_4_base>;
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_4_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_4_sse;
            using _Avx = _Traits_4_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        struct _Traits_8 {
            using _Scalar = _Traits_scalar<_Traits_8_base>;
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_8_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_8_sse;
            using _Avx = _Traits_8_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        struct _Traits_f {
            using _Scalar = _Traits_scalar<_Traits_f_base>;
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_f_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_f_sse;
            using _Avx = _Traits_f_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        struct _Traits_d {
            using _Scalar = _Traits_scalar<_Traits_d_base>;
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_d_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_d_sse;
            using _Avx = _Traits_d_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        template <class _Traits, bool _Use_signed_type, class _Ty>
        auto _H_min_wrap(const _Ty _Vals) noexcept {
            if constexpr (_Use_signed_type) {
                return _Traits::_H_min(_Vals);
            } else {
                return _Traits::_H_min_u(_Vals);
            }
        }

        template <class _Traits, bool _Use_signed_type, class _Ty>
        auto _H_max_wrap(const _Ty _Vals) noexcept {
            if constexpr (_Use_signed_type) {
                return _Traits::_H_max(_Vals);
            } else {
                return _Traits::_H_max_u(_Vals);
            }
        }

        template <_Min_max_mode _Mode, class _Traits, bool _Is_signed>
        auto _Minmax_element_impl(const void* _First, const void* const _Last) noexcept {
            constexpr bool _Use_signed_type = _Is_signed || !_Traits::_Has_unsigned_cmp;
            using _Ty = std::conditional_t<_Is_signed, typename _Traits::_Signed_t, typename _Traits::_Unsigned_t>;
            using _TyCor =
                std::conditional_t<_Use_signed_type, typename _Traits::_Signed_t, typename _Traits::_Unsigned_t>;

            const void* _Res_min = _First;
            const void* _Res_max = _First;
            _Ty _Cur_min_val;
            _Ty _Cur_max_val;

            if constexpr (std::is_floating_point_v<_TyCor>) {
                _Cur_min_val = std::numeric_limits<_TyCor>::infinity();
                _Cur_max_val = -std::numeric_limits<_TyCor>::infinity();
            } else {
                _Cur_min_val = static_cast<_Ty>(std::numeric_limits<_TyCor>::max());
                _Cur_max_val = static_cast<_Ty>(std::numeric_limits<_TyCor>::min());
            }

            if constexpr (_Traits::_Vectorized) {
                auto _Base                = static_cast<const char*>(_First);
                size_t _Portion_byte_size = _Byte_length(_First, _Last) & ~_Traits::_Vec_mask;

                if constexpr (_Traits::_Has_portion_max) {
                    // vector of indices will wrap around at exactly this size
                    constexpr size_t _Max_portion_byte_size = _Traits::_Portion_max * _Traits::_Vec_size;
                    if (_Portion_byte_size > _Max_portion_byte_size) {
                        _Portion_byte_size = _Max_portion_byte_size;
                    }
                }

                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Portion_byte_size);

                // Load values and if unsigned adjust them to be signed (for signed vector comparisons)
                auto _Cur_vals = _Traits::_Load(_First);
                if constexpr (!_Is_signed && !_Traits::_Has_unsigned_cmp) {
                    _Cur_vals = _Traits::_Sign_correction(_Cur_vals);
                }
                auto _Cur_vals_min = _Cur_vals; // vector of vertical minimum values
                auto _Cur_idx_min  = _Traits::_Zero(); // vector of vertical minimum indices
                auto _Cur_vals_max = _Cur_vals; // vector of vertical maximum values
                auto _Cur_idx_max  = _Traits::_Zero(); // vector of vertical maximum indices
                auto _Cur_idx      = _Traits::_Zero(); // current vector of indices

                const auto _Cmp_gt_wrap = [](const auto _First, const auto _Second) noexcept {
                    if constexpr (_Use_signed_type) {
                        return _Traits::_Cmp_gt(_First, _Second);
                    } else {
                        return _Traits::_Cmp_gt_u(_First, _Second);
                    }
                };
                const auto _Min_wrap = [](const auto _First, const auto _Second,
                                           [[maybe_unused]] const auto _Mask) noexcept {
                    if constexpr (!_Traits::_Has_min_max) {
                        return _Traits::_Blendval(_First, _Second, _Mask);
                    } else if constexpr (_Use_signed_type) {
                        return _Traits::_Min(_First, _Second);
                    } else {
                        return _Traits::_Min_u(_First, _Second);
                    }
                };
                const auto _Max_wrap = [](const auto _First, const auto _Second,
                                           [[maybe_unused]] const auto _Mask) noexcept {
                    if constexpr (!_Traits::_Has_min_max) {
                        return _Traits::_Blendval(_First, _Second, _Mask);
                    } else if constexpr (_Use_signed_type) {
                        return _Traits::_Max(_First, _Second);
                    } else {
                        return _Traits::_Max_u(_First, _Second);
                    }
                };
                const auto _Less_wrap = [](const auto _Lhs, const auto _Rhs) noexcept {
                    return static_cast<_TyCor>(_Lhs) < static_cast<_TyCor>(_Rhs);
                };

                const auto _Update_min_max = [&](const auto _Cur_vals, [[maybe_unused]] const auto _Blend_idx_0,
                                                 const auto _Blend_idx_1) noexcept {
                    if constexpr ((_Mode & _Mode_min) != 0) {
                        // Looking for the first occurrence of minimum, don't overwrite with newly found occurrences
                        const auto _Is_less = _Cmp_gt_wrap(_Cur_vals_min, _Cur_vals); // _Cur_vals < _Cur_vals_min
                        // Remember their vertical indices
                        _Cur_idx_min  = _Blend_idx_1(_Cur_idx_min, _Cur_idx, _Traits::_Mask_cast(_Is_less));
                        _Cur_vals_min = _Min_wrap(_Cur_vals_min, _Cur_vals, _Is_less); // Update the current minimum
                    }

                    if constexpr (_Mode == _Mode_max) {
                        // Looking for the first occurrence of maximum, don't overwrite with newly found occurrences
                        // _Cur_vals > _Cur_vals_max
                        const auto _Is_greater = _Cmp_gt_wrap(_Cur_vals, _Cur_vals_max);
                        // Remember their vertical indices
                        _Cur_idx_max = _Blend_idx_1(_Cur_idx_max, _Cur_idx, _Traits::_Mask_cast(_Is_greater));
                        // Update the current maximum
                        _Cur_vals_max = _Max_wrap(_Cur_vals_max, _Cur_vals, _Is_greater);
                    } else if constexpr (_Mode == _Mode_both) {
                        // Looking for the last occurrence of maximum, do overwrite with newly found occurrences
                        // !(_Cur_vals >= _Cur_vals_max)
                        const auto _Is_less = _Cmp_gt_wrap(_Cur_vals_max, _Cur_vals);
                        // Remember their vertical indices
                        _Cur_idx_max  = _Blend_idx_0(_Cur_idx_max, _Cur_idx, _Traits::_Mask_cast(_Is_less));
                        _Cur_vals_max = _Max_wrap(_Cur_vals, _Cur_vals_max, _Is_less); // Update the current maximum
                    }
                };

                const auto _Blend_idx_0 = [](const auto _Prev, const auto _Cur, const auto _Mask) noexcept {
                    return _Traits::_Blend(_Cur, _Prev, _Mask);
                };

                const auto _Blend_idx_1 = [](const auto _Prev, const auto _Cur, const auto _Mask) noexcept {
                    return _Traits::_Blend(_Prev, _Cur, _Mask);
                };

                for (;;) {
                    _Advance_bytes(_First, _Traits::_Vec_size);

                    // Increment vertical indices. Will stop at exactly wrap around, if not reach the end before
                    _Cur_idx = _Traits::_Inc(_Cur_idx);

                    if (_First != _Stop_at) {
                        // This is the main part, finding vertical minimum/maximum

                        // Load values and if unsigned adjust them to be signed (for signed vector comparisons)
                        _Cur_vals = _Traits::_Load(_First);
                        if constexpr (!_Is_signed && !_Traits::_Has_unsigned_cmp) {
                            _Cur_vals = _Traits::_Sign_correction(_Cur_vals);
                        }

                        _Update_min_max(_Cur_vals, _Blend_idx_0, _Blend_idx_1);
                    } else {
                        if constexpr (_Traits::_Tail_mask != 0) {
                            const size_t _Remaining_byte_size = _Byte_length(_First, _Last);
                            bool _Process_tail_bytes;

                            if constexpr (_Traits::_Has_portion_max) {
                                // Was it the last portion?
                                _Process_tail_bytes = (_Remaining_byte_size & ~_Traits::_Vec_mask) == 0;

                                if (_Process_tail_bytes && _mm256_testz_si256(_Cur_idx, _Cur_idx)) {
                                    // _Cur_idx has overflowed, this happens if the last portion was the whole portion,
                                    // don't process tail bytes here then, as the match will have an incorrect index
                                    // (it will be handled in the scalar part)
                                    _Process_tail_bytes = false;
                                }
                            } else {
                                _Process_tail_bytes = true;
                            }

                            const size_t _Tail_byte_size = _Remaining_byte_size & _Traits::_Tail_mask;

                            if (_Process_tail_bytes && _Tail_byte_size != 0) {
                                const auto _Tail_mask = _Avx2_tail_mask_32(_Tail_byte_size);
                                auto _Tail_vals       = _Traits::_Load_mask(_First, _Tail_mask);
                                if constexpr (!_Is_signed && !_Traits::_Has_unsigned_cmp) {
                                    _Tail_vals = _Traits::_Sign_correction(_Tail_vals);
                                }
                                _Cur_vals = _Traits::_Blendval(_Cur_vals, _Tail_vals, _Tail_mask);

                                const auto _Blend_idx_0_mask = [_Tail_mask](const auto _Prev, const auto _Cur,
                                                                   const auto _Mask) noexcept {
                                    return _Traits::_Blend(_Prev, _Cur, _mm256_andnot_si256(_Mask, _Tail_mask));
                                };

                                const auto _Blend_idx_1_mask = [_Tail_mask](const auto _Prev, const auto _Cur,
                                                                   const auto _Mask) noexcept {
                                    return _Traits::_Blend(_Prev, _Cur, _mm256_and_si256(_Tail_mask, _Mask));
                                };

                                _Update_min_max(_Cur_vals, _Blend_idx_0_mask, _Blend_idx_1_mask);
                                _Advance_bytes(_First, _Tail_byte_size);
                            }
                        }

                        // Reached end or indices wrap around point.
                        // Compute horizontal min and/or max. Determine horizontal and vertical position of it.

                        if constexpr ((_Mode & _Mode_min) != 0) {
                            // Vector populated by the smallest element
                            const auto _H_min     = _H_min_wrap<_Traits, _Use_signed_type>(_Cur_vals_min);
                            const auto _H_min_val = _Traits::_Get_any(_H_min); // Get any element of it

                            if (_Less_wrap(_H_min_val, _Cur_min_val)) { // Current horizontal min is less than the old
                                _Cur_min_val = _H_min_val; // update min
                                // Mask of all elems eq to min
                                const auto _Eq_mask = _Traits::_Cmp_eq(_H_min, _Cur_vals_min);
                                auto _Mask          = _Traits::_Mask(_Traits::_Mask_cast(_Eq_mask));
                                // Indices of minimum elements or the greatest index if none
                                const auto _Idx_min_val =
                                    _Traits::_Blend(_Traits::_All_ones(), _Cur_idx_min, _Traits::_Mask_cast(_Eq_mask));
                                auto _Idx_min = _Traits::_H_min_u(_Idx_min_val); // The smallest indices
                                // Select the smallest vertical indices from the smallest element mask
                                _Mask &= _Traits::_Mask(_Traits::_Cmp_eq_idx(_Idx_min, _Idx_min_val));

                                // Find the smallest horizontal index
                                const unsigned long _H_pos = _Traits::_Get_first_h_pos(_Mask);

                                // Extract its vertical index
                                const auto _V_pos = _Traits::_Get_v_pos(_Idx_min);
                                // Finally, compute the pointer
                                _Res_min = _Base + static_cast<size_t>(_V_pos) * _Traits::_Vec_size + _H_pos;
                            }
                        }

                        if constexpr ((_Mode & _Mode_max) != 0) {
                            // Vector populated by the largest element
                            const auto _H_max     = _H_max_wrap<_Traits, _Use_signed_type>(_Cur_vals_max);
                            const auto _H_max_val = _Traits::_Get_any(_H_max); // Get any element of it

                            if (_Mode == _Mode_both && !_Less_wrap(_H_max_val, _Cur_max_val)
                                || _Mode == _Mode_max && _Less_wrap(_Cur_max_val, _H_max_val)) {
                                // max_element: current horizontal max is greater than the old, update max
                                // minmax_element: current horizontal max is not less than the old, update max
                                _Cur_max_val = _H_max_val;

                                // Mask of all elems eq to max
                                const auto _Eq_mask = _Traits::_Cmp_eq(_H_max, _Cur_vals_max);
                                auto _Mask          = _Traits::_Mask(_Traits::_Mask_cast(_Eq_mask));

                                unsigned long _H_pos;
                                size_t _V_pos;
                                if constexpr (_Mode == _Mode_both) {
                                    // Looking for the last occurrence of maximum
                                    // Indices of maximum elements or zero if none
                                    const auto _Idx_max_val =
                                        _Traits::_Blend(_Traits::_Zero(), _Cur_idx_max, _Traits::_Mask_cast(_Eq_mask));
                                    const auto _Idx_max = _Traits::_H_max_u(_Idx_max_val); // The greatest indices
                                    // Select the greatest vertical indices from the largest element mask
                                    _Mask &= _Traits::_Mask(_Traits::_Cmp_eq_idx(_Idx_max, _Idx_max_val));

                                    // Find the largest horizontal index
                                    _H_pos = _Traits::_Get_last_h_pos(_Mask);
                                    _H_pos -= sizeof(_Cur_max_val) - 1; // Correct from highest val bit to lowest

                                    // Extract its vertical index
                                    _V_pos = static_cast<size_t>(_Traits::_Get_v_pos(_Idx_max));
                                } else {
                                    // Looking for the first occurrence of maximum
                                    // Indices of maximum elements or the greatest index if none
                                    const auto _Idx_max_val = _Traits::_Blend(
                                        _Traits::_All_ones(), _Cur_idx_max, _Traits::_Mask_cast(_Eq_mask));
                                    const auto _Idx_max = _Traits::_H_min_u(_Idx_max_val); // The smallest indices

                                    // Select the smallest vertical indices from the largest element mask
                                    _Mask &= _Traits::_Mask(_Traits::_Cmp_eq_idx(_Idx_max, _Idx_max_val));

                                    // Find the smallest horizontal index
                                    _H_pos = _Traits::_Get_first_h_pos(_Mask);

                                    // Extract its vertical index
                                    _V_pos = static_cast<size_t>(_Traits::_Get_v_pos(_Idx_max));
                                }

                                // Finally, compute the pointer
                                _Res_max = _Base + _V_pos * _Traits::_Vec_size + _H_pos;
                            }
                        }
                        // Horizontal part done, results are saved, now need to see if there is another portion.

                        if constexpr (_Traits::_Has_portion_max) {
                            // Either the last portion or wrapping point reached, need to determine
                            _Portion_byte_size = _Byte_length(_First, _Last) & ~_Traits::_Vec_mask;
                            if (_Portion_byte_size == 0) {
                                break; // That was the last portion
                            }
                            // Start next portion to handle the wrapping indices. Assume _Cur_idx is zero
                            constexpr size_t _Max_portion_byte_size = _Traits::_Portion_max * _Traits::_Vec_size;
                            if (_Portion_byte_size > _Max_portion_byte_size) {
                                _Portion_byte_size = _Max_portion_byte_size;
                            }

                            _Advance_bytes(_Stop_at, _Portion_byte_size);
                            // Indices will be relative to the new base
                            _Base = static_cast<const char*>(_First);
                            // Load values and if unsigned adjust them to be signed (for signed vector comparisons)
                            _Cur_vals = _Traits::_Load(_First);
                            if constexpr (!_Is_signed && !_Traits::_Has_unsigned_cmp) {
                                _Cur_vals = _Traits::_Sign_correction(_Cur_vals);
                            }

                            if constexpr ((_Mode & _Mode_min) != 0) {
                                _Cur_vals_min = _Cur_vals;
                                _Cur_idx_min  = _Traits::_Zero();
                            }

                            if constexpr ((_Mode & _Mode_max) != 0) {
                                _Cur_vals_max = _Cur_vals;
                                _Cur_idx_max  = _Traits::_Zero();
                            }
                        } else {
                            break; // No wrapping, so it was the only portion
                        }
                    }
                }

                _Traits::_Exit_vectorized(); // TRANSITION, DevCom-10331414
            }

            constexpr bool _Skip_scalar_tail =
                (_Traits::_Tail_mask & sizeof(_Ty)) == sizeof(_Ty) && !_Traits::_Has_portion_max;

            if constexpr (!_Skip_scalar_tail) {
                if constexpr (!_Is_signed && !_Traits::_Has_unsigned_cmp) {
                    constexpr _Ty _Correction = _Ty{1} << (sizeof(_Ty) * 8 - 1);

                    if constexpr ((_Mode & _Mode_min) != 0) {
                        _Cur_min_val += _Correction;
                    }

                    if constexpr ((_Mode & _Mode_max) != 0) {
                        _Cur_max_val += _Correction;
                    }
                }

                for (auto _Ptr = static_cast<const _Ty*>(_First); _Ptr != _Last; ++_Ptr) {
                    if constexpr ((_Mode & _Mode_min) != 0) {
                        if (*_Ptr < _Cur_min_val) {
                            _Res_min     = _Ptr;
                            _Cur_min_val = *_Ptr;
                        }
                    }

                    if constexpr (_Mode == _Mode_max) {
                        if (_Cur_max_val < *_Ptr) {
                            _Res_max     = _Ptr;
                            _Cur_max_val = *_Ptr;
                        }
                    } else if constexpr (_Mode == _Mode_both) {
                        // Not using else after the _Cur_min part for _Mode_both!
                        // * Needed for correctness if start with max, as we don't handle specially the first element.
                        // * Promote branchless code generation.
                        if (_Cur_max_val <= *_Ptr) {
                            _Res_max     = _Ptr;
                            _Cur_max_val = *_Ptr;
                        }
                    }
                }
            }

            if constexpr (_Mode == _Mode_min) {
                return _Res_min;
            } else if constexpr (_Mode == _Mode_max) {
                return _Res_max;
            } else {
                return _Min_max_element_t{_Res_min, _Res_max};
            }
        }

        template <_Min_max_mode _Mode, class _Traits, bool _Is_signed>
        auto __stdcall _Minmax_element_disp(const void* const _First, const void* const _Last) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            if constexpr (!std::is_same_v<typename _Traits::_Neon, _Traits_8_neon>) {
                if (_Byte_length(_First, _Last) >= 16) {
                    return _Minmax_element_impl<_Mode, typename _Traits::_Neon, _Is_signed>(_First, _Last);
                }
            }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            if (_Byte_length(_First, _Last) >= 32 && _Use_avx2()) {
                return _Minmax_element_impl<_Mode, typename _Traits::_Avx, _Is_signed>(_First, _Last);
            }

            if (_Byte_length(_First, _Last) >= 16 && _Use_sse42()) {
                return _Minmax_element_impl<_Mode, typename _Traits::_Sse, _Is_signed>(_First, _Last);
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

            return _Minmax_element_impl<_Mode, typename _Traits::_Scalar, _Is_signed>(_First, _Last);
        }

        template <_Min_max_mode _Mode, class _Traits, bool _Is_signed, bool _Unrolled = false>
        auto _Minmax_impl(const void* _First, const void* const _Last) noexcept {
            using _Ty    = std::conditional_t<_Is_signed, typename _Traits::_Signed_t, typename _Traits::_Unsigned_t>;
            using _VecTy = _Traits::_Vec_t;

            _Ty _Cur_min_val; // initialized in both of the branches below
            _Ty _Cur_max_val; // initialized in both of the branches below

            if constexpr (_Traits::_Vectorized) {
                constexpr size_t _Lanes          = _Unrolled ? 2 : 1;
                constexpr size_t _Bytes_per_iter = _Lanes * _Traits::_Vec_size;

                const size_t _Total_size_bytes = _Byte_length(_First, _Last);
                const size_t _Vec_byte_size    = _Total_size_bytes & ~(_Bytes_per_iter - 1);

                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Vec_byte_size);

                // We don't have unsigned 64-bit stuff, so we'll use sign correction just for that case
                constexpr bool _Sign_correction = !_Traits::_Has_min_max && !_Is_signed && !_Traits::_Has_unsigned_cmp;
                constexpr bool _Use_signed_type = _Is_signed || _Sign_correction;

                _VecTy _Cur_vals[_Lanes];
                _VecTy _Cur_vals_min[_Lanes]; // vector of vertical minimum values
                _VecTy _Cur_vals_max[_Lanes]; // vector of vertical maximum values
                for (size_t _Lane = 0; _Lane < _Lanes; ++_Lane) {
                    _Cur_vals[_Lane] = _Traits::_Load(static_cast<const uint8_t*>(_First) + _Lane * _Traits::_Vec_size);
                    if constexpr (_Sign_correction) {
                        _Cur_vals[_Lane] = _Traits::_Sign_correction(_Cur_vals[_Lane]);
                    }
                    _Cur_vals_min[_Lane] = _Cur_vals[_Lane];
                    _Cur_vals_max[_Lane] = _Cur_vals[_Lane];
                }

                const auto _Min_wrap = [](const auto _First, const auto _Second) noexcept {
                    if constexpr (!_Traits::_Has_min_max) {
                        if constexpr (_Use_signed_type) {
                            return _Traits::_Blendval(_First, _Second, _Traits::_Cmp_gt(_First, _Second));
                        } else {
                            return _Traits::_Blendval(_First, _Second, _Traits::_Cmp_gt_u(_First, _Second));
                        }
                    } else {
                        if constexpr (_Use_signed_type) {
                            return _Traits::_Min(_First, _Second);
                        } else {
                            return _Traits::_Min_u(_First, _Second);
                        }
                    }
                };

                const auto _Max_wrap = [](const auto _First, const auto _Second) noexcept {
                    if constexpr (!_Traits::_Has_min_max) {
                        if constexpr (_Use_signed_type) {
                            return _Traits::_Blendval(_First, _Second, _Traits::_Cmp_gt(_Second, _First));
                        } else {
                            return _Traits::_Blendval(_First, _Second, _Traits::_Cmp_gt_u(_Second, _First));
                        }
                    } else {
                        if constexpr (_Use_signed_type) {
                            return _Traits::_Max(_First, _Second);
                        } else {
                            return _Traits::_Max_u(_First, _Second);
                        }
                    }
                };

                const auto _Update_min_max = [&](const auto _Cur_vals, size_t _Lane = 0) noexcept {
                    if constexpr ((_Mode & _Mode_min) != 0) {
                        _Cur_vals_min[_Lane] = _Min_wrap(_Cur_vals_min[_Lane], _Cur_vals); // Update the current minimum
                    }

                    if constexpr ((_Mode & _Mode_max) != 0) {
                        _Cur_vals_max[_Lane] = _Max_wrap(_Cur_vals_max[_Lane], _Cur_vals); // Update the current maximum
                    }
                };

                for (;;) {
                    _Advance_bytes(_First, _Bytes_per_iter);

                    if (_First != _Stop_at) {
                        // This is the main part, finding vertical minimum/maximum

                        for (size_t _Lane = 0; _Lane < _Lanes; ++_Lane) {
                            _Cur_vals[_Lane] =
                                _Traits::_Load(static_cast<const uint8_t*>(_First) + _Lane * _Traits::_Vec_size);

                            if constexpr (_Sign_correction) {
                                _Cur_vals[_Lane] = _Traits::_Sign_correction(_Cur_vals[_Lane]);
                            }

                            _Update_min_max(_Cur_vals[_Lane], _Lane);
                        }
                    } else {
                        if constexpr (_Unrolled) {
                            const bool _Has_vec_tail = (_Byte_length(_First, _Last) & ~_Traits::_Vec_mask) != 0;

                            if (_Has_vec_tail) {
                                _Cur_vals[0] = _Traits::_Load(_First);

                                if constexpr (_Sign_correction) {
                                    _Cur_vals[0] = _Traits::_Sign_correction(_Cur_vals[0]);
                                }

                                _Update_min_max(_Cur_vals[0], 0);

                                _Advance_bytes(_First, _Traits::_Vec_size);
                            }
                        }

                        if constexpr (_Traits::_Tail_mask != 0) {
                            const size_t _Tail_byte_size = _Total_size_bytes & _Traits::_Tail_mask;
                            if (_Tail_byte_size != 0) {
                                const auto _Tail_mask = _Avx2_tail_mask_32(_Tail_byte_size);
                                auto _Tail_vals       = _Traits::_Load_mask(_First, _Tail_mask);

                                if constexpr (_Sign_correction) {
                                    _Tail_vals = _Traits::_Sign_correction(_Tail_vals);
                                }

                                _Tail_vals = _Traits::_Blendval(_Cur_vals[0], _Tail_vals, _Tail_mask);

                                _Update_min_max(_Tail_vals);

                                _Advance_bytes(_First, _Tail_byte_size);
                            }
                        }

                        // Reached end. Compute horizontal min and/or max.

                        if constexpr ((_Mode & _Mode_min) != 0) {
                            if constexpr (_Unrolled) {
                                for (size_t _Lane = 1; _Lane < _Lanes; ++_Lane) {
                                    _Cur_vals_min[0] = _Min_wrap(_Cur_vals_min[0], _Cur_vals_min[_Lane]);
                                }
                            }
                            // Vector populated by the smallest element
                            const auto _H_min = _H_min_wrap<_Traits, _Use_signed_type>(_Cur_vals_min[0]);
                            _Cur_min_val      = _Traits::_Get_any(_H_min); // Get any element of it
                        }

                        if constexpr ((_Mode & _Mode_max) != 0) {
                            if constexpr (_Unrolled) {
                                for (size_t _Lane = 1; _Lane < _Lanes; ++_Lane) {
                                    _Cur_vals_max[0] = _Max_wrap(_Cur_vals_max[0], _Cur_vals_max[_Lane]);
                                }
                            }

                            // Vector populated by the largest element
                            const auto _H_max = _H_max_wrap<_Traits, _Use_signed_type>(_Cur_vals_max[0]);
                            _Cur_max_val      = _Traits::_Get_any(_H_max); // Get any element of it
                        }

                        if constexpr (_Sign_correction) {
                            constexpr _Ty _Correction = _Ty{1} << (sizeof(_Ty) * 8 - 1);

                            if constexpr ((_Mode & _Mode_min) != 0) {
                                _Cur_min_val += _Correction;
                            }

                            if constexpr ((_Mode & _Mode_max) != 0) {
                                _Cur_max_val += _Correction;
                            }
                        }

                        break;
                    }
                }

                _Traits::_Exit_vectorized(); // TRANSITION, DevCom-10331414
            } else {
                _Cur_min_val = *reinterpret_cast<const _Ty*>(_First);
                _Cur_max_val = *reinterpret_cast<const _Ty*>(_First);

                _Advance_bytes(_First, sizeof(_Ty));
            }

            constexpr bool _Skip_scalar_tail = (_Traits::_Tail_mask & sizeof(_Ty)) == sizeof(_Ty);

            if constexpr (!_Skip_scalar_tail) {
// Avoid auto-vectorization of the scalar tail, as this is not beneficial for performance.
#pragma loop(no_vector)
                for (auto _Ptr = static_cast<const _Ty*>(_First); _Ptr != _Last; ++_Ptr) {
                    if constexpr ((_Mode & _Mode_min) != 0) {
                        if (*_Ptr < _Cur_min_val) {
                            _Cur_min_val = *_Ptr;
                        }
                    }

                    if constexpr ((_Mode & _Mode_max) != 0) {
                        if (_Cur_max_val < *_Ptr) {
                            _Cur_max_val = *_Ptr;
                        }
                    }

                    // _Mode_both could have been handled separately with 'else'.
                    // We have _Cur_min_val / _Cur_max_val initialized by processing at least one element,
                    // so the 'else' would be correct here.
                    // But still separate 'if' statements promote branchless codegen.
                }
            }

            if constexpr (_Mode == _Mode_min) {
                return _Cur_min_val;
            } else if constexpr (_Mode == _Mode_max) {
                return _Cur_max_val;
            } else {
                using _Rx =
                    std::conditional_t<_Is_signed, typename _Traits::_Minmax_i_t, typename _Traits::_Minmax_u_t>;
                return _Rx{_Cur_min_val, _Cur_max_val};
            }
        }

#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
        // TRANSITION, DevCom-10767462
        template <_Min_max_mode _Mode, class _Traits, bool _Is_signed>
        auto _Minmax_impl_wrap(const void* const _First, const void* const _Last) noexcept {
            auto _Rx = _Minmax_impl<_Mode, _Traits, _Is_signed>(_First, _Last);
            _mm256_zeroupper();
            return _Rx;
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        template <_Min_max_mode _Mode, class _Traits, bool _Is_signed>
        auto __stdcall _Minmax_disp(const void* const _First, const void* const _Last) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            if (_Byte_length(_First, _Last) >= 32) {
                return _Minmax_impl<_Mode, typename _Traits::_Neon, _Is_signed, true>(_First, _Last);
            }

            if (_Byte_length(_First, _Last) >= 16) {
                return _Minmax_impl<_Mode, typename _Traits::_Neon, _Is_signed, false>(_First, _Last);
            }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            if (_Byte_length(_First, _Last) >= 32 && _Use_avx2()) {
                if constexpr (std::is_floating_point_v<typename _Traits::_Avx::_Signed_t>) {
                    return _Minmax_impl_wrap<_Mode, typename _Traits::_Avx, _Is_signed>(_First, _Last);
                } else {
                    return _Minmax_impl<_Mode, typename _Traits::_Avx, _Is_signed>(_First, _Last);
                }
            }

            if (_Byte_length(_First, _Last) >= 16 && _Use_sse42()) {
                return _Minmax_impl<_Mode, typename _Traits::_Sse, _Is_signed>(_First, _Last);
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
            return _Minmax_impl<_Mode, typename _Traits::_Scalar, _Is_signed>(_First, _Last);
        }

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        template <class _Traits, class _Ty>
        const void* _Is_sorted_until_impl(const void* _First, const void* const _Last, const bool _Greater) noexcept {
            const ptrdiff_t _Left_off  = 0 - static_cast<ptrdiff_t>(_Greater);
            const ptrdiff_t _Right_off = static_cast<ptrdiff_t>(_Greater) - 1;

            if constexpr (_Traits::_Vectorized) {
                const size_t _Total_size_bytes = _Byte_length(_First, _Last);

                const auto _Cmp_gt_wrap = [](const auto _Right, const auto _Left) noexcept {
                    constexpr bool _Unsigned = static_cast<_Ty>(-1) > _Ty{0};

                    if constexpr (_Unsigned && _Traits::_Has_unsigned_cmp) {
                        return _Traits::_Cmp_gt_u(_Right, _Left);
                    } else {
                        return _Traits::_Cmp_gt(_Right, _Left);
                    }
                };

                if (_Total_size_bytes >= 32) {
                    constexpr size_t _Bytes_per_iter = 2 * _Traits::_Vec_size;
                    const size_t _Vec_byte_size      = _Total_size_bytes & ~(_Bytes_per_iter - 1);
                    const void* _Stop_at             = _First;
                    _Advance_bytes(_Stop_at, _Vec_byte_size);

                    do {
                        const void* const _Next = static_cast<const uint8_t*>(_First) + _Traits::_Vec_size;

                        const auto _Left_lo  = _Traits::_Load(static_cast<const _Ty*>(_First) + _Left_off);
                        const auto _Right_lo = _Traits::_Load(static_cast<const _Ty*>(_First) + _Right_off);
                        const auto _Left_hi  = _Traits::_Load(static_cast<const _Ty*>(_Next) + _Left_off);
                        const auto _Right_hi = _Traits::_Load(static_cast<const _Ty*>(_Next) + _Right_off);

                        const auto _Is_less_lo = _Cmp_gt_wrap(_Right_lo, _Left_lo);
                        const auto _Is_less_hi = _Cmp_gt_wrap(_Right_hi, _Left_hi);
                        const auto _Any_match  = _Traits::_Match_mask(_Is_less_lo, _Is_less_hi);

                        if (_Any_match != 0) {
                            const auto _Mask_lo = _Traits::_Mask(_Is_less_lo);
                            if (_Mask_lo != 0) {
                                const unsigned long _H_pos = _Traits::_Get_first_h_pos(_Mask_lo);
                                _Advance_bytes(_First, _H_pos);
                                return _First;
                            }

                            const auto _Mask_hi        = _Traits::_Mask(_Is_less_hi);
                            const unsigned long _H_pos = _Traits::_Get_first_h_pos(_Mask_hi) + _Traits::_Vec_size;
                            _Advance_bytes(_First, _H_pos);
                            return _First;
                        }

                        _Advance_bytes(_First, 2 * _Traits::_Vec_size);
                    } while (_First != _Stop_at);
                }

                const size_t _Has_vec_tail = (_Byte_length(_First, _Last) & ~_Traits::_Vec_mask) != 0;
                if (_Has_vec_tail) {
                    const auto _Left  = _Traits::_Load(static_cast<const _Ty*>(_First) + _Left_off);
                    const auto _Right = _Traits::_Load(static_cast<const _Ty*>(_First) + _Right_off);

                    const auto _Is_less = _Cmp_gt_wrap(_Right, _Left);
                    const auto _Mask    = _Traits::_Mask(_Traits::_Mask_cast(_Is_less));

                    if (_Mask != 0) {
                        const unsigned long _H_pos = _Traits::_Get_first_h_pos(_Mask);
                        _Advance_bytes(_First, _H_pos);
                        return _First;
                    }

                    _Advance_bytes(_First, _Traits::_Vec_size);
                }
            }

            for (const _Ty* _Ptr = static_cast<const _Ty*>(_First); _Ptr != _Last; ++_Ptr) {
                if (_Ptr[_Left_off] < _Ptr[_Right_off]) {
                    return _Ptr;
                }
            }

            return _Last;
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        template <class _Traits, class _Ty>
        const void* _Is_sorted_until_impl(const void* _First, const void* const _Last, const bool _Greater) noexcept {
            const ptrdiff_t _Left_off  = 0 - static_cast<ptrdiff_t>(_Greater);
            const ptrdiff_t _Right_off = static_cast<ptrdiff_t>(_Greater) - 1;

            if constexpr (_Traits::_Vectorized) {
                [[maybe_unused]] typename _Traits::_Guard _Guard; // TRANSITION, DevCom-10331414

                constexpr bool _Sign_cor = static_cast<_Ty>(-1) > _Ty{0};

                const size_t _Total_size_bytes = _Byte_length(_First, _Last);
                const size_t _Vec_byte_size    = _Total_size_bytes & ~_Traits::_Vec_mask;

                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Vec_byte_size);

                do {
                    auto _Left  = _Traits::_Load(static_cast<const _Ty*>(_First) + _Left_off);
                    auto _Right = _Traits::_Load(static_cast<const _Ty*>(_First) + _Right_off);

                    if constexpr (_Sign_cor) {
                        _Left  = _Traits::_Sign_correction(_Left);
                        _Right = _Traits::_Sign_correction(_Right);
                    }

                    const auto _Is_less = _Traits::_Cmp_gt(_Right, _Left);
                    const auto _Mask    = _Traits::_Mask(_Traits::_Mask_cast(_Is_less));

                    if (_Mask != 0) {
                        const unsigned long _H_pos = _Traits::_Get_first_h_pos(_Mask);
                        _Advance_bytes(_First, _H_pos);
                        return _First;
                    }

                    _Advance_bytes(_First, _Traits::_Vec_size);
                } while (_First != _Stop_at);

                if constexpr (_Traits::_Tail_mask != 0) {
                    const size_t _Tail_byte_size = _Total_size_bytes & _Traits::_Tail_mask;
                    if (_Tail_byte_size != 0) {
                        const auto _Tail_mask = _Avx2_tail_mask_32(_Tail_byte_size);

                        auto _Left  = _Traits::_Load_mask(static_cast<const _Ty*>(_First) + _Left_off, _Tail_mask);
                        auto _Right = _Traits::_Load_mask(static_cast<const _Ty*>(_First) + _Right_off, _Tail_mask);

                        if constexpr (_Sign_cor) {
                            _Left  = _Traits::_Sign_correction(_Left);
                            _Right = _Traits::_Sign_correction(_Right);
                        }

                        const auto _Is_less = _Traits::_Cmp_gt(_Right, _Left);
                        const auto _Mask = _Traits::_Mask(_mm256_and_si256(_Traits::_Mask_cast(_Is_less), _Tail_mask));

                        if (_Mask != 0) {
                            const unsigned long _H_pos = _Traits::_Get_first_h_pos(_Mask);
                            _Advance_bytes(_First, _H_pos);
                            return _First;
                        }

                        _Advance_bytes(_First, _Tail_byte_size);
                    }
                }
            }

            if constexpr ((_Traits::_Tail_mask & sizeof(_Ty)) != sizeof(_Ty)) {
                for (const _Ty* _Ptr = static_cast<const _Ty*>(_First); _Ptr != _Last; ++_Ptr) {
                    if (_Ptr[_Left_off] < _Ptr[_Right_off]) {
                        return _Ptr;
                    }
                }
            }

            return _Last;
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        template <class _Traits, class _Ty>
        const void* __stdcall _Is_sorted_until_disp(
            const void* _First, const void* const _Last, const bool _Greater) noexcept {
            if (_First == _Last) {
                return _First;
            }

            _Advance_bytes(_First, sizeof(_Ty));

#if defined(_M_ARM64) || defined(_M_ARM64EC)
            if (_Byte_length(_First, _Last) >= 16) {
                return _Is_sorted_until_impl<typename _Traits::_Neon, _Ty>(_First, _Last, _Greater);
            }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            if (_Byte_length(_First, _Last) >= 32 && _Use_avx2()) {
                return _Is_sorted_until_impl<typename _Traits::_Avx, _Ty>(_First, _Last, _Greater);
            }

            if (_Byte_length(_First, _Last) >= 16 && _Use_sse42()) {
                return _Is_sorted_until_impl<typename _Traits::_Sse, _Ty>(_First, _Last, _Greater);
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
            return _Is_sorted_until_impl<typename _Traits::_Scalar, _Ty>(_First, _Last, _Greater);
        }
    } // namespace _Sorting
} // unnamed namespace

extern "C" {

const void* __stdcall __std_min_element_1i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_1, true>(_First, _Last);
}

const void* __stdcall __std_min_element_1u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_1, false>(_First, _Last);
}

const void* __stdcall __std_min_element_2i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_2, true>(_First, _Last);
}

const void* __stdcall __std_min_element_2u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_2, false>(_First, _Last);
}

const void* __stdcall __std_min_element_4i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_4, true>(_First, _Last);
}

const void* __stdcall __std_min_element_4u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_4, false>(_First, _Last);
}

#ifndef _M_ARM64
const void* __stdcall __std_min_element_8i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_8, true>(_First, _Last);
}

const void* __stdcall __std_min_element_8u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_8, false>(_First, _Last);
}
#endif // ^^^ !defined(_M_ARM64) ^^^

const void* __stdcall __std_min_element_f_(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_f, true>(_First, _Last);
}

const void* __stdcall __std_min_element_d_(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_min, _Sorting::_Traits_d, true>(_First, _Last);
}

#ifndef _M_ARM64
// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_min_element_1(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_min_element_1i(_First, _Last);
    } else {
        return __std_min_element_1u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_min_element_2(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_min_element_2i(_First, _Last);
    } else {
        return __std_min_element_2u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_min_element_4(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_min_element_4i(_First, _Last);
    } else {
        return __std_min_element_4u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_min_element_8(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_min_element_8i(_First, _Last);
    } else {
        return __std_min_element_8u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_min_element_f(const void* const _First, const void* const _Last, bool) noexcept {
    return __std_min_element_f_(_First, _Last);
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_min_element_d(const void* const _First, const void* const _Last, bool) noexcept {
    return __std_min_element_d_(_First, _Last);
}
#endif // ^^^ !defined(_M_ARM64) ^^^

const void* __stdcall __std_max_element_1i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_1, true>(_First, _Last);
}

const void* __stdcall __std_max_element_1u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_1, false>(_First, _Last);
}

const void* __stdcall __std_max_element_2i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_2, true>(_First, _Last);
}

const void* __stdcall __std_max_element_2u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_2, false>(_First, _Last);
}

const void* __stdcall __std_max_element_4i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_4, true>(_First, _Last);
}

const void* __stdcall __std_max_element_4u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_4, false>(_First, _Last);
}

#ifndef _M_ARM64
const void* __stdcall __std_max_element_8i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_8, true>(_First, _Last);
}

const void* __stdcall __std_max_element_8u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_8, false>(_First, _Last);
}
#endif // ^^^ !defined(_M_ARM64) ^^^

const void* __stdcall __std_max_element_f_(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_f, true>(_First, _Last);
}

const void* __stdcall __std_max_element_d_(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_max, _Sorting::_Traits_d, true>(_First, _Last);
}

#ifndef _M_ARM64
// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_max_element_1(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_max_element_1i(_First, _Last);
    } else {
        return __std_max_element_1u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_max_element_2(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_max_element_2i(_First, _Last);
    } else {
        return __std_max_element_2u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_max_element_4(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_max_element_4i(_First, _Last);
    } else {
        return __std_max_element_4u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_max_element_8(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_max_element_8i(_First, _Last);
    } else {
        return __std_max_element_8u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_max_element_f(const void* const _First, const void* const _Last, bool) noexcept {
    return __std_max_element_f_(_First, _Last);
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
const void* __stdcall __std_max_element_d(const void* const _First, const void* const _Last, bool) noexcept {
    return __std_max_element_d_(_First, _Last);
}
#endif // ^^^ !defined(_M_ARM64) ^^^

_Min_max_element_t __stdcall __std_minmax_element_1i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_1, true>(_First, _Last);
}

_Min_max_element_t __stdcall __std_minmax_element_1u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_1, false>(_First, _Last);
}

_Min_max_element_t __stdcall __std_minmax_element_2i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_2, true>(_First, _Last);
}

_Min_max_element_t __stdcall __std_minmax_element_2u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_2, false>(_First, _Last);
}

_Min_max_element_t __stdcall __std_minmax_element_4i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_4, true>(_First, _Last);
}

_Min_max_element_t __stdcall __std_minmax_element_4u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_4, false>(_First, _Last);
}

#ifndef _M_ARM64
_Min_max_element_t __stdcall __std_minmax_element_8i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_8, true>(_First, _Last);
}

_Min_max_element_t __stdcall __std_minmax_element_8u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_8, false>(_First, _Last);
}
#endif // ^^^ !defined(_M_ARM64) ^^^

_Min_max_element_t __stdcall __std_minmax_element_f_(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_f, true>(_First, _Last);
}

_Min_max_element_t __stdcall __std_minmax_element_d_(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_element_disp<_Sorting::_Mode_both, _Sorting::_Traits_d, true>(_First, _Last);
}

#ifndef _M_ARM64
// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
_Min_max_element_t __stdcall __std_minmax_element_1(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_minmax_element_1i(_First, _Last);
    } else {
        return __std_minmax_element_1u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
_Min_max_element_t __stdcall __std_minmax_element_2(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_minmax_element_2i(_First, _Last);
    } else {
        return __std_minmax_element_2u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
_Min_max_element_t __stdcall __std_minmax_element_4(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_minmax_element_4i(_First, _Last);
    } else {
        return __std_minmax_element_4u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
_Min_max_element_t __stdcall __std_minmax_element_8(
    const void* const _First, const void* const _Last, const bool _Signed) noexcept {
    if (_Signed) {
        return __std_minmax_element_8i(_First, _Last);
    } else {
        return __std_minmax_element_8u(_First, _Last);
    }
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
_Min_max_element_t __stdcall __std_minmax_element_f(const void* const _First, const void* const _Last, bool) noexcept {
    return __std_minmax_element_f_(_First, _Last);
}

// TRANSITION, ABI: preserved for binary compatibility (x64/x86/ARM64EC)
_Min_max_element_t __stdcall __std_minmax_element_d(const void* const _First, const void* const _Last, bool) noexcept {
    return __std_minmax_element_d_(_First, _Last);
}
#endif // ^^^ !defined(_M_ARM64) ^^^

__declspec(noalias) int8_t __stdcall __std_min_1i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_1, true>(_First, _Last);
}

__declspec(noalias) uint8_t __stdcall __std_min_1u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_1, false>(_First, _Last);
}

__declspec(noalias) int16_t __stdcall __std_min_2i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_2, true>(_First, _Last);
}

__declspec(noalias) uint16_t __stdcall __std_min_2u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_2, false>(_First, _Last);
}

__declspec(noalias) int32_t __stdcall __std_min_4i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_4, true>(_First, _Last);
}

__declspec(noalias) uint32_t __stdcall __std_min_4u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_4, false>(_First, _Last);
}

__declspec(noalias) int64_t __stdcall __std_min_8i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_8, true>(_First, _Last);
}

__declspec(noalias) uint64_t __stdcall __std_min_8u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_8, false>(_First, _Last);
}

__declspec(noalias) float __stdcall __std_min_f(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_f, true>(_First, _Last);
}

__declspec(noalias) double __stdcall __std_min_d(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_min, _Sorting::_Traits_d, true>(_First, _Last);
}

__declspec(noalias) int8_t __stdcall __std_max_1i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_1, true>(_First, _Last);
}

__declspec(noalias) uint8_t __stdcall __std_max_1u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_1, false>(_First, _Last);
}

__declspec(noalias) int16_t __stdcall __std_max_2i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_2, true>(_First, _Last);
}

__declspec(noalias) uint16_t __stdcall __std_max_2u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_2, false>(_First, _Last);
}

__declspec(noalias) int32_t __stdcall __std_max_4i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_4, true>(_First, _Last);
}

__declspec(noalias) uint32_t __stdcall __std_max_4u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_4, false>(_First, _Last);
}

__declspec(noalias) int64_t __stdcall __std_max_8i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_8, true>(_First, _Last);
}

__declspec(noalias) uint64_t __stdcall __std_max_8u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_8, false>(_First, _Last);
}

__declspec(noalias) float __stdcall __std_max_f(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_f, true>(_First, _Last);
}

__declspec(noalias) double __stdcall __std_max_d(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_max, _Sorting::_Traits_d, true>(_First, _Last);
}

__declspec(noalias) _Min_max_1i __stdcall __std_minmax_1i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_1, true>(_First, _Last);
}

__declspec(noalias) _Min_max_1u __stdcall __std_minmax_1u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_1, false>(_First, _Last);
}

__declspec(noalias) _Min_max_2i __stdcall __std_minmax_2i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_2, true>(_First, _Last);
}

__declspec(noalias) _Min_max_2u __stdcall __std_minmax_2u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_2, false>(_First, _Last);
}

__declspec(noalias) _Min_max_4i __stdcall __std_minmax_4i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_4, true>(_First, _Last);
}

__declspec(noalias) _Min_max_4u __stdcall __std_minmax_4u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_4, false>(_First, _Last);
}

__declspec(noalias) _Min_max_8i __stdcall __std_minmax_8i(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_8, true>(_First, _Last);
}

__declspec(noalias) _Min_max_8u __stdcall __std_minmax_8u(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_8, false>(_First, _Last);
}

__declspec(noalias) _Min_max_f __stdcall __std_minmax_f(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_f, true>(_First, _Last);
}

__declspec(noalias) _Min_max_d __stdcall __std_minmax_d(const void* const _First, const void* const _Last) noexcept {
    return _Sorting::_Minmax_disp<_Sorting::_Mode_both, _Sorting::_Traits_d, true>(_First, _Last);
}

const void* __stdcall __std_is_sorted_until_1i(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_1, int8_t>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_1u(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_1, uint8_t>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_2i(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_2, int16_t>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_2u(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_2, uint16_t>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_4i(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_4, int32_t>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_4u(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_4, uint32_t>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_8i(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_8, int64_t>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_8u(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_8, uint64_t>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_f(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_f, float>(_First, _Last, _Greater);
}

const void* __stdcall __std_is_sorted_until_d(
    const void* const _First, const void* const _Last, const bool _Greater) noexcept {
    return _Sorting::_Is_sorted_until_disp<_Sorting::_Traits_d, double>(_First, _Last, _Greater);
}

} // extern "C"

namespace {
    namespace _Finding {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Find_traits_1 {
            static uint8x16_t _Load_q(const void* const _Ptr) noexcept {
                return vld1q_u8(static_cast<const uint8_t*>(_Ptr));
            }

            static uint8x8_t _Load(const void* const _Ptr) noexcept {
                return vld1_u8(static_cast<const uint8_t*>(_Ptr));
            }

            static void _Store_q(void* const _Ptr, const uint8x16_t _Val) noexcept {
                vst1q_u8(static_cast<uint8_t*>(_Ptr), _Val);
            }

            static void _Store(void* const _Ptr, const uint8x8_t _Val) noexcept {
                vst1_u8(static_cast<uint8_t*>(_Ptr), _Val);
            }

            static uint8x16_t _Set_neon_q(const uint8_t _Val) noexcept {
                return vdupq_n_u8(_Val);
            }

            static uint8x8_t _Set_neon(const uint8_t _Val) noexcept {
                return vdup_n_u8(_Val);
            }

            static uint8x16_t _Cmp_neon_q(const uint8x16_t _Lhs, const uint8x16_t _Rhs) noexcept {
                return vceqq_u8(_Lhs, _Rhs);
            }

            static uint8x8_t _Cmp_neon(const uint8x8_t _Lhs, const uint8x8_t _Rhs) noexcept {
                return vceq_u8(_Lhs, _Rhs);
            }

            // Compresses a 128-bit Mask of 16 8-bit values into a 64-bit Mask of 16 4-bit values.
            static uint64_t _Mask_q(const uint8x16_t _Val) noexcept {
                const uint8x8_t _Res = vshrn_n_u16(vreinterpretq_u16_u8(_Val), 4);
                return vget_lane_u64(vreinterpret_u64_u8(_Res), 0);
            }

            static uint64_t _Mask(const uint8x8_t _Val) noexcept {
                return vget_lane_u64(vreinterpret_u64_u8(_Val), 0);
            }

            static uint64_t _Match_mask_eq(const uint8x16_t _Cmp_lo, const uint8x16_t _Cmp_hi) noexcept {
                const auto _Cmp = vreinterpretq_u64_u8(vorrq_u8(_Cmp_lo, _Cmp_hi));
                return vgetq_lane_u64(vpaddq_u64(_Cmp, _Cmp), 0);
            }

            static uint64_t _Match_mask_ne(const uint8x16_t _Cmp_lo, const uint8x16_t _Cmp_hi) noexcept {
                const auto _Cmp  = vminq_u8(_Cmp_lo, _Cmp_hi);
                const auto _Comb = vreinterpretq_u64_u8(vpminq_u8(_Cmp, _Cmp));
                return vgetq_lane_u64(_Comb, 0) ^ 0xFFFF'FFFF'FFFF'FFFF;
            }

            static uint8x16_t _Blend_q(const uint8x16_t _Px1, const uint8x16_t _Px2, const uint8x16_t _Msk) noexcept {
                return vbslq_u8(_Msk, _Px2, _Px1);
            }

            static uint8x8_t _Blend(const uint8x8_t _Px1, const uint8x8_t _Px2, const uint8x8_t _Msk) noexcept {
                return vbsl_u8(_Msk, _Px2, _Px1);
            }

            static uint64_t _Nibble_mask(const uint8x16_t _Val) noexcept {
                return _Mask_q(_Val);
            }
        };

        struct _Find_traits_2 {
            static uint16x8_t _Load_q(const void* const _Ptr) noexcept {
                return vld1q_u16(static_cast<const uint16_t*>(_Ptr));
            }

            static uint16x4_t _Load(const void* const _Ptr) noexcept {
                return vld1_u16(static_cast<const uint16_t*>(_Ptr));
            }

            static void _Store_q(void* const _Ptr, const uint16x8_t _Val) noexcept {
                vst1q_u16(static_cast<uint16_t*>(_Ptr), _Val);
            }

            static void _Store(void* const _Ptr, const uint16x4_t _Val) noexcept {
                vst1_u16(static_cast<uint16_t*>(_Ptr), _Val);
            }

            static uint16x8_t _Set_neon_q(const uint16_t _Val) noexcept {
                return vdupq_n_u16(_Val);
            }

            static uint16x4_t _Set_neon(const uint16_t _Val) noexcept {
                return vdup_n_u16(_Val);
            }

            static uint16x8_t _Cmp_neon_q(const uint16x8_t _Lhs, const uint16x8_t _Rhs) noexcept {
                return vceqq_u16(_Lhs, _Rhs);
            }

            static uint16x4_t _Cmp_neon(const uint16x4_t _Lhs, const uint16x4_t _Rhs) noexcept {
                return vceq_u16(_Lhs, _Rhs);
            }

            // Compresses a 128-bit Mask of 8 16-bit values into a 64-bit Mask of 8 8-bit values.
            static uint64_t _Mask_q(const uint16x8_t _Val) noexcept {
                const uint16x4_t _Res = vshrn_n_u32(vreinterpretq_u32_u16(_Val), 8);
                return vget_lane_u64(vreinterpret_u64_u16(_Res), 0);
            }

            static uint64_t _Mask(const uint16x4_t _Val) noexcept {
                return vget_lane_u64(vreinterpret_u64_u16(_Val), 0);
            }

            static uint64_t _Match_mask_eq(const uint16x8_t _Cmp_lo, const uint16x8_t _Cmp_hi) noexcept {
                const uint8x8_t _Cmp = vaddhn_u16(_Cmp_lo, _Cmp_hi);
                return vget_lane_u64(vreinterpret_u64_u8(_Cmp), 0);
            }

            static uint64_t _Match_mask_ne(const uint16x8_t _Cmp_lo, const uint16x8_t _Cmp_hi) noexcept {
                const auto _Cmp  = vminq_u16(_Cmp_lo, _Cmp_hi);
                const auto _Comb = vreinterpretq_u64_u16(vpminq_u16(_Cmp, _Cmp));
                return vgetq_lane_u64(_Comb, 0) ^ 0xFFFF'FFFF'FFFF'FFFF;
            }

            static uint16x8_t _Blend_q(const uint16x8_t _Px1, const uint16x8_t _Px2, const uint16x8_t _Msk) noexcept {
                return vbslq_u16(_Msk, _Px2, _Px1);
            }

            static uint16x4_t _Blend(const uint16x4_t _Px1, const uint16x4_t _Px2, const uint16x4_t _Msk) noexcept {
                return vbsl_u16(_Msk, _Px2, _Px1);
            }

            static uint64_t _Nibble_mask(const uint16x8_t _Val) noexcept {
                return _Find_traits_1::_Nibble_mask(vreinterpretq_u8_u16(_Val));
            }
        };

        struct _Find_traits_4 {
            static uint32x4_t _Load_q(const void* const _Ptr) noexcept {
                return vld1q_u32(static_cast<const uint32_t*>(_Ptr));
            }

            static uint32x2_t _Load(const void* const _Ptr) noexcept {
                return vld1_u32(static_cast<const uint32_t*>(_Ptr));
            }

            static void _Store_q(void* const _Ptr, const uint32x4_t _Val) noexcept {
                vst1q_u32(static_cast<uint32_t*>(_Ptr), _Val);
            }

            static void _Store(void* const _Ptr, const uint32x2_t _Val) noexcept {
                vst1_u32(static_cast<uint32_t*>(_Ptr), _Val);
            }

            static uint32x4_t _Set_neon_q(const uint32_t _Val) noexcept {
                return vdupq_n_u32(_Val);
            }

            static uint32x2_t _Set_neon(const uint32_t _Val) noexcept {
                return vdup_n_u32(_Val);
            }

            static uint32x4_t _Cmp_neon_q(const uint32x4_t _Lhs, const uint32x4_t _Rhs) noexcept {
                return vceqq_u32(_Lhs, _Rhs);
            }

            static uint32x2_t _Cmp_neon(const uint32x2_t _Lhs, const uint32x2_t _Rhs) noexcept {
                return vceq_u32(_Lhs, _Rhs);
            }

            // Compresses a 128-bit Mask of 4 32-bit values into a 64-bit Mask of 4 16-bit values.
            static uint64_t _Mask_q(const uint32x4_t _Val) noexcept {
                const uint32x2_t _Res = vshrn_n_u64(vreinterpretq_u64_u32(_Val), 16);
                return vget_lane_u64(vreinterpret_u64_u32(_Res), 0);
            }

            static uint64_t _Mask(const uint32x2_t _Val) noexcept {
                return vget_lane_u64(vreinterpret_u64_u32(_Val), 0);
            }

            static uint64_t _Match_mask_eq(const uint32x4_t _Cmp_lo, const uint32x4_t _Cmp_hi) noexcept {
                const uint8x8_t _Cmp = vaddhn_u16(vreinterpretq_u16_u32(_Cmp_lo), vreinterpretq_u16_u32(_Cmp_hi));
                return vget_lane_u64(vreinterpret_u64_u8(_Cmp), 0);
            }

            static uint64_t _Match_mask_ne(const uint32x4_t _Cmp_lo, const uint32x4_t _Cmp_hi) noexcept {
                const auto _Cmp  = vminq_u32(_Cmp_lo, _Cmp_hi);
                const auto _Comb = vreinterpretq_u64_u32(vpminq_u32(_Cmp, _Cmp));
                return vgetq_lane_u64(_Comb, 0) ^ 0xFFFF'FFFF'FFFF'FFFF;
            }

            static uint32x4_t _Blend_q(const uint32x4_t _Px1, const uint32x4_t _Px2, const uint32x4_t _Msk) noexcept {
                return vbslq_u32(_Msk, _Px2, _Px1);
            }

            static uint32x2_t _Blend(const uint32x2_t _Px1, const uint32x2_t _Px2, const uint32x2_t _Msk) noexcept {
                return vbsl_u32(_Msk, _Px2, _Px1);
            }

            static uint64_t _Nibble_mask(const uint32x4_t _Val) noexcept {
                return _Find_traits_1::_Nibble_mask(vreinterpretq_u8_u32(_Val));
            }
        };

        struct _Find_traits_8 {
            static uint64x2_t _Load_q(const void* const _Ptr) noexcept {
                return vld1q_u64(static_cast<const uint64_t*>(_Ptr));
            }

            static void _Store_q(void* const _Ptr, const uint64x2_t _Val) noexcept {
                vst1q_u64(static_cast<uint64_t*>(_Ptr), _Val);
            }

            static uint64x2_t _Set_neon_q(const uint64_t _Val) noexcept {
                return vdupq_n_u64(_Val);
            }

            static uint64x2_t _Cmp_neon_q(const uint64x2_t _Lhs, const uint64x2_t _Rhs) noexcept {
                return vceqq_u64(_Lhs, _Rhs);
            }

            // Compresses a 128-bit Mask of 2 64-bit values into a 64-bit Mask of 2 32-bit values.
            static uint64_t _Mask_q(const uint64x2_t _Val) noexcept {
                const uint32x2_t _Res = vmovn_u64(_Val);
                return vget_lane_u64(vreinterpret_u64_u32(_Res), 0);
            }

            static uint64_t _Match_mask_eq(const uint64x2_t _Cmp_lo, const uint64x2_t _Cmp_hi) noexcept {
                const uint8x8_t _Cmp = vaddhn_u16(vreinterpretq_u16_u64(_Cmp_lo), vreinterpretq_u16_u64(_Cmp_hi));
                return vget_lane_u64(vreinterpret_u64_u8(_Cmp), 0);
            }

            static uint64_t _Match_mask_ne(const uint64x2_t _Cmp_lo, const uint64x2_t _Cmp_hi) noexcept {
                return _Mask_q(vandq_u64(_Cmp_lo, _Cmp_hi)) ^ 0xFFFF'FFFF'FFFF'FFFF;
            }

            static uint64x2_t _Blend_q(const uint64x2_t _Px1, const uint64x2_t _Px2, const uint64x2_t _Msk) noexcept {
                return vbslq_u64(_Msk, _Px2, _Px1);
            }

            static uint64_t _Nibble_mask(const uint64x2_t _Val) noexcept {
                return _Find_traits_1::_Nibble_mask(vreinterpretq_u8_u64(_Val));
            }
        };

        unsigned long _Get_first_h_pos_q(const uint64_t _Mask) noexcept {
            return _CountTrailingZeros64(_Mask) >> 2;
        }

        unsigned long _Get_first_h_pos_d(const uint64_t _Mask) noexcept {
            return _CountTrailingZeros64(_Mask) >> 3;
        }

        unsigned long _Get_last_h_pos_q(const uint64_t _Mask) noexcept {
            return 15 - (_CountLeadingZeros64(_Mask) >> 2);
        }

        unsigned long _Get_last_h_pos_d(const uint64_t _Mask) noexcept {
            return 7 - (_CountLeadingZeros64(_Mask) >> 3);
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Find_traits_1 {
            static __m256i _Set_avx(const uint8_t _Val) noexcept {
                return _mm256_set1_epi8(_Val);
            }

            static __m128i _Set_sse(const uint8_t _Val) noexcept {
                return _mm_shuffle_epi8(_mm_cvtsi32_si128(_Val), _mm_setzero_si128());
            }

            static __m256i _Cmp_avx(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_cmpeq_epi8(_Lhs, _Rhs);
            }

            static __m128i _Cmp_sse(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_cmpeq_epi8(_Lhs, _Rhs);
            }
        };

        struct _Find_traits_2 {
            static __m256i _Set_avx(const uint16_t _Val) noexcept {
                return _mm256_set1_epi16(_Val);
            }

            static __m128i _Set_sse(const uint16_t _Val) noexcept {
                return _mm_set1_epi16(_Val);
            }

            static __m256i _Cmp_avx(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_cmpeq_epi16(_Lhs, _Rhs);
            }

            static __m128i _Cmp_sse(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_cmpeq_epi16(_Lhs, _Rhs);
            }
        };

        struct _Find_traits_4 {
            static __m256i _Set_avx(const uint32_t _Val) noexcept {
                return _mm256_set1_epi32(_Val);
            }

            static __m128i _Set_sse(const uint32_t _Val) noexcept {
                return _mm_set1_epi32(_Val);
            }

            static __m256i _Cmp_avx(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_cmpeq_epi32(_Lhs, _Rhs);
            }

            static __m128i _Cmp_sse(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_cmpeq_epi32(_Lhs, _Rhs);
            }
        };

        struct _Find_traits_8 {
            static __m256i _Set_avx(const uint64_t _Val) noexcept {
                return _mm256_set1_epi64x(_Val);
            }

            static __m128i _Set_sse(const uint64_t _Val) noexcept {
                return _mm_set1_epi64x(_Val);
            }

            static __m256i _Cmp_avx(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_cmpeq_epi64(_Lhs, _Rhs);
            }

            static __m128i _Cmp_sse(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_cmpeq_epi64(_Lhs, _Rhs);
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

#ifndef _M_ARM64
        // TRANSITION, ABI: used only in functions preserved for binary compatibility
        template <class _Ty>
        const void* __stdcall _Find_unsized_impl(const void* const _First, const _Ty _Val) noexcept {
            auto _Ptr = static_cast<const _Ty*>(_First);
            while (*_Ptr != _Val) {
                ++_Ptr;
            }
            return _Ptr;
        }
#endif // ^^^ !defined(_M_ARM64) ^^^

        enum class _Predicate { _Equal, _Not_equal };

        template <_Predicate _Pred, class _Ty>
        const void* _Find_scalar_tail(const void* const _First, const void* const _Last, const _Ty _Val) noexcept {
            auto _Ptr = static_cast<const _Ty*>(_First);
            if constexpr (_Pred == _Predicate::_Not_equal) {
                while (_Ptr != _Last && *_Ptr == _Val) {
                    ++_Ptr;
                }
            } else {
                while (_Ptr != _Last && *_Ptr != _Val) {
                    ++_Ptr;
                }
            }
            return _Ptr;
        }

        template <_Predicate _Pred, class _Ty>
        const void* _Find_last_scalar_tail(
            const void* const _First, const void* const _Last, const void* const _Real_last, const _Ty _Val) noexcept {
            auto _Ptr = static_cast<const _Ty*>(_Last);

            while (_Ptr != _First) {
                --_Ptr;
                if constexpr (_Pred == _Predicate::_Not_equal) {
                    if (*_Ptr != _Val) {
                        return _Ptr;
                    }
                } else {
                    if (*_Ptr == _Val) {
                        return _Ptr;
                    }
                }
            }

            return _Real_last;
        }

        // The below functions have exactly the same signature as the extern "C" functions, up to calling convention.
        // This makes sure the template specialization can be fused with the extern "C" function.
        // In optimized builds it avoids an extra call, as these functions are too large to inline.

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        template <class _Traits, _Predicate _Pred, class _Ty>
        const void* __stdcall _Find_impl(const void* _First, const void* const _Last, const _Ty _Val) noexcept {
            const size_t _Size_bytes = _Byte_length(_First, _Last);

            if (const size_t _Neon_size = _Size_bytes & ~size_t{0x1F}; _Neon_size != 0) {
                const auto _Comparand = _Traits::_Set_neon_q(_Val);
                const void* _Stop_at  = _First;
                _Advance_bytes(_Stop_at, _Neon_size);

                do {
                    const auto _Data_lo = _Traits::_Load_q(static_cast<const uint8_t*>(_First) + 0);
                    const auto _Data_hi = _Traits::_Load_q(static_cast<const uint8_t*>(_First) + 16);

                    const auto _Comparison_lo = _Traits::_Cmp_neon_q(_Data_lo, _Comparand);
                    const auto _Comparison_hi = _Traits::_Cmp_neon_q(_Data_hi, _Comparand);

                    // Use a fast check for the termination condition.
                    uint64_t _Any_match = 0;
                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Any_match = _Traits::_Match_mask_ne(_Comparison_lo, _Comparison_hi);
                    } else {
                        _Any_match = _Traits::_Match_mask_eq(_Comparison_lo, _Comparison_hi);
                    }

                    if (_Any_match != 0) {
                        auto _Mask_lo = _Traits::_Mask_q(_Comparison_lo);
                        if constexpr (_Pred == _Predicate::_Not_equal) {
                            _Mask_lo ^= 0xFFFF'FFFF'FFFF'FFFF;
                        }

                        if (_Mask_lo != 0) {
                            const auto _Offset = _Get_first_h_pos_q(_Mask_lo);
                            _Advance_bytes(_First, _Offset);
                            return _First;
                        }

                        auto _Mask_hi = _Traits::_Mask_q(_Comparison_hi);
                        if constexpr (_Pred == _Predicate::_Not_equal) {
                            _Mask_hi ^= 0xFFFF'FFFF'FFFF'FFFF;
                        }

                        const auto _Offset = _Get_first_h_pos_q(_Mask_hi) + 16;
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, 32);
                } while (_First != _Stop_at);
            }

            if ((_Size_bytes & size_t{0x10}) != 0) { // use original _Size_bytes; we've read only 32-byte chunks
                const auto _Comparand = _Traits::_Set_neon_q(_Val);
                const auto _Data      = _Traits::_Load_q(_First);

                const auto _Comparison = _Traits::_Cmp_neon_q(_Data, _Comparand);

                auto _Match = _Traits::_Mask_q(_Comparison);
                if constexpr (_Pred == _Predicate::_Not_equal) {
                    _Match ^= 0xFFFF'FFFF'FFFF'FFFF;
                }

                if (_Match != 0) {
                    const auto _Offset = _Get_first_h_pos_q(_Match);
                    _Advance_bytes(_First, _Offset);
                    return _First;
                }

                _Advance_bytes(_First, 16);
            }

            if constexpr (sizeof(_Ty) < 8) {
                if ((_Size_bytes & size_t{0x08}) != 0) { // use original _Size_bytes; we've read only 16/32-byte chunks
                    const auto _Comparand = _Traits::_Set_neon(_Val);
                    const auto _Data      = _Traits::_Load(_First);

                    const auto _Comparison = _Traits::_Cmp_neon(_Data, _Comparand);

                    auto _Match = _Traits::_Mask(_Comparison);
                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Match ^= 0xFFFF'FFFF'FFFF'FFFF;
                    }

                    if (_Match != 0) {
                        const auto _Offset = _Get_first_h_pos_d(_Match);
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, 8);
                }
            }

            return _Find_scalar_tail<_Pred>(_First, _Last, _Val);
        }

        template <class _Traits, _Predicate _Pred, class _Ty>
        const void* __stdcall _Find_last_impl(const void* const _First, const void* _Last, const _Ty _Val) noexcept {
            const void* const _Real_last = _Last;
            const size_t _Size_bytes     = _Byte_length(_First, _Last);

            if (const size_t _Neon_size = _Size_bytes & ~size_t{0x1F}; _Neon_size != 0) {
                const auto _Comparand = _Traits::_Set_neon_q(_Val);
                const void* _Stop_at  = _Last;
                _Rewind_bytes(_Stop_at, _Neon_size);

                do {
                    _Rewind_bytes(_Last, 32);
                    const auto _Data_lo = _Traits::_Load_q(static_cast<const uint8_t*>(_Last) + 0);
                    const auto _Data_hi = _Traits::_Load_q(static_cast<const uint8_t*>(_Last) + 16);

                    const auto _Comparison_lo = _Traits::_Cmp_neon_q(_Data_lo, _Comparand);
                    const auto _Comparison_hi = _Traits::_Cmp_neon_q(_Data_hi, _Comparand);

                    // Use a fast check for the termination condition.
                    uint64_t _Any_match = 0;
                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Any_match = _Traits::_Match_mask_ne(_Comparison_lo, _Comparison_hi);
                    } else {
                        _Any_match = _Traits::_Match_mask_eq(_Comparison_lo, _Comparison_hi);
                    }

                    if (_Any_match != 0) {
                        auto _Mask_hi = _Traits::_Mask_q(_Comparison_hi);
                        if constexpr (_Pred == _Predicate::_Not_equal) {
                            _Mask_hi ^= 0xFFFF'FFFF'FFFF'FFFF;
                        }

                        if (_Mask_hi != 0) {
                            const auto _Offset = _Get_last_h_pos_q(_Mask_hi) + 16;
                            _Advance_bytes(_Last, _Offset - (sizeof(_Ty) - 1));
                            return _Last;
                        }

                        auto _Mask_lo = _Traits::_Mask_q(_Comparison_lo);
                        if constexpr (_Pred == _Predicate::_Not_equal) {
                            _Mask_lo ^= 0xFFFF'FFFF'FFFF'FFFF;
                        }

                        const auto _Offset = _Get_last_h_pos_q(_Mask_lo);
                        _Advance_bytes(_Last, _Offset - (sizeof(_Ty) - 1));
                        return _Last;
                    }
                } while (_Last != _Stop_at);
            }

            if ((_Size_bytes & size_t{0x10}) != 0) { // use original _Size_bytes; we've read only 32-byte chunks
                const auto _Comparand = _Traits::_Set_neon_q(_Val);
                _Rewind_bytes(_Last, 16);
                const auto _Data = _Traits::_Load_q(_Last);

                const auto _Comparison = _Traits::_Cmp_neon_q(_Data, _Comparand);

                auto _Match = _Traits::_Mask_q(_Comparison);
                if constexpr (_Pred == _Predicate::_Not_equal) {
                    _Match ^= 0xFFFF'FFFF'FFFF'FFFF;
                }

                if (_Match != 0) {
                    const auto _Offset = _Get_last_h_pos_q(_Match);
                    _Advance_bytes(_Last, _Offset - (sizeof(_Ty) - 1));
                    return _Last;
                }
            }

            if constexpr (sizeof(_Ty) < 8) {
                if ((_Size_bytes & size_t{0x08}) != 0) { // use original _Size_bytes; we've read only 16/32-byte chunks
                    const auto _Comparand = _Traits::_Set_neon(_Val);
                    _Rewind_bytes(_Last, 8);
                    const auto _Data = _Traits::_Load(_Last);

                    const auto _Comparison = _Traits::_Cmp_neon(_Data, _Comparand);

                    auto _Match = _Traits::_Mask(_Comparison);
                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Match ^= 0xFFFF'FFFF'FFFF'FFFF;
                    }

                    if (_Match != 0) {
                        const auto _Offset = _Get_last_h_pos_d(_Match);
                        _Advance_bytes(_Last, _Offset - (sizeof(_Ty) - 1));
                        return _Last;
                    }
                }
            }

            return _Find_last_scalar_tail<_Pred>(_First, _Last, _Real_last, _Val);
        }

        template <class _Traits, class _Ty>
        const void* __stdcall _Adjacent_find_impl(const void* _First, const void* const _Last) noexcept {
            if (_First == _Last) {
                return _Last;
            }

            const size_t _Size_bytes = _Byte_length(_First, _Last) - sizeof(_Ty);

            if (const size_t _Neon_size = _Size_bytes & ~size_t{0x1F}; _Neon_size != 0) {
                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Neon_size);

                do {
                    const void* _Next = _First;
                    _Advance_bytes(_Next, sizeof(_Ty));

                    const auto _Data_lo      = _Traits::_Load_q(static_cast<const uint8_t*>(_First) + 0);
                    const auto _Data_hi      = _Traits::_Load_q(static_cast<const uint8_t*>(_First) + 16);
                    const auto _Comparand_lo = _Traits::_Load_q(static_cast<const uint8_t*>(_Next) + 0);
                    const auto _Comparand_hi = _Traits::_Load_q(static_cast<const uint8_t*>(_Next) + 16);

                    const auto _Comparison_lo = _Traits::_Cmp_neon_q(_Data_lo, _Comparand_lo);
                    const auto _Comparison_hi = _Traits::_Cmp_neon_q(_Data_hi, _Comparand_hi);

                    // Use a fast check for the termination condition.
                    const uint64_t _Any_match = _Traits::_Match_mask_eq(_Comparison_lo, _Comparison_hi);

                    if (_Any_match != 0) {
                        const auto _Mask_lo = _Traits::_Mask_q(_Comparison_lo);
                        if (_Mask_lo != 0) {
                            const auto _Offset = _Get_first_h_pos_q(_Mask_lo);
                            _Advance_bytes(_First, _Offset);
                            return _First;
                        }

                        const auto _Mask_hi = _Traits::_Mask_q(_Comparison_hi);
                        const auto _Offset  = _Get_first_h_pos_q(_Mask_hi) + 16;
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, 32);
                } while (_First != _Stop_at);
            }

            if ((_Size_bytes & size_t{0x10}) != 0) { // use original _Size_bytes; we've read only 32-byte chunks
                const void* _Next = _First;
                _Advance_bytes(_Next, sizeof(_Ty));

                const auto _Data      = _Traits::_Load_q(_First);
                const auto _Comparand = _Traits::_Load_q(_Next);

                const auto _Comparison = _Traits::_Cmp_neon_q(_Data, _Comparand);

                const auto _Match = _Traits::_Mask_q(_Comparison);
                if (_Match != 0) {
                    const auto _Offset = _Get_first_h_pos_q(_Match);
                    _Advance_bytes(_First, _Offset);
                    return _First;
                }

                _Advance_bytes(_First, 16);
            }

            if constexpr (sizeof(_Ty) < 8) {
                if ((_Size_bytes & size_t{0x08}) != 0) { // use original _Size_bytes; we've read only 16/32-byte chunks
                    const void* _Next = _First;
                    _Advance_bytes(_Next, sizeof(_Ty));

                    const auto _Data      = _Traits::_Load(_First);
                    const auto _Comparand = _Traits::_Load(_Next);

                    const auto _Comparison = _Traits::_Cmp_neon(_Data, _Comparand);

                    const auto _Match = _Traits::_Mask(_Comparison);
                    if (_Match != 0) {
                        const auto _Offset = _Get_first_h_pos_d(_Match);
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, 8);
                }
            }

            auto _Ptr  = static_cast<const _Ty*>(_First);
            auto _Next = _Ptr + 1;
            for (; _Next != _Last; ++_Ptr, ++_Next) {
                if (*_Ptr == *_Next) {
                    return _Ptr;
                }
            }

            return _Last;
        }

#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        template <class _Traits, _Predicate _Pred, class _Ty>
        const void* __stdcall _Find_impl(const void* _First, const void* const _Last, const _Ty _Val) noexcept {
            const size_t _Size_bytes = _Byte_length(_First, _Last);

            if (const size_t _Avx_size = _Size_bytes & ~size_t{0x1F}; _Avx_size != 0 && _Use_avx2()) {
                _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                const __m256i _Comparand = _Traits::_Set_avx(_Val);
                const void* _Stop_at     = _First;
                _Advance_bytes(_Stop_at, _Avx_size);

                do {
                    const __m256i _Data = _mm256_loadu_si256(static_cast<const __m256i*>(_First));
                    unsigned int _Bingo = _mm256_movemask_epi8(_Traits::_Cmp_avx(_Data, _Comparand));

                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Bingo ^= 0xFFFF'FFFF;
                    }

                    if (_Bingo != 0) {
                        const unsigned long _Offset = _tzcnt_u32(_Bingo);
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, 32);
                } while (_First != _Stop_at);

                if (const size_t _Avx_tail_size = _Size_bytes & 0x1C; _Avx_tail_size != 0) {
                    const __m256i _Tail_mask = _Avx2_tail_mask_32(_Avx_tail_size);
                    const __m256i _Data      = _mm256_maskload_epi32(static_cast<const int*>(_First), _Tail_mask);
                    const __m256i _Cmp       = _Traits::_Cmp_avx(_Data, _Comparand);
                    unsigned int _Bingo      = _mm256_movemask_epi8(_mm256_and_si256(_Cmp, _Tail_mask));

                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Bingo ^= (1 << _Avx_tail_size) - 1;
                    }

                    if (_Bingo != 0) {
                        const unsigned long _Offset = _tzcnt_u32(_Bingo);
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, _Avx_tail_size);
                }

                if constexpr (sizeof(_Ty) >= 4) {
                    return _First;
                }
            } else if (const size_t _Sse_size = _Size_bytes & ~size_t{0xF}; _Sse_size != 0 && _Use_sse42()) {
                const __m128i _Comparand = _Traits::_Set_sse(_Val);
                const void* _Stop_at     = _First;
                _Advance_bytes(_Stop_at, _Sse_size);

                do {
                    const __m128i _Data = _mm_loadu_si128(static_cast<const __m128i*>(_First));
                    unsigned int _Bingo = _mm_movemask_epi8(_Traits::_Cmp_sse(_Data, _Comparand));

                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Bingo ^= 0xFFFF;
                    }

                    if (_Bingo != 0) {
                        unsigned long _Offset;
                        // CodeQL [SM02313] _Offset is always initialized: we just tested `if (_Bingo != 0)`.
                        _BitScanForward(&_Offset, _Bingo);
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, 16);
                } while (_First != _Stop_at);
            }

            return _Find_scalar_tail<_Pred>(_First, _Last, _Val);
        }

        template <class _Traits, _Predicate _Pred, class _Ty>
        const void* __stdcall _Find_last_impl(const void* const _First, const void* _Last, const _Ty _Val) noexcept {
            const void* const _Real_last = _Last;

            const size_t _Size_bytes = _Byte_length(_First, _Last);

            if (const size_t _Avx_size = _Size_bytes & ~size_t{0x1F}; _Avx_size != 0 && _Use_avx2()) {
                _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                const __m256i _Comparand = _Traits::_Set_avx(_Val);
                const void* _Stop_at     = _Last;
                _Rewind_bytes(_Stop_at, _Avx_size);

                do {
                    _Rewind_bytes(_Last, 32);
                    const __m256i _Data = _mm256_loadu_si256(static_cast<const __m256i*>(_Last));
                    unsigned int _Bingo = _mm256_movemask_epi8(_Traits::_Cmp_avx(_Data, _Comparand));

                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Bingo ^= 0xFFFF'FFFF;
                    }

                    if (_Bingo != 0) {
                        const unsigned long _Offset = _lzcnt_u32(_Bingo);
                        _Advance_bytes(_Last, (31 - _Offset) - (sizeof(_Ty) - 1));
                        return _Last;
                    }
                } while (_Last != _Stop_at);

                if (const size_t _Avx_tail_size = _Size_bytes & 0x1C; _Avx_tail_size != 0) {
                    _Rewind_bytes(_Last, _Avx_tail_size);
                    const __m256i _Tail_mask = _Avx2_tail_mask_32(_Avx_tail_size);
                    const __m256i _Data      = _mm256_maskload_epi32(static_cast<const int*>(_Last), _Tail_mask);
                    const __m256i _Cmp       = _Traits::_Cmp_avx(_Data, _Comparand);
                    unsigned int _Bingo      = _mm256_movemask_epi8(_mm256_and_si256(_Cmp, _Tail_mask));

                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Bingo ^= (1 << _Avx_tail_size) - 1;
                    }

                    if (_Bingo != 0) {
                        const unsigned long _Offset = _lzcnt_u32(_Bingo);
                        _Advance_bytes(_Last, (31 - _Offset) - (sizeof(_Ty) - 1));
                        return _Last;
                    }
                }

                if constexpr (sizeof(_Ty) >= 4) {
                    return _Real_last;
                }
            } else if (const size_t _Sse_size = _Size_bytes & ~size_t{0xF}; _Sse_size != 0 && _Use_sse42()) {
                const __m128i _Comparand = _Traits::_Set_sse(_Val);
                const void* _Stop_at     = _Last;
                _Rewind_bytes(_Stop_at, _Sse_size);

                do {
                    _Rewind_bytes(_Last, 16);
                    const __m128i _Data = _mm_loadu_si128(static_cast<const __m128i*>(_Last));
                    unsigned int _Bingo = _mm_movemask_epi8(_Traits::_Cmp_sse(_Data, _Comparand));

                    if constexpr (_Pred == _Predicate::_Not_equal) {
                        _Bingo ^= 0xFFFF;
                    }

                    if (_Bingo != 0) {
                        unsigned long _Offset;
                        // CodeQL [SM02313] _Offset is always initialized: we just tested `if (_Bingo != 0)`.
                        _BitScanReverse(&_Offset, _Bingo);
                        _Advance_bytes(_Last, _Offset - (sizeof(_Ty) - 1));
                        return _Last;
                    }
                } while (_Last != _Stop_at);
            }
            return _Find_last_scalar_tail<_Pred>(_First, _Last, _Real_last, _Val);
        }

        template <class _Traits, class _Ty>
        const void* __stdcall _Adjacent_find_impl(const void* _First, const void* const _Last) noexcept {
            if (_First == _Last) {
                return _Last;
            }

            const size_t _Size_bytes = _Byte_length(_First, _Last) - sizeof(_Ty);

            if (const size_t _Avx_size = _Size_bytes & ~size_t{0x1F}; _Avx_size != 0 && _Use_avx2()) {
                _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Avx_size);

                do {
                    const void* _Next = _First;
                    _Advance_bytes(_Next, sizeof(_Ty));

                    const __m256i _Data       = _mm256_loadu_si256(static_cast<const __m256i*>(_First));
                    const __m256i _Comparand  = _mm256_loadu_si256(static_cast<const __m256i*>(_Next));
                    const unsigned int _Bingo = _mm256_movemask_epi8(_Traits::_Cmp_avx(_Data, _Comparand));

                    if (_Bingo != 0) {
                        const unsigned long _Offset = _tzcnt_u32(_Bingo);
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, 32);
                } while (_First != _Stop_at);

                if (const size_t _Avx_tail_size = _Size_bytes & 0x1C; _Avx_tail_size != 0) {
                    const void* _Next = _First;
                    _Advance_bytes(_Next, sizeof(_Ty));

                    const __m256i _Tail_mask  = _Avx2_tail_mask_32(_Avx_tail_size);
                    const __m256i _Data       = _mm256_maskload_epi32(static_cast<const int*>(_First), _Tail_mask);
                    const __m256i _Comparand  = _mm256_maskload_epi32(static_cast<const int*>(_Next), _Tail_mask);
                    const __m256i _Cmp        = _Traits::_Cmp_avx(_Data, _Comparand);
                    const unsigned int _Bingo = _mm256_movemask_epi8(_mm256_and_si256(_Cmp, _Tail_mask));

                    if (_Bingo != 0) {
                        const unsigned long _Offset = _tzcnt_u32(_Bingo);
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, _Avx_tail_size);
                }

                if constexpr (sizeof(_Ty) >= 4) {
                    return _Last;
                }
            } else if (const size_t _Sse_size = _Size_bytes & ~size_t{0xF}; _Sse_size != 0 && _Use_sse42()) {
                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Sse_size);

                do {
                    const void* _Next = _First;
                    _Advance_bytes(_Next, sizeof(_Ty));

                    const __m128i _Data       = _mm_loadu_si128(static_cast<const __m128i*>(_First));
                    const __m128i _Comparand  = _mm_loadu_si128(static_cast<const __m128i*>(_Next));
                    const unsigned int _Bingo = _mm_movemask_epi8(_Traits::_Cmp_sse(_Data, _Comparand));

                    if (_Bingo != 0) {
                        unsigned long _Offset;
                        // CodeQL [SM02313] _Offset is always initialized: we just tested `if (_Bingo != 0)`.
                        _BitScanForward(&_Offset, _Bingo);
                        _Advance_bytes(_First, _Offset);
                        return _First;
                    }

                    _Advance_bytes(_First, 16);
                } while (_First != _Stop_at);
            }

            auto _Ptr  = static_cast<const _Ty*>(_First);
            auto _Next = _Ptr + 1;
            for (; _Next != _Last; ++_Ptr, ++_Next) {
                if (*_Ptr == *_Next) {
                    return _Ptr;
                }
            }

            return _Last;
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        template <class _Ty>
        const void* _Search_n_tail(const void* const _First, const void* const _Last, const size_t _Count,
            const _Ty* _Mid1, const _Ty _Val) noexcept {
            auto _Match_start    = static_cast<const _Ty*>(_First);
            const auto _Last_ptr = static_cast<const _Ty*>(_Last);

            if (static_cast<size_t>(_Last_ptr - _Match_start) < _Count) {
                return _Last_ptr;
            }

            auto _Match_end = _Match_start + _Count;
            auto _Mid2      = _Match_end;
            for (;;) {
                // Invariants: _Match_end - _Match_start == _Count, [_Match_start, _Mid1) and [_Mid2, _Match_end) match
                // _Val:
                //
                // _Match_start  _Mid1    _Mid2    _Match_end
                // |=============|????????|========|??????????...

                --_Mid2;
                if (*_Mid2 == _Val) { // match;
                    if (_Mid1 == _Mid2) { // [_Mid1, _Mid2) is empty, so [_Match_start, _Match_end) all match
                        return _Match_start;
                    }
                } else { // mismatch; skip past it
                    _Match_start = _Mid2 + 1;

                    if (static_cast<size_t>(_Last_ptr - _Match_start) < _Count) { // not enough space left
                        return _Last_ptr;
                    }

                    _Mid1      = _Match_end;
                    _Match_end = _Match_start + _Count;
                    _Mid2      = _Match_end;
                }
            }
        }

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        template <class _Traits, class _Ty>
        const void* __stdcall _Search_n_impl(
            const void* _First, const void* const _Last, const size_t _Count, const _Ty _Val) noexcept {
            if (_Count == 0) {
                return _First;
            } else if (_Count == 1) {
                return _Find_impl<_Traits, _Predicate::_Equal>(_First, _Last, _Val);
            }

            auto _Mid1           = static_cast<const _Ty*>(_First);
            const size_t _Length = _Byte_length(_First, _Last);
            if (_Count <= 8 / sizeof(_Ty) && _Length >= 16) {
                // We use 64-bit masks, consisting of 4-bits per byte of the input element.
                constexpr size_t _Bits_per_element = sizeof(_Ty) << 2;
                const size_t _Count_bits           = _Count * _Bits_per_element;
                const size_t _Sh1                  = sizeof(_Ty) != 1 ? 0 : (_Count_bits < 16 ? _Count_bits - 8 : 8);
                const size_t _Sh2                  = sizeof(_Ty) >= 4 ? 0
                                                   : _Count_bits < 16 ? 0
                                                                      : (_Count_bits < 32 ? _Count_bits - 16 : 16);

                const auto _Comparand = _Traits::_Set_neon_q(_Val);

                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Length & ~size_t{0xF});

                uint64_t _Carry = 0;
                do {
                    const auto _Data = _Traits::_Load_q(_First);

                    const auto _Cmp      = _Traits::_Cmp_neon_q(_Comparand, _Data);
                    const uint64_t _Mask = _Traits::_Nibble_mask(_Cmp);

                    if (_Carry != 0) {
                        const uint64_t _Tail_bits   = _CountLeadingZeros64(~_Carry);
                        const uint64_t _Need        = _Count_bits - _Tail_bits;
                        const uint64_t _Prefix_mask = (uint64_t{1} << _Need) - 1;
                        if ((_Mask & _Prefix_mask) == _Prefix_mask) {
                            _Rewind_bytes(_First, _Tail_bits >> 2);
                            return _First;
                        }
                    }

                    uint64_t _MskX = _Mask;

                    _MskX = (_MskX >> _Bits_per_element) & _MskX;

                    if constexpr (sizeof(_Ty) == 1) {
                        _MskX = (_MskX >> _Sh1) & _MskX;
                    }

                    if constexpr (sizeof(_Ty) < 4) {
                        _MskX = (_MskX >> _Sh2) & _MskX;
                    }

                    if (_MskX != 0) {
                        const auto _Pos = _CountTrailingZeros64(_MskX) >> 2;
                        _Advance_bytes(_First, _Pos);
                        return _First;
                    }

                    _Carry = _Mask;

                    _Advance_bytes(_First, 16);
                } while (_First != _Stop_at);

                _Mid1 = static_cast<const _Ty*>(_First);

                const auto _Tail_run = _CountLeadingZeros64(~_Carry) >> 2;
                _Rewind_bytes(_First, _Tail_run);
            }

            return _Search_n_tail(_First, _Last, _Count, _Mid1, _Val);
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        template <class _Traits, class _Ty>
        const void* __stdcall _Search_n_impl(
            const void* _First, const void* const _Last, const size_t _Count, const _Ty _Val) noexcept {
            if (_Count == 0) {
                return _First;
            } else if (_Count == 1) {
                return _Find_impl<_Traits, _Predicate::_Equal>(_First, _Last, _Val);
            }

            auto _Mid1           = static_cast<const _Ty*>(_First);
            const size_t _Length = _Byte_length(_First, _Last);
            if (_Count <= 16 / sizeof(_Ty) && _Length >= 32 && _Use_avx2()) {
                _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                const int _Bytes_count = static_cast<int>(_Count * sizeof(_Ty));
                const int _Sh1         = sizeof(_Ty) != 1 ? 0 : (_Bytes_count < 4 ? _Bytes_count - 2 : 2);
                const int _Sh2         = sizeof(_Ty) >= 4 ? 0
                                       : _Bytes_count < 4 ? 0
                                                          : (_Bytes_count < 8 ? _Bytes_count - 4 : 4);
                const int _Sh3         = sizeof(_Ty) == 8 ? 0 : (_Bytes_count < 8 ? 0 : _Bytes_count - 8);

                const __m256i _Comparand = _Traits::_Set_avx(_Val);

                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Length & ~size_t{0x1F});

                uint32_t _Carry = 0;
                do {
                    const __m256i _Data = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_First));

                    const __m256i _Cmp   = _Traits::_Cmp_avx(_Comparand, _Data);
                    const uint32_t _Mask = _mm256_movemask_epi8(_Cmp);

                    uint64_t _MskX = uint64_t{_Carry} | (uint64_t{_Mask} << 32);

                    _MskX = (_MskX >> sizeof(_Ty)) & _MskX;

                    // Use __ull_rshift for better codegen in 32-bit mode, assuming the shifts are small.
                    // In 64-bit mode, __ull_rshift works exactly the same as the right shift operator.

                    if constexpr (sizeof(_Ty) == 1) {
                        _MskX = __ull_rshift(_MskX, _Sh1) & _MskX;
                    }

                    if constexpr (sizeof(_Ty) < 4) {
                        _MskX = __ull_rshift(_MskX, _Sh2) & _MskX;
                    }

                    if constexpr (sizeof(_Ty) < 8) {
                        _MskX = __ull_rshift(_MskX, _Sh3) & _MskX;
                    }

                    if (_MskX != 0) {
#ifdef _WIN64
                        const long long _Shift = static_cast<long long>(_tzcnt_u64(_MskX)) - 32;
#else // ^^^ 64-bit / 32-bit vvv
                        const uint32_t _MskLow = static_cast<uint32_t>(_MskX);

                        const int _Shift = _MskLow != 0
                                             ? static_cast<int>(_tzcnt_u32(_MskLow)) - 32
                                             : static_cast<int>(_tzcnt_u32(static_cast<uint32_t>(_MskX >> 32)));
#endif // ^^^ 32-bit ^^^
                        _Advance_bytes(_First, _Shift);
                        return _First;
                    }

                    _Carry = _Mask;

                    _Advance_bytes(_First, 32);
                } while (_First != _Stop_at);

                if (const size_t _Tail = _Length & 0x1C; _Tail != 0) {
                    const __m256i _Tail_mask = _Avx2_tail_mask_32(_Tail);
                    const __m256i _Data      = _mm256_maskload_epi32(reinterpret_cast<const int*>(_First), _Tail_mask);

                    const __m256i _Cmp   = _Traits::_Cmp_avx(_Comparand, _Data);
                    const uint32_t _Mask = _mm256_movemask_epi8(_mm256_and_si256(_Cmp, _Tail_mask));

                    const uint64_t _Msk_with_carry = uint64_t{_Carry} | (uint64_t{_Mask} << 32);
                    uint64_t _MskX                 = _Msk_with_carry;

                    _MskX = (_MskX >> sizeof(_Ty)) & _MskX;

                    if constexpr (sizeof(_Ty) == 1) {
                        _MskX = __ull_rshift(_MskX, _Sh1) & _MskX;
                    }

                    if constexpr (sizeof(_Ty) < 4) {
                        _MskX = __ull_rshift(_MskX, _Sh2) & _MskX;
                    }

                    if constexpr (sizeof(_Ty) < 8) {
                        _MskX = __ull_rshift(_MskX, _Sh3) & _MskX;
                    }

                    if (_MskX != 0) {
#ifdef _WIN64
                        const long long _Shift = static_cast<long long>(_tzcnt_u64(_MskX)) - 32;
#else // ^^^ 64-bit / 32-bit vvv
                        const uint32_t _MskLow = static_cast<uint32_t>(_MskX);

                        const int _Shift = _MskLow != 0
                                             ? static_cast<int>(_tzcnt_u32(_MskLow)) - 32
                                             : static_cast<int>(_tzcnt_u32(static_cast<uint32_t>(_MskX >> 32)));
#endif // ^^^ 32-bit ^^^
                        _Advance_bytes(_First, _Shift);
                        return _First;
                    }

                    if constexpr (sizeof(_Ty) < 4) {
                        _Advance_bytes(_First, _Tail);

                        _Carry = static_cast<uint32_t>(__ull_rshift(_Msk_with_carry, static_cast<int>(_Tail)));
                    }
                }

                if constexpr (sizeof(_Ty) < 4) {
                    _Mid1 = static_cast<const _Ty*>(_First);
                    _Rewind_bytes(_First, _lzcnt_u32(~_Carry));
                } else {
                    return _Last;
                }
            } else if constexpr (sizeof(_Ty) < 8) {
                if (_Count <= 8 / sizeof(_Ty) && _Length >= 16 && _Use_sse42()) {
                    const int _Bytes_count = static_cast<int>(_Count * sizeof(_Ty));
                    const int _Sh1         = sizeof(_Ty) != 1 ? 0 : (_Bytes_count < 4 ? _Bytes_count - 2 : 2);
                    const int _Sh2         = sizeof(_Ty) >= 4 ? 0
                                           : _Bytes_count < 4 ? 0
                                                              : (_Bytes_count < 8 ? _Bytes_count - 4 : 4);

                    const __m128i _Comparand = _Traits::_Set_sse(_Val);

                    const void* _Stop_at = _First;
                    _Advance_bytes(_Stop_at, _Length & ~size_t{0xF});

                    uint32_t _Carry = 0;
                    do {
                        const __m128i _Data = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_First));

                        const __m128i _Cmp   = _Traits::_Cmp_sse(_Comparand, _Data);
                        const uint32_t _Mask = _mm_movemask_epi8(_Cmp);

                        uint32_t _MskX = _Carry | (_Mask << 16);

                        _MskX = (_MskX >> sizeof(_Ty)) & _MskX;

                        if constexpr (sizeof(_Ty) == 1) {
                            _MskX = (_MskX >> _Sh1) & _MskX;
                        }

                        if constexpr (sizeof(_Ty) < 4) {
                            _MskX = (_MskX >> _Sh2) & _MskX;
                        }

                        if (_MskX != 0) {
                            unsigned long _Pos;
                            // CodeQL [SM02313] _Pos is always initialized: _MskX != 0 was checked right above.
                            _BitScanForward(&_Pos, _MskX);
                            _Advance_bytes(_First, static_cast<ptrdiff_t>(_Pos) - 16);
                            return _First;
                        }

                        _Carry = _Mask;

                        _Advance_bytes(_First, 16);
                    } while (_First != _Stop_at);

                    _Mid1 = static_cast<const _Ty*>(_First);

                    unsigned long _Carry_pos;
                    // Here, _Carry can't be 0xFFFF, because that would have been a match. Therefore:
                    // CodeQL [SM02313] _Carry_pos is always initialized: `(_Carry ^ 0xFFFF) != 0` is always true.
                    _BitScanReverse(&_Carry_pos, _Carry ^ 0xFFFF);
                    _Rewind_bytes(_First, 15 - static_cast<ptrdiff_t>(_Carry_pos));
                }
            }

            return _Search_n_tail(_First, _Last, _Count, _Mid1, _Val);
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        template <class _Traits, _Predicate _Pred, class _Ty>
        size_t __stdcall _Find_last_pos_impl(
            const void* const _First, const void* const _Last, const _Ty _Val) noexcept {
            const void* const _Result = _Find_last_impl<_Traits, _Pred>(_First, _Last, _Val);
            if (_Result == _Last) {
                return static_cast<size_t>(-1);
            } else {
                return _Byte_length(_First, _Result) / sizeof(_Ty);
            }
        }
    } // namespace _Finding
} // unnamed namespace

extern "C" {

#ifndef _M_ARM64
// TRANSITION, ABI: preserved for binary compatibility
const void* __stdcall __std_find_trivial_unsized_1(const void* const _First, const uint8_t _Val) noexcept {
    return _Finding::_Find_unsized_impl(_First, _Val);
}

// TRANSITION, ABI: preserved for binary compatibility
const void* __stdcall __std_find_trivial_unsized_2(const void* const _First, const uint16_t _Val) noexcept {
    return _Finding::_Find_unsized_impl(_First, _Val);
}

// TRANSITION, ABI: preserved for binary compatibility
const void* __stdcall __std_find_trivial_unsized_4(const void* const _First, const uint32_t _Val) noexcept {
    return _Finding::_Find_unsized_impl(_First, _Val);
}

// TRANSITION, ABI: preserved for binary compatibility
const void* __stdcall __std_find_trivial_unsized_8(const void* const _First, const uint64_t _Val) noexcept {
    return _Finding::_Find_unsized_impl(_First, _Val);
}
#endif // ^^^ !defined(_M_ARM64) ^^^

const void* __stdcall __std_find_trivial_1(
    const void* const _First, const void* const _Last, const uint8_t _Val) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    auto _Result = memchr(_First, _Val, _Byte_length(_First, _Last));
    return _Result ? _Result : _Last;
#else
    return _Finding::_Find_impl<_Finding::_Find_traits_1, _Finding::_Predicate::_Equal>(_First, _Last, _Val);
#endif
}

const void* __stdcall __std_find_trivial_2(
    const void* const _First, const void* const _Last, const uint16_t _Val) noexcept {
    return _Finding::_Find_impl<_Finding::_Find_traits_2, _Finding::_Predicate::_Equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_trivial_4(
    const void* const _First, const void* const _Last, const uint32_t _Val) noexcept {
    return _Finding::_Find_impl<_Finding::_Find_traits_4, _Finding::_Predicate::_Equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_trivial_8(
    const void* const _First, const void* const _Last, const uint64_t _Val) noexcept {
    return _Finding::_Find_impl<_Finding::_Find_traits_8, _Finding::_Predicate::_Equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_last_trivial_1(
    const void* const _First, const void* const _Last, const uint8_t _Val) noexcept {
    return _Finding::_Find_last_impl<_Finding::_Find_traits_1, _Finding::_Predicate::_Equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_last_trivial_2(
    const void* const _First, const void* const _Last, const uint16_t _Val) noexcept {
    return _Finding::_Find_last_impl<_Finding::_Find_traits_2, _Finding::_Predicate::_Equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_last_trivial_4(
    const void* const _First, const void* const _Last, const uint32_t _Val) noexcept {
    return _Finding::_Find_last_impl<_Finding::_Find_traits_4, _Finding::_Predicate::_Equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_last_trivial_8(
    const void* const _First, const void* const _Last, const uint64_t _Val) noexcept {
    return _Finding::_Find_last_impl<_Finding::_Find_traits_8, _Finding::_Predicate::_Equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_not_ch_1(
    const void* const _First, const void* const _Last, const uint8_t _Val) noexcept {
    return _Finding::_Find_impl<_Finding::_Find_traits_1, _Finding::_Predicate::_Not_equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_not_ch_2(
    const void* const _First, const void* const _Last, const uint16_t _Val) noexcept {
    return _Finding::_Find_impl<_Finding::_Find_traits_2, _Finding::_Predicate::_Not_equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_not_ch_4(
    const void* const _First, const void* const _Last, const uint32_t _Val) noexcept {
    return _Finding::_Find_impl<_Finding::_Find_traits_4, _Finding::_Predicate::_Not_equal>(_First, _Last, _Val);
}

const void* __stdcall __std_find_not_ch_8(
    const void* const _First, const void* const _Last, const uint64_t _Val) noexcept {
    return _Finding::_Find_impl<_Finding::_Find_traits_8, _Finding::_Predicate::_Not_equal>(_First, _Last, _Val);
}

__declspec(noalias) size_t __stdcall __std_find_last_not_ch_pos_1(
    const void* const _First, const void* const _Last, const uint8_t _Val) noexcept {
    return _Finding::_Find_last_pos_impl<_Finding::_Find_traits_1, _Finding::_Predicate::_Not_equal>(
        _First, _Last, _Val);
}

__declspec(noalias) size_t __stdcall __std_find_last_not_ch_pos_2(
    const void* const _First, const void* const _Last, const uint16_t _Val) noexcept {
    return _Finding::_Find_last_pos_impl<_Finding::_Find_traits_2, _Finding::_Predicate::_Not_equal>(
        _First, _Last, _Val);
}

__declspec(noalias) size_t __stdcall __std_find_last_not_ch_pos_4(
    const void* const _First, const void* const _Last, const uint32_t _Val) noexcept {
    return _Finding::_Find_last_pos_impl<_Finding::_Find_traits_4, _Finding::_Predicate::_Not_equal>(
        _First, _Last, _Val);
}

__declspec(noalias) size_t __stdcall __std_find_last_not_ch_pos_8(
    const void* const _First, const void* const _Last, const uint64_t _Val) noexcept {
    return _Finding::_Find_last_pos_impl<_Finding::_Find_traits_8, _Finding::_Predicate::_Not_equal>(
        _First, _Last, _Val);
}

const void* __stdcall __std_adjacent_find_1(const void* const _First, const void* const _Last) noexcept {
    return _Finding::_Adjacent_find_impl<_Finding::_Find_traits_1, uint8_t>(_First, _Last);
}

const void* __stdcall __std_adjacent_find_2(const void* const _First, const void* const _Last) noexcept {
    return _Finding::_Adjacent_find_impl<_Finding::_Find_traits_2, uint16_t>(_First, _Last);
}

const void* __stdcall __std_adjacent_find_4(const void* const _First, const void* const _Last) noexcept {
    return _Finding::_Adjacent_find_impl<_Finding::_Find_traits_4, uint32_t>(_First, _Last);
}

const void* __stdcall __std_adjacent_find_8(const void* const _First, const void* const _Last) noexcept {
    return _Finding::_Adjacent_find_impl<_Finding::_Find_traits_8, uint64_t>(_First, _Last);
}

const void* __stdcall __std_search_n_1(
    const void* const _First, const void* const _Last, const size_t _Count, const uint8_t _Value) noexcept {
    return _Finding::_Search_n_impl<_Finding::_Find_traits_1>(_First, _Last, _Count, _Value);
}

const void* __stdcall __std_search_n_2(
    const void* const _First, const void* const _Last, const size_t _Count, const uint16_t _Value) noexcept {
    return _Finding::_Search_n_impl<_Finding::_Find_traits_2>(_First, _Last, _Count, _Value);
}

const void* __stdcall __std_search_n_4(
    const void* const _First, const void* const _Last, const size_t _Count, const uint32_t _Value) noexcept {
    return _Finding::_Search_n_impl<_Finding::_Find_traits_4>(_First, _Last, _Count, _Value);
}

const void* __stdcall __std_search_n_8(
    const void* const _First, const void* const _Last, const size_t _Count, const uint64_t _Value) noexcept {
    return _Finding::_Search_n_impl<_Finding::_Find_traits_8>(_First, _Last, _Count, _Value);
}

} // extern "C"

namespace {
    namespace _Counting {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Count_traits_8 : _Finding::_Find_traits_8 {
            static uint64x2_t _Sub(const uint64x2_t _Lhs, const uint64x2_t _Rhs) noexcept {
                return vsubq_u64(_Lhs, _Rhs);
            }

            static size_t _Reduce(const uint64x2_t _Val) noexcept {
                return vgetq_lane_u64(vpaddq_u64(_Val, _Val), 0);
            }

            static size_t _Reduce(const uint64x2_t _Val_lo, const uint64x2_t _Val_hi) noexcept {
                return _Reduce(vaddq_u64(_Val_lo, _Val_hi));
            }
        };

        struct _Count_traits_4 : _Finding::_Find_traits_4 {
            // Max value that will fit in 32-bit counters without overflow.
            static constexpr size_t _Max_count = 0xFFFFFFFF;

            static uint32x4_t _Sub(const uint32x4_t _Lhs, const uint32x4_t _Rhs) noexcept {
                return vsubq_u32(_Lhs, _Rhs);
            }

            static size_t _Reduce(const uint32x4_t _Val) noexcept {
                return vaddlvq_u32(_Val);
            }

            static size_t _Reduce(const uint32x4_t _Val_lo, const uint32x4_t _Val_hi) noexcept {
                uint64x2_t _Sum = vpaddlq_u32(_Val_lo);
                _Sum            = vpadalq_u32(_Sum, _Val_hi);
                return _Count_traits_8::_Reduce(_Sum);
            }
        };

        struct _Count_traits_2 : _Finding::_Find_traits_2 {
            // Max value that will fit in 16-bit counters without overflow.
            static constexpr size_t _Max_count = 0xFFFF;

            static uint16x8_t _Sub(const uint16x8_t _Lhs, const uint16x8_t _Rhs) noexcept {
                return vsubq_u16(_Lhs, _Rhs);
            }

            static size_t _Reduce(const uint16x8_t _Val) noexcept {
                return vaddlvq_u16(_Val);
            }

            static size_t _Reduce(const uint16x8_t _Val_lo, const uint16x8_t _Val_hi) noexcept {
                uint32x4_t _Sum = vpaddlq_u16(_Val_lo);
                _Sum            = vpadalq_u16(_Sum, _Val_hi);
                return _Count_traits_4::_Reduce(_Sum);
            }
        };

        struct _Count_traits_1 : _Finding::_Find_traits_1 {
            // Max value that will fit in 8-bit counters without overflow.
            static constexpr size_t _Max_count = 0xFF;

            static uint8x16_t _Sub(const uint8x16_t _Lhs, const uint8x16_t _Rhs) noexcept {
                return vsubq_u8(_Lhs, _Rhs);
            }

            static size_t _Reduce(const uint8x16_t _Val) noexcept {
                return vaddlvq_u8(_Val);
            }

            static size_t _Reduce(const uint8x16_t _Val_lo, const uint8x16_t _Val_hi) noexcept {
                uint16x8_t _Sum = vpaddlq_u8(_Val_lo);
                _Sum            = vpadalq_u8(_Sum, _Val_hi);
                return _Count_traits_2::_Reduce(_Sum);
            }
        };

#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Count_traits_8 : _Finding::_Find_traits_8 {
            static __m256i _Sub_avx(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_sub_epi64(_Lhs, _Rhs);
            }

            static __m128i _Sub_sse(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_sub_epi64(_Lhs, _Rhs);
            }

            static size_t _Reduce_avx(const __m256i _Val) noexcept {
                const __m128i _Lo64 = _mm256_extracti128_si256(_Val, 0);
                const __m128i _Hi64 = _mm256_extracti128_si256(_Val, 1);
                const __m128i _Rx8  = _mm_add_epi64(_Lo64, _Hi64);
                return _Reduce_sse(_Rx8);
            }

            static size_t _Reduce_sse(const __m128i _Val) noexcept {
#ifdef _WIN64
                return _mm_cvtsi128_si64(_Val) + _mm_extract_epi64(_Val, 1);
#else // ^^^ 64-bit / 32-bit vvv
                return static_cast<uint32_t>(_mm_cvtsi128_si32(_Val))
                     + static_cast<uint32_t>(_mm_extract_epi32(_Val, 2));
#endif // ^^^ 32-bit ^^^
            }
        };

        struct _Count_traits_4 : _Finding::_Find_traits_4 {
            // For AVX2, we use hadd_epi32 three times to combine pairs of 32-bit counters into 32-bit results.
            // Therefore, _Max_count is 0x1FFF'FFFF, which is 0xFFFF'FFF8 when doubled three times; any more would
            // overflow.

            // For SSE4.2, we use hadd_epi32 twice. This would allow a larger limit,
            // but it's simpler to use the smaller limit for both codepaths.

            static constexpr size_t _Max_count = 0x1FFF'FFFF;

            static __m256i _Sub_avx(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_sub_epi32(_Lhs, _Rhs);
            }

            static __m128i _Sub_sse(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_sub_epi32(_Lhs, _Rhs);
            }

            static size_t _Reduce_avx(const __m256i _Val) noexcept {
                constexpr auto _Shuf = _MM_SHUFFLE(3, 1, 2, 0); // Cross lane, to reduce further on low lane
                const __m256i _Rx4   = _mm256_hadd_epi32(_Val, _mm256_setzero_si256()); // (0+1),(2+3),0,0 per lane
                const __m256i _Rx5   = _mm256_permute4x64_epi64(_Rx4, _Shuf); // low lane  (0+1),(2+3),(4+5),(6+7)
                const __m256i _Rx6   = _mm256_hadd_epi32(_Rx5, _mm256_setzero_si256()); // (0+...+3),(4+...+7),0,0
                const __m256i _Rx7   = _mm256_hadd_epi32(_Rx6, _mm256_setzero_si256()); // (0+...+7),0,0,0
                return static_cast<uint32_t>(_mm_cvtsi128_si32(_mm256_castsi256_si128(_Rx7)));
            }

            static size_t _Reduce_sse(const __m128i _Val) noexcept {
                const __m128i _Rx4 = _mm_hadd_epi32(_Val, _mm_setzero_si128()); // (0+1),(2+3),0,0
                const __m128i _Rx5 = _mm_hadd_epi32(_Rx4, _mm_setzero_si128()); // (0+...+3),0,0,0
                return static_cast<uint32_t>(_mm_cvtsi128_si32(_Rx5));
            }
        };

        struct _Count_traits_2 : _Finding::_Find_traits_2 {
            // For both AVX2 and SSE4.2, we use hadd_epi16 once to combine pairs of 16-bit counters into 16-bit results.
            // Therefore, _Max_count is 0x7FFF, which is 0xFFFE when doubled; any more would overflow.

            static constexpr size_t _Max_count = 0x7FFF;

            static __m256i _Sub_avx(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_sub_epi16(_Lhs, _Rhs);
            }

            static __m128i _Sub_sse(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_sub_epi16(_Lhs, _Rhs);
            }

            static size_t _Reduce_avx(const __m256i _Val) noexcept {
                const __m256i _Rx2 = _mm256_hadd_epi16(_Val, _mm256_setzero_si256());
                const __m256i _Rx3 = _mm256_unpacklo_epi16(_Rx2, _mm256_setzero_si256());
                return _Count_traits_4::_Reduce_avx(_Rx3);
            }

            static size_t _Reduce_sse(const __m128i _Val) noexcept {
                const __m128i _Rx2 = _mm_hadd_epi16(_Val, _mm_setzero_si128());
                const __m128i _Rx3 = _mm_unpacklo_epi16(_Rx2, _mm_setzero_si128());
                return _Count_traits_4::_Reduce_sse(_Rx3);
            }
        };

        struct _Count_traits_1 : _Finding::_Find_traits_1 {
            // For AVX2, _Max_portion_size below is _Max_count * 32 bytes, and we have 1-byte elements.
            // We're using packed 8-bit counters, and 32 of those fit in 256 bits.

            // For SSE4.2, _Max_portion_size below is _Max_count * 16 bytes, and we have 1-byte elements.
            // We're using packed 8-bit counters, and 16 of those fit in 128 bits.

            // For both codepaths, this is why _Max_count is the maximum unsigned 8-bit integer.
            // (The reduction steps aren't the limiting factor here.)

            static constexpr size_t _Max_count = 0xFF;

            static __m256i _Sub_avx(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_sub_epi8(_Lhs, _Rhs);
            }

            static __m128i _Sub_sse(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_sub_epi8(_Lhs, _Rhs);
            }

            static size_t _Reduce_avx(const __m256i _Val) noexcept {
                const __m256i _Rx1 = _mm256_sad_epu8(_Val, _mm256_setzero_si256());
                return _Count_traits_8::_Reduce_avx(_Rx1);
            }

            static size_t _Reduce_sse(const __m128i _Val) noexcept {
                const __m128i _Rx1 = _mm_sad_epu8(_Val, _mm_setzero_si128());
                return _Count_traits_8::_Reduce_sse(_Rx1);
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        template <class _Traits, class _Ty>
        __declspec(noalias) size_t __stdcall _Count_impl(
            const void* _First, const void* const _Last, const _Ty _Val) noexcept {
            size_t _Result           = 0;
            const size_t _Size_bytes = _Byte_length(_First, _Last);

            if (size_t _Size = _Size_bytes & ~size_t{0x1F}; _Size != 0) {
                const auto _Comparand = _Traits::_Set_neon_q(_Val);
                const void* _Stop_at  = _First;

                for (;;) {
                    if constexpr (sizeof(_Ty) >= sizeof(size_t)) {
                        _Advance_bytes(_Stop_at, _Size);
                    } else {
                        constexpr size_t _Max_portion_size = _Traits::_Max_count * 32;
                        const size_t _Portion_size         = _Size < _Max_portion_size ? _Size : _Max_portion_size;
                        _Advance_bytes(_Stop_at, _Portion_size);
                        _Size -= _Portion_size;
                    }

                    auto _Count_lo = _Traits::_Set_neon_q(0);
                    auto _Count_hi = _Traits::_Set_neon_q(0);

                    do {
                        const auto _Data_lo = _Traits::_Load_q(static_cast<const uint8_t*>(_First) + 0);
                        const auto _Data_hi = _Traits::_Load_q(static_cast<const uint8_t*>(_First) + 16);

                        const auto _Mask_lo = _Traits::_Cmp_neon_q(_Data_lo, _Comparand);
                        const auto _Mask_hi = _Traits::_Cmp_neon_q(_Data_hi, _Comparand);
                        _Count_lo           = _Traits::_Sub(_Count_lo, _Mask_lo);
                        _Count_hi           = _Traits::_Sub(_Count_hi, _Mask_hi);
                        _Advance_bytes(_First, 32);
                    } while (_First != _Stop_at);

                    _Result += _Traits::_Reduce(_Count_lo, _Count_hi);

                    if constexpr (sizeof(_Ty) >= sizeof(size_t)) {
                        break;
                    } else {
                        if (_Size == 0) {
                            break;
                        }
                    }
                }
            }

            if ((_Size_bytes & size_t{0x10}) != 0) { // use original _Size_bytes; we've read only 32-byte chunks
                const auto _Comparand = _Traits::_Set_neon_q(_Val);
                auto _Count_vector    = _Traits::_Set_neon_q(0);

                const auto _Data = _Traits::_Load_q(_First);
                const auto _Mask = _Traits::_Cmp_neon_q(_Data, _Comparand);
                _Count_vector    = _Traits::_Sub(_Count_vector, _Mask);
                _Result += _Traits::_Reduce(_Count_vector);

                _Advance_bytes(_First, 16);
            }

// Avoid auto-vectorization of the scalar tail, as this is not beneficial for performance.
#pragma loop(no_vector)
            for (auto _Ptr = static_cast<const _Ty*>(_First); _Ptr != _Last; ++_Ptr) {
                if (*_Ptr == _Val) {
                    ++_Result;
                }
            }
            return _Result;
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        template <class _Traits, class _Ty>
        __declspec(noalias) size_t __stdcall _Count_impl(
            const void* _First, const void* const _Last, const _Ty _Val) noexcept {
            size_t _Result = 0;

            const size_t _Size_bytes = _Byte_length(_First, _Last);

            if (size_t _Avx_size = _Size_bytes & ~size_t{0x1F}; _Avx_size != 0 && _Use_avx2()) {
                const __m256i _Comparand = _Traits::_Set_avx(_Val);
                const void* _Stop_at     = _First;

                for (;;) {
                    if constexpr (sizeof(_Ty) >= sizeof(size_t)) {
                        _Advance_bytes(_Stop_at, _Avx_size);
                    } else {
                        constexpr size_t _Max_portion_size = _Traits::_Max_count * 32;
                        const size_t _Portion_size = _Avx_size < _Max_portion_size ? _Avx_size : _Max_portion_size;
                        _Advance_bytes(_Stop_at, _Portion_size);
                        _Avx_size -= _Portion_size;
                    }

                    __m256i _Count_vector = _mm256_setzero_si256();

                    do {
                        const __m256i _Data = _mm256_loadu_si256(static_cast<const __m256i*>(_First));
                        const __m256i _Mask = _Traits::_Cmp_avx(_Data, _Comparand);
                        _Count_vector       = _Traits::_Sub_avx(_Count_vector, _Mask);
                        _Advance_bytes(_First, 32);
                    } while (_First != _Stop_at);

                    _Result += _Traits::_Reduce_avx(_Count_vector);

                    if constexpr (sizeof(_Ty) >= sizeof(size_t)) {
                        break;
                    } else {
                        if (_Avx_size == 0) {
                            break;
                        }
                    }
                }

                if (const size_t _Avx_tail_size = _Size_bytes & 0x1C; _Avx_tail_size != 0) {
                    const __m256i _Tail_mask  = _Avx2_tail_mask_32(_Avx_tail_size);
                    const __m256i _Data       = _mm256_maskload_epi32(static_cast<const int*>(_First), _Tail_mask);
                    const __m256i _Mask       = _mm256_and_si256(_Traits::_Cmp_avx(_Data, _Comparand), _Tail_mask);
                    const unsigned int _Bingo = _mm256_movemask_epi8(_Mask);
                    const size_t _Tail_count  = __popcnt(_Bingo); // Assume available with SSE4.2
                    _Result += _Tail_count / sizeof(_Ty);
                    _Advance_bytes(_First, _Avx_tail_size);
                }

                _mm256_zeroupper(); // TRANSITION, DevCom-10331414

                if constexpr (sizeof(_Ty) >= 4) {
                    return _Result;
                }
            } else if (size_t _Sse_size = _Size_bytes & ~size_t{0xF}; _Sse_size != 0 && _Use_sse42()) {
                const __m128i _Comparand = _Traits::_Set_sse(_Val);
                const void* _Stop_at     = _First;

                for (;;) {
                    if constexpr (sizeof(_Ty) >= sizeof(size_t)) {
                        _Advance_bytes(_Stop_at, _Sse_size);
                    } else {
                        constexpr size_t _Max_portion_size = _Traits::_Max_count * 16;
                        const size_t _Portion_size = _Sse_size < _Max_portion_size ? _Sse_size : _Max_portion_size;
                        _Advance_bytes(_Stop_at, _Portion_size);
                        _Sse_size -= _Portion_size;
                    }

                    __m128i _Count_vector = _mm_setzero_si128();

                    do {
                        const __m128i _Data = _mm_loadu_si128(static_cast<const __m128i*>(_First));
                        const __m128i _Mask = _Traits::_Cmp_sse(_Data, _Comparand);
                        _Count_vector       = _Traits::_Sub_sse(_Count_vector, _Mask);
                        _Advance_bytes(_First, 16);
                    } while (_First != _Stop_at);

                    _Result += _Traits::_Reduce_sse(_Count_vector);

                    if constexpr (sizeof(_Ty) >= sizeof(size_t)) {
                        break;
                    } else {
                        if (_Sse_size == 0) {
                            break;
                        }
                    }
                }
            }

            for (auto _Ptr = static_cast<const _Ty*>(_First); _Ptr != _Last; ++_Ptr) {
                if (*_Ptr == _Val) {
                    ++_Result;
                }
            }
            return _Result;
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
    } // namespace _Counting
} // unnamed namespace

extern "C" {

__declspec(noalias) size_t __stdcall __std_count_trivial_1(
    const void* const _First, const void* const _Last, const uint8_t _Val) noexcept {
    return _Counting::_Count_impl<_Counting::_Count_traits_1>(_First, _Last, _Val);
}

__declspec(noalias) size_t __stdcall __std_count_trivial_2(
    const void* const _First, const void* const _Last, const uint16_t _Val) noexcept {
    return _Counting::_Count_impl<_Counting::_Count_traits_2>(_First, _Last, _Val);
}

__declspec(noalias) size_t __stdcall __std_count_trivial_4(
    const void* const _First, const void* const _Last, const uint32_t _Val) noexcept {
    return _Counting::_Count_impl<_Counting::_Count_traits_4>(_First, _Last, _Val);
}

__declspec(noalias) size_t __stdcall __std_count_trivial_8(
    const void* const _First, const void* const _Last, const uint64_t _Val) noexcept {
    return _Counting::_Count_impl<_Counting::_Count_traits_8>(_First, _Last, _Val);
}

} // extern "C"

namespace {
    namespace _Find_meow_of {
        // 'find_meow_of' is a quadratic complexity algorithm.
        // Quadratic vectorization:
        //  - SSE4.2 for 8-bit and 16-bit elements: _mm_cmpestri
        //  - AVX2 for 32-bit and 64-bit elements: shuffle elements so that each is tried in each position,
        //    find the min/max match position
        //
        // But for a needle with elements in a small range, a bitmap can be used, making the algorithm linear.
        // We consider that only for 'basic_string'/'basic_string_view', not for 'std::find_first_of'.
        // We consider bitmaps for elements in the range [0, 255].
        //
        // We have two different bitmap algorithms: AVX2 and scalar.
        // The decision is based on needle and haystack lengths, see _Pick_strategy.

        enum class _Predicate { _Any_of, _None_of };

        namespace _Bitmap_details {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            __forceinline uint8x16_t _Bitmap_step(const uint8x16_t _Data, const uint8x16x2_t _Bitmap) noexcept {
                const uint8x16_t _Idx = vshrq_n_u8(_Data, 3);
                const uint8x16_t _Bit = vandq_u8(_Data, vdupq_n_u8(7));

                const uint8x16_t _Byte = vqtbl2q_u8(_Bitmap, _Idx);
                const int8x16_t _Shift = vnegq_s8(vreinterpretq_s8_u8(_Bit));
                const uint8x16_t _Test = vshlq_u8(_Byte, _Shift);
                return vtstq_u8(_Test, vdupq_n_u8(1));
            }

            uint8x16_t _Pack_u16(const uint16x8_t _Val0, const uint16x8_t _Val1) noexcept {
                return vuzp1q_u8(vreinterpretq_u8_u16(_Val0), vreinterpretq_u8_u16(_Val1));
            }

            uint8x16_t _Pack_u32(const uint32x4_t _Val0, const uint32x4_t _Val1, const uint32x4_t _Val2,
                const uint32x4_t _Val3) noexcept {
                const auto _Val01 = vuzp1q_u16(vreinterpretq_u16_u32(_Val0), vreinterpretq_u16_u32(_Val1));
                const auto _Val23 = vuzp1q_u16(vreinterpretq_u16_u32(_Val2), vreinterpretq_u16_u32(_Val3));
                return _Pack_u16(_Val01, _Val23);
            }

            template <class _Ty>
            __forceinline uint8x16_t _Do_bitmap(const _Ty* const _Src, const uint8x16x2_t _Bitmap) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    const uint8x16_t _Data = vld1q_u8(_Src);
                    return _Bitmap_step(_Data, _Bitmap);
                } else if constexpr (sizeof(_Ty) == 2) {
                    const auto _Data0 = vld1q_u16(_Src + 0);
                    const auto _Data1 = vld1q_u16(_Src + 8);
                    const auto _Data  = _Pack_u16(_Data0, _Data1);

                    const auto _Limit     = vdupq_n_u16(0xFF);
                    const auto _Overflow  = _Pack_u16(vcleq_u16(_Data0, _Limit), vcleq_u16(_Data1, _Limit));
                    const auto _Mask_part = _Bitmap_step(_Data, _Bitmap);
                    return vandq_u8(_Mask_part, _Overflow);
                } else if constexpr (sizeof(_Ty) == 4) {
                    const auto _Data0 = vld1q_u32(_Src + 0);
                    const auto _Data1 = vld1q_u32(_Src + 4);
                    const auto _Data2 = vld1q_u32(_Src + 8);
                    const auto _Data3 = vld1q_u32(_Src + 12);
                    const auto _Data  = _Pack_u32(_Data0, _Data1, _Data2, _Data3);

                    const auto _Limit     = vdupq_n_u32(0xFF);
                    const auto _Overflow0 = vcleq_u32(_Data0, _Limit);
                    const auto _Overflow1 = vcleq_u32(_Data1, _Limit);
                    const auto _Overflow2 = vcleq_u32(_Data2, _Limit);
                    const auto _Overflow3 = vcleq_u32(_Data3, _Limit);
                    const auto _Overflow  = _Pack_u32(_Overflow0, _Overflow1, _Overflow2, _Overflow3);

                    const auto _Mask_part = _Bitmap_step(_Data, _Bitmap);
                    return vandq_u8(_Mask_part, _Overflow);
                } else {
                    static_assert(false, "Unexpected size");
                }
            }

            template <class _Ty>
            __forceinline bool _Make_bitmap_small(
                const void* const _Needle, const size_t _Needle_length, uint8x16x2_t& _Bitmap) noexcept {
                auto _Needle_ptr = static_cast<const _Ty*>(_Needle);
                const auto _Stop = _Needle_ptr + _Needle_length;

                uint64_t _Bitmap0 = 0;
                uint64_t _Bitmap1 = 0;
                uint64_t _Bitmap2 = 0;
                uint64_t _Bitmap3 = 0;

                constexpr uint64_t _One = 1;

                for (; _Needle_ptr != _Stop; ++_Needle_ptr) {
                    const unsigned int _Val = static_cast<unsigned int>(*_Needle_ptr);

                    if constexpr (sizeof(_Ty) > 1) {
                        if (_Val >= 256) {
                            return false;
                        }
                    }

                    const uint64_t _One_low  = _rotl64(_One, _Val);
                    const uint64_t _Bitmap01 = (_Val & 0x80) == 0 ? _One_low : 0;
                    const uint64_t _Bitmap23 = (_Val & 0x80) != 0 ? _One_low : 0;
                    _Bitmap0 |= (_Val & 0x40) == 0 ? _Bitmap01 : 0;
                    _Bitmap1 |= (_Val & 0x40) != 0 ? _Bitmap01 : 0;
                    _Bitmap2 |= (_Val & 0x40) == 0 ? _Bitmap23 : 0;
                    _Bitmap3 |= (_Val & 0x40) != 0 ? _Bitmap23 : 0;
                }

                _Bitmap.val[0] = vreinterpretq_u8_u64(vsetq_lane_u64(_Bitmap1, vdupq_n_u64(_Bitmap0), 1));
                _Bitmap.val[1] = vreinterpretq_u8_u64(vsetq_lane_u64(_Bitmap3, vdupq_n_u64(_Bitmap2), 1));

                return true;
            }

            __forceinline uint64x1_t _Movemask_128_x4(const uint8x16_t _In0, const uint8x16_t _In1,
                const uint8x16_t _In2, const uint8x16_t _In3, const uint8x16_t _Mask) noexcept {
                uint8x16_t _And0 = vandq_u8(_In0, _Mask);
                uint8x16_t _And1 = vandq_u8(_In1, _Mask);
                uint8x16_t _And2 = vandq_u8(_In2, _Mask);
                uint8x16_t _And3 = vandq_u8(_In3, _Mask);

                uint8x16_t _Sum0 = vpaddq_u8(_And0, _And1);
                uint8x16_t _Sum1 = vpaddq_u8(_And2, _And3);
                _Sum0            = vpaddq_u8(_Sum0, _Sum1);
                _Sum0            = vpaddq_u8(_Sum0, _Sum0);

                return vget_low_u64(vreinterpretq_u64_u8(_Sum0));
            }

            template <class _Ty>
            __forceinline bool _Make_bitmap_large_neon(
                const void* const _Needle, const size_t _Needle_length, uint8x16x2_t& _Bitmap) noexcept {
                static constexpr uint8_t _Mask_arr[16] = {
                    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80};
                const auto _Mask = vld1q_u8(_Mask_arr);

                auto _Needle_ptr       = static_cast<const _Ty*>(_Needle);
                const _Ty* const _Stop = _Needle_ptr + _Needle_length;

                alignas(16) uint8_t _Table[256] = {};
                for (; _Needle_ptr != _Stop; ++_Needle_ptr) {
                    if constexpr (sizeof(_Ty) > 1) {
                        if (*_Needle_ptr >= 256) {
                            return false;
                        }
                    }

                    _Table[*_Needle_ptr] = 0xFF;
                }

                for (size_t _Ix = 0; _Ix < 2; ++_Ix) {
                    const auto _In0 = vld1q_u8(_Table + _Ix * 128 + 0 * 16);
                    const auto _In1 = vld1q_u8(_Table + _Ix * 128 + 1 * 16);
                    const auto _In2 = vld1q_u8(_Table + _Ix * 128 + 2 * 16);
                    const auto _In3 = vld1q_u8(_Table + _Ix * 128 + 3 * 16);

                    const auto _Bm0 = _Movemask_128_x4(_In0, _In1, _In2, _In3, _Mask);

                    const auto _In4 = vld1q_u8(_Table + _Ix * 128 + 4 * 16);
                    const auto _In5 = vld1q_u8(_Table + _Ix * 128 + 5 * 16);
                    const auto _In6 = vld1q_u8(_Table + _Ix * 128 + 6 * 16);
                    const auto _In7 = vld1q_u8(_Table + _Ix * 128 + 7 * 16);

                    const auto _Bm1 = _Movemask_128_x4(_In4, _In5, _In6, _In7, _Mask);

                    _Bitmap.val[_Ix] = vreinterpretq_u8_u64(vcombine_u64(_Bm0, _Bm1));
                }

                return true;
            }

            template <class _Ty>
            __forceinline bool _Make_bitmap(
                const void* const _Needle, const size_t _Needle_length, uint8x16x2_t& _Bitmap) noexcept {
                if (_Needle_length <= 20) {
                    return _Make_bitmap_small<_Ty>(_Needle, _Needle_length, _Bitmap);
                } else {
                    return _Make_bitmap_large_neon<_Ty>(_Needle, _Needle_length, _Bitmap);
                }
            }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv

            // AVX2 bitmap: __m256i value with each bit corresponding to a needle element. Set bits mean "present".
            //
            // The bitmap algorithm implemented in _Bitmap_step:
            //  - Process by 8 elements, populate them as in 32-bit values vector,
            //    regardless of the original element size
            //  - Split the low 5 bits and high 3 bits of these elements
            //  - Use the high 3 bits with _mm256_permutevar8x32_epi32 to find 32-bit bitmap portion for each element
            //  - Use the low 5 bits to shift the bitmap portion, so that the bitmap bit corresponding to them is on
            //    highest position. Negate these low 5 bits before that, as we're populating the highest position
            //  - The resulting mask can later be converted via _mm256_movemask_ps to one byte bitmap
            __m256i _Bitmap_step(const __m256i _Bitmap, const __m256i _Data) noexcept {
                const __m256i _Data_high    = _mm256_srli_epi32(_Data, 5);
                const __m256i _Bitmap_parts = _mm256_permutevar8x32_epi32(_Bitmap, _Data_high);
                const __m256i _Data_low_inv = _mm256_andnot_si256(_Data, _mm256_set1_epi32(0x1F));
                const __m256i _Mask         = _mm256_sllv_epi32(_Bitmap_parts, _Data_low_inv);
                return _Mask;
            }

            template <class _Ty>
            __m256i _Load_avx_256_8(const _Ty* const _Src) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    return _mm256_cvtepu8_epi32(_mm_loadu_si64(_Src));
                } else if constexpr (sizeof(_Ty) == 2) {
                    return _mm256_cvtepu16_epi32(_mm_loadu_si128(reinterpret_cast<const __m128i*>(_Src)));
                } else if constexpr (sizeof(_Ty) == 4) {
                    return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
                } else if constexpr (sizeof(_Ty) == 8) {
                    const __m256i _Low  = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
                    const __m256i _High = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src) + 1);
                    const __m256i _Pack = _mm256_packs_epi32(_Low, _High);
                    return _mm256_permute4x64_epi64(_Pack, _MM_SHUFFLE(3, 1, 2, 0));
                } else {
                    static_assert(false, "Unexpected size");
                }
            }

            template <class _Ty>
            __m256i _Load_avx_256_8_last(const _Ty* const _Src, const size_t _Count) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    uint8_t _Buf[8];
                    memcpy(_Buf, _Src, _Count);
                    return _mm256_cvtepu8_epi32(_mm_loadu_si64(_Buf));
                } else if constexpr (sizeof(_Ty) == 2) {
                    uint8_t _Buf[16];
                    memcpy(_Buf, _Src, _Count * 2);
                    return _mm256_cvtepu16_epi32(_mm_loadu_si128(reinterpret_cast<const __m128i*>(_Buf)));
                } else if constexpr (sizeof(_Ty) == 4) {
                    return _mm256_maskload_epi32(reinterpret_cast<const int*>(_Src), _Avx2_tail_mask_32(_Count * 4));
                } else if constexpr (sizeof(_Ty) == 8) {
                    const __m256i _Mask_low  = _Avx2_tail_mask_32((_Count > 4 ? 4 : _Count) * 8);
                    const __m256i _Low       = _mm256_maskload_epi32(reinterpret_cast<const int*>(_Src) + 0, _Mask_low);
                    const __m256i _Mask_high = _Avx2_tail_mask_32((_Count > 4 ? _Count - 4 : 0) * 8);
                    const __m256i _High = _mm256_maskload_epi32(reinterpret_cast<const int*>(_Src) + 8, _Mask_high);
                    const __m256i _Pack = _mm256_packs_epi32(_Low, _High);
                    return _mm256_permute4x64_epi64(_Pack, _MM_SHUFFLE(3, 1, 2, 0));
                } else {
                    static_assert(false, "Unexpected size");
                }
            }

            template <class _Ty>
            __m256i _Mask_out_overflow(const __m256i _Mask, const __m256i _Data) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    return _Mask;
                } else {
                    const __m256i _Data_high =
                        _mm256_and_si256(_Data, _mm256_set1_epi32(static_cast<int>(0xFFFF'FF00)));
                    const __m256i _Fit_mask = _mm256_cmpeq_epi32(_Data_high, _mm256_setzero_si256());
                    return _mm256_and_si256(_Mask, _Fit_mask);
                }
            }

            template <class _Ty>
            __forceinline __m256i _Make_bitmap_small(const _Ty* _Needle_ptr, const size_t _Needle_length) noexcept {
                __m256i _Bitmap = _mm256_setzero_si256();

                const _Ty* const _Stop = _Needle_ptr + _Needle_length;

                const __m256i _High_bits_pattern =
                    _mm256_set_epi32(7 << 5, 6 << 5, 5 << 5, 4 << 5, 3 << 5, 2 << 5, 1 << 5, 0 << 5);
                const __m256i _Ones = _mm256_set1_epi32(1);

                for (; _Needle_ptr != _Stop; ++_Needle_ptr) {
                    const _Ty _Val = *_Needle_ptr;
                    // Broadcast character value to eight 32-bit vector elements
                    const __m128i _Count_low = _mm_cvtsi32_si128(static_cast<uint32_t>(_Val));
                    const __m256i _Count_all = _mm256_broadcastd_epi32(_Count_low);
                    // XOR with high bit patterns to make the right element below 32
                    const __m256i _Count_one = _mm256_xor_si256(_High_bits_pattern, _Count_all);
                    // The shift will produce zero for all ones, except the right one
                    const __m256i _One_1 = _mm256_sllv_epi32(_Ones, _Count_one);
                    _Bitmap              = _mm256_or_si256(_Bitmap, _One_1);
                }

                return _Bitmap;
            }

            template <class _Ty>
            __forceinline __m256i _Make_bitmap_large(const _Ty* _Needle_ptr, const size_t _Needle_length) noexcept {
                alignas(32) uint8_t _Table[256] = {};

                const _Ty* const _Stop = _Needle_ptr + _Needle_length;

                for (; _Needle_ptr != _Stop; ++_Needle_ptr) {
                    _Table[*_Needle_ptr] = 0xFF;
                }

                const auto _Table_as_avx = reinterpret_cast<const __m256i*>(_Table);

                return _mm256_setr_epi32( //
                    _mm256_movemask_epi8(_mm256_load_si256(_Table_as_avx + 0)),
                    _mm256_movemask_epi8(_mm256_load_si256(_Table_as_avx + 1)),
                    _mm256_movemask_epi8(_mm256_load_si256(_Table_as_avx + 2)),
                    _mm256_movemask_epi8(_mm256_load_si256(_Table_as_avx + 3)),
                    _mm256_movemask_epi8(_mm256_load_si256(_Table_as_avx + 4)),
                    _mm256_movemask_epi8(_mm256_load_si256(_Table_as_avx + 5)),
                    _mm256_movemask_epi8(_mm256_load_si256(_Table_as_avx + 6)),
                    _mm256_movemask_epi8(_mm256_load_si256(_Table_as_avx + 7)));
            }

            template <class _Ty>
            __forceinline __m256i _Make_bitmap(const _Ty* const _Needle_ptr, const size_t _Needle_length) noexcept {
                if (_Needle_length <= 20) {
                    return _Make_bitmap_small(_Needle_ptr, _Needle_length);
                } else {
                    return _Make_bitmap_large(_Needle_ptr, _Needle_length);
                }
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        } // namespace _Bitmap_details

        namespace _Bitmap_impl {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            template <class _Ty>
            bool _Use_bitmap_scalar(const size_t _Count1, const size_t _Count2) noexcept {
                // Neon shuffle implementation is scalar for haystack < 16B.
                if (_Count1 * sizeof(_Ty) < 16) {
                    return true;
                }

                if constexpr (sizeof(_Ty) == 1) {
                    return _Count2 >= 16;
                } else if constexpr (sizeof(_Ty) == 2) {
                    if (_Count2 < 8) {
                        return false;
                    } else if (_Count2 < 16) {
                        return _Count1 >= 64;
                    } else {
                        return true;
                    }
                } else if constexpr (sizeof(_Ty) == 4) {
                    if (_Count2 < 4) {
                        return false;
                    } else if (_Count2 < 8) {
                        return _Count1 >= 24;
                    } else {
                        return true;
                    }
                } else {
                    return _Count2 >= 2;
                }
            }

            template <class _Ty>
            bool _Use_bitmap_neon(const size_t _Count1, const size_t _Count2) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    if (_Count1 < 32) {
                        return false;
                    } else if (_Count1 < 64) {
                        return _Count2 >= 24;
                    } else if (_Count1 < 128) {
                        return _Count2 >= 8;
                    } else {
                        return _Count2 >= 4;
                    }
                } else if constexpr (sizeof(_Ty) == 2) {
                    if (_Count1 < 32) {
                        return false;
                    } else if (_Count1 < 96) {
                        return _Count2 >= 8;
                    } else {
                        return _Count2 >= 4; // if these thresholds are adjusted, review test_gh_6342_find_first_of()
                    }
                } else if constexpr (sizeof(_Ty) == 4) {
                    if (_Count1 < 32) {
                        return false;
                    } else if (_Count1 < 64) {
                        return _Count2 >= 64;
                    } else if (_Count1 < 96) {
                        return _Count2 >= 8;
                    } else {
                        return _Count2 >= 4;
                    }
                } else {
                    return false;
                }
            }

            template <class _Ty, _Predicate _Pred>
            size_t _Impl_first_neon(
                const void* const _Haystack, const size_t _Haystack_length, const uint8x16x2_t _Bitmap) noexcept {
                const auto _Hay_ptr = static_cast<const _Ty*>(_Haystack);

                size_t _Ix            = 0;
                const size_t _Vec_end = _Haystack_length & ~size_t{15};
                for (; _Ix != _Vec_end; _Ix += 16) {
                    const auto _Eq = _Bitmap_details::_Do_bitmap(_Hay_ptr + _Ix, _Bitmap);

                    auto _Mask = _Finding::_Find_traits_1::_Mask_q(_Eq);
                    if constexpr (_Pred == _Predicate::_None_of) {
                        _Mask ^= 0xFFFF'FFFF'FFFF'FFFF;
                    }

                    if (_Mask != 0) {
                        return _Ix + _Finding::_Get_first_h_pos_q(_Mask);
                    }
                }

                if (_Ix != _Haystack_length) {
                    alignas(16) uint8_t _Bitmap_scalar_tail[32];
                    vst1q_u8(_Bitmap_scalar_tail, _Bitmap.val[0]);
                    vst1q_u8(_Bitmap_scalar_tail + 16, _Bitmap.val[1]);

                    do {
                        const _Ty _Val = _Hay_ptr[_Ix];

                        if constexpr (sizeof(_Val) > 1) {
                            if (_Val >= 256) {
                                if constexpr (_Pred == _Predicate::_Any_of) {
                                    continue;
                                } else {
                                    return _Ix;
                                }
                            }
                        }

                        const auto _Val_u8 = static_cast<uint8_t>(_Val);
                        const uint8_t _Hi  = static_cast<uint8_t>(_Val_u8 >> 3);
                        const uint8_t _Lo  = static_cast<uint8_t>(_Val_u8 & 0x7);
                        const bool _Hit    = ((_Bitmap_scalar_tail[_Hi] >> _Lo) & 0x1) != 0;

                        if constexpr (_Pred == _Predicate::_Any_of) {
                            if (_Hit) {
                                return _Ix;
                            }
                        } else {
                            if (!_Hit) {
                                return _Ix;
                            }
                        }
                    } while (++_Ix != _Haystack_length);
                }

                return static_cast<size_t>(-1);
            }

            template <class _Ty, _Predicate _Pred>
            size_t _Impl_last_neon(
                const void* const _Haystack, const size_t _Haystack_length, const uint8x16x2_t _Bitmap) noexcept {
                const auto _Hay_ptr = static_cast<const _Ty*>(_Haystack);

                size_t _Ix = _Haystack_length;
                while (_Ix >= 16) {
                    _Ix -= 16;
                    const auto _Eq = _Bitmap_details::_Do_bitmap(_Hay_ptr + _Ix, _Bitmap);

                    auto _Mask = _Finding::_Find_traits_1::_Mask_q(_Eq);
                    if constexpr (_Pred == _Predicate::_None_of) {
                        _Mask ^= 0xFFFF'FFFF'FFFF'FFFF;
                    }

                    if (_Mask != 0) {
                        return _Ix + _Finding::_Get_last_h_pos_q(_Mask);
                    }
                }

                if (_Ix != 0) {
                    alignas(16) uint8_t _Bitmap_scalar_tail[32];
                    vst1q_u8(_Bitmap_scalar_tail, _Bitmap.val[0]);
                    vst1q_u8(_Bitmap_scalar_tail + 16, _Bitmap.val[1]);

                    do {
                        --_Ix;
                        const _Ty _Val = _Hay_ptr[_Ix];

                        if constexpr (sizeof(_Val) > 1) {
                            if (_Val >= 256) {
                                if constexpr (_Pred == _Predicate::_Any_of) {
                                    continue;
                                } else {
                                    return _Ix;
                                }
                            }
                        }

                        const auto _Val_u8 = static_cast<uint8_t>(_Val);
                        const uint8_t _Hi  = static_cast<uint8_t>(_Val_u8 >> 3);
                        const uint8_t _Lo  = static_cast<uint8_t>(_Val_u8 & 0x7);
                        const bool _Hit    = ((_Bitmap_scalar_tail[_Hi] >> _Lo) & 0x1) != 0;

                        if constexpr (_Pred == _Predicate::_Any_of) {
                            if (_Hit) {
                                return _Ix;
                            }
                        } else {
                            if (!_Hit) {
                                return _Ix;
                            }
                        }
                    } while (_Ix != 0);
                }

                return static_cast<size_t>(-1);
            }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            template <class _Ty>
            bool _Use_bitmap_avx(const size_t _Count1, const size_t _Count2) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    if (_Count2 <= 16) {
                        return _Count1 > 1000;
                    } else if (_Count2 <= 48) {
                        return _Count1 > 80;
                    } else if (_Count2 <= 240) {
                        return _Count1 > 40;
                    } else if (_Count2 <= 1000) {
                        return _Count1 > 32;
                    } else {
                        return _Count1 > 16;
                    }
                } else if constexpr (sizeof(_Ty) == 2) {
                    if (_Count2 <= 8) {
                        return _Count1 > 128;
                    } else if (_Count2 <= 48) {
                        return _Count1 > 32;
                    } else if (_Count2 <= 72) {
                        return _Count1 > 24;
                    } else if (_Count2 <= 144) {
                        return _Count1 > 16;
                    } else {
                        return _Count1 > 8;
                    }
                } else if constexpr (sizeof(_Ty) == 4) {
                    if (_Count2 <= 8) {
                        return _Count1 > 64;
                    } else if (_Count2 <= 24) {
                        return _Count1 > 40;
                    } else if (_Count2 <= 44) {
                        return _Count1 > 24;
                    } else if (_Count2 <= 112) {
                        return _Count1 > 16;
                    } else {
                        return _Count1 > 8;
                    }
                } else if constexpr (sizeof(_Ty) == 8) {
                    if (_Count2 <= 8) {
                        return _Count1 > 40;
                    } else if (_Count2 <= 12) {
                        return _Count1 > 20;
                    } else if (_Count2 <= 48) {
                        return _Count1 > 16;
                    } else if (_Count2 <= 64) {
                        return _Count1 > 12;
                    } else if (_Count2 <= 192) {
                        return _Count1 > 8;
                    } else {
                        return _Count1 > 4;
                    }
                } else {
                    static_assert(false, "unexpected size");
                }
            }

            template <class _Ty>
            bool _Use_bitmap_scalar(const size_t _Count1, const size_t _Count2) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    if (_Count2 <= 32) {
                        return false;
                    } else if (_Count2 <= 48) {
                        return _Count1 > 416;
                    } else if (_Count2 <= 64) {
                        return _Count1 > 224;
                    } else if (_Count2 <= 80) {
                        return _Count1 > 128;
                    } else if (_Count2 <= 540) {
                        return _Count1 > 48;
                    } else {
                        return _Count1 > 32;
                    }
                } else if constexpr (sizeof(_Ty) == 2) {
                    if (_Count2 <= 8) {
                        return false;
                    } else if (_Count2 <= 80) {
                        return _Count1 > 16;
                    } else {
                        return _Count1 > 8;
                    }
                } else if constexpr (sizeof(_Ty) == 4) {
                    if (_Count2 <= 32) {
                        return false;
                    } else if (_Count2 <= 112) {
                        return _Count1 > 16;
                    } else {
                        return _Count1 > 8;
                    }
                } else if constexpr (sizeof(_Ty) == 8) {
                    if (_Count2 <= 16) {
                        return false;
                    } else if (_Count2 <= 32) {
                        return _Count1 > 16;
                    } else if (_Count2 <= 112) {
                        return _Count1 > 8;
                    } else {
                        return _Count1 > 4;
                    }
                } else {
                    static_assert(false, "unexpected size");
                }
            }

            // The bitmap takes time to setup (especially AVX2), but it's linear and fast (especially AVX2, again), so:
            //  - with a small amount of total iterations, the vectorized quadratic algorithm wins over bitmaps
            //  - with a small haystack, among bitmaps the scalar bitmap is preferred, even if AVX2 is available

            enum class _Strategy { _No_bitmap, _Scalar_bitmap, _Vector_bitmap };

            template <class _Ty>
            _Strategy _Pick_strategy(const size_t _Count1, const size_t _Count2, const bool _Use_avx2_) noexcept {
                if (_Use_avx2_ && _Count1 > 48) {
                    return _Use_bitmap_avx<_Ty>(_Count1, _Count2) ? _Strategy::_Vector_bitmap : _Strategy::_No_bitmap;
                } else {
                    return _Use_bitmap_scalar<_Ty>(_Count1, _Count2) ? _Strategy::_Scalar_bitmap
                                                                     : _Strategy::_No_bitmap;
                }
            }

            template <class _Ty>
            bool _Can_fit_256_bits_sse(const _Ty* _Needle_ptr, const size_t _Needle_length) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    return true;
                } else {
                    __m128i _Mask = _mm_undefined_si128();
                    if constexpr (sizeof(_Ty) == 2) {
                        _Mask = _mm_set1_epi16(static_cast<short>(0xFF00));
                    } else if constexpr (sizeof(_Ty) == 4) {
                        _Mask = _mm_set1_epi32(static_cast<int>(0xFFFF'FF00));
                    } else if constexpr (sizeof(_Ty) == 8) {
                        _Mask = _mm_set1_epi64x(static_cast<long long>(0xFFFF'FFFF'FFFF'FF00));
                    } else {
                        static_assert(false, "Unexpected size");
                    }

                    const size_t _Byte_size = _Needle_length * sizeof(_Ty);

                    constexpr size_t _Vec_size = sizeof(_Mask);
                    constexpr size_t _Vec_mask = _Vec_size - 1;
                    static_assert((_Vec_size & _Vec_mask) == 0);

                    const void* _Stop = _Needle_ptr;
                    _Advance_bytes(_Stop, _Byte_size & ~_Vec_mask);
                    for (; _Needle_ptr != _Stop; _Needle_ptr += _Vec_size / sizeof(_Ty)) {
                        const __m128i _Data = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Needle_ptr));
                        if (!_mm_testz_si128(_Mask, _Data)) {
                            return false;
                        }
                    }

                    _Advance_bytes(_Stop, _Byte_size & _Vec_mask);
                    for (; _Needle_ptr != _Stop; ++_Needle_ptr) {
                        if ((*_Needle_ptr & ~_Ty{0xFF}) != 0) {
                            return false;
                        }
                    }

                    return true;
                }
            }

            template <class _Ty, _Predicate _Pred>
            size_t _Impl_first_avx(const void* const _Haystack, const size_t _Haystack_length,
                const void* const _Needle, const size_t _Needle_length) noexcept {
                _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                const auto _Haystack_ptr = static_cast<const _Ty*>(_Haystack);
                const auto _Needle_ptr   = static_cast<const _Ty*>(_Needle);

                const __m256i _Bitmap = _Bitmap_details::_Make_bitmap(_Needle_ptr, _Needle_length);

                const size_t _Haystack_length_vec = _Haystack_length & ~size_t{7};
                for (size_t _Ix = 0; _Ix != _Haystack_length_vec; _Ix += 8) {
                    const __m256i _Data      = _Bitmap_details::_Load_avx_256_8(_Haystack_ptr + _Ix);
                    const __m256i _Mask_part = _Bitmap_details::_Bitmap_step(_Bitmap, _Data);
                    const __m256i _Mask_full = _Bitmap_details::_Mask_out_overflow<_Ty>(_Mask_part, _Data);
                    unsigned int _Bingo      = _mm256_movemask_ps(_mm256_castsi256_ps(_Mask_full));

                    if constexpr (_Pred == _Predicate::_None_of) {
                        _Bingo ^= 0xFF;
                    }

                    if (_Bingo != 0) {
                        return _Ix + _tzcnt_u32(_Bingo);
                    }
                }

                const size_t _Haystack_length_tail = _Haystack_length & 7;
                if (_Haystack_length_tail != 0) {
                    const unsigned int _Tail_bingo_mask = (1 << _Haystack_length_tail) - 1;
                    const auto _Last_ptr                = _Haystack_ptr + _Haystack_length_vec;
                    const __m256i _Data      = _Bitmap_details::_Load_avx_256_8_last(_Last_ptr, _Haystack_length_tail);
                    const __m256i _Mask_part = _Bitmap_details::_Bitmap_step(_Bitmap, _Data);
                    const __m256i _Mask_full = _Bitmap_details::_Mask_out_overflow<_Ty>(_Mask_part, _Data);
                    unsigned int _Bingo      = _mm256_movemask_ps(_mm256_castsi256_ps(_Mask_full)) & _Tail_bingo_mask;

                    if constexpr (_Pred == _Predicate::_None_of) {
                        _Bingo ^= _Tail_bingo_mask;
                    }

                    if (_Bingo != 0) {
                        return _Haystack_length_vec + _tzcnt_u32(_Bingo);
                    }
                }

                return static_cast<size_t>(-1);
            }

            template <class _Ty, _Predicate _Pred>
            size_t _Impl_last_avx(const void* const _Haystack, size_t _Haystack_length, const void* const _Needle,
                const size_t _Needle_length) noexcept {
                _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                const auto _Haystack_ptr = static_cast<const _Ty*>(_Haystack);
                const auto _Needle_ptr   = static_cast<const _Ty*>(_Needle);

                const __m256i _Bitmap = _Bitmap_details::_Make_bitmap(_Needle_ptr, _Needle_length);

                while (_Haystack_length >= 8) {
                    _Haystack_length -= 8;
                    const __m256i _Data      = _Bitmap_details::_Load_avx_256_8(_Haystack_ptr + _Haystack_length);
                    const __m256i _Mask_part = _Bitmap_details::_Bitmap_step(_Bitmap, _Data);
                    const __m256i _Mask_full = _Bitmap_details::_Mask_out_overflow<_Ty>(_Mask_part, _Data);
                    unsigned int _Bingo      = _mm256_movemask_ps(_mm256_castsi256_ps(_Mask_full));

                    if constexpr (_Pred == _Predicate::_None_of) {
                        _Bingo ^= 0xFF;
                    }

                    if (_Bingo != 0) {
                        return _Haystack_length + 31 - _lzcnt_u32(_Bingo);
                    }
                }

                const size_t _Haystack_length_tail = _Haystack_length & 7;
                if (_Haystack_length_tail != 0) {
                    const unsigned int _Tail_bingo_mask = (1 << _Haystack_length_tail) - 1;
                    const __m256i _Data = _Bitmap_details::_Load_avx_256_8_last(_Haystack_ptr, _Haystack_length_tail);
                    const __m256i _Mask_part = _Bitmap_details::_Bitmap_step(_Bitmap, _Data);
                    const __m256i _Mask_full = _Bitmap_details::_Mask_out_overflow<_Ty>(_Mask_part, _Data);
                    unsigned int _Bingo      = _mm256_movemask_ps(_mm256_castsi256_ps(_Mask_full)) & _Tail_bingo_mask;

                    if constexpr (_Pred == _Predicate::_None_of) {
                        _Bingo ^= _Tail_bingo_mask;
                    }

                    if (_Bingo != 0) {
                        return 31 - _lzcnt_u32(_Bingo);
                    }
                }

                return static_cast<size_t>(-1);
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

            // Scalar bitmap: bools, not really compressed to bits, for faster building and faster access.
            // For sizes above integers but fitting within cache, this approach wins.
            using _Scalar_table_t = bool[256];

            template <class _Ty>
            [[nodiscard]] bool _Build_scalar_table(
                const void* const _Needle, const size_t _Needle_length, _Scalar_table_t& _Table) noexcept {
                auto _Ptr       = static_cast<const _Ty*>(_Needle);
                const auto _End = _Ptr + _Needle_length;

                for (; _Ptr != _End; ++_Ptr) {
                    const _Ty _Val = *_Ptr;

                    if constexpr (sizeof(_Val) > 1) {
                        if (_Val >= 256) {
                            return false;
                        }
                    }

                    _Table[_Val] = true;
                }

                return true;
            }

#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
            template <class _Ty>
            void _Build_scalar_table_no_check(
                const void* const _Needle, const size_t _Needle_length, _Scalar_table_t& _Table) noexcept {
                auto _Ptr       = static_cast<const _Ty*>(_Needle);
                const auto _End = _Ptr + _Needle_length;

                for (; _Ptr != _End; ++_Ptr) {
                    _Table[*_Ptr] = true;
                }
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

            template <class _Ty, _Predicate _Pred>
            size_t _Impl_first_scalar(
                const void* const _Haystack, const size_t _Haystack_length, const _Scalar_table_t& _Table) noexcept {
                const auto _Haystack_ptr = static_cast<const _Ty*>(_Haystack);

                for (size_t _Ix = 0; _Ix != _Haystack_length; ++_Ix) {
                    const _Ty _Val = _Haystack_ptr[_Ix];

                    if constexpr (sizeof(_Val) > 1) {
                        if (_Val >= 256) {
                            if constexpr (_Pred == _Predicate::_Any_of) {
                                continue;
                            } else {
                                return _Ix;
                            }
                        }
                    }

                    if constexpr (_Pred == _Predicate::_Any_of) {
                        if (_Table[_Val]) {
                            return _Ix;
                        }
                    } else {
                        if (!_Table[_Val]) {
                            return _Ix;
                        }
                    }
                }

                return static_cast<size_t>(-1);
            }

            template <class _Ty, _Predicate _Pred>
            size_t _Impl_last_scalar(
                const void* const _Haystack, size_t _Haystack_length, const _Scalar_table_t& _Table) noexcept {
                const auto _Haystack_ptr = static_cast<const _Ty*>(_Haystack);

                while (_Haystack_length != 0) {
                    --_Haystack_length;

                    const _Ty _Val = _Haystack_ptr[_Haystack_length];

                    if constexpr (sizeof(_Val) > 1) {
                        if (_Val >= 256) {
                            if constexpr (_Pred == _Predicate::_Any_of) {
                                continue;
                            } else {
                                return _Haystack_length;
                            }
                        }
                    }

                    if constexpr (_Pred == _Predicate::_Any_of) {
                        if (_Table[_Val]) {
                            return _Haystack_length;
                        }
                    } else {
                        if (!_Table[_Val]) {
                            return _Haystack_length;
                        }
                    }
                }

                return static_cast<size_t>(-1);
            }
        } // namespace _Bitmap_impl

        namespace _First_of {
            template <class _Ty, _Predicate _Pred>
            const void* _Fallback(const void* _First1, const void* const _Last1, const void* const _First2,
                const void* const _Last2) noexcept {
                auto _Ptr_haystack           = static_cast<const _Ty*>(_First1);
                const auto _Ptr_haystack_end = static_cast<const _Ty*>(_Last1);
                const auto _Ptr_needle       = static_cast<const _Ty*>(_First2);
                const auto _Ptr_needle_end   = static_cast<const _Ty*>(_Last2);

                for (; _Ptr_haystack != _Ptr_haystack_end; ++_Ptr_haystack) {
                    if constexpr (_Pred == _Predicate::_Any_of) {
                        for (auto _Ptr = _Ptr_needle; _Ptr != _Ptr_needle_end; ++_Ptr) {
                            if (*_Ptr_haystack == *_Ptr) {
                                return _Ptr_haystack;
                            }
                        }
                    } else {
                        bool _Match = false;
                        for (auto _Ptr = _Ptr_needle; _Ptr != _Ptr_needle_end; ++_Ptr) {
                            if (*_Ptr_haystack == *_Ptr) {
                                _Match = true;
                                break;
                            }
                        }

                        if (!_Match) {
                            return _Ptr_haystack;
                        }
                    }
                }

                return _Ptr_haystack;
            }

#if defined(_M_ARM64) || defined(_M_ARM64EC)
            template <class _Ty>
            struct _Find_first_of_traits;

            template <>
            struct _Find_first_of_traits<uint8_t> : _Finding::_Find_traits_1 {
                using _Vec_t = uint8x16_t;

                static _Vec_t _Or(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                    return vorrq_u8(_Lhs, _Rhs);
                }

                static _Vec_t _And(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                    return vandq_u8(_Lhs, _Rhs);
                }

                template <size_t _Nx>
                static _Vec_t _Ext(const _Vec_t _Val) noexcept {
                    return vextq_u8(_Val, _Val, _Nx);
                }
            };

            template <>
            struct _Find_first_of_traits<uint16_t> : _Finding::_Find_traits_2 {
                using _Vec_t = uint16x8_t;

                static _Vec_t _Or(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                    return vorrq_u16(_Lhs, _Rhs);
                }

                static _Vec_t _And(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                    return vandq_u16(_Lhs, _Rhs);
                }

                template <size_t _Nx>
                static _Vec_t _Ext(const _Vec_t _Val) noexcept {
                    return vextq_u16(_Val, _Val, _Nx);
                }
            };

            template <>
            struct _Find_first_of_traits<uint32_t> : _Finding::_Find_traits_4 {
                using _Vec_t = uint32x4_t;

                static _Vec_t _Or(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                    return vorrq_u32(_Lhs, _Rhs);
                }

                static _Vec_t _And(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                    return vandq_u32(_Lhs, _Rhs);
                }

                template <size_t _Nx>
                static _Vec_t _Ext(const _Vec_t _Val) noexcept {
                    return vextq_u32(_Val, _Val, _Nx);
                }
            };

            template <>
            struct _Find_first_of_traits<uint64_t> : _Finding::_Find_traits_8 {
                using _Vec_t = uint64x2_t;

                static _Vec_t _Or(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                    return vorrq_u64(_Lhs, _Rhs);
                }

                static _Vec_t _And(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                    return vandq_u64(_Lhs, _Rhs);
                }

                template <size_t _Nx>
                static _Vec_t _Ext(const _Vec_t _Val) noexcept {
                    return vextq_u64(_Val, _Val, _Nx);
                }
            };

            template <class _Ty>
            using _Find_first_of_vec_t = _Find_first_of_traits<_Ty>::_Vec_t;

            template <class _Traits, size_t _Needle_length_el_magnitude, class _Ty>
            _Find_first_of_vec_t<_Ty> _Shuffle_step(
                const _Find_first_of_vec_t<_Ty> _Data1, const _Find_first_of_vec_t<_Ty> _Data2s0) noexcept {
                _Find_first_of_vec_t<_Ty> _Eq{};
                if constexpr (_Needle_length_el_magnitude >= 1) {
                    _Eq = _Traits::_Cmp_neon_q(_Data1, _Data2s0);
                    if constexpr (_Needle_length_el_magnitude >= 2) {
                        const auto _Data2s1 = _Traits::template _Ext<1>(_Data2s0);
                        _Eq                 = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s1));
                        if constexpr (sizeof(_Ty) != 8 && _Needle_length_el_magnitude >= 4) {
                            const auto _Data2s2 = _Traits::template _Ext<2>(_Data2s0);
                            _Eq                 = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s2));
                            const auto _Data2s3 = _Traits::template _Ext<3>(_Data2s0);
                            _Eq                 = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s3));
                            if constexpr (_Needle_length_el_magnitude >= 8) {
                                const auto _Data2s4 = _Traits::template _Ext<4>(_Data2s0);
                                _Eq                 = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s4));
                                const auto _Data2s5 = _Traits::template _Ext<5>(_Data2s0);
                                _Eq                 = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s5));
                                const auto _Data2s6 = _Traits::template _Ext<6>(_Data2s0);
                                _Eq                 = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s6));
                                const auto _Data2s7 = _Traits::template _Ext<7>(_Data2s0);
                                _Eq                 = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s7));
                                if constexpr (_Needle_length_el_magnitude >= 16) {
                                    const auto _Data2s8  = _Traits::template _Ext<8>(_Data2s0);
                                    _Eq                  = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s8));
                                    const auto _Data2s9  = _Traits::template _Ext<9>(_Data2s0);
                                    _Eq                  = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s9));
                                    const auto _Data2s10 = _Traits::template _Ext<10>(_Data2s0);
                                    _Eq                  = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s10));
                                    const auto _Data2s11 = _Traits::template _Ext<11>(_Data2s0);
                                    _Eq                  = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s11));
                                    const auto _Data2s12 = _Traits::template _Ext<12>(_Data2s0);
                                    _Eq                  = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s12));
                                    const auto _Data2s13 = _Traits::template _Ext<13>(_Data2s0);
                                    _Eq                  = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s13));
                                    const auto _Data2s14 = _Traits::template _Ext<14>(_Data2s0);
                                    _Eq                  = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s14));
                                    const auto _Data2s15 = _Traits::template _Ext<15>(_Data2s0);
                                    _Eq                  = _Traits::_Or(_Eq, _Traits::_Cmp_neon_q(_Data1, _Data2s15));
                                }
                            }
                        }
                    }
                }
                return _Eq;
            }

            template <class _Ty, _Predicate _Pred, size_t _Unrolled_tail_elems>
            const void* _Shuffle_impl(const void* _First1, const void* const _Last1, const void* const _First2,
                const void* const _Last2) noexcept {
                using _Traits = _Find_first_of_traits<_Ty>;

                constexpr size_t _Length_el = 16 / sizeof(_Ty);

                const void* _Stop1            = _First1;
                const size_t _Haystack_length = _Byte_length(_First1, _Last1);
                const size_t _Vec_bytes       = _Haystack_length & ~size_t{0xF};
                _Advance_bytes(_Stop1, _Vec_bytes);

                if (_First1 != _Stop1) {
                    const size_t _Needle_length = _Byte_length(_First2, _Last2);
                    const void* _Stop2          = _First2;
                    _Advance_bytes(_Stop2, _Needle_length & ~size_t{0xF});

                    // Set _Lanes to 1 when we have 0 tail elements,
                    // to stop the compiler from complaining about an empty array.
                    constexpr size_t _Lanes = _Unrolled_tail_elems == 0 ? 1 : _Unrolled_tail_elems;
                    _Find_first_of_vec_t<_Ty> _Needle_tail[_Lanes];

                    if constexpr (_Unrolled_tail_elems > 0) {
                        for (size_t _Lane = 0; _Lane < _Unrolled_tail_elems; ++_Lane) {
                            _Needle_tail[_Lane] = _Traits::_Set_neon_q(*(static_cast<const _Ty*>(_Stop2) + _Lane));
                        }
                    }

                    do {
                        const auto _Data1 = _Traits::_Load_q(_First1);

                        auto _Eq = _Traits::_Set_neon_q(0);

                        const void* _Ptr2 = _First2;
                        for (; _Ptr2 != _Stop2; _Advance_bytes(_Ptr2, 16)) {
                            const auto _Data2s0 = _Traits::_Load_q(_Ptr2);
                            _Eq = _Traits::_Or(_Eq, _Shuffle_step<_Traits, _Length_el, _Ty>(_Data1, _Data2s0));
                        }

                        if constexpr (_Unrolled_tail_elems > 0) {
                            // Unrolled tail.
                            for (size_t _Lane = 0; _Lane < _Unrolled_tail_elems; ++_Lane) {
                                const auto _Cmp = _Traits::_Cmp_neon_q(_Data1, _Needle_tail[_Lane]);
                                _Eq             = _Traits::_Or(_Eq, _Cmp);
                            }
                        }

                        // We unroll by a maximum of 4 (for 2-byte and 1-byte element types), so we need a non-unrolled
                        // tail loop.
                        if constexpr (_Unrolled_tail_elems == 4) {
                            _Advance_bytes(_Ptr2, sizeof(_Ty) * _Unrolled_tail_elems);

                            for (; _Ptr2 != _Last2; _Advance_bytes(_Ptr2, sizeof(_Ty))) {
                                const auto _Needle = _Traits::_Set_neon_q(*(static_cast<const _Ty*>(_Ptr2)));
                                const auto _Cmp    = _Traits::_Cmp_neon_q(_Data1, _Needle);
                                _Eq                = _Traits::_Or(_Eq, _Cmp);
                            }
                        }

                        uint64_t _Match = _Traits::_Mask_q(_Eq);
                        if constexpr (_Pred == _Predicate::_None_of) {
                            _Match ^= 0xFFFF'FFFF'FFFF'FFFF;
                        }

                        if (_Match != 0) {
                            const unsigned long _Offset = _Finding::_Get_first_h_pos_q(_Match);
                            _Advance_bytes(_First1, _Offset);
                            return _First1;
                        }

                        _Advance_bytes(_First1, 16);
                    } while (_First1 != _Stop1);
                }

                return _Fallback<_Ty, _Pred>(_First1, _Last1, _First2, _Last2);
            }

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE2
            template <class _Ty>
            struct _Find_first_of_traits_sve2;

            template <>
            struct _Find_first_of_traits_sve2<uint8_t> {
                static svuint8_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                    return svld1_u8(_Pred, static_cast<const uint8_t*>(_Ptr));
                }

                static svuint8_t _Loadrq(const svbool_t _Pred, const void* const _Ptr) noexcept {
                    return svld1rq_u8(_Pred, static_cast<const uint8_t*>(_Ptr));
                }

                static bool _Test_any(const svbool_t _Pred) noexcept {
                    return svptest_any(svptrue_b8(), _Pred);
                }

                static svuint8_t _Make_valid_needle(const svbool_t _Pred, const svuint8_t _Data) noexcept {
                    // Fill any inactive lanes of the needle with valid needle elements.
                    const auto _Broadcast = svdup_lane_u8(_Data, 0);
                    return svsel_u8(_Pred, _Data, _Broadcast);
                }

                // Assumes that needle (_Data2) contains valid needle elements across all lanes.
                static svbool_t _Match(const svbool_t _Pred, const svuint8_t _Data1, const svuint8_t _Data2) noexcept {
                    return svmatch_u8(_Pred, _Data1, _Data2);
                }

                static uint64_t _Get_first_h_pos(const svbool_t _Pred) noexcept {
                    return svcntp_b8(svptrue_b8(), svbrkb_z(svptrue_b8(), _Pred));
                }
            };

            template <>
            struct _Find_first_of_traits_sve2<uint16_t> {
                static svuint16_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                    return svld1_u16(_Pred, static_cast<const uint16_t*>(_Ptr));
                }

                static svuint16_t _Loadrq(const svbool_t _Pred, const void* const _Ptr) noexcept {
                    return svld1rq_u16(_Pred, static_cast<const uint16_t*>(_Ptr));
                }

                static bool _Test_any(const svbool_t _Pred) noexcept {
                    return svptest_any(svptrue_b16(), _Pred);
                }

                static svuint16_t _Make_valid_needle(const svbool_t _Pred, const svuint16_t _Data) noexcept {
                    // Fill any inactive lanes of the needle with valid needle elements.
                    const auto _Broadcast = svdup_lane_u16(_Data, 0);
                    return svsel_u16(_Pred, _Data, _Broadcast);
                }

                // Assumes that needle (_Data2) contains valid needle elements across all lanes.
                static svbool_t _Match(
                    const svbool_t _Pred, const svuint16_t _Data1, const svuint16_t _Data2) noexcept {
                    return svmatch_u16(_Pred, _Data1, _Data2);
                }

                static uint64_t _Get_first_h_pos(const svbool_t _Pred) noexcept {
                    return svcntp_b16(svptrue_b16(), svbrkb_z(svptrue_b16(), _Pred)) * 2;
                }
            };

            // IMPORTANT: __declspec(noinline) is necessary because any use of SVE intrinsics
            // will generate an SVE prologue outside of branches like `if (_Use_FEAT_SVE2())`.
            template <class _Ty>
            __declspec(noinline) const void* _Match_impl_sve2(const void* _First1, const void* const _Last1,
                const void* const _First2, const void* const _Last2) noexcept {
                using _Traits = _Find_first_of_traits_sve2<_Ty>;

                if (_First2 == _Last2) {
                    return _Last1;
                }

                const size_t _Sve_vl_bytes    = _Get_sve_vl_bytes();
                const void* _Stop1            = _First1;
                const size_t _Haystack_length = _Byte_length(_First1, _Last1);
                _Advance_bytes(_Stop1, _Haystack_length & ~(_Sve_vl_bytes - 1));

                constexpr size_t _Fixed_vl_bytes = 16;
                const void* _Stop2               = _First2;
                const size_t _Needle_length      = _Byte_length(_First2, _Last2);
                _Advance_bytes(_Stop2, _Needle_length & ~size_t{_Fixed_vl_bytes - 1});

                const auto _Needle_tail_bytes = static_cast<uint8_t>(_Needle_length & size_t{_Fixed_vl_bytes - 1});
                const bool _Have_needle_tail  = _Needle_tail_bytes != 0;

                const auto _True = svptrue_b8();
                svbool_t _Pred_needle_tail;
                // Specialize for SVE VL128, where we don't need to duplicate the predicate.
                if (_Sve_vl_bytes == _Fixed_vl_bytes) {
                    _Pred_needle_tail = svwhilelt_b8(0, _Needle_tail_bytes);
                } else {
                    const auto _Indices = svand_z(_True, svindex_u8(0, 1), svdup_n_u8(0xF));
                    _Pred_needle_tail   = svcmplt(_True, _Indices, svdup_n_u8(_Needle_tail_bytes));
                }

                const auto _Data2_tail_in = _Traits::_Loadrq(_Pred_needle_tail, _Stop2);
                const auto _Data2_tail    = _Traits::_Make_valid_needle(_Pred_needle_tail, _Data2_tail_in);

                // VLA, all-true predicated main haystack loop.
                for (; _First1 != _Stop1; _Advance_bytes(_First1, _Sve_vl_bytes)) {
                    const auto _Data1 = _Traits::_Load(_True, _First1);

                    // Fixed-width (128-bit), all-true predicated main needle loop.
                    auto _Match       = svpfalse();
                    const void* _Ptr2 = _First2;
                    for (; _Ptr2 != _Stop2; _Advance_bytes(_Ptr2, _Fixed_vl_bytes)) {
                        const auto _Data2     = _Traits::_Loadrq(_True, _Ptr2);
                        const auto _Sub_match = _Traits::_Match(_True, _Data1, _Data2);
                        _Match                = svorr_z(_True, _Sub_match, _Match);
                    }

                    // Needle predicated tail.
                    if (_Have_needle_tail) {
                        const auto _Sub_match = _Traits::_Match(_True, _Data1, _Data2_tail);
                        _Match                = svorr_z(_True, _Sub_match, _Match);
                    }

                    if (_Traits::_Test_any(_Match)) {
                        const uint64_t _Offset = _Traits::_Get_first_h_pos(_Match);
                        _Advance_bytes(_First1, _Offset);
                        return _First1;
                    }
                }

                // Haystack predicated tail.
                const auto _Haystack_tail_bytes = static_cast<uint8_t>(_Haystack_length & size_t{_Sve_vl_bytes - 1});
                if (_Haystack_tail_bytes != 0) {
                    const auto _Pred_haystack_tail = svwhilelt_b8(0, _Haystack_tail_bytes);
                    const auto _Data1_tail         = _Traits::_Load(_Pred_haystack_tail, _Stop1);

                    // Fixed-width (128-bit), all-true predicated main needle loop.
                    auto _Match       = svpfalse();
                    const void* _Ptr2 = _First2;
                    for (; _Ptr2 != _Stop2; _Advance_bytes(_Ptr2, _Fixed_vl_bytes)) {
                        const auto _Data2     = _Traits::_Loadrq(_True, _Ptr2);
                        const auto _Sub_match = _Traits::_Match(_Pred_haystack_tail, _Data1_tail, _Data2);
                        _Match                = svorr_z(_Pred_haystack_tail, _Sub_match, _Match);
                    }

                    // Needle predicated tail.
                    if (_Have_needle_tail) {
                        const auto _Sub_match = _Traits::_Match(_Pred_haystack_tail, _Data1_tail, _Data2_tail);
                        _Match                = svorr_z(_Pred_haystack_tail, _Sub_match, _Match);
                    }

                    if (_Traits::_Test_any(_Match)) {
                        const uint64_t _Offset = _Traits::_Get_first_h_pos(_Match);
                        _Advance_bytes(_First1, _Offset);
                        return _First1;
                    }
                }

                return _Last1;
            }
#endif // ^^^ defined(_M_ARM64) ^^^

            const void* _Fallback_find_not_2(const void* const _First1, const void* const _Last1,
                const void* const _First2, const void* const _Last2) noexcept {
                auto _Ptr_haystack           = static_cast<const uint16_t*>(_First1);
                const auto _Ptr_haystack_end = static_cast<const uint16_t*>(_Last1);

                for (; _Ptr_haystack != _Ptr_haystack_end; ++_Ptr_haystack) {
                    if (_Finding::_Find_impl<_Finding::_Find_traits_2, _Finding::_Predicate::_Equal>(
                            _First2, _Last2, *_Ptr_haystack)
                        == _Last2) {
                        return _Ptr_haystack;
                    }
                }

                return _Ptr_haystack;
            }

            template <class _Ty, _Predicate _Pred>
            const void* __stdcall _Shuffle_impl_dispatch(const void* const _First1, const void* const _Last1,
                const void* const _First2, const void* const _Last2) noexcept {

                const size_t _Needle_length       = _Byte_length(_First2, _Last2);
                const size_t _Needle_tail_length  = _Needle_length & 0xF;
                const size_t _Last_tail_length_el = _Needle_tail_length / sizeof(_Ty);

                if (_Last_tail_length_el == 0) {
                    return _Shuffle_impl<_Ty, _Pred, 0>(_First1, _Last1, _First2, _Last2);
                } else if (_Last_tail_length_el == 1) {
                    return _Shuffle_impl<_Ty, _Pred, 1>(_First1, _Last1, _First2, _Last2);
                } else if (_Last_tail_length_el == 2) {
                    if constexpr (sizeof(_Ty) <= 4) {
                        return _Shuffle_impl<_Ty, _Pred, 2>(_First1, _Last1, _First2, _Last2);
                    }
                } else if (_Last_tail_length_el == 3) {
                    if constexpr (sizeof(_Ty) <= 4) {
                        return _Shuffle_impl<_Ty, _Pred, 3>(_First1, _Last1, _First2, _Last2);
                    }
                } else if (_Last_tail_length_el >= 4) {
                    if constexpr (sizeof(_Ty) <= 2) {
                        return _Shuffle_impl<_Ty, _Pred, 4>(_First1, _Last1, _First2, _Last2);
                    }
                }

                _STL_UNREACHABLE;
            }

#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            template <class _Ty, _Predicate _Pred>
            const void* _Impl_pcmpestri(const void* _First1, const size_t _Haystack_length, const void* const _First2,
                const size_t _Needle_length) noexcept {
                constexpr int _Op_base =
                    (_Pred == _Predicate::_Any_of ? _SIDD_POSITIVE_POLARITY : _SIDD_MASKED_NEGATIVE_POLARITY)
                    | (sizeof(_Ty) == 1 ? _SIDD_UBYTE_OPS : _SIDD_UWORD_OPS) | _SIDD_CMP_EQUAL_ANY;
                constexpr int _Op           = _Op_base | _SIDD_LEAST_SIGNIFICANT;
                constexpr int _Part_size_el = sizeof(_Ty) == 1 ? 16 : 8;

                const void* _Stop_at = _First1;
                _Advance_bytes(_Stop_at, _Haystack_length & ~size_t{0xF});

                if (_Needle_length <= 16) {
                    // Special handling of small needle
                    // The generic branch could also be modified to handle it, but with slightly worse performance

                    const int _Needle_length_el = static_cast<int>(_Needle_length / sizeof(_Ty));

                    alignas(16) uint8_t _Tmp2[16];
                    memcpy(_Tmp2, _First2, _Needle_length);
                    const __m128i _Data2 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp2));

                    while (_First1 != _Stop_at) {
                        const __m128i _Data1 = _mm_loadu_si128(static_cast<const __m128i*>(_First1));
                        if (_mm_cmpestrc(_Data2, _Needle_length_el, _Data1, _Part_size_el, _Op)) {
                            const int _Pos = _mm_cmpestri(_Data2, _Needle_length_el, _Data1, _Part_size_el, _Op);
                            _Advance_bytes(_First1, _Pos * sizeof(_Ty));
                            return _First1;
                        }

                        _Advance_bytes(_First1, 16);
                    }

                    if (const size_t _Last_part_size = _Haystack_length & 0xF; _Last_part_size != 0) {
                        const int _Last_part_size_el = static_cast<int>(_Last_part_size / sizeof(_Ty));

                        alignas(16) uint8_t _Tmp1[16];
                        memcpy(_Tmp1, _First1, _Last_part_size);
                        const __m128i _Data1 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp1));

                        if (_mm_cmpestrc(_Data2, _Needle_length_el, _Data1, _Last_part_size_el, _Op)) {
                            const int _Pos = _mm_cmpestri(_Data2, _Needle_length_el, _Data1, _Last_part_size_el, _Op);
                            _Advance_bytes(_First1, _Pos * sizeof(_Ty));
                            return _First1;
                        }

                        _Advance_bytes(_First1, _Last_part_size);
                    }

                    return _First1;
                } else {
                    const void* _Last_needle = _First2;
                    _Advance_bytes(_Last_needle, _Needle_length & ~size_t{0xF});

                    const int _Last_needle_length = static_cast<int>(_Needle_length & 0xF);

                    alignas(16) uint8_t _Tmp2[16];
                    memcpy(_Tmp2, _Last_needle, _Last_needle_length);
                    const __m128i _Last_needle_val   = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp2));
                    const int _Last_needle_length_el = _Last_needle_length / sizeof(_Ty);

                    constexpr int _Not_found      = 16; // arbitrary value greater than any found value
#pragma warning(push)
#pragma warning(disable : 4324) // structure was padded due to alignment specifier
                    const auto _Test_whole_needle = [=](const __m128i _Data1, const int _Size1,
                                                        const int _Found_pos_init) noexcept {
                        if constexpr (_Pred == _Predicate::_Any_of) {
                            int _Found_pos = _Found_pos_init;

                            const auto _Step = [&_Found_pos](const __m128i _Data2, const int _Size2,
                                                   const __m128i _Data1, const int _Size1) noexcept {
                                if (_mm_cmpestrc(_Data2, _Size2, _Data1, _Size1, _Op)) {
                                    const int _Pos = _mm_cmpestri(_Data2, _Size2, _Data1, _Size1, _Op);
                                    if (_Pos < _Found_pos) {
                                        _Found_pos = _Pos;
                                    }
                                }
                            };

                            const void* _Cur_needle = _First2;
                            do {
                                const __m128i _Data2 = _mm_loadu_si128(static_cast<const __m128i*>(_Cur_needle));
                                _Step(_Data2, _Part_size_el, _Data1, _Size1);
                                _Advance_bytes(_Cur_needle, 16);
                            } while (_Cur_needle != _Last_needle);

                            if (_Last_needle_length_el != 0) {
                                _Step(_Last_needle_val, _Last_needle_length_el, _Data1, _Size1);
                            }

                            return _Found_pos;
                        } else {
                            constexpr int _Op_mask = _Op_base | _SIDD_BIT_MASK;

                            const void* _Cur_needle = _First2;

                            const __m128i _Data2_first = _mm_loadu_si128(static_cast<const __m128i*>(_Cur_needle));

                            __m128i _Found = _mm_cmpestrm(_Data2_first, _Part_size_el, _Data1, _Size1, _Op_mask);
                            _Advance_bytes(_Cur_needle, 16);

                            while (_Cur_needle != _Last_needle) {
                                const __m128i _Data2 = _mm_loadu_si128(static_cast<const __m128i*>(_Cur_needle));
                                const __m128i _Found_part =
                                    _mm_cmpestrm(_Data2, _Part_size_el, _Data1, _Size1, _Op_mask);
                                _Found = _mm_and_si128(_Found, _Found_part);
                                _Advance_bytes(_Cur_needle, 16);
                            }

                            if (_Last_needle_length_el != 0) {
                                const __m128i _Found_part =
                                    _mm_cmpestrm(_Last_needle_val, _Last_needle_length_el, _Data1, _Size1, _Op_mask);
                                _Found = _mm_and_si128(_Found, _Found_part);
                            }

                            const unsigned int _Bingo = _mm_cvtsi128_si32(_Found);
                            int _Found_pos            = _Found_pos_init;

                            if (_Bingo != 0) {
                                unsigned long _Tmp;
                                // CodeQL [SM02313] _Tmp is always initialized: we just tested `if (_Bingo != 0)`.
                                _BitScanForward(&_Tmp, _Bingo);
                                if (_Found_pos > static_cast<int>(_Tmp)) {
                                    _Found_pos = static_cast<int>(_Tmp);
                                }
                            }

                            return _Found_pos;
                        }
                    };
#pragma warning(pop)

                    while (_First1 != _Stop_at) {
                        const int _Found_pos = _Test_whole_needle(
                            _mm_loadu_si128(static_cast<const __m128i*>(_First1)), _Part_size_el, _Not_found);

                        if (_Found_pos != _Not_found) {
                            _Advance_bytes(_First1, _Found_pos * sizeof(_Ty));
                            return _First1;
                        }

                        _Advance_bytes(_First1, 16);
                    }

                    if (const size_t _Last_part_size = _Haystack_length & 0xF; _Last_part_size != 0) {
                        const int _Last_part_size_el = static_cast<int>(_Last_part_size / sizeof(_Ty));

                        alignas(16) uint8_t _Tmp1[16];
                        memcpy(_Tmp1, _First1, _Last_part_size);
                        const __m128i _Data1 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp1));

                        const int _Found_pos = _Test_whole_needle(_Data1, _Last_part_size_el, _Last_part_size_el);

                        _Advance_bytes(_First1, _Found_pos * sizeof(_Ty));
                    }

                    return _First1;
                }
            }

            template <class _Ty>
            struct _Find_first_of_traits;

            template <>
            struct _Find_first_of_traits<uint8_t> : _Finding::_Find_traits_1 {};

            template <>
            struct _Find_first_of_traits<uint16_t> : _Finding::_Find_traits_2 {};

            template <>
            struct _Find_first_of_traits<uint32_t> : _Finding::_Find_traits_4 {
                template <size_t _Amount>
                static __m256i _Spread_avx(__m256i _Val, const size_t _Needle_length_el) noexcept {
                    if constexpr (_Amount == 0) {
                        return _mm256_undefined_si256();
                    } else if constexpr (_Amount == 1) {
                        return _mm256_broadcastd_epi32(_mm256_castsi256_si128(_Val));
                    } else if constexpr (_Amount == 2) {
                        return _mm256_broadcastq_epi64(_mm256_castsi256_si128(_Val));
                    } else if constexpr (_Amount == 4) {
                        if (_Needle_length_el < 4) {
                            _Val = _mm256_shuffle_epi32(_Val, _MM_SHUFFLE(0, 2, 1, 0));
                        }

                        return _mm256_permute4x64_epi64(_Val, _MM_SHUFFLE(1, 0, 1, 0));
                    } else if constexpr (_Amount == 8) {
                        if (_Needle_length_el < 8) {
                            const __m256i _Mask = _Avx2_tail_mask_32(_Needle_length_el * 4);
                            // zero unused elements in sequential permutation mask, so will be filled by 1st
                            const __m256i _Perm = _mm256_and_si256(_mm256_set_epi32(7, 6, 5, 4, 3, 2, 1, 0), _Mask);
                            _Val                = _mm256_permutevar8x32_epi32(_Val, _Perm);
                        }

                        return _Val;
                    } else {
                        static_assert(false, "Unexpected amount");
                    }
                }

                template <size_t _Amount>
                static __m256i _Shuffle_avx(const __m256i _Val) noexcept {
                    if constexpr (_Amount == 1) {
                        return _mm256_shuffle_epi32(_Val, _MM_SHUFFLE(2, 3, 0, 1));
                    } else if constexpr (_Amount == 2) {
                        return _mm256_shuffle_epi32(_Val, _MM_SHUFFLE(1, 0, 3, 2));
                    } else if constexpr (_Amount == 4) {
                        return _mm256_permute4x64_epi64(_Val, _MM_SHUFFLE(1, 0, 3, 2));
                    } else {
                        static_assert(false, "Unexpected amount");
                    }
                }
            };

            template <>
            struct _Find_first_of_traits<uint64_t> : _Finding::_Find_traits_8 {
                template <size_t _Amount>
                static __m256i _Spread_avx(const __m256i _Val, const size_t _Needle_length_el) noexcept {
                    if constexpr (_Amount == 0) {
                        return _mm256_undefined_si256();
                    } else if constexpr (_Amount == 1) {
                        return _mm256_broadcastq_epi64(_mm256_castsi256_si128(_Val));
                    } else if constexpr (_Amount == 2) {
                        return _mm256_permute4x64_epi64(_Val, _MM_SHUFFLE(1, 0, 1, 0));
                    } else if constexpr (_Amount == 4) {
                        if (_Needle_length_el < 4) {
                            return _mm256_permute4x64_epi64(_Val, _MM_SHUFFLE(0, 2, 1, 0));
                        }

                        return _Val;
                    } else {
                        static_assert(false, "Unexpected amount");
                    }
                }

                template <size_t _Amount>
                static __m256i _Shuffle_avx(const __m256i _Val) noexcept {
                    if constexpr (_Amount == 1) {
                        return _mm256_shuffle_epi32(_Val, _MM_SHUFFLE(1, 0, 3, 2));
                    } else if constexpr (_Amount == 2) {
                        return _mm256_permute4x64_epi64(_Val, _MM_SHUFFLE(1, 0, 3, 2));
                    } else {
                        static_assert(false, "Unexpected amount");
                    }
                }
            };

            template <class _Traits, size_t _Needle_length_el_magnitude>
            __m256i _Shuffle_step(const __m256i _Data1, const __m256i _Data2s0) noexcept {
                __m256i _Eq = _mm256_setzero_si256();
                if constexpr (_Needle_length_el_magnitude >= 1) {
                    _Eq = _Traits::_Cmp_avx(_Data1, _Data2s0);
                    if constexpr (_Needle_length_el_magnitude >= 2) {
                        const __m256i _Data2s1 = _Traits::template _Shuffle_avx<1>(_Data2s0);
                        _Eq                    = _mm256_or_si256(_Eq, _Traits::_Cmp_avx(_Data1, _Data2s1));
                        if constexpr (_Needle_length_el_magnitude >= 4) {
                            const __m256i _Data2s2 = _Traits::template _Shuffle_avx<2>(_Data2s0);
                            _Eq                    = _mm256_or_si256(_Eq, _Traits::_Cmp_avx(_Data1, _Data2s2));
                            const __m256i _Data2s3 = _Traits::template _Shuffle_avx<1>(_Data2s2);
                            _Eq                    = _mm256_or_si256(_Eq, _Traits::_Cmp_avx(_Data1, _Data2s3));
                            if constexpr (_Needle_length_el_magnitude >= 8) {
                                const __m256i _Data2s4 = _Traits::template _Shuffle_avx<4>(_Data2s0);
                                _Eq                    = _mm256_or_si256(_Eq, _Traits::_Cmp_avx(_Data1, _Data2s4));
                                const __m256i _Data2s5 = _Traits::template _Shuffle_avx<1>(_Data2s4);
                                _Eq                    = _mm256_or_si256(_Eq, _Traits::_Cmp_avx(_Data1, _Data2s5));
                                const __m256i _Data2s6 = _Traits::template _Shuffle_avx<2>(_Data2s4);
                                _Eq                    = _mm256_or_si256(_Eq, _Traits::_Cmp_avx(_Data1, _Data2s6));
                                const __m256i _Data2s7 = _Traits::template _Shuffle_avx<1>(_Data2s6);
                                _Eq                    = _mm256_or_si256(_Eq, _Traits::_Cmp_avx(_Data1, _Data2s7));
                            }
                        }
                    }
                }
                return _Eq;
            }

            template <class _Ty, bool _Large, size_t _Last2_length_el_magnitude>
            const void* _Shuffle_impl(const void* _First1, const size_t _Haystack_length, const void* const _First2,
                const void* const _Stop2, const size_t _Last2_length_el) noexcept {
                using _Traits               = _Find_first_of_traits<_Ty>;
                constexpr size_t _Length_el = 32 / sizeof(_Ty);

                const __m256i _Last2val = _mm256_maskload_epi32(
                    reinterpret_cast<const int*>(_Stop2), _Avx2_tail_mask_32(_Last2_length_el * sizeof(_Ty)));
                const __m256i _Last2s0 =
                    _Traits::template _Spread_avx<_Last2_length_el_magnitude>(_Last2val, _Last2_length_el);

                const void* _Stop1 = _First1;
                _Advance_bytes(_Stop1, _Haystack_length & ~size_t{0x1F});

                for (; _First1 != _Stop1; _Advance_bytes(_First1, 32)) {
                    const __m256i _Data1 = _mm256_loadu_si256(static_cast<const __m256i*>(_First1));
                    __m256i _Eq          = _Shuffle_step<_Traits, _Last2_length_el_magnitude>(_Data1, _Last2s0);

                    if constexpr (_Large) {
                        for (const void* _Ptr2 = _First2; _Ptr2 != _Stop2; _Advance_bytes(_Ptr2, 32)) {
                            const __m256i _Data2s0 = _mm256_loadu_si256(static_cast<const __m256i*>(_Ptr2));
                            _Eq = _mm256_or_si256(_Eq, _Shuffle_step<_Traits, _Length_el>(_Data1, _Data2s0));
                        }
                    }

                    if (const uint32_t _Bingo = _mm256_movemask_epi8(_Eq); _Bingo != 0) {
                        const unsigned long _Offset = _tzcnt_u32(_Bingo);
                        _Advance_bytes(_First1, _Offset);
                        return _First1;
                    }
                }

                if (const size_t _Haystack_tail_length = _Haystack_length & 0x1C; _Haystack_tail_length != 0) {
                    const __m256i _Tail_mask = _Avx2_tail_mask_32(_Haystack_tail_length);
                    const __m256i _Data1     = _mm256_maskload_epi32(static_cast<const int*>(_First1), _Tail_mask);
                    __m256i _Eq              = _Shuffle_step<_Traits, _Last2_length_el_magnitude>(_Data1, _Last2s0);

                    if constexpr (_Large) {
                        for (const void* _Ptr2 = _First2; _Ptr2 != _Stop2; _Advance_bytes(_Ptr2, 32)) {
                            const __m256i _Data2s0 = _mm256_loadu_si256(static_cast<const __m256i*>(_Ptr2));
                            _Eq = _mm256_or_si256(_Eq, _Shuffle_step<_Traits, _Length_el>(_Data1, _Data2s0));
                        }
                    }

                    if (const uint32_t _Bingo = _mm256_movemask_epi8(_mm256_and_si256(_Eq, _Tail_mask)); _Bingo != 0) {
                        const unsigned long _Offset = _tzcnt_u32(_Bingo);
                        _Advance_bytes(_First1, _Offset);
                        return _First1;
                    }

                    _Advance_bytes(_First1, _Haystack_tail_length);
                }

                return _First1;
            }

            template <class _Ty, bool _Large>
            const void* _Shuffle_impl_dispatch_magnitude(const void* const _First1, const size_t _Haystack_length,
                const void* const _First2, const void* const _Stop2, const size_t _Last2_length_el) noexcept {
                if (_Last2_length_el == 0) {
                    return _Shuffle_impl<_Ty, _Large, 0>(_First1, _Haystack_length, _First2, _Stop2, _Last2_length_el);
                } else if (_Last2_length_el == 1) {
                    return _Shuffle_impl<_Ty, _Large, 1>(_First1, _Haystack_length, _First2, _Stop2, _Last2_length_el);
                } else if (_Last2_length_el == 2) {
                    return _Shuffle_impl<_Ty, _Large, 2>(_First1, _Haystack_length, _First2, _Stop2, _Last2_length_el);
                } else if (_Last2_length_el <= 4) {
                    return _Shuffle_impl<_Ty, _Large, 4>(_First1, _Haystack_length, _First2, _Stop2, _Last2_length_el);
                } else if (_Last2_length_el <= 8) {
                    if constexpr (sizeof(_Ty) == 4) {
                        return _Shuffle_impl<_Ty, _Large, 8>(
                            _First1, _Haystack_length, _First2, _Stop2, _Last2_length_el);
                    }
                }

                _STL_UNREACHABLE;
            }

            template <class _Ty>
            const void* _Impl_4_8(const void* const _First1, const size_t _Haystack_length, const void* const _First2,
                const size_t _Needle_length) noexcept {
                _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                const size_t _Last_needle_length    = _Needle_length & 0x1F;
                const size_t _Last_needle_length_el = _Last_needle_length / sizeof(_Ty);

                if (const size_t _Needle_length_large = _Needle_length & ~size_t{0x1F}; _Needle_length_large != 0) {
                    const void* _Stop2 = _First2;
                    _Advance_bytes(_Stop2, _Needle_length_large);
                    return _Shuffle_impl_dispatch_magnitude<_Ty, true>(
                        _First1, _Haystack_length, _First2, _Stop2, _Last_needle_length_el);
                } else {
                    return _Shuffle_impl_dispatch_magnitude<_Ty, false>(
                        _First1, _Haystack_length, _First2, _First2, _Last_needle_length_el);
                }
            }

            template <class _Ty, _Predicate _Pred>
            const void* _Impl_needle_4_or_less(const void* _First1, size_t _Haystack_length, const void* const _First2,
                const size_t _Needle_length) noexcept {
                using _Traits   = _Find_first_of_traits<_Ty>;
                const auto _Val = reinterpret_cast<const _Ty*>(_First2);

                if (const size_t _Avx_size = _Haystack_length & ~size_t{0x1F}; _Avx_size != 0 && _Use_avx2()) {
                    _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                    const __m256i _Comparand0 = _Traits::_Set_avx(_Val[0]);
                    const __m256i _Comparand1 = _Traits::_Set_avx(_Val[_Needle_length > 1 * sizeof(_Ty) ? 1 : 0]);
                    const __m256i _Comparand2 = _Traits::_Set_avx(_Val[_Needle_length > 2 * sizeof(_Ty) ? 2 : 0]);
                    const __m256i _Comparand3 = _Traits::_Set_avx(_Val[_Needle_length > 3 * sizeof(_Ty) ? 3 : 0]);
                    const void* _Stop_at      = _First1;
                    _Advance_bytes(_Stop_at, _Avx_size);

                    do {
                        const __m256i _Data = _mm256_loadu_si256(static_cast<const __m256i*>(_First1));
                        __m256i _Cmp        = _Traits::_Cmp_avx(_Data, _Comparand0);
                        _Cmp                = _mm256_or_si256(_Cmp, _Traits::_Cmp_avx(_Data, _Comparand1));
                        _Cmp                = _mm256_or_si256(_Cmp, _Traits::_Cmp_avx(_Data, _Comparand2));
                        _Cmp                = _mm256_or_si256(_Cmp, _Traits::_Cmp_avx(_Data, _Comparand3));
                        unsigned int _Bingo = _mm256_movemask_epi8(_Cmp);

                        if constexpr (_Pred == _Predicate::_None_of) {
                            _Bingo ^= 0xFFFF'FFFF;
                        }

                        if (_Bingo != 0) {
                            const unsigned long _Offset = _tzcnt_u32(_Bingo);
                            _Advance_bytes(_First1, _Offset);
                            return _First1;
                        }

                        _Advance_bytes(_First1, 32);
                    } while (_First1 != _Stop_at);

                    if (const size_t _Avx_tail_size = _Haystack_length & 0x1C; _Avx_tail_size != 0) {
                        const __m256i _Tail_mask = _Avx2_tail_mask_32(_Avx_tail_size);
                        const __m256i _Data      = _mm256_maskload_epi32(static_cast<const int*>(_First1), _Tail_mask);
                        __m256i _Cmp             = _Traits::_Cmp_avx(_Data, _Comparand0);
                        _Cmp                     = _mm256_or_si256(_Cmp, _Traits::_Cmp_avx(_Data, _Comparand1));
                        _Cmp                     = _mm256_or_si256(_Cmp, _Traits::_Cmp_avx(_Data, _Comparand2));
                        _Cmp                     = _mm256_or_si256(_Cmp, _Traits::_Cmp_avx(_Data, _Comparand3));
                        unsigned int _Bingo      = _mm256_movemask_epi8(_mm256_and_si256(_Cmp, _Tail_mask));

                        if constexpr (_Pred == _Predicate::_None_of) {
                            _Bingo ^= (1 << _Avx_tail_size) - 1;
                        }

                        if (_Bingo != 0) {
                            const unsigned long _Offset = _tzcnt_u32(_Bingo);
                            _Advance_bytes(_First1, _Offset);
                            return _First1;
                        }

                        _Advance_bytes(_First1, _Avx_tail_size);
                    }

                    if constexpr (sizeof(_Ty) >= 4) {
                        return _First1;
                    } else {
                        _Haystack_length &= 0x3;
                    }
                } else if (const size_t _Sse_size = _Haystack_length & ~size_t{0xF}; _Sse_size != 0 && _Use_sse42()) {
                    const __m128i _Comparand0 = _Traits::_Set_sse(_Val[0]);
                    const __m128i _Comparand1 = _Traits::_Set_sse(_Val[_Needle_length > 1 * sizeof(_Ty) ? 1 : 0]);
                    const __m128i _Comparand2 = _Traits::_Set_sse(_Val[_Needle_length > 2 * sizeof(_Ty) ? 2 : 0]);
                    const __m128i _Comparand3 = _Traits::_Set_sse(_Val[_Needle_length > 3 * sizeof(_Ty) ? 3 : 0]);
                    const void* _Stop_at      = _First1;
                    _Advance_bytes(_Stop_at, _Sse_size);

                    do {
                        const __m128i _Data = _mm_loadu_si128(static_cast<const __m128i*>(_First1));
                        __m128i _Cmp        = _Traits::_Cmp_sse(_Data, _Comparand0);
                        _Cmp                = _mm_or_si128(_Cmp, _Traits::_Cmp_sse(_Data, _Comparand1));
                        _Cmp                = _mm_or_si128(_Cmp, _Traits::_Cmp_sse(_Data, _Comparand2));
                        _Cmp                = _mm_or_si128(_Cmp, _Traits::_Cmp_sse(_Data, _Comparand3));
                        unsigned int _Bingo = _mm_movemask_epi8(_Cmp);

                        if constexpr (_Pred == _Predicate::_None_of) {
                            _Bingo ^= 0xFFFF;
                        }

                        if (_Bingo != 0) {
                            unsigned long _Offset;
                            // CodeQL [SM02313] _Offset is always initialized: we just tested `if (_Bingo != 0)`.
                            _BitScanForward(&_Offset, _Bingo);
                            _Advance_bytes(_First1, _Offset);
                            return _First1;
                        }

                        _Advance_bytes(_First1, 16);
                    } while (_First1 != _Stop_at);

                    _Haystack_length &= 0xF;
                }

                const void* _Last1 = _First1;
                _Advance_bytes(_Last1, _Haystack_length);
                const void* _Last2 = _First2;
                _Advance_bytes(_Last2, _Needle_length);
                return _Fallback<_Ty, _Pred>(_First1, _Last1, _First2, _Last2);
            }

#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

            template <class _Ty>
            const void* __stdcall _Dispatch_ptr(const void* const _First1, const void* const _Last1,
                const void* const _First2, const void* const _Last2) noexcept {
#if defined(_M_ARM64) // not ARM64EC, which lacks SVE2
                if constexpr (sizeof(_Ty) <= 2) {
                    if (_Use_FEAT_SVE2()) {
                        return _Match_impl_sve2<_Ty>(_First1, _Last1, _First2, _Last2);
                    }
                }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
                return _Shuffle_impl_dispatch<_Ty, _Predicate::_Any_of>(_First1, _Last1, _First2, _Last2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
                const auto _Needle_length = _Byte_length(_First2, _Last2);
                if (_Needle_length <= 4 * sizeof(_Ty) && _Needle_length != 0) {
                    return _Impl_needle_4_or_less<_Ty, _Predicate::_Any_of>(
                        _First1, _Byte_length(_First1, _Last1), _First2, _Needle_length);
                }

                if constexpr (sizeof(_Ty) <= 2) {
                    if (_Use_sse42()) {
                        return _Impl_pcmpestri<_Ty, _Predicate::_Any_of>(
                            _First1, _Byte_length(_First1, _Last1), _First2, _Needle_length);
                    }
                } else {
                    if (_Use_avx2()) {
                        return _Impl_4_8<_Ty>(_First1, _Byte_length(_First1, _Last1), _First2, _Needle_length);
                    }
                }

                return _Fallback<_Ty, _Predicate::_Any_of>(_First1, _Last1, _First2, _Last2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
            }

            template <class _Ty>
            size_t _Pos_from_ptr(
                const void* const _Result, const void* const _First1, const void* const _Last1) noexcept {
                if (_Result != _Last1) {
                    return _Byte_length(_First1, _Result) / sizeof(_Ty);
                } else {
                    return static_cast<size_t>(-1);
                }
            }

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE2
            template <class _Ty>
            bool _Use_sve2_match(const size_t _Count1, const size_t _Count2) noexcept {
                if constexpr (sizeof(_Ty) == 1) {
                    if (_Count1 <= 64) {
                        return true;
                    }

                    if (_Count2 < 4) {
                        return false;
                    }

                    if (_Count1 <= 96) {
                        return true;
                    } else if (_Count1 <= 128) {
                        return _Count2 <= 256;
                    } else if (_Count1 <= 192) {
                        return _Count2 <= 128;
                    } else if (_Count1 <= 256) {
                        return _Count2 <= 96;
                    } else if (_Count1 <= 512) {
                        return _Count2 <= 48;
                    } else if (_Count1 <= 1024) {
                        return _Count2 <= 32;
                    } else {
                        return _Count2 <= 16;
                    }
                } else {
                    static_assert(sizeof(_Ty) == 2);

                    if (_Count1 <= 32) {
                        return true;
                    }

                    if (_Count2 < 4) {
                        return false;
                    }

                    if (_Count1 <= 48) {
                        return _Count2 <= 256;
                    } else if (_Count1 <= 64) {
                        return _Count2 <= 96;
                    } else if (_Count1 <= 96) {
                        return _Count2 <= 56;
                    } else if (_Count1 <= 128) {
                        return _Count2 <= 32;
                    } else if (_Count1 <= 512) {
                        return _Count2 <= 16;
                    } else {
                        return _Count2 <= 8;
                    }
                }
            }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
            template <class _Ty, _Predicate _Pred>
            size_t _Dispatch_pos_neon(const void* const _First1, const size_t _Count1, const void* const _First2,
                const size_t _Count2) noexcept {
                using namespace _Bitmap_impl;

                if (_Use_bitmap_neon<_Ty>(_Count1, _Count2)) {
                    if constexpr (sizeof(_Ty) < 8) {
                        uint8x16x2_t _Bitmap;
                        if (_Bitmap_details::_Make_bitmap<_Ty>(_First2, _Count2, _Bitmap)) {
                            return _Impl_first_neon<_Ty, _Pred>(_First1, _Count1, _Bitmap);
                        }
                    }
                } else if (_Use_bitmap_scalar<_Ty>(_Count1, _Count2)) {
                    _Scalar_table_t _Table = {};
                    if (_Build_scalar_table<_Ty>(_First2, _Count2, _Table)) {
                        return _Impl_first_scalar<_Ty, _Pred>(_First1, _Count1, _Table);
                    }
                }

                const void* const _Last1 = static_cast<const _Ty*>(_First1) + _Count1;
                const void* const _Last2 = static_cast<const _Ty*>(_First2) + _Count2;

                // For _None_of, it can be faster to Find Haystack elements in Needle for longer Needles or
                // non-vectorized Haystack lengths.
                if constexpr (_Pred == _Predicate::_None_of && sizeof(_Ty) >= 2) {
                    static_assert(sizeof(_Ty) == 2);

                    // Heuristic of Haystack smaller than Neon width, or Needle at least twice the Neon width.
                    if (_Count1 * sizeof(_Ty) < 16 || _Count2 * sizeof(_Ty) >= 32) {
                        return _Pos_from_ptr<_Ty>(
                            _Fallback_find_not_2(_First1, _Last1, _First2, _Last2), _First1, _Last1);
                    }
                }

                return _Pos_from_ptr<_Ty>(
                    _Shuffle_impl_dispatch<_Ty, _Pred>(_First1, _Last1, _First2, _Last2), _First1, _Last1);
            }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            template <class _Ty, _Predicate _Pred>
            size_t _Dispatch_pos_sse_1_2(const void* const _First1, const size_t _Count1, const void* const _First2,
                const size_t _Count2) noexcept {
                using namespace _Bitmap_impl;

                const _Strategy _Strat = _Pick_strategy<_Ty>(_Count1, _Count2, _Use_avx2());

                if (_Strat == _Strategy::_Vector_bitmap) {
                    if (_Can_fit_256_bits_sse(static_cast<const _Ty*>(_First2), _Count2)) {
                        return _Impl_first_avx<_Ty, _Pred>(_First1, _Count1, _First2, _Count2);
                    }
                } else if (_Strat == _Strategy::_Scalar_bitmap) {
                    if (_Can_fit_256_bits_sse(static_cast<const _Ty*>(_First2), _Count2)) {
                        alignas(32) _Scalar_table_t _Table = {};
                        _Build_scalar_table_no_check<_Ty>(_First2, _Count2, _Table);
                        return _Impl_first_scalar<_Ty, _Pred>(_First1, _Count1, _Table);
                    }
                }

                const void* const _Last1   = static_cast<const _Ty*>(_First1) + _Count1;
                const size_t _Size_bytes_1 = _Count1 * sizeof(_Ty);
                const size_t _Size_bytes_2 = _Count2 * sizeof(_Ty);

                return _Pos_from_ptr<_Ty>(
                    _Impl_pcmpestri<_Ty, _Pred>(_First1, _Size_bytes_1, _First2, _Size_bytes_2), _First1, _Last1);
            }

            template <class _Ty>
            size_t _Dispatch_pos_avx_4_8(const void* const _First1, const size_t _Count1, const void* const _First2,
                const size_t _Count2) noexcept {
                using namespace _Bitmap_impl;

                const auto _Strat = _Pick_strategy<_Ty>(_Count1, _Count2, true);

                if (_Strat == _Strategy::_Vector_bitmap) {
                    if (_Can_fit_256_bits_sse(static_cast<const _Ty*>(_First2), _Count2)) {
                        return _Impl_first_avx<_Ty, _Predicate::_Any_of>(_First1, _Count1, _First2, _Count2);
                    }
                } else if (_Strat == _Strategy::_Scalar_bitmap) {
                    if (_Can_fit_256_bits_sse(static_cast<const _Ty*>(_First2), _Count2)) {
                        alignas(32) _Scalar_table_t _Table = {};
                        _Build_scalar_table_no_check<_Ty>(_First2, _Count2, _Table);
                        return _Impl_first_scalar<_Ty, _Predicate::_Any_of>(_First1, _Count1, _Table);
                    }
                }

                const void* const _Last1   = static_cast<const _Ty*>(_First1) + _Count1;
                const size_t _Size_bytes_1 = _Count1 * sizeof(_Ty);
                const size_t _Size_bytes_2 = _Count2 * sizeof(_Ty);

                return _Pos_from_ptr<_Ty>(
                    _Impl_4_8<_Ty>(_First1, _Size_bytes_1, _First2, _Size_bytes_2), _First1, _Last1);
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

            template <class _Ty, _Predicate _Pred>
            size_t _Dispatch_pos_fallback(const void* const _First1, const size_t _Count1, const void* const _First2,
                const size_t _Count2) noexcept {
                using namespace _Bitmap_impl;

                _Scalar_table_t _Table = {};
                if (_Build_scalar_table<_Ty>(_First2, _Count2, _Table)) {
                    return _Impl_first_scalar<_Ty, _Pred>(_First1, _Count1, _Table);
                }

                const void* const _Last1 = static_cast<const _Ty*>(_First1) + _Count1;
                const void* const _Last2 = static_cast<const _Ty*>(_First2) + _Count2;

                return _Pos_from_ptr<_Ty>(_Fallback<_Ty, _Pred>(_First1, _Last1, _First2, _Last2), _First1, _Last1);
            }

            template <class _Ty, _Predicate _Pred>
            size_t __stdcall _Dispatch_pos(const void* const _First1, const size_t _Count1, const void* const _First2,
                const size_t _Count2) noexcept {
#if defined(_M_ARM64) // not ARM64EC, which lacks SVE2
                if constexpr (sizeof(_Ty) <= 2 && _Pred == _Predicate::_Any_of) {
                    if (_Use_FEAT_SVE2() && _Use_sve2_match<_Ty>(_Count1, _Count2)) {
                        const void* const _Last1 = static_cast<const _Ty*>(_First1) + _Count1;
                        const void* const _Last2 = static_cast<const _Ty*>(_First2) + _Count2;
                        return _Pos_from_ptr<_Ty>(
                            _Match_impl_sve2<_Ty>(_First1, _Last1, _First2, _Last2), _First1, _Last1);
                    }
                }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
                return _Dispatch_pos_neon<_Ty, _Pred>(_First1, _Count1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
                if constexpr (sizeof(_Ty) <= 2) {
                    if (_Use_sse42()) {
                        return _Dispatch_pos_sse_1_2<_Ty, _Pred>(_First1, _Count1, _First2, _Count2);
                    }
                } else {
                    if (_Use_avx2()) {
                        static_assert(_Pred == _Predicate::_Any_of);

                        return _Dispatch_pos_avx_4_8<_Ty>(_First1, _Count1, _First2, _Count2);
                    }
                }
                return _Dispatch_pos_fallback<_Ty, _Pred>(_First1, _Count1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
            }
        } // namespace _First_of

        namespace _Last_of {
            template <class _Ty, _Predicate _Pred>
            size_t __stdcall _Fallback(const void* const _Haystack, const size_t _Haystack_length,
                const void* const _Needle, const size_t _Needle_length) noexcept {

                const auto _Ptr_haystack = static_cast<const _Ty*>(_Haystack);
                size_t _Pos              = _Haystack_length;
                const auto _Needle_end   = static_cast<const _Ty*>(_Needle) + _Needle_length;

                while (_Pos != 0) {
                    --_Pos;

                    if constexpr (_Pred == _Predicate::_Any_of) {
                        for (auto _Ptr = static_cast<const _Ty*>(_Needle); _Ptr != _Needle_end; ++_Ptr) {
                            if (_Ptr_haystack[_Pos] == *_Ptr) {
                                return _Pos;
                            }
                        }
                    } else {
                        bool _Match = false;
                        for (auto _Ptr = static_cast<const _Ty*>(_Needle); _Ptr != _Needle_end; ++_Ptr) {
                            if (_Ptr_haystack[_Pos] == *_Ptr) {
                                _Match = true;
                                break;
                            }
                        }

                        if (!_Match) {
                            return _Pos;
                        }
                    }
                }

                return static_cast<size_t>(-1);
            }

#if defined(_M_ARM64) || defined(_M_ARM64EC)
            template <class _Ty, _Predicate _Pred, size_t _Unrolled_tail_elems>
            size_t _Shuffle_impl(const void* const _First1, const size_t _Count1, const void* const _First2,
                const size_t _Count2) noexcept {
                using _Traits                   = _First_of::_Find_first_of_traits<_Ty>;
                constexpr size_t _Vec_size_elem = 16 / sizeof(_Ty);

                const void* const _Last1 = static_cast<const _Ty*>(_First1) + _Count1;
                const void* const _Last2 = static_cast<const _Ty*>(_First2) + _Count2;

                const size_t _Haystack_length = _Byte_length(_First1, _Last1);
                const size_t _Vec_bytes       = _Haystack_length & ~size_t{0xF};
                const void* _Stop1            = _Last1;
                _Rewind_bytes(_Stop1, _Vec_bytes);

                const void* _Cur1 = _Last1;
                if (_Cur1 != _Stop1) {
                    const size_t _Needle_length = _Byte_length(_First2, _Last2);
                    const void* _Stop2          = _First2;
                    _Advance_bytes(_Stop2, _Needle_length & ~size_t{0xF});

                    // Set _Lanes to 1 when we have 0 tail elements,
                    // to stop the compiler from complaining about an empty array.
                    constexpr size_t _Lanes = _Unrolled_tail_elems == 0 ? 1 : _Unrolled_tail_elems;
                    _First_of::_Find_first_of_vec_t<_Ty> _Needle_tail[_Lanes];

                    if constexpr (_Unrolled_tail_elems > 0) {
                        for (size_t _Lane = 0; _Lane < _Unrolled_tail_elems; ++_Lane) {
                            _Needle_tail[_Lane] = _Traits::_Set_neon_q(*(static_cast<const _Ty*>(_Stop2) + _Lane));
                        }
                    }

                    do {
                        _Rewind_bytes(_Cur1, 16);
                        const auto _Data1 = _Traits::_Load_q(_Cur1);

                        auto _Eq = _Traits::_Set_neon_q(0);

                        const void* _Ptr2 = _First2;
                        for (; _Ptr2 != _Stop2; _Advance_bytes(_Ptr2, 16)) {
                            const auto _Data2s0 = _Traits::_Load_q(_Ptr2);
                            _Eq                 = _Traits::_Or(
                                _Eq, _First_of::_Shuffle_step<_Traits, _Vec_size_elem, _Ty>(_Data1, _Data2s0));
                        }

                        if constexpr (_Unrolled_tail_elems > 0) {
                            // Unrolled tail.
                            for (size_t _Lane = 0; _Lane < _Unrolled_tail_elems; ++_Lane) {
                                const auto _Cmp = _Traits::_Cmp_neon_q(_Data1, _Needle_tail[_Lane]);
                                _Eq             = _Traits::_Or(_Eq, _Cmp);
                            }
                        }

                        // We unroll by a maximum of 4 (for 2-byte and 1-byte element types), so we need a non-unrolled
                        // tail loop.
                        if constexpr (_Unrolled_tail_elems == 4) {
                            _Advance_bytes(_Ptr2, sizeof(_Ty) * _Unrolled_tail_elems);

                            for (; _Ptr2 != _Last2; _Advance_bytes(_Ptr2, sizeof(_Ty))) {
                                const auto _Needle = _Traits::_Set_neon_q(*(static_cast<const _Ty*>(_Ptr2)));
                                const auto _Cmp    = _Traits::_Cmp_neon_q(_Data1, _Needle);
                                _Eq                = _Traits::_Or(_Eq, _Cmp);
                            }
                        }

                        uint64_t _Match = _Traits::_Mask_q(_Eq);
                        if constexpr (_Pred == _Predicate::_None_of) {
                            _Match ^= 0xFFFF'FFFF'FFFF'FFFF;
                        }

                        if (_Match != 0) {
                            const auto _Pos = _Finding::_Get_last_h_pos_q(_Match);
                            _Advance_bytes(_Cur1, _Pos - (sizeof(_Ty) - 1));
                            return _Byte_length(_First1, _Cur1) / sizeof(_Ty);
                        }
                    } while (_Cur1 != _Stop1);
                }

                const auto _Rem1 = _Byte_length(_First1, _Cur1) / sizeof(_Ty);

                return _Fallback<_Ty, _Pred>(_First1, _Rem1, _First2, _Count2);
            }

            template <class _Ty, _Predicate _Pred>
            size_t __stdcall _Shuffle_impl_dispatch(const void* const _First1, const size_t _Count1,
                const void* const _First2, const size_t _Count2) noexcept {

                constexpr size_t _Vec_size_elems  = 16 / sizeof(_Ty);
                const size_t _Last_tail_length_el = _Count2 & (_Vec_size_elems - 1);

                if (_Last_tail_length_el == 0) {
                    return _Shuffle_impl<_Ty, _Pred, 0>(_First1, _Count1, _First2, _Count2);
                } else if (_Last_tail_length_el == 1) {
                    return _Shuffle_impl<_Ty, _Pred, 1>(_First1, _Count1, _First2, _Count2);
                } else if (_Last_tail_length_el == 2) {
                    if constexpr (sizeof(_Ty) <= 4) {
                        return _Shuffle_impl<_Ty, _Pred, 2>(_First1, _Count1, _First2, _Count2);
                    }
                } else if (_Last_tail_length_el == 3) {
                    if constexpr (sizeof(_Ty) <= 4) {
                        return _Shuffle_impl<_Ty, _Pred, 3>(_First1, _Count1, _First2, _Count2);
                    }
                } else if (_Last_tail_length_el >= 4) {
                    if constexpr (sizeof(_Ty) <= 2) {
                        return _Shuffle_impl<_Ty, _Pred, 4>(_First1, _Count1, _First2, _Count2);
                    }
                }

                _STL_UNREACHABLE;
            }

            size_t _Fallback_find_not_2(const void* const _First1, const size_t _Count1, const void* const _First2,
                const size_t _Count2) noexcept {
                const auto _Haystack_start = static_cast<const uint16_t*>(_First1);
                const auto _Last2          = static_cast<const uint16_t*>(_First2) + _Count2;

                for (auto _Ptr = _Haystack_start + _Count1 - 1;; --_Ptr) {
                    if (_Finding::_Find_impl<_Finding::_Find_traits_2, _Finding::_Predicate::_Equal>(
                            _First2, _Last2, *_Ptr)
                        == _Last2) {
                        return static_cast<size_t>(_Ptr - _Haystack_start);
                    }

                    if (_Ptr == _Haystack_start) {
                        return static_cast<size_t>(-1);
                    }
                }
            }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            template <class _Ty, _Predicate _Pred>
            size_t _Impl(const void* const _Haystack, const size_t _Haystack_length, const void* const _Needle,
                const size_t _Needle_length) noexcept {
                const size_t _Haystack_length_bytes = _Haystack_length * sizeof(_Ty);

                constexpr int _Op_base =
                    (_Pred == _Predicate::_Any_of ? _SIDD_POSITIVE_POLARITY : _SIDD_MASKED_NEGATIVE_POLARITY)
                    | (sizeof(_Ty) == 1 ? _SIDD_UBYTE_OPS : _SIDD_UWORD_OPS) | _SIDD_CMP_EQUAL_ANY;
                constexpr int _Op           = _Op_base | _SIDD_MOST_SIGNIFICANT;
                constexpr int _Part_size_el = sizeof(_Ty) == 1 ? 16 : 8;

                const size_t _Last_part_size = _Haystack_length_bytes & 0xF;

                const void* _Stop_at = _Haystack;
                _Advance_bytes(_Stop_at, _Last_part_size);

                const void* _Cur = _Haystack;
                _Advance_bytes(_Cur, _Haystack_length_bytes);

                const size_t _Needle_length_bytes = _Needle_length * sizeof(_Ty);

                if (_Needle_length_bytes <= 16) {
                    // Special handling of small needle
                    // The generic branch could also be modified to handle it, but with slightly worse performance
                    const int _Needle_length_el = static_cast<int>(_Needle_length);

                    alignas(16) uint8_t _Tmp2[16];
                    memcpy(_Tmp2, _Needle, _Needle_length_bytes);
                    const __m128i _Data2 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp2));

                    while (_Cur != _Stop_at) {
                        _Rewind_bytes(_Cur, 16);
                        const __m128i _Data1 = _mm_loadu_si128(static_cast<const __m128i*>(_Cur));
                        if (_mm_cmpestrc(_Data2, _Needle_length_el, _Data1, _Part_size_el, _Op)) {
                            const int _Pos = _mm_cmpestri(_Data2, _Needle_length_el, _Data1, _Part_size_el, _Op);
                            return _Byte_length(_Haystack, _Cur) / sizeof(_Ty) + _Pos;
                        }
                    }

                    if (_Last_part_size != 0) {
                        const int _Last_part_size_el = static_cast<int>(_Last_part_size / sizeof(_Ty));
                        __m128i _Data1;

                        if (_Haystack_length_bytes >= 16) {
                            _Data1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Haystack));
                        } else {
                            alignas(16) uint8_t _Tmp1[16];
                            memcpy(_Tmp1, _Haystack, _Haystack_length_bytes);
                            _Data1 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp1));
                        }

                        if (_mm_cmpestrc(_Data2, _Needle_length_el, _Data1, _Last_part_size_el, _Op)) {
                            return _mm_cmpestri(_Data2, _Needle_length_el, _Data1, _Last_part_size_el, _Op);
                        }
                    }

                    return static_cast<size_t>(-1);
                } else {
                    const void* _Last_needle = _Needle;
                    _Advance_bytes(_Last_needle, _Needle_length_bytes & ~size_t{0xF});

                    const int _Last_needle_length = static_cast<int>(_Needle_length_bytes & 0xF);

                    alignas(16) uint8_t _Tmp2[16];
                    memcpy(_Tmp2, _Last_needle, _Last_needle_length);
                    const __m128i _Last_needle_val   = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp2));
                    const int _Last_needle_length_el = _Last_needle_length / sizeof(_Ty);

                    // equal to npos when treated as size_t; also less than any found value
                    constexpr int _Not_found      = -1;

#pragma warning(push)
#pragma warning(disable : 4324) // structure was padded due to alignment specifier
                    const auto _Test_whole_needle = [=](const __m128i _Data1, const int _Size1) noexcept {
                        if constexpr (_Pred == _Predicate::_Any_of) {
                            int _Found_pos = _Not_found;

                            const auto _Step = [&_Found_pos](const __m128i _Data2, const int _Size2,
                                                   const __m128i _Data1, const int _Size1) noexcept {
                                if (_mm_cmpestrc(_Data2, _Size2, _Data1, _Size1, _Op)) {
                                    const int _Pos = _mm_cmpestri(_Data2, _Size2, _Data1, _Size1, _Op);
                                    if (_Pos > _Found_pos) {
                                        _Found_pos = _Pos;
                                    }
                                }
                            };

                            const void* _Cur_needle = _Needle;
                            do {
                                const __m128i _Data2 = _mm_loadu_si128(static_cast<const __m128i*>(_Cur_needle));
                                _Step(_Data2, _Part_size_el, _Data1, _Size1);
                                _Advance_bytes(_Cur_needle, 16);
                            } while (_Cur_needle != _Last_needle);

                            if (_Last_needle_length_el != 0) {
                                _Step(_Last_needle_val, _Last_needle_length_el, _Data1, _Size1);
                            }

                            return _Found_pos;
                        } else {
                            constexpr int _Op_mask = _Op_base | _SIDD_BIT_MASK;

                            const void* _Cur_needle = _Needle;

                            const __m128i _Data2_first = _mm_loadu_si128(static_cast<const __m128i*>(_Cur_needle));

                            __m128i _Found = _mm_cmpestrm(_Data2_first, _Part_size_el, _Data1, _Size1, _Op_mask);

                            while (_Cur_needle != _Last_needle) {
                                const __m128i _Data2 = _mm_loadu_si128(static_cast<const __m128i*>(_Cur_needle));
                                const __m128i _Found_part =
                                    _mm_cmpestrm(_Data2, _Part_size_el, _Data1, _Size1, _Op_mask);
                                _Found = _mm_and_si128(_Found, _Found_part);
                                _Advance_bytes(_Cur_needle, 16);
                            }

                            if (_Last_needle_length_el != 0) {
                                const __m128i _Found_part =
                                    _mm_cmpestrm(_Last_needle_val, _Last_needle_length_el, _Data1, _Size1, _Op_mask);
                                _Found = _mm_and_si128(_Found, _Found_part);
                                _Advance_bytes(_Cur_needle, 16);
                            }

                            const unsigned int _Bingo = _mm_cvtsi128_si32(_Found);
                            int _Found_pos            = _Not_found;

                            if (_Bingo != 0) {
                                unsigned long _Tmp;
                                // CodeQL [SM02313] _Tmp is always initialized: we just tested `if (_Bingo != 0)`.
                                _BitScanReverse(&_Tmp, _Bingo);
                                _Found_pos = static_cast<int>(_Tmp);
                            }

                            return _Found_pos;
                        }
                    };
#pragma warning(pop)

                    while (_Cur != _Stop_at) {
                        _Rewind_bytes(_Cur, 16);
                        const int _Found_pos =
                            _Test_whole_needle(_mm_loadu_si128(static_cast<const __m128i*>(_Cur)), _Part_size_el);

                        if (_Found_pos != _Not_found) {
                            return _Byte_length(_Haystack, _Cur) / sizeof(_Ty) + _Found_pos;
                        }
                    }

                    if (_Last_part_size != 0) {
                        const int _Last_part_size_el = static_cast<int>(_Last_part_size / sizeof(_Ty));
                        __m128i _Data1;

                        if (_Haystack_length_bytes >= 16) {
                            _Data1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Haystack));
                        } else {
                            alignas(16) uint8_t _Tmp1[16];
                            memcpy(_Tmp1, _Haystack, _Haystack_length_bytes);
                            _Data1 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp1));
                        }

                        return _Test_whole_needle(_Data1, _Last_part_size_el);
                    }

                    return static_cast<size_t>(_Not_found);
                }
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

            template <class _Ty, _Predicate _Pred>
            size_t __stdcall _Dispatch_pos(const void* const _First1, const size_t _Count1, const void* const _First2,
                const size_t _Count2) noexcept {
                using namespace _Bitmap_impl;

#if defined(_M_ARM64) || defined(_M_ARM64EC)
                if (_Use_bitmap_neon<_Ty>(_Count1, _Count2)) {
                    if constexpr (sizeof(_Ty) < 8) {
                        uint8x16x2_t _Bitmap;
                        if (_Bitmap_details::_Make_bitmap<_Ty>(_First2, _Count2, _Bitmap)) {
                            return _Impl_last_neon<_Ty, _Pred>(_First1, _Count1, _Bitmap);
                        }
                    }
                } else if (_Use_bitmap_scalar<_Ty>(_Count1, _Count2)) {
                    alignas(32) _Scalar_table_t _Table = {};
                    if (_Build_scalar_table<_Ty>(_First2, _Count2, _Table)) {
                        return _Impl_last_scalar<_Ty, _Pred>(_First1, _Count1, _Table);
                    }
                }

                // For _None_of, it can be faster to Find Haystack elements in Needle for longer Needles or
                // non-vectorized Haystack lengths.
                if constexpr (_Pred == _Predicate::_None_of && sizeof(_Ty) >= 2) {
                    static_assert(sizeof(_Ty) == 2);

                    // Heuristic of Haystack smaller than Neon width, or Needle at least twice the Neon width.
                    if (_Count1 * sizeof(_Ty) < 16 || _Count2 * sizeof(_Ty) >= 32) {
                        return _Fallback_find_not_2(_First1, _Count1, _First2, _Count2);
                    }
                }

                return _Shuffle_impl_dispatch<_Ty, _Pred>(_First1, _Count1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
                if (_Use_sse42()) {
                    const auto _Strat = _Pick_strategy<_Ty>(_Count1, _Count2, _Use_avx2());

                    if (_Strat == _Strategy::_Vector_bitmap) {
                        if (_Can_fit_256_bits_sse(static_cast<const _Ty*>(_First2), _Count2)) {
                            return _Impl_last_avx<_Ty, _Pred>(_First1, _Count1, _First2, _Count2);
                        }
                    } else if (_Strat == _Strategy::_Scalar_bitmap) {
                        if (_Can_fit_256_bits_sse(static_cast<const _Ty*>(_First2), _Count2)) {
                            alignas(32) _Scalar_table_t _Table = {};
                            _Build_scalar_table_no_check<_Ty>(_First2, _Count2, _Table);
                            return _Impl_last_scalar<_Ty, _Pred>(_First1, _Count1, _Table);
                        }
                    }

                    return _Impl<_Ty, _Pred>(_First1, _Count1, _First2, _Count2);
                } else {
                    alignas(32) _Scalar_table_t _Table = {};
                    if (_Build_scalar_table<_Ty>(_First2, _Count2, _Table)) {
                        return _Impl_last_scalar<_Ty, _Pred>(_First1, _Count1, _Table);
                    }

                    return _Fallback<_Ty, _Pred>(_First1, _Count1, _First2, _Count2);
                }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
            }
        } // namespace _Last_of
    } // namespace _Find_meow_of
} // unnamed namespace

extern "C" {

const void* __stdcall __std_find_first_of_trivial_1(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_ptr<uint8_t>(_First1, _Last1, _First2, _Last2);
}

const void* __stdcall __std_find_first_of_trivial_2(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_ptr<uint16_t>(_First1, _Last1, _First2, _Last2);
}

const void* __stdcall __std_find_first_of_trivial_4(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_ptr<uint32_t>(_First1, _Last1, _First2, _Last2);
}

const void* __stdcall __std_find_first_of_trivial_8(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_ptr<uint64_t>(_First1, _Last1, _First2, _Last2);
}

__declspec(noalias) size_t __stdcall __std_find_first_of_trivial_pos_1(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_pos<uint8_t, _Find_meow_of::_Predicate::_Any_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_first_of_trivial_pos_2(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_pos<uint16_t, _Find_meow_of::_Predicate::_Any_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_first_of_trivial_pos_4(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_pos<uint32_t, _Find_meow_of::_Predicate::_Any_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_first_of_trivial_pos_8(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_pos<uint64_t, _Find_meow_of::_Predicate::_Any_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_last_of_trivial_pos_1(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_Last_of::_Dispatch_pos<uint8_t, _Find_meow_of::_Predicate::_Any_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_last_of_trivial_pos_2(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_Last_of::_Dispatch_pos<uint16_t, _Find_meow_of::_Predicate::_Any_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_first_not_of_trivial_pos_1(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_pos<uint8_t, _Find_meow_of::_Predicate::_None_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_first_not_of_trivial_pos_2(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_First_of::_Dispatch_pos<uint16_t, _Find_meow_of::_Predicate::_None_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_last_not_of_trivial_pos_1(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_Last_of::_Dispatch_pos<uint8_t, _Find_meow_of::_Predicate::_None_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

__declspec(noalias) size_t __stdcall __std_find_last_not_of_trivial_pos_2(const void* const _Haystack,
    const size_t _Haystack_length, const void* const _Needle, const size_t _Needle_length) noexcept {
    return _Find_meow_of::_Last_of::_Dispatch_pos<uint16_t, _Find_meow_of::_Predicate::_None_of>(
        _Haystack, _Haystack_length, _Needle, _Needle_length);
}

} // extern "C"

namespace {
    namespace _Find_seq {
        // The caveat in the 'search' and 'find_end' optimization is that this pattern would be inefficient:
        //   for (auto i = hay_begin; i != hay_end; ++i) {
        //      if (memcmp(i, needle, size) == 0) { return i; }
        //   }
        // because the mismatch usually happens early, so memcmp would typically be slower than a simple loop.
        //
        // The solution is:
        //  - in outer loop, do the 'find'-like thing, but preserve the setup (i.e. vector with first needle element)
        //  - in inner loop, try to compare with readily available needle in a register,
        //    or at least with the needle start, if the needle is long, to fail early mismatches early.
        // Or use SSE4.2 _mm_cmpestri, which can be good too, especially for 8-bit forward search.

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Find_seq_traits_neon {
            static constexpr size_t _Vec_size = 16;
            using _Guard                      = char;

            static uint64_t _Tail_bitmask(const size_t _Tail_bytes) noexcept {
                // _Tail_bytes in [0,16].
                if (_Tail_bytes == 16) {
                    return ~0ull;
                }
                return (uint64_t{1} << (4 * _Tail_bytes)) - 1;
            }

            static uint64_t _Bsf(const uint64_t _Mask) noexcept {
                return _Finding::_Get_first_h_pos_q(_Mask);
            }

            static uint64_t _Bsr(const uint64_t _Mask) noexcept {
                return _Finding::_Get_last_h_pos_q(_Mask);
            }

            static uint64_t _Bingo_next(const uint64_t _Bingo, const uint64_t _Pos) noexcept {
                return _Bingo ^ (uint64_t{0xF} << (_Pos << 2));
            }

            static __forceinline bool _Memcmp_inline_eq(
                const void* const _First, const void* const _Second, const size_t _Count) noexcept {
                const auto _First_b  = static_cast<const uint8_t*>(_First);
                const auto _Second_b = static_cast<const uint8_t*>(_Second);

                size_t _Ix = 0;

                if (_Count >= 16) {
                    const size_t _Vec_end = _Count & ~size_t{0x1F};

                    for (; _Ix < _Vec_end; _Ix += 32) {
                        const auto _Cmp1    = veorq_u8(vld1q_u8(_First_b + _Ix), vld1q_u8(_Second_b + _Ix));
                        const auto _Cmp2    = veorq_u8(vld1q_u8(_First_b + _Ix + 16), vld1q_u8(_Second_b + _Ix + 16));
                        const auto _Combine = vpmaxq_u8(_Cmp1, _Cmp2);
                        const uint64_t _Any = vgetq_lane_u64(vreinterpretq_u64_u8(vpmaxq_u8(_Combine, _Combine)), 0);
                        if (_Any != 0) {
                            return false;
                        }
                    }

                    if ((_Count & size_t{0x10}) != 0) { // use original _Count; we've read only 32-byte chunks
                        const auto _Cmp     = veorq_u8(vld1q_u8(_First_b + _Ix), vld1q_u8(_Second_b + _Ix));
                        const uint64_t _Any = vgetq_lane_u64(vreinterpretq_u64_u8(vpmaxq_u8(_Cmp, _Cmp)), 0);
                        if (_Any != 0) {
                            return false;
                        }

                        _Ix += 16;
                    }
                }

                if (_Ix < _Count) {
                    // Overlapped Neon path avoids need for scalar tail.
                    const ptrdiff_t _Ix_tail = static_cast<ptrdiff_t>(_Count) - 16;
                    const auto _Cmp          = veorq_u8(vld1q_u8(_First_b + _Ix_tail), vld1q_u8(_Second_b + _Ix_tail));
                    const uint64_t _Any      = vgetq_lane_u64(vreinterpretq_u64_u8(vpmaxq_u8(_Cmp, _Cmp)), 0);
                    if (_Any != 0) {
                        return false;
                    }
                }

                return true;
            }
        };

        struct _Find_seq_traits_neon_1 : _Find_seq_traits_neon {
            using _Vec_t = uint8x16_t;

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_u8(static_cast<const uint8_t*>(_Src));
            }

            static _Vec_t _Load_tail(const void* const _Src, const size_t _Size_bytes, _Vec_t = {}) noexcept {
                unsigned char _Tmp[16];
                memcpy(_Tmp, _Src, _Size_bytes);
                return _Load(_Tmp);
            }

            static _Vec_t _Broadcast(const _Vec_t _Data) noexcept {
                return vdupq_n_u8(vgetq_lane_u8(_Data, 0));
            }

            static uint64_t _Cmp(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                return _Finding::_Find_traits_1::_Mask_q(vceqq_u8(_Lhs, _Rhs));
            }

            static _Vec_t _Xor(const _Vec_t _Val1, const _Vec_t _Val2) noexcept {
                return veorq_u8(_Val1, _Val2);
            }

            static bool _TestZ(const _Vec_t _Val) noexcept {
                const auto _Msk = vgetq_lane_u64(vreinterpretq_u64_u8(vpmaxq_u8(_Val, _Val)), 0);
                return _Msk == 0;
            }

            static bool _TestZ(const _Vec_t _Val, const _Vec_t _Mask) noexcept {
                return _TestZ(vandq_u8(_Val, _Mask));
            }

            static uint8x16_t _Mask(const size_t _Count_in_bytes) noexcept {
                // _Count_in_bytes must be within [0,16].
                static constexpr uint32_t _Tail_masks[8] = {~0u, ~0u, ~0u, ~0u, 0, 0, 0, 0};
                const auto _Base                         = reinterpret_cast<const uint8_t*>(_Tail_masks);
                return vld1q_u8(_Base + (16 - _Count_in_bytes));
            }
        };

        struct _Find_seq_traits_neon_2 : _Find_seq_traits_neon {
            using _Vec_t = uint16x8_t;

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_u16(static_cast<const uint16_t*>(_Src));
            }

            static _Vec_t _Load_tail(const void* const _Src, const size_t _Size_bytes, _Vec_t = {}) noexcept {
                unsigned char _Tmp[16];
                memcpy(_Tmp, _Src, _Size_bytes);
                return _Load(_Tmp);
            }

            static _Vec_t _Broadcast(const _Vec_t _Data) noexcept {
                return vdupq_n_u16(vgetq_lane_u16(_Data, 0));
            }

            static uint64_t _Cmp(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                return _Finding::_Find_traits_2::_Mask_q(vceqq_u16(_Lhs, _Rhs)) & 0x0F0F0F0F0F0F0F0F;
            }

            static _Vec_t _Xor(const _Vec_t _Val1, const _Vec_t _Val2) noexcept {
                return veorq_u16(_Val1, _Val2);
            }

            static bool _TestZ(const _Vec_t _Val) noexcept {
                return _Find_seq_traits_neon_1::_TestZ(vreinterpretq_u8_u16(_Val));
            }

            static bool _TestZ(const _Vec_t _Val, const _Vec_t _Mask) noexcept {
                return _TestZ(vandq_u16(_Val, _Mask));
            }

            static _Vec_t _Mask(const size_t _Count_in_bytes) noexcept {
                return vreinterpretq_u16_u8(_Find_seq_traits_neon_1::_Mask(_Count_in_bytes));
            }
        };

        struct _Find_seq_traits_neon_4 : _Find_seq_traits_neon {
            using _Vec_t = uint32x4_t;

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_u32(static_cast<const uint32_t*>(_Src));
            }

            static _Vec_t _Load_tail(const void* const _Src, const size_t _Size_bytes, _Vec_t = {}) noexcept {
                unsigned char _Tmp[16];
                memcpy(_Tmp, _Src, _Size_bytes);
                return _Load(_Tmp);
            }

            static _Vec_t _Broadcast(const _Vec_t _Data) noexcept {
                return vdupq_n_u32(vgetq_lane_u32(_Data, 0));
            }

            static uint64_t _Cmp(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                return _Finding::_Find_traits_4::_Mask_q(vceqq_u32(_Lhs, _Rhs)) & 0x000F000F000F000F;
            }

            static _Vec_t _Xor(const _Vec_t _Val1, const _Vec_t _Val2) noexcept {
                return veorq_u32(_Val1, _Val2);
            }

            static bool _TestZ(const _Vec_t _Val) noexcept {
                return _Find_seq_traits_neon_1::_TestZ(vreinterpretq_u8_u32(_Val));
            }

            static bool _TestZ(const _Vec_t _Val, const _Vec_t _Mask) noexcept {
                return _TestZ(vandq_u32(_Val, _Mask));
            }

            static _Vec_t _Mask(const size_t _Count_in_bytes) noexcept {
                return vreinterpretq_u32_u8(_Find_seq_traits_neon_1::_Mask(_Count_in_bytes));
            }
        };

        struct _Find_seq_traits_neon_8 : _Find_seq_traits_neon {
            using _Vec_t = uint64x2_t;

            static _Vec_t _Load(const void* const _Src) noexcept {
                return vld1q_u64(static_cast<const uint64_t*>(_Src));
            }

            static _Vec_t _Load_tail(const void* const _Src, const size_t _Size_bytes, _Vec_t = {}) noexcept {
                unsigned char _Tmp[16];
                memcpy(_Tmp, _Src, _Size_bytes);
                return _Load(_Tmp);
            }

            static _Vec_t _Broadcast(const _Vec_t _Data) noexcept {
                return vdupq_n_u64(vgetq_lane_u64(_Data, 0));
            }

            static uint64_t _Cmp(const _Vec_t _Lhs, const _Vec_t _Rhs) noexcept {
                return _Finding::_Find_traits_8::_Mask_q(vceqq_u64(_Lhs, _Rhs)) & 0x0000000F0000000F;
            }

            static _Vec_t _Xor(const _Vec_t _Val1, const _Vec_t _Val2) noexcept {
                return veorq_u64(_Val1, _Val2);
            }

            static bool _TestZ(const _Vec_t _Val) noexcept {
                return _Find_seq_traits_neon_1::_TestZ(vreinterpretq_u8_u64(_Val));
            }

            static bool _TestZ(const _Vec_t _Val, const _Vec_t _Mask) noexcept {
                return _TestZ(vandq_u64(_Val, _Mask));
            }

            static _Vec_t _Mask(const size_t _Count_in_bytes) noexcept {
                return vreinterpretq_u64_u8(_Find_seq_traits_neon_1::_Mask(_Count_in_bytes));
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Find_seq_traits_avx {
            using _Guard = _Zeroupper_on_exit;

            static constexpr size_t _Vec_size = 32;

            static unsigned long _Bingo_next(const unsigned long _Bingo, const unsigned int _Pos) noexcept {
                return _Bingo ^ (1 << _Pos);
            }

            static __m256i _Mask(const size_t _Count_in_bytes) noexcept {
                return _Avx2_tail_mask_32(_Count_in_bytes);
            }

            static unsigned int _Tail_bitmask(const size_t _Tail_bytes) noexcept {
                return (1 << _Tail_bytes) - 1;
            }

            static __m256i _Load(const void* const _Src) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
            }

            static __m256i _Xor(const __m256i _Val1, const __m256i _Val2) noexcept {
                return _mm256_xor_si256(_Val1, _Val2);
            }

            static bool _TestZ(const __m256i _Val) noexcept {
                return _mm256_testz_si256(_Val, _Val);
            }

            static bool _TestZ(const __m256i _Val1, const __m256i _Val2) noexcept {
                return _mm256_testz_si256(_Val1, _Val2);
            }

            static unsigned int _Bsf(const unsigned long _Mask) noexcept {
                return _tzcnt_u32(_Mask);
            }

            static unsigned int _Bsr(const unsigned long _Mask) noexcept {
                return 31 - _lzcnt_u32(_Mask);
            }

            static __forceinline bool _Memcmp_inline_eq(
                const void* const _First, const void* const _Second, const size_t _Count) noexcept {
                return memcmp(_First, _Second, _Count) == 0;
            }
        };

        struct _Find_seq_traits_avx_1_2 : _Find_seq_traits_avx {
            static __m256i _Load_tail(
                const void* const _Src, const size_t _Size_bytes, __m256i = _mm256_undefined_si256()) noexcept {
                unsigned char _Tmp[32];
                memcpy(_Tmp, _Src, _Size_bytes);
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Tmp));
            }
        };

        struct _Find_seq_traits_avx_4_8 : _Find_seq_traits_avx {
            static __m256i _Load_tail(const void* const _Src, size_t, const __m256i _Mask) noexcept {
                return _mm256_maskload_epi32(reinterpret_cast<const int*>(_Src), _Mask);
            }

            static __m256i _Load_tail(const void* const _Src, const size_t _Size_bytes) noexcept {
                const __m256i _Mask = _Avx2_tail_mask_32(_Size_bytes);
                return _mm256_maskload_epi32(reinterpret_cast<const int*>(_Src), _Mask);
            }
        };

        struct _Find_seq_traits_avx_1 : _Find_seq_traits_avx_1_2 {
            static __m256i _Broadcast(const __m256i _Data) noexcept {
                return _mm256_broadcastb_epi8(_mm256_castsi256_si128(_Data));
            }

            static unsigned long _Cmp(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_movemask_epi8(_mm256_cmpeq_epi8(_Lhs, _Rhs));
            }
        };

        struct _Find_seq_traits_avx_2 : _Find_seq_traits_avx_1_2 {
            static __m256i _Broadcast(const __m256i _Data) noexcept {
                return _mm256_broadcastw_epi16(_mm256_castsi256_si128(_Data));
            }

            static unsigned long _Cmp(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_movemask_epi8(_mm256_cmpeq_epi16(_Lhs, _Rhs)) & 0x55555555;
            }
        };

        struct _Find_seq_traits_avx_4 : _Find_seq_traits_avx_4_8 {
            static __m256i _Broadcast(const __m256i _Data) noexcept {
                return _mm256_broadcastd_epi32(_mm256_castsi256_si128(_Data));
            }

            static unsigned long _Cmp(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_movemask_epi8(_mm256_cmpeq_epi32(_Lhs, _Rhs)) & 0x11111111;
            }
        };

        struct _Find_seq_traits_avx_8 : _Find_seq_traits_avx_4_8 {
            static __m256i _Broadcast(const __m256i _Data) noexcept {
                return _mm256_broadcastq_epi64(_mm256_castsi256_si128(_Data));
            }

            static unsigned long _Cmp(const __m256i _Lhs, const __m256i _Rhs) noexcept {
                return _mm256_movemask_epi8(_mm256_cmpeq_epi64(_Lhs, _Rhs)) & 0x01010101;
            }
        };

        struct _Find_seq_traits_sse_4_8 {
            using _Guard = char;

            static constexpr size_t _Vec_size = 16;

            static unsigned long _Bingo_next(const unsigned long _Bingo, const unsigned int _Pos) noexcept {
                return _Bingo ^ (1 << _Pos);
            }

            static __m128i _Mask(const size_t _Count_in_bytes) noexcept {
                // _Count_in_bytes must be within [0, 16].
                static constexpr unsigned int _Tail_masks[8] = {~0u, ~0u, ~0u, ~0u, 0, 0, 0, 0};
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(
                    reinterpret_cast<const unsigned char*>(_Tail_masks) + (16 - _Count_in_bytes)));
            }

            static unsigned int _Tail_bitmask(const size_t _Tail_bytes) noexcept {
                return (1 << _Tail_bytes) - 1;
            }

            static __m128i _Load(const void* const _Src) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Src));
            }

            static __m128i _Xor(const __m128i _Val1, const __m128i _Val2) noexcept {
                return _mm_xor_si128(_Val1, _Val2);
            }

            static bool _TestZ(const __m128i _Val) noexcept {
                return _mm_testz_si128(_Val, _Val);
            }

            static bool _TestZ(const __m128i _Val1, const __m128i _Val2) noexcept {
                return _mm_testz_si128(_Val1, _Val2);
            }

            static __m128i _Load_tail(
                const void* const _Src, const size_t _Size_bytes, __m128i = _mm_undefined_si128()) noexcept {
                unsigned char _Tmp[16];
                memcpy(_Tmp, _Src, _Size_bytes);
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Tmp));
            }

            static unsigned int _Bsf(const unsigned long _Mask) noexcept {
                unsigned long _Index;
                // CodeQL [SM02313] _Index is always initialized: we checked _Mask != 0 on every call site
                _BitScanForward(&_Index, _Mask);
                return _Index;
            }

            static unsigned int _Bsr(const unsigned long _Mask) noexcept {
                unsigned long _Index;
                // CodeQL [SM02313] _Index is always initialized: we checked _Mask != 0 on every call site
                _BitScanReverse(&_Index, _Mask);
                return _Index;
            }

            static __forceinline bool _Memcmp_inline_eq(
                const void* const _First, const void* const _Second, const size_t _Count) noexcept {
                return memcmp(_First, _Second, _Count) == 0;
            }
        };

        struct _Find_seq_traits_sse_4 : _Find_seq_traits_sse_4_8 {
            static __m128i _Broadcast(const __m128i _Data) noexcept {
                return _mm_shuffle_epi32(_Data, _MM_SHUFFLE(0, 0, 0, 0));
            }

            static unsigned long _Cmp(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_movemask_epi8(_mm_cmpeq_epi32(_Lhs, _Rhs)) & 0x1111;
            }
        };

        struct _Find_seq_traits_sse_8 : _Find_seq_traits_sse_4_8 {
            static __m128i _Broadcast(const __m128i _Data) noexcept {
                return _mm_shuffle_epi32(_Data, _MM_SHUFFLE(1, 0, 1, 0));
            }

            static unsigned long _Cmp(const __m128i _Lhs, const __m128i _Rhs) noexcept {
                return _mm_movemask_epi8(_mm_cmpeq_epi64(_Lhs, _Rhs)) & 0x0101;
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        template <class _Ty>
        const void* _Search_scalar_tail(const void* const _First1, const void* const _Last1, const size_t _Size_bytes_1,
            const void* const _First2, const size_t _Count2, const size_t _Size_bytes_2) noexcept {
            const size_t _Max_pos = _Size_bytes_1 - _Size_bytes_2 + sizeof(_Ty);

            auto _Ptr1         = static_cast<const _Ty*>(_First1);
            const auto _Ptr2   = static_cast<const _Ty*>(_First2);
            const void* _Stop1 = _Ptr1;
            _Advance_bytes(_Stop1, _Max_pos);

            for (; _Ptr1 != _Stop1; ++_Ptr1) {
                if (*_Ptr1 != *_Ptr2) {
                    continue;
                }

                bool _Equal = true;

                for (size_t _Idx = 1; _Idx != _Count2; ++_Idx) {
                    if (_Ptr1[_Idx] != _Ptr2[_Idx]) {
                        _Equal = false;
                        break;
                    }
                }

                if (_Equal) {
                    return _Ptr1;
                }
            }

            return _Last1;
        }

        template <class _Ty>
        const void* _Find_end_scalar_tail(const void* const _First1, const void* const _Last1,
            const void* const _First2, const size_t _Count2) noexcept {
            auto _Ptr1       = static_cast<const _Ty*>(_Last1) - _Count2;
            const auto _Ptr2 = static_cast<const _Ty*>(_First2);

            for (;;) {
                if (*_Ptr1 == *_Ptr2) {
                    bool _Equal = true;

                    for (size_t _Idx = 1; _Idx != _Count2; ++_Idx) {
                        if (_Ptr1[_Idx] != _Ptr2[_Idx]) {
                            _Equal = false;
                            break;
                        }
                    }

                    if (_Equal) {
                        return _Ptr1;
                    }
                }

                if (_Ptr1 == _First1) {
                    return _Last1;
                }

                --_Ptr1;
            }
        }

        template <class _Traits, class _Ty>
        const void* _Search_cmpeq(const void* _First1, const void* const _Last1, const void* const _First2,
            const size_t _Size_bytes_2) noexcept {
            [[maybe_unused]] typename _Traits::_Guard _Guard; // TRANSITION, DevCom-10331414
            const size_t _Size_bytes_1 = _Byte_length(_First1, _Last1);
            constexpr size_t _Vec_size = _Traits::_Vec_size;
            constexpr size_t _Vec_mask = _Vec_size - 1;

            if (_Size_bytes_2 <= _Vec_size) {
                const auto _Mask2  = _Traits::_Mask(_Size_bytes_2);
                const auto _Data2  = _Traits::_Load_tail(_First2, _Size_bytes_2, _Mask2);
                const auto _Start2 = _Traits::_Broadcast(_Data2);

                const void* _Stop1 = _First1;
                _Advance_bytes(_Stop1, _Size_bytes_1 & ~_Vec_mask);
                do {
                    const auto _Data1 = _Traits::_Load(_First1);
                    auto _Bingo       = _Traits::_Cmp(_Data1, _Start2);

                    while (_Bingo != 0) {
                        const auto _Pos = _Traits::_Bsf(_Bingo);

                        const void* _Match = _First1;
                        _Advance_bytes(_Match, _Pos);

                        decltype(_Traits::_Load(_Match)) _Cmp;
                        if (const size_t _Left_match = _Byte_length(_Match, _Last1); _Left_match >= _Vec_size) {
                            const auto _Match_val = _Traits::_Load(_Match);
                            _Cmp                  = _Traits::_Xor(_Data2, _Match_val);
                        } else if (_Left_match >= _Size_bytes_2) {
                            const auto _Match_val = _Traits::_Load_tail(_Match, _Left_match);
                            _Cmp                  = _Traits::_Xor(_Data2, _Match_val);
                        } else {
                            break;
                        }

                        if (_Traits::_TestZ(_Cmp, _Mask2)) {
                            return _Match;
                        }

                        _Bingo = _Traits::_Bingo_next(_Bingo, _Pos);
                    }

                    _Advance_bytes(_First1, _Vec_size);
                } while (_First1 != _Stop1);

                if (const size_t _Left1 = _Byte_length(_First1, _Last1); _Left1 >= _Size_bytes_2) {
                    const auto _Data1 = _Traits::_Load_tail(_First1, _Left1);
                    auto _Bingo       = _Traits::_Cmp(_Data1, _Start2);

                    while (_Bingo != 0) {
                        const auto _Pos = _Traits::_Bsf(_Bingo);

                        if (_Pos > _Left1 - _Size_bytes_2) {
                            break;
                        }

                        const void* _Match = _First1;
                        _Advance_bytes(_Match, _Pos);

                        const size_t _Left_match = _Byte_length(_Match, _Last1);
                        const auto _Match_val    = _Traits::_Load_tail(_Match, _Left_match);
                        const auto _Cmp          = _Traits::_Xor(_Data2, _Match_val);

                        if (_Traits::_TestZ(_Cmp, _Mask2)) {
                            return _Match;
                        }

                        _Bingo = _Traits::_Bingo_next(_Bingo, _Pos);
                    }
                }

                return _Last1;
            } else { // _Size_bytes_2 is greater than _Vec_size bytes
                const auto _Data2  = _Traits::_Load(_First2);
                const auto _Start2 = _Traits::_Broadcast(_Data2);

                const size_t _Max_pos = _Size_bytes_1 - _Size_bytes_2;

                const void* _Stop1 = _First1;
                _Advance_bytes(_Stop1, _Max_pos);

                const void* _Tail2 = _First2;
                _Advance_bytes(_Tail2, _Vec_size);

                do {
                    const auto _Data1 = _Traits::_Load(_First1);
                    auto _Bingo       = _Traits::_Cmp(_Data1, _Start2);

                    while (_Bingo != 0) {
                        const auto _Pos = _Traits::_Bsf(_Bingo);

                        const void* _Match = _First1;
                        _Advance_bytes(_Match, _Pos);

                        if (_Match > _Stop1) {
                            break; // Oops, doesn't fit
                        }

                        const auto _Match_val = _Traits::_Load(_Match);
                        const auto _Cmp       = _Traits::_Xor(_Data2, _Match_val);

                        if (_Traits::_TestZ(_Cmp)) {
                            const void* _Tail1 = _Match;
                            _Advance_bytes(_Tail1, _Vec_size);

                            if (_Traits::_Memcmp_inline_eq(_Tail1, _Tail2, _Size_bytes_2 - _Vec_size)) {
                                return _Match;
                            }
                        }

                        _Bingo = _Traits::_Bingo_next(_Bingo, _Pos);
                    }

                    _Advance_bytes(_First1, _Vec_size);
                } while (_First1 <= _Stop1);

                return _Last1;
            }
        }

        template <class _Traits, class _Ty>
        const void* _Find_end_cmpeq(const void* const _First1, const void* const _Last1, const void* const _First2,
            const size_t _Size_bytes_2) noexcept {
            [[maybe_unused]] typename _Traits::_Guard _Guard; // TRANSITION, DevCom-10331414
            const size_t _Size_bytes_1 = _Byte_length(_First1, _Last1);
            constexpr size_t _Vec_size = _Traits::_Vec_size;
            constexpr size_t _Vec_mask = _Vec_size - 1;

            if (_Size_bytes_2 <= _Vec_size) {
                const auto _Needle_fit_mask = _Traits::_Tail_bitmask(_Traits::_Vec_size - _Size_bytes_2 + sizeof(_Ty));

                const void* _Stop1 = _First1;
                _Advance_bytes(_Stop1, _Size_bytes_1 & _Vec_mask);

                const auto _Mask2  = _Traits::_Mask(_Size_bytes_2);
                const auto _Data2  = _Traits::_Load_tail(_First2, _Size_bytes_2, _Mask2);
                const auto _Start2 = _Traits::_Broadcast(_Data2);

                const void* _Mid1 = _Last1;
                _Rewind_bytes(_Mid1, _Vec_size);

#pragma warning(push)
#pragma warning(disable : 4324) // structure was padded due to alignment specifier
                const auto _Check_first = [=, &_Mid1](auto _Match) noexcept [[msvc::forceinline]] {
                    while (_Match != 0) {
                        const auto _Pos = _Traits::_Bsr(_Match);

                        const void* _Tmp1 = _Mid1;
                        _Advance_bytes(_Tmp1, _Pos);

                        const auto _Match_data = _Traits::_Load_tail(_Tmp1, _Byte_length(_Tmp1, _Last1));
                        const auto _Cmp_result = _Traits::_Xor(_Data2, _Match_data);

                        if (_Traits::_TestZ(_Cmp_result, _Mask2)) {
                            _Mid1 = _Tmp1;
                            return true;
                        }

                        _Match = _Traits::_Bingo_next(_Match, _Pos);
                    }

                    return false;
                };

                const auto _Check = [=, &_Mid1](auto _Match) noexcept [[msvc::forceinline]] {
                    while (_Match != 0) {
                        const auto _Pos = _Traits::_Bsr(_Match);

                        const void* _Tmp1 = _Mid1;
                        _Advance_bytes(_Tmp1, _Pos);

                        const auto _Match_data = _Traits::_Load(_Tmp1);
                        const auto _Cmp_result = _Traits::_Xor(_Data2, _Match_data);

                        if (_Traits::_TestZ(_Cmp_result, _Mask2)) {
                            _Mid1 = _Tmp1;
                            return true;
                        }

                        _Match = _Traits::_Bingo_next(_Match, _Pos);
                    }

                    return false;
                };
#pragma warning(pop)

                // The very last part, for any match needle should fit, otherwise false match
                const auto _Data1_last     = _Traits::_Load(_Mid1);
                const auto _Match_last_val = _Traits::_Cmp(_Data1_last, _Start2);
                if (_Check_first(_Match_last_val & _Needle_fit_mask)) {
                    return _Mid1;
                }

                // The middle part, fit and unfit needle
                while (_Mid1 != _Stop1) {
                    _Rewind_bytes(_Mid1, _Vec_size);
                    const auto _Data1     = _Traits::_Load(_Mid1);
                    const auto _Match_val = _Traits::_Cmp(_Data1, _Start2);
                    if (_Check(_Match_val)) {
                        return _Mid1;
                    }
                }

                // The first part, fit and unfit needle, mask out already processed positions
                if (const size_t _Tail_bytes_1 = _Size_bytes_1 & _Vec_mask; _Tail_bytes_1 != 0) {
                    _Mid1                 = _First1;
                    const auto _Data1     = _Traits::_Load(_Mid1);
                    const auto _Match_val = _Traits::_Cmp(_Data1, _Start2);
                    if (_Match_val != 0 && _Check(_Match_val & _Traits::_Tail_bitmask(_Tail_bytes_1))) {
                        return _Mid1;
                    }
                }

                return _Last1;
            } else { // _Size_bytes_2 is greater than _Vec_size bytes
                const auto _Data2  = _Traits::_Load(_First2);
                const auto _Start2 = _Traits::_Broadcast(_Data2);

                const void* _Tail2 = _First2;
                _Advance_bytes(_Tail2, _Vec_size);

                const void* _Mid1 = _Last1;
                _Rewind_bytes(_Mid1, _Size_bytes_2);

                const size_t _Size_diff_bytes = _Size_bytes_1 - _Size_bytes_2;
                const void* _Stop1            = _First1;
                _Advance_bytes(_Stop1, _Size_diff_bytes & _Vec_mask);

#pragma warning(push)
#pragma warning(disable : 4324) // structure was padded due to alignment specifier
                const auto _Check = [=, &_Mid1](auto _Match) noexcept [[msvc::forceinline]] {
                    while (_Match != 0) {
                        const auto _Pos = _Traits::_Bsr(_Match);

                        const void* _Tmp1 = _Mid1;
                        _Advance_bytes(_Tmp1, _Pos);

                        const auto _Match_data = _Traits::_Load(_Tmp1);
                        const auto _Cmp_result = _Traits::_Xor(_Data2, _Match_data);

                        if (_Traits::_TestZ(_Cmp_result)) {
                            const void* _Tail1 = _Tmp1;
                            _Advance_bytes(_Tail1, _Vec_size);

                            if (_Traits::_Memcmp_inline_eq(_Tail1, _Tail2, _Size_bytes_2 - _Vec_size)) {
                                _Mid1 = _Tmp1;
                                return true;
                            }
                        }

                        _Match = _Traits::_Bingo_next(_Match, _Pos);
                    }

                    return false;
                };
#pragma warning(pop)
                // The very last part, just compare, as true match must start with first symbol
                const auto _Data1_last = _Traits::_Load(_Mid1);
                const auto _Match_last = _Traits::_Xor(_Data2, _Data1_last);

                if (_Traits::_TestZ(_Match_last)) {
                    // Matched _Vec_size bytes, check the rest
                    const void* _Tail1 = _Mid1;
                    _Advance_bytes(_Tail1, _Vec_size);

                    if (_Traits::_Memcmp_inline_eq(_Tail1, _Tail2, _Size_bytes_2 - _Vec_size)) {
                        return _Mid1;
                    }
                }

                // The main part, match all characters
                while (_Mid1 != _Stop1) {
                    _Rewind_bytes(_Mid1, _Vec_size);

                    const auto _Data1     = _Traits::_Load(_Mid1);
                    const auto _Match_val = _Traits::_Cmp(_Data1, _Start2);
                    if (_Check(_Match_val)) {
                        return _Mid1;
                    }
                }

                // The first part, mask out already processed positions
                if (const size_t _Tail_bytes_1 = _Size_diff_bytes & _Vec_mask; _Tail_bytes_1 != 0) {
                    _Mid1                 = _First1;
                    const auto _Data1     = _Traits::_Load(_Mid1);
                    const auto _Match_val = _Traits::_Cmp(_Data1, _Start2);
                    if (_Match_val != 0 && _Check(_Match_val & _Traits::_Tail_bitmask(_Tail_bytes_1))) {
                        return _Mid1;
                    }
                }

                return _Last1;
            }
        }

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        template <class _FindTraits, class _Traits, class _Ty>
        const void* __stdcall _Search_impl(const void* const _First1, const void* const _Last1,
            const void* const _First2, const size_t _Count2) noexcept {
            if (_Count2 == 0) {
                return _First1;
            }

            if (_Count2 == 1) {
                return _Finding::_Find_impl<_FindTraits, _Finding::_Predicate::_Equal>(
                    _First1, _Last1, *static_cast<const _Ty*>(_First2));
            }

            const size_t _Size_bytes_1 = _Byte_length(_First1, _Last1);
            const size_t _Size_bytes_2 = _Count2 * sizeof(_Ty);

            if (_Size_bytes_1 < _Size_bytes_2) {
                return _Last1;
            }

            if (_Size_bytes_1 >= 16) {
                return _Search_cmpeq<_Traits, _Ty>(_First1, _Last1, _First2, _Size_bytes_2);
            }

            return _Search_scalar_tail<_Ty>(_First1, _Last1, _Size_bytes_1, _First2, _Count2, _Size_bytes_2);
        }

        template <class _FindTraits, class _Traits, class _Ty>
        const void* __stdcall _Find_end_impl(const void* const _First1, const void* const _Last1,
            const void* const _First2, const size_t _Count2) noexcept {
            if (_Count2 == 0) {
                return _Last1;
            }

            if (_Count2 == 1) {
                return _Finding::_Find_last_impl<_FindTraits, _Finding::_Predicate::_Equal>(
                    _First1, _Last1, *static_cast<const _Ty*>(_First2));
            }

            const size_t _Size_bytes_1 = _Byte_length(_First1, _Last1);
            const size_t _Size_bytes_2 = _Count2 * sizeof(_Ty);

            if (_Size_bytes_1 < _Size_bytes_2) {
                return _Last1;
            }

            if (_Size_bytes_1 >= 16) {
                return _Find_end_cmpeq<_Traits, _Ty>(_First1, _Last1, _First2, _Size_bytes_2);
            }

            return _Find_end_scalar_tail<_Ty>(_First1, _Last1, _First2, _Count2);
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        template <class _FindTraits, class _Traits_avx, class _Traits_sse, class _Ty>
        const void* __stdcall _Search_impl(
            const void* _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
            if (_Count2 == 0) {
                return _First1;
            }

            if (_Count2 == 1) {
                return _Finding::_Find_impl<_FindTraits, _Finding::_Predicate::_Equal>(
                    _First1, _Last1, *static_cast<const _Ty*>(_First2));
            }

            const size_t _Size_bytes_1 = _Byte_length(_First1, _Last1);
            const size_t _Size_bytes_2 = _Count2 * sizeof(_Ty);

            if (_Size_bytes_1 < _Size_bytes_2) {
                return _Last1;
            }

            // The AVX2 path for 8-bit elements is not necessarily more efficient than the SSE4.2 cmpestri path
            if constexpr (sizeof(_Ty) != 1) {
                if (_Use_avx2() && _Size_bytes_1 >= 32) {
                    return _Search_cmpeq<_Traits_avx, _Ty>(_First1, _Last1, _First2, _Size_bytes_2);
                }
            }

            if (_Use_sse42() && _Size_bytes_1 >= 16) {
                if constexpr (sizeof(_Ty) >= 4) {
                    return _Search_cmpeq<_Traits_sse, _Ty>(_First1, _Last1, _First2, _Size_bytes_2);
                } else {
                    constexpr int _Op =
                        (sizeof(_Ty) == 1 ? _SIDD_UBYTE_OPS : _SIDD_UWORD_OPS) | _SIDD_CMP_EQUAL_ORDERED;
                    constexpr int _Part_size_el = sizeof(_Ty) == 1 ? 16 : 8;

                    if (_Size_bytes_2 <= 16) {
                        const int _Size_el_2 = static_cast<int>(_Size_bytes_2 / sizeof(_Ty));

                        const int _Max_full_match_pos = _Part_size_el - _Size_el_2;

                        alignas(16) uint8_t _Tmp2[16];
                        memcpy(_Tmp2, _First2, _Size_bytes_2);
                        const __m128i _Data2 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp2));

                        const void* _Stop1 = _First1;
                        _Advance_bytes(_Stop1, _Size_bytes_1 - 16);

                        do {
                            const __m128i _Data1 = _mm_loadu_si128(static_cast<const __m128i*>(_First1));

                            if (!_mm_cmpestrc(_Data2, _Size_el_2, _Data1, _Part_size_el, _Op)) {
                                _Advance_bytes(_First1, 16); // No matches, next.
                            } else {
                                const int _Pos = _mm_cmpestri(_Data2, _Size_el_2, _Data1, _Part_size_el, _Op);
                                _Advance_bytes(_First1, _Pos * sizeof(_Ty));
                                if (_Pos <= _Max_full_match_pos) {
                                    // Full match. Return this match.
                                    return _First1;
                                }
                                // Partial match. Search again from the match start. Will return it if it is full.
                            }
                        } while (_First1 <= _Stop1);

                        const size_t _Size_bytes_1_tail = _Byte_length(_First1, _Last1);
                        if (_Size_bytes_1_tail != 0) {
                            const int _Size_el_1_tail = static_cast<int>(_Size_bytes_1_tail / sizeof(_Ty));

                            alignas(16) uint8_t _Tmp1[16];
                            memcpy(_Tmp1, _First1, _Size_bytes_1_tail);
                            const __m128i _Data1 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp1));

                            if (_mm_cmpestrc(_Data2, _Size_el_2, _Data1, _Size_el_1_tail, _Op)) {
                                const int _Pos = _mm_cmpestri(_Data2, _Size_el_2, _Data1, _Size_el_1_tail, _Op);
                                _Advance_bytes(_First1, _Pos * sizeof(_Ty));
                                // Full match because size is less than 16. Return this match.
                                return _First1;
                            }
                        }

                        return _Last1;
                    } else { // _Size_bytes_2 is greater than 16 bytes
                        const __m128i _Data2  = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_First2));
                        const size_t _Max_pos = _Size_bytes_1 - _Size_bytes_2;

                        const void* _Stop1 = _First1;
                        _Advance_bytes(_Stop1, _Max_pos);

                        const void* _Tail2 = _First2;
                        _Advance_bytes(_Tail2, 16);

                        do {
                            const __m128i _Data1 = _mm_loadu_si128(static_cast<const __m128i*>(_First1));
                            if (!_mm_cmpestrc(_Data2, _Part_size_el, _Data1, _Part_size_el, _Op)) {
                                _Advance_bytes(_First1, 16); // No matches, next.
                            } else {
                                const int _Pos = _mm_cmpestri(_Data2, _Part_size_el, _Data1, _Part_size_el, _Op);

                                bool _Match_1st_16 = true;

                                if (_Pos != 0) {
                                    _Advance_bytes(_First1, _Pos * sizeof(_Ty));

                                    if (_First1 > _Stop1) {
                                        break; // Oops, doesn't fit
                                    }

                                    // Match not from the first byte, check 16 symbols
                                    const __m128i _Match1 = _mm_loadu_si128(static_cast<const __m128i*>(_First1));
                                    const __m128i _Cmp    = _mm_xor_si128(_Data2, _Match1);
                                    if (!_mm_testz_si128(_Cmp, _Cmp)) {
                                        _Match_1st_16 = false;
                                    }
                                }

                                if (_Match_1st_16) {
                                    const void* _Tail1 = _First1;
                                    _Advance_bytes(_Tail1, 16);

                                    if (memcmp(_Tail1, _Tail2, _Size_bytes_2 - 16) == 0) {
                                        return _First1;
                                    }
                                }

                                // Start from the next element
                                _Advance_bytes(_First1, sizeof(_Ty));
                            }
                        } while (_First1 <= _Stop1);

                        return _Last1;
                    }
                }
            }

            return _Search_scalar_tail<_Ty>(_First1, _Last1, _Size_bytes_1, _First2, _Count2, _Size_bytes_2);
        }

        template <class _FindTraits, class _Traits_avx, class _Traits_sse, class _Ty>
        const void* __stdcall _Find_end_impl(const void* const _First1, const void* const _Last1,
            const void* const _First2, const size_t _Count2) noexcept {
            if (_Count2 == 0) {
                return _Last1;
            }

            if (_Count2 == 1) {
                return _Finding::_Find_last_impl<_FindTraits, _Finding::_Predicate::_Equal>(
                    _First1, _Last1, *static_cast<const _Ty*>(_First2));
            }

            const size_t _Size_bytes_1 = _Byte_length(_First1, _Last1);
            const size_t _Size_bytes_2 = _Count2 * sizeof(_Ty);

            if (_Size_bytes_1 < _Size_bytes_2) {
                return _Last1;
            }

            if (_Use_avx2() && _Size_bytes_1 >= 32) {
                return _Find_end_cmpeq<_Traits_avx, _Ty>(_First1, _Last1, _First2, _Size_bytes_2);
            }

            if (_Use_sse42() && _Size_bytes_1 >= 16) {
                if constexpr (sizeof(_Ty) >= 4) {
                    return _Find_end_cmpeq<_Traits_sse, _Ty>(_First1, _Last1, _First2, _Size_bytes_2);
                } else {
                    constexpr int _Op =
                        (sizeof(_Ty) == 1 ? _SIDD_UBYTE_OPS : _SIDD_UWORD_OPS) | _SIDD_CMP_EQUAL_ORDERED;
                    constexpr int _Part_size_el = sizeof(_Ty) == 1 ? 16 : 8;

                    static constexpr int8_t _Low_part_mask[] = {//
                        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, //
                        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

                    if (_Size_bytes_2 <= 16) {
                        const int _Size_el_2                  = static_cast<int>(_Count2);
                        constexpr unsigned int _Whole_mask    = (1 << _Part_size_el) - 1;
                        const unsigned int _Needle_fit_mask   = (1 << (_Part_size_el - _Size_el_2 + 1)) - 1;
                        const unsigned int _Needle_unfit_mask = _Whole_mask ^ _Needle_fit_mask;

                        const void* _Stop1 = _First1;
                        _Advance_bytes(_Stop1, _Size_bytes_1 & 0xF);

                        alignas(16) uint8_t _Tmp2[16];
                        memcpy(_Tmp2, _First2, _Size_bytes_2);
                        const __m128i _Data2 = _mm_load_si128(reinterpret_cast<const __m128i*>(_Tmp2));

                        const void* _Mid1 = _Last1;
                        _Rewind_bytes(_Mid1, 16);

                        const auto _Check_fit = [&_Mid1, _Needle_fit_mask](const unsigned int _Match) noexcept {
                            const unsigned int _Fit_match = _Match & _Needle_fit_mask;
                            if (_Fit_match != 0) {
                                unsigned long _Match_last_pos;

                                // CodeQL [SM02313] Result is always initialized: we just tested that _Fit_match != 0.
                                _BitScanReverse(&_Match_last_pos, _Fit_match);

                                _Advance_bytes(_Mid1, _Match_last_pos * sizeof(_Ty));
                                return true;
                            }

                            return false;
                        };

#pragma warning(push)
#pragma warning(disable : 4324) // structure was padded due to alignment specifier
                        const auto _Check_unfit = [=, &_Mid1](const unsigned int _Match) noexcept {
                            unsigned long _Unfit_match = _Match & _Needle_unfit_mask;
                            while (_Unfit_match != 0) {
                                const void* _Tmp1 = _Mid1;
                                unsigned long _Match_last_pos;

                                // CodeQL [SM02313] Result is always initialized: we just tested that _Unfit_match != 0.
                                _BitScanReverse(&_Match_last_pos, _Unfit_match);

                                _Advance_bytes(_Tmp1, _Match_last_pos * sizeof(_Ty));

                                const __m128i _Match_data = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Tmp1));
                                const __m128i _Cmp_result = _mm_xor_si128(_Data2, _Match_data);
                                const __m128i _Data_mask  = _mm_loadu_si128(
                                    reinterpret_cast<const __m128i*>(_Low_part_mask + 16 - _Size_bytes_2));

                                if (_mm_testz_si128(_Cmp_result, _Data_mask)) {
                                    _Mid1 = _Tmp1;
                                    return true;
                                }

                                _Unfit_match ^= 1 << _Match_last_pos;
                            }

                            return false;
                        };
#pragma warning(pop)

                        // TRANSITION, DevCom-10689455, the code below could test with _mm_cmpestrc,
                        // if it has been fused with _mm_cmpestrm.

                        // The very last part, for any match needle should fit, otherwise false match
                        const __m128i _Data1_last = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Mid1));
                        const auto _Match_last    = _mm_cmpestrm(_Data2, _Size_el_2, _Data1_last, _Part_size_el, _Op);
                        const unsigned int _Match_last_val = _mm_cvtsi128_si32(_Match_last);
                        if (_Check_fit(_Match_last_val)) {
                            return _Mid1;
                        }

                        // The middle part, fit and unfit needle
                        while (_Mid1 != _Stop1) {
                            _Rewind_bytes(_Mid1, 16);
                            const __m128i _Data1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Mid1));
                            const auto _Match    = _mm_cmpestrm(_Data2, _Size_el_2, _Data1, _Part_size_el, _Op);
                            const unsigned int _Match_val = _mm_cvtsi128_si32(_Match);
                            if (_Match_val != 0 && (_Check_unfit(_Match_val) || _Check_fit(_Match_val))) {
                                return _Mid1;
                            }
                        }

                        // The first part, fit and unfit needle, mask out already processed positions
                        if (const size_t _Tail_bytes_1 = _Size_bytes_1 & 0xF; _Tail_bytes_1 != 0) {
                            _Mid1                   = _First1;
                            const __m128i _Data1    = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Mid1));
                            const auto _Match       = _mm_cmpestrm(_Data2, _Size_el_2, _Data1, _Part_size_el, _Op);
                            const size_t _Tail_el_1 = _Tail_bytes_1 / sizeof(_Ty);
                            const unsigned int _Match_val = _mm_cvtsi128_si32(_Match) & ((1 << _Tail_el_1) - 1);
                            if (_Match_val != 0 && (_Check_unfit(_Match_val) || _Check_fit(_Match_val))) {
                                return _Mid1;
                            }
                        }

                        return _Last1;
                    } else { // _Size_bytes_2 is greater than 16 bytes
                        const __m128i _Data2 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_First2));

                        const void* _Tail2 = _First2;
                        _Advance_bytes(_Tail2, 16);

                        const void* _Mid1 = _Last1;
                        _Rewind_bytes(_Mid1, _Size_bytes_2);

                        const size_t _Size_diff_bytes = _Size_bytes_1 - _Size_bytes_2;
                        const void* _Stop1            = _First1;
                        _Advance_bytes(_Stop1, _Size_diff_bytes & 0xF);

#pragma warning(push)
#pragma warning(disable : 4324) // structure was padded due to alignment specifier
                        const auto _Check = [=, &_Mid1](unsigned long _Match) noexcept {
                            while (_Match != 0) {
                                const void* _Tmp1 = _Mid1;
                                unsigned long _Match_last_pos;

                                // CodeQL [SM02313] Result is always initialized: we just tested that _Match != 0.
                                _BitScanReverse(&_Match_last_pos, _Match);

                                bool _Match_1st_16 = true;

                                if (_Match_last_pos != 0) {
                                    _Advance_bytes(_Tmp1, _Match_last_pos * sizeof(_Ty));

                                    const __m128i _Match_data =
                                        _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Tmp1));
                                    const __m128i _Cmp_result = _mm_xor_si128(_Data2, _Match_data);

                                    if (!_mm_testz_si128(_Cmp_result, _Cmp_result)) {
                                        _Match_1st_16 = false;
                                    }
                                }

                                if (_Match_1st_16) {
                                    const void* _Tail1 = _Tmp1;
                                    _Advance_bytes(_Tail1, 16);

                                    if (memcmp(_Tail1, _Tail2, _Size_bytes_2 - 16) == 0) {
                                        _Mid1 = _Tmp1;
                                        return true;
                                    }
                                }

                                _Match ^= 1 << _Match_last_pos;
                            }

                            return false;
                        };
#pragma warning(pop)
                        // The very last part, just compare, as true match must start with first symbol
                        const __m128i _Data1_last = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Mid1));
                        const __m128i _Match_last = _mm_xor_si128(_Data2, _Data1_last);
                        if (_mm_testz_si128(_Match_last, _Match_last)) {
                            // Matched 16 bytes, check the rest
                            const void* _Tail1 = _Mid1;
                            _Advance_bytes(_Tail1, 16);

                            if (memcmp(_Tail1, _Tail2, _Size_bytes_2 - 16) == 0) {
                                return _Mid1;
                            }
                        }

                        // TRANSITION, DevCom-10689455, the code below could test with _mm_cmpestrc,
                        // if it has been fused with _mm_cmpestrm.

                        // The main part, match all characters
                        while (_Mid1 != _Stop1) {
                            _Rewind_bytes(_Mid1, 16);

                            const __m128i _Data1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Mid1));
                            const auto _Match    = _mm_cmpestrm(_Data2, _Part_size_el, _Data1, _Part_size_el, _Op);
                            const unsigned int _Match_val = _mm_cvtsi128_si32(_Match);
                            if (_Match_val != 0 && _Check(_Match_val)) {
                                return _Mid1;
                            }
                        }

                        // The first part, mask out already processed positions
                        if (const size_t _Tail_bytes_1 = _Size_diff_bytes & 0xF; _Tail_bytes_1 != 0) {
                            _Mid1                   = _First1;
                            const __m128i _Data1    = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Mid1));
                            const auto _Match       = _mm_cmpestrm(_Data2, _Part_size_el, _Data1, _Part_size_el, _Op);
                            const size_t _Tail_el_1 = _Tail_bytes_1 / sizeof(_Ty);
                            const unsigned int _Match_val = _mm_cvtsi128_si32(_Match) & ((1 << _Tail_el_1) - 1);
                            if (_Match_val != 0 && _Check(_Match_val)) {
                                return _Mid1;
                            }
                        }

                        return _Last1;
                    }
                }
            }

            return _Find_end_scalar_tail<_Ty>(_First1, _Last1, _First2, _Count2);
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
    } // namespace _Find_seq
} // unnamed namespace

extern "C" {

const void* __stdcall __std_search_1(
    const void* const _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Find_seq::_Search_impl<_Finding::_Find_traits_1, _Find_seq::_Find_seq_traits_neon_1, uint8_t>(
        _First1, _Last1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    return _Find_seq::_Search_impl<_Finding::_Find_traits_1, void, void, uint8_t>(_First1, _Last1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

const void* __stdcall __std_search_2(
    const void* const _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Find_seq::_Search_impl<_Finding::_Find_traits_2, _Find_seq::_Find_seq_traits_neon_2, uint16_t>(
        _First1, _Last1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    return _Find_seq::_Search_impl<_Finding::_Find_traits_2, _Find_seq::_Find_seq_traits_avx_2, void, uint16_t>(
        _First1, _Last1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

const void* __stdcall __std_search_4(
    const void* const _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Find_seq::_Search_impl<_Finding::_Find_traits_4, _Find_seq::_Find_seq_traits_neon_4, uint32_t>(
        _First1, _Last1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    return _Find_seq::_Search_impl<_Finding::_Find_traits_4, _Find_seq::_Find_seq_traits_avx_4,
        _Find_seq::_Find_seq_traits_sse_4, uint32_t>(_First1, _Last1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

const void* __stdcall __std_search_8(
    const void* const _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Find_seq::_Search_impl<_Finding::_Find_traits_8, _Find_seq::_Find_seq_traits_neon_8, uint64_t>(
        _First1, _Last1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    return _Find_seq::_Search_impl<_Finding::_Find_traits_8, _Find_seq::_Find_seq_traits_avx_8,
        _Find_seq::_Find_seq_traits_sse_8, uint64_t>(_First1, _Last1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}


const void* __stdcall __std_find_end_1(
    const void* const _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Find_seq::_Find_end_impl<_Finding::_Find_traits_1, _Find_seq::_Find_seq_traits_neon_1, uint8_t>(
        _First1, _Last1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    return _Find_seq::_Find_end_impl<_Finding::_Find_traits_1, _Find_seq::_Find_seq_traits_avx_1, void, uint8_t>(
        _First1, _Last1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

const void* __stdcall __std_find_end_2(
    const void* const _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Find_seq::_Find_end_impl<_Finding::_Find_traits_2, _Find_seq::_Find_seq_traits_neon_2, uint16_t>(
        _First1, _Last1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    return _Find_seq::_Find_end_impl<_Finding::_Find_traits_2, _Find_seq::_Find_seq_traits_avx_2, void, uint16_t>(
        _First1, _Last1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

const void* __stdcall __std_find_end_4(
    const void* const _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Find_seq::_Find_end_impl<_Finding::_Find_traits_4, _Find_seq::_Find_seq_traits_neon_4, uint32_t>(
        _First1, _Last1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    return _Find_seq::_Find_end_impl<_Finding::_Find_traits_4, _Find_seq::_Find_seq_traits_avx_4,
        _Find_seq::_Find_seq_traits_sse_4, uint32_t>(_First1, _Last1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

const void* __stdcall __std_find_end_8(
    const void* const _First1, const void* const _Last1, const void* const _First2, const size_t _Count2) noexcept {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Find_seq::_Find_end_impl<_Finding::_Find_traits_8, _Find_seq::_Find_seq_traits_neon_8, uint64_t>(
        _First1, _Last1, _First2, _Count2);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    return _Find_seq::_Find_end_impl<_Finding::_Find_traits_8, _Find_seq::_Find_seq_traits_avx_8,
        _Find_seq::_Find_seq_traits_sse_8, uint64_t>(_First1, _Last1, _First2, _Count2);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

} // extern "C"

namespace {
    namespace _Mismatching {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
        template <class _Ty>
        __declspec(noalias) size_t __stdcall _Mismatch_impl(
            const void* const _First1, const void* const _First2, const size_t _Count) noexcept {
            size_t _Result            = 0;
            const auto _First1_ch     = static_cast<const uint8_t*>(_First1);
            const auto _First2_ch     = static_cast<const uint8_t*>(_First2);
            const size_t _Count_bytes = _Count * sizeof(_Ty);

            const size_t _Count_bytes_32 = _Count_bytes & ~size_t{0x1F};
            for (; _Result != _Count_bytes_32; _Result += 0x20) {
                const auto _Elem1_lo = _Finding::_Find_traits_1::_Load_q(_First1_ch + _Result);
                const auto _Elem2_lo = _Finding::_Find_traits_1::_Load_q(_First2_ch + _Result);
                const auto _Elem1_hi = _Finding::_Find_traits_1::_Load_q(_First1_ch + _Result + 0x10);
                const auto _Elem2_hi = _Finding::_Find_traits_1::_Load_q(_First2_ch + _Result + 0x10);

                const auto _Cmp_lo = _Finding::_Find_traits_1::_Cmp_neon_q(_Elem1_lo, _Elem2_lo);
                const auto _Cmp_hi = _Finding::_Find_traits_1::_Cmp_neon_q(_Elem1_hi, _Elem2_hi);

                const auto _Any_mismatch = _Finding::_Find_traits_1::_Match_mask_ne(_Cmp_lo, _Cmp_hi);
                if (_Any_mismatch != 0) {
                    auto _Mask_lo = ~_Finding::_Find_traits_1::_Mask_q(_Cmp_lo);
                    if (_Mask_lo != 0) {
                        const auto _Offset = _Finding::_Get_first_h_pos_q(_Mask_lo);
                        return (_Result + _Offset) / sizeof(_Ty);
                    }

                    auto _Mask_hi      = ~_Finding::_Find_traits_1::_Mask_q(_Cmp_hi);
                    const auto _Offset = _Finding::_Get_first_h_pos_q(_Mask_hi) + 0x10;
                    return (_Result + _Offset) / sizeof(_Ty);
                }
            }

            if ((_Count_bytes & size_t{0x10}) != 0) { // use original _Count_bytes; we've read only 32-byte chunks
                const auto _Elem1 = _Finding::_Find_traits_1::_Load_q(_First1_ch + _Result);
                const auto _Elem2 = _Finding::_Find_traits_1::_Load_q(_First2_ch + _Result);
                const auto _Cmp   = _Finding::_Find_traits_1::_Cmp_neon_q(_Elem1, _Elem2);

                const auto _Mask = ~_Finding::_Find_traits_1::_Mask_q(_Cmp);
                if (_Mask != 0) {
                    const auto _Offset = _Finding::_Get_first_h_pos_q(_Mask);
                    return (_Result + _Offset) / sizeof(_Ty);
                }

                _Result += 0x10;
            }

            if constexpr (sizeof(_Ty) < 8) {
                // use original _Count_bytes; we've read only 16/32-byte chunks
                if ((_Count_bytes & size_t{0x08}) != 0) {
                    const auto _Elem1 = _Finding::_Find_traits_1::_Load(_First1_ch + _Result);
                    const auto _Elem2 = _Finding::_Find_traits_1::_Load(_First2_ch + _Result);
                    const auto _Cmp   = _Finding::_Find_traits_1::_Cmp_neon(_Elem1, _Elem2);

                    const auto _Mask = ~_Finding::_Find_traits_1::_Mask(_Cmp);
                    if (_Mask != 0) {
                        const auto _Offset = _Finding::_Get_first_h_pos_d(_Mask);
                        return (_Result + _Offset) / sizeof(_Ty);
                    }

                    _Result += 0x08;
                }
            }

            _Result /= sizeof(_Ty);

            const auto _First1_el = static_cast<const _Ty*>(_First1);
            const auto _First2_el = static_cast<const _Ty*>(_First2);

            for (; _Result != _Count; ++_Result) {
                if (_First1_el[_Result] != _First2_el[_Result]) {
                    break;
                }
            }

            return _Result;
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        template <class _Ty>
        __declspec(noalias) size_t __stdcall _Mismatch_impl(
            const void* const _First1, const void* const _First2, const size_t _Count) noexcept {
            size_t _Result = 0;

            const auto _First1_ch = static_cast<const char*>(_First1);
            const auto _First2_ch = static_cast<const char*>(_First2);

            if (_Use_avx2()) {
                _Zeroupper_on_exit _Guard; // TRANSITION, DevCom-10331414

                const size_t _Count_bytes          = _Count * sizeof(_Ty);
                const size_t _Count_bytes_avx_full = _Count_bytes & ~size_t{0x1F};

                for (; _Result != _Count_bytes_avx_full; _Result += 0x20) {
                    const __m256i _Elem1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_First1_ch + _Result));
                    const __m256i _Elem2 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_First2_ch + _Result));
                    const __m256i _Cmp   = _mm256_cmpeq_epi8(_Elem1, _Elem2);
                    const auto _Bingo    = ~static_cast<unsigned int>(_mm256_movemask_epi8(_Cmp));
                    if (_Bingo != 0) {
                        return (_Result + _tzcnt_u32(_Bingo)) / sizeof(_Ty);
                    }
                }

                const size_t _Count_tail = _Count_bytes & size_t{0x1C};

                if (_Count_tail != 0) {
                    const __m256i _Tail_mask = _Avx2_tail_mask_32(_Count_tail);
                    const __m256i _Elem1 =
                        _mm256_maskload_epi32(reinterpret_cast<const int*>(_First1_ch + _Result), _Tail_mask);
                    const __m256i _Elem2 =
                        _mm256_maskload_epi32(reinterpret_cast<const int*>(_First2_ch + _Result), _Tail_mask);

                    const __m256i _Cmp = _mm256_cmpeq_epi8(_Elem1, _Elem2);
                    const auto _Bingo  = ~static_cast<unsigned int>(_mm256_movemask_epi8(_Cmp));
                    if (_Bingo != 0) {
                        return (_Result + _tzcnt_u32(_Bingo)) / sizeof(_Ty);
                    }

                    _Result += _Count_tail;
                }

                _Result /= sizeof(_Ty);

                if constexpr (sizeof(_Ty) >= 4) {
                    return _Result;
                }
            } else if (_Use_sse42()) {
                const size_t _Count_bytes_sse = (_Count * sizeof(_Ty)) & ~size_t{0xF};

                for (; _Result != _Count_bytes_sse; _Result += 0x10) {
                    const __m128i _Elem1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_First1_ch + _Result));
                    const __m128i _Elem2 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_First2_ch + _Result));
                    const __m128i _Cmp   = _mm_cmpeq_epi8(_Elem1, _Elem2);
                    const auto _Bingo    = static_cast<unsigned int>(_mm_movemask_epi8(_Cmp)) ^ 0xFFFF;
                    if (_Bingo != 0) {
                        unsigned long _Offset;
                        // CodeQL [SM02313] _Offset is always initialized: we just tested `if (_Bingo != 0)`.
                        _BitScanForward(&_Offset, _Bingo);
                        return (_Result + _Offset) / sizeof(_Ty);
                    }
                }

                _Result /= sizeof(_Ty);
            }

            const auto _First1_el = static_cast<const _Ty*>(_First1);
            const auto _First2_el = static_cast<const _Ty*>(_First2);

            for (; _Result != _Count; ++_Result) {
                if (_First1_el[_Result] != _First2_el[_Result]) {
                    break;
                }
            }

            return _Result;
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
    } // namespace _Mismatching
} // unnamed namespace

extern "C" {

__declspec(noalias) size_t __stdcall __std_mismatch_1(
    const void* const _First1, const void* const _First2, const size_t _Count) noexcept {
    return _Mismatching::_Mismatch_impl<uint8_t>(_First1, _First2, _Count);
}

__declspec(noalias) size_t __stdcall __std_mismatch_2(
    const void* const _First1, const void* const _First2, const size_t _Count) noexcept {
    return _Mismatching::_Mismatch_impl<uint16_t>(_First1, _First2, _Count);
}

__declspec(noalias) size_t __stdcall __std_mismatch_4(
    const void* const _First1, const void* const _First2, const size_t _Count) noexcept {
    return _Mismatching::_Mismatch_impl<uint32_t>(_First1, _First2, _Count);
}

__declspec(noalias) size_t __stdcall __std_mismatch_8(
    const void* const _First1, const void* const _First2, const size_t _Count) noexcept {
    return _Mismatching::_Mismatch_impl<uint64_t>(_First1, _First2, _Count);
}

} // extern "C"

namespace {
    namespace _Replacing {
        template <class _Ty>
        __declspec(noalias) void __stdcall _Replace_fallback(
            void* const _First, void* const _Last, const _Ty _Old_val, const _Ty _New_val) noexcept {
            for (auto _Cur = static_cast<_Ty*>(_First); _Cur != _Last; ++_Cur) {
                if (*_Cur == _Old_val) {
                    *_Cur = _New_val;
                }
            }
        }

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
        struct _Traits_1_sve {
            static svuint8_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                return svld1(_Pred, static_cast<const uint8_t*>(_Ptr));
            }

            static svuint8_t _Set(const uint8_t _Val) noexcept {
                return svdup_n_u8(_Val);
            }

            static svbool_t _Cmp(const svbool_t _Pred, const svuint8_t _Lhs, const svuint8_t _Rhs) noexcept {
                return svcmpeq(_Pred, _Lhs, _Rhs);
            }

            static void _Store(const svbool_t _Pred, void* const _Ptr, const svuint8_t _Val) noexcept {
                svst1(_Pred, static_cast<uint8_t*>(_Ptr), _Val);
            }
        };

        struct _Traits_2_sve {
            static svuint16_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                return svld1(_Pred, static_cast<const uint16_t*>(_Ptr));
            }

            static svuint16_t _Set(const uint16_t _Val) noexcept {
                return svdup_n_u16(_Val);
            }

            static svbool_t _Cmp(const svbool_t _Pred, const svuint16_t _Lhs, const svuint16_t _Rhs) noexcept {
                return svcmpeq(_Pred, _Lhs, _Rhs);
            }

            static void _Store(const svbool_t _Pred, void* const _Ptr, const svuint16_t _Val) noexcept {
                svst1(_Pred, static_cast<uint16_t*>(_Ptr), _Val);
            }
        };

        struct _Traits_4_sve {
            static svuint32_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                return svld1(_Pred, static_cast<const uint32_t*>(_Ptr));
            }

            static svuint32_t _Set(const uint32_t _Val) noexcept {
                return svdup_n_u32(_Val);
            }

            static svbool_t _Cmp(const svbool_t _Pred, const svuint32_t _Lhs, const svuint32_t _Rhs) noexcept {
                return svcmpeq(_Pred, _Lhs, _Rhs);
            }

            static void _Store(const svbool_t _Pred, void* const _Ptr, const svuint32_t _Val) noexcept {
                svst1(_Pred, static_cast<uint32_t*>(_Ptr), _Val);
            }
        };

        struct _Traits_8_sve {
            static svuint64_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                return svld1(_Pred, static_cast<const uint64_t*>(_Ptr));
            }

            static svuint64_t _Set(const uint64_t _Val) noexcept {
                return svdup_n_u64(_Val);
            }

            static svbool_t _Cmp(const svbool_t _Pred, const svuint64_t _Lhs, const svuint64_t _Rhs) noexcept {
                return svcmpeq(_Pred, _Lhs, _Rhs);
            }

            static void _Store(const svbool_t _Pred, void* const _Ptr, const svuint64_t _Val) noexcept {
                svst1(_Pred, static_cast<uint64_t*>(_Ptr), _Val);
            }
        };

        // IMPORTANT: __declspec(noinline) is necessary because any use of SVE intrinsics
        // will generate an SVE prologue outside of branches like `if (_Use_FEAT_SVE())`.
        template <class _Traits, class _Ty>
        __declspec(noalias) __declspec(noinline) void __stdcall _Replace_sve(
            void* _First, void* const _Last, const _Ty _Old_val, const _Ty _New_val) noexcept {
            const size_t _Sve_vl_bytes  = _Get_sve_vl_bytes();
            const size_t _Size_bytes    = _Byte_length(_First, _Last);
            const size_t _Full_vl_bytes = _Size_bytes & ~size_t{_Sve_vl_bytes - 1};

            const void* _Stop_at = _First;
            _Advance_bytes(_Stop_at, _Full_vl_bytes);

            const auto _Comparand   = _Traits::_Set(_Old_val);
            const auto _Replacement = _Traits::_Set(_New_val);

            const auto _True = svptrue_b8();
            while (_First != _Stop_at) {
                const auto _Data = _Traits::_Load(_True, _First);
                const auto _Mask = _Traits::_Cmp(_True, _Data, _Comparand);
                _Traits::_Store(_Mask, _First, _Replacement);
                _Advance_bytes(_First, _Sve_vl_bytes);
            }

            if (const size_t _Tail_length = _Size_bytes & size_t{_Sve_vl_bytes - 1}; _Tail_length != 0) {
                const auto _Tail_mask = svwhilelt_b8(size_t{0}, _Tail_length);
                const auto _Data      = _Traits::_Load(_Tail_mask, _First);
                const auto _Mask      = _Traits::_Cmp(_Tail_mask, _Data, _Comparand);
                _Traits::_Store(_Mask, _First, _Replacement);
            }
        }

        template <class _Traits, class _Ty>
        __declspec(noalias) void __stdcall _Replace_impl(
            void* _First, void* const _Last, const _Ty _Old_val, const _Ty _New_val) noexcept {
            if (_Use_FEAT_SVE()) {
                _Replace_sve<_Traits>(_First, _Last, _Old_val, _New_val);
            } else {
                _Replace_fallback(_First, _Last, _Old_val, _New_val);
            }
        }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        template <class _Traits, class _Ty>
        __declspec(noalias) void __stdcall _Replace_copy_impl(
            const void* _First, const void* const _Last, void* _Dest, const _Ty _Old_val, const _Ty _New_val) noexcept {
            const size_t _Size_bytes = _Byte_length(_First, _Last);

            if (const size_t _Size = _Size_bytes & ~size_t{0x1F}; _Size != 0) {
                const auto _Comparand   = _Traits::_Set_neon_q(_Old_val);
                const auto _Replacement = _Traits::_Set_neon_q(_New_val);
                const void* _Stop_at    = _First;
                _Advance_bytes(_Stop_at, _Size);

                do {
                    const auto _Data_lo = _Traits::_Load_q(static_cast<const uint8_t*>(_First) + 0);
                    const auto _Data_hi = _Traits::_Load_q(static_cast<const uint8_t*>(_First) + 16);

                    const auto _Mask_lo = _Traits::_Cmp_neon_q(_Data_lo, _Comparand);
                    const auto _Mask_hi = _Traits::_Cmp_neon_q(_Data_hi, _Comparand);

                    const auto _Val_lo = _Traits::_Blend_q(_Data_lo, _Replacement, _Mask_lo);
                    const auto _Val_hi = _Traits::_Blend_q(_Data_hi, _Replacement, _Mask_hi);

                    _Traits::_Store_q(static_cast<uint8_t*>(_Dest) + 0, _Val_lo);
                    _Traits::_Store_q(static_cast<uint8_t*>(_Dest) + 16, _Val_hi);

                    _Advance_bytes(_First, 32);
                    _Advance_bytes(_Dest, 32);
                } while (_First != _Stop_at);
            }

            if ((_Size_bytes & size_t{0x10}) != 0) { // use original _Size_bytes; we've read only 32-byte chunks
                const auto _Comparand   = _Traits::_Set_neon_q(_Old_val);
                const auto _Replacement = _Traits::_Set_neon_q(_New_val);

                const auto _Data = _Traits::_Load_q(_First);
                const auto _Mask = _Traits::_Cmp_neon_q(_Data, _Comparand);
                const auto _Val  = _Traits::_Blend_q(_Data, _Replacement, _Mask);

                _Traits::_Store_q(_Dest, _Val);

                _Advance_bytes(_First, 16);
                _Advance_bytes(_Dest, 16);
            }

            if constexpr (sizeof(_Ty) < 8) {
                if ((_Size_bytes & size_t{0x08}) != 0) { // use original _Size_bytes; we've read only 16/32-byte chunks
                    const auto _Comparand   = _Traits::_Set_neon(_Old_val);
                    const auto _Replacement = _Traits::_Set_neon(_New_val);

                    const auto _Data = _Traits::_Load(_First);
                    const auto _Mask = _Traits::_Cmp_neon(_Data, _Comparand);
                    const auto _Val  = _Traits::_Blend(_Data, _Replacement, _Mask);

                    _Traits::_Store(_Dest, _Val);

                    _Advance_bytes(_First, 8);
                    _Advance_bytes(_Dest, 8);
                }
            }

            auto _Ptr_dest = static_cast<_Ty*>(_Dest);
// Avoid auto-vectorization of the scalar tail, as this is not beneficial for performance.
#pragma loop(no_vector)
            for (auto _Ptr_src = static_cast<const _Ty*>(_First); _Ptr_src != _Last; ++_Ptr_src) {
                const _Ty _Val = *_Ptr_src;
                *_Ptr_dest     = _Val == _Old_val ? _New_val : _Val;
                ++_Ptr_dest;
            }
        }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        template <class _Traits, class _Ty>
        __declspec(noalias) void __stdcall _Replace_copy_impl(
            const void* _First, const void* const _Last, void* _Dest, const _Ty _Old_val, const _Ty _New_val) noexcept {
            const size_t _Size_bytes = _Byte_length(_First, _Last);

            if (const size_t _Avx_size = _Size_bytes & ~size_t{0x1F}; _Avx_size != 0 && _Use_avx2()) {
                const __m256i _Comparand   = _Traits::_Set_avx(_Old_val);
                const __m256i _Replacement = _Traits::_Set_avx(_New_val);
                const void* _Stop_at       = _First;
                _Advance_bytes(_Stop_at, _Avx_size);

                do {
                    const __m256i _Data = _mm256_loadu_si256(static_cast<const __m256i*>(_First));
                    const __m256i _Mask = _Traits::_Cmp_avx(_Data, _Comparand);
                    const __m256i _Val  = _mm256_blendv_epi8(_Data, _Replacement, _Mask);

                    _mm256_storeu_si256(static_cast<__m256i*>(_Dest), _Val);

                    _Advance_bytes(_First, 32);
                    _Advance_bytes(_Dest, 32);
                } while (_First != _Stop_at);

                if (const size_t _Avx_tail_size = _Size_bytes & 0x1C; _Avx_tail_size != 0) {
                    const __m256i _Tail_mask = _Avx2_tail_mask_32(_Avx_tail_size);
                    const __m256i _Data      = _mm256_maskload_epi32(static_cast<const int*>(_First), _Tail_mask);
                    const __m256i _Mask      = _Traits::_Cmp_avx(_Data, _Comparand);
                    const __m256i _Val       = _mm256_blendv_epi8(_Data, _Replacement, _Mask);

                    _mm256_maskstore_epi32(static_cast<int*>(_Dest), _Tail_mask, _Val);

                    _Advance_bytes(_First, _Avx_tail_size);
                    _Advance_bytes(_Dest, _Avx_tail_size);
                }

                _mm256_zeroupper(); // TRANSITION, DevCom-10331414

                if constexpr (sizeof(_Ty) >= 4) {
                    return;
                }
            } else if (const size_t _Sse_size = _Size_bytes & ~size_t{0xF}; _Sse_size != 0 && _Use_sse42()) {
                const __m128i _Comparand   = _Traits::_Set_sse(_Old_val);
                const __m128i _Replacement = _Traits::_Set_sse(_New_val);
                const void* _Stop_at       = _First;
                _Advance_bytes(_Stop_at, _Sse_size);

                do {
                    const __m128i _Data = _mm_loadu_si128(static_cast<const __m128i*>(_First));
                    const __m128i _Mask = _Traits::_Cmp_sse(_Data, _Comparand);
                    const __m128i _Val  = _mm_blendv_epi8(_Data, _Replacement, _Mask);

                    _mm_storeu_si128(static_cast<__m128i*>(_Dest), _Val);

                    _Advance_bytes(_First, 16);
                    _Advance_bytes(_Dest, 16);
                } while (_First != _Stop_at);
            }
            auto _Ptr_dest = static_cast<_Ty*>(_Dest);
            for (auto _Ptr_src = static_cast<const _Ty*>(_First); _Ptr_src != _Last; ++_Ptr_src) {
                const _Ty _Val = *_Ptr_src;
                *_Ptr_dest     = _Val == _Old_val ? _New_val : _Val;
                ++_Ptr_dest;
            }
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
    } // namespace _Replacing
} // unnamed namespace

extern "C" {

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
__declspec(noalias) void __stdcall __std_replace_1(
    void* const _First, void* const _Last, const uint8_t _Old_val, const uint8_t _New_val) noexcept {
    _Replacing::_Replace_impl<_Replacing::_Traits_1_sve>(_First, _Last, _Old_val, _New_val);
}

__declspec(noalias) void __stdcall __std_replace_2(
    void* const _First, void* const _Last, const uint16_t _Old_val, const uint16_t _New_val) noexcept {
    _Replacing::_Replace_impl<_Replacing::_Traits_2_sve>(_First, _Last, _Old_val, _New_val);
}

__declspec(noalias) void __stdcall __std_replace_4(
    void* const _First, void* const _Last, const uint32_t _Old_val, const uint32_t _New_val) noexcept {
    _Replacing::_Replace_impl<_Replacing::_Traits_4_sve>(_First, _Last, _Old_val, _New_val);
}

__declspec(noalias) void __stdcall __std_replace_8(
    void* const _First, void* const _Last, const uint64_t _Old_val, const uint64_t _New_val) noexcept {
    _Replacing::_Replace_impl<_Replacing::_Traits_8_sve>(_First, _Last, _Old_val, _New_val);
}
#else // ^^^ defined(_M_ARM64) / !defined(_M_ARM64) vvv
__declspec(noalias) void __stdcall __std_replace_4(
    void* _First, void* const _Last, const uint32_t _Old_val, const uint32_t _New_val) noexcept {
#if !defined(_M_ARM64EC) // not ARM64EC, which lacks AVX2
    if (_Use_avx2()) {
        const __m256i _Comparand   = _mm256_broadcastd_epi32(_mm_cvtsi32_si128(_Old_val));
        const __m256i _Replacement = _mm256_broadcastd_epi32(_mm_cvtsi32_si128(_New_val));
        const size_t _Full_length  = _Byte_length(_First, _Last);

        void* _Stop_at = _First;
        _Advance_bytes(_Stop_at, _Full_length & ~size_t{0x1F});

        while (_First != _Stop_at) {
            const __m256i _Data = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_First));
            const __m256i _Mask = _mm256_cmpeq_epi32(_Comparand, _Data);
            _mm256_maskstore_epi32(reinterpret_cast<int*>(_First), _Mask, _Replacement);

            _Advance_bytes(_First, 32);
        }

        if (const size_t _Tail_length = _Full_length & 0x1C; _Tail_length != 0) {
            const __m256i _Tail_mask = _Avx2_tail_mask_32(_Tail_length);
            const __m256i _Data      = _mm256_maskload_epi32(reinterpret_cast<const int*>(_First), _Tail_mask);
            const __m256i _Mask      = _mm256_and_si256(_mm256_cmpeq_epi32(_Comparand, _Data), _Tail_mask);
            _mm256_maskstore_epi32(reinterpret_cast<int*>(_First), _Mask, _Replacement);
        }

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
        return;
    }
#endif // ^^^ !defined(_M_ARM64EC) ^^^

    _Replacing::_Replace_fallback(_First, _Last, _Old_val, _New_val);
}

__declspec(noalias) void __stdcall __std_replace_8(
    void* _First, void* const _Last, const uint64_t _Old_val, const uint64_t _New_val) noexcept {
#if !defined(_M_ARM64EC) // not ARM64EC, which lacks AVX2
    if (_Use_avx2()) {
#ifdef _WIN64
        const __m256i _Comparand   = _mm256_broadcastq_epi64(_mm_cvtsi64_si128(_Old_val));
        const __m256i _Replacement = _mm256_broadcastq_epi64(_mm_cvtsi64_si128(_New_val));
#else // ^^^ 64-bit / 32-bit, workaround, _mm_cvtsi64_si128 does not compile vvv
        const __m256i _Comparand   = _mm256_set1_epi64x(_Old_val);
        const __m256i _Replacement = _mm256_set1_epi64x(_New_val);
#endif // ^^^ 32-bit ^^^
        const size_t _Full_length = _Byte_length(_First, _Last);

        void* _Stop_at = _First;
        _Advance_bytes(_Stop_at, _Full_length & ~size_t{0x1F});

        while (_First != _Stop_at) {
            const __m256i _Data = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_First));
            const __m256i _Mask = _mm256_cmpeq_epi64(_Comparand, _Data);
            _mm256_maskstore_epi64(reinterpret_cast<long long*>(_First), _Mask, _Replacement);

            _Advance_bytes(_First, 32);
        }

        if (const size_t _Tail_length = _Full_length & 0x18; _Tail_length != 0) {
            const __m256i _Tail_mask = _Avx2_tail_mask_32(_Tail_length);
            const __m256i _Data      = _mm256_maskload_epi64(reinterpret_cast<const long long*>(_First), _Tail_mask);
            const __m256i _Mask      = _mm256_and_si256(_mm256_cmpeq_epi64(_Comparand, _Data), _Tail_mask);
            _mm256_maskstore_epi64(reinterpret_cast<long long*>(_First), _Mask, _Replacement);
        }

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
        return;
    }
#endif // ^^^ !defined(_M_ARM64EC) ^^^

    _Replacing::_Replace_fallback(_First, _Last, _Old_val, _New_val);
}
#endif // ^^^ !defined(_M_ARM64) ^^^

__declspec(noalias) void __stdcall __std_replace_copy_1(const void* const _First, const void* const _Last,
    void* const _Dest, const uint8_t _Old_val, const uint8_t _New_val) noexcept {
    _Replacing::_Replace_copy_impl<_Finding::_Find_traits_1>(_First, _Last, _Dest, _Old_val, _New_val);
}

__declspec(noalias) void __stdcall __std_replace_copy_2(const void* const _First, const void* const _Last,
    void* const _Dest, const uint16_t _Old_val, const uint16_t _New_val) noexcept {
    _Replacing::_Replace_copy_impl<_Finding::_Find_traits_2>(_First, _Last, _Dest, _Old_val, _New_val);
}

__declspec(noalias) void __stdcall __std_replace_copy_4(const void* const _First, const void* const _Last,
    void* const _Dest, const uint32_t _Old_val, const uint32_t _New_val) noexcept {
    _Replacing::_Replace_copy_impl<_Finding::_Find_traits_4>(_First, _Last, _Dest, _Old_val, _New_val);
}

__declspec(noalias) void __stdcall __std_replace_copy_8(const void* const _First, const void* const _Last,
    void* const _Dest, const uint64_t _Old_val, const uint64_t _New_val) noexcept {
    _Replacing::_Replace_copy_impl<_Finding::_Find_traits_8>(_First, _Last, _Dest, _Old_val, _New_val);
}

} // extern "C"

namespace {
    namespace _Removing {
        // 'remove' and 'unique': form bit mask based on matches, then do _mm_shuffle_epi8/_mm256_permutevar8x32_epi32
        // to the destination with removed matches; the shuffle pattern is taken from a lookup table using the bit mask.
        // After writing to dest, shift the dest pointer by the mismatch count.
        // There will be redundant elements written, and they will be subsequently overwritten by overlapped writes.
        //
        // 'unique': the bit mask is formed by comparing against shifted self. 'adjacent_find' must precede this
        // to avoid a load overlapping a just stored vector (store buffer stall).
        //
        // Non '_copy' flavors: store directly, the data past the returned iterator must be ignored anyway.
        // '_copy' flavors: can't write more than expected, use intermediate buffer and then copy to dest.

        template <class _Ty>
        void* _Remove_fallback(
            const void* const _First, const void* const _Last, void* const _Out, const _Ty _Val) noexcept {
            const _Ty* _Src = reinterpret_cast<const _Ty*>(_First);
            _Ty* _Dest      = reinterpret_cast<_Ty*>(_Out);

            while (_Src != _Last) {
                if (*_Src != _Val) {
                    *_Dest = *_Src;
                    ++_Dest;
                }

                ++_Src;
            }

            return _Dest;
        }

        template <class _Ty>
        void* _Unique_fallback(const void* const _First, const void* const _Last, void* const _Dest) noexcept {
            _Ty* _Out       = reinterpret_cast<_Ty*>(_Dest);
            const _Ty* _Src = reinterpret_cast<const _Ty*>(_First);

            while (_Src != _Last) {
                if (*_Src != *_Out) {
                    ++_Out;
                    *_Out = *_Src;
                }

                ++_Src;
            }

            ++_Out;
            return _Out;
        }

        template <size_t _Size_v, size_t _Size_h>
        struct _Tables {
            uint8_t _Shuf[_Size_v][_Size_h];
            uint8_t _Size[_Size_v];
        };

        template <size_t _Size_v, size_t _Size_h>
        constexpr auto _Make_tables(const uint32_t _Mul, const uint32_t _Ew) {
            _Tables<_Size_v, _Size_h> _Result;

            for (uint32_t _Vx = 0; _Vx != _Size_v; ++_Vx) {
                uint32_t _Nx = 0;

                // Make shuffle mask for pshufb / vpermd corresponding to _Vx bit value.
                // Every bit set corresponds to an element skipped.
                for (uint32_t _Hx = 0; _Hx != _Size_h / _Ew; ++_Hx) {
                    if ((_Vx & (1 << _Hx)) == 0) {
                        // Inner loop needed for cases where the shuffle mask operates on element parts rather than
                        // whole elements; for whole elements there would be one iteration.
                        for (uint32_t _Ex = 0; _Ex != _Ew; ++_Ex) {
                            _Result._Shuf[_Vx][_Nx * _Ew + _Ex] = static_cast<uint8_t>(_Hx * _Ew + _Ex);
                        }
                        ++_Nx;
                    }
                }

                // Size of elements that are not removed in bytes.
                _Result._Size[_Vx] = static_cast<uint8_t>(_Nx * _Mul);

                // Fill the remaining with arbitrary elements.
                // It is not possible to leave them untouched while keeping this optimization efficient.
                // This should not be a problem though, as they should be either overwritten by the next step,
                // or left in the removed range.
                for (; _Nx != _Size_h / _Ew; ++_Nx) {
                    // Inner loop needed for cases where the shuffle mask operates on element parts rather than whole
                    // elements; for whole elements there would be one iteration.
                    for (uint32_t _Ex = 0; _Ex != _Ew; ++_Ex) {
                        _Result._Shuf[_Vx][_Nx * _Ew + _Ex] = static_cast<uint8_t>(_Nx * _Ew + _Ex);
                    }
                }
            }

            return _Result;
        }

#if defined(_M_ARM64) || defined(_M_ARM64EC)
        constexpr auto _Tables_1_neon = _Make_tables<256, 8>(1, 1);
        constexpr auto _Tables_2_neon = _Make_tables<256, 16>(2, 2);
        constexpr auto _Tables_4_neon = _Make_tables<16, 16>(4, 4);

        struct _Neon_1 {
            static constexpr size_t _Elem_size = 1;
            static constexpr size_t _Step      = 8;
            using _Vec_t                       = uint8x8_t;

            static _Vec_t _Set(const uint8_t _Val) noexcept {
                return vdup_n_u8(_Val);
            }

            static _Vec_t _Load(const void* const _Ptr) noexcept {
                return vld1_u8(static_cast<const uint8_t*>(_Ptr));
            }

            static uint32_t _Mask(const _Vec_t _First, const _Vec_t _Second) noexcept {
                const auto _Cmp = vceq_u8(_First, _Second);
                uint64_t _Val   = vget_lane_u64(vreinterpret_u64_u8(_Cmp), 0);
                _Val &= 0x8080808080808080ull;
                _Val *= 0x02040810204081ull;
                return static_cast<uint32_t>(_Val >> 56);
            }

            static void* _Store_masked(void* _Out, const _Vec_t _Src, const uint32_t _Bingo) noexcept {
                const auto _Shuf = vld1_u8(_Tables_1_neon._Shuf[_Bingo]);
                const auto _Dest = vtbl1_u8(_Src, _Shuf);
                vst1_u8(static_cast<uint8_t*>(_Out), _Dest);
                _Advance_bytes(_Out, _Tables_1_neon._Size[_Bingo]);
                return _Out;
            }
        };

        struct _Neon_2 {
            static constexpr size_t _Elem_size = 2;
            static constexpr size_t _Step      = 16;
            using _Vec_t                       = uint16x8_t;

            static _Vec_t _Set(const uint16_t _Val) noexcept {
                return vdupq_n_u16(_Val);
            }

            static _Vec_t _Load(const void* const _Ptr) noexcept {
                return vld1q_u16(static_cast<const uint16_t*>(_Ptr));
            }

            static uint32_t _Mask(const _Vec_t _First, const _Vec_t _Second) noexcept {
                static constexpr uint16_t _Weights_arr[8] = {1, 2, 4, 8, 16, 32, 64, 128};
                const auto _Weights                       = vld1q_u16(_Weights_arr);

                const auto _Cmp  = vceqq_u16(_First, _Second);
                const auto _Bits = vandq_u16(_Cmp, _Weights);
                return vaddvq_u16(_Bits);
            }

            static void* _Store_masked(void* _Out, const _Vec_t _Src, const uint32_t _Bingo) noexcept {
                const auto _Shuf = vld1q_u8(_Tables_2_neon._Shuf[_Bingo]);
                const auto _Dest = vreinterpretq_u16_u8(vqtbl1q_u8(vreinterpretq_u8_u16(_Src), _Shuf));
                vst1q_u16(static_cast<uint16_t*>(_Out), _Dest);
                _Advance_bytes(_Out, _Tables_2_neon._Size[_Bingo]);
                return _Out;
            }
        };

        struct _Neon_4 {
            static constexpr size_t _Elem_size = 4;
            static constexpr size_t _Step      = 16;
            using _Vec_t                       = uint32x4_t;

            static _Vec_t _Set(const uint32_t _Val) noexcept {
                return vdupq_n_u32(_Val);
            }

            static _Vec_t _Load(const void* const _Ptr) noexcept {
                return vld1q_u32(static_cast<const uint32_t*>(_Ptr));
            }

            static uint32_t _Mask(const _Vec_t _First, const _Vec_t _Second) noexcept {
                static constexpr uint32_t _Weights_arr[4] = {1, 2, 4, 8};
                const auto _Weights                       = vld1q_u32(_Weights_arr);

                const auto _Cmp  = vceqq_u32(_First, _Second);
                const auto _Bits = vandq_u32(_Cmp, _Weights);
                return vaddvq_u32(_Bits);
            }

            static void* _Store_masked(void* _Out, const _Vec_t _Src, const uint32_t _Bingo) noexcept {
                const auto _Shuf = vld1q_u8(_Tables_4_neon._Shuf[_Bingo]);
                const auto _Dest = vreinterpretq_u32_u8(vqtbl1q_u8(vreinterpretq_u8_u32(_Src), _Shuf));
                vst1q_u32(static_cast<uint32_t*>(_Out), _Dest);
                _Advance_bytes(_Out, _Tables_4_neon._Size[_Bingo]);
                return _Out;
            }
        };

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
        enum class _Alg { _Remove, _Remove_copy };

        struct _Sve_8 {
            using _Vec_t = svuint64_t;

            static size_t _Step() noexcept {
                return _Get_sve_vl_bytes() / 8; // i.e. svcntd()
            }

            static svbool_t _Whilelt(const size_t _Op1, const size_t _Op2) noexcept {
                return svwhilelt_b64(_Op1, _Op2);
            }

            static _Vec_t _Set(const uint64_t _Val) noexcept {
                return svdup_n_u64(_Val);
            }

            static _Vec_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                return svld1(_Pred, static_cast<const uint64_t*>(_Ptr));
            }

            static svbool_t _Cmpne(const svbool_t _Pred, const _Vec_t _Data, const _Vec_t _Comparand) noexcept {
                return svcmpne(_Pred, _Data, _Comparand);
            }

            static _Vec_t _Compact(const svbool_t _Mask, const _Vec_t _Data) noexcept {
                return svcompact(_Mask, _Data);
            }

            template <_Alg _Kind>
            static void* _Store_masked(
                const svbool_t _Pred, void* _Out, const _Vec_t _Data, const svbool_t _Mask) noexcept {
                const auto _N_elems = svcntp_b64(_Pred, _Mask);
                if constexpr (_Kind == _Alg::_Remove) {
                    // We use _Pred, rather than whilelt(0, _Size) to save an instruction.
                    // This is fine because we allow redundant elements to be written.
                    svst1(_Pred, static_cast<uint64_t*>(_Out), _Data);
                } else {
                    static_assert(_Kind == _Alg::_Remove_copy);
                    const auto _Store_pred = svwhilelt_b64(size_t{0}, _N_elems);
                    svst1(_Store_pred, static_cast<uint64_t*>(_Out), _Data);
                }
                const auto _Size = _N_elems * sizeof(uint64_t);
                _Advance_bytes(_Out, _Size);
                return _Out;
            }
        };

        struct _Sve_4 {
            using _Vec_t = svuint32_t;

            static size_t _Step() noexcept {
                return _Get_sve_vl_bytes() / 4; // i.e. svcntw()
            }

            static svbool_t _Whilelt(const size_t _Op1, const size_t _Op2) noexcept {
                return svwhilelt_b32(_Op1, _Op2);
            }

            static _Vec_t _Set(const uint32_t _Val) noexcept {
                return svdup_n_u32(_Val);
            }

            static _Vec_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                return svld1(_Pred, static_cast<const uint32_t*>(_Ptr));
            }

            static svbool_t _Cmpne(const svbool_t _Pred, const _Vec_t _Data, const _Vec_t _Comparand) noexcept {
                return svcmpne(_Pred, _Data, _Comparand);
            }

            static _Vec_t _Compact(const svbool_t _Mask, const _Vec_t _Data) noexcept {
                return svcompact(_Mask, _Data);
            }

            template <_Alg _Kind>
            static void* _Store_masked(
                const svbool_t _Pred, void* _Out, const _Vec_t _Data, const svbool_t _Mask) noexcept {
                const auto _N_elems = svcntp_b32(_Pred, _Mask);
                if constexpr (_Kind == _Alg::_Remove) {
                    // We use _Pred, rather than whilelt(0, _Size) to save an instruction.
                    // This is fine because we allow redundant elements to be written.
                    svst1(_Pred, static_cast<uint32_t*>(_Out), _Data);
                } else {
                    static_assert(_Kind == _Alg::_Remove_copy);
                    const auto _Store_pred = svwhilelt_b32(size_t{0}, _N_elems);
                    svst1(_Store_pred, static_cast<uint32_t*>(_Out), _Data);
                }
                const auto _Size = _N_elems * sizeof(uint32_t);
                _Advance_bytes(_Out, _Size);
                return _Out;
            }
        };

        struct _Sve_2 {
            using _Vec_t = _Sve_4::_Vec_t;

            static size_t _Step() noexcept {
                return _Sve_4::_Step();
            }

            static svbool_t _Whilelt(const size_t _Op1, const size_t _Op2) noexcept {
                return _Sve_4::_Whilelt(_Op1, _Op2);
            }

            static _Vec_t _Set(const uint16_t _Val) noexcept {
                return _Sve_4::_Set(static_cast<uint32_t>(_Val));
            }

            static _Vec_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                return svld1uh_u32(_Pred, static_cast<const uint16_t*>(_Ptr));
            }

            static svbool_t _Cmpne(const svbool_t _Pred, const _Vec_t _Data, const _Vec_t _Comparand) noexcept {
                return _Sve_4::_Cmpne(_Pred, _Data, _Comparand);
            }

            static _Vec_t _Compact(const svbool_t _Mask, const _Vec_t _Data) noexcept {
                return _Sve_4::_Compact(_Mask, _Data);
            }

            template <_Alg _Kind>
            static void* _Store_masked(
                const svbool_t _Pred, void* _Out, const _Vec_t _Data, const svbool_t _Mask) noexcept {
                const auto _N_elems = svcntp_b32(_Pred, _Mask);
                if constexpr (_Kind == _Alg::_Remove) {
                    // We use _Pred, rather than whilelt(0, _Size) to save an instruction.
                    // This is fine because we allow redundant elements to be written.
                    svst1h_u32(_Pred, static_cast<uint16_t*>(_Out), _Data);
                } else {
                    static_assert(_Kind == _Alg::_Remove_copy);
                    const auto _Store_pred = svwhilelt_b32(size_t{0}, _N_elems);
                    svst1h_u32(_Store_pred, static_cast<uint16_t*>(_Out), _Data);
                }
                const auto _Size = _N_elems * sizeof(uint16_t);
                _Advance_bytes(_Out, _Size);
                return _Out;
            }
        };

        struct _Sve_1 {
            using _Vec_t = _Sve_4::_Vec_t;

            static size_t _Step() noexcept {
                return _Sve_4::_Step();
            }

            static svbool_t _Whilelt(const size_t _Op1, const size_t _Op2) noexcept {
                return _Sve_4::_Whilelt(_Op1, _Op2);
            }

            static _Vec_t _Set(const uint8_t _Val) noexcept {
                return _Sve_4::_Set(static_cast<uint32_t>(_Val));
            }

            static _Vec_t _Load(const svbool_t _Pred, const void* const _Ptr) noexcept {
                return svld1ub_u32(_Pred, static_cast<const uint8_t*>(_Ptr));
            }

            static svbool_t _Cmpne(const svbool_t _Pred, const _Vec_t _Data, const _Vec_t _Comparand) noexcept {
                return _Sve_4::_Cmpne(_Pred, _Data, _Comparand);
            }

            static _Vec_t _Compact(const svbool_t _Mask, const _Vec_t _Data) noexcept {
                return _Sve_4::_Compact(_Mask, _Data);
            }

            template <_Alg _Kind>
            static void* _Store_masked(
                const svbool_t _Pred, void* _Out, const _Vec_t _Data, const svbool_t _Mask) noexcept {
                const auto _N_elems = svcntp_b32(_Pred, _Mask);
                if constexpr (_Kind == _Alg::_Remove) {
                    // We use _Pred, rather than whilelt(0, _Size) to save an instruction.
                    // This is fine because we allow redundant elements to be written.
                    svst1b_u32(_Pred, static_cast<uint8_t*>(_Out), _Data);
                } else {
                    static_assert(_Kind == _Alg::_Remove_copy);
                    const auto _Store_pred = svwhilelt_b32(size_t{0}, _N_elems);
                    svst1b_u32(_Store_pred, static_cast<uint8_t*>(_Out), _Data);
                }
                const auto _Size = _N_elems * sizeof(uint8_t);
                _Advance_bytes(_Out, _Size);
                return _Out;
            }
        };

        // IMPORTANT: __declspec(noinline) is necessary because any use of SVE intrinsics
        // will generate an SVE prologue outside of branches like `if (_Use_FEAT_SVE())`.
        template <_Alg _Kind, class _Traits, class _Ty>
        __declspec(noinline) void* _Unique_impl_sve(
            const void* _First, const void* const _Last, void* _Out, const size_t _Size_bytes) noexcept {
            const size_t _Step_elems = _Traits::_Step();
            const size_t _Step_bytes = _Step_elems * sizeof(_Ty);

            const auto _True = svptrue_b8();

            const size_t _Unroll_bytes = 2 * _Step_bytes;
            if (const size_t _Chunk_size = _Size_bytes & ~size_t{_Unroll_bytes - 1}; _Chunk_size != 0) {
                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Chunk_size);

                do {
                    const auto _Src_lo = _Traits::_Load(_True, _First);
                    const auto _Src_hi = _Traits::_Load(_True, static_cast<const _Ty*>(_First) + _Step_elems);

                    const void* _First_d = _First;
                    _Rewind_bytes(_First_d, sizeof(_Ty));
                    const auto _Match_lo = _Traits::_Load(_True, _First_d);
                    const auto _Match_hi = _Traits::_Load(_True, static_cast<const _Ty*>(_First_d) + _Step_elems);

                    const auto _Mask_lo = _Traits::_Cmpne(_True, _Src_lo, _Match_lo);
                    const auto _Mask_hi = _Traits::_Cmpne(_True, _Src_hi, _Match_hi);

                    const auto _Result_lo = _Traits::_Compact(_Mask_lo, _Src_lo);
                    const auto _Result_hi = _Traits::_Compact(_Mask_hi, _Src_hi);

                    _Out = _Traits::template _Store_masked<_Kind>(_True, _Out, _Result_lo, _Mask_lo);
                    _Out = _Traits::template _Store_masked<_Kind>(_True, _Out, _Result_hi, _Mask_hi);

                    _Advance_bytes(_First, _Unroll_bytes);
                } while (_First != _Stop_at);
            }

            if ((_Size_bytes & _Step_bytes) != 0) { // use original _Size_bytes; we've read only 2 * _Step_bytes chunks
                const auto _Src      = _Traits::_Load(_True, _First);
                const void* _First_d = _First;
                _Rewind_bytes(_First_d, sizeof(_Ty));
                const auto _Match  = _Traits::_Load(_True, _First_d);
                const auto _Mask   = _Traits::_Cmpne(_True, _Src, _Match);
                const auto _Result = _Traits::_Compact(_Mask, _Src);
                // An unmasked store could overwrite the predecessor needed by the partial tail.
                _Out = _Traits::template _Store_masked<_Alg::_Remove_copy>(_True, _Out, _Result, _Mask);
                _Advance_bytes(_First, _Step_bytes);
            }

            if (_First != _Last) {
                const size_t _Tail_length_elems = _Byte_length(_First, _Last) / sizeof(_Ty);
                const auto _Tail_mask           = _Traits::_Whilelt(size_t{0}, _Tail_length_elems);
                const auto _Src                 = _Traits::_Load(_Tail_mask, _First);
                const void* _First_d            = _First;
                _Rewind_bytes(_First_d, sizeof(_Ty));
                const auto _Match  = _Traits::_Load(_Tail_mask, _First_d);
                const auto _Mask   = _Traits::_Cmpne(_Tail_mask, _Src, _Match);
                const auto _Result = _Traits::_Compact(_Mask, _Src);
                _Out               = _Traits::template _Store_masked<_Kind>(_Tail_mask, _Out, _Result, _Mask);
            }

            return _Out;
        }

        // IMPORTANT: __declspec(noinline) is necessary because any use of SVE intrinsics
        // will generate an SVE prologue outside of branches like `if (_Use_FEAT_SVE())`.
        template <_Alg _Kind, class _Traits, class _Ty>
        __declspec(noinline) void* _Remove_impl_sve(
            const void* _First, const void* const _Last, void* _Out, const _Ty _Val) noexcept {
            const auto _Match = _Traits::_Set(_Val);

            const size_t _Size_bytes = _Byte_length(_First, _Last);
            const size_t _Step_elems = _Traits::_Step();
            const size_t _Step_bytes = _Step_elems * sizeof(_Ty);

            const auto _True = svptrue_b8();

            const size_t _Unroll_bytes = 2 * _Step_bytes;
            if (const size_t _Chunk_size = _Size_bytes & ~size_t{_Unroll_bytes - 1}; _Chunk_size != 0) {
                const void* _Stop_at = _First;
                _Advance_bytes(_Stop_at, _Chunk_size);

                do {
                    const auto _Src_lo = _Traits::_Load(_True, _First);
                    const auto _Src_hi = _Traits::_Load(_True, static_cast<const _Ty*>(_First) + _Step_elems);

                    const auto _Mask_lo = _Traits::_Cmpne(_True, _Src_lo, _Match);
                    const auto _Mask_hi = _Traits::_Cmpne(_True, _Src_hi, _Match);

                    const auto _Result_lo = _Traits::_Compact(_Mask_lo, _Src_lo);
                    const auto _Result_hi = _Traits::_Compact(_Mask_hi, _Src_hi);

                    _Out = _Traits::template _Store_masked<_Kind>(_True, _Out, _Result_lo, _Mask_lo);
                    _Out = _Traits::template _Store_masked<_Kind>(_True, _Out, _Result_hi, _Mask_hi);

                    _Advance_bytes(_First, _Unroll_bytes);
                } while (_First != _Stop_at);
            }

            if ((_Size_bytes & _Step_bytes) != 0) { // use original _Size_bytes; we've read only 2 * _Step_bytes chunks
                const auto _Src    = _Traits::_Load(_True, _First);
                const auto _Mask   = _Traits::_Cmpne(_True, _Src, _Match);
                const auto _Result = _Traits::_Compact(_Mask, _Src);
                _Out               = _Traits::template _Store_masked<_Kind>(_True, _Out, _Result, _Mask);
                _Advance_bytes(_First, _Step_bytes);
            }

            if (_First != _Last) {
                const size_t _Tail_length_elems = _Byte_length(_First, _Last) / sizeof(_Ty);
                const auto _Tail_mask           = _Traits::_Whilelt(size_t{0}, _Tail_length_elems);
                const auto _Src                 = _Traits::_Load(_Tail_mask, _First);
                const auto _Mask                = _Traits::_Cmpne(_Tail_mask, _Src, _Match);
                const auto _Result              = _Traits::_Compact(_Mask, _Src);
                _Out = _Traits::template _Store_masked<_Kind>(_Tail_mask, _Out, _Result, _Mask);
            }

            return _Out;
        }
#endif // ^^^ defined(_M_ARM64) ^^^
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        constexpr auto _Tables_1_sse = _Make_tables<256, 8>(1, 1);
        constexpr auto _Tables_2_sse = _Make_tables<256, 16>(2, 2);
        constexpr auto _Tables_4_sse = _Make_tables<16, 16>(4, 4);
        constexpr auto _Tables_4_avx = _Make_tables<256, 8>(4, 1);
        constexpr auto _Tables_8_sse = _Make_tables<4, 16>(8, 8);
        constexpr auto _Tables_8_avx = _Make_tables<16, 8>(8, 2);

        struct _Sse_1 {
            static constexpr size_t _Elem_size = 1;
            static constexpr size_t _Step      = 8;

            static __m128i _Set(const uint8_t _Val) noexcept {
                return _mm_shuffle_epi8(_mm_cvtsi32_si128(_Val), _mm_setzero_si128());
            }

            static __m128i _Load(const void* const _Ptr) noexcept {
                return _mm_loadu_si64(_Ptr);
            }

            static uint32_t _Mask(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_movemask_epi8(_mm_cmpeq_epi8(_First, _Second)) & 0xFF;
            }

            static void* _Store_masked(void* _Out, const __m128i _Src, const uint32_t _Bingo) noexcept {
                const __m128i _Shuf = _mm_loadu_si64(_Tables_1_sse._Shuf[_Bingo]);
                const __m128i _Dest = _mm_shuffle_epi8(_Src, _Shuf);
                _mm_storeu_si64(_Out, _Dest);
                _Advance_bytes(_Out, _Tables_1_sse._Size[_Bingo]);
                return _Out;
            }
        };

        struct _Sse_2 {
            static constexpr size_t _Elem_size = 2;
            static constexpr size_t _Step      = 16;

            static __m128i _Set(const uint16_t _Val) noexcept {
                return _mm_set1_epi16(_Val);
            }

            static __m128i _Load(const void* const _Ptr) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Ptr));
            }

            static uint32_t _Mask(const __m128i _First, const __m128i _Second) noexcept {
                const __m128i _Mask = _mm_cmpeq_epi16(_First, _Second);
                return _mm_movemask_epi8(_mm_packs_epi16(_Mask, _mm_setzero_si128()));
            }

            static void* _Store_masked(void* _Out, const __m128i _Src, const uint32_t _Bingo) noexcept {
                const __m128i _Shuf = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Tables_2_sse._Shuf[_Bingo]));
                const __m128i _Dest = _mm_shuffle_epi8(_Src, _Shuf);
                _mm_storeu_si128(reinterpret_cast<__m128i*>(_Out), _Dest);
                _Advance_bytes(_Out, _Tables_2_sse._Size[_Bingo]);
                return _Out;
            }
        };

        struct _Avx_4 {
            static constexpr size_t _Elem_size = 4;
            static constexpr size_t _Step      = 32;

            static __m256i _Set(const uint32_t _Val) noexcept {
                return _mm256_set1_epi32(_Val);
            }

            static __m256i _Load(const void* const _Ptr) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Ptr));
            }

            static uint32_t _Mask(const __m256i _First, const __m256i _Second) noexcept {
                const __m256i _Mask = _mm256_cmpeq_epi32(_First, _Second);
                return _mm256_movemask_ps(_mm256_castsi256_ps(_Mask));
            }

            static void* _Store_masked(void* _Out, const __m256i _Src, const uint32_t _Bingo) noexcept {
                const __m256i _Shuf = _mm256_cvtepu8_epi32(_mm_loadu_si64(_Tables_4_avx._Shuf[_Bingo]));
                const __m256i _Dest = _mm256_permutevar8x32_epi32(_Src, _Shuf);
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(_Out), _Dest);
                _Advance_bytes(_Out, _Tables_4_avx._Size[_Bingo]);
                return _Out;
            }
        };

        struct _Sse_4 {
            static constexpr size_t _Elem_size = 4;
            static constexpr size_t _Step      = 16;

            static __m128i _Set(const uint32_t _Val) noexcept {
                return _mm_set1_epi32(_Val);
            }

            static __m128i _Load(const void* const _Ptr) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Ptr));
            }

            static uint32_t _Mask(const __m128i _First, const __m128i _Second) noexcept {
                const __m128i _Mask = _mm_cmpeq_epi32(_First, _Second);
                return _mm_movemask_ps(_mm_castsi128_ps(_Mask));
            }

            static void* _Store_masked(void* _Out, const __m128i _Src, const uint32_t _Bingo) noexcept {
                const __m128i _Shuf = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Tables_4_sse._Shuf[_Bingo]));
                const __m128i _Dest = _mm_shuffle_epi8(_Src, _Shuf);
                _mm_storeu_si128(reinterpret_cast<__m128i*>(_Out), _Dest);
                _Advance_bytes(_Out, _Tables_4_sse._Size[_Bingo]);
                return _Out;
            }
        };

        struct _Avx_8 {
            static constexpr size_t _Elem_size = 8;
            static constexpr size_t _Step      = 32;

            static __m256i _Set(const uint64_t _Val) noexcept {
                return _mm256_set1_epi64x(_Val);
            }

            static __m256i _Load(const void* const _Ptr) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Ptr));
            }

            static uint32_t _Mask(const __m256i _First, const __m256i _Second) noexcept {
                const __m256i _Mask = _mm256_cmpeq_epi64(_First, _Second);
                return _mm256_movemask_pd(_mm256_castsi256_pd(_Mask));
            }

            static void* _Store_masked(void* _Out, const __m256i _Src, const uint32_t _Bingo) noexcept {
                const __m256i _Shuf = _mm256_cvtepu8_epi32(_mm_loadu_si64(_Tables_8_avx._Shuf[_Bingo]));
                const __m256i _Dest = _mm256_permutevar8x32_epi32(_Src, _Shuf);
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(_Out), _Dest);
                _Advance_bytes(_Out, _Tables_8_avx._Size[_Bingo]);
                return _Out;
            }
        };

        struct _Sse_8 {
            static constexpr size_t _Elem_size = 8;
            static constexpr size_t _Step      = 16;

            static __m128i _Set(const uint64_t _Val) noexcept {
                return _mm_set1_epi64x(_Val);
            }

            static __m128i _Load(const void* const _Ptr) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Ptr));
            }

            static uint32_t _Mask(const __m128i _First, const __m128i _Second) noexcept {
                const __m128i _Mask = _mm_cmpeq_epi64(_First, _Second);
                return _mm_movemask_pd(_mm_castsi128_pd(_Mask));
            }

            static void* _Store_masked(void* _Out, const __m128i _Src, const uint32_t _Bingo) noexcept {
                const __m128i _Shuf = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Tables_8_sse._Shuf[_Bingo]));
                const __m128i _Dest = _mm_shuffle_epi8(_Src, _Shuf);
                _mm_storeu_si128(reinterpret_cast<__m128i*>(_Out), _Dest);
                _Advance_bytes(_Out, _Tables_8_sse._Size[_Bingo]);
                return _Out;
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        constexpr size_t _Copy_buffer_size = 512;

        template <class _Traits, class _Ty>
        void* _Remove_impl(void* _First, void* const _Stop, const _Ty _Val) noexcept {
            void* _Out        = _First;
            const auto _Match = _Traits::_Set(_Val);

            do {
                const auto _Src       = _Traits::_Load(_First);
                const uint32_t _Bingo = _Traits::_Mask(_Src, _Match);
                _Out                  = _Traits::_Store_masked(_Out, _Src, _Bingo);
                _Advance_bytes(_First, _Traits::_Step);
            } while (_First != _Stop);

            return _Out;
        }

        template <class _Traits, class _Ty>
        void* _Remove_copy_impl(const void* _First, const void* const _Stop, void* _Out, const _Ty _Val) noexcept {
            unsigned char _Buffer[_Copy_buffer_size];
            void* _Buffer_out        = _Buffer;
            void* const _Buffer_stop = _Buffer + _Copy_buffer_size - _Traits::_Step;

            const auto _Match = _Traits::_Set(_Val);

            do {
                const auto _Src       = _Traits::_Load(_First);
                const uint32_t _Bingo = _Traits::_Mask(_Src, _Match);
                _Buffer_out           = _Traits::_Store_masked(_Buffer_out, _Src, _Bingo);
                _Advance_bytes(_First, _Traits::_Step);

                if (_Buffer_out >= _Buffer_stop) {
                    const size_t _Fill = _Byte_length(_Buffer, _Buffer_out);
                    memcpy(_Out, _Buffer, _Fill);
                    _Advance_bytes(_Out, _Fill);
                    _Buffer_out = _Buffer;
                }
            } while (_First != _Stop);

            const size_t _Fill = _Byte_length(_Buffer, _Buffer_out);
            memcpy(_Out, _Buffer, _Fill);
            _Advance_bytes(_Out, _Fill);
            return _Out;
        }

        template <class _Traits>
        void* _Unique_impl(void* _First, void* const _Stop) noexcept {
            void* _Out = _First;

            do {
                const auto _Src = _Traits::_Load(_First);
                void* _First_d  = _First;
                _Rewind_bytes(_First_d, _Traits::_Elem_size);
                const auto _Match     = _Traits::_Load(_First_d);
                const uint32_t _Bingo = _Traits::_Mask(_Src, _Match);
                _Out                  = _Traits::_Store_masked(_Out, _Src, _Bingo);
                _Advance_bytes(_First, _Traits::_Step);
            } while (_First != _Stop);

            _Rewind_bytes(_Out, _Traits::_Elem_size);
            return _Out;
        }

        template <class _Traits>
        void* _Unique_copy_impl(const void* _First, const void* const _Stop, void* _Out) noexcept {
            unsigned char _Buffer[_Copy_buffer_size];
            void* _Buffer_out        = _Buffer;
            void* const _Buffer_stop = _Buffer + _Copy_buffer_size - _Traits::_Step;

            do {
                const auto _Src      = _Traits::_Load(_First);
                const void* _First_d = _First;
                _Rewind_bytes(_First_d, _Traits::_Elem_size);
                const auto _Match     = _Traits::_Load(_First_d);
                const uint32_t _Bingo = _Traits::_Mask(_Src, _Match);
                _Buffer_out           = _Traits::_Store_masked(_Buffer_out, _Src, _Bingo);
                _Advance_bytes(_First, _Traits::_Step);

                if (_Buffer_out >= _Buffer_stop) {
                    const size_t _Fill = _Byte_length(_Buffer, _Buffer_out);
                    memcpy(static_cast<unsigned char*>(_Out) + _Traits::_Elem_size, _Buffer, _Fill);
                    _Advance_bytes(_Out, _Fill);
                    _Buffer_out = _Buffer;
                }
            } while (_First != _Stop);

            const size_t _Fill = _Byte_length(_Buffer, _Buffer_out);
            memcpy(static_cast<unsigned char*>(_Out) + _Traits::_Elem_size, _Buffer, _Fill);
            _Advance_bytes(_Out, _Fill);
            return _Out;
        }
    } // namespace _Removing
} // unnamed namespace

extern "C" {

void* __stdcall __std_remove_1(void* _First, void* const _Last, const uint8_t _Val) noexcept {
#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Get_sve_vl_bytes() > 16) {
        return _Removing::_Remove_impl_sve<_Removing::_Alg::_Remove, _Removing::_Sve_1>(_First, _Last, _First, _Val);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

    const size_t _Size_bytes = _Byte_length(_First, _Last);
    void* _Out               = _First;

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 8) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{7});
        _Out   = _Removing::_Remove_impl<_Removing::_Neon_1>(_First, _Stop, _Val);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_sse42() && _Size_bytes >= 8) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{7});
        _Out   = _Removing::_Remove_impl<_Removing::_Sse_1>(_First, _Stop, _Val);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Remove_fallback(_First, _Last, _Out, _Val);
}

void* __stdcall __std_remove_2(void* _First, void* const _Last, const uint16_t _Val) noexcept {
#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Get_sve_vl_bytes() > 16) {
        return _Removing::_Remove_impl_sve<_Removing::_Alg::_Remove, _Removing::_Sve_2>(_First, _Last, _First, _Val);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

    const size_t _Size_bytes = _Byte_length(_First, _Last);
    void* _Out               = _First;

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_impl<_Removing::_Neon_2>(_First, _Stop, _Val);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_sse42() && _Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_impl<_Removing::_Sse_2>(_First, _Stop, _Val);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Remove_fallback(_First, _Last, _Out, _Val);
}

void* __stdcall __std_remove_4(void* _First, void* const _Last, const uint32_t _Val) noexcept {
#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE()) {
        return _Removing::_Remove_impl_sve<_Removing::_Alg::_Remove, _Removing::_Sve_4>(_First, _Last, _First, _Val);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

    const size_t _Size_bytes = _Byte_length(_First, _Last);
    void* _Out               = _First;

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_impl<_Removing::_Neon_4>(_First, _Stop, _Val);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_avx2() && _Size_bytes >= 32) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0x1F});
        _Out   = _Removing::_Remove_impl<_Removing::_Avx_4>(_First, _Stop, _Val);
        _First = _Stop;

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    } else if (_Use_sse42() && _Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_impl<_Removing::_Sse_4>(_First, _Stop, _Val);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Remove_fallback(_First, _Last, _Out, _Val);
}

void* __stdcall __std_remove_8(void* _First, void* const _Last, const uint64_t _Val) noexcept {
#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE()) {
        return _Removing::_Remove_impl_sve<_Removing::_Alg::_Remove, _Removing::_Sve_8>(_First, _Last, _First, _Val);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

    void* _Out = _First;

#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
    if (const size_t _Size_bytes = _Byte_length(_First, _Last); _Use_avx2() && _Size_bytes >= 32) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0x1F});
        _Out   = _Removing::_Remove_impl<_Removing::_Avx_8>(_First, _Stop, _Val);
        _First = _Stop;

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    } else if (_Use_sse42() && _Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_impl<_Removing::_Sse_8>(_First, _Stop, _Val);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Remove_fallback(_First, _Last, _Out, _Val);
}

void* __stdcall __std_remove_copy_1(
    const void* _First, const void* const _Last, void* _Out, const uint8_t _Val) noexcept {
    const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    // For 8-bit element types SVE is only faster than Neon at same VL for small input sizes.
    const bool _Use_sve = _Use_FEAT_SVE() && (_Size_bytes <= 96 || _Get_sve_vl_bytes() > 16);
    if (_Use_sve) {
        return _Removing::_Remove_impl_sve<_Removing::_Alg::_Remove_copy, _Removing::_Sve_1>(_First, _Last, _Out, _Val);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 8) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{7});
        _Out   = _Removing::_Remove_copy_impl<_Removing::_Neon_1>(_First, _Stop, _Out, _Val);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_sse42() && _Size_bytes >= 8) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{7});
        _Out   = _Removing::_Remove_copy_impl<_Removing::_Sse_1>(_First, _Stop, _Out, _Val);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Remove_fallback(_First, _Last, _Out, _Val);
}

void* __stdcall __std_remove_copy_2(
    const void* _First, const void* const _Last, void* _Out, const uint16_t _Val) noexcept {
#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    // Note: Using SVE unconditionally for all input sizes here is an intentional choice to optimize for 2x128b
    // machines. On these CPUs SVE is faster for all input sizes, whereas on a 4x128b machine SVE wins only for
    // _Size_bytes <= 256.
    if (_Use_FEAT_SVE()) {
        return _Removing::_Remove_impl_sve<_Removing::_Alg::_Remove_copy, _Removing::_Sve_2>(_First, _Last, _Out, _Val);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

    const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_copy_impl<_Removing::_Neon_2>(_First, _Stop, _Out, _Val);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_sse42() && _Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_copy_impl<_Removing::_Sse_2>(_First, _Stop, _Out, _Val);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Remove_fallback(_First, _Last, _Out, _Val);
}

void* __stdcall __std_remove_copy_4(
    const void* _First, const void* const _Last, void* _Out, const uint32_t _Val) noexcept {
#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE()) {
        return _Removing::_Remove_impl_sve<_Removing::_Alg::_Remove_copy, _Removing::_Sve_4>(_First, _Last, _Out, _Val);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

    // We choose not to vectorize remove_copy for 32-bit elements on ARM64/ARM64EC with Neon,
    // as this does not improve performance over the scalar code.

#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
    if (const size_t _Size_bytes = _Byte_length(_First, _Last); _Use_avx2() && _Size_bytes >= 32) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0x1F});
        _Out   = _Removing::_Remove_copy_impl<_Removing::_Avx_4>(_First, _Stop, _Out, _Val);
        _First = _Stop;

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    } else if (_Use_sse42() && _Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_copy_impl<_Removing::_Sse_4>(_First, _Stop, _Out, _Val);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Remove_fallback(_First, _Last, _Out, _Val);
}

void* __stdcall __std_remove_copy_8(
    const void* _First, const void* const _Last, void* _Out, const uint64_t _Val) noexcept {
    [[maybe_unused]] const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    // For 64-bit element types SVE is only faster than the scalar fallback at VL128 for large input sizes.
    const bool _Use_sve = _Use_FEAT_SVE() && (_Size_bytes > 512 || _Get_sve_vl_bytes() > 16);
    if (_Use_sve) {
        return _Removing::_Remove_impl_sve<_Removing::_Alg::_Remove_copy, _Removing::_Sve_8>(_First, _Last, _Out, _Val);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
    if (_Use_avx2() && _Size_bytes >= 32) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0x1F});
        _Out   = _Removing::_Remove_copy_impl<_Removing::_Avx_8>(_First, _Stop, _Out, _Val);
        _First = _Stop;

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    } else if (_Use_sse42() && _Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Out   = _Removing::_Remove_copy_impl<_Removing::_Sse_8>(_First, _Stop, _Out, _Val);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Remove_fallback(_First, _Last, _Out, _Val);
}

void* __stdcall __std_unique_1(void* _First, void* const _Last) noexcept {
    _First = const_cast<void*>(__std_adjacent_find_1(_First, _Last));

    if (_First == _Last) {
        return _First;
    }

    void* _Dest = _First;
    _Advance_bytes(_First, 1);
    const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    const bool _Use_sve = _Use_FEAT_SVE() && (_Size_bytes <= 64 || _Get_sve_vl_bytes() > 16);
    if (_Use_sve) {
        return _Removing::_Unique_impl_sve<_Removing::_Alg::_Remove, _Removing::_Sve_1, uint8_t>(
            _First, _Last, _First, _Size_bytes);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 8) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{7});
        _Dest  = _Removing::_Unique_impl<_Removing::_Neon_1>(_First, _Stop);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_sse42() && _Size_bytes >= 8) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{7});
        _Dest  = _Removing::_Unique_impl<_Removing::_Sse_1>(_First, _Stop);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Unique_fallback<uint8_t>(_First, _Last, _Dest);
}

void* __stdcall __std_unique_2(void* _First, void* const _Last) noexcept {
    _First = const_cast<void*>(__std_adjacent_find_2(_First, _Last));

    if (_First == _Last) {
        return _First;
    }

    void* _Dest = _First;
    _Advance_bytes(_First, 2);
    const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    const bool _Use_sve = _Use_FEAT_SVE() && (_Size_bytes <= 512 || _Get_sve_vl_bytes() > 16);
    if (_Use_sve) {
        return _Removing::_Unique_impl_sve<_Removing::_Alg::_Remove, _Removing::_Sve_2, uint16_t>(
            _First, _Last, _First, _Size_bytes);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_impl<_Removing::_Neon_2>(_First, _Stop);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_sse42() && _Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_impl<_Removing::_Sse_2>(_First, _Stop);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Unique_fallback<uint16_t>(_First, _Last, _Dest);
}

void* __stdcall __std_unique_4(void* _First, void* const _Last) noexcept {
    _First = const_cast<void*>(__std_adjacent_find_4(_First, _Last));

    if (_First == _Last) {
        return _First;
    }

    void* _Dest = _First;
    _Advance_bytes(_First, 4);
    const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    const bool _Use_sve = _Use_FEAT_SVE() && (_Size_bytes >= 32 || _Get_sve_vl_bytes() > 16);
    if (_Use_sve) {
        return _Removing::_Unique_impl_sve<_Removing::_Alg::_Remove, _Removing::_Sve_4, uint32_t>(
            _First, _Last, _First, _Size_bytes);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_impl<_Removing::_Neon_4>(_First, _Stop);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_avx2() && _Size_bytes >= 32) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0x1F});
        _Dest  = _Removing::_Unique_impl<_Removing::_Avx_4>(_First, _Stop);
        _First = _Stop;

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    } else if (_Use_sse42() && _Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_impl<_Removing::_Sse_4>(_First, _Stop);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Unique_fallback<uint32_t>(_First, _Last, _Dest);
}

void* __stdcall __std_unique_8(void* _First, void* const _Last) noexcept {
    _First = const_cast<void*>(__std_adjacent_find_8(_First, _Last));

    if (_First == _Last) {
        return _First;
    }

    void* _Dest = _First;
    _Advance_bytes(_First, 8);
    [[maybe_unused]] const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    const bool _Use_sve = _Use_FEAT_SVE() && (_Size_bytes >= 256 || _Get_sve_vl_bytes() > 16);
    if (_Use_sve) {
        return _Removing::_Unique_impl_sve<_Removing::_Alg::_Remove, _Removing::_Sve_8, uint64_t>(
            _First, _Last, _First, _Size_bytes);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
    if (_Use_avx2() && _Size_bytes >= 32) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0x1F});
        _Dest  = _Removing::_Unique_impl<_Removing::_Avx_8>(_First, _Stop);
        _First = _Stop;

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    } else if (_Use_sse42() && _Size_bytes >= 16) {
        void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_impl<_Removing::_Sse_8>(_First, _Stop);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Unique_fallback<uint64_t>(_First, _Last, _Dest);
}

void* __stdcall __std_unique_copy_1(const void* _First, const void* const _Last, void* _Dest) noexcept {
    if (_First == _Last) {
        return _Dest;
    }

    memcpy(_Dest, _First, 1);
    _Advance_bytes(_First, 1);
    const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Get_sve_vl_bytes() > 16) {
        _Advance_bytes(_Dest, 1);
        return _Removing::_Unique_impl_sve<_Removing::_Alg::_Remove_copy, _Removing::_Sve_1, uint8_t>(
            _First, _Last, _Dest, _Size_bytes);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 8) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{7});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Neon_1>(_First, _Stop, _Dest);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_sse42() && _Size_bytes >= 8) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{7});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Sse_1>(_First, _Stop, _Dest);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Unique_fallback<uint8_t>(_First, _Last, _Dest);
}

void* __stdcall __std_unique_copy_2(const void* _First, const void* const _Last, void* _Dest) noexcept {
    if (_First == _Last) {
        return _Dest;
    }

    memcpy(_Dest, _First, 2);
    _Advance_bytes(_First, 2);
    const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Get_sve_vl_bytes() > 16) {
        _Advance_bytes(_Dest, 2);
        return _Removing::_Unique_impl_sve<_Removing::_Alg::_Remove_copy, _Removing::_Sve_2, uint16_t>(
            _First, _Last, _Dest, _Size_bytes);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Neon_2>(_First, _Stop, _Dest);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_sse42() && _Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Sse_2>(_First, _Stop, _Dest);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Unique_fallback<uint16_t>(_First, _Last, _Dest);
}

void* __stdcall __std_unique_copy_4(const void* _First, const void* const _Last, void* _Dest) noexcept {
    if (_First == _Last) {
        return _Dest;
    }

    memcpy(_Dest, _First, 4);
    _Advance_bytes(_First, 4);
    const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Get_sve_vl_bytes() > 16) {
        _Advance_bytes(_Dest, 4);
        return _Removing::_Unique_impl_sve<_Removing::_Alg::_Remove_copy, _Removing::_Sve_4, uint32_t>(
            _First, _Last, _Dest, _Size_bytes);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    if (_Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Neon_4>(_First, _Stop, _Dest);
        _First = _Stop;
    }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_avx2() && _Size_bytes >= 32) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0x1F});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Avx_4>(_First, _Stop, _Dest);
        _First = _Stop;

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    } else if (_Use_sse42() && _Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Sse_4>(_First, _Stop, _Dest);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Unique_fallback<uint32_t>(_First, _Last, _Dest);
}

void* __stdcall __std_unique_copy_8(const void* _First, const void* const _Last, void* _Dest) noexcept {
    if (_First == _Last) {
        return _Dest;
    }

    memcpy(_Dest, _First, 8);
    _Advance_bytes(_First, 8);
    [[maybe_unused]] const size_t _Size_bytes = _Byte_length(_First, _Last);

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE()) {
        _Advance_bytes(_Dest, 8);
        return _Removing::_Unique_impl_sve<_Removing::_Alg::_Remove_copy, _Removing::_Sve_8, uint64_t>(
            _First, _Last, _Dest, _Size_bytes);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
    if (_Use_avx2() && _Size_bytes >= 32) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0x1F});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Avx_8>(_First, _Stop, _Dest);
        _First = _Stop;

        _mm256_zeroupper(); // TRANSITION, DevCom-10331414
    } else if (_Use_sse42() && _Size_bytes >= 16) {
        const void* _Stop = _First;
        _Advance_bytes(_Stop, _Size_bytes & ~size_t{0xF});
        _Dest  = _Removing::_Unique_copy_impl<_Removing::_Sse_8>(_First, _Stop, _Dest);
        _First = _Stop;
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

    return _Removing::_Unique_fallback<uint64_t>(_First, _Last, _Dest);
}

} // extern "C"

namespace {
    namespace _Sorted_ranges {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_neon {
            using _Guard                                = char;
            static constexpr size_t _Vec_size           = 16;
            static constexpr size_t _Tail_mask          = 0;
            static constexpr bool _Has_unsigned_cmp     = true;
            static constexpr uint64_t _Highest_one_mask = 1ull << 63;
            static constexpr uint64_t _All_ones_mask    = static_cast<uint64_t>(-1);

            static uint64_t _Bsf(const uint64_t _Mask) noexcept {
                return _CountTrailingZeros64(_Mask) >> 2;
            }
        };

        struct _Traits_1_neon : _Traits_neon {
            using _Vec_t = int8x16_t;

            static _Vec_t _Load(const void* const _Src) noexcept {
                return _Sorting::_Traits_1_neon::_Load(_Src);
            }

            static uint64_t _Mask(const _Vec_t _Val) noexcept {
                return _Finding::_Find_traits_1::_Mask_q(vreinterpretq_u8_s8(_Val));
            }

            static _Vec_t _Broadcast(const uint8_t _Data) noexcept {
                return vreinterpretq_s8_u8(_Finding::_Find_traits_1::_Set_neon_q(_Data));
            }

            static _Vec_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Sorting::_Traits_1_neon::_Cmp_gt(_First, _Second);
            }

            static _Vec_t _Cmp_gt_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Sorting::_Traits_1_neon::_Cmp_gt_u(_First, _Second);
            }
        };

        struct _Traits_2_neon : _Traits_neon {
            using _Vec_t = int16x8_t;

            static _Vec_t _Load(const void* const _Src) noexcept {
                return _Sorting::_Traits_2_neon::_Load(_Src);
            }

            static uint64_t _Mask(const _Vec_t _Val) noexcept {
                return _Finding::_Find_traits_2::_Mask_q(vreinterpretq_u16_s16(_Val));
            }

            static _Vec_t _Broadcast(const uint16_t _Data) noexcept {
                return vreinterpretq_s16_u16(_Finding::_Find_traits_2::_Set_neon_q(_Data));
            }

            static _Vec_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Sorting::_Traits_2_neon::_Cmp_gt(_First, _Second);
            }

            static _Vec_t _Cmp_gt_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Sorting::_Traits_2_neon::_Cmp_gt_u(_First, _Second);
            }
        };

        struct _Traits_4_neon : _Traits_neon {
            using _Vec_t = int32x4_t;

            static _Vec_t _Load(const void* const _Src) noexcept {
                return _Sorting::_Traits_4_neon::_Load(_Src);
            }

            static uint64_t _Mask(const _Vec_t _Val) noexcept {
                return _Finding::_Find_traits_4::_Mask_q(vreinterpretq_u32_s32(_Val));
            }

            static _Vec_t _Broadcast(const uint32_t _Data) noexcept {
                return vreinterpretq_s32_u32(_Finding::_Find_traits_4::_Set_neon_q(_Data));
            }

            static _Vec_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Sorting::_Traits_4_neon::_Cmp_gt(_First, _Second);
            }

            static _Vec_t _Cmp_gt_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Sorting::_Traits_4_neon::_Cmp_gt_u(_First, _Second);
            }
        };

        struct _Traits_8_neon : _Traits_neon {
            using _Vec_t = int64x2_t;

            static _Vec_t _Load(const void* const _Src) noexcept {
                return _Sorting::_Traits_8_neon::_Load(_Src);
            }

            static uint64_t _Mask(const _Vec_t _Val) noexcept {
                return _Finding::_Find_traits_8::_Mask_q(vreinterpretq_u64_s64(_Val));
            }

            static _Vec_t _Broadcast(const uint64_t _Data) noexcept {
                return vreinterpretq_s64_u64(_Finding::_Find_traits_8::_Set_neon_q(_Data));
            }

            static _Vec_t _Cmp_gt(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Sorting::_Traits_8_neon::_Cmp_gt(_First, _Second);
            }

            static _Vec_t _Cmp_gt_u(const _Vec_t _First, const _Vec_t _Second) noexcept {
                return _Sorting::_Traits_8_neon::_Cmp_gt_u(_First, _Second);
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_avx {
            using _Guard                                = _Zeroupper_on_exit;
            static constexpr size_t _Vec_size           = 32;
            static constexpr size_t _Tail_mask          = 0x1C;
            static constexpr bool _Has_unsigned_cmp     = false;
            static constexpr uint32_t _Highest_one_mask = 1u << (_Vec_size - 1);
            static constexpr uint32_t _All_ones_mask    = uint32_t{(uint64_t{1} << _Vec_size) - 1};

            static __m256i _Load(const void* const _Src) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
            }

            static __m256i _Load_mask(const void* const _Src, const __m256i _Mask) noexcept {
                return _mm256_maskload_epi32(reinterpret_cast<const int*>(_Src), _Mask);
            }

            static unsigned long _Mask(const __m256i _Val) noexcept {
                return _mm256_movemask_epi8(_Val);
            }

            static uint32_t _Bsf(const uint32_t _Val) noexcept {
                return _tzcnt_u32(_Val);
            }
        };

        struct _Traits_1_avx : _Traits_avx {
            static __m256i _Broadcast(const uint8_t _Data) noexcept {
                return _mm256_broadcastb_epi8(_mm_cvtsi32_si128(static_cast<uint32_t>(_Data)));
            }

            static __m256i _Cmp_gt(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpgt_epi8(_First, _Second);
            }

            static __m256i _Sign_correction(const __m256i _Data) noexcept {
                return _mm256_sub_epi8(_Data, _mm256_set1_epi8(static_cast<char>(0x80)));
            }
        };

        struct _Traits_2_avx : _Traits_avx {
            static __m256i _Broadcast(const uint16_t _Data) noexcept {
                return _mm256_broadcastw_epi16(_mm_cvtsi32_si128(static_cast<uint32_t>(_Data)));
            }

            static __m256i _Cmp_gt(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpgt_epi16(_First, _Second);
            }

            static __m256i _Sign_correction(const __m256i _Data) noexcept {
                return _mm256_sub_epi16(_Data, _mm256_set1_epi16(static_cast<short>(0x8000)));
            }
        };

        struct _Traits_4_avx : _Traits_avx {
            static __m256i _Broadcast(const uint32_t _Data) noexcept {
                return _mm256_broadcastd_epi32(_mm_cvtsi32_si128(_Data));
            }

            static __m256i _Cmp_gt(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpgt_epi32(_First, _Second);
            }

            static __m256i _Sign_correction(const __m256i _Data) noexcept {
                return _mm256_sub_epi32(_Data, _mm256_set1_epi32(static_cast<long>(0x8000'0000)));
            }
        };

        struct _Traits_8_avx : _Traits_avx {
            static __m256i _Broadcast(const uint64_t _Data) noexcept {
#ifdef _WIN64
                return _mm256_broadcastq_epi64(_mm_cvtsi64_si128(_Data));
#else // ^^^ 64-bit / 32-bit, workaround, _mm_cvtsi64_si128 does not compile vvv
                return _mm256_set1_epi64x(_Data);
#endif // ^^^ 32-bit ^^^
            }

            static __m256i _Cmp_gt(const __m256i _First, const __m256i _Second) noexcept {
                return _mm256_cmpgt_epi64(_First, _Second);
            }

            static __m256i _Sign_correction(const __m256i _Data) noexcept {
                return _mm256_sub_epi64(_Data, _mm256_set1_epi64x(static_cast<long long>(0x8000'0000'0000'0000)));
            }
        };

        struct _Traits_sse {
            using _Guard                                = char;
            static constexpr size_t _Vec_size           = 16;
            static constexpr size_t _Tail_mask          = 0;
            static constexpr bool _Has_unsigned_cmp     = false;
            static constexpr uint32_t _Highest_one_mask = 1u << (_Vec_size - 1);
            static constexpr uint32_t _All_ones_mask    = uint32_t{(uint64_t{1} << _Vec_size) - 1};

            static __m128i _Load(const void* const _Src) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Src));
            }

            static unsigned long _Mask(const __m128i _Val) noexcept {
                return _mm_movemask_epi8(_Val);
            }

            static uint32_t _Bsf(const uint32_t _Val) noexcept {
                unsigned long _Index;
                // CodeQL [SM02313] _Index is always initialized: _Val != 0; see explanation at call sites.
                _BitScanForward(&_Index, _Val);
                return _Index;
            }
        };

        struct _Traits_1_sse : _Traits_sse {
            static __m128i _Broadcast(const uint8_t _Data) noexcept {
                return _mm_shuffle_epi8(_mm_cvtsi32_si128(static_cast<uint32_t>(_Data)), _mm_setzero_si128());
            }

            static __m128i _Cmp_gt(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpgt_epi8(_First, _Second);
            }

            static __m128i _Sign_correction(const __m128i _Data) noexcept {
                return _mm_sub_epi8(_Data, _mm_set1_epi8(static_cast<char>(0x80)));
            }
        };

        struct _Traits_2_sse : _Traits_sse {
            static __m128i _Broadcast(const uint16_t _Data) noexcept {
                return _mm_shuffle_epi8(_mm_cvtsi32_si128(static_cast<uint32_t>(_Data)), _mm_set1_epi16(0x0100));
            }

            static __m128i _Cmp_gt(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpgt_epi16(_First, _Second);
            }

            static __m128i _Sign_correction(const __m128i _Data) noexcept {
                return _mm_sub_epi16(_Data, _mm_set1_epi16(static_cast<short>(0x8000)));
            }
        };

        struct _Traits_4_sse : _Traits_sse {
            static __m128i _Broadcast(const uint32_t _Data) noexcept {
                return _mm_shuffle_epi32(_mm_cvtsi32_si128(_Data), _MM_SHUFFLE(0, 0, 0, 0));
            }

            static __m128i _Cmp_gt(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpgt_epi32(_First, _Second);
            }

            static __m128i _Sign_correction(const __m128i _Data) noexcept {
                return _mm_sub_epi32(_Data, _mm_set1_epi32(static_cast<long>(0x8000'0000)));
            }
        };

        struct _Traits_8_sse : _Traits_sse {
            static __m128i _Broadcast(const uint64_t _Data) noexcept {
#ifdef _WIN64
                return _mm_shuffle_epi32(_mm_cvtsi64_si128(_Data), _MM_SHUFFLE(1, 0, 1, 0));
#else // ^^^ 64-bit / 32-bit, workaround, _mm_cvtsi64_si128 does not compile vvv
                return _mm_set1_epi64x(_Data);
#endif // ^^^ 32-bit ^^^
            }

            static __m128i _Cmp_gt(const __m128i _First, const __m128i _Second) noexcept {
                return _mm_cmpgt_epi64(_First, _Second);
            }

            static __m128i _Sign_correction(const __m128i _Data) noexcept {
                return _mm_sub_epi64(_Data, _mm_set1_epi64x(static_cast<long long>(0x8000'0000'0000'0000)));
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        template <class _Traits, class _Ty>
        bool _Includes_impl(
            const void* _First1, const void* const _Last1, const void* _First2, const void* const _Last2) noexcept {
            if constexpr (!std::is_void_v<_Traits>) {
                // Only skipping some parts of haystack that are less than current needle element is vectorized.
                // Otherwise this is scalar algorithm.

                constexpr bool _Is_signed = std::is_signed_v<_Ty>;
                [[maybe_unused]] typename _Traits::_Guard _Guard; // TRANSITION, DevCom-10331414

                const size_t _Size_bytes_1 = _Byte_length(_First1, _Last1);
                const void* _Stop1         = _First1;
                _Advance_bytes(_Stop1, _Size_bytes_1 & ~(_Traits::_Vec_size - 1));

                _Ty _Val2    = *reinterpret_cast<const _Ty*>(_First2);
                auto _Start2 = _Traits::_Broadcast(_Val2);
                if constexpr (!_Is_signed && !_Traits::_Has_unsigned_cmp) {
                    _Start2 = _Traits::_Sign_correction(_Start2);
                }

                do {
                    auto _Data1 = _Traits::_Load(_First1);
                    if constexpr (!_Is_signed && !_Traits::_Has_unsigned_cmp) {
                        _Data1 = _Traits::_Sign_correction(_Data1);
                    }

                    const void* _Next1 = _First1;
                    _Advance_bytes(_Next1, _Traits::_Vec_size);

                    const auto _Cmp_gt_wrap = [](const auto _First, const auto _Second) noexcept {
                        if constexpr (_Is_signed || !_Traits::_Has_unsigned_cmp) {
                            return _Traits::_Cmp_gt(_First, _Second);
                        } else {
                            return _Traits::_Cmp_gt_u(_First, _Second);
                        }
                    };

                    const auto _Greater_start_2 = _Traits::_Mask(_Cmp_gt_wrap(_Start2, _Data1));
                    // Testing _Highest_one_mask can be a bit more efficient than comparing against
                    // _All_ones_mask (will test sign, and can share comparison with != 0 below).
                    if ((_Greater_start_2 & _Traits::_Highest_one_mask) != 0) {
                        // Needle first element is greater than each element of haystack vector.
                        // Proceed to the next one, without updating the needle comparand.
                        _First1 = _Next1;
                    } else {
                        if (_Greater_start_2 != 0) {
                            // Needle first element is greater than some first elements of haystack part.
                            // Advance past these elements.
                            // The input is nonzero because we handled that case with _Highest_one_mask branch above.
                            const auto _Skip = _Traits::_Bsf(_Greater_start_2 ^ _Traits::_All_ones_mask);
                            _Advance_bytes(_First1, _Skip);
                        }

                        // The rest is scalar loop that completes the remaining vector-sized haystack part.
                        // Except that it updates current needle value to compare against.
                        do {
                            const _Ty _Val1 = *static_cast<const _Ty*>(_First1);

                            if (_Val2 < _Val1) {
                                return false;
                            }

                            if (_Val2 == _Val1) {
                                _Advance_bytes(_First2, sizeof(_Ty));
                                if (_First2 == _Last2) {
                                    return true;
                                }

                                _Val2 = *reinterpret_cast<const _Ty*>(_First2);
                            }

                            _Advance_bytes(_First1, sizeof(_Ty));
                        } while (_First1 != _Next1);

                        _Start2 = _Traits::_Broadcast(_Val2);
                        if constexpr (!_Is_signed && !_Traits::_Has_unsigned_cmp) {
                            _Start2 = _Traits::_Sign_correction(_Start2);
                        }
                    }
                } while (_First1 != _Stop1);

                if constexpr (_Traits::_Tail_mask != 0) {
                    const size_t _Tail_bytes_size_1 = _Size_bytes_1 & _Traits::_Tail_mask;
                    if (_Tail_bytes_size_1 != 0) {
                        // Just try to advance past less one more time.
                        // Don't need to repeat the scalar part here - falling to scalar loop anyway.
                        const auto _Tail_mask = _Avx2_tail_mask_32(_Tail_bytes_size_1);
                        auto _Data1           = _Traits::_Load_mask(_First1, _Tail_mask);
                        if constexpr (!_Is_signed) {
                            _Data1 = _Traits::_Sign_correction(_Data1);
                        }

                        const auto _Cmp                 = _Traits::_Cmp_gt(_Start2, _Data1);
                        const uint32_t _Greater_start_2 = _Traits::_Mask(_mm256_and_si256(_Cmp, _Tail_mask));
                        if (_Greater_start_2 != 0) {
                            // Needle first element is greater than some first elements of haystack part.
                            // Advance past these elements.
                            // The input is nonzero because tail mask will have zeros for remaining elements.
                            const uint32_t _Skip = _Traits::_Bsf(_Greater_start_2 ^ _Traits::_All_ones_mask);
                            _Advance_bytes(_First1, _Skip);
                        }
                    }
                }

                if (_First1 == _Last1) {
                    return false;
                }
            }

            auto _Ptr1 = static_cast<const _Ty*>(_First1);
            auto _Ptr2 = static_cast<const _Ty*>(_First2);

            for (;;) {
                if (*_Ptr1 < *_Ptr2) {
                    ++_Ptr1;
                    if (_Ptr1 == _Last1) {
                        return false;
                    }
                } else if (*_Ptr2 < *_Ptr1) {
                    return false;
                } else {
                    ++_Ptr1;
                    ++_Ptr2;
                    if (_Ptr2 == _Last2) {
                        return true;
                    } else if (_Ptr1 == _Last1) {
                        return false;
                    }
                }
            }
        }

        struct _Traits_1 {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_1_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_1_sse;
            using _Avx = _Traits_1_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        struct _Traits_2 {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_2_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_2_sse;
            using _Avx = _Traits_2_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        struct _Traits_4 {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_4_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_4_sse;
            using _Avx = _Traits_4_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        struct _Traits_8 {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
            using _Neon = _Traits_8_neon;
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            using _Sse = _Traits_8_sse;
            using _Avx = _Traits_8_avx;
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
        };

        template <class _Traits, class _Ty>
        bool __stdcall _Includes_disp(const void* const _First1, const void* const _Last1, const void* const _First2,
            const void* const _Last2) noexcept {
            const size_t _Size_bytes_1 = _Byte_length(_First1, _Last1);
            const size_t _Size_bytes_2 = _Byte_length(_First2, _Last2);
            if (_Size_bytes_2 == 0) {
                return true;
            } else if (_Size_bytes_1 < _Size_bytes_2) {
                return false;
            }

#if defined(_M_ARM64) || defined(_M_ARM64EC)
            if (_Size_bytes_1 >= 16) {
                return _Includes_impl<typename _Traits::_Neon, _Ty>(_First1, _Last1, _First2, _Last2);
            }
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
            if (_Size_bytes_1 >= 32 && _Use_avx2()) {
                return _Includes_impl<typename _Traits::_Avx, _Ty>(_First1, _Last1, _First2, _Last2);
            }

            if (_Size_bytes_1 >= 16 && _Use_sse42()) {
                return _Includes_impl<typename _Traits::_Sse, _Ty>(_First1, _Last1, _First2, _Last2);
            }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
            return _Includes_impl<void, _Ty>(_First1, _Last1, _First2, _Last2);
        }
    } // namespace _Sorted_ranges
} // unnamed namespace

extern "C" {

__declspec(noalias) bool __stdcall __std_includes_less_1i(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Sorted_ranges::_Includes_disp<_Sorted_ranges::_Traits_1, int8_t>(_First1, _Last1, _First2, _Last2);
}

__declspec(noalias) bool __stdcall __std_includes_less_1u(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Sorted_ranges::_Includes_disp<_Sorted_ranges::_Traits_1, uint8_t>(_First1, _Last1, _First2, _Last2);
}

__declspec(noalias) bool __stdcall __std_includes_less_2i(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Sorted_ranges::_Includes_disp<_Sorted_ranges::_Traits_2, int16_t>(_First1, _Last1, _First2, _Last2);
}

__declspec(noalias) bool __stdcall __std_includes_less_2u(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Sorted_ranges::_Includes_disp<_Sorted_ranges::_Traits_2, uint16_t>(_First1, _Last1, _First2, _Last2);
}

__declspec(noalias) bool __stdcall __std_includes_less_4i(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Sorted_ranges::_Includes_disp<_Sorted_ranges::_Traits_4, int32_t>(_First1, _Last1, _First2, _Last2);
}

__declspec(noalias) bool __stdcall __std_includes_less_4u(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Sorted_ranges::_Includes_disp<_Sorted_ranges::_Traits_4, uint32_t>(_First1, _Last1, _First2, _Last2);
}

__declspec(noalias) bool __stdcall __std_includes_less_8i(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Sorted_ranges::_Includes_disp<_Sorted_ranges::_Traits_8, int64_t>(_First1, _Last1, _First2, _Last2);
}

__declspec(noalias) bool __stdcall __std_includes_less_8u(
    const void* const _First1, const void* const _Last1, const void* const _First2, const void* const _Last2) noexcept {
    return _Sorted_ranges::_Includes_disp<_Sorted_ranges::_Traits_8, uint64_t>(_First1, _Last1, _First2, _Last2);
}

} // extern "C"

namespace {
    namespace _Partial_sum {
        enum class _Inclusion { _Inclusive, _Exclusive };

        template <_Inclusion _In, class _Ty>
        void __stdcall _Fallback(const void* const _First, const void* const _Last, void* const _Dest, _Ty _Val) {
            if (_First == _Last) {
                return;
            }

            auto _Out = reinterpret_cast<_Ty*>(_Dest);
            auto _Ptr = reinterpret_cast<const _Ty*>(_First);
            if constexpr (_In == _Inclusion::_Inclusive) {
                for (; _Ptr != _Last; ++_Out, ++_Ptr) {
                    _Val += *_Ptr;
                    *_Out = _Val;
                }
            } else {
                for (;;) {
                    const _Ty _New_val = _Val + *_Ptr;
                    *_Out              = _Val;
                    ++_Out;
                    ++_Ptr;
                    if (_Ptr == _Last) {
                        break;
                    }
                    _Val = _New_val;
                }
            }
        }

        template <class>
        struct _Partial_sum_traits;

        template <>
        struct _Partial_sum_traits<uint8_t> {
            static __m256i _Set_avx(const uint8_t _Val) noexcept {
                return _mm256_broadcastb_epi8(_mm_cvtsi32_si128(_Val));
            }

            static uint8_t _Extract_avx(const __m256i _Val) noexcept {
                return static_cast<uint8_t>(_mm256_cvtsi256_si32(_Val));
            }

            static __m256i _Partial_sum_within_vector_avx(const __m256i _Val) noexcept {
                // In-lane parallel sum
                const __m256i _Val1 = _mm256_add_epi8(_Val, _mm256_bslli_epi128(_Val, 1));
                const __m256i _Val2 = _mm256_add_epi8(_Val1, _mm256_bslli_epi128(_Val1, 2));
                const __m256i _Val3 = _mm256_add_epi8(_Val2, _mm256_bslli_epi128(_Val2, 4));
                const __m256i _Val4 = _mm256_add_epi8(_Val3, _mm256_bslli_epi128(_Val3, 8));
                // Propagate low lane sum across high lane
                const __m256i _Shuf            = _mm256_setr_epi8( //
                    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, //
                    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15);
                const __m256i _Low_lane_sum    = _mm256_permute4x64_epi64(_Val4, _MM_SHUFFLE(1, 1, 1, 1));
                const __m256i _Low_lane_sum_hi = _mm256_shuffle_epi8(_Low_lane_sum, _Shuf);
                const __m256i _Val5            = _mm256_add_epi8(_Val4, _Low_lane_sum_hi);
                return _Val5;
            }

            template <_Inclusion _In>
            static __forceinline __m256i _Update_with_carry_avx(const __m256i _Val, __m256i& _Carry) noexcept {
                if constexpr (_In == _Inclusion::_Inclusive) {
                    const __m256i _Result = _mm256_add_epi8(_Val, _Carry);
                    const __m256i _Carry0 = _mm256_permute4x64_epi64(_Result, _MM_SHUFFLE(3, 3, 3, 3));
                    _Carry                = _mm256_shuffle_epi8(_Carry0, _mm256_set1_epi8(0x0F));
                    return _Result;
                } else {
                    const __m256i _High       = _mm256_bsrli_epi128(_Val, 15);
                    const __m256i _High1      = _mm256_permute4x64_epi64(_High, _MM_SHUFFLE(1, 0, 3, 2));
                    const __m256i _High2      = _mm256_blend_epi32(_mm256_setzero_si256(), _High1, 0xF0);
                    const __m256i _Val1       = _mm256_bslli_epi128(_Val, 1);
                    const __m256i _Val2       = _mm256_or_si256(_Val1, _High2);
                    const __m256i _Result     = _mm256_add_epi8(_Val2, _Carry);
                    const __m256i _Carry_next = _mm256_broadcastb_epi8(_mm256_castsi256_si128(_High1));
                    _Carry                    = _mm256_add_epi8(_Carry, _Carry_next);
                    return _Result;
                }
            }

            static __m128i _Set_sse(const uint8_t _Val) noexcept {
                return _mm_shuffle_epi8(_mm_cvtsi32_si128(_Val), _mm_setzero_si128());
            }

            static uint8_t _Extract_ese(const __m128i _Val) noexcept {
                return static_cast<uint8_t>(_mm_cvtsi128_si32(_Val));
            }

            static __m128i _Partial_sum_within_vector_sse(const __m128i _Val) noexcept {
                const __m128i _Val1 = _mm_add_epi8(_Val, _mm_bslli_si128(_Val, 1));
                const __m128i _Val2 = _mm_add_epi8(_Val1, _mm_bslli_si128(_Val1, 2));
                const __m128i _Val3 = _mm_add_epi8(_Val2, _mm_bslli_si128(_Val2, 4));
                const __m128i _Val4 = _mm_add_epi8(_Val3, _mm_bslli_si128(_Val3, 8));
                return _Val4;
            }

            template <_Inclusion _In>
            static __forceinline __m128i _Update_with_carry_sse(const __m128i _Val, __m128i& _Carry) noexcept {
                if constexpr (_In == _Inclusion::_Inclusive) {
                    const __m128i _Result = _mm_add_epi8(_Val, _Carry);
                    _Carry                = _mm_shuffle_epi8(_Result, _mm_set1_epi8(0x0F));
                    return _Result;
                } else {
                    const __m128i _Carry_next = _mm_shuffle_epi8(_Val, _mm_set1_epi8(0xF));
                    const __m128i _Val1       = _mm_bslli_si128(_Val, 1);
                    const __m128i _Result     = _mm_add_epi8(_Val1, _Carry);
                    _Carry                    = _mm_add_epi8(_Carry, _Carry_next);
                    return _Result;
                }
            }
        };

        template <>
        struct _Partial_sum_traits<uint16_t> {
            static __m256i _Set_avx(const uint16_t _Val) noexcept {
                return _mm256_broadcastw_epi16(_mm_cvtsi32_si128(_Val));
            }

            static uint16_t _Extract_avx(const __m256i _Val) noexcept {
                return static_cast<uint16_t>(_mm256_cvtsi256_si32(_Val));
            }

            static __m256i _Partial_sum_within_vector_avx(const __m256i _Val) noexcept {
                // In-lane parallel sum
                const __m256i _Val1 = _mm256_add_epi16(_Val, _mm256_bslli_epi128(_Val, 2));
                const __m256i _Val2 = _mm256_add_epi16(_Val1, _mm256_bslli_epi128(_Val1, 4));
                const __m256i _Val3 = _mm256_add_epi16(_Val2, _mm256_bslli_epi128(_Val2, 8));
                // Propagate low lane sum across high lane
                const __m256i _Shuf            = _mm256_setr_epi8( //
                    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, //
                    14, 15, 14, 15, 14, 15, 14, 15, 14, 15, 14, 15, 14, 15, 14, 15);
                const __m256i _Low_lane_sum    = _mm256_permute4x64_epi64(_Val3, _MM_SHUFFLE(1, 1, 1, 1));
                const __m256i _Low_lane_sum_hi = _mm256_shuffle_epi8(_Low_lane_sum, _Shuf);
                const __m256i _Val4            = _mm256_add_epi16(_Val3, _Low_lane_sum_hi);
                return _Val4;
            }

            template <_Inclusion _In>
            static __forceinline __m256i _Update_with_carry_avx(const __m256i _Val, __m256i& _Carry) noexcept {
                if constexpr (_In == _Inclusion::_Inclusive) {
                    const __m256i _Result = _mm256_add_epi16(_Val, _Carry);
                    const __m256i _Carry0 = _mm256_permute4x64_epi64(_Result, _MM_SHUFFLE(3, 3, 3, 3));
                    _Carry                = _mm256_shuffle_epi8(_Carry0, _mm256_set1_epi16(0x0F0E));
                    return _Result;
                } else {
                    const __m256i _High       = _mm256_bsrli_epi128(_Val, 14);
                    const __m256i _High1      = _mm256_permute4x64_epi64(_High, _MM_SHUFFLE(1, 0, 3, 2));
                    const __m256i _High2      = _mm256_blend_epi32(_mm256_setzero_si256(), _High1, 0xF0);
                    const __m256i _Val1       = _mm256_bslli_epi128(_Val, 2);
                    const __m256i _Val2       = _mm256_or_si256(_Val1, _High2);
                    const __m256i _Result     = _mm256_add_epi16(_Val2, _Carry);
                    const __m256i _Carry_next = _mm256_broadcastw_epi16(_mm256_castsi256_si128(_High1));
                    _Carry                    = _mm256_add_epi16(_Carry, _Carry_next);
                    return _Result;
                }
            }

            static __m128i _Set_sse(const uint16_t _Val) noexcept {
                return _mm_set1_epi16(_Val);
            }

            static uint16_t _Extract_ese(const __m128i _Val) noexcept {
                return static_cast<uint16_t>(_mm_cvtsi128_si32(_Val));
            }

            static __m128i _Partial_sum_within_vector_sse(const __m128i _Val) noexcept {
                const __m128i _Val1 = _mm_add_epi16(_Val, _mm_bslli_si128(_Val, 2));
                const __m128i _Val2 = _mm_add_epi16(_Val1, _mm_bslli_si128(_Val1, 4));
                const __m128i _Val3 = _mm_add_epi16(_Val2, _mm_bslli_si128(_Val2, 8));
                return _Val3;
            }

            template <_Inclusion _In>
            static __forceinline __m128i _Update_with_carry_sse(const __m128i _Val, __m128i& _Carry) noexcept {
                if constexpr (_In == _Inclusion::_Inclusive) {
                    const __m128i _Result = _mm_add_epi16(_Val, _Carry);
                    _Carry                = _mm_shuffle_epi8(_Result, _mm_set1_epi16(0x0F0E));
                    return _Result;
                } else {
                    const __m128i _Carry_next = _mm_shuffle_epi8(_Val, _mm_set1_epi16(0x0F0E));
                    const __m128i _Val1       = _mm_bslli_si128(_Val, 2);
                    const __m128i _Result     = _mm_add_epi16(_Val1, _Carry);
                    _Carry                    = _mm_add_epi16(_Carry, _Carry_next);
                    return _Result;
                }
            }
        };

        template <>
        struct _Partial_sum_traits<uint32_t> {
            static __m256i _Set_avx(const uint32_t _Val) noexcept {
                return _mm256_broadcastd_epi32(_mm_cvtsi32_si128(_Val));
            }

            static uint32_t _Extract_avx(const __m256i _Val) noexcept {
                return static_cast<uint32_t>(_mm256_cvtsi256_si32(_Val));
            }

            static __m256i _Partial_sum_within_vector_avx(const __m256i _Val) noexcept {
                // In-lane parallel sum
                const __m256i _Val1 = _mm256_add_epi32(_Val, _mm256_bslli_epi128(_Val, 4));
                const __m256i _Val2 = _mm256_add_epi32(_Val1, _mm256_bslli_epi128(_Val1, 8));
                // Propagate low lane sum across high lane
                const __m256i _Low_lane_sum    = _mm256_permutevar8x32_epi32(_Val2, _mm256_set1_epi32(3));
                const __m256i _Low_lane_sum_hi = _mm256_blend_epi32(_Low_lane_sum, _mm256_setzero_si256(), 0xF);
                const __m256i _Val3            = _mm256_add_epi32(_Val2, _Low_lane_sum_hi);
                return _Val3;
            }

            template <_Inclusion _In>
            static __forceinline __m256i _Update_with_carry_avx(const __m256i _Val, __m256i& _Carry) noexcept {
                if constexpr (_In == _Inclusion::_Inclusive) {
                    const __m256i _Result = _mm256_add_epi32(_Val, _Carry);
                    _Carry                = _mm256_permutevar8x32_epi32(_Result, _mm256_set1_epi32(7));
                    return _Result;
                } else {
                    const __m256i _Val1 = _mm256_permutevar8x32_epi32(_Val, _mm256_set_epi32(6, 5, 4, 3, 2, 1, 0, 7));
                    const __m256i _Val2 = _mm256_add_epi32(_Val1, _Carry);
                    const __m256i _Carry_next = _mm256_broadcastd_epi32(_mm256_castsi256_si128(_Val2));
                    const __m256i _Result     = _mm256_blend_epi32(_Val2, _Carry, 1);
                    _Carry                    = _Carry_next;
                    return _Result;
                }
            }

            static __m128i _Set_sse(const uint32_t _Val) noexcept {
                return _mm_set1_epi32(_Val);
            }

            static uint32_t _Extract_ese(const __m128i _Val) noexcept {
                return static_cast<uint32_t>(_mm_cvtsi128_si32(_Val));
            }

            static __m128i _Partial_sum_within_vector_sse(const __m128i _Val) noexcept {
                const __m128i _Val1 = _mm_add_epi32(_Val, _mm_bslli_si128(_Val, 4));
                const __m128i _Val2 = _mm_add_epi32(_Val1, _mm_bslli_si128(_Val1, 8));
                return _Val2;
            }

            template <_Inclusion _In>
            static __forceinline __m128i _Update_with_carry_sse(const __m128i _Val, __m128i& _Carry) noexcept {
                if constexpr (_In == _Inclusion::_Inclusive) {
                    const __m128i _Result = _mm_add_epi32(_Val, _Carry);
                    _Carry                = _mm_shuffle_epi32(_Result, _MM_SHUFFLE(3, 3, 3, 3));
                    return _Result;
                } else {
                    const __m128i _Val1       = _mm_shuffle_epi32(_Val, _MM_SHUFFLE(2, 1, 0, 3));
                    const __m128i _Val2       = _mm_add_epi32(_Val1, _Carry);
                    const __m128i _Carry_next = _mm_shuffle_epi32(_Val2, _MM_SHUFFLE(0, 0, 0, 0));
                    const __m128i _Result     = _mm_blend_epi32(_Val2, _Carry, 1);
                    _Carry                    = _Carry_next;
                    return _Result;
                }
            }
        };

        template <_Inclusion _In, class _Ty>
        void _Impl(const void* _First, const void* _Last, void* _Dest, _Ty _Init) noexcept {
#if !defined(_M_ARM64EC)
            using _Traits = _Partial_sum_traits<_Ty>;

            const size_t _Length = _Byte_length(_First, _Last);
            if (const size_t _Avx_length = _Length & ~size_t{0x1F}; _Use_avx2() && _Avx_length != 0) {
                const void* _Stop = _First;
                _Advance_bytes(_Stop, _Avx_length);

                __m256i _Carry = _Traits::_Set_avx(_Init);
                do {
                    const __m256i _Val0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_First));
                    const __m256i _Val1 = _Traits::_Partial_sum_within_vector_avx(_Val0);
                    const __m256i _Val2 = _Traits::template _Update_with_carry_avx<_In>(_Val1, _Carry);
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(_Dest), _Val2);

                    _Advance_bytes(_First, 32);
                    _Advance_bytes(_Dest, 32);
                } while (_First != _Stop);

                if (_Length & 0x10) {
                    __m128i _Carry_sse  = _mm256_castsi256_si128(_Carry);
                    const __m128i _Val0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_First));
                    const __m128i _Val1 = _Traits::_Partial_sum_within_vector_sse(_Val0);
                    const __m128i _Val2 = _Traits::template _Update_with_carry_sse<_In>(_Val1, _Carry_sse);
                    _mm_storeu_si128(reinterpret_cast<__m128i*>(_Dest), _Val2);
                    _Carry = _mm256_castsi128_si256(_Carry_sse);

                    _Advance_bytes(_First, 16);
                    _Advance_bytes(_Dest, 16);
                }

                _Init = _Traits::_Extract_avx(_Carry);

                _mm256_zeroupper(); // TRANSITION, DevCom-10331414
            } else if (const size_t _Sse_length = _Length & ~size_t{0xF}; _Use_sse42() && _Sse_length != 0) {
                const void* _Stop = _First;
                _Advance_bytes(_Stop, _Sse_length);

                __m128i _Carry = _Traits::_Set_sse(_Init);
                do {
                    const __m128i _Val0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(_First));
                    const __m128i _Val1 = _Traits::_Partial_sum_within_vector_sse(_Val0);
                    const __m128i _Val2 = _Traits::template _Update_with_carry_sse<_In>(_Val1, _Carry);
                    _mm_storeu_si128(reinterpret_cast<__m128i*>(_Dest), _Val2);

                    _Advance_bytes(_First, 16);
                    _Advance_bytes(_Dest, 16);
                } while (_First != _Stop);

                _Init = _Traits::_Extract_ese(_Carry);
            }
#endif // ^^^ !defined(_M_ARM64EC) ^^^
            _Fallback<_In>(_First, _Last, _Dest, _Init);
        }
    } // namespace _Partial_sum
} // namespace

extern "C" {

#if !defined(_M_ARM64)

__declspec(noalias) void __stdcall __std_inclusive_scan_1(
    const void* _First, const void* _Last, void* _Dest, uint8_t _Init) noexcept {
    _Partial_sum::_Impl<_Partial_sum::_Inclusion::_Inclusive>(_First, _Last, _Dest, _Init);
}

__declspec(noalias) void __stdcall __std_inclusive_scan_2(
    const void* _First, const void* _Last, void* _Dest, uint16_t _Init) noexcept {
    _Partial_sum::_Impl<_Partial_sum::_Inclusion::_Inclusive>(_First, _Last, _Dest, _Init);
}

__declspec(noalias) void __stdcall __std_inclusive_scan_4(
    const void* _First, const void* _Last, void* _Dest, uint32_t _Init) noexcept {
    _Partial_sum::_Impl<_Partial_sum::_Inclusion::_Inclusive>(_First, _Last, _Dest, _Init);
}

__declspec(noalias) void __stdcall __std_inclusive_scan_8(
    const void* _First, const void* _Last, void* _Dest, uint64_t _Init) noexcept {
    _Partial_sum::_Fallback<_Partial_sum::_Inclusion::_Inclusive>(_First, _Last, _Dest, _Init);
}

__declspec(noalias) void __stdcall __std_exclusive_scan_1(
    const void* _First, const void* _Last, void* _Dest, uint8_t _Init) noexcept {
    _Partial_sum::_Impl<_Partial_sum::_Inclusion::_Exclusive>(_First, _Last, _Dest, _Init);
}

__declspec(noalias) void __stdcall __std_exclusive_scan_2(
    const void* _First, const void* _Last, void* _Dest, uint16_t _Init) noexcept {
    _Partial_sum::_Impl<_Partial_sum::_Inclusion::_Exclusive>(_First, _Last, _Dest, _Init);
}

__declspec(noalias) void __stdcall __std_exclusive_scan_4(
    const void* _First, const void* _Last, void* _Dest, uint32_t _Init) noexcept {
    _Partial_sum::_Impl<_Partial_sum::_Inclusion::_Exclusive>(_First, _Last, _Dest, _Init);
}

__declspec(noalias) void __stdcall __std_exclusive_scan_8(
    const void* _First, const void* _Last, void* _Dest, uint64_t _Init) noexcept {
    _Partial_sum::_Fallback<_Partial_sum::_Inclusion::_Exclusive>(_First, _Last, _Dest, _Init);
}

#endif // ^^^ !defined(_M_ARM64) ^^^

} // extern "C"

namespace {
    namespace _Bitset_to_string {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_1_neon {
            using _Value_type = uint16_t;
            using _Vec_t      = uint8x16_t;
            static void _Exit_vectorized() noexcept {}

            static void _Out(void* const _Dest, const _Vec_t _Elems) noexcept {
                vst1q_u8(static_cast<uint8_t*>(_Dest), _Elems);
            }

            static _Vec_t _Set(const uint8_t _Val) noexcept {
                return vdupq_n_u8(_Val);
            }

            static _Vec_t __forceinline _Step(const uint16_t _Val, const _Vec_t _Px0, const _Vec_t _Px1) noexcept {
                static constexpr uint32_t _Idx_arr[4] = {0x01010101, 0x01010101, 0x00000000, 0x00000000};
                const auto _Idx                       = vld1q_u8(reinterpret_cast<const uint8_t*>(_Idx_arr));

                const auto _Vx0 = vdupq_n_u16(_Val);
                const auto _Vx1 = vqtbl1q_u8(vreinterpretq_u8_u16(_Vx0), _Idx);
                const auto _Msk = vandq_u8(_Vx1, vreinterpretq_u8_u64(vdupq_n_u64(0x0102040810204080)));
                const auto _Ex0 = vceqq_u8(_Msk, vdupq_n_u8(0));
                const auto _Ex1 = vbslq_u8(_Ex0, _Px0, _Px1);
                return _Ex1;
            }
        };

        struct _Traits_2_neon {
            using _Value_type = uint8_t;
            using _Vec_t      = uint16x8_t;
            static void _Exit_vectorized() noexcept {}

            static void _Out(void* const _Dest, const _Vec_t _Elems) noexcept {
                vst1q_u16(static_cast<uint16_t*>(_Dest), _Elems);
            }

            static _Vec_t _Set(const uint16_t _Val) noexcept {
                return vdupq_n_u16(_Val);
            }

            static _Vec_t __forceinline _Step(const uint8_t _Val, const _Vec_t _Px0, const _Vec_t _Px1) noexcept {
                static constexpr uint64_t _Wx_arr[2] = {0x0010002000400080, 0x0001000200040008};
                const auto _Wx                       = vreinterpretq_u16_u64(vld1q_u64(_Wx_arr));

                const auto _Vx0 = vdupq_n_u16(static_cast<uint16_t>(_Val));
                const auto _Msk = vandq_u16(_Vx0, _Wx);
                const auto _Ex0 = vceqq_u16(_Msk, vdupq_n_u16(0));
                const auto _Ex1 = vbslq_u16(_Ex0, _Px0, _Px1);
                return _Ex1;
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_avx {
            static void _Out(void* const _Dest, const __m256i _Elems) noexcept {
                _mm256_storeu_si256(static_cast<__m256i*>(_Dest), _Elems);
            }

            static void _Exit_vectorized() noexcept {
                _mm256_zeroupper();
            }
        };

        struct _Traits_sse {
            static void _Out(void* const _Dest, const __m128i _Elems) noexcept {
                _mm_storeu_si128(static_cast<__m128i*>(_Dest), _Elems);
            }

            static void _Exit_vectorized() noexcept {}
        };

        struct _Traits_1_avx : _Traits_avx {
            using _Value_type = uint32_t;

            static __m256i _Set(const char _Val) noexcept {
                return _mm256_broadcastb_epi8(_mm_cvtsi32_si128(_Val));
            }

            static __m256i __forceinline _Step(const uint32_t _Val, const __m256i _Px0, const __m256i _Px1) noexcept {
                const __m128i _Vx0 = _mm_cvtsi32_si128(_Val);
                const __m128i _Vx1 =
                    _mm_shuffle_epi8(_Vx0, _mm_set_epi32(0x00000000, 0x01010101, 0x02020202, 0x03030303));
                const __m256i _Vx2 = _mm256_castsi128_si256(_Vx1);
                const __m256i _Vx3 = _mm256_permutevar8x32_epi32(_Vx2, _mm256_set_epi32(3, 3, 2, 2, 1, 1, 0, 0));
                const __m256i _Msk = _mm256_and_si256(_Vx3, _mm256_set1_epi64x(0x0102040810204080));
                const __m256i _Ex0 = _mm256_cmpeq_epi8(_Msk, _mm256_setzero_si256());
                const __m256i _Ex1 = _mm256_blendv_epi8(_Px1, _Px0, _Ex0);
                return _Ex1;
            }
        };

        struct _Traits_1_sse : _Traits_sse {
            using _Value_type = uint16_t;

            static __m128i _Set(const char _Val) noexcept {
                return _mm_shuffle_epi8(_mm_cvtsi32_si128(_Val), _mm_setzero_si128());
            }

            static __m128i __forceinline _Step(const uint16_t _Val, const __m128i _Px0, const __m128i _Px1) noexcept {
                const __m128i _Vx0 = _mm_cvtsi32_si128(_Val);
                const __m128i _Vx1 =
                    _mm_shuffle_epi8(_Vx0, _mm_set_epi32(0x00000000, 0x00000000, 0x01010101, 0x01010101));
                const __m128i _Msk = _mm_and_si128(_Vx1, _mm_set1_epi64x(0x0102040810204080));
                const __m128i _Ex0 = _mm_cmpeq_epi8(_Msk, _mm_setzero_si128());
                const __m128i _Ex1 = _mm_blendv_epi8(_Px1, _Px0, _Ex0);
                return _Ex1;
            }
        };

        struct _Traits_2_avx : _Traits_avx {
            using _Value_type = uint16_t;

            static __m256i _Set(const wchar_t _Val) noexcept {
                return _mm256_broadcastw_epi16(_mm_cvtsi32_si128(_Val));
            }

            static __m256i __forceinline _Step(const uint16_t _Val, const __m256i _Px0, const __m256i _Px1) noexcept {
                const __m128i _Vx0 = _mm_cvtsi32_si128(_Val);
                const __m128i _Vx1 =
                    _mm_shuffle_epi8(_Vx0, _mm_set_epi32(0x00000000, 0x00000000, 0x01010101, 0x01010101));
                const __m256i _Vx2 = _mm256_castsi128_si256(_Vx1);
                const __m256i _Vx3 = _mm256_permute4x64_epi64(_Vx2, _MM_SHUFFLE(1, 1, 0, 0));
                const __m256i _Msk = _mm256_and_si256(_Vx3,
                    _mm256_set_epi64x(0x0001000200040008, 0x0010002000400080, 0x0001000200040008, 0x0010002000400080));
                const __m256i _Ex0 = _mm256_cmpeq_epi16(_Msk, _mm256_setzero_si256());
                const __m256i _Ex1 = _mm256_blendv_epi8(_Px1, _Px0, _Ex0);
                return _Ex1;
            }
        };

        struct _Traits_2_sse : _Traits_sse {
            using _Value_type = uint8_t;

            static __m128i _Set(const wchar_t _Val) noexcept {
                return _mm_set1_epi16(_Val);
            }

            static __m128i __forceinline _Step(const uint8_t _Val, const __m128i _Px0, const __m128i _Px1) noexcept {
                const __m128i _Vx  = _mm_set1_epi16(_Val);
                const __m128i _Msk = _mm_and_si128(_Vx, _mm_set_epi64x(0x0001000200040008, 0x0010002000400080));
                const __m128i _Ex0 = _mm_cmpeq_epi16(_Msk, _mm_setzero_si128());
                const __m128i _Ex1 = _mm_blendv_epi8(_Px1, _Px0, _Ex0);
                return _Ex1;
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        template <class _Traits, class _Elem>
        void __stdcall _Impl(
            _Elem* const _Dest, const void* _Src, size_t _Size_bits, const _Elem _Elem0, const _Elem _Elem1) noexcept {
            constexpr size_t _Step_size_bits = sizeof(typename _Traits::_Value_type) * 8;

            const auto _Px0 = _Traits::_Set(_Elem0);
            const auto _Px1 = _Traits::_Set(_Elem1);

            if (_Size_bits >= _Step_size_bits) {
                _Elem* _Pos = _Dest + _Size_bits;
                _Size_bits &= _Step_size_bits - 1;
                _Elem* const _Stop_at = _Dest + _Size_bits;
                do {
                    typename _Traits::_Value_type _Val;
                    memcpy(&_Val, _Src, sizeof(_Val));
                    const auto _Elems = _Traits::_Step(_Val, _Px0, _Px1);
                    _Pos -= _Step_size_bits;
                    _Traits::_Out(_Pos, _Elems);
                    _Advance_bytes(_Src, sizeof(_Val));
                } while (_Pos != _Stop_at);
            }

            if (_Size_bits > 0) {
                typename _Traits::_Value_type _Val;
                memcpy(&_Val, _Src, sizeof(_Val));
                const auto _Elems = _Traits::_Step(_Val, _Px0, _Px1);
                _Elem _Tmp[_Step_size_bits];
                _Traits::_Out(_Tmp, _Elems);
                const _Elem* const _Tmpd = _Tmp + (_Step_size_bits - _Size_bits);
                memcpy(_Dest, _Tmpd, _Size_bits * sizeof(_Elem));
            }

            _Traits::_Exit_vectorized(); // TRANSITION, DevCom-10331414
        }

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
        __forceinline svbool_t _Load_predicate(const void* const _Src) noexcept {
            return *reinterpret_cast<const svbool_t*>(_Src);
        }

        // IMPORTANT: __declspec(noinline) is necessary because any use of SVE intrinsics
        // will generate an SVE prologue outside of branches like `if (_Use_FEAT_SVE())`.
        __declspec(noinline) void _Impl_sve_1(char* const _Dest, const void* _Src, const size_t _Size_bits,
            const char _Elem0, const char _Elem1) noexcept {
            const size_t _Step_size_bits = _Get_sve_vl_bytes();
            const size_t _Step_bytes     = _Step_size_bits / 8;
            size_t _Remaining_bits       = _Size_bits;
            if (_Size_bits >= _Step_size_bits) {
                char* _Pos = _Dest + _Size_bits;
                _Remaining_bits &= _Step_size_bits - 1;
                char* const _Stop_at = _Dest + _Remaining_bits;
                const auto _Px0      = svdup_u8(static_cast<uint8_t>(_Elem0));
                const auto _Px1      = svdup_u8(static_cast<uint8_t>(_Elem1));
                const auto _True     = svptrue_b8();

                do {
                    const auto _Pred  = _Load_predicate(_Src);
                    const auto _Elems = svrev_u8(svsel_u8(_Pred, _Px1, _Px0));
                    _Pos -= _Step_size_bits;
                    svst1_u8(_True, reinterpret_cast<uint8_t*>(_Pos), _Elems);
                    _Advance_bytes(_Src, _Step_bytes);
                } while (_Pos != _Stop_at);
            }

            _Impl<_Traits_1_neon>(_Dest, _Src, _Remaining_bits, _Elem0, _Elem1);
        }

        // IMPORTANT: __declspec(noinline) is necessary because any use of SVE intrinsics
        // will generate an SVE prologue outside of branches like `if (_Use_FEAT_SVE())`.
        __declspec(noinline) void _Impl_sve_2(wchar_t* const _Dest, const void* _Src, const size_t _Size_bits,
            const wchar_t _Elem0, const wchar_t _Elem1) noexcept {
            const size_t _Step_size_bits = _Get_sve_vl_bytes();
            const size_t _Step_bytes     = _Step_size_bits / 8;
            size_t _Remaining_bits       = _Size_bits;
            if (_Size_bits >= _Step_size_bits) {
                wchar_t* _Pos = _Dest + _Size_bits;
                _Remaining_bits &= _Step_size_bits - 1;
                wchar_t* const _Stop_at   = _Dest + _Remaining_bits;
                const size_t _Output_size = _Step_size_bits / 2;
                const auto _Px0           = svdup_u16(static_cast<uint16_t>(_Elem0));
                const auto _Px1           = svdup_u16(static_cast<uint16_t>(_Elem1));
                const auto _True          = svptrue_b16();

                do {
                    const auto _Packed_pred = _Load_predicate(_Src);
                    const auto _Pred_lo     = svzip1_b8(_Packed_pred, _Packed_pred);
                    const auto _Pred_hi     = svzip2_b8(_Packed_pred, _Packed_pred);
                    const auto _Elems_lo    = svrev_u16(svsel_u16(_Pred_lo, _Px1, _Px0));
                    const auto _Elems_hi    = svrev_u16(svsel_u16(_Pred_hi, _Px1, _Px0));
                    _Pos -= _Step_size_bits;
                    svst1_u16(_True, reinterpret_cast<uint16_t*>(_Pos), _Elems_hi);
                    svst1_u16(_True, reinterpret_cast<uint16_t*>(_Pos + _Output_size), _Elems_lo);
                    _Advance_bytes(_Src, _Step_bytes);
                } while (_Pos != _Stop_at);
            }

            _Impl<_Traits_2_neon>(_Dest, _Src, _Remaining_bits, _Elem0, _Elem1);
        }
#endif // ^^^ defined(_M_ARM64) ^^^

#if !defined(_M_ARM64) && !defined(_M_ARM64EC)
        template <class _Avx_traits, class _Sse_traits, class _Elem>
        void __stdcall _Dispatch(_Elem* const _Dest, const void* const _Src, const size_t _Size_bits,
            const _Elem _Elem0, const _Elem _Elem1) noexcept {
            if (_Use_avx2() && _Size_bits >= 256) {
                _Impl<_Avx_traits>(_Dest, _Src, _Size_bits, _Elem0, _Elem1);
            } else if (_Use_sse42()) {
                _Impl<_Sse_traits>(_Dest, _Src, _Size_bits, _Elem0, _Elem1);
            } else {
                const auto _Arr = reinterpret_cast<const uint8_t*>(_Src);
                for (size_t _Ix = 0; _Ix < _Size_bits; ++_Ix) {
                    _Dest[_Size_bits - 1 - _Ix] = ((_Arr[_Ix >> 3] >> (_Ix & 7)) & 1) != 0 ? _Elem1 : _Elem0;
                }
            }
        }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
    } // namespace _Bitset_to_string
} // unnamed namespace

extern "C" {

__declspec(noalias) void __stdcall __std_bitset_to_string_1(
    char* const _Dest, const void* const _Src, const size_t _Size_bits, const char _Elem0, const char _Elem1) noexcept {
    using namespace _Bitset_to_string;

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Size_bits >= 128) {
        _Impl_sve_1(_Dest, _Src, _Size_bits, _Elem0, _Elem1);
        return;
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    _Impl<_Traits_1_neon>(_Dest, _Src, _Size_bits, _Elem0, _Elem1);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    _Dispatch<_Traits_1_avx, _Traits_1_sse>(_Dest, _Src, _Size_bits, _Elem0, _Elem1);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

__declspec(noalias) void __stdcall __std_bitset_to_string_2(wchar_t* const _Dest, const void* const _Src,
    const size_t _Size_bits, const wchar_t _Elem0, const wchar_t _Elem1) noexcept {
    using namespace _Bitset_to_string;

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Size_bits >= 128) {
        _Impl_sve_2(_Dest, _Src, _Size_bits, _Elem0, _Elem1);
        return;
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    _Impl<_Traits_2_neon>(_Dest, _Src, _Size_bits, _Elem0, _Elem1);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    _Dispatch<_Traits_2_avx, _Traits_2_sse>(_Dest, _Src, _Size_bits, _Elem0, _Elem1);
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

} // extern "C"

namespace {
    namespace _Bitset_from_string {
#if defined(_M_ARM64) || defined(_M_ARM64EC)
        struct _Traits_1_neon {
            using _Guard = char;
            using _Vec   = uint8x16_t;

            static _Vec _Load(const void* const _Src) noexcept {
                return vld1q_u8(static_cast<const uint8_t*>(_Src));
            }

            static void _Store(void* const _Dest, const _Vec _Val) noexcept {
                return vst1q_u8(static_cast<uint8_t*>(_Dest), _Val);
            }

            static _Vec _Set(const uint8_t _Val) noexcept {
                return vdupq_n_u8(_Val);
            }

            static _Vec _Cmp(const _Vec _Val1, const _Vec _Val2) noexcept {
                return vceqq_u8(_Val1, _Val2);
            }

            static bool _Check(const _Vec _Val, const _Vec _Ex1, const _Vec _Dx0) noexcept {
                const auto _Ex0  = _Cmp(_Val, _Dx0);
                const auto _Ex01 = vorrq_u8(_Ex0, _Ex1);
                const auto _Msk  = vgetq_lane_u64(vreinterpretq_u64_u8(vpminq_u8(_Ex01, _Ex01)), 0);
                return _Msk == 0xFFFF'FFFF'FFFF'FFFF;
            }

            static uint64_t _Movemask(const _Vec _Val) noexcept {
                uint64_t _Val0 = vgetq_lane_u64(vreinterpretq_u64_u8(_Val), 0);
                uint64_t _Val1 = vgetq_lane_u64(vreinterpretq_u64_u8(_Val), 1);

                _Val0 &= 0x8080808080808080ull;
                _Val1 &= 0x8080808080808080ull;
                _Val0 *= 0x02040810204081ull;
                _Val1 *= 0x02040810204081ull;

                return (_Val0 >> 56) | ((_Val1 >> 56) << 8);
            }

            static uint16_t _To_bits(const _Vec _Ex1) noexcept {
                static constexpr uint8_t _Idx_arr[16] = {15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
                const auto _Idx                       = vld1q_u8(_Idx_arr);

                const auto _Ex2 = vqtbl1q_u8(_Ex1, _Idx);
                return static_cast<uint16_t>(_Movemask(_Ex2));
            }
        };

        struct _Traits_2_neon {
            using _Guard = char;
            using _Vec   = uint16x8_t;

            static _Vec _Load(const void* const _Src) noexcept {
                return vld1q_u16(static_cast<const uint16_t*>(_Src));
            }

            static void _Store(void* const _Dest, const _Vec _Val) noexcept {
                return vst1q_u16(static_cast<uint16_t*>(_Dest), _Val);
            }

            static _Vec _Set(const uint16_t _Val) noexcept {
                return vdupq_n_u16(_Val);
            }

            static _Vec _Cmp(const _Vec _Val1, const _Vec _Val2) noexcept {
                return vceqq_u16(_Val1, _Val2);
            }

            static bool _Check(const _Vec _Val, const _Vec _Ex1, const _Vec _Dx0) noexcept {
                const auto _Ex0  = _Cmp(_Val, _Dx0);
                const auto _Ex01 = vorrq_u16(_Ex0, _Ex1);
                const auto _Msk  = vgetq_lane_u64(vreinterpretq_u64_u16(vpminq_u16(_Ex01, _Ex01)), 0);
                return _Msk == 0xFFFF'FFFF'FFFF'FFFF;
            }

            static uint64_t _Movemask(const _Traits_1_neon::_Vec _Val) noexcept {
                uint64_t _Val0 = vgetq_lane_u64(vreinterpretq_u64_u8(_Val), 0);
                _Val0 &= 0x8080808080808080ull;
                _Val0 *= 0x02040810204081ull;
                return _Val0 >> 56;
            }

            static uint8_t _To_bits(const _Vec _Ex1) noexcept {
                static constexpr uint8_t _Idx_arr[16] = {
                    14, 12, 10, 8, 6, 4, 2, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
                const auto _Idx = vld1q_u8(_Idx_arr);

                const auto _Ex2 = vqtbl1q_u8(vreinterpretq_u8_u16(_Ex1), _Idx);
                return static_cast<uint8_t>(_Movemask(_Ex2));
            }
        };
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
        struct _Traits_avx {
            using _Guard = _Zeroupper_on_exit;
            using _Vec   = __m256i;

            static __m256i _Load(const void* _Src) noexcept {
                return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(_Src));
            }

            static void _Store(void* _Dest, const __m256i _Val) noexcept {
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(_Dest), _Val);
            }

            static bool _Check(const __m256i _Val, const __m256i _Ex1, const __m256i _Dx0) noexcept {
                return _mm256_testc_si256(_Ex1, _mm256_xor_si256(_Val, _Dx0));
            }
        };

        struct _Traits_sse {
            using _Guard = char;
            using _Vec   = __m128i;

            static __m128i _Load(const void* _Src) noexcept {
                return _mm_loadu_si128(reinterpret_cast<const __m128i*>(_Src));
            }

            static void _Store(void* _Dest, const __m128i _Val) noexcept {
                _mm_storeu_si128(reinterpret_cast<__m128i*>(_Dest), _Val);
            }

            static bool _Check(const __m128i _Val, const __m128i _Ex1, const __m128i _Dx0) noexcept {
                return _mm_testc_si128(_Ex1, _mm_xor_si128(_Val, _Dx0));
            }
        };

        struct _Traits_1_avx : _Traits_avx {
            static __m256i _Set(const char _Val) noexcept {
                return _mm256_set1_epi8(_Val);
            }

            static uint32_t _To_bits(const __m256i _Ex1) noexcept {
                const __m256i _Shuf = _mm256_set_epi8( //
                    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, //
                    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);

                const __m256i _Ex2 = _mm256_shuffle_epi8(_Ex1, _Shuf);
                return _rotl(static_cast<uint32_t>(_mm256_movemask_epi8(_Ex2)), 16);
            }

            static __m256i _Cmp(const __m256i _Val, const __m256i _Dx1) noexcept {
                return _mm256_cmpeq_epi8(_Val, _Dx1);
            }
        };

        struct _Traits_1_sse : _Traits_sse {
            static __m128i _Set(const char _Val) noexcept {
                return _mm_shuffle_epi8(_mm_cvtsi32_si128(_Val), _mm_setzero_si128());
            }

            static uint16_t _To_bits(const __m128i _Ex1) noexcept {
                const __m128i _Shuf = _mm_set_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
                const __m128i _Ex2  = _mm_shuffle_epi8(_Ex1, _Shuf);
                return static_cast<uint16_t>(_mm_movemask_epi8(_Ex2));
            }

            static __m128i _Cmp(const __m128i _Val, const __m128i _Dx1) noexcept {
                return _mm_cmpeq_epi8(_Val, _Dx1);
            }
        };

        struct _Traits_2_avx : _Traits_avx {
            static __m256i _Set(const wchar_t _Val) noexcept {
                return _mm256_set1_epi16(_Val);
            }

            static uint16_t _To_bits(const __m256i _Ex1) noexcept {
                const __m256i _Shuf = _mm256_set_epi8( //
                    +0, +2, +4, +6, +8, 10, 12, 14, -1, -1, -1, -1, -1, -1, -1, -1, //
                    -1, -1, -1, -1, -1, -1, -1, -1, +0, +2, +4, +6, +8, 10, 12, 14);

                const __m256i _Ex2 = _mm256_shuffle_epi8(_Ex1, _Shuf);
                return static_cast<uint16_t>(_rotl(static_cast<uint32_t>(_mm256_movemask_epi8(_Ex2)), 8));
            }

            static __m256i _Cmp(const __m256i _Val, const __m256i _Dx1) noexcept {
                return _mm256_cmpeq_epi16(_Val, _Dx1);
            }
        };

        struct _Traits_2_sse : _Traits_sse {
            static __m128i _Set(const wchar_t _Val) noexcept {
                return _mm_set1_epi16(_Val);
            }

            static uint8_t _To_bits(const __m128i _Ex1) noexcept {
                const __m128i _Shuf = _mm_set_epi8(-1, -1, -1, -1, -1, -1, -1, -1, 0, 2, 4, 6, 8, 10, 12, 14);
                const __m128i _Ex2  = _mm_shuffle_epi8(_Ex1, _Shuf);
                return static_cast<uint8_t>(_mm_movemask_epi8(_Ex2));
            }

            static __m128i _Cmp(const __m128i _Val, const __m128i _Dx1) noexcept {
                return _mm_cmpeq_epi16(_Val, _Dx1);
            }
        };
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^

        template <class _Traits, class _Elem, class _OutFn>
        bool _Loop(const _Elem* const _Src, const _Elem* _Src_end, const typename _Traits::_Vec _Dx0,
            const typename _Traits::_Vec _Dx1, _OutFn _Out) noexcept {
            for (;;) {
                typename _Traits::_Vec _Val;
                constexpr size_t _Per_vec = sizeof(_Val) / sizeof(_Elem);

                if (const size_t _Left = _Src_end - _Src; _Left >= _Per_vec) {
                    _Src_end -= _Per_vec;
                    _Val = _Traits::_Load(_Src_end);
                } else if (_Left == 0) {
                    return true;
                } else {
                    _Src_end = _Src;
                    _Elem _Tmp[_Per_vec];
                    _Traits::_Store(_Tmp, _Dx0);
                    _Elem* const _Tmpd = _Tmp + (_Per_vec - _Left);
                    memcpy(_Tmpd, _Src_end, _Left * sizeof(_Elem));
                    _Val = _Traits::_Load(_Tmp);
                }

                const auto _Ex1 = _Traits::_Cmp(_Val, _Dx1);

                if (!_Traits::_Check(_Val, _Ex1, _Dx0)) {
                    return false;
                }

                _Out(_Ex1);
            }
        }

        template <class _Traits, class _Elem>
        bool _Impl(void* _Dest, const _Elem* const _Src, const size_t _Size_bytes, const size_t _Size_convert,
            const size_t _Size_chars, const _Elem _Elem0, const _Elem _Elem1) noexcept {
            [[maybe_unused]] typename _Traits::_Guard _Guard; // TRANSITION, DevCom-10331414
            const auto _Dx0 = _Traits::_Set(_Elem0);
            const auto _Dx1 = _Traits::_Set(_Elem1);

            void* _Dest_end = _Dest;
            _Advance_bytes(_Dest_end, _Size_bytes);

            auto _Out = [&_Dest](const _Traits::_Vec _Ex1) {
                const auto _Val = _Traits::_To_bits(_Ex1);
                memcpy(_Dest, &_Val, sizeof(_Val));
                _Advance_bytes(_Dest, sizeof(_Val));
            };

            // Convert characters to bits
            if (!_Loop<_Traits>(_Src, _Src + _Size_convert, _Dx0, _Dx1, _Out)) {
                return false;
            }

            // Verify remaining characters, if any
            if (_Size_convert != _Size_chars
                && !_Loop<_Traits>(_Src + _Size_convert, _Src + _Size_chars, _Dx0, _Dx1, [](_Traits::_Vec) {})) {
                return false;
            }

            // Trim tail (may be padding tail, or too short string, or both)
            if (_Dest != _Dest_end) {
                memset(_Dest, 0, _Byte_length(_Dest, _Dest_end));
            }

            return true;
        }

        template <class _Elem>
        bool _Validate_extra(const _Elem* const _Src, const size_t _Size_convert, const size_t _Size_chars,
            const _Elem _Elem0, const _Elem _Elem1) noexcept {
            for (size_t _Ix = _Size_convert; _Ix < _Size_chars; ++_Ix) {
                if (const _Elem _Cur = _Src[_Ix]; _Cur != _Elem0 && _Cur != _Elem1) {
                    return false;
                }
            }

            return true;
        }

        template <class _Elem>
        bool _Fallback(void* const _Dest, const _Elem* const _Src, const size_t _Size_bytes, const size_t _Size_convert,
            const _Elem _Elem0, const _Elem _Elem1) noexcept {
            const auto _Dest_bytes = static_cast<uint8_t*>(_Dest);

            memset(_Dest, 0, _Size_bytes);

            for (size_t _Ix = 0; _Ix != _Size_convert; ++_Ix) {
                const _Elem _Cur = _Src[_Size_convert - _Ix - 1];

                if (_Cur != _Elem0 && _Cur != _Elem1) {
                    return false;
                }

                _Dest_bytes[_Ix >> 3] |= static_cast<uint8_t>(_Cur == _Elem1) << (_Ix & 0x7);
            }

            return true;
        }

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
        __forceinline void _Store_predicate(void* const _Dest, const svbool_t _Pred) noexcept {
            *reinterpret_cast<svbool_t*>(_Dest) = _Pred;
        }

        // IMPORTANT: __declspec(noinline) is necessary because any use of SVE intrinsics
        // will generate an SVE prologue outside of branches like `if (_Use_FEAT_SVE())`.
        __declspec(noinline) bool _Impl_sve_1(void* const _Dest, const char* const _Src, const size_t _Size_bytes,
            const size_t _Size_convert, const size_t _Size_chars, const char _Elem0, const char _Elem1) noexcept {
            const size_t _Step_in    = _Get_sve_vl_bytes();
            const size_t _Step_out   = _Step_in / 8;
            const char* _Src_end     = _Src + _Size_convert;
            uint8_t* _Dest_bytes     = static_cast<uint8_t*>(_Dest);
            uint8_t* const _Dest_end = _Dest_bytes + _Size_bytes;

            const auto _True = svptrue_b8();
            const auto _Dx0  = svdup_u8(static_cast<uint8_t>(_Elem0));
            const auto _Dx1  = svdup_u8(static_cast<uint8_t>(_Elem1));

            size_t _Remaining = _Size_convert;
            while (_Remaining >= _Step_in) {
                _Src_end -= _Step_in;
                const auto _Val     = svrev_u8(svld1_u8(_True, reinterpret_cast<const uint8_t*>(_Src_end)));
                const auto _Ne0     = svcmpne_u8(_True, _Val, _Dx0);
                const auto _Ex1     = svcmpeq_u8(_True, _Val, _Dx1);
                const auto _Invalid = svbic_b_z(_True, _Ne0, _Ex1);
                if (svptest_any(_True, _Invalid)) {
                    return false;
                }

                _Store_predicate(_Dest_bytes, _Ex1);
                _Dest_bytes += _Step_out;
                _Remaining -= _Step_in;
            }

            return _Validate_extra(_Src, _Size_convert, _Size_chars, _Elem0, _Elem1)
                && _Fallback(_Dest_bytes, _Src, _Byte_length(_Dest_bytes, _Dest_end), _Remaining, _Elem0, _Elem1);
        }

        // IMPORTANT: __declspec(noinline) is necessary because any use of SVE intrinsics
        // will generate an SVE prologue outside of branches like `if (_Use_FEAT_SVE())`.
        __declspec(noinline) bool _Impl_sve_2(void* const _Dest, const wchar_t* const _Src, const size_t _Size_bytes,
            const size_t _Size_convert, const size_t _Size_chars, const wchar_t _Elem0, const wchar_t _Elem1) noexcept {
            const size_t _Step_in    = _Get_sve_vl_bytes();
            const size_t _Step_out   = _Step_in / 8;
            const size_t _Half_step  = _Step_in / 2;
            const wchar_t* _Src_end  = _Src + _Size_convert;
            uint8_t* _Dest_bytes     = static_cast<uint8_t*>(_Dest);
            uint8_t* const _Dest_end = _Dest_bytes + _Size_bytes;

            const auto _True = svptrue_b16();
            const auto _Dx0  = svdup_u16(static_cast<uint16_t>(_Elem0));
            const auto _Dx1  = svdup_u16(static_cast<uint16_t>(_Elem1));

            size_t _Remaining = _Size_convert;
            while (_Remaining >= _Step_in) {
                _Src_end -= _Step_in;
                const auto _Val_hi = svrev_u16(svld1_u16(_True, reinterpret_cast<const uint16_t*>(_Src_end)));
                const auto _Val_lo =
                    svrev_u16(svld1_u16(_True, reinterpret_cast<const uint16_t*>(_Src_end + _Half_step)));
                const auto _Ne0_hi     = svcmpne_u16(_True, _Val_hi, _Dx0);
                const auto _Ex1_hi     = svcmpeq_u16(_True, _Val_hi, _Dx1);
                const auto _Ne0_lo     = svcmpne_u16(_True, _Val_lo, _Dx0);
                const auto _Ex1_lo     = svcmpeq_u16(_True, _Val_lo, _Dx1);
                const auto _Invalid_hi = svbic_b_z(_True, _Ne0_hi, _Ex1_hi);
                const auto _Invalid_lo = svbic_b_z(_True, _Ne0_lo, _Ex1_lo);
                if (svptest_any(_True, _Invalid_hi) || svptest_any(_True, _Invalid_lo)) {
                    return false;
                }

                _Store_predicate(_Dest_bytes, svuzp1_b8(_Ex1_lo, _Ex1_hi));
                _Dest_bytes += _Step_out;
                _Remaining -= _Step_in;
            }

            return _Validate_extra(_Src, _Size_convert, _Size_chars, _Elem0, _Elem1)
                && _Fallback(_Dest_bytes, _Src, _Byte_length(_Dest_bytes, _Dest_end), _Remaining, _Elem0, _Elem1);
        }
#endif // ^^^ defined(_M_ARM64) ^^^
    } // namespace _Bitset_from_string
} // unnamed namespace

extern "C" {

__declspec(noalias) bool __stdcall __std_bitset_from_string_1(void* const _Dest, const char* const _Src,
    const size_t _Size_bytes, const size_t _Size_bits, const size_t _Size_chars, const char _Elem0,
    const char _Elem1) noexcept {
    using namespace _Bitset_from_string;

    const size_t _Size_convert = (_Size_chars <= _Size_bits) ? _Size_chars : _Size_bits;

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Size_convert >= _Get_sve_vl_bytes()) {
        return _Impl_sve_1(_Dest, _Src, _Size_bytes, _Size_convert, _Size_chars, _Elem0, _Elem1);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Impl<_Traits_1_neon>(_Dest, _Src, _Size_bytes, _Size_convert, _Size_chars, _Elem0, _Elem1);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_avx2() && _Size_convert >= 256) {
        return _Impl<_Traits_1_avx>(_Dest, _Src, _Size_bytes, _Size_convert, _Size_chars, _Elem0, _Elem1);
    } else if (_Use_sse42()) {
        return _Impl<_Traits_1_sse>(_Dest, _Src, _Size_bytes, _Size_convert, _Size_chars, _Elem0, _Elem1);
    } else {
        return _Validate_extra(_Src, _Size_convert, _Size_chars, _Elem0, _Elem1)
            && _Fallback(_Dest, _Src, _Size_bytes, _Size_convert, _Elem0, _Elem1);
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

__declspec(noalias) bool __stdcall __std_bitset_from_string_2(void* const _Dest, const wchar_t* const _Src,
    const size_t _Size_bytes, const size_t _Size_bits, const size_t _Size_chars, const wchar_t _Elem0,
    const wchar_t _Elem1) noexcept {
    using namespace _Bitset_from_string;

    const size_t _Size_convert = (_Size_chars <= _Size_bits) ? _Size_chars : _Size_bits;

#if defined(_M_ARM64) // not ARM64EC, which lacks SVE
    if (_Use_FEAT_SVE() && _Size_convert >= _Get_sve_vl_bytes()) {
        return _Impl_sve_2(_Dest, _Src, _Size_bytes, _Size_convert, _Size_chars, _Elem0, _Elem1);
    }
#endif // ^^^ defined(_M_ARM64) ^^^

#if defined(_M_ARM64) || defined(_M_ARM64EC)
    return _Impl<_Traits_2_neon>(_Dest, _Src, _Size_bytes, _Size_convert, _Size_chars, _Elem0, _Elem1);
#else // ^^^ defined(_M_ARM64) || defined(_M_ARM64EC) / !defined(_M_ARM64) && !defined(_M_ARM64EC) vvv
    if (_Use_avx2() && _Size_convert >= 256) {
        return _Impl<_Traits_2_avx>(_Dest, _Src, _Size_bytes, _Size_convert, _Size_chars, _Elem0, _Elem1);
    } else if (_Use_sse42()) {
        return _Impl<_Traits_2_sse>(_Dest, _Src, _Size_bytes, _Size_convert, _Size_chars, _Elem0, _Elem1);
    } else {
        return _Validate_extra(_Src, _Size_convert, _Size_chars, _Elem0, _Elem1)
            && _Fallback(_Dest, _Src, _Size_bytes, _Size_convert, _Elem0, _Elem1);
    }
#endif // ^^^ !defined(_M_ARM64) && !defined(_M_ARM64EC) ^^^
}

} // extern "C"
