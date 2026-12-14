#include "catch.hpp"

#include <mapbox/geometry/wagyu/wide_integer.hpp>

#include <cstdint>
#include <limits>

using mapbox::geometry::wagyu::detail::multiply_wide;
using mapbox::geometry::wagyu::detail::multiply_wide_portable;
using mapbox::geometry::wagyu::detail::wide_integer;

TEST_CASE("wide multiplication handles signed int64 boundaries") {
    constexpr std::int64_t min_i64 = std::numeric_limits<std::int64_t>::min();
    constexpr std::int64_t max_i64 = std::numeric_limits<std::int64_t>::max();

    CHECK(multiply_wide(min_i64, min_i64) == (wide_integer{ 0, 0x4000000000000000ULL }));
    CHECK(multiply_wide(max_i64, max_i64) == (wide_integer{ 1, 0x3FFFFFFFFFFFFFFFULL }));
    CHECK(multiply_wide(min_i64, -1) == (wide_integer{ 0x8000000000000000ULL, 0 }));
    CHECK(multiply_wide(min_i64, 1) ==
          (wide_integer{ 0x8000000000000000ULL, std::numeric_limits<std::uint64_t>::max() }));
    CHECK(multiply_wide(min_i64, 1) != multiply_wide(min_i64, -1));
}

TEST_CASE("portable wide multiplication matches selected backend") {
    constexpr std::int64_t values[] = {
        std::numeric_limits<std::int64_t>::min(),
        std::numeric_limits<std::int64_t>::min() + 1,
        -4294967296LL,
        -1,
        0,
        1,
        4294967296LL,
        std::numeric_limits<std::int64_t>::max() - 1,
        std::numeric_limits<std::int64_t>::max(),
    };

    for (auto lhs : values) {
        for (auto rhs : values) {
            CHECK(multiply_wide_portable(lhs, rhs) == multiply_wide(lhs, rhs));
        }
    }
}

TEST_CASE("wide integer comparison uses signed ordering") {
    CHECK(multiply_wide(-2, 1) < multiply_wide(-1, 1));
    CHECK(multiply_wide(-1, 1) < multiply_wide(0, 1));
    CHECK(multiply_wide(0, 1) < multiply_wide(1, 1));
    CHECK(multiply_wide(std::numeric_limits<std::int64_t>::min(), 1) <
          multiply_wide(std::numeric_limits<std::int64_t>::max(), 1));
    CHECK_FALSE(multiply_wide(1, 1) < multiply_wide(1, 1));
}
