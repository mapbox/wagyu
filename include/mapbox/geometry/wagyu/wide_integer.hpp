#pragma once

#include <cstdint>

namespace mapbox {
namespace geometry {
namespace wagyu {
namespace detail {

// A signed 128-bit two's complement integer that holds the exact product of
// two std::int64_t values. It only has the comparisons that the orientation
// tests need.
struct wide_integer {
    std::uint64_t low;
    std::uint64_t high;
};

inline bool operator==(wide_integer lhs, wide_integer rhs) noexcept {
    return lhs.low == rhs.low && lhs.high == rhs.high;
}

inline bool operator!=(wide_integer lhs, wide_integer rhs) noexcept {
    return !(lhs == rhs);
}

inline bool operator<(wide_integer lhs, wide_integer rhs) noexcept {
    bool const lhs_negative = (lhs.high >> 63) != 0;
    bool const rhs_negative = (rhs.high >> 63) != 0;
    if (lhs_negative != rhs_negative) {
        return lhs_negative;
    }
    if (lhs.high != rhs.high) {
        return lhs.high < rhs.high;
    }
    return lhs.low < rhs.low;
}

// For compilers without __int128, such as MSVC, and for 32-bit targets.
// Adapted from Int128Mul in Angus Johnson's Clipper.
// Copyright Angus Johnson 2010-2015.
// Distributed under the Boost Software License, Version 1.0.
inline wide_integer multiply_wide_portable(std::int64_t lhs, std::int64_t rhs) noexcept {
    bool const negative = (lhs < 0) != (rhs < 0);
    // Negate as unsigned so that INT64_MIN doesn't overflow.
    std::uint64_t const lhs_abs = lhs < 0 ? 0 - static_cast<std::uint64_t>(lhs) : static_cast<std::uint64_t>(lhs);
    std::uint64_t const rhs_abs = rhs < 0 ? 0 - static_cast<std::uint64_t>(rhs) : static_cast<std::uint64_t>(rhs);
    std::uint64_t const lhs_high = lhs_abs >> 32;
    std::uint64_t const lhs_low = lhs_abs & 0xFFFFFFFFULL;
    std::uint64_t const rhs_high = rhs_abs >> 32;
    std::uint64_t const rhs_low = rhs_abs & 0xFFFFFFFFULL;

    std::uint64_t const low_product = lhs_low * rhs_low;
    std::uint64_t const cross_product = lhs_high * rhs_low + lhs_low * rhs_high;
    wide_integer result = { (cross_product << 32) + low_product, lhs_high * rhs_high + (cross_product >> 32) };
    result.high += result.low < low_product;
    if (negative) {
        result.low = ~result.low + 1;
        result.high = ~result.high + (result.low == 0);
    }
    return result;
}

inline wide_integer multiply_wide(std::int64_t lhs, std::int64_t rhs) noexcept {
#if defined(__SIZEOF_INT128__)
    __extension__ typedef __int128 int128;
    __extension__ typedef unsigned __int128 uint128;
    uint128 const product = static_cast<uint128>(static_cast<int128>(lhs) * rhs);
    return { static_cast<std::uint64_t>(product), static_cast<std::uint64_t>(product >> 64) };
#else
    return multiply_wide_portable(lhs, rhs);
#endif
}

} // namespace detail
} // namespace wagyu
} // namespace geometry
} // namespace mapbox
