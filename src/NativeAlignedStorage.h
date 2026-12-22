// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstring>
#include <stdint.h>
namespace NativeAlignedStorage
{
    // The native Havok boundary uses MOVAPS for vector input/output. A plain
    // four-float struct has alignment 4 despite having the correct size 16.
    template<size_t N> struct __declspec(align(16)) Buffer
    {
        unsigned char data[N];
        Buffer() { std::memset(data,0,N); }
    };
    inline bool Aligned16(const void* p) { return p && !(reinterpret_cast<uintptr_t>(p)&15); }
    static_assert(sizeof(Buffer<16>)==16 && __alignof(Buffer<16>)==16,"native vector storage size AND alignment");
}
