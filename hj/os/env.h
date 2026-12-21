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

#ifndef ENV_H
#define ENV_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef HJ_ENV_API
#if defined(HJ_ENV_STATIC)
#define HJ_ENV_API static inline
#else
#define HJ_ENV_API extern
#endif
#endif

/* -------------------------------------------------------------------------
 * TLS (Thread Local Storage) 
 * ------------------------------------------------------------------------- */
#ifndef HJ_TLS
#if defined(__cplusplus) && __cplusplus >= 201103L
#define HJ_TLS thread_local
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L                 \
    && !defined(__STDC_NO_THREADS__)
#define HJ_TLS _Thread_local
#elif defined(_MSC_VER)
#define HJ_TLS __declspec(thread)
#elif defined(__GNUC__) || defined(__clang__)
#define HJ_TLS __thread
#else
#define HJ_TLS
#endif
#endif

/* -------------------------------------------------------------------------
 * Compile time macros and handling
 * ------------------------------------------------------------------------- */
#define HJ_COMPILE_YEAR                                                        \
    ((__DATE__[7] - '0') * 1000 + (__DATE__[8] - '0') * 100                    \
     + (__DATE__[9] - '0') * 10 + (__DATE__[10] - '0'))

#define HJ_COMPILE_MONTH                                                       \
    (__DATE__[0] == 'J' && __DATE__[1] == 'a'   ? 1                            \
     : __DATE__[0] == 'F'                       ? 2                            \
     : __DATE__[0] == 'M' && __DATE__[2] == 'r' ? 3                            \
     : __DATE__[0] == 'A' && __DATE__[1] == 'p' ? 4                            \
     : __DATE__[0] == 'M' && __DATE__[2] == 'y' ? 5                            \
     : __DATE__[0] == 'J' && __DATE__[2] == 'n' ? 6                            \
     : __DATE__[0] == 'J' && __DATE__[2] == 'l' ? 7                            \
     : __DATE__[0] == 'A' && __DATE__[1] == 'u' ? 8                            \
     : __DATE__[0] == 'S'                       ? 9                            \
     : __DATE__[0] == 'O'                       ? 10                           \
     : __DATE__[0] == 'N'                       ? 11                           \
                                                : 12)

#define HJ_COMPILE_DAY                                                         \
    ((__DATE__[4] == ' ' ? 0 : __DATE__[4] - '0') * 10 + (__DATE__[5] - '0'))

#define HJ_COMPILE_HOUR ((__TIME__[0] - '0') * 10 + (__TIME__[1] - '0'))
#define HJ_COMPILE_MINUTE ((__TIME__[3] - '0') * 10 + (__TIME__[4] - '0'))
#define HJ_COMPILE_SECOND ((__TIME__[6] - '0') * 10 + (__TIME__[7] - '0'))

#define HJ_COMPILE_TIME_FMT_ISO8601 "%04d-%02d-%02d %02d:%02d:%02d"
#ifndef HJ_COMPILE_TIME_FMT
#define HJ_COMPILE_TIME_FMT HJ_COMPILE_TIME_FMT_ISO8601
#endif
#ifndef HJ_COMPILE_TIME_LEN
#define HJ_COMPILE_TIME_LEN 20
#endif

static inline const char *_HJ_COMPILE_TIME(void)
{
    static char _date_time_buf[HJ_COMPILE_TIME_LEN] = {0};
    if(_date_time_buf[0] == '\0')
    {
        snprintf(_date_time_buf,
                 HJ_COMPILE_TIME_LEN,
                 HJ_COMPILE_TIME_FMT,
                 HJ_COMPILE_YEAR,
                 HJ_COMPILE_MONTH,
                 HJ_COMPILE_DAY,
                 HJ_COMPILE_HOUR,
                 HJ_COMPILE_MINUTE,
                 HJ_COMPILE_SECOND);
    }
    return _date_time_buf;
}
#define HJ_COMPILE_TIME _HJ_COMPILE_TIME()

/* -------------------------------------------------------------------------
 * Operating system and architecture definitions
 * ------------------------------------------------------------------------- */
#if defined(_WIN32_WCE)
#define HJ_OS "windows_ce"
#elif defined(__CYGWIN__)
#define HJ_OS "cygwin"
#elif defined(__ANDROID__)
#define HJ_OS "android"
#elif defined(_WIN32)
#define HJ_OS "windows"
#elif defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#define HJ_OS "ios"
#else
#define HJ_OS "macos"
#endif
#elif defined(__linux__)
#define HJ_OS "linux"
#elif defined(__FreeBSD__)
#define HJ_OS "freebsd"
#elif defined(_AIX) || defined(__TOS_AIX__)
#define HJ_OS "aix"
#elif defined(hpux) || defined(_hpux)
#define HJ_OS "hpux"
#elif defined(__digital__) || defined(__osf__)
#define HJ_OS "tru64"
#elif defined(__NetBSD__)
#define HJ_OS "netbsd"
#elif defined(__OpenBSD__)
#define HJ_OS "openbsd"
#elif defined(sgi) || defined(__sgi)
#define HJ_OS "irix"
#elif defined(sun) || defined(__sun)
#define HJ_OS "solaris"
#elif defined(__QNX__)
#define HJ_OS "qnx"
#elif defined(__VMS)
#define HJ_OS "vms"
#else
#define HJ_OS "unknown"
#endif

#if defined(i386) || defined(__i386) || defined(__i386__) || defined(_M_IX86)
#define HJ_ARCH "x86"
#elif defined(_M_X64) || defined(__x86_64__)
#define HJ_ARCH "x64"
#elif defined(_M_ARM64) || defined(__aarch64__)
#define HJ_ARCH "arm64"
#elif defined(__arm__) || defined(__arm) || defined(ARM) || defined(_ARM_)     \
    || defined(__ARM__) || defined(_M_ARM)
#define HJ_ARCH "arm"
#elif defined(__loongarch__)
#define HJ_ARCH "loong64"
#elif defined(__mips__) || defined(__mips) || defined(__MIPS__)                \
    || defined(_M_MRX000)
#define HJ_ARCH "mips"
#elif defined(__PPC) || defined(__POWERPC__) || defined(__powerpc)             \
    || defined(__PPC__) || defined(__powerpc__) || defined(__ppc__)            \
    || defined(__ppc) || defined(_ARCH_PPC) || defined(_M_PPC)
#define HJ_ARCH "ppc"
#else
#define HJ_ARCH "unknown"
#endif

/* -------------------------------------------------------------------------
 * Qt environment support
 * ------------------------------------------------------------------------- */
#if defined(QT_VERSION) && defined(QT_CORE_LIB)
#define HJ_QT_ENVIRONMENT 1
#define HJ_QT_VERSION QT_VERSION
#define HJ_QT_VERSION_MAJOR QT_VERSION_MAJOR
#define HJ_QT_VERSION_MINOR QT_VERSION_MINOR
#define HJ_QT_VERSION_PATCH QT_VERSION_PATCH
#define HJ_QT_VERSION_CHECK(major, minor, patch)                               \
    QT_VERSION_CHECK(major, minor, patch)
#else
#define HJ_QT_ENVIRONMENT 0
#endif

// ------------------------ ENV API Declarations ------------------------
typedef enum
{
    HJ_CONF_AIO_MAX,
    HJ_CONF_ARG_MAX,
    HJ_CONF_CLK_TCK,
    HJ_CONF_PERF_COUNTER_FREQUENCY,

    HJ_CONF_SYSTEM_CPU_COUNT,
    HJ_CONF_PROCESS_CPU_COUNT,

    HJ_CONF_FILE_SIZE_MAX,
    HJ_CONF_NAME_MAX,
    HJ_CONF_PRIMARY_GROUP_ID,
    HJ_CONF_PROCESS_DATA_LIMIT,
    HJ_CONF_HOST_NAME_MAX,
    HJ_CONF_LOGIN_NAME_MAX,
    HJ_CONF_MEMORY_PAGE_SIZE,
    HJ_CONF_MSG_QUEUE_SIZE_MAX,
    HJ_CONF_MSG_MAX,
    HJ_CONF_NGROUPS_MAX,
    HJ_CONF_OPEN_FILES_MAX,
    HJ_CONF_STDIO_STREAMS_MAX,
    HJ_CONF_PATH_MAX,
    HJ_CONF_PIPE_BUF,
    HJ_CONF_SEM_NSEMS_MAX,
    HJ_CONF_SEM_VALUE_MAX,
    HJ_CONF_PROCESS_STACK_LIMIT,
    HJ_CONF_THREAD_STACK_SIZE,
    HJ_CONF_SYMLOOP_MAX,
    HJ_CONF_TTY_NAME_MAX,
    HJ_CONF_USER_ID,

    HJ_CONF_SYSTEM_PHYSICAL_MEMORY,
    HJ_CONF_SYSTEM_VIRTUAL_MEMORY,
    HJ_CONF_PROCESS_VIRTUAL_ADDR_SPACE,
    HJ_CONF_PROCESS_VIRTUAL_MEM_LIMIT,

    HJ_CONF_MAX_COUNT
} hj_conf_t;

typedef enum
{
    HJ_ENV_STATUS_OK,
    HJ_ENV_STATUS_UNLIMITED,
    HJ_ENV_STATUS_INDETERMINATE,
    HJ_ENV_STATUS_UNSUPPORTED,
    HJ_ENV_STATUS_ERROR
} hj_env_status_t;

typedef struct
{
    hj_env_status_t status;
    int64_t         value;
} hj_env_result_t;

typedef struct
{
    hj_env_status_t status;
    hj_env_status_t soft_status;
    hj_env_status_t hard_status;
    int64_t         soft_limit;
    int64_t         hard_limit;
} hj_env_rlimit_t;

typedef enum
{
    HJ_PATHCONF_NAME_MAX,
    HJ_PATHCONF_PATH_MAX,
    HJ_PATHCONF_PIPE_BUF,
    HJ_PATHCONF_SYMLOOP_MAX,

    HJ_PATHCONF_MAX_COUNT
} hj_pathconf_t;

HJ_ENV_API void            hj_env_init(void);
HJ_ENV_API hj_env_result_t hj_env_query(hj_conf_t conf);
HJ_ENV_API hj_env_result_t hj_pathconf_query(const char   *path,
                                             hj_pathconf_t conf);
HJ_ENV_API hj_env_rlimit_t hj_env_rlimit_query(hj_conf_t conf);

// deprecated: use hj_env_query instead for detailed status information
HJ_ENV_API int64_t hj_env_get(hj_conf_t conf);

/* -------------------------------------------------------------------------
 * macros for convenient access to environment variables
 * ------------------------------------------------------------------------- */
#define HJ_ENV_AIO_MAX hj_env_get(HJ_CONF_AIO_MAX)
#define HJ_ENV_ARG_LEN_MAX hj_env_get(HJ_CONF_ARG_MAX)
#define HJ_ENV_CLOCK_TICKS_PER_SEC hj_env_get(HJ_CONF_CLK_TCK)
#define HJ_ENV_PERF_COUNTER_FREQUENCY hj_env_get(HJ_CONF_PERF_COUNTER_FREQUENCY)

#define HJ_ENV_SYSTEM_CPU_COUNT hj_env_get(HJ_CONF_SYSTEM_CPU_COUNT)
#define HJ_ENV_PROCESS_CPU_COUNT hj_env_get(HJ_CONF_PROCESS_CPU_COUNT)
#define HJ_ENV_CPU_COUNT HJ_ENV_SYSTEM_CPU_COUNT

#define HJ_ENV_FILE_SIZE_MAX hj_env_get(HJ_CONF_FILE_SIZE_MAX)
#define HJ_ENV_FILENAME_LEN_MAX hj_env_get(HJ_CONF_NAME_MAX)

#define HJ_ENV_PRIMARY_GROUP_ID hj_env_get(HJ_CONF_PRIMARY_GROUP_ID)
#define HJ_ENV_PROCESS_DATA_LIMIT hj_env_get(HJ_CONF_PROCESS_DATA_LIMIT)
#define HJ_ENV_HOSTNAME_LEN_MAX hj_env_get(HJ_CONF_HOST_NAME_MAX)
#define HJ_ENV_LOGIN_NAME_MAX hj_env_get(HJ_CONF_LOGIN_NAME_MAX)

#define HJ_ENV_MEMORY_PAGE_SIZE hj_env_get(HJ_CONF_MEMORY_PAGE_SIZE)

#define HJ_ENV_MSG_QUEUE_SIZE_MAX hj_env_get(HJ_CONF_MSG_QUEUE_SIZE_MAX)
#define HJ_ENV_MSG_MAX hj_env_get(HJ_CONF_MSG_MAX)

#define HJ_ENV_NGROUPS_MAX hj_env_get(HJ_CONF_NGROUPS_MAX)
#define HJ_ENV_OPEN_FILES_MAX hj_env_get(HJ_CONF_OPEN_FILES_MAX)
#define HJ_ENV_STDIO_STREAMS_MAX hj_env_get(HJ_CONF_STDIO_STREAMS_MAX)
#define HJ_ENV_PATH_LEN_MAX hj_env_get(HJ_CONF_PATH_MAX)
#define HJ_ENV_PIPE_BUF hj_env_get(HJ_CONF_PIPE_BUF)

#define HJ_ENV_SEM_NSEMS_MAX hj_env_get(HJ_CONF_SEM_NSEMS_MAX)
#define HJ_ENV_SEM_VALUE_MAX hj_env_get(HJ_CONF_SEM_VALUE_MAX)

#define HJ_ENV_PROCESS_STACK_LIMIT hj_env_get(HJ_CONF_PROCESS_STACK_LIMIT)
#define HJ_ENV_THREAD_STACK_SIZE hj_env_get(HJ_CONF_THREAD_STACK_SIZE)
#define HJ_ENV_SYMLINK_MAX hj_env_get(HJ_CONF_SYMLOOP_MAX)
#define HJ_ENV_TTY_NAME_MAX hj_env_get(HJ_CONF_TTY_NAME_MAX)
#define HJ_ENV_USER_ID hj_env_get(HJ_CONF_USER_ID)

#define HJ_ENV_SYSTEM_PHYSICAL_MEMORY hj_env_get(HJ_CONF_SYSTEM_PHYSICAL_MEMORY)
#define HJ_ENV_SYSTEM_VIRTUAL_MEMORY hj_env_get(HJ_CONF_SYSTEM_VIRTUAL_MEMORY)
#define HJ_ENV_PROCESS_VIRTUAL_ADDR_SPACE                                      \
    hj_env_get(HJ_CONF_PROCESS_VIRTUAL_ADDR_SPACE)
#define HJ_ENV_PROCESS_VIRTUAL_MEM_LIMIT                                       \
    hj_env_get(HJ_CONF_PROCESS_VIRTUAL_MEM_LIMIT)

// --------------------- Implementation -------------------------
#if (defined(HJ_ENV_IMPL) || defined(HJ_ENV_STATIC))                           \
    && !defined(HJ_ENV_IMPL_DONE)
#define HJ_ENV_IMPL_DONE

#if defined(__linux__)

/* sched_getaffinity / CPU_ZERO / CPU_COUNT */
#ifndef HJ_ENV_HAVE_SCHED_GETAFFINITY
#if defined(_GNU_SOURCE) && defined(CPU_ZERO) && defined(CPU_COUNT)
#define HJ_ENV_HAVE_SCHED_GETAFFINITY 1
#else
#define HJ_ENV_HAVE_SCHED_GETAFFINITY 0
#endif
#endif

/* pthread_getattr_np*/
#ifndef HJ_ENV_HAVE_PTHREAD_GETATTR_NP
#if defined(_GNU_SOURCE) && (defined(__GLIBC__) || defined(__MUSL__))
#define HJ_ENV_HAVE_PTHREAD_GETATTR_NP 1
#else
#define HJ_ENV_HAVE_PTHREAD_GETATTR_NP 0
#endif
#endif

#endif /* __linux__ */

#include <stdlib.h>
#include <string.h>
#include <limits.h>

#if defined(_WIN32) || defined(_WIN64)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#include <Lmcons.h>
#include <io.h>
#include <stdio.h>
#pragma comment(lib, "psapi.lib")

#elif defined(__linux__)
#include <unistd.h>
#include <sys/resource.h>
#include <semaphore.h>
#include <sched.h>

#elif defined(__APPLE__)
#include <unistd.h>
#include <sys/resource.h>
#include <sys/sysctl.h>

#else
#pragma message("Unknown OS, some env function will be disabled")

#endif

#if defined(_WIN32) || defined(_WIN64)
static INIT_ONCE g_hj_env_once = INIT_ONCE_STATIC_INIT;
#elif defined(__linux__) || defined(__APPLE__)
#include <pthread.h>
static pthread_once_t g_hj_env_once = PTHREAD_ONCE_INIT;
#else
static int g_hj_env_initialized = 0;
#endif

static hj_env_result_t g_hj_env_cache[HJ_CONF_MAX_COUNT];

static inline hj_env_result_t _hj_env_fetch_uncached(hj_conf_t conf);

static inline int _hj_env_is_thread_local(hj_conf_t conf)
{
    return conf == HJ_CONF_THREAD_STACK_SIZE;
}

static inline void _hj_env_populate_cache(void)
{
    for(int i = 0; i < HJ_CONF_MAX_COUNT; ++i)
    {
        if(!_hj_env_is_thread_local((hj_conf_t) i))
        {
            g_hj_env_cache[i] = _hj_env_fetch_uncached((hj_conf_t) i);
        }
    }
}

#if defined(_WIN32) || defined(_WIN64)
static inline BOOL
    CALLBACK _hj_env_init_win32(PINIT_ONCE once, PVOID param, PVOID *ctx)
{
    (void) once;
    (void) param;
    (void) ctx;
    _hj_env_populate_cache();
    return TRUE;
}
#endif

static inline hj_env_result_t _hj_env_ok(int64_t v)
{
    hj_env_result_t r = {HJ_ENV_STATUS_OK, v};
    return r;
}

static inline hj_env_result_t _hj_env_status(hj_env_status_t s)
{
    hj_env_result_t r = {s, 0};
    return r;
}

#if defined(__linux__) || defined(__APPLE__)
static inline hj_env_result_t _hj_env_from_sysconf(int name)
{
    errno  = 0;
    long v = sysconf(name);
    if(v == -1)
    {
        return (errno == 0) ? _hj_env_status(HJ_ENV_STATUS_INDETERMINATE)
                            : _hj_env_status(HJ_ENV_STATUS_ERROR);
    }
    return _hj_env_ok((int64_t) v);
}

static inline void
_hj_env_parse_rlim_val(rlim_t val, hj_env_status_t *status, int64_t *out)
{
    if(val == RLIM_INFINITY)
    {
        *status = HJ_ENV_STATUS_UNLIMITED;
        *out    = 0;
        return;
    }
    if((uint64_t) val > (uint64_t) INT64_MAX)
    {
        *status = HJ_ENV_STATUS_ERROR;
        *out    = 0;
        return;
    }
    *status = HJ_ENV_STATUS_OK;
    *out    = (int64_t) val;
}

static inline hj_env_result_t _hj_env_from_rlimit(int resource)
{
    struct rlimit rlim;
    if(getrlimit(resource, &rlim) != 0)
        return _hj_env_status(HJ_ENV_STATUS_ERROR);

    hj_env_status_t s   = HJ_ENV_STATUS_ERROR;
    int64_t         val = 0;
    _hj_env_parse_rlim_val(rlim.rlim_cur, &s, &val);
    return (s == HJ_ENV_STATUS_OK) ? _hj_env_ok(val) : _hj_env_status(s);
}

static inline hj_env_result_t _hj_env_from_pathconf(const char *path, int name)
{
    errno  = 0;
    long v = pathconf(path, name);
    if(v == -1)
    {
        return (errno == 0) ? _hj_env_status(HJ_ENV_STATUS_INDETERMINATE)
                            : _hj_env_status(HJ_ENV_STATUS_ERROR);
    }
    return _hj_env_ok((int64_t) v);
}
#endif

#if defined(__linux__)
static inline int _hj_env_linux_read_meminfo_kb(const char *key,
                                                uint64_t   *out_kb)
{
    FILE *f = fopen("/proc/meminfo", "r");
    if(!f)
        return 0;

    char   line[256];
    size_t key_len = strlen(key);
    int    found   = 0;

    while(fgets(line, sizeof(line), f))
    {
        if(strncmp(line, key, key_len) == 0 && line[key_len] == ':')
        {
            unsigned long long val = 0;
            if(sscanf(line + key_len + 1, "%llu", &val) == 1)
            {
                *out_kb = (uint64_t) val;
                found   = 1;
            }
            break;
        }
    }

    fclose(f);
    return found;
}
#endif

#if defined(__APPLE__)
static inline int _hj_env_macos_sysctl_u64(const char *name, uint64_t *out)
{
    uint64_t val = 0;
    size_t   len = sizeof(val);
    if(sysctlbyname(name, &val, &len, NULL, 0) != 0)
        return 0;
    *out = val;
    return 1;
}
#endif

static inline hj_env_result_t _hj_env_fetch_uncached(hj_conf_t conf)
{
    if(conf < 0 || conf >= HJ_CONF_MAX_COUNT)
        return _hj_env_status(HJ_ENV_STATUS_ERROR);

    switch(conf)
    {
        case HJ_CONF_AIO_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
#ifdef _SC_AIO_MAX
            return _hj_env_from_sysconf(_SC_AIO_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_ARG_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_ARG_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_CLK_TCK: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_CLK_TCK);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PERF_COUNTER_FREQUENCY: {
#if defined(_WIN32) || defined(_WIN64)
            LARGE_INTEGER freq;
            if(QueryPerformanceFrequency(&freq))
                return _hj_env_ok((int64_t) freq.QuadPart);
            return _hj_env_status(HJ_ENV_STATUS_ERROR);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_SYSTEM_CPU_COUNT: {
#if defined(_WIN32) || defined(_WIN64)
            DWORD count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
            if(count > 0)
                return _hj_env_ok((int64_t) count);
            SYSTEM_INFO sys_info;
            GetSystemInfo(&sys_info);
            return _hj_env_ok((int64_t) sys_info.dwNumberOfProcessors);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_NPROCESSORS_ONLN);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PROCESS_CPU_COUNT: {
#if defined(_WIN32) || defined(_WIN64)
            DWORD_PTR proc_mask = 0;
            DWORD_PTR sys_mask  = 0;
            if(!GetProcessAffinityMask(GetCurrentProcess(),
                                       &proc_mask,
                                       &sys_mask))
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            int64_t count = 0;
            while(proc_mask != 0)
            {
                count += (int64_t) (proc_mask & 1);
                proc_mask >>= 1;
            }
            return (count > 0) ? _hj_env_ok(count)
                               : _hj_env_status(HJ_ENV_STATUS_ERROR);
#elif defined(__linux__)
#if HJ_ENV_HAVE_SCHED_GETAFFINITY
            cpu_set_t set;
            CPU_ZERO(&set);
            if(sched_getaffinity(0, sizeof(set), &set) != 0)
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            int count = CPU_COUNT(&set);
            return (count > 0) ? _hj_env_ok((int64_t) count)
                               : _hj_env_status(HJ_ENV_STATUS_ERROR);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#elif defined(__APPLE__)
            /* macOS does not expose a strict process CPU affinity mask equivalent to Linux/Windows */
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_FILE_SIZE_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_rlimit(RLIMIT_FSIZE);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_NAME_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
#if defined(_SC_NAME_MAX)
            return _hj_env_from_sysconf(_SC_NAME_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PRIMARY_GROUP_ID: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_ok((int64_t) getgid());
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PROCESS_DATA_LIMIT: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_rlimit(RLIMIT_DATA);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_HOST_NAME_MAX: {
#if defined(_WIN32) || defined(_WIN64)
#ifdef MAX_COMPUTERNAME_LENGTH
            return _hj_env_ok((int64_t) (MAX_COMPUTERNAME_LENGTH + 1));
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_HOST_NAME_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_LOGIN_NAME_MAX: {
#if defined(_WIN32) || defined(_WIN64)
#ifdef UNLEN
            return _hj_env_ok((int64_t) (UNLEN + 1));
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_LOGIN_NAME_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_MEMORY_PAGE_SIZE: {
#if defined(_WIN32) || defined(_WIN64)
            SYSTEM_INFO sys_info;
            GetSystemInfo(&sys_info);
            return _hj_env_ok((int64_t) sys_info.dwPageSize);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_PAGESIZE);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_MSG_QUEUE_SIZE_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__)
            FILE *f = fopen("/proc/sys/fs/mqueue/msg_max", "r");
            int   max_msgs;
            if(!f)
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            if(fscanf(f, "%d", &max_msgs) == 1)
            {
                fclose(f);
                return _hj_env_ok((int64_t) max_msgs);
            }
            fclose(f);
            return _hj_env_status(HJ_ENV_STATUS_ERROR);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_MSG_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__)
            FILE *f = fopen("/proc/sys/fs/mqueue/msgsize_max", "r");
            int   max_size;
            if(!f)
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            if(fscanf(f, "%d", &max_size) == 1)
            {
                fclose(f);
                return _hj_env_ok((int64_t) max_size);
            }
            fclose(f);
            return _hj_env_status(HJ_ENV_STATUS_ERROR);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_NGROUPS_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_NGROUPS_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_OPEN_FILES_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_OPEN_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_STDIO_STREAMS_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_ok((int64_t) _getmaxstdio());
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PATH_MAX: {
#if defined(_WIN32) || defined(_WIN64)
#ifdef MAX_PATH
            return _hj_env_ok((int64_t) MAX_PATH);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#elif defined(__linux__) || defined(__APPLE__)
#if defined(_SC_PATH_MAX)
            return _hj_env_from_sysconf(_SC_PATH_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PIPE_BUF: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
#if defined(_SC_PIPE_BUF)
            return _hj_env_from_sysconf(_SC_PIPE_BUF);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_SEM_NSEMS_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__)
            {
                FILE *f = fopen("/proc/sys/kernel/sem", "r");
                int   semmsl, semmns, semopm, semmni;
                if(!f)
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                if(fscanf(f, "%d %d %d %d", &semmsl, &semmns, &semopm, &semmni)
                   == 4)
                {
                    fclose(f);
                    return _hj_env_ok((int64_t) semmsl);
                }
                fclose(f);
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            }
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_SEM_VALUE_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
#ifdef SEM_VALUE_MAX
            return _hj_env_ok((int64_t) SEM_VALUE_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PROCESS_STACK_LIMIT: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_rlimit(RLIMIT_STACK);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_THREAD_STACK_SIZE: {
#if defined(_WIN32) || defined(_WIN64)
            {
                MEMORY_BASIC_INFORMATION mbi;
                volatile int             stack_var = 0;
                if(VirtualQuery((LPCVOID) &stack_var, &mbi, sizeof(mbi)) != 0
                   && mbi.AllocationBase != NULL)
                {
                    MEMORY_BASIC_INFORMATION alloc_mbi;
                    PVOID                    base = mbi.AllocationBase;
                    SIZE_T                   total_stack_reserve = 0;
                    while(VirtualQuery(base, &alloc_mbi, sizeof(alloc_mbi))
                          != 0)
                    {
                        if(alloc_mbi.AllocationBase != mbi.AllocationBase)
                            break;
                        total_stack_reserve += alloc_mbi.RegionSize;
                        base = (BYTE *) base + alloc_mbi.RegionSize;
                    }
                    if(total_stack_reserve > 0)
                        return _hj_env_ok((int64_t) total_stack_reserve);
                }
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            }
#elif defined(__linux__)
            {
#if HJ_ENV_HAVE_PTHREAD_GETATTR_NP
                pthread_attr_t attr;
                void          *stack_addr = NULL;
                size_t         stack_size = 0;
                if(pthread_getattr_np(pthread_self(), &attr) != 0)
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                int rc = pthread_attr_getstack(&attr, &stack_addr, &stack_size);
                pthread_attr_destroy(&attr);
                if(rc != 0 || stack_size == 0)
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                return _hj_env_ok((int64_t) stack_size);
#else
                return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
            }
#elif defined(__APPLE__)
            {
                size_t stack_size = pthread_get_stacksize_np(pthread_self());
                if(stack_size == 0)
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                return _hj_env_ok((int64_t) stack_size);
            }
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_SYMLOOP_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_SYMLOOP_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_TTY_NAME_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_sysconf(_SC_TTY_NAME_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_USER_ID: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_ok((int64_t) getuid());
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_SYSTEM_PHYSICAL_MEMORY: {
#if defined(_WIN32) || defined(_WIN64)
            MEMORYSTATUSEX mem_status;
            mem_status.dwLength = sizeof(mem_status);
            if(!GlobalMemoryStatusEx(&mem_status))
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            if(mem_status.ullTotalPhys > (ULONGLONG) INT64_MAX)
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            return _hj_env_ok((int64_t) mem_status.ullTotalPhys);
#elif defined(__linux__)
            {
                uint64_t mem_total_kb = 0;
                if(!_hj_env_linux_read_meminfo_kb("MemTotal", &mem_total_kb))
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                if(mem_total_kb > ((uint64_t) INT64_MAX / 1024ULL))
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                return _hj_env_ok((int64_t) (mem_total_kb * 1024ULL));
            }
#elif defined(__APPLE__)
            {
                uint64_t mem_bytes = 0;
                if(!_hj_env_macos_sysctl_u64("hw.memsize", &mem_bytes))
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                if(mem_bytes > (uint64_t) INT64_MAX)
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                return _hj_env_ok((int64_t) mem_bytes);
            }
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_SYSTEM_VIRTUAL_MEMORY: {
#if defined(_WIN32) || defined(_WIN64)
            MEMORYSTATUSEX mem_status;
            mem_status.dwLength = sizeof(mem_status);
            if(!GlobalMemoryStatusEx(&mem_status))
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            if(mem_status.ullTotalPageFile > (ULONGLONG) INT64_MAX)
                return _hj_env_status(HJ_ENV_STATUS_ERROR);
            return _hj_env_ok((int64_t) mem_status.ullTotalPageFile);
#elif defined(__linux__)
            {
                uint64_t mem_total_kb  = 0;
                uint64_t swap_total_kb = 0;
                if(!_hj_env_linux_read_meminfo_kb("MemTotal", &mem_total_kb))
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                (void) _hj_env_linux_read_meminfo_kb("SwapTotal",
                                                     &swap_total_kb);
                if(swap_total_kb > UINT64_MAX - mem_total_kb)
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                uint64_t total_kb = mem_total_kb + swap_total_kb;
                if(total_kb > ((uint64_t) INT64_MAX / 1024ULL))
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                return _hj_env_ok((int64_t) (total_kb * 1024ULL));
            }
#elif defined(__APPLE__)
            {
                uint64_t mem_bytes = 0;
                if(!_hj_env_macos_sysctl_u64("hw.memsize", &mem_bytes))
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);

                struct xsw_usage swap_usage;
                size_t           swap_len   = sizeof(swap_usage);
                uint64_t         swap_bytes = 0;
                if(sysctlbyname("vm.swapusage", &swap_usage, &swap_len, NULL, 0)
                   == 0)
                {
                    swap_bytes = (uint64_t) swap_usage.xsu_total;
                }
                if(swap_bytes > UINT64_MAX - mem_bytes)
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                uint64_t total_bytes = mem_bytes + swap_bytes;
                if(total_bytes > (uint64_t) INT64_MAX)
                    return _hj_env_status(HJ_ENV_STATUS_ERROR);
                return _hj_env_ok((int64_t) total_bytes);
            }
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PROCESS_VIRTUAL_ADDR_SPACE: {
#if defined(_WIN32) || defined(_WIN64)
            SYSTEM_INFO sys_info;
            GetSystemInfo(&sys_info);
            uintptr_t min_addr =
                (uintptr_t) sys_info.lpMinimumApplicationAddress;
            uintptr_t max_addr =
                (uintptr_t) sys_info.lpMaximumApplicationAddress;
            if(max_addr > min_addr)
                return _hj_env_ok((int64_t) (max_addr - min_addr));
            return _hj_env_status(HJ_ENV_STATUS_ERROR);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_PROCESS_VIRTUAL_MEM_LIMIT: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
            return _hj_env_from_rlimit(RLIMIT_AS);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_CONF_MAX_COUNT: {
            return _hj_env_status(HJ_ENV_STATUS_ERROR);
        }
    }

    return _hj_env_status(HJ_ENV_STATUS_ERROR);
}

HJ_ENV_API void hj_env_init(void)
{
#if defined(_WIN32) || defined(_WIN64)
    InitOnceExecuteOnce(&g_hj_env_once, _hj_env_init_win32, NULL, NULL);
#elif defined(__linux__) || defined(__APPLE__)
    pthread_once(&g_hj_env_once, _hj_env_populate_cache);
#else
    if(!g_hj_env_initialized)
    {
        _hj_env_populate_cache();
        g_hj_env_initialized = 1;
    }
#endif
}

HJ_ENV_API hj_env_result_t hj_env_query(hj_conf_t conf)
{
    if(conf < 0 || conf >= HJ_CONF_MAX_COUNT)
        return _hj_env_status(HJ_ENV_STATUS_ERROR);

    if(_hj_env_is_thread_local(conf))
        return _hj_env_fetch_uncached(conf);

    hj_env_init();
    return g_hj_env_cache[conf];
}

HJ_ENV_API hj_env_rlimit_t hj_env_rlimit_query(hj_conf_t conf)
{
    hj_env_rlimit_t r = {HJ_ENV_STATUS_UNSUPPORTED,
                         HJ_ENV_STATUS_UNSUPPORTED,
                         HJ_ENV_STATUS_UNSUPPORTED,
                         0,
                         0};
#if defined(__linux__) || defined(__APPLE__)
    int resource = -1;
    switch(conf)
    {
        case HJ_CONF_FILE_SIZE_MAX:
            resource = RLIMIT_FSIZE;
            break;
        case HJ_CONF_PROCESS_DATA_LIMIT:
            resource = RLIMIT_DATA;
            break;
        case HJ_CONF_PROCESS_STACK_LIMIT:
            resource = RLIMIT_STACK;
            break;
        case HJ_CONF_PROCESS_VIRTUAL_MEM_LIMIT:
            resource = RLIMIT_AS;
            break;
        default:
            r.status      = HJ_ENV_STATUS_UNSUPPORTED;
            r.soft_status = HJ_ENV_STATUS_UNSUPPORTED;
            r.hard_status = HJ_ENV_STATUS_UNSUPPORTED;
            return r;
    }

    struct rlimit rlim;
    if(getrlimit(resource, &rlim) != 0)
    {
        r.status      = HJ_ENV_STATUS_ERROR;
        r.soft_status = HJ_ENV_STATUS_ERROR;
        r.hard_status = HJ_ENV_STATUS_ERROR;
        return r;
    }

    r.status = HJ_ENV_STATUS_OK;
    _hj_env_parse_rlim_val(rlim.rlim_cur, &r.soft_status, &r.soft_limit);
    _hj_env_parse_rlim_val(rlim.rlim_max, &r.hard_status, &r.hard_limit);
#else
    (void) conf;
#endif
    return r;
}

HJ_ENV_API hj_env_result_t hj_pathconf_query(const char   *path,
                                             hj_pathconf_t conf)
{
    if(!path || path[0] == '\0' || conf < 0 || conf >= HJ_PATHCONF_MAX_COUNT)
        return _hj_env_status(HJ_ENV_STATUS_ERROR);

    switch(conf)
    {
        case HJ_PATHCONF_NAME_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            DWORD max_component_len = 0;
            char  root[MAX_PATH]    = {0};
            if(GetVolumePathNameA(path, root, MAX_PATH)
               && GetVolumeInformationA(root,
                                        NULL,
                                        0,
                                        NULL,
                                        &max_component_len,
                                        NULL,
                                        NULL,
                                        0))
            {
                return _hj_env_ok((int64_t) max_component_len);
            }
            return _hj_env_status(HJ_ENV_STATUS_ERROR);
#elif defined(__linux__) || defined(__APPLE__)
#ifdef _PC_NAME_MAX
            return _hj_env_from_pathconf(path, _PC_NAME_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_PATHCONF_PATH_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
#ifdef _PC_PATH_MAX
            return _hj_env_from_pathconf(path, _PC_PATH_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_PATHCONF_PIPE_BUF: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
#ifdef _PC_PIPE_BUF
            return _hj_env_from_pathconf(path, _PC_PIPE_BUF);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_PATHCONF_SYMLOOP_MAX: {
#if defined(_WIN32) || defined(_WIN64)
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#elif defined(__linux__) || defined(__APPLE__)
#ifdef _PC_SYMLOOP_MAX
            return _hj_env_from_pathconf(path, _PC_SYMLOOP_MAX);
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
#else
            return _hj_env_status(HJ_ENV_STATUS_UNSUPPORTED);
#endif
        }

        case HJ_PATHCONF_MAX_COUNT: {
            return _hj_env_status(HJ_ENV_STATUS_ERROR);
        }
    }

    return _hj_env_status(HJ_ENV_STATUS_ERROR);
}

HJ_ENV_API int64_t hj_env_get(hj_conf_t conf)
{
    hj_env_result_t r = hj_env_query(conf);
    return (r.status == HJ_ENV_STATUS_OK) ? r.value : -1;
}

#endif /* HJ_ENV_IMPL || HJ_ENV_STATIC */

#ifdef __cplusplus
}
#endif

#endif /* ENV_H */