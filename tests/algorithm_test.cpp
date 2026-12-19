#include <hj/algo/algorithm.hpp>
#include <gtest/gtest.h>

#include <deque>
#include <list>
#include <map>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

TEST(algorithm, noop)
{
    auto fn = hj::noop();
    static_assert(noexcept(hj::noop()), "noop() should be noexcept");
    static_assert(noexcept(fn()), "noop lambda should be noexcept");
    EXPECT_NO_THROW(fn());
}

TEST(algorithm, set)
{
    int arr[5] = {0, 1, 2, 3, 4};
    hj::set(arr, 42);
    for(int v : arr)
    {
        EXPECT_EQ(v, 42);
    }

    std::string str_arr[3] = {"a", "b", "c"};
    hj::set(str_arr, std::string("hello"));
    for(const auto &s : str_arr)
    {
        EXPECT_EQ(s, "hello");
    }
}

TEST(algorithm, copy_array)
{
    int src[4] = {10, 20, 30, 40};
    int dst[4] = {};

    hj::copy(dst, src);
    EXPECT_TRUE(hj::equal(dst, src));
}

TEST(algorithm, copy_n_pointer)
{
    int src[4] = {1, 2, 3, 4};
    int dst[4] = {};

    EXPECT_TRUE(hj::copy_n(dst, src));
    EXPECT_TRUE(hj::equal(dst, src));

    const int *null_src = nullptr;
    EXPECT_FALSE(hj::copy_n(dst, null_src));
    EXPECT_TRUE(hj::equal(dst, src));
}

TEST(algorithm, copy_large_array)
{
    constexpr std::size_t kSize = 65536;
    static int            src[kSize];
    static int            dst[kSize];
    for(std::size_t i = 0; i < kSize; ++i)
    {
        src[i] = static_cast<int>(i);
    }

    hj::copy(dst, src);
    EXPECT_TRUE(hj::equal(dst, src));
}

TEST(algorithm, compare)
{
    int a[3] = {1, 2, 3};
    int b[3] = {2, 3, 4};
    int c[3] = {1, 2, 0};

    EXPECT_TRUE(hj::compare(a, b, [](int x, int y) { return x < y; }));
    EXPECT_FALSE(hj::compare(a, c, [](int x, int y) { return x < y; }));
    EXPECT_TRUE(hj::compare(a, a, [](int x, int y) { return x == y; }));
}

TEST(algorithm, equal)
{
    int a[3] = {1, 2, 3};
    int b[3] = {1, 2, 3};
    int c[3] = {1, 2, 4};

    EXPECT_TRUE(hj::equal(a, b));
    EXPECT_FALSE(hj::equal(a, c));
}

TEST(algorithm, erase_if)
{
    std::vector<int> empty_vec;
    EXPECT_EQ(hj::erase_if(empty_vec, [](int) { return true; }), 0u);

    std::vector<int> vec = {1, 2, 3, 4, 5, 6};
    std::size_t removed  = hj::erase_if(vec, [](int v) { return v % 2 == 0; });
    EXPECT_EQ(removed, 3u);
    EXPECT_EQ(vec, (std::vector<int>{1, 3, 5}));

    removed = hj::erase_if(vec, [](int v) { return v > 10; });
    EXPECT_EQ(removed, 0u);
    EXPECT_EQ(vec, (std::vector<int>{1, 3, 5}));

    removed = hj::erase_if(vec, [](int) { return true; });
    EXPECT_EQ(removed, 3u);
    EXPECT_TRUE(vec.empty());

    std::list<int> lst = {1, 2, 3, 4};
    removed            = hj::erase_if(lst, [](int v) { return v <= 2; });
    EXPECT_EQ(removed, 2u);
    EXPECT_EQ(lst, (std::list<int>{3, 4}));

    std::map<int, std::string> mp = {{1, "a"}, {2, "b"}, {3, "c"}};
    removed = hj::erase_if(mp, [](const auto &kv) { return kv.second == "b"; });
    EXPECT_EQ(removed, 1u);
    EXPECT_EQ(mp.size(), 2u);
    EXPECT_EQ(mp.count(2), 0u);
}

TEST(algorithm, erase_if_deque_and_unordered_map)
{
    std::deque<int> dq = {1, 2, 3, 4, 5};
    EXPECT_EQ(hj::erase_if(dq, [](int v) { return v == 1 || v == 5; }), 2u);
    EXPECT_EQ(dq, (std::deque<int>{2, 3, 4}));

    std::unordered_map<int, std::string> ump = {{1, "a"},
                                                {2, "b"},
                                                {3, "c"},
                                                {4, "d"}};
    std::size_t                          removed =
        hj::erase_if(ump, [](const auto &kv) { return kv.first % 2 == 0; });
    EXPECT_EQ(removed, 2u);
    EXPECT_EQ(ump.size(), 2u);
    EXPECT_EQ(ump.count(2), 0u);
    EXPECT_EQ(ump.count(4), 0u);
}

TEST(algorithm, erase_if_stateful_and_throw)
{
    std::vector<int> vec     = {1, 2, 3, 4, 5};
    int              count   = 0;
    std::size_t      removed = hj::erase_if(vec, [&count](int) {
        if(count < 2)
        {
            ++count;
            return true;
        }
        return false;
    });
    EXPECT_EQ(removed, 2u);
    EXPECT_EQ(vec, (std::vector<int>{3, 4, 5}));

    EXPECT_THROW(hj::erase_if(vec,
                              [](int v) {
                                  if(v == 4)
                                      throw std::runtime_error("boom");
                                  return false;
                              }),
                 std::runtime_error);
}
