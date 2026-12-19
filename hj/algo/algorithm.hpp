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


#ifndef ALGORITHM_HPP
#define ALGORITHM_HPP

#include <algorithm>
#include <cstddef>
#include <functional>

namespace hj
{

inline constexpr auto noop() noexcept
{
    return []() noexcept {};
}

template <typename T, std::size_t N>
inline constexpr void set(T (&arr)[N], const T &value)
{
    for(std::size_t i = 0; i < N; ++i)
        arr[i] = value;
}

template <typename T, std::size_t N>
inline void copy(T (&dst)[N], const T (&src)[N])
{
    std::copy_n(src, N, dst);
}

template <typename T, std::size_t N>
inline bool copy_n(T (&dst)[N], const T *src)
{
    if(!src)
        return false;

    std::copy_n(src, N, dst);
    return true;
}

template <typename T, std::size_t N, typename Pred>
inline bool compare(const T (&arr1)[N], const T (&arr2)[N], Pred pred)
{
    for(std::size_t i = 0; i < N; ++i)
    {
        if(!pred(arr1[i], arr2[i]))
            return false;
    }
    return true;
}

template <typename T, std::size_t N>
inline bool equal(const T (&arr1)[N], const T (&arr2)[N])
{
    return compare(arr1, arr2, std::equal_to<T>{});
}

template <typename Container, typename Pred>
std::size_t erase_if(Container &ct, Pred pred)
{
    std::size_t count = 0;
    for(auto it = ct.begin(); it != ct.end();)
    {
        if(pred(*it))
        {
            it = ct.erase(it);
            ++count;
        } else
            ++it;
    }
    return count;
}

} // namespace hj

#endif // ALGORITHM_HPP