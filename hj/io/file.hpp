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

#ifndef FILE_HPP
#define FILE_HPP

#include <stdexcept>
#include <system_error>

#ifndef FSIZE
#define FSIZE unsigned long long
#endif

#ifndef BYTE
#define BYTE(n) ((FSIZE) (n))
#endif

#ifndef KB
#define KB(n) ((FSIZE) (n) * 0x400)
#endif

#ifndef MB
#define MB(n) ((FSIZE) (n) * 0x100000)
#endif

#ifndef GB
#define GB(n) ((FSIZE) (n) * 0x40000000)
#endif

#ifndef TB
#define TB(n) ((FSIZE) (n) * 0x10000000000)
#endif

namespace hj::file
{

enum class error_code
{
    ok = 0,
    file_not_found,
    permission_denied
};

class file_err_category final : public std::error_category
{
  public:
    const char *name() const noexcept override { return "file_err_category"; }

    std::string message(int ev) const override
    {
        switch(static_cast<error_code>(ev))
        {
            case error_code::ok:
                return "No error";
            case error_code::file_not_found:
                return "File not found";
            case error_code::permission_denied:
                return "Permission denied";
            default:
                return "Unknown error";
        }
    }
};

inline const std::error_category &file_err_category_instance()
{
    static file_err_category instance;
    return instance;
}

inline std::error_code make_error_code(error_code e) noexcept
{
    return std::error_code(static_cast<int>(e),
                           hj::file::file_err_category_instance());
}

} // namespace hj::file

template <>
struct std::is_error_code_enum<hj::file::error_code> : std::true_type
{
};

namespace hj::file
{
// TODO

} // namespace hj::file

#endif