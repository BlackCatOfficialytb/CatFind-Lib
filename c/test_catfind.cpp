/*
 * CatFind C++ conformance tests (exercises catfind.hpp overloads).
 */

#include "catfind.hpp"

#include <cstdio>
#include <vector>

static int checks = 0;
static int failures = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        checks++;                                                          \
        if (!(cond)) {                                                     \
            failures++;                                                    \
            std::printf("FAIL (%s:%d): %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                  \
    } while (0)

int main()
{
    using catfind::cat_lite;
    using catfind::cat_standard;
    using catfind::cat_adaptive;
    using catfind::cat_ultra;
    using catfind::cat_adv_cp;

    const std::vector<long long> six{ 1, 3, 5, 7, 9, 11 };
    const std::vector<long long> equal(3, 5);

    CHECK(cat_standard(six, 5) == 2);
    CHECK(cat_standard(six, 7) == 3);
    CHECK(cat_standard(six, 11) == 5);
    CHECK(cat_standard(six, 4) == catfind::NotFound);
    CHECK(cat_ultra(six, 1) == 0);
    CHECK(cat_ultra(six, 9) == 4);
    CHECK(cat_adaptive(six, 3) == 1);
    CHECK(cat_adv_cp(six, 11) == 5);
    CHECK(cat_lite(six, 1) == 0);

    /* all-equal array: no divide-by-zero, value found */
    CHECK(cat_standard(equal, 5) == 0);
    CHECK(cat_ultra(equal, 5) == 0);
    CHECK(cat_adaptive(equal, 5) == 0);
    CHECK(cat_standard(equal, 4) == catfind::NotFound);

    std::vector<long long> exponential;
    for (long long i = 0; i <= 40; i++)
        exponential.push_back(1LL << i);
    CHECK(cat_standard(exponential, 1LL << 40) == 40);
    CHECK(cat_standard(exponential, 1LL << 20) == 20);
    CHECK(cat_standard(exponential, 3) == catfind::NotFound);
    CHECK(cat_adaptive(exponential, 1LL << 33) == 33);
    CHECK(cat_ultra(exponential, 1LL << 39) == 39);
    CHECK(cat_adv_cp(exponential, 1LL << 7) == 7);

    /* string support via string_view + defaults */
    CHECK(catfind::string_cat_standard("catfind", 't') == 6);
    CHECK(catfind::string_cat_standard("catfind", 'c') == 1);
    CHECK(catfind::string_cat_standard("catfind", 'z') == catfind::NotFound);
    CHECK(catfind::string_cat_ultra("catfind", 't') == 6);
    CHECK(catfind::string_cat_standard("hello world", 'w') == 10);
    CHECK(catfind::string_cat_standard("hello world", 'w', 0, 5) == catfind::NotFound);
    CHECK(catfind::string_cat_standard("abcdef", 'c', 0, -3) == 2);
    {
        static const char ctrl_bytes[] = { 'a', 'b', '\x01', 'c' };
        std::string_view ctrl(ctrl_bytes, 4);
        CHECK(catfind::string_cat_standard(ctrl, '\x01') == catfind::InvalidInput);
        CHECK(catfind::string_cat_standard(ctrl, '\x01', 0, -1, true) == 0);
        CHECK(catfind::string_cat_standard("catfind", '\x01') == catfind::NotFound);
    }
    CHECK(catfind::string_cat_standard("", 'a') == catfind::NotFound);
    CHECK(catfind::string_cat_lite("catfind", 'f') == 3);
    CHECK(catfind::string_cat_adv_cp("catfind", 'i') == 4);

    if (failures) {
        std::printf("%d/%d checks FAILED\n", failures, checks);
        return 1;
    }
    std::printf("PASS c++: %d checks\n", checks);
    return 0;
}
