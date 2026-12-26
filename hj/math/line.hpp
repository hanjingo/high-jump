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

namespace hj
{

template <typename Point>
class line
{
  public:
    inline line(const line &other)
        : p1(other.p1)
        , p2(other.p2)
    {
    }
    line(const Point &point1, const Point &point2)
        : p1(point1)
        , p2(point2)
    {
    }

    inline const Point &p1() const { return p1; }
    inline const Point &p2() const { return p2; }
    inline auto         x1() const { return p1.x(); }
    inline auto         y1() const { return p1.y(); }
    inline auto         x2() const { return p2.x(); }
    inline auto         y2() const { return p2.y(); }
    inline auto         dx() const { return x2() - x1(); }
    inline auto         dy() const { return y2() - y1(); }

    inline void set_p1(const Point &point) { p1 = point; }
    inline void set_p2(const Point &point) { p2 = point; }
    inline void swap(line<Point> &other)
    {
        std::swap(p1, other.p1);
        std::swap(p2, other.p2);
    }

    inline line &operator=(const line &other)
    {
        if(this != &other)
        {
            p1 = other.p1;
            p2 = other.p2;
        }
        return *this;
    }
    inline bool operator==(const line &other) const
    {
        return p1 == other.p1 && p2 == other.p2;
    }
    inline bool operator!=(const line &other) const
    {
        return !(*this == other);
    }

    auto length() const { return std::sqrt(dx() * dx() + dy() * dy()); }
    auto distance(const line &other) const
    {
        double dx = other.x1() - x1();
        double dy = other.y1() - y1();
        return std::sqrt(dx * dx + dy * dy);
    }
    auto angle(const line &other) const
    {
        double dx1 = dx();
        double dy1 = dy();
        double dx2 = other.dx();
        double dy2 = other.dy();
        double dot = dx1 * dx2 + dy1 * dy2;
        double det = dx1 * dy2 - dy1 * dx2;
        return std::atan2(det, dot);
    }

  private:
    Point p1;
    Point p2;
};

template <typename Point>
auto distance(const line<Point> &line1, const line<Point> &line2)
{
    return line1.distance(line2);
}

template <typename Point>
bool equal(const line<Point> &line1, const line<Point> &line2)
{
    return line1 == line2;
}

} // namespace hj

#endif // LINE_HPP