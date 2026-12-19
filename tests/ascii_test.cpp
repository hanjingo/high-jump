#include <hj/encoding/ascii.hpp>
#include <gtest/gtest.h>
#include <cctype>

using namespace hj::ascii;

TEST(ascii, operators)
{
    constexpr property p1 = property::ALPHA | property::DIGIT;
    EXPECT_EQ(static_cast<int>(p1),
              static_cast<int>(property::ALPHA)
                  | static_cast<int>(property::DIGIT));

    constexpr property p2 = p1 & property::ALPHA;
    EXPECT_EQ(p2, property::ALPHA);

    constexpr property p3 = p1 & property::SPACE;
    EXPECT_EQ(static_cast<int>(p3), 0);

    constexpr property p4 = ~property::CONTROL;
    EXPECT_EQ(static_cast<int>(p4), ~static_cast<int>(property::CONTROL));
    EXPECT_EQ(static_cast<int>(p4 & property::CONTROL), 0);
}

TEST(ascii, is_ascii)
{
    for(int ch = 0; ch <= 0x7F; ++ch)
    {
        EXPECT_TRUE(is_ascii(ch)) << "ch=" << ch;
    }

    EXPECT_FALSE(is_ascii(-1));
    EXPECT_FALSE(is_ascii(-128));
    EXPECT_FALSE(is_ascii(0x80));
    EXPECT_FALSE(is_ascii(0xFF));
    EXPECT_FALSE(is_ascii(1000));
}

TEST(ascii, properties)
{
    EXPECT_TRUE(has_property('A', property::ALPHA));
    EXPECT_TRUE(has_property('A', property::UPPER));
    EXPECT_TRUE(has_property('A', property::HEXDIGIT));
    EXPECT_TRUE(has_property('A', property::GRAPH));
    EXPECT_TRUE(has_property('A', property::PRINTABLE));
    EXPECT_FALSE(has_property('A', property::LOWER));
    EXPECT_FALSE(has_property('A', property::DIGIT));
    EXPECT_FALSE(has_property('A', property::PUNCT));
    EXPECT_FALSE(has_property('A', property::SPACE));
    EXPECT_FALSE(has_property('A', property::CONTROL));

    EXPECT_TRUE(has_property(' ', property::SPACE));
    EXPECT_TRUE(has_property(' ', property::PRINTABLE));
    EXPECT_FALSE(has_property(' ', property::GRAPH));
    EXPECT_FALSE(has_property(' ', property::CONTROL));

    EXPECT_TRUE(has_property('\t', property::CONTROL));
    EXPECT_TRUE(has_property('\t', property::SPACE));
    EXPECT_FALSE(has_property('\t', property::PRINTABLE));
    EXPECT_FALSE(has_property('\t', property::GRAPH));

    EXPECT_TRUE(has_property('0', property::DIGIT));
    EXPECT_TRUE(has_property('0', property::HEXDIGIT));
    EXPECT_TRUE(has_property('0', property::GRAPH));
    EXPECT_TRUE(has_property('0', property::PRINTABLE));
    EXPECT_FALSE(has_property('0', property::ALPHA));

    EXPECT_EQ(static_cast<int>(properties(-1)), 0);
    EXPECT_EQ(static_cast<int>(properties(0x80)), 0);
    EXPECT_EQ(static_cast<int>(properties(0xFF)), 0);
}

TEST(ascii, classification_matches_full_range)
{
    for(int ch = -10; ch <= 0x100; ++ch)
    {
        bool expected_control   = (ch >= 0 && ch <= 0x1F) || ch == 0x7F;
        bool expected_space     = (ch == 0x20) || (ch >= 0x09 && ch <= 0x0D);
        bool expected_digit     = (ch >= '0' && ch <= '9');
        bool expected_hexdigit  = (ch >= '0' && ch <= '9')
                                  || (ch >= 'A' && ch <= 'F')
                                  || (ch >= 'a' && ch <= 'f');
        bool expected_lower     = (ch >= 'a' && ch <= 'z');
        bool expected_upper     = (ch >= 'A' && ch <= 'Z');
        bool expected_alpha     = expected_lower || expected_upper;
        bool expected_graph     = (ch >= 0x21 && ch <= 0x7E);
        bool expected_printable = (ch >= 0x20 && ch <= 0x7E);
        bool expected_punct =
            (ch >= 0x21 && ch <= 0x2F) || (ch >= 0x3A && ch <= 0x40)
            || (ch >= 0x5B && ch <= 0x60) || (ch >= 0x7B && ch <= 0x7E);

        EXPECT_EQ(is_control(ch), expected_control) << "ch=" << ch;
        EXPECT_EQ(is_space(ch), expected_space) << "ch=" << ch;
        EXPECT_EQ(is_digit(ch), expected_digit) << "ch=" << ch;
        EXPECT_EQ(is_hexdigit(ch), expected_hexdigit) << "ch=" << ch;
        EXPECT_EQ(is_lower(ch), expected_lower) << "ch=" << ch;
        EXPECT_EQ(is_upper(ch), expected_upper) << "ch=" << ch;
        EXPECT_EQ(is_alpha(ch), expected_alpha) << "ch=" << ch;
        EXPECT_EQ(is_graph(ch), expected_graph) << "ch=" << ch;
        EXPECT_EQ(is_printable(ch), expected_printable) << "ch=" << ch;
        EXPECT_EQ(is_punct(ch), expected_punct) << "ch=" << ch;
    }
}

TEST(ascii, to_upper)
{
    for(int ch = 'a'; ch <= 'z'; ++ch)
    {
        EXPECT_EQ(to_upper(ch), ch - ('a' - 'A'));
    }

    for(int ch = 'A'; ch <= 'Z'; ++ch)
    {
        EXPECT_EQ(to_upper(ch), ch);
    }

    EXPECT_EQ(to_upper('0'), '0');
    EXPECT_EQ(to_upper(' '), ' ');
    EXPECT_EQ(to_upper('!'), '!');
    EXPECT_EQ(to_upper('\n'), '\n');
    EXPECT_EQ(to_upper(-1), -1);
    EXPECT_EQ(to_upper(0x80), 0x80);
    EXPECT_EQ(to_upper(0xFF), 0xFF);
}

TEST(ascii, to_lower)
{
    for(int ch = 'A'; ch <= 'Z'; ++ch)
    {
        EXPECT_EQ(to_lower(ch), ch + ('a' - 'A'));
    }

    for(int ch = 'a'; ch <= 'z'; ++ch)
    {
        EXPECT_EQ(to_lower(ch), ch);
    }

    EXPECT_EQ(to_lower('9'), '9');
    EXPECT_EQ(to_lower(' '), ' ');
    EXPECT_EQ(to_lower('~'), '~');
    EXPECT_EQ(to_lower('\t'), '\t');
    EXPECT_EQ(to_lower(-1), -1);
    EXPECT_EQ(to_lower(0x80), 0x80);
    EXPECT_EQ(to_lower(0xFF), 0xFF);
}

TEST(ascii, constexpr_evaluation)
{
    static_assert(is_ascii('A'), "A should be ascii");
    static_assert(!is_ascii(0x80), "0x80 should not be ascii");
    static_assert(is_alpha('z'), "z should be alpha");
    static_assert(is_digit('5'), "5 should be digit");
    static_assert(is_hexdigit('f'), "f should be hexdigit");
    static_assert(is_control(0x7F), "DEL should be control");
    static_assert(is_space('\r'), "CR should be space");
    static_assert(is_punct('@'), "@ should be punct");
    static_assert(is_graph('!'), "! should be graph");
    static_assert(is_printable(' '), "space should be printable");
    static_assert(to_upper('k') == 'K', "to_upper('k') should be 'K'");
    static_assert(to_lower('M') == 'm', "to_lower('M') should be 'm'");

    SUCCEED();
}
