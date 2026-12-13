#include <gtest/gtest.h>
#include <hj/math/numeric.hpp>

#include <cmath>
#include <limits>

TEST(numeric_test, is_inf)
{
    EXPECT_TRUE(hj::isinf(hj::infinity<float>()));
    EXPECT_TRUE(hj::isinf(-hj::infinity<float>()));
    EXPECT_TRUE(hj::isinf(hj::infinity<double>()));
    EXPECT_TRUE(hj::isinf(-hj::infinity<double>()));
    EXPECT_TRUE(hj::isinf(hj::infinity<long double>()));

    EXPECT_FALSE(hj::isinf(0.0f));
    EXPECT_FALSE(hj::isinf(123.456));
    EXPECT_FALSE(hj::isinf(std::numeric_limits<double>::max()));
    EXPECT_FALSE(hj::isinf(std::numeric_limits<double>::lowest()));
    EXPECT_FALSE(hj::isinf(hj::quiet_nan<double>()));
    EXPECT_FALSE(hj::isinf(hj::signaling_nan<double>()));
}

TEST(numeric_test, is_nan)
{
    EXPECT_TRUE(hj::isnan(hj::quiet_nan<float>()));
    EXPECT_TRUE(hj::isnan(-hj::quiet_nan<float>()));
    EXPECT_TRUE(hj::isnan(hj::quiet_nan<double>()));
    EXPECT_TRUE(hj::isnan(hj::signaling_nan<float>()));
    EXPECT_TRUE(hj::isnan(hj::signaling_nan<double>()));

    EXPECT_FALSE(hj::isnan(0.0f));
    EXPECT_FALSE(hj::isnan(42.0));
    EXPECT_FALSE(hj::isnan(hj::infinity<double>()));
    EXPECT_FALSE(hj::isnan(-hj::infinity<double>()));
}

TEST(numeric_test, is_finite)
{
    EXPECT_TRUE(hj::isfinite(0.0f));
    EXPECT_TRUE(hj::isfinite(-0.0));
    EXPECT_TRUE(hj::isfinite(3.1415926));
    EXPECT_TRUE(hj::isfinite(std::numeric_limits<float>::max()));
    EXPECT_TRUE(hj::isfinite(std::numeric_limits<double>::min()));
    EXPECT_TRUE(hj::isfinite(std::numeric_limits<double>::denorm_min()));

    EXPECT_FALSE(hj::isfinite(hj::infinity<float>()));
    EXPECT_FALSE(hj::isfinite(-hj::infinity<double>()));
    EXPECT_FALSE(hj::isfinite(hj::quiet_nan<double>()));
    EXPECT_FALSE(hj::isfinite(hj::signaling_nan<float>()));
}

TEST(numeric_test, special_values)
{
    // infinity
    EXPECT_GT(hj::infinity<float>(), std::numeric_limits<float>::max());
    EXPECT_LT(-hj::infinity<double>(), std::numeric_limits<double>::lowest());

    // quiet_nan & signaling_nan (NaN != NaN)
    const float  qnan_f = hj::quiet_nan<float>();
    const double qnan_d = hj::quiet_nan<double>();
    const float  snan_f = hj::signaling_nan<float>();
    const double snan_d = hj::signaling_nan<double>();

    EXPECT_NE(qnan_f, qnan_f);
    EXPECT_NE(qnan_d, qnan_d);
    EXPECT_NE(snan_f, snan_f);
    EXPECT_NE(snan_d, snan_d);
}

TEST(numeric_test, almost_equal)
{
    // float
    EXPECT_TRUE(hj::almost_equal(1.0f, 1.0f, 1e-6f));
    EXPECT_TRUE(hj::almost_equal(1.0f, 1.0000005f, 1e-6f));
    EXPECT_TRUE(hj::almost_equal(1.0000005f, 1.0f, 1e-6f));
    EXPECT_FALSE(hj::almost_equal(1.0f, 1.00001f, 1e-6f));

    // double
    EXPECT_TRUE(hj::almost_equal(10.0, 10.001, 0.001));
    EXPECT_TRUE(hj::almost_equal(-5.0, -5.0005, 0.001));
    EXPECT_FALSE(hj::almost_equal(-5.0, 5.0, 0.001));

    // int
    EXPECT_TRUE(hj::almost_equal(10, 12, 2));
    EXPECT_FALSE(hj::almost_equal(10, 13, 2));
}

TEST(numeric_test, greater_than_and_less_than)
{
    const double eps = 1e-5;

    // greater_than: a > b + eps
    EXPECT_TRUE(hj::greater_than(1.00002, 1.0, eps));
    EXPECT_FALSE(hj::greater_than(1.00001, 1.0, eps));
    EXPECT_FALSE(hj::greater_than(1.0, 1.0, eps));
    EXPECT_FALSE(hj::greater_than(0.9999, 1.0, eps));

    // less_than: a < b - eps
    EXPECT_TRUE(hj::less_than(0.99998, 1.0, eps));
    EXPECT_FALSE(hj::less_than(0.99999, 1.0, eps));
    EXPECT_FALSE(hj::less_than(1.0, 1.0, eps));
    EXPECT_FALSE(hj::less_than(1.0001, 1.0, eps));
}

TEST(numeric_test, greater_than_or_equal_and_less_than_or_equal)
{
    const double eps = 1e-5;

    // greater_than_or_equal
    EXPECT_TRUE(hj::greater_than_or_equal(1.0001, 1.0, eps));
    EXPECT_TRUE(hj::greater_than_or_equal(1.0, 1.0, eps));
    EXPECT_TRUE(hj::greater_than_or_equal(0.999995, 1.0, eps));
    EXPECT_FALSE(hj::greater_than_or_equal(0.9999, 1.0, eps));

    // less_than_or_equal
    EXPECT_TRUE(hj::less_than_or_equal(0.9999, 1.0, eps));
    EXPECT_TRUE(hj::less_than_or_equal(1.0, 1.0, eps));
    EXPECT_TRUE(hj::less_than_or_equal(1.000005, 1.0, eps));
    EXPECT_FALSE(hj::less_than_or_equal(1.0001, 1.0, eps));
}

TEST(numeric_test, distance_float)
{
    EXPECT_EQ(hj::distance(0.0f, 0.0f), 0u);
    EXPECT_EQ(hj::distance(-0.0f, 0.0f), 0u);
    EXPECT_EQ(hj::distance(1.0f, 1.0f), 0u);
    EXPECT_EQ(hj::distance(-1.0f, -1.0f), 0u);

    const float denorm_min = std::numeric_limits<float>::denorm_min();
    EXPECT_EQ(hj::distance(0.0f, denorm_min), 1u);
    EXPECT_EQ(hj::distance(denorm_min, 0.0f), 1u);
    EXPECT_EQ(hj::distance(0.0f, -denorm_min), 1u);

    EXPECT_EQ(hj::distance(-denorm_min, denorm_min), 2u);
    EXPECT_EQ(hj::distance(-1.0f, 1.0f), hj::distance(0.0f, 1.0f) * 2);

    const float one      = 1.0f;
    const float next_one = std::nextafter(one, 2.0f);
    const float prev_one = std::nextafter(one, 0.0f);
    EXPECT_EQ(hj::distance(one, next_one), 1u);
    EXPECT_EQ(hj::distance(next_one, one), 1u);
    EXPECT_EQ(hj::distance(prev_one, next_one), 2u);

    EXPECT_EQ(hj::distance(-one, -next_one), 1u);
    EXPECT_EQ(hj::distance(-next_one, -prev_one), 2u);
}

TEST(numeric_test, distance_double)
{
    EXPECT_EQ(hj::distance(0.0, 0.0), 0ull);
    EXPECT_EQ(hj::distance(-0.0, 0.0), 0ull);
    EXPECT_EQ(hj::distance(1.0, 1.0), 0ull);
    EXPECT_EQ(hj::distance(-1.0, -1.0), 0ull);

    const double denorm_min = std::numeric_limits<double>::denorm_min();
    EXPECT_EQ(hj::distance(0.0, denorm_min), 1ull);
    EXPECT_EQ(hj::distance(denorm_min, 0.0), 1ull);
    EXPECT_EQ(hj::distance(0.0, -denorm_min), 1ull);

    EXPECT_EQ(hj::distance(-denorm_min, denorm_min), 2ull);
    EXPECT_EQ(hj::distance(-1.0, 1.0), hj::distance(0.0, 1.0) * 2);

    const double one      = 1.0;
    const double next_one = std::nextafter(one, 2.0);
    const double prev_one = std::nextafter(one, 0.0);
    EXPECT_EQ(hj::distance(one, next_one), 1ull);
    EXPECT_EQ(hj::distance(next_one, one), 1ull);
    EXPECT_EQ(hj::distance(prev_one, next_one), 2ull);

    EXPECT_EQ(hj::distance(-one, -next_one), 1ull);
    EXPECT_EQ(hj::distance(-next_one, -prev_one), 2ull);
}