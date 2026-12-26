#include <gtest/gtest.h>
#include <hj/math/line.hpp>
#include <limits>

namespace
{

constexpr double kPi  = 3.14159265358979323846;
constexpr double kEps = 1e-9;

struct TestPoint
{
    double _x;
    double _y;

    TestPoint(double x = 0.0, double y = 0.0)
        : _x(x)
        , _y(y)
    {
    }

    double x() const { return _x; }
    double y() const { return _y; }

    bool operator==(const TestPoint &other) const
    {
        return _x == other._x && _y == other._y;
    }

    bool operator!=(const TestPoint &other) const { return !(*this == other); }
};

bool is_near(const TestPoint &a, const TestPoint &b, double eps = kEps)
{
    return std::fabs(a.x() - b.x()) <= eps && std::fabs(a.y() - b.y()) <= eps;
}

using Line = hj::line<TestPoint>;

struct IntPoint
{
    int _x;
    int _y;

    IntPoint(int x = 0, int y = 0)
        : _x(x)
        , _y(y)
    {
    }

    int x() const { return _x; }
    int y() const { return _y; }

    bool operator==(const IntPoint &other) const
    {
        return _x == other._x && _y == other._y;
    }

    bool operator!=(const IntPoint &other) const { return !(*this == other); }
};

using IntLine = hj::line<IntPoint>;

} // namespace

TEST(line, constructor_and_getters)
{
    TestPoint p1(1.0, 2.0);
    TestPoint p2(4.0, 6.0);
    Line      l1(p1, p2);

    EXPECT_EQ(l1.p1(), p1);
    EXPECT_EQ(l1.p2(), p2);
    EXPECT_DOUBLE_EQ(l1.x1(), 1.0);
    EXPECT_DOUBLE_EQ(l1.y1(), 2.0);
    EXPECT_DOUBLE_EQ(l1.x2(), 4.0);
    EXPECT_DOUBLE_EQ(l1.y2(), 6.0);
    EXPECT_DOUBLE_EQ(l1.dx(), 3.0);
    EXPECT_DOUBLE_EQ(l1.dy(), 4.0);

    Line l2(l1);
    EXPECT_EQ(l1, l2);
}

TEST(line, setters_and_swap)
{
    Line l1(TestPoint(0, 0), TestPoint(1, 1));
    Line l2(TestPoint(2, 3), TestPoint(4, 5));

    // set_p1 / set_p2
    l1.set_p1(TestPoint(-1.5, -2.5));
    l1.set_p2(TestPoint(3.5, 4.5));
    EXPECT_DOUBLE_EQ(l1.x1(), -1.5);
    EXPECT_DOUBLE_EQ(l1.y1(), -2.5);
    EXPECT_DOUBLE_EQ(l1.x2(), 3.5);
    EXPECT_DOUBLE_EQ(l1.y2(), 4.5);

    // swap
    l1.swap(l2);
    EXPECT_EQ(l1.p1(), TestPoint(2, 3));
    EXPECT_EQ(l1.p2(), TestPoint(4, 5));
    EXPECT_EQ(l2.p1(), TestPoint(-1.5, -2.5));
    EXPECT_EQ(l2.p2(), TestPoint(3.5, 4.5));

    //
    l1.swap(l1);
    EXPECT_EQ(l1.p1(), TestPoint(2, 3));
    EXPECT_EQ(l1.p2(), TestPoint(4, 5));
}

TEST(line, assignment_and_equality)
{
    Line l1(TestPoint(1, 2), TestPoint(3, 4));
    Line l2(TestPoint(5, 6), TestPoint(7, 8));
    Line l3(TestPoint(1, 2), TestPoint(3, 4));

    EXPECT_TRUE(l1 == l3);
    EXPECT_FALSE(l1 != l3);
    EXPECT_TRUE(hj::equal(l1, l3));

    EXPECT_FALSE(l1 == l2);
    EXPECT_TRUE(l1 != l2);
    EXPECT_FALSE(hj::equal(l1, l2));

    //
    Line l_reversed(TestPoint(3, 4), TestPoint(1, 2));
    EXPECT_NE(l1, l_reversed);

    //
    l2 = l1;
    EXPECT_EQ(l2, l1);

    //
    l1 = l1;
    EXPECT_EQ(l1, l3);
}

TEST(line, length_and_edge_cases)
{
    //
    Line l1(TestPoint(0, 0), TestPoint(3, 4));
    EXPECT_NEAR(l1.length(), 5.0, kEps);

    //
    Line l2(TestPoint(3, 4), TestPoint(0, 0));
    EXPECT_NEAR(l2.length(), 5.0, kEps);
    EXPECT_DOUBLE_EQ(l2.dx(), -3.0);
    EXPECT_DOUBLE_EQ(l2.dy(), -4.0);

    //
    Line zero_line(TestPoint(5.0, -5.0), TestPoint(5.0, -5.0));
    EXPECT_DOUBLE_EQ(zero_line.dx(), 0.0);
    EXPECT_DOUBLE_EQ(zero_line.dy(), 0.0);
    EXPECT_DOUBLE_EQ(zero_line.length(), 0.0);

    //
    Line horizontal(TestPoint(-2, 3), TestPoint(5, 3));
    EXPECT_DOUBLE_EQ(horizontal.length(), 7.0);
    Line vertical(TestPoint(2, -4), TestPoint(2, 6));
    EXPECT_DOUBLE_EQ(vertical.length(), 10.0);

    //
    double big = 1e100;
    Line   big_line(TestPoint(0, 0), TestPoint(big, 0));
    EXPECT_NEAR(big_line.length(), big, big * 1e-12);
}

TEST(line, shortest_distance_to_and_free_function)
{
    Line l1(TestPoint(0, 0), TestPoint(10, 0));
    Line l2(TestPoint(3, 4), TestPoint(10, 4));

    EXPECT_NEAR(l1.shortest_distance_to(l2), 4.0, kEps);
    EXPECT_NEAR(hj::distance(l1, l2), 4.0, kEps);
    EXPECT_NEAR(l2.shortest_distance_to(l1), 4.0, kEps);

    EXPECT_DOUBLE_EQ(l1.shortest_distance_to(l1), 0.0);

    Line l3(TestPoint(0, 0), TestPoint(0, 100));
    EXPECT_DOUBLE_EQ(l1.shortest_distance_to(l3), 0.0);

    Line l4(TestPoint(-3, -4), TestPoint(0, 0));
    EXPECT_NEAR(l1.shortest_distance_to(l4), 0.0, kEps);

    Line l5(TestPoint(5, -5), TestPoint(5, 5));
    EXPECT_NEAR(l1.shortest_distance_to(l5), 0.0, kEps);

    Line l6(TestPoint(12, 0), TestPoint(15, 0));
    EXPECT_NEAR(l1.shortest_distance_to(l6), 2.0, kEps);

    Line p(TestPoint(5, 3), TestPoint(5, 3));
    EXPECT_NEAR(l1.shortest_distance_to(p), 3.0, kEps);
    EXPECT_NEAR(p.shortest_distance_to(l1), 3.0, kEps);
}

TEST(line, angle_and_edge_cases)
{
    Line base(TestPoint(0, 0), TestPoint(1, 0));

    //
    Line parallel(TestPoint(2, 3), TestPoint(5, 3));
    EXPECT_NEAR(base.angle(parallel), 0.0, kEps);

    //
    Line anti_parallel(TestPoint(0, 0), TestPoint(-1, 0));
    EXPECT_NEAR(std::fabs(base.angle(anti_parallel)), kPi, kEps);

    //
    Line perp_ccw(TestPoint(0, 0), TestPoint(0, 1));
    EXPECT_NEAR(base.angle(perp_ccw), kPi / 2.0, kEps);

    //
    Line perp_cw(TestPoint(0, 0), TestPoint(0, -1));
    EXPECT_NEAR(base.angle(perp_cw), -kPi / 2.0, kEps);

    //
    Line diag(TestPoint(0, 0), TestPoint(2, 2));
    EXPECT_NEAR(base.angle(diag), kPi / 4.0, kEps);

    //
    Line zero(TestPoint(1, 1), TestPoint(1, 1));
    EXPECT_DOUBLE_EQ(base.angle(zero), 0.0);
    EXPECT_DOUBLE_EQ(zero.angle(base), 0.0);
    EXPECT_DOUBLE_EQ(zero.angle(zero), 0.0);
}

TEST(line, length_int_no_overflow)
{
    struct IntPoint
    {
        int _x;
        int _y;
        int x() const { return _x; }
        int y() const { return _y; }
    };

    using IntLine = hj::line<IntPoint>;
    IntLine l(IntPoint{0, 0}, IntPoint{50000, 0});
    EXPECT_NEAR(l.length(), 50000.0, kEps);

    IntLine diag(IntPoint{0, 0}, IntPoint{30000, 40000});
    EXPECT_NEAR(diag.length(), 50000.0, kEps);
}

TEST(line, int_point_large_and_negative_coords)
{
    //
    IntLine large(IntPoint(0, 0), IntPoint(50000, 0));
    EXPECT_NEAR(large.length(), 50000.0, kEps);

    IntLine diag(IntPoint(0, 0), IntPoint(30000, 40000));
    EXPECT_NEAR(diag.length(), 50000.0, kEps);

    //
    IntLine neg(IntPoint(-30000, -40000), IntPoint(0, 0));
    EXPECT_NEAR(neg.length(), 50000.0, kEps);
    EXPECT_EQ(neg.dx(), 30000);
    EXPECT_EQ(neg.dy(), 40000);
    EXPECT_EQ(neg, IntLine(IntPoint(-30000, -40000), IntPoint(0, 0)));
    EXPECT_NE(neg, diag);

    //
    IntLine l1(IntPoint(-100, -100), IntPoint(-10, -100));
    IntLine l2(IntPoint(-50, -105), IntPoint(-20, -105));
    EXPECT_NEAR(l1.shortest_distance_to(l2), 5.0, kEps);
}

TEST(line, int_point_subtraction_overflow_boundary)
{
    constexpr int kMin = std::numeric_limits<int>::min();
    constexpr int kMax = std::numeric_limits<int>::max();

    //
    IntLine full_x(IntPoint(kMin, 0), IntPoint(kMax, 0));
    double  expected_span =
        static_cast<double>(kMax) - static_cast<double>(kMin);
    EXPECT_NEAR(full_x.length(), expected_span, expected_span * 1e-12);

    //
    IntLine full_y(IntPoint(0, kMin), IntPoint(0, kMax));
    EXPECT_NEAR(full_y.length(), expected_span, expected_span * 1e-12);

    //
    EXPECT_DOUBLE_EQ(full_x.shortest_distance_to(full_y), 0.0);

    EXPECT_NEAR(full_x.angle(full_y), kPi / 2.0, kEps);
}

TEST(line, int_point_multiplication_overflow_boundary)
{
    //
    IntLine l1(IntPoint(0, 0), IntPoint(100000, 0));
    IntLine l2(IntPoint(50000, -50000), IntPoint(50000, 50000));
    //
    EXPECT_DOUBLE_EQ(l1.shortest_distance_to(l2), 0.0);

    //
    IntLine l3(IntPoint(0, 100000), IntPoint(100000, 100000));
    EXPECT_NEAR(l1.shortest_distance_to(l3), 100000.0, kEps);
}

TEST(line, floating_point_collinear_intersection)
{
    //
    Line l1(TestPoint(0.1, 0.1), TestPoint(0.3, 0.3));
    Line l2(TestPoint(0.2, 0.2), TestPoint(0.5, 0.5));
    EXPECT_DOUBLE_EQ(l1.shortest_distance_to(l2), 0.0);

    //
    Line tiny1(TestPoint(0.0, 0.0), TestPoint(1e-6, 0.0));
    Line tiny2(TestPoint(0.0, 1e-10), TestPoint(1e-6, 1e-10));
    EXPECT_NEAR(tiny1.shortest_distance_to(tiny2), 1e-10, 1e-15);
}

TEST(line, shortest_distance_oblique_and_collinear_disjoint)
{
    //
    Line l1(TestPoint(0, 0), TestPoint(1, 0));
    Line l2(TestPoint(2, 1), TestPoint(2, 2));
    EXPECT_NEAR(l1.shortest_distance_to(l2), std::sqrt(2.0), kEps);
    EXPECT_NEAR(l2.shortest_distance_to(l1), std::sqrt(2.0), kEps);

    //
    Line c1(TestPoint(0, 0), TestPoint(1, 0));
    Line c2(TestPoint(2, 0), TestPoint(3, 0));
    EXPECT_DOUBLE_EQ(c1.shortest_distance_to(c2), 1.0);
    EXPECT_DOUBLE_EQ(c2.shortest_distance_to(c1), 1.0);
}

TEST(line, floating_point_computed_collinear)
{
    //
    Line l1(TestPoint(0.0, 0.0), TestPoint(0.3, 0.3));
    Line l2(TestPoint(0.1 + 0.2, 0.1 + 0.2), TestPoint(1.0, 1.0));
    EXPECT_DOUBLE_EQ(l1.shortest_distance_to(l2), 0.0);

    //
    double x = 1.0 / 3.0;
    Line   s1(TestPoint(0.0, 0.0), TestPoint(3.0 * x, x));
    Line   s2(TestPoint(6.0 * x, 2.0 * x), TestPoint(9.0 * x, 3.0 * x));
    //
    EXPECT_NEAR(s1.shortest_distance_to(s2), std::sqrt(10.0) / 3.0, 1e-12);
}

TEST(line, same_point_type_contract)
{
    static_assert(
        std::is_same<decltype(std::declval<Line>().shortest_distance_to(
                         std::declval<Line>())),
                     double>::value,
        "Line::shortest_distance_to(const Line&) should return double");
    static_assert(
        std::is_same<decltype(std::declval<IntLine>().shortest_distance_to(
                         std::declval<IntLine>())),
                     double>::value,
        "IntLine::shortest_distance_to(const IntLine&) should return double");
    SUCCEED();
}

TEST(line, angle_int_overflow_boundary)
{
    constexpr int kMin = std::numeric_limits<int>::min();
    constexpr int kMax = std::numeric_limits<int>::max();

    IntLine full_x(IntPoint(kMin, 0), IntPoint(kMax, 0));
    IntLine full_x_rev(IntPoint(kMax, 0), IntPoint(kMin, 0));
    IntLine full_y(IntPoint(0, kMin), IntPoint(0, kMax));
    IntLine full_diag(IntPoint(kMin, kMin), IntPoint(kMax, kMax));

    EXPECT_NEAR(full_x.angle(full_x), 0.0, kEps);
    EXPECT_NEAR(std::fabs(full_x.angle(full_x_rev)), kPi, kEps);
    EXPECT_NEAR(full_x.angle(full_y), kPi / 2.0, kEps);
    EXPECT_NEAR(full_y.angle(full_x), -kPi / 2.0, kEps);
    EXPECT_NEAR(full_x.angle(full_diag), kPi / 4.0, kEps);
}