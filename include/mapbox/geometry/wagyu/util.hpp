#pragma once

#include <cmath>
#include <cstdint>
#include <limits>

#include <mapbox/geometry/point.hpp>
#include <mapbox/geometry/polygon.hpp>
#include <mapbox/geometry/wagyu/almost_equal.hpp>
#include <mapbox/geometry/wagyu/point.hpp>
#include <mapbox/geometry/wagyu/wide_integer.hpp>

namespace mapbox {
namespace geometry {
namespace wagyu {

// std::gcd is C++17
inline std::int64_t greatest_common_divisor(std::int64_t a, std::int64_t b) {
    a = a < 0 ? -a : a;
    b = b < 0 ? -b : b;
    while (b != 0) {
        std::int64_t const r = a % b;
        a = b;
        b = r;
    }
    return a;
}

template <typename T>
double area(mapbox::geometry::linear_ring<T> const& poly) {
    std::size_t size = poly.size();
    if (size < 3) {
        return 0.0;
    }

    double a = 0.0;
    auto itr = poly.begin();
    auto itr_prev = poly.end();
    --itr_prev;
    a += static_cast<double>(itr_prev->x + itr->x) * static_cast<double>(itr_prev->y - itr->y);
    ++itr;
    itr_prev = poly.begin();
    for (; itr != poly.end(); ++itr, ++itr_prev) {
        a += static_cast<double>(itr_prev->x + itr->x) * static_cast<double>(itr_prev->y - itr->y);
    }
    return -a * 0.5;
}

inline bool values_are_equal(double x, double y) {
    return util::FloatingPoint<double>(x).AlmostEquals(util::FloatingPoint<double>(y));
}

inline bool value_is_zero(double val) {
    return values_are_equal(val, static_cast<double>(0.0));
}

inline bool greater_than_or_equal(double x, double y) {
    return x > y || values_are_equal(x, y);
}

inline bool greater_than(double x, double y) {
    return (!values_are_equal(x, y) && x > y);
}

inline bool less_than(double x, double y) {
    return (!values_are_equal(x, y) && x < y);
}

namespace detail {

// add_linear_ring rejects rings with a coordinate outside [lowest, highest], so
// that the difference of any two coordinates fits T after integral promotion,
// which is the type that coordinates are subtracted in. For std::int64_t, this
// is +/- HIGH_RANGE, and for std::int32_t, +/- LOW_RANGE. Types narrower than
// int can use their whole range.
template <typename T>
struct coordinate_limit {
    using difference_type = decltype(T() - T());
    static constexpr std::int64_t half_range = std::numeric_limits<difference_type>::max() / 2;
    static constexpr bool whole_range = std::numeric_limits<T>::max() <= half_range;
    static constexpr std::int64_t lowest = whole_range ? std::numeric_limits<T>::min() : -half_range;
    static constexpr std::int64_t highest = whole_range ? std::numeric_limits<T>::max() : half_range;
};

// The product of two coordinate differences, which fits std::int64_t for 32-bit
// coordinates, but needs 128 bits for 64-bit ones.
template <typename T, bool = (sizeof(T) > sizeof(std::int32_t))>
struct cross_product {
    static std::int64_t multiply(std::int64_t lhs, std::int64_t rhs) {
        return lhs * rhs;
    }
};

template <typename T>
struct cross_product<T, true> {
    static wide_integer multiply(std::int64_t lhs, std::int64_t rhs) {
        return multiply_wide(lhs, rhs);
    }
};

template <typename T>
bool cross_products_equal(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d) {
    return cross_product<T>::multiply(a, b) == cross_product<T>::multiply(c, d);
}

} // namespace detail

template <typename T>
bool slopes_equal(mapbox::geometry::point<T> const& pt1,
                  mapbox::geometry::point<T> const& pt2,
                  mapbox::geometry::point<T> const& pt3) {
    return detail::cross_products_equal<T>(pt1.y - pt2.y, pt2.x - pt3.x, pt1.x - pt2.x, pt2.y - pt3.y);
}

template <typename T>
bool slopes_equal(mapbox::geometry::wagyu::point<T> const& pt1,
                  mapbox::geometry::wagyu::point<T> const& pt2,
                  mapbox::geometry::point<T> const& pt3) {
    return detail::cross_products_equal<T>(pt1.y - pt2.y, pt2.x - pt3.x, pt1.x - pt2.x, pt2.y - pt3.y);
}

template <typename T>
bool slopes_equal(mapbox::geometry::wagyu::point<T> const& pt1,
                  mapbox::geometry::wagyu::point<T> const& pt2,
                  mapbox::geometry::wagyu::point<T> const& pt3) {
    return detail::cross_products_equal<T>(pt1.y - pt2.y, pt2.x - pt3.x, pt1.x - pt2.x, pt2.y - pt3.y);
}

template <typename T>
bool slopes_equal(mapbox::geometry::point<T> const& pt1,
                  mapbox::geometry::point<T> const& pt2,
                  mapbox::geometry::point<T> const& pt3,
                  mapbox::geometry::point<T> const& pt4) {
    return detail::cross_products_equal<T>(pt1.y - pt2.y, pt3.x - pt4.x, pt1.x - pt2.x, pt3.y - pt4.y);
}

template <typename T>
inline T wround(double value) {
    return static_cast<T>(::llround(value));
}

template <>
inline std::int64_t wround<std::int64_t>(double value) {
    return ::llround(value);
}
} // namespace wagyu
} // namespace geometry
} // namespace mapbox
