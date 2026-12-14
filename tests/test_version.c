/* Version macros must agree with project(VERSION) in CMakeLists.txt (passed in as definitions). */
#include <ishidatami/confirm.h>
#include <ishidatami/ishidatami.h>
#include <ishidatami/list.h>

#include "ishidatami_test.h"

TEST(macros_match_project_version)
{
    IT_CHECK_EQ(ISHIDATAMI_VERSION_MAJOR, ISHIDATAMI_EXPECT_MAJOR);
    IT_CHECK_EQ(ISHIDATAMI_VERSION_MINOR, ISHIDATAMI_EXPECT_MINOR);
    IT_CHECK_EQ(ISHIDATAMI_VERSION_PATCH, ISHIDATAMI_EXPECT_PATCH);
}

TEST(macros_are_usable_in_constant_expressions)
{
    enum { v = ISHIDATAMI_VERSION_MAJOR * 10000 + ISHIDATAMI_VERSION_MINOR * 100 + ISHIDATAMI_VERSION_PATCH };

    IT_CHECK_EQ(v, ISHIDATAMI_EXPECT_MAJOR * 10000 + ISHIDATAMI_EXPECT_MINOR * 100 + ISHIDATAMI_EXPECT_PATCH);
}

TEST(upstream_headers_meet_the_minimum)
{
    /* Requires table: Chakai >= v0.2.0, Irodori >= v0.2.0 (truncate / pad / fit / degrade). */
    IT_CHECK(CHAKAI_VERSION_MAJOR > 0 || CHAKAI_VERSION_MINOR >= 2);
    IT_CHECK(IRODORI_VERSION_MAJOR > 0 || IRODORI_VERSION_MINOR >= 2);
}

TEST(error_codes_are_negative_and_distinct)
{
    IT_CHECK_EQ(ISHIDATAMI_OK, 0);
    IT_CHECK(ISHIDATAMI_ERR_ARG < 0 && ISHIDATAMI_ERR_BUFFER < 0 && ISHIDATAMI_ERR_STATE < 0);
    IT_CHECK(ISHIDATAMI_ERR_ARG != ISHIDATAMI_ERR_BUFFER);
    IT_CHECK(ISHIDATAMI_ERR_BUFFER != ISHIDATAMI_ERR_STATE);
    IT_CHECK(ISHIDATAMI_ERR_ARG != ISHIDATAMI_ERR_STATE);
}

TEST(limits_are_sane)
{
    IT_CHECK(ISHIDATAMI_MAX_VIEW_WIDTH >= 80 && ISHIDATAMI_MAX_VIEW_HEIGHT >= 24);
    IT_CHECK(ISHIDATAMI_LIST_MAX_ITEMS > 0);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(macros_match_project_version),
        IT_CASE(macros_are_usable_in_constant_expressions),
        IT_CASE(upstream_headers_meet_the_minimum),
        IT_CASE(error_codes_are_negative_and_distinct),
        IT_CASE(limits_are_sane),
    };
    return it_main("test_version", cases, sizeof cases / sizeof cases[0], argc, argv);
}
