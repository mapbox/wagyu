#include "catch.hpp"

#include <mapbox/geometry/polygon.hpp>

#include <mapbox/geometry/wagyu/wagyu.hpp>

#include <cstdlib>

using namespace mapbox::geometry::wagyu;
using T = std::int64_t;

TEST_CASE("no input test") {

    mapbox::geometry::wagyu::wagyu<std::int64_t> wagyu;

    mapbox::geometry::multi_polygon<std::int64_t> solution;
    CHECK_FALSE(wagyu.execute(mapbox::geometry::wagyu::clip_type_union, solution,
                              mapbox::geometry::wagyu::fill_type_positive,
                              mapbox::geometry::wagyu::fill_type_positive));
}

TEST_CASE("simple test for winding order - positive") {

    // This ring is counter-clockwise
    mapbox::geometry::linear_ring<std::int64_t> ring;
    ring.push_back(mapbox::geometry::point<std::int64_t>(0, 0));
    ring.push_back(mapbox::geometry::point<std::int64_t>(1, 0));
    ring.push_back(mapbox::geometry::point<std::int64_t>(1, 1));
    ring.push_back(mapbox::geometry::point<std::int64_t>(0, 1));
    ring.push_back(mapbox::geometry::point<std::int64_t>(0, 0));

    mapbox::geometry::wagyu::wagyu<std::int64_t> wagyu;
    wagyu.add_ring(ring);

    mapbox::geometry::multi_polygon<std::int64_t> solution;
    wagyu.execute(mapbox::geometry::wagyu::clip_type_union, solution, mapbox::geometry::wagyu::fill_type_positive,
                  mapbox::geometry::wagyu::fill_type_positive);

    REQUIRE(solution.size() == 1);
    // Check first polygon number of rings
    REQUIRE(solution[0].size() == 1);

    // Check Ring 1 is counter clockwise as well
    REQUIRE(solution[0][0].size() == 5);
    CHECK(solution[0][0][0].x == 1);
    CHECK(solution[0][0][0].y == 0);

    CHECK(solution[0][0][1].x == 1);
    CHECK(solution[0][0][1].y == 1);

    CHECK(solution[0][0][2].x == 0);
    CHECK(solution[0][0][2].y == 1);

    CHECK(solution[0][0][3].x == 0);
    CHECK(solution[0][0][3].y == 0);

    CHECK(solution[0][0][4].x == 1);
    CHECK(solution[0][0][4].y == 0);
}

TEST_CASE("simple test for winding order - negative") {
    mapbox::geometry::linear_ring<std::int64_t> ring;
    ring.push_back(mapbox::geometry::point<std::int64_t>(0, 0));
    ring.push_back(mapbox::geometry::point<std::int64_t>(1, 0));
    ring.push_back(mapbox::geometry::point<std::int64_t>(1, 1));
    ring.push_back(mapbox::geometry::point<std::int64_t>(0, 1));
    ring.push_back(mapbox::geometry::point<std::int64_t>(0, 0));

    mapbox::geometry::wagyu::wagyu<std::int64_t> wagyu;
    wagyu.add_ring(ring);

    mapbox::geometry::multi_polygon<std::int64_t> solution;
    wagyu.execute(mapbox::geometry::wagyu::clip_type_union, solution, mapbox::geometry::wagyu::fill_type_negative,
                  mapbox::geometry::wagyu::fill_type_negative);

    REQUIRE(solution.empty());
}

TEST_CASE("simple test of entire vatti") {

    mapbox::geometry::wagyu::wagyu<T> clipper;
    mapbox::geometry::polygon<T> polygon0;
    mapbox::geometry::linear_ring<T> ring0_0;
    ring0_0.push_back({ -79102, 0 });
    ring0_0.push_back({ -70312, -55285 });
    ring0_0.push_back({ 85254, -30747 });
    ring0_0.push_back({ 58008, 80592 });
    ring0_0.push_back({ -79102, 0 });
    polygon0.push_back(ring0_0);

    mapbox::geometry::linear_ring<T> ring0_1;
    ring0_1.push_back({ 44824, 42149 });
    ring0_1.push_back({ 51855, -21089 });
    ring0_1.push_back({ -65918, -32502 });
    ring0_1.push_back({ -50098, 4394 });
    ring0_1.push_back({ 44824, 42149 });
    polygon0.push_back(ring0_1);

    clipper.add_polygon(polygon0, polygon_type::polygon_type_subject);

    mapbox::geometry::polygon<T> polygon1;
    mapbox::geometry::linear_ring<T> ring1_0;
    ring1_0.push_back({ 31201, 8349 });
    ring1_0.push_back({ 4834, 19771 });
    ring1_0.push_back({ -25488, -6592 });
    ring1_0.push_back({ 10547, -19771 });
    ring1_0.push_back({ 31201, 8349 });
    polygon1.push_back(ring1_0);

    clipper.add_polygon(polygon1, polygon_type::polygon_type_clip);

    mapbox::geometry::polygon<T> polygon2;
    mapbox::geometry::linear_ring<T> ring2_0;
    ring2_0.push_back({ -40430, -3076 });
    ring2_0.push_back({ -26367, -18454 });
    ring2_0.push_back({ 34277, -4834 });
    ring2_0.push_back({ 33838, 17136 });
    ring2_0.push_back({ -40430, -3076 });
    polygon2.push_back(ring2_0);

    clipper.add_polygon(polygon2, polygon_type::polygon_type_subject);

    mapbox::geometry::multi_polygon<T> solution;
    clipper.execute(clip_type_union, solution, fill_type_even_odd, fill_type_even_odd);

    REQUIRE(solution.size() == 2);
    // Check first polygon number of rings
    REQUIRE(solution[0].size() == 2);
    // Check second polygon number of rings
    REQUIRE(solution[1].size() == 1);

    // Check Ring 1
    REQUIRE(solution[0][0].size() == 5);
    CHECK(solution[0][0][0].x == -70312);
    CHECK(solution[0][0][0].y == -55285);
    CHECK(solution[0][0][1].x == 85254);
    CHECK(solution[0][0][1].y == -30747);
    CHECK(solution[0][0][2].x == 58008);
    CHECK(solution[0][0][2].y == 80592);
    CHECK(solution[0][0][3].x == -79102);
    CHECK(solution[0][0][3].y == 0);
    CHECK(solution[0][0][4].x == -70312);
    CHECK(solution[0][0][4].y == -55285);

    REQUIRE(solution[0][1].size() == 5);
    CHECK(solution[0][1][0].x == -65918);
    CHECK(solution[0][1][0].y == -32502);
    CHECK(solution[0][1][1].x == -50098);
    CHECK(solution[0][1][1].y == 4394);
    CHECK(solution[0][1][2].x == 44824);
    CHECK(solution[0][1][2].y == 42149);
    CHECK(solution[0][1][3].x == 51855);
    CHECK(solution[0][1][3].y == -21089);
    CHECK(solution[0][1][4].x == -65918);
    CHECK(solution[0][1][4].y == -32502);

    CHECK(solution[1][0].size() == 11);
}

TEST_CASE("simple test of entire vatti - reverse output") {

    mapbox::geometry::wagyu::wagyu<T> clipper;
    mapbox::geometry::polygon<T> polygon0;
    mapbox::geometry::linear_ring<T> ring0_0;
    ring0_0.push_back({ -79102, 0 });
    ring0_0.push_back({ -70312, -55285 });
    ring0_0.push_back({ 85254, -30747 });
    ring0_0.push_back({ 58008, 80592 });
    ring0_0.push_back({ -79102, 0 });
    polygon0.push_back(ring0_0);

    mapbox::geometry::linear_ring<T> ring0_1;
    ring0_1.push_back({ 44824, 42149 });
    ring0_1.push_back({ 51855, -21089 });
    ring0_1.push_back({ -65918, -32502 });
    ring0_1.push_back({ -50098, 4394 });
    ring0_1.push_back({ 44824, 42149 });
    polygon0.push_back(ring0_1);

    clipper.add_polygon(polygon0, polygon_type::polygon_type_subject);

    mapbox::geometry::polygon<T> polygon1;
    mapbox::geometry::linear_ring<T> ring1_0;
    ring1_0.push_back({ 31201, 8349 });
    ring1_0.push_back({ 4834, 19771 });
    ring1_0.push_back({ -25488, -6592 });
    ring1_0.push_back({ 10547, -19771 });
    ring1_0.push_back({ 31201, 8349 });
    polygon1.push_back(ring1_0);

    clipper.add_polygon(polygon1, polygon_type::polygon_type_clip);

    mapbox::geometry::polygon<T> polygon2;
    mapbox::geometry::linear_ring<T> ring2_0;
    ring2_0.push_back({ -40430, -3076 });
    ring2_0.push_back({ -26367, -18454 });
    ring2_0.push_back({ 34277, -4834 });
    ring2_0.push_back({ 33838, 17136 });
    ring2_0.push_back({ -40430, -3076 });
    polygon2.push_back(ring2_0);

    clipper.add_polygon(polygon2, polygon_type::polygon_type_subject);

    mapbox::geometry::multi_polygon<T> solution;
    clipper.reverse_rings(true);
    clipper.execute(clip_type_union, solution, fill_type_even_odd, fill_type_even_odd);

    REQUIRE(solution.size() == 2);
    // Check first polygon number of rings
    REQUIRE(solution[0].size() == 2);
    // Check second polygon number of rings
    REQUIRE(solution[1].size() == 1);

    // Check Ring 1
    REQUIRE(solution[0][0].size() == 5);
    CHECK(solution[0][0][0].x == -70312);
    CHECK(solution[0][0][0].y == -55285);
    CHECK(solution[0][0][1].x == -79102);
    CHECK(solution[0][0][1].y == 0);
    CHECK(solution[0][0][2].x == 58008);
    CHECK(solution[0][0][2].y == 80592);
    CHECK(solution[0][0][3].x == 85254);
    CHECK(solution[0][0][3].y == -30747);
    CHECK(solution[0][0][4].x == -70312);
    CHECK(solution[0][0][4].y == -55285);

    REQUIRE(solution[0][1].size() == 5);
    CHECK(solution[0][1][0].x == -65918);
    CHECK(solution[0][1][0].y == -32502);
    CHECK(solution[0][1][1].x == 51855);
    CHECK(solution[0][1][1].y == -21089);
    CHECK(solution[0][1][2].x == 44824);
    CHECK(solution[0][1][2].y == 42149);
    CHECK(solution[0][1][3].x == -50098);
    CHECK(solution[0][1][3].y == 4394);
    CHECK(solution[0][1][4].x == -65918);
    CHECK(solution[0][1][4].y == -32502);

    CHECK(solution[1][0].size() == 11);
}

TEST_CASE("simple test of entire vatti -- ring input and output as int32_t") {

    using T2 = std::int32_t;

    mapbox::geometry::wagyu::wagyu<T> clipper;
    mapbox::geometry::polygon<T2> polygon0;
    mapbox::geometry::linear_ring<T2> ring0_0;
    ring0_0.push_back({ -79102, 0 });
    ring0_0.push_back({ -70312, -55285 });
    ring0_0.push_back({ 85254, -30747 });
    ring0_0.push_back({ 58008, 80592 });
    ring0_0.push_back({ -79102, 0 });
    polygon0.push_back(ring0_0);

    mapbox::geometry::linear_ring<T2> ring0_1;
    ring0_1.push_back({ 44824, 42149 });
    ring0_1.push_back({ 51855, -21089 });
    ring0_1.push_back({ -65918, -32502 });
    ring0_1.push_back({ -50098, 4394 });
    ring0_1.push_back({ 44824, 42149 });
    polygon0.push_back(ring0_1);

    clipper.add_polygon(polygon0, polygon_type::polygon_type_subject);

    mapbox::geometry::polygon<T2> polygon1;
    mapbox::geometry::linear_ring<T2> ring1_0;
    ring1_0.push_back({ 31201, 8349 });
    ring1_0.push_back({ 4834, 19771 });
    ring1_0.push_back({ -25488, -6592 });
    ring1_0.push_back({ 10547, -19771 });
    ring1_0.push_back({ 31201, 8349 });
    polygon1.push_back(ring1_0);

    clipper.add_polygon(polygon1, polygon_type::polygon_type_clip);

    mapbox::geometry::polygon<T2> polygon2;
    mapbox::geometry::linear_ring<T2> ring2_0;
    ring2_0.push_back({ -40430, -3076 });
    ring2_0.push_back({ -26367, -18454 });
    ring2_0.push_back({ 34277, -4834 });
    ring2_0.push_back({ 33838, 17136 });
    ring2_0.push_back({ -40430, -3076 });
    polygon2.push_back(ring2_0);

    clipper.add_polygon(polygon2, polygon_type::polygon_type_subject);

    mapbox::geometry::multi_polygon<T2> solution;
    clipper.execute(clip_type_union, solution, fill_type_even_odd, fill_type_even_odd);

    REQUIRE(solution.size() == 2);
    // Check first polygon number of rings
    REQUIRE(solution[0].size() == 2);
    // Check second polygon number of rings
    REQUIRE(solution[1].size() == 1);

    // Check Ring 1
    REQUIRE(solution[0][0].size() == 5);
    CHECK(solution[0][0][0].x == -70312);
    CHECK(solution[0][0][0].y == -55285);
    CHECK(solution[0][0][1].x == 85254);
    CHECK(solution[0][0][1].y == -30747);
    CHECK(solution[0][0][2].x == 58008);
    CHECK(solution[0][0][2].y == 80592);
    CHECK(solution[0][0][3].x == -79102);
    CHECK(solution[0][0][3].y == 0);
    CHECK(solution[0][0][4].x == -70312);
    CHECK(solution[0][0][4].y == -55285);

    REQUIRE(solution[0][1].size() == 5);
    CHECK(solution[0][1][0].x == -65918);
    CHECK(solution[0][1][0].y == -32502);
    CHECK(solution[0][1][1].x == -50098);
    CHECK(solution[0][1][1].y == 4394);
    CHECK(solution[0][1][2].x == 44824);
    CHECK(solution[0][1][2].y == 42149);
    CHECK(solution[0][1][3].x == 51855);
    CHECK(solution[0][1][3].y == -21089);
    CHECK(solution[0][1][4].x == -65918);
    CHECK(solution[0][1][4].y == -32502);

    CHECK(solution[1][0].size() == 11);
}

TEST_CASE("simple test of entire vatti -- all processing as int32_t") {

    using T2 = std::int32_t;

    mapbox::geometry::wagyu::wagyu<T2> clipper;
    mapbox::geometry::polygon<T2> polygon0;
    mapbox::geometry::linear_ring<T2> ring0_0;
    ring0_0.push_back({ -79102, 0 });
    ring0_0.push_back({ -70312, -55285 });
    ring0_0.push_back({ 85254, -30747 });
    ring0_0.push_back({ 58008, 80592 });
    ring0_0.push_back({ -79102, 0 });
    polygon0.push_back(ring0_0);

    mapbox::geometry::linear_ring<T2> ring0_1;
    ring0_1.push_back({ 44824, 42149 });
    ring0_1.push_back({ 51855, -21089 });
    ring0_1.push_back({ -65918, -32502 });
    ring0_1.push_back({ -50098, 4394 });
    ring0_1.push_back({ 44824, 42149 });
    polygon0.push_back(ring0_1);

    clipper.add_polygon(polygon0, polygon_type::polygon_type_subject);

    mapbox::geometry::polygon<T2> polygon1;
    mapbox::geometry::linear_ring<T2> ring1_0;
    ring1_0.push_back({ 31201, 8349 });
    ring1_0.push_back({ 4834, 19771 });
    ring1_0.push_back({ -25488, -6592 });
    ring1_0.push_back({ 10547, -19771 });
    ring1_0.push_back({ 31201, 8349 });
    polygon1.push_back(ring1_0);

    clipper.add_polygon(polygon1, polygon_type::polygon_type_clip);

    mapbox::geometry::polygon<T2> polygon2;
    mapbox::geometry::linear_ring<T2> ring2_0;
    ring2_0.push_back({ -40430, -3076 });
    ring2_0.push_back({ -26367, -18454 });
    ring2_0.push_back({ 34277, -4834 });
    ring2_0.push_back({ 33838, 17136 });
    ring2_0.push_back({ -40430, -3076 });
    polygon2.push_back(ring2_0);

    clipper.add_polygon(polygon2, polygon_type::polygon_type_subject);

    mapbox::geometry::multi_polygon<T2> solution;
    clipper.execute(clip_type_union, solution, fill_type_even_odd, fill_type_even_odd);

    REQUIRE(solution.size() == 2);
    // Check first polygon number of rings
    REQUIRE(solution[0].size() == 2);
    // Check second polygon number of rings
    REQUIRE(solution[1].size() == 1);

    // Check Ring 1
    REQUIRE(solution[0][0].size() == 5);
    CHECK(solution[0][0][0].x == -70312);
    CHECK(solution[0][0][0].y == -55285);
    CHECK(solution[0][0][1].x == 85254);
    CHECK(solution[0][0][1].y == -30747);
    CHECK(solution[0][0][2].x == 58008);
    CHECK(solution[0][0][2].y == 80592);
    CHECK(solution[0][0][3].x == -79102);
    CHECK(solution[0][0][3].y == 0);
    CHECK(solution[0][0][4].x == -70312);
    CHECK(solution[0][0][4].y == -55285);

    REQUIRE(solution[0][1].size() == 5);
    CHECK(solution[0][1][0].x == -65918);
    CHECK(solution[0][1][0].y == -32502);
    CHECK(solution[0][1][1].x == -50098);
    CHECK(solution[0][1][1].y == 4394);
    CHECK(solution[0][1][2].x == 44824);
    CHECK(solution[0][1][2].y == 42149);
    CHECK(solution[0][1][3].x == 51855);
    CHECK(solution[0][1][3].y == -21089);
    CHECK(solution[0][1][4].x == -65918);
    CHECK(solution[0][1][4].y == -32502);

    CHECK(solution[1][0].size() == 11);
}

TEST_CASE("Test crash with two quads") {
    mapbox::geometry::wagyu::wagyu<int64_t> clipper;
    clipper.add_polygon(
        mapbox::geometry::polygon<int64_t>{
            { { -29, 1920 }, { 30, 2017 }, { 55, 2176 }, { -128, 1920 }, { -29, 1920 } } },
        polygon_type::polygon_type_subject);
    clipper.add_polygon(
        mapbox::geometry::polygon<int64_t>{
            { { -128, 1778 }, { -88, 1823 }, { 30, 2017 }, { -128, 2176 }, { -128, 1778 } } },
        polygon_type::polygon_type_subject);
    mapbox::geometry::multi_polygon<int64_t> solution;
    clipper.execute(clip_type::clip_type_union, solution, fill_type::fill_type_non_zero, fill_type::fill_type_non_zero);
    REQUIRE(!solution.empty());
}

TEST_CASE("diagonal polygon one unit wide is not collapsed by snap rounding") {
    // Two parallel 45 degree edges one unit apart. Each edge passes exactly
    // through the corner of the hot pixel around the other edge's endpoint,
    // without passing through the pixel itself. Snapping each edge to those
    // hot pixels collapsed this valid polygon, with an area of 7, to nothing.
    mapbox::geometry::linear_ring<std::int64_t> ring;
    ring.push_back(mapbox::geometry::point<std::int64_t>(135, 103));
    ring.push_back(mapbox::geometry::point<std::int64_t>(143, 95));
    ring.push_back(mapbox::geometry::point<std::int64_t>(143, 96));
    ring.push_back(mapbox::geometry::point<std::int64_t>(137, 102));
    ring.push_back(mapbox::geometry::point<std::int64_t>(135, 103));

    mapbox::geometry::wagyu::wagyu<std::int64_t> wagyu;
    wagyu.add_ring(ring);

    mapbox::geometry::multi_polygon<std::int64_t> solution;
    wagyu.execute(mapbox::geometry::wagyu::clip_type_union, solution, mapbox::geometry::wagyu::fill_type_positive,
                  mapbox::geometry::wagyu::fill_type_positive);

    REQUIRE(solution.size() == 1);
    REQUIRE(solution[0].size() == 1);

    std::int64_t twice_area = 0;
    auto const& r = solution[0][0];
    for (std::size_t i = 0; i + 1 < r.size(); ++i) {
        twice_area += r[i].x * r[i + 1].y - r[i + 1].x * r[i].y;
    }
    CHECK(std::abs(twice_area) == 14);
}

namespace {

std::int64_t
cross(mapbox::geometry::point<T> const& o, mapbox::geometry::point<T> const& a, mapbox::geometry::point<T> const& b) {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

std::int64_t
dot(mapbox::geometry::point<T> const& o, mapbox::geometry::point<T> const& a, mapbox::geometry::point<T> const& b) {
    return (a.x - o.x) * (b.x - o.x) + (a.y - o.y) * (b.y - o.y);
}

// Whether two segments cross, or overlap on the same line, other than at a
// shared end point.
bool segments_conflict(mapbox::geometry::point<T> const& a1,
                       mapbox::geometry::point<T> const& a2,
                       mapbox::geometry::point<T> const& b1,
                       mapbox::geometry::point<T> const& b2) {
    std::int64_t const d1 = cross(a1, a2, b1);
    std::int64_t const d2 = cross(a1, a2, b2);
    std::int64_t const d3 = cross(b1, b2, a1);
    std::int64_t const d4 = cross(b1, b2, a2);
    if (d1 == 0 && d2 == 0) {
        // On the same line: they overlap if an end point of one lies strictly
        // inside the other, or if they're the same segment.
        auto inside = [](mapbox::geometry::point<T> const& p, mapbox::geometry::point<T> const& s1,
                         mapbox::geometry::point<T> const& s2) { return p != s1 && p != s2 && dot(p, s1, s2) < 0; };
        return inside(b1, a1, a2) || inside(b2, a1, a2) || inside(a1, b1, b2) || inside(a2, b1, b2) ||
               (a1 == b1 && a2 == b2) || (a1 == b2 && a2 == b1);
    }
    return ((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0));
}

// A minimal validity check for the output of a clip: no spikes, and no ring
// edges that cross or overlap other ring edges of the same polygon.
std::string find_problem(mapbox::geometry::multi_polygon<T> const& solution) {
    for (auto const& polygon : solution) {
        std::vector<std::pair<mapbox::geometry::point<T>, mapbox::geometry::point<T>>> segments;
        for (auto const& ring : polygon) {
            std::size_t const n = ring.size() - 1; // rings are closed
            for (std::size_t i = 0; i < n; ++i) {
                auto const& prev = ring[(i + n - 1) % n];
                auto const& curr = ring[i];
                auto const& next = ring[i + 1];
                if (cross(curr, prev, next) == 0 && dot(curr, prev, next) > 0) {
                    return "spike at (" + std::to_string(curr.x) + ", " + std::to_string(curr.y) + ")";
                }
                segments.emplace_back(curr, next);
            }
        }
        for (std::size_t i = 0; i < segments.size(); ++i) {
            for (std::size_t j = i + 1; j < segments.size(); ++j) {
                if (segments_conflict(segments[i].first, segments[i].second, segments[j].first, segments[j].second)) {
                    return "edges cross or overlap at (" + std::to_string(segments[j].first.x) + ", " +
                           std::to_string(segments[j].first.y) + ")";
                }
            }
        }
    }
    return "";
}

std::string clip_ring(std::vector<mapbox::geometry::point<T>> points, clip_type ct, fill_type ft) {
    points.push_back(points.front());
    mapbox::geometry::polygon<T> polygon;
    polygon.emplace_back(points.begin(), points.end());
    mapbox::geometry::wagyu::wagyu<T> wagyu;
    wagyu.add_polygon(polygon, polygon_type_subject);
    mapbox::geometry::multi_polygon<T> solution;
    try {
        wagyu.execute(ct, solution, ft, fill_type_even_odd);
    } catch (std::exception const& ex) {
        return std::string("exception: ") + ex.what();
    }
    return find_problem(solution);
}

} // namespace

TEST_CASE("an edge snapped to one hot pixel whose corner it touches is snapped to all of them") {
    // In each ring, a 45 degree edge passes through the corners of several hot
    // pixels, and only one or two of them come from intersections. Snapping the
    // edge to those moved it onto the line through the centers of the others,
    // and skipping the others made the result invalid.
    CHECK(clip_ring({ { 14, 41 }, { 15, 27 }, { 13, 43 }, { 19, 37 }, { 42, 11 }, { 7, 49 }, { 1, 0 }, { 26, 30 } },
                    clip_type_difference, fill_type_even_odd) == "");
    CHECK(clip_ring({ { 18, 43 }, { 45, 22 }, { 27, 40 }, { 27, 0 }, { 39, 27 }, { 2, 10 }, { 17, 49 }, { 33, 33 } },
                    clip_type_x_or, fill_type_positive) == "");
    CHECK(clip_ring({ { 16, 7 },
                      { 0, 22 },
                      { 17, 5 },
                      { 30, 34 },
                      { 21, 1 },
                      { 10, 12 },
                      { 47, 5 },
                      { 4, 16 },
                      { 26, 7 },
                      { 17, 5 },
                      { 37, 14 } },
                    clip_type_x_or, fill_type_even_odd) == "");
}

TEST_CASE("edges that overlap on the same line are snapped to hot pixels whose corners they touch the same way") {
    // In each ring, two 45 degree edges overlap on the same line, and only one
    // of them intersects other edges. Snapping only that one to a hot pixel
    // whose corner both touch separated them.
    CHECK(clip_ring({ { 0, 33 },
                      { 8, 27 },
                      { 23, 12 },
                      { 9, 27 },
                      { 45, 29 },
                      { 19, 3 },
                      { 14, 21 },
                      { 2, 33 },
                      { 49, 17 },
                      { 27, 44 } },
                    clip_type_x_or, fill_type_non_zero) == "");
    CHECK(clip_ring({ { 27, 47 },
                      { 46, 0 },
                      { 17, 29 },
                      { 37, 7 },
                      { 35, 11 },
                      { 40, 6 },
                      { 33, 36 },
                      { 20, 18 },
                      { 39, 6 },
                      { 2, 22 } },
                    clip_type_x_or, fill_type_non_zero) == "");
}

TEST_CASE("edges with coordinates beyond LOW_RANGE are snapped to all hot pixels whose corners they touch") {
    // The rings of the two test cases above, moved beyond LOW_RANGE, where the
    // integer arithmetic that finds edges to snap at corners could overflow.
    std::vector<mapbox::geometry::point<T>> ring1 = { { 14, 41 }, { 15, 27 }, { 13, 43 }, { 19, 37 },
                                                      { 42, 11 }, { 7, 49 },  { 1, 0 },   { 26, 30 } };
    std::vector<mapbox::geometry::point<T>> ring2 = { { 0, 33 }, { 8, 27 },  { 23, 12 }, { 9, 27 },  { 45, 29 },
                                                      { 19, 3 }, { 14, 21 }, { 2, 33 },  { 49, 17 }, { 27, 44 } };
    for (auto* ring : { &ring1, &ring2 }) {
        for (auto& p : *ring) {
            p.x += mapbox::geometry::wagyu::LOW_RANGE;
            p.y -= mapbox::geometry::wagyu::LOW_RANGE;
        }
    }
    CHECK(clip_ring(ring1, clip_type_difference, fill_type_even_odd) == "");
    CHECK(clip_ring(ring2, clip_type_x_or, fill_type_non_zero) == "");
}
