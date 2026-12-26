#include <gtest/gtest.h>
#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>

#define HJ_ENV_IMPL
#include <hj/os/env.h>

class env : public ::testing::Test
{
  protected:
    bool IsValidValue(int64_t value) const { return value != -1; }
};

TEST_F(env, compile_time_macros)
{
    EXPECT_GE(HJ_COMPILE_YEAR, 2020);
    EXPECT_LE(HJ_COMPILE_YEAR, 9999);

    EXPECT_GE(HJ_COMPILE_MONTH, 1);
    EXPECT_LE(HJ_COMPILE_MONTH, 12);

    EXPECT_GE(HJ_COMPILE_DAY, 1);
    EXPECT_LE(HJ_COMPILE_DAY, 31);

    EXPECT_GE(HJ_COMPILE_HOUR, 0);
    EXPECT_LE(HJ_COMPILE_HOUR, 23);

    EXPECT_GE(HJ_COMPILE_MINUTE, 0);
    EXPECT_LE(HJ_COMPILE_MINUTE, 59);

    EXPECT_GE(HJ_COMPILE_SECOND, 0);
    EXPECT_LE(HJ_COMPILE_SECOND, 59);

    const char *compile_time = HJ_COMPILE_TIME;
    EXPECT_NE(compile_time, nullptr);
    EXPECT_EQ(std::strlen(compile_time), 19);

    int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
    int parsed = sscanf(compile_time,
                        "%04d-%02d-%02d %02d:%02d:%02d",
                        &year,
                        &month,
                        &day,
                        &hour,
                        &minute,
                        &second);

    EXPECT_EQ(parsed, 6);
    EXPECT_EQ(year, HJ_COMPILE_YEAR);
    EXPECT_EQ(month, HJ_COMPILE_MONTH);
    EXPECT_EQ(day, HJ_COMPILE_DAY);
    EXPECT_EQ(hour, HJ_COMPILE_HOUR);
    EXPECT_EQ(minute, HJ_COMPILE_MINUTE);
    EXPECT_EQ(second, HJ_COMPILE_SECOND);
}

TEST_F(env, cpu_configuration)
{
    int64_t sys_cpu_count = hj_env_get(HJ_CONF_SYSTEM_CPU_COUNT);
    EXPECT_GT(sys_cpu_count, 0);
    EXPECT_LE(sys_cpu_count, 1024);
    EXPECT_EQ(sys_cpu_count, HJ_ENV_SYSTEM_CPU_COUNT);

    hj_env_result_t proc_cpu_count = hj_env_query(HJ_CONF_PROCESS_CPU_COUNT);
    EXPECT_NE(proc_cpu_count.status, HJ_ENV_STATUS_ERROR);
    if(proc_cpu_count.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(proc_cpu_count.value, 0);
        EXPECT_LE(proc_cpu_count.value, sys_cpu_count);
    }
}

TEST_F(env, memory_configuration)
{
    int64_t page_size = hj_env_get(HJ_CONF_MEMORY_PAGE_SIZE);
    EXPECT_GT(page_size, 0);
    EXPECT_TRUE(page_size == 4096 || page_size == 8192 || page_size == 16384
                || page_size == 65536);
    EXPECT_EQ(page_size, HJ_ENV_MEMORY_PAGE_SIZE);

    hj_env_result_t sys_phys_mem = hj_env_query(HJ_CONF_SYSTEM_PHYSICAL_MEMORY);
    EXPECT_NE(sys_phys_mem.status, HJ_ENV_STATUS_ERROR);
    if(sys_phys_mem.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(sys_phys_mem.value, 0);
    }

    hj_env_result_t sys_virtual_mem =
        hj_env_query(HJ_CONF_SYSTEM_VIRTUAL_MEMORY);
    EXPECT_NE(sys_virtual_mem.status, HJ_ENV_STATUS_ERROR);
    if(sys_virtual_mem.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(sys_virtual_mem.value, 0);
        if(sys_phys_mem.status == HJ_ENV_STATUS_OK)
        {
            EXPECT_GE(sys_virtual_mem.value, sys_phys_mem.value);
        }
    }

    hj_env_result_t proc_virtual_as =
        hj_env_query(HJ_CONF_PROCESS_VIRTUAL_ADDR_SPACE);
    EXPECT_NE(proc_virtual_as.status, HJ_ENV_STATUS_ERROR);
    if(proc_virtual_as.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(proc_virtual_as.value, 0);
    }

    int64_t virtual_mem_limit = hj_env_get(HJ_CONF_PROCESS_VIRTUAL_MEM_LIMIT);
    if(IsValidValue(virtual_mem_limit))
    {
        EXPECT_GT(virtual_mem_limit, 0);
    }
}

TEST_F(env, process_configuration)
{
    int64_t uid = hj_env_get(HJ_CONF_USER_ID);
    if(IsValidValue(uid))
    {
        EXPECT_GE(uid, 0);
    }
    EXPECT_EQ(uid, HJ_ENV_USER_ID);

    int64_t gid = hj_env_get(HJ_CONF_PRIMARY_GROUP_ID);
    if(IsValidValue(gid))
    {
        EXPECT_GE(gid, 0);
    }
    EXPECT_EQ(gid, HJ_ENV_PRIMARY_GROUP_ID);
}

TEST_F(env, system_limits)
{
    int64_t clk_tck = hj_env_get(HJ_CONF_CLK_TCK);
    if(IsValidValue(clk_tck))
    {
        EXPECT_GT(clk_tck, 0);
    }

    int64_t perf_freq = hj_env_get(HJ_CONF_PERF_COUNTER_FREQUENCY);
    if(IsValidValue(perf_freq))
    {
        EXPECT_GT(perf_freq, 0);
    }
    EXPECT_EQ(perf_freq, HJ_ENV_PERF_COUNTER_FREQUENCY);

    hj_env_result_t arg_max = hj_env_query(HJ_CONF_ARG_MAX);
    EXPECT_NE(arg_max.status, HJ_ENV_STATUS_ERROR);
    if(arg_max.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(arg_max.value, 1024);
    }

    int64_t name_max = hj_env_get(HJ_CONF_NAME_MAX);
    if(IsValidValue(name_max))
    {
        EXPECT_GE(name_max, 14);
        EXPECT_LE(name_max, 4096);
    }

    hj_env_result_t path_max = hj_env_query(HJ_CONF_PATH_MAX);
    EXPECT_NE(path_max.status, HJ_ENV_STATUS_ERROR);
    if(path_max.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(path_max.value, 256);
    }

    hj_env_result_t open_files_max = hj_env_query(HJ_CONF_OPEN_FILES_MAX);
    EXPECT_NE(open_files_max.status, HJ_ENV_STATUS_ERROR);
    if(open_files_max.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(open_files_max.value, 16);
    }

    hj_env_result_t stdio_streams_max = hj_env_query(HJ_CONF_STDIO_STREAMS_MAX);
    EXPECT_NE(stdio_streams_max.status, HJ_ENV_STATUS_ERROR);
    if(stdio_streams_max.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(stdio_streams_max.value, 16);
    }

    int64_t pipe_buf = hj_env_get(HJ_CONF_PIPE_BUF);
    if(IsValidValue(pipe_buf))
    {
        EXPECT_GT(pipe_buf, 128);
    }
}

TEST_F(env, resource_limits)
{
    int64_t file_size_max = hj_env_get(HJ_CONF_FILE_SIZE_MAX);
    if(IsValidValue(file_size_max))
    {
        EXPECT_GT(file_size_max, 1024 * 1024);
    }

    hj_env_rlimit_t fsize_rlim = hj_env_rlimit_query(HJ_CONF_FILE_SIZE_MAX);
    EXPECT_NE(fsize_rlim.status, HJ_ENV_STATUS_ERROR);
    if(fsize_rlim.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_NE(fsize_rlim.soft_status, HJ_ENV_STATUS_ERROR);
        EXPECT_NE(fsize_rlim.hard_status, HJ_ENV_STATUS_ERROR);
        if(fsize_rlim.soft_status == HJ_ENV_STATUS_OK
           && fsize_rlim.hard_status == HJ_ENV_STATUS_OK)
        {
            EXPECT_LE(fsize_rlim.soft_limit, fsize_rlim.hard_limit);
        }
    }

    hj_env_result_t fsize = hj_env_query(HJ_CONF_FILE_SIZE_MAX);
    EXPECT_NE(fsize.status, HJ_ENV_STATUS_ERROR);
    if(fsize.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(fsize.value, 1024 * 1024);
    }

    hj_env_result_t proc_stack_limit =
        hj_env_query(HJ_CONF_PROCESS_STACK_LIMIT);
    EXPECT_NE(proc_stack_limit.status, HJ_ENV_STATUS_ERROR);
    if(proc_stack_limit.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(proc_stack_limit.value, 1024);
    }

    hj_env_result_t thread_stack_size = hj_env_query(HJ_CONF_THREAD_STACK_SIZE);
    EXPECT_NE(thread_stack_size.status, HJ_ENV_STATUS_ERROR);
    if(thread_stack_size.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(thread_stack_size.value, 1024);
    }

    std::thread t([]() {
        hj_env_result_t worker_stack = hj_env_query(HJ_CONF_THREAD_STACK_SIZE);
        EXPECT_NE(worker_stack.status, HJ_ENV_STATUS_ERROR);
        if(worker_stack.status == HJ_ENV_STATUS_OK)
        {
            EXPECT_GT(worker_stack.value, 1024);
        }
    });
    t.join();

    int64_t data_limit = hj_env_get(HJ_CONF_PROCESS_DATA_LIMIT);
    if(IsValidValue(data_limit))
    {
        EXPECT_GT(data_limit, 1024 * 1024);
    }
}

TEST_F(env, ipc_limits)
{
    int64_t aio_max = hj_env_get(HJ_CONF_AIO_MAX);
    if(IsValidValue(aio_max))
    {
        EXPECT_GT(aio_max, 0);
    }

    int64_t mq_size_max = hj_env_get(HJ_CONF_MSG_QUEUE_SIZE_MAX);
    if(IsValidValue(mq_size_max))
    {
        EXPECT_GT(mq_size_max, 0);
    }

    int64_t msg_max = hj_env_get(HJ_CONF_MSG_MAX);
    if(IsValidValue(msg_max))
    {
        EXPECT_GT(msg_max, 0);
    }

    int64_t sem_nsems_max = hj_env_get(HJ_CONF_SEM_NSEMS_MAX);
    if(IsValidValue(sem_nsems_max))
    {
        EXPECT_GT(sem_nsems_max, 0);
    }

    int64_t sem_value_max = hj_env_get(HJ_CONF_SEM_VALUE_MAX);
    if(IsValidValue(sem_value_max))
    {
        EXPECT_GT(sem_value_max, 0);
    }
}

TEST_F(env, name_limits)
{
    int64_t hostname_max = hj_env_get(HJ_CONF_HOST_NAME_MAX);
    EXPECT_GT(hostname_max, 0);

    int64_t login_name_max = hj_env_get(HJ_CONF_LOGIN_NAME_MAX);
    EXPECT_GT(login_name_max, 0);

    int64_t tty_name_max = hj_env_get(HJ_CONF_TTY_NAME_MAX);
    if(IsValidValue(tty_name_max))
    {
        EXPECT_GT(tty_name_max, 0);
    }

    int64_t ngroups_max = hj_env_get(HJ_CONF_NGROUPS_MAX);
    if(IsValidValue(ngroups_max))
    {
        EXPECT_GT(ngroups_max, 0);
    }
}

TEST_F(env, invalid_configuration)
{
    int64_t invalid_result = hj_env_get(static_cast<hj_conf_t>(9999));
    EXPECT_EQ(invalid_result, -1);
}

TEST_F(env, consistency_check)
{
    int64_t cpu_count1 = hj_env_get(HJ_CONF_SYSTEM_CPU_COUNT);
    int64_t cpu_count2 = hj_env_get(HJ_CONF_SYSTEM_CPU_COUNT);
    EXPECT_EQ(cpu_count1, cpu_count2);

    int64_t page_size1 = hj_env_get(HJ_CONF_MEMORY_PAGE_SIZE);
    int64_t page_size2 = hj_env_get(HJ_CONF_MEMORY_PAGE_SIZE);
    EXPECT_EQ(page_size1, page_size2);
}

TEST_F(env, system_information_display)
{
    std::cout << "\n=== SYSTEM ENVIRONMENT SUMMARY ===" << std::endl;
    std::cout << "OS: " << HJ_OS << std::endl;
    std::cout << "Arch: " << HJ_ARCH << std::endl;
    std::cout << "Compile Time: " << HJ_COMPILE_TIME << std::endl;
    std::cout << "CPU Count: " << HJ_ENV_CPU_COUNT << std::endl;
    std::cout << "Page Size: " << HJ_ENV_MEMORY_PAGE_SIZE << " bytes"
              << std::endl;
    std::cout << "User ID: " << HJ_ENV_USER_ID << std::endl;
    std::cout << "Primary Group ID: " << HJ_ENV_PRIMARY_GROUP_ID << std::endl;
    std::cout << "Path Max: " << HJ_ENV_PATH_LEN_MAX << std::endl;
    std::cout << "Open Files Max: " << HJ_ENV_OPEN_FILES_MAX << std::endl;
    std::cout << "===================================" << std::endl;
}

TEST_F(env, initialization)
{
    hj_env_init();

    EXPECT_GT(HJ_ENV_CPU_COUNT, 0);
    EXPECT_GT(HJ_ENV_MEMORY_PAGE_SIZE, 0);
}

TEST_F(env, initialization_idempotency)
{
    hj_env_init();
    int64_t cpu1  = HJ_ENV_CPU_COUNT;
    int64_t page1 = HJ_ENV_MEMORY_PAGE_SIZE;

    hj_env_init();
    hj_env_init();

    int64_t cpu2  = HJ_ENV_CPU_COUNT;
    int64_t page2 = HJ_ENV_MEMORY_PAGE_SIZE;

    EXPECT_EQ(cpu1, cpu2);
    EXPECT_EQ(page1, page2);
}

TEST_F(env, multithread_tls_initialization)
{
    hj_env_init();
    int64_t main_cpu  = HJ_ENV_CPU_COUNT;
    int64_t main_page = HJ_ENV_MEMORY_PAGE_SIZE;

    int64_t thread_cpu  = 0;
    int64_t thread_page = 0;

    std::thread t([&]() {
        hj_env_init();
        thread_cpu  = HJ_ENV_CPU_COUNT;
        thread_page = HJ_ENV_MEMORY_PAGE_SIZE;
    });

    t.join();

    EXPECT_EQ(main_cpu, thread_cpu);
    EXPECT_EQ(main_page, thread_page);
    EXPECT_GT(thread_cpu, 0);
    EXPECT_GT(thread_page, 0);
}

TEST_F(env, enum_completeness_and_validity)
{
    for(int i = 0; i < HJ_CONF_MAX_COUNT; ++i)
    {
        const auto conf  = static_cast<hj_conf_t>(i);
        const auto value = hj_env_get(conf);

        EXPECT_TRUE(value >= 0 || value == -1) << "Failed at enum index: " << i;
    }
}

TEST_F(env, enum_out_of_bounds)
{
    EXPECT_EQ(hj_env_get(static_cast<hj_conf_t>(-1)), -1);

    EXPECT_EQ(hj_env_get(HJ_CONF_MAX_COUNT), -1);

    EXPECT_EQ(hj_env_get(static_cast<hj_conf_t>(9999)), -1);
}

TEST_F(env, os_macro_verification)
{
    EXPECT_NE(std::strlen(HJ_OS), 0);
    EXPECT_NE(std::string(HJ_OS), "unknown");

#if defined(_WIN32) || defined(_WIN64)
    EXPECT_STREQ(HJ_OS, "windows");
#elif defined(__APPLE__)
#if TARGET_OS_IPHONE
    EXPECT_STREQ(HJ_OS, "ios");
#else
    EXPECT_STREQ(HJ_OS, "macos");
#endif
#elif defined(__ANDROID__)
    EXPECT_STREQ(HJ_OS, "android");
#elif defined(__linux__)
    EXPECT_STREQ(HJ_OS, "linux");
#endif
}

TEST_F(env, arch_macro_verification)
{
    EXPECT_NE(std::strlen(HJ_ARCH), 0);
    EXPECT_NE(std::string(HJ_ARCH), "unknown");

#if defined(_M_IX86) || defined(__i386__)
    EXPECT_STREQ(HJ_ARCH, "x86");
#elif defined(_M_X64) || defined(__x86_64__)
    EXPECT_STREQ(HJ_ARCH, "x64");
#elif defined(_M_ARM64) || defined(__aarch64__)
    EXPECT_STREQ(HJ_ARCH, "arm64");
#elif defined(_M_ARM) || defined(__arm__)
    EXPECT_STREQ(HJ_ARCH, "arm");
#elif defined(__loongarch__)
    EXPECT_STREQ(HJ_ARCH, "loong64");
#endif
}

TEST_F(env, pathconf_query)
{
    const char *test_path = ".";

    hj_env_result_t name_max =
        hj_pathconf_query(test_path, HJ_PATHCONF_NAME_MAX);
    EXPECT_NE(name_max.status, HJ_ENV_STATUS_ERROR);
    if(name_max.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GE(name_max.value, 14);
    }

    hj_env_result_t path_max =
        hj_pathconf_query(test_path, HJ_PATHCONF_PATH_MAX);
    EXPECT_NE(path_max.status, HJ_ENV_STATUS_ERROR);
    if(path_max.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GE(path_max.value, 256);
    }

    hj_env_result_t pipe_buf =
        hj_pathconf_query(test_path, HJ_PATHCONF_PIPE_BUF);
    EXPECT_NE(pipe_buf.status, HJ_ENV_STATUS_ERROR);
    if(pipe_buf.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(pipe_buf.value, 128);
    }

    hj_env_result_t symloop_max =
        hj_pathconf_query(test_path, HJ_PATHCONF_SYMLOOP_MAX);
    EXPECT_NE(symloop_max.status, HJ_ENV_STATUS_ERROR);
    if(symloop_max.status == HJ_ENV_STATUS_OK)
    {
        EXPECT_GT(symloop_max.value, 0);
    }

    EXPECT_EQ(hj_pathconf_query(nullptr, HJ_PATHCONF_PATH_MAX).status,
              HJ_ENV_STATUS_ERROR);
    EXPECT_EQ(hj_pathconf_query("", HJ_PATHCONF_PATH_MAX).status,
              HJ_ENV_STATUS_ERROR);
    EXPECT_EQ(hj_pathconf_query(test_path, HJ_PATHCONF_MAX_COUNT).status,
              HJ_ENV_STATUS_ERROR);
}