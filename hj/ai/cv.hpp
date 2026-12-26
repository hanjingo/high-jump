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

#ifndef CV_HPP
#define CV_HPP

#include <cmath>
#include <cstdint>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <opencv2/core.hpp>

namespace hj::cv
{

using mat_t          = ::cv::Mat;
using point2d_t      = ::cv::Point2d;
using point3d_t      = ::cv::Point3d;
using rotated_rect_t = ::cv::RotatedRect;

template <typename... Args>
inline mat_t create_mat(Args &&...args)
{
    return mat_t(std::forward<Args>(args)...);
}

/**
 * @brief Compute the arithmetic mean of a non-empty sequence of 3D points.
 *
 * Uses Kahan compensated summation to reduce floating-point rounding error.
 *
 * @param points Input points. Must be non-empty, and all coordinates must be
 *               finite (no NaN or Inf).
 * @return Arithmetic mean of @p points.
 * @throws std::invalid_argument If @p points is empty or contains non-finite
 *                               coordinates (NaN/Inf).
 * @throws std::overflow_error   If intermediate summation or the final result
 *                               overflows to a non-finite value.
 */
inline point3d_t mean(const std::vector<point3d_t> &points)
{
    if(points.empty())
        throw std::invalid_argument("hj::cv::mean: points must not be empty");

    point3d_t sum(0.0, 0.0, 0.0);
    point3d_t comp(0.0, 0.0, 0.0); // Kahan compensation term

    auto kahan_add = [](double &s, double &c, double val) {
        const double y      = val - c;
        const double t      = s + y;
        const double next_c = (t - s) - y;

        if(!std::isfinite(y) || !std::isfinite(t) || !std::isfinite(next_c))
            throw std::overflow_error("hj::cv::mean: intermediate overflow");

        c = next_c;
        s = t;
    };

    for(const auto &p : points)
    {
        if(!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
            throw std::invalid_argument(
                "hj::cv::mean: point coordinates must be finite");

        kahan_add(sum.x, comp.x, p.x);
        kahan_add(sum.y, comp.y, p.y);
        kahan_add(sum.z, comp.z, p.z);
    }

    if(!std::isfinite(sum.x) || !std::isfinite(sum.y) || !std::isfinite(sum.z))
        throw std::overflow_error("hj::cv::mean: summation overflow");

    const auto count = static_cast<double>(points.size());
    point3d_t  result(sum.x / count, sum.y / count, sum.z / count);

    if(!std::isfinite(result.x) || !std::isfinite(result.y)
       || !std::isfinite(result.z))
        throw std::overflow_error("hj::cv::mean: result overflow");

    return result;
}

inline std::string to_string(const rotated_rect_t &rect, int precision = 6)
{
    if(precision < 0 || precision > 15)
        throw std::invalid_argument("invalid precision");

    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(precision);

    oss << "((" << rect.center.x << ", " << rect.center.y << "), size("
        << rect.size.width << ", " << rect.size.height << "), angle("
        << rect.angle << "))";

    return oss.str();
}
} // namespace hj::cv

#endif // CV_HPP
