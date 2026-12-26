/*
 * This file is part of high-jump(hj).
 *
 * Copyright 2026 hanjingo <hehehunanchina@live.com>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef LINE_HPP
#define LINE_HPP

#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>
#include <utility>

namespace hj
{

template <typename Point>
class line
{
  public:
    line(const Point &point1, const Point &point2)
        : _p1(point1)
        , _p2(point2)
    {
    }

    inline const Point &p1() const { return _p1; }
    inline const Point &p2() const { return _p2; }
    inline auto         x1() const { return _p1.x(); }
    inline auto         y1() const { return _p1.y(); }
    inline auto         x2() const { return _p2.x(); }
    inline auto         y2() const { return _p2.y(); }
    inline auto         dx() const { return x2() - x1(); }
    inline auto         dy() const { return y2() - y1(); }

    inline void set_p1(const Point &point) { _p1 = point; }
    inline void set_p2(const Point &point) { _p2 = point; }

    void swap(line &other) noexcept(noexcept(std::swap(_p1, other._p1))
                                    && noexcept(std::swap(_p2, other._p2)))
    {
        using std::swap;
        swap(_p1, other._p1);
        swap(_p2, other._p2);
    }

    inline bool operator==(const line &other) const
    {
        return _p1 == other._p1 && _p2 == other._p2;
    }
    inline bool operator!=(const line &other) const
    {
        return !(*this == other);
    }

    auto length() const
    {
        using coord_t = typename std::decay<decltype(x1())>::type;
        using dist_t  = decltype(std::sqrt(coord_t{}));
        return std::hypot(static_cast<dist_t>(x2()) - static_cast<dist_t>(x1()),
                          static_cast<dist_t>(y2())
                              - static_cast<dist_t>(y1()));
    }

    auto shortest_distance_to(const line &other) const
    {
        using coord_t = typename std::decay<decltype(x1())>::type;
        using dist_t  = decltype(std::sqrt(coord_t{}));

        coord_t ax = x1();
        coord_t ay = y1();
        coord_t bx = x2();
        coord_t by = y2();

        coord_t cx = other.x1();
        coord_t cy = other.y1();
        coord_t dx = other.x2();
        coord_t dy = other.y2();

        if(_segments_intersect<dist_t>(ax, ay, bx, by, cx, cy, dx, dy))
            return dist_t{0};

        dist_t d1 = _point_to_segment_distance<dist_t>(ax, ay, cx, cy, dx, dy);
        dist_t d2 = _point_to_segment_distance<dist_t>(bx, by, cx, cy, dx, dy);
        dist_t d3 = _point_to_segment_distance<dist_t>(cx, cy, ax, ay, bx, by);
        dist_t d4 = _point_to_segment_distance<dist_t>(dx, dy, ax, ay, bx, by);

        return std::min({d1, d2, d3, d4});
    }

    /**
     * @brief Returns the signed angle from this line segment to @p other in radians.
     *
     * The angle is computed in the range [-pi, pi], where a positive value
     * indicates a counter-clockwise rotation from this segment's direction to
     * @p other's direction.
     *
     * @note Degenerate segments: if either segment has zero length (i.e.
     *       p1() == p2()), the angle is undefined geometrically; by convention
     *       this function returns 0.0.
     */
    auto angle(const line &other) const
    {
        using coord_t = typename std::decay<decltype(x1())>::type;
        using calc_t  = decltype(std::sqrt(coord_t{}));

        calc_t dx1 = static_cast<calc_t>(x2()) - static_cast<calc_t>(x1());
        calc_t dy1 = static_cast<calc_t>(y2()) - static_cast<calc_t>(y1());
        calc_t dx2 =
            static_cast<calc_t>(other.x2()) - static_cast<calc_t>(other.x1());
        calc_t dy2 =
            static_cast<calc_t>(other.y2()) - static_cast<calc_t>(other.y1());

        calc_t dot = dx1 * dx2 + dy1 * dy2;
        calc_t det = dx1 * dy2 - dy1 * dx2;
        return std::atan2(det, dot);
    }

  private:
    template <typename DistT, typename T>
    static DistT _cross(T ax, T ay, T bx, T by, T cx, T cy)
    {
        return (static_cast<DistT>(bx) - static_cast<DistT>(ax))
                   * (static_cast<DistT>(cy) - static_cast<DistT>(ay))
               - (static_cast<DistT>(by) - static_cast<DistT>(ay))
                     * (static_cast<DistT>(cx) - static_cast<DistT>(ax));
    }

    template <typename DistT, typename T>
    static int _orient2d_sign(T ax, T ay, T bx, T by, T cx, T cy)
    {
        DistT abx = static_cast<DistT>(bx) - static_cast<DistT>(ax);
        DistT aby = static_cast<DistT>(by) - static_cast<DistT>(ay);
        DistT acx = static_cast<DistT>(cx) - static_cast<DistT>(ax);
        DistT acy = static_cast<DistT>(cy) - static_cast<DistT>(ay);
        DistT det = abx * acy - aby * acx;
        if(std::is_integral<T>::value)
        {
            if(det > DistT{0})
                return 1;
            if(det < DistT{0})
                return -1;
            return 0;
        }

        DistT scale = std::fabs(abx * acy) + std::fabs(aby * acx);
        DistT tol = scale * (std::numeric_limits<DistT>::epsilon() * DistT{4});

        if(det > tol)
            return 1;
        if(det < -tol)
            return -1;
        return 0;
    }

    template <typename DistT, typename T>
    static bool _on_segment(T ax, T ay, T bx, T by, T px, T py)
    {
        if(std::is_integral<T>::value)
        {
            return px >= std::min(ax, bx) && px <= std::max(ax, bx)
                   && py >= std::min(ay, by) && py <= std::max(ay, by);
        }

        DistT dax = static_cast<DistT>(ax);
        DistT day = static_cast<DistT>(ay);
        DistT dbx = static_cast<DistT>(bx);
        DistT dby = static_cast<DistT>(by);
        DistT dpx = static_cast<DistT>(px);
        DistT dpy = static_cast<DistT>(py);

        DistT eps_x =
            std::max({std::fabs(dax), std::fabs(dbx), std::fabs(dpx), DistT{1}})
            * (std::numeric_limits<DistT>::epsilon() * DistT{4});
        DistT eps_y =
            std::max({std::fabs(day), std::fabs(dby), std::fabs(dpy), DistT{1}})
            * (std::numeric_limits<DistT>::epsilon() * DistT{4});

        return dpx >= std::min(dax, dbx) - eps_x
               && dpx <= std::max(dax, dbx) + eps_x
               && dpy >= std::min(day, dby) - eps_y
               && dpy <= std::max(day, dby) + eps_y;
    }

    template <typename DistT, typename T>
    static bool
    _segments_intersect(T ax, T ay, T bx, T by, T cx, T cy, T dx, T dy)
    {
        int o1 = _orient2d_sign<DistT>(ax, ay, bx, by, cx, cy);
        int o2 = _orient2d_sign<DistT>(ax, ay, bx, by, dx, dy);
        int o3 = _orient2d_sign<DistT>(cx, cy, dx, dy, ax, ay);
        int o4 = _orient2d_sign<DistT>(cx, cy, dx, dy, bx, by);

        if((o1 * o2 < 0) && (o3 * o4 < 0))
            return true;

        if(o1 == 0 && _on_segment<DistT>(ax, ay, bx, by, cx, cy))
            return true;
        if(o2 == 0 && _on_segment<DistT>(ax, ay, bx, by, dx, dy))
            return true;
        if(o3 == 0 && _on_segment<DistT>(cx, cy, dx, dy, ax, ay))
            return true;
        if(o4 == 0 && _on_segment<DistT>(cx, cy, dx, dy, bx, by))
            return true;

        return false;
    }

    template <typename DistT, typename T>
    static DistT _point_to_segment_distance(T px, T py, T ax, T ay, T bx, T by)
    {
        DistT abx    = static_cast<DistT>(bx) - static_cast<DistT>(ax);
        DistT aby    = static_cast<DistT>(by) - static_cast<DistT>(ay);
        DistT apx    = static_cast<DistT>(px) - static_cast<DistT>(ax);
        DistT apy    = static_cast<DistT>(py) - static_cast<DistT>(ay);
        DistT len_sq = abx * abx + aby * aby;
        if(len_sq == DistT{0})
            return std::hypot(apx, apy);

        DistT t = (apx * abx + apy * aby) / len_sq;
        t       = std::max(DistT{0}, std::min(DistT{1}, t));

        DistT proj_x = static_cast<DistT>(ax) + t * abx;
        DistT proj_y = static_cast<DistT>(ay) + t * aby;
        return std::hypot(static_cast<DistT>(px) - proj_x,
                          static_cast<DistT>(py) - proj_y);
    }

  private:
    Point _p1;
    Point _p2;
};

template <typename Point>
auto distance(const line<Point> &line1, const line<Point> &line2)
{
    return line1.shortest_distance_to(line2);
}

template <typename Point>
void swap(line<Point> &lhs, line<Point> &rhs) noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

template <typename Point>
bool equal(const line<Point> &line1, const line<Point> &line2)
{
    return line1 == line2;
}

} // namespace hj

#endif // LINE_HPP