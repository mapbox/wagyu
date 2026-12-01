#include "catch.hpp"

#include <mapbox/geometry/polygon.hpp>

#include <mapbox/geometry/wagyu/wagyu.hpp>

#include <vector>

TEST_CASE("a hole that no ring can parent is dropped instead of failing") {
    // Two mutually reversed self-intersecting rings whose union leaves a hole
    // that topology correction cannot assign to any surviving parent ring
    // (found by fuzzing in tippecanoe). This used to throw
    // "Could not properly place hole to a parent."
    std::vector<std::vector<std::pair<std::int64_t, std::int64_t>>> input = {
        { { 0, 5 }, { 5, 4 }, { 5, 1 }, { 4, 4 }, { 4, 2 }, { 7, 1 }, { 0, 5 } },
        { { 0, 5 }, { 7, 1 }, { 4, 2 }, { 4, 4 }, { 5, 1 }, { 5, 4 }, { 0, 0 }, { 0, 5 } },
    };

    mapbox::geometry::wagyu::wagyu<std::int64_t> wagyu;
    for (auto const& pts : input) {
        mapbox::geometry::linear_ring<std::int64_t> ring;
        for (auto const& p : pts) {
            ring.push_back(mapbox::geometry::point<std::int64_t>(p.first, p.second));
        }
        wagyu.add_ring(ring);
    }

    mapbox::geometry::multi_polygon<std::int64_t> solution;
    REQUIRE_NOTHROW(wagyu.execute(mapbox::geometry::wagyu::clip_type_union, solution,
                                  mapbox::geometry::wagyu::fill_type_positive,
                                  mapbox::geometry::wagyu::fill_type_positive));

    // Whatever survives still has an outer ring with some area
    for (auto const& poly : solution) {
        REQUIRE(poly.size() > 0);
        auto const& r = poly[0];
        double area = 0;
        for (std::size_t i = 0; i + 1 < r.size(); ++i) {
            area += static_cast<double>(r[i].x) * static_cast<double>(r[i + 1].y) -
                    static_cast<double>(r[i + 1].x) * static_cast<double>(r[i].y);
        }
        CHECK(area != 0);
    }
}
