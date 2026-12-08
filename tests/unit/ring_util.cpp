#include "catch.hpp"

#include <mapbox/geometry/wagyu/ring_util.hpp>

using namespace mapbox::geometry::wagyu;
using T = std::int64_t;

TEST_CASE("rounding reports when a value is halfway between two integers") {
    bool corner_touch = false;
    CHECK(round_towards_min<T>(2.5, corner_touch) == 2);
    CHECK(corner_touch);
    CHECK(round_towards_max<T>(2.5, corner_touch) == 3);
    CHECK(corner_touch);
    CHECK(round_towards_min<T>(-0.5, corner_touch) == -1);
    CHECK(corner_touch);
    CHECK(round_towards_max<T>(-0.5, corner_touch) == 0);
    CHECK(corner_touch);

    CHECK(round_towards_min<T>(2.0, corner_touch) == 2);
    CHECK_FALSE(corner_touch);
    CHECK(round_towards_max<T>(2.0, corner_touch) == 2);
    CHECK_FALSE(corner_touch);
    CHECK(round_towards_min<T>(2.4, corner_touch) == 2);
    CHECK_FALSE(corner_touch);
    CHECK(round_towards_max<T>(2.6, corner_touch) == 3);
    CHECK_FALSE(corner_touch);
}

TEST_CASE("x range of a 45 degree edge touches pixel corners at both ends") {
    // One edge of the ring from "diagonal polygon one unit wide is not collapsed
    // by snap rounding" in vatti.cpp
    edge<T> e(mapbox::geometry::point<T>(135, 103), mapbox::geometry::point<T>(143, 95));

    // Crosses the row from (137.5, 100.5) to (138.5, 99.5): it passes through
    // pixel 138 and only touches the corners of pixels 137 and 139
    auto range = get_edge_x_range(e, T(100));
    CHECK(range.min == 137);
    CHECK(range.max == 139);
    CHECK(range.min_corner_touch);
    CHECK(range.max_corner_touch);

    // In the rows of its end points, the end point itself is not a corner touch
    range = get_edge_x_range(e, T(103));
    CHECK(range.min == 135);
    CHECK(range.max == 136);
    CHECK_FALSE(range.min_corner_touch);
    CHECK(range.max_corner_touch);

    range = get_edge_x_range(e, T(95));
    CHECK(range.min == 142);
    CHECK(range.max == 143);
    CHECK(range.min_corner_touch);
    CHECK_FALSE(range.max_corner_touch);
}

TEST_CASE("x range of edges that touch no pixel corners") {
    // Crosses row 5 from (1.35, 5.5) to (1.65, 4.5)
    edge<T> steep(mapbox::geometry::point<T>(0, 10), mapbox::geometry::point<T>(3, 0));
    auto range = get_edge_x_range(steep, T(5));
    CHECK(range.min == 1);
    CHECK(range.max == 2);
    CHECK_FALSE(range.min_corner_touch);
    CHECK_FALSE(range.max_corner_touch);

    edge<T> horizontal(mapbox::geometry::point<T>(5, 7), mapbox::geometry::point<T>(1, 7));
    range = get_edge_x_range(horizontal, T(7));
    CHECK(range.min == 1);
    CHECK(range.max == 5);
    CHECK_FALSE(range.min_corner_touch);
    CHECK_FALSE(range.max_corner_touch);

    edge<T> vertical(mapbox::geometry::point<T>(4, 0), mapbox::geometry::point<T>(4, 10));
    range = get_edge_x_range(vertical, T(5));
    CHECK(range.min == 4);
    CHECK(range.max == 4);
    CHECK_FALSE(range.min_corner_touch);
    CHECK_FALSE(range.max_corner_touch);
}
