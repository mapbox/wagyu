#include "catch.hpp"

#include <mapbox/geometry/polygon.hpp>

#include <mapbox/geometry/wagyu/wagyu.hpp>

#include <string>
#include <vector>

using namespace mapbox::geometry::wagyu;
using T = std::int64_t;

namespace {

using hot_point = mapbox::geometry::point<T>;
using lring = mapbox::geometry::linear_ring<T>;
using mpoly = mapbox::geometry::multi_polygon<T>;

lring make_ring(std::vector<std::pair<T, T>> const& pts) {
    lring r;
    for (auto const& p : pts) {
        r.push_back(hot_point(p.first, p.second));
    }
    if (r.front() != r.back()) {
        r.push_back(r.front());
    }
    return r;
}

// Clean one geometry with a union, optionally also snapping to a common set of hot pixels
mpoly clean(lring const& r, std::vector<hot_point> const* hot) {
    wagyu<T> w;
    w.add_ring(r);
    if (hot != nullptr) {
        w.add_hot_pixels(*hot);
    }
    mpoly out;
    w.execute(clip_type_union, out, fill_type_positive, fill_type_positive);
    return out;
}

// The hot pixels of several geometries together
std::vector<hot_point> common_hot_pixels(std::vector<lring> const& rings) {
    wagyu<T> w;
    for (auto const& r : rings) {
        w.add_ring(r);
    }
    return w.hot_pixels();
}

// Even-odd test of a hot_point against all the rings of a multipolygon
bool inside(mpoly const& mp, double x, double y) {
    bool c = false;
    for (auto const& poly : mp) {
        for (auto const& r : poly) {
            for (std::size_t i = 0; i + 1 < r.size(); i++) {
                double x1 = static_cast<double>(r[i].x), y1 = static_cast<double>(r[i].y);
                double x2 = static_cast<double>(r[i + 1].x), y2 = static_cast<double>(r[i + 1].y);
                if ((y1 > y) != (y2 > y) && x < x1 + (y - y1) * (x2 - x1) / (y2 - y1)) {
                    c = !c;
                }
            }
        }
    }
    return c;
}

int orient(hot_point const& a, hot_point const& b, hot_point const& c) {
    T v = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    return (v > 0) - (v < 0);
}

// Number of pairs of edges, one from each multipolygon, that properly cross
std::size_t crossings(mpoly const& a, mpoly const& b) {
    std::size_t n = 0;
    for (auto const& pa : a) {
        for (auto const& ra : pa) {
            for (std::size_t i = 0; i + 1 < ra.size(); i++) {
                for (auto const& pb : b) {
                    for (auto const& rb : pb) {
                        for (std::size_t j = 0; j + 1 < rb.size(); j++) {
                            if (orient(ra[i], ra[i + 1], rb[j]) * orient(ra[i], ra[i + 1], rb[j + 1]) < 0 &&
                                orient(rb[j], rb[j + 1], ra[i]) * orient(rb[j], rb[j + 1], ra[i + 1]) < 0) {
                                n++;
                            }
                        }
                    }
                }
            }
        }
    }
    return n;
}

lring parse(std::string const& s) {
    std::vector<std::pair<T, T>> pts;
    std::size_t pos = 0;
    while (pos < s.size()) {
        std::size_t end = s.find(' ', pos);
        if (end == std::string::npos) {
            end = s.size();
        }
        std::string tok = s.substr(pos, end - pos);
        std::size_t comma = tok.find(',');
        pts.emplace_back(std::stoll(tok.substr(0, comma)), std::stoll(tok.substr(comma + 1)));
        pos = end + 1;
    }
    return make_ring(pts);
}

} // namespace

TEST_CASE("snapping to common hot pixels keeps a shared border consistent") {
    // Two adjacent polygons (Census blocks rounded to tile coordinates) that
    // share a long diagonal border. One of the larger polygon's own vertices
    // was rounded across that border, so cleaning it on its own snaps its copy
    // of the border through a hot pixel that the other polygon doesn't have,
    // and pixels between the two copies end up in neither polygon.
    lring sliver = make_ring({ { 227, 197 }, { 228, 197 }, { 235, 226 }, { 235, 226 }, { 227, 197 } });
    lring block = make_ring({ { 241, 226 },
                              { 235, 226 },
                              { 228, 197 },
                              { 230, 197 },
                              { 229, 199 },
                              { 229, 202 },
                              { 231, 207 },
                              { 234, 208 },
                              { 234, 213 },
                              { 235, 218 },
                              { 238, 223 },
                              { 241, 224 },
                              { 241, 226 } });

    wagyu<T> both;
    both.add_ring(sliver);
    both.add_ring(block);
    mpoly together;
    both.execute(clip_type_union, together, fill_type_positive, fill_type_positive);

    auto gaps = [&](mpoly const& a, mpoly const& b) {
        int n = 0;
        for (int y = 190; y < 230; y++) {
            for (int x = 220; x < 245; x++) {
                double px = x + 0.5, py = y + 0.5;
                if (inside(together, px, py) && !inside(a, px, py) && !inside(b, px, py)) {
                    n++;
                }
            }
        }
        return n;
    };

    CHECK(gaps(clean(sliver, nullptr), clean(block, nullptr)) > 0);

    std::vector<hot_point> hot = common_hot_pixels({ sliver, block });
    mpoly s = clean(sliver, &hot);
    mpoly b = clean(block, &hot);
    CHECK(gaps(s, b) == 0);
    CHECK(crossings(s, b) == 0);
}

TEST_CASE("snapping to common hot pixels doesn't make neighboring edges cross") {
    // Five adjacent polygons around a sliver whose sides crossed each other when
    // they were rounded. With closed hot pixels, edges passing diagonally through
    // pixel corners were snapped into zigzags that visited the same pixels in
    // different orders in different polygons, and two neighbors' edges crossed.
    std::vector<lring> rings = {
        parse(
            "196,147 196,147 196,149 199,147 198,146 199,146 200,147 200,148 201,149 200,150 203,150 203,155 204,154 "
            "204,155 207,158 207,158 201,152 203,153 203,150 200,150 201,149 198,146 199,148 197,148 198,149 196,147"),
        parse("196,149 196,147 199,145 200,147 199,146 198,146 199,147 196,149"),
        parse("198,146 201,149 200,150 203,150 203,153 201,152 207,158 206,162 192,162 192,148 196,147 198,149 197,148 "
              "199,148 198,146"),
        parse("200,148 207,148 207,158 204,155 204,154 203,155 203,150 200,150 201,149 200,148"),
        parse("199,145 207,144 207,148 200,148 200,147 199,145"),
    };

    std::vector<hot_point> hot = common_hot_pixels(rings);
    std::vector<mpoly> out;
    for (auto const& r : rings) {
        out.push_back(clean(r, &hot));
    }

    std::size_t n = 0;
    for (std::size_t a = 0; a < out.size(); a++) {
        for (std::size_t b = a + 1; b < out.size(); b++) {
            n += crossings(out[a], out[b]);
        }
    }
    CHECK(n == 0);
}
