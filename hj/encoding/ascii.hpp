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


#ifndef ASCII_HPP
#define ASCII_HPP

namespace hj::ascii
{

enum class property : int
{
    CONTROL   = 0x1,
    SPACE     = 0x1 << 1,
    PUNCT     = 0x1 << 2,
    DIGIT     = 0x1 << 3,
    HEXDIGIT  = 0x1 << 4,
    ALPHA     = 0x1 << 5,
    LOWER     = 0x1 << 6,
    UPPER     = 0x1 << 7,
    GRAPH     = 0x1 << 8,
    PRINTABLE = 0x1 << 9
};

inline constexpr property operator|(property lhs, property rhs) noexcept
{
    return static_cast<property>(static_cast<int>(lhs) | static_cast<int>(rhs));
}

inline constexpr property operator&(property lhs, property rhs) noexcept
{
    return static_cast<property>(static_cast<int>(lhs) & static_cast<int>(rhs));
}

inline constexpr property operator~(property lhs) noexcept
{
    return static_cast<property>(~static_cast<int>(lhs));
}

inline constexpr property properties(int ch) noexcept
{
    property result = static_cast<property>(0);
    if((ch >= 0 && ch <= 0x1F) || ch == 0x7F)
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::CONTROL));
    if(ch == 0x20 || (ch >= 0x09 && ch <= 0x0D))
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::SPACE));
    if(ch >= 0x30 && ch <= 0x39)
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::DIGIT));
    if((ch >= 0x30 && ch <= 0x39) || (ch >= 0x41 && ch <= 0x46)
       || (ch >= 0x61 && ch <= 0x66))
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::HEXDIGIT));
    if((ch >= 0x41 && ch <= 0x5A) || (ch >= 0x61 && ch <= 0x7A))
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::ALPHA));
    if(ch >= 0x61 && ch <= 0x7A)
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::LOWER));
    if(ch >= 0x41 && ch <= 0x5A)
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::UPPER));
    if(ch >= 0x21 && ch <= 0x7E)
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::GRAPH));
    if(ch >= 0x20 && ch <= 0x7E)
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::PRINTABLE));
    if((ch >= 0x21 && ch <= 0x2F) || (ch >= 0x3A && ch <= 0x40)
       || (ch >= 0x5B && ch <= 0x60) || (ch >= 0x7B && ch <= 0x7E))
        result = static_cast<property>(static_cast<int>(result)
                                       | static_cast<int>(property::PUNCT));
    return result;
}

inline constexpr bool has_property(int ch, property prop) noexcept
{
    return (static_cast<int>(properties(ch)) & static_cast<int>(prop)) != 0;
}

inline constexpr bool is_ascii(int ch) noexcept
{
    return ch >= 0 && ch <= 0x7F;
}

inline constexpr bool is_control(int ch) noexcept
{
    return has_property(ch, property::CONTROL);
}

inline constexpr bool is_space(int ch) noexcept
{
    return has_property(ch, property::SPACE);
}

inline constexpr bool is_digit(int ch) noexcept
{
    return has_property(ch, property::DIGIT);
}

inline constexpr bool is_hexdigit(int ch) noexcept
{
    return has_property(ch, property::HEXDIGIT);
}

inline constexpr bool is_alpha(int ch) noexcept
{
    return has_property(ch, property::ALPHA);
}

inline constexpr bool is_lower(int ch) noexcept
{
    return has_property(ch, property::LOWER);
}

inline constexpr bool is_upper(int ch) noexcept
{
    return has_property(ch, property::UPPER);
}

inline constexpr bool is_graph(int ch) noexcept
{
    return has_property(ch, property::GRAPH);
}

inline constexpr bool is_printable(int ch) noexcept
{
    return has_property(ch, property::PRINTABLE);
}

inline constexpr bool is_punct(int ch) noexcept
{
    return has_property(ch, property::PUNCT);
}

inline constexpr int to_upper(int ch) noexcept
{
    if(is_lower(ch))
        return ch - (0x61 - 0x41);

    return ch;
}

inline constexpr int to_lower(int ch) noexcept
{
    if(is_upper(ch))
        return ch + (0x61 - 0x41);

    return ch;
}

} // namespace hj::ascii

#endif