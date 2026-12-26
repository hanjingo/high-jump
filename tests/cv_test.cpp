#include <limits>
#include <stdexcept>
#include <gtest/gtest.h>
#include <hj/ai/cv.hpp>

#include <vector>

TEST(cv, mean)
{
    using hj::cv::point3d_t;

    const std::vector<point3d_t> pts{
        point3d_t(1.0, 2.0, 3.0),
        point3d_t(3.0, 4.0, 5.0),
        point3d_t(5.0, 6.0, 7.0),
    };
    const auto avg = hj::cv::mean(pts);
    EXPECT_DOUBLE_EQ(avg.x, 3.0);
    EXPECT_DOUBLE_EQ(avg.y, 4.0);
    EXPECT_DOUBLE_EQ(avg.z, 5.0);

    const std::vector<point3d_t> empty_pts;
    EXPECT_THROW(hj::cv::mean(empty_pts), std::invalid_argument);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(hj::cv::mean({point3d_t(nan, 0.0, 0.0)}),
                 std::invalid_argument);
    EXPECT_THROW(hj::cv::mean({point3d_t(0.0, inf, 0.0)}),
                 std::invalid_argument);

    std::vector<point3d_t> ill_cond{point3d_t(1e16, 0.0, 0.0)};
    for(int i = 0; i < 10000; ++i)
        ill_cond.emplace_back(1.0, 0.0, 0.0);
    ill_cond.emplace_back(-1e16, 0.0, 0.0);
    const auto stable_avg = hj::cv::mean(ill_cond);
    EXPECT_NEAR(stable_avg.x, 10000.0 / 10002.0, 1e-12);

    const double dmax = std::numeric_limits<double>::max();
    EXPECT_THROW(
        hj::cv::mean({point3d_t(dmax, 0.0, 0.0), point3d_t(dmax, 0.0, 0.0)}),
        std::overflow_error);
}

TEST(cv, to_string)
{
    using hj::cv::rotated_rect_t;

    const rotated_rect_t rect(cv::Point2f(10.123456f, 20.123456f),
                              cv::Size2f(30.123456f, 40.123456f),
                              45.123456f);

    const auto str = hj::cv::to_string(rect, 2);

    EXPECT_FALSE(str.empty());
    EXPECT_EQ(str,
              "((10.123456, 20.123455), size(30.123455, 40.123455), "
              "angle(45.123455))");
}