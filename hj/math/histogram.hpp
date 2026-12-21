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

#ifndef HISTOGRAM_HPP
#define HISTOGRAM_HPP

#include <vector>
#include <algorithm>

namespace hj
{

template <typename T>
class histogram
{
  public:
    using value_type      = T;
    using size_type       = std::size_t;
    using reference       = T &;
    using const_reference = const T &;
    using iterator        = typename std::vector<T>::iterator;
    using const_iterator  = typename std::vector<T>::const_iterator;

    histogram() = default;
    explicit histogram(size_type bins)
        : _bins(bins)
    {
    }

    size_type        size() const noexcept { return _bins.size(); }
    inline size_type capacity() const noexcept { return _bins.capacity(); }
    inline bool      empty() const noexcept { return _bins.empty(); }

    inline reference       at(size_type bin) { return _bins.at(bin); }
    inline const_reference at(size_type bin) const { return _bins.at(bin); }

    T       &operator[](size_type bin) noexcept { return _bins[bin]; }
    const T &operator[](size_type bin) const noexcept { return _bins[bin]; }

    iterator begin() noexcept { return _bins.begin(); }
    iterator end() noexcept { return _bins.end(); }

    const_iterator begin() const noexcept { return _bins.begin(); }
    const_iterator end() const noexcept { return _bins.end(); }
    const_iterator cbegin() const noexcept { return _bins.cbegin(); }
    const_iterator cend() const noexcept { return _bins.cend(); }

    T *max_bin() noexcept
    {
        if(_bins.empty())
            return nullptr;

        return &*std::max_element(_bins.begin(), _bins.end());
    }

    const T *max_bin() const noexcept
    {
        if(_bins.empty())
            return nullptr;

        return &*std::max_element(_bins.begin(), _bins.end());
    }

    T accumulate() const
    {
        T total{};
        for(const auto &bin : _bins)
            total += bin;

        return total;
    }

    void reserve(size_type capacity) { _bins.reserve(capacity); }
    void push_back(const T &value) { _bins.push_back(value); }
    bool add(size_type bin, const T &value)
    {
        if(bin >= _bins.size())
            return false;

        _bins[bin] += value;
        return true;
    }

    void        swap(histogram &other) noexcept { _bins.swap(other._bins); }
    friend void swap(histogram &lhs, histogram &rhs) noexcept { lhs.swap(rhs); }
    void        resize(size_type bins) { _bins.resize(bins); }
    void        clear() noexcept { _bins.clear(); }

  private:
    std::vector<T> _bins;
};

template <typename T>
void peaks(std::vector<std::size_t> &out, const histogram<T> &hist)
{
    out.clear();
    if(hist.empty())
        return;

    const auto max_it    = std::max_element(hist.begin(), hist.end());
    const T   &max_value = *max_it;
    for(auto it = hist.begin(); it != hist.end(); ++it)
    {
        if(*it == max_value)
            out.push_back(
                static_cast<std::size_t>(std::distance(hist.begin(), it)));
    }
}

} // namespace hj

#endif // HISTOGRAM_HPP