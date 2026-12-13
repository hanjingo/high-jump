/*
 * This file is part of high-jump(hj).
 *
 * Copyright 2025 hanjingo <hehehunanchina@live.com>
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

#ifndef NUMERIC_HPP
#define NUMERIC_HPP

#include <cmath>
#include <cstdint>
#include <limits>
#include <cassert>
#include <cstring>

namespace hj
{

namespace detail
{
static inline uint32_t f2i(const float f) noexcept
{
    uint32_t i;
    std::memcpy(&i, &f, sizeof(f));
    return i;
}

static inline uint64_t d2i(const double d) noexcept
{
    uint64_t i;
    std::memcpy(&i, &d, sizeof(d));
    return i;
}
}

template <typename T>
bool isinf(T value)
{
    return std::isinf(value);
}

template <typename T>
bool isnan(T value)
{
    return std::isnan(value);
}

template <typename T>
bool isfinite(T value)
{
    return std::isfinite(value);
}

template <typename T>
constexpr T signaling_nan() noexcept
{
    return std::numeric_limits<T>::signaling_NaN();
}

template <typename T>
constexpr T quiet_nan() noexcept
{
    return std::numeric_limits<T>::quiet_NaN();
}

template <typename T>
constexpr T infinity() noexcept
{
    return std::numeric_limits<T>::infinity();
}

template <typename T>
bool almost_equal(T a, T b, T epsilon)
{
    return std::abs(a - b) <= epsilon;
}

template <typename T>
bool greater_than(T a, T b, T epsilon)
{
    return a > (b + epsilon);
}

template <typename T>
bool less_than(T a, T b, T epsilon)
{
    return a < (b - epsilon);
}

template <typename T>
bool less_than_or_equal(T a, T b, T epsilon)
{
    return less_than(a, b, epsilon) || almost_equal(a, b, epsilon);
}

template <typename T>
bool greater_than_or_equal(T a, T b, T epsilon)
{
    return greater_than(a, b, epsilon) || almost_equal(a, b, epsilon);
}

// IEE754 format distance for float and double
static inline uint32_t distance(float a, float b) noexcept
{
    static const uint32_t small_positive_float_as_bits = 0x00000001;
    assert(sizeof(uint32_t) == sizeof(float) && isfinite(a) && isfinite(b)
           && std::numeric_limits<float>::is_iec559
           && std::numeric_limits<float>::digits == 24);
    if(a == b)
        return 0;

    if((a < 0) != (b < 0))
    {
        if(a < 0)
            a = -a;
        else
            b = -b;

        return distance(0.0F, a) + distance(0.0F, b);
    }

    if(a < 0)
    {
        a = -a;
        b = -b;
    }

    if(!a)
        return detail::f2i(b) - small_positive_float_as_bits + 1;
    if(!b)
        return detail::f2i(a) - small_positive_float_as_bits + 1;

    return a > b ? detail::f2i(a) - detail::f2i(b)
                 : detail::f2i(b) - detail::f2i(a);
}

// IEE754 format distance for float and double
static inline uint64_t distance(double a, double b) noexcept
{
    static const uint64_t small_positive_double_as_bits = 0x1;
    assert(sizeof(uint64_t) == sizeof(double) && isfinite(a) && isfinite(b)
           && std::numeric_limits<double>::is_iec559
           && std::numeric_limits<double>::digits == 53);
    if(a == b)
        return 0;

    if((a < 0) != (b < 0))
    {
        if(a < 0)
            a = -a;
        else
            b = -b;

        return distance(0.0, a) + distance(0.0, b);
    }

    if(a < 0)
    {
        a = -a;
        b = -b;
    }

    if(!a)
        return detail::d2i(b) - small_positive_double_as_bits + 1;
    if(!b)
        return detail::d2i(a) - small_positive_double_as_bits + 1;

    return a > b ? detail::d2i(a) - detail::d2i(b)
                 : detail::d2i(b) - detail::d2i(a);
}

} // namespace hj

#endif // NUMERIC_HPP