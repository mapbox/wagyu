#pragma once

#include <cstdint>
#include <type_traits>

#include <mapbox/geometry/wagyu/build_edges.hpp>
#include <mapbox/geometry/wagyu/config.hpp>
#include <mapbox/geometry/wagyu/local_minimum.hpp>
#include <mapbox/geometry/wagyu/local_minimum_util.hpp>
#include <mapbox/geometry/wagyu/util.hpp>

namespace mapbox {
namespace geometry {
namespace wagyu {

namespace detail {

template <typename T1, typename T2>
bool coordinates_in_range(mapbox::geometry::linear_ring<T2> const& ring) {
    using compare_type = typename std::common_type<T2, std::int64_t>::type;
    compare_type const lowest = static_cast<compare_type>(coordinate_limit<T1>::lowest);
    compare_type const highest = static_cast<compare_type>(coordinate_limit<T1>::highest);
    for (auto const& pt : ring) {
        if (pt.x < lowest || pt.x > highest || pt.y < lowest || pt.y > highest) {
            return false;
        }
    }
    return true;
}

} // namespace detail

template <typename T1, typename T2>
bool add_linear_ring(mapbox::geometry::linear_ring<T2> const& path_geometry,
                     local_minimum_list<T1>& minima_list,
                     polygon_type p_type) {
    if (!detail::coordinates_in_range<T1>(path_geometry)) {
        return false;
    }
    edge_list<T1> new_edges;
    new_edges.reserve(path_geometry.size());
    if (!build_edge_list<T1, T2>(path_geometry, new_edges) || new_edges.empty()) {
        return false;
    }
    add_ring_to_local_minima_list(new_edges, minima_list, p_type);
    return true;
}
} // namespace wagyu
} // namespace geometry
} // namespace mapbox
