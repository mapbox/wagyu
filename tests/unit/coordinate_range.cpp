#include "catch.hpp"

#include <mapbox/geometry/multi_polygon.hpp>
#include <mapbox/geometry/polygon.hpp>
#include <mapbox/geometry/wagyu/ring_util.hpp>
#include <mapbox/geometry/wagyu/util.hpp>
#include <mapbox/geometry/wagyu/wagyu.hpp>

#include <cstdint>
#include <limits>

using namespace mapbox::geometry::wagyu;
using T = std::int64_t;

namespace {

template <typename T1, typename T2>
bool add_square(T2 min, T2 max) {
    wagyu<T1> clipper;
    mapbox::geometry::linear_ring<T2> ring = { { min, min }, { max, min }, { max, max }, { min, max }, { min, min } };
    return clipper.add_ring(ring);
}

} // namespace

TEST_CASE("add_ring rejects a self-intersecting ring with coordinates near the int64 limits") {
    wagyu<T> clipper;
    mapbox::geometry::linear_ring<T> ring = {
        { -9223372036854775806LL, 9223372036854775806LL },
        { 16LL, -9223372036854775806LL },
        { -1LL, 9223372036854775725LL },
        { -9223372036854775737LL, 54LL },
        { 0LL, 0LL },
    };
    mapbox::geometry::polygon<T> subject;
    subject.push_back(ring);
    CHECK(clipper.add_polygon(subject, polygon_type_subject) == false);

    mapbox::geometry::multi_polygon<T> solution;
    CHECK(clipper.execute(clip_type_union, solution, fill_type_non_zero, fill_type_even_odd) == false);
}

TEST_CASE("add_ring accepts int64 coordinates up to HIGH_RANGE") {
    CHECK(add_square<T>(-HIGH_RANGE, HIGH_RANGE));
    CHECK_FALSE(add_square<T>(-HIGH_RANGE - 1, HIGH_RANGE));
    CHECK_FALSE(add_square<T>(-HIGH_RANGE, HIGH_RANGE + 1));
    CHECK_FALSE(add_square<T>(std::numeric_limits<T>::min(), std::numeric_limits<T>::max()));
}

TEST_CASE("add_ring rejects coordinates beyond HIGH_RANGE even if every edge of the ring is short") {
    // build_edge_list removes the collinear point (0, 0), which joins the first
    // two edges into one whose differences don't fit int64.
    T const k = 6000000000000000000LL;
    wagyu<T> clipper;
    mapbox::geometry::linear_ring<T> ring = { { -k, -k }, { 0, 0 }, { k, k }, { k, 0 }, { 0, -k } };
    CHECK(clipper.add_ring(ring) == false);
}

TEST_CASE("add_ring accepts short edges far from the origin") {
    T const base = 8589934592LL; // 2^33
    wagyu<T> clipper;
    mapbox::geometry::linear_ring<T> ring = {
        { base, base }, { base + 1000, base }, { base + 1000, base + 1000 }, { base, base + 1000 }, { base, base },
    };
    CHECK(clipper.add_ring(ring) == true);
}

TEST_CASE("add_ring accepts int32 coordinates up to LOW_RANGE") {
    std::int32_t const low_range = static_cast<std::int32_t>(LOW_RANGE);
    CHECK(add_square<std::int32_t>(-low_range, low_range));
    CHECK_FALSE(add_square<std::int32_t>(-low_range - 1, low_range));
    CHECK_FALSE(add_square<std::int32_t>(-low_range, low_range + 1));
    CHECK_FALSE(
        add_square<std::int32_t>(std::numeric_limits<std::int32_t>::min(), std::numeric_limits<std::int32_t>::max()));
}

TEST_CASE("add_ring rejects input coordinates that don't fit the coordinate type") {
    // Truncated to int32_t, this would be the square from 0 to 100.
    CHECK_FALSE(add_square<std::int32_t>(T{ 0 }, (T{ 1 } << 32) + 100));
}

TEST_CASE("add_ring accepts the full int16 range, which is promoted to int") {
    CHECK(add_square<std::int16_t>(std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()));
}

TEST_CASE("slopes_equal is exact when the cross products overflow int64") {
    mapbox::geometry::point<T> pt1 = { 0, 0 };
    constexpr T L = 1LL << 32;
    mapbox::geometry::point<T> pt2 = { L, L };
    mapbox::geometry::point<T> pt3 = { -L, -L };
    CHECK(slopes_equal(pt1, pt2, pt3) == true);

    mapbox::geometry::point<T> pt4 = { L, -L };
    CHECK(slopes_equal(pt1, pt2, pt4) == false);

    mapbox::geometry::point<T> a2 = { 4 * L, -2 * L };
    mapbox::geometry::point<T> b2 = { 4 * L, 2 * L };
    CHECK(slopes_equal(pt1, a2, pt1, b2) == false);
}

TEST_CASE("slopes_equal is exact for differences across the whole coordinate range") {
    // The cross products of (2H, 2H - 1) and (2H - 1, 2H - 2) differ by one.
    T const H = HIGH_RANGE;
    mapbox::geometry::point<T> p1 = { -H, -H };
    mapbox::geometry::point<T> p2 = { H, H - 1 };
    mapbox::geometry::point<T> p3 = { -H, -H };
    mapbox::geometry::point<T> p4 = { H - 1, H - 2 };
    CHECK(slopes_equal(p1, p2, p3, p4) == false);
    CHECK(slopes_equal(p1, p2, p3, p2) == true);
}

TEST_CASE("slopes_equal is exact for differences across the whole int32 coordinate range") {
    using T32 = std::int32_t;
    T32 const H = static_cast<T32>(LOW_RANGE);
    mapbox::geometry::point<T32> p1 = { -H, -H };
    mapbox::geometry::point<T32> p2 = { H, H - 1 };
    mapbox::geometry::point<T32> p3 = { -H, -H };
    mapbox::geometry::point<T32> p4 = { H - 1, H - 2 };
    CHECK(slopes_equal(p1, p2, p3, p4) == false);
    CHECK(slopes_equal(p1, p2, p3, p2) == true);
}

namespace {

template <typename T1>
bool middle_point_is_convex(T1 length) {
    ring<T1> owner;
    owner.set_stats(1.0, 3, mapbox::geometry::box<T1>({ 0, 0 }, { static_cast<T1>(2 * length), length }));

    mapbox::geometry::wagyu::point<T1> previous(0, 0);
    mapbox::geometry::wagyu::point<T1> current(length, length);
    mapbox::geometry::wagyu::point<T1> next(static_cast<T1>(2 * length), 0);
    previous.next = &current;
    previous.prev = &next;
    current.prev = &previous;
    current.next = &next;
    current.ring = &owner;
    next.prev = &current;
    next.next = &previous;
    return is_convex(&current);
}

} // namespace

TEST_CASE("is_convex is exact when the cross product overflows the coordinate type") {
    CHECK(middle_point_is_convex<T>(1LL << 40));
    CHECK(middle_point_is_convex<std::int32_t>(1 << 20));
}

TEST_CASE("execute handles a self-intersecting ring with long edges far from the origin") {
    T const base = 8589934592LL; // 2^33
    T const S = 1LL << 40;
    wagyu<T> clipper;
    mapbox::geometry::linear_ring<T> ring = {
        { base - S, base + S },       { base + 16, base - S }, { base - 1, base + S - 81 },
        { base - S + 69, base + 54 }, { base, base },
    };
    CHECK(clipper.add_ring(ring) == true);

    mapbox::geometry::multi_polygon<T> solution;
    CHECK_NOTHROW(clipper.execute(clip_type_union, solution, fill_type_non_zero, fill_type_even_odd));
}

TEST_CASE("centroid_of_points is correct when the sum of the coordinates overflows int64") {
    T const c = HIGH_RANGE;
    mapbox::geometry::wagyu::point<T> prev(c - 2, c);
    mapbox::geometry::wagyu::point<T> current(c - 1, c);
    mapbox::geometry::wagyu::point<T> next(c, c);
    prev.next = &current;
    prev.prev = &next;
    current.prev = &prev;
    current.next = &next;
    next.prev = &current;
    next.next = &prev;

    auto const centroid = centroid_of_points(&current);
    CHECK(centroid.x == Approx(static_cast<double>(c - 1)));
    CHECK(centroid.y == Approx(static_cast<double>(c)));
}
