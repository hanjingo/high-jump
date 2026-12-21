#include <gtest/gtest.h>
#include <hj/math/histogram.hpp>

TEST(histogram, accumulate)
{
    hj::histogram<int> hist(3);

    hist.add(0, 10);
    hist.add(1, 20);
    hist.add(2, 30);

    EXPECT_EQ(hist.accumulate(), 60);
}

TEST(histogram, max_bin_empty)
{
    hj::histogram<int> hist;

    EXPECT_EQ(hist.max_bin(), nullptr);
}

TEST(histogram, peaks)
{
    hj::histogram<int> hist(5);

    hist.add(0, 10);
    hist.add(1, 20);
    hist.add(2, 30);
    hist.add(3, 20);
    hist.add(4, 30);

    std::vector<std::size_t> result;

    hj::peaks(result, hist);

    ASSERT_EQ(result.size(), 2);
    EXPECT_EQ(result[0], 2);
    EXPECT_EQ(result[1], 4);
}