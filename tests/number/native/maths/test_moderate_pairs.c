/**
 * @file test_moderate_pairs.c
 * @brief Native complete-bit paired circular and hyperbolic checks using persisted source captures.
 *
 * Original fractions and decimal captures are checked against independent canonical ratios. Both
 * owning answers survive a temporary scope and retain all result bits and signed zeros across four
 * host modes. Ordinary tests read independently widened reference fixtures without reference libraries,
 * database creation or changes to the original input identities, precision groups or source values.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows, *answers;
static uint64_t *expected_words[2][2][2];
static test_root_dyadic_t expected[2][2][2];
static char *pending_text[4];
static number_t pending_answers[2];
static size_t saved_precision, selected_precision;
static unsigned selected_identity;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};

static char *keep_text(char *text, unsigned slot)
{
    free(pending_text[slot]);
    pending_text[slot] = text;
    return text;
}

static void release_expected(void)
{
    for (unsigned family = 0; family < 2; ++family)
        for (unsigned result = 0; result < 2; ++result)
            for (unsigned component = 0; component < 2; ++component) {
                free(expected_words[family][result][component]);
                expected_words[family][result][component] = NULL;
            }
}

static bool setup_case(void)
{
    saved_precision = num_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    for (unsigned result = 0; result < 2; ++result)
        num_destroy(pending_answers + result);
    release_expected();
    for (unsigned slot = 0; slot < sizeof(pending_text) / sizeof(*pending_text); ++slot)
        keep_text(NULL, slot);
    int finalized_answers = sqlite3_finalize(answers), finalized_rows = sqlite3_finalize(rows);
    answers = rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized_answers == SQLITE_OK && finalized_rows == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release paired fixtures and restore caller numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void check_source(number_t source, unsigned first)
{
    number_t numerator = {0}, denominator = {0};
    TEST_ASSERT_TRUE(number_real_fraction_parts(source, &numerator, &denominator), "complete original coordinate ratio");
    char *top = keep_text(num_to_c_string(numerator), 2);
    char *bottom = keep_text(num_to_c_string(denominator), 3);
    const char *wanted_top = (const char *)sqlite3_column_text(rows, first);
    const char *wanted_bottom = (const char *)sqlite3_column_text(rows, first + 1);
    TEST_ASSERT_TRUE(top && bottom && wanted_top && wanted_bottom &&
            !strcmp(top, wanted_top) && !strcmp(bottom, wanted_bottom), "independently captured exact source coordinate");
    num_destroy(&numerator);
    num_destroy(&denominator);
}

static void load_answers(unsigned identity, size_t precision)
{
    release_expected();
    TEST_ASSERT_TRUE(sqlite3_reset(answers) == SQLITE_OK && sqlite3_bind_int64(answers, 1, identity) == SQLITE_OK,
            "select every stored paired answer for the original identity");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(answers)) == SQLITE_ROW) {
        unsigned family = count / 4, result = count / 2 % 2, component = count % 2;
        TEST_ASSERT_TRUE(count < 8 && sqlite3_column_int(answers, 0) == (int)family &&
                sqlite3_column_int(answers, 1) == (int)result && sqlite3_column_int(answers, 2) == (int)component &&
                sqlite3_column_int64(answers, 3) == (sqlite3_int64)precision,
                "complete ordered original family, result, component and precision identities");
        TEST_ASSERT_TRUE(test_root_dyadic_load_hex(answers, 4, &expected_words[family][result][component],
                &expected[family][result][component]), "independently widened signed answer bits");
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 8, "all eight paired answer coordinates retained");
}

static void fixture(void)
{
    NUM_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary paired source lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    size_t precision = (size_t)sqlite3_column_int64(rows, 1);
    bool cartesian = sqlite3_column_type(rows, 3) != SQLITE_NULL;
    TEST_ASSERT_TRUE(identity && precision && !fesetround(FE_TONEAREST) && !num_set_default_prec_bits(precision),
            "retained source precision and capture rounding");
    number_t real = num_create_from_string((const char *)sqlite3_column_text(rows, 2));
    number_t imaginary = cartesian ? num_create_from_string((const char *)sqlite3_column_text(rows, 3)) : NUM_ZERO;
    number_t source = cartesian ? num_create_from_parts(real, imaginary) : num_clone(real);
    number_t original = num_clone(source);
    TEST_ASSERT_TRUE(num_is_valid(source) && num_is_valid(original), "original source and independent comparison copy");
    check_source(real, 4);
    check_source(imaginary, 6);
    char *before = keep_text(num_to_c_string(source), 0);
    TEST_ASSERT_TRUE(before != NULL, "complete original source snapshot");
    load_answers(identity, precision);
    for (unsigned family = 0; family < 2; ++family)
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding selection");
            num_scope_t *scope = num_scope_enter();
            TEST_ASSERT_TRUE(scope != NULL, "paired temporary lifetime scope");
            int status = family ? num_sinhcosh(source, pending_answers, pending_answers + 1) :
                                  num_sincos(source, pending_answers, pending_answers + 1);
            for (unsigned result = 0; result < 2; ++result)
                pending_answers[result] = num_scope_detach(pending_answers[result]);
            num_scope_leave(&scope);
            TEST_ASSERT_TRUE(!status, "both paired answers returned successfully");
            for (unsigned result = 0; result < 2; ++result) {
                number_t answer = pending_answers[result];
                TEST_ASSERT_TRUE(num_is_valid(answer) && num_get_prec_bits(answer) == precision,
                        "escaped physical answer precision");
                number_t parts[] = {num_real_part(answer), num_imag_part(answer)};
                for (unsigned component = 0; component < (cartesian ? 2u : 1u); ++component) {
                    bool matched = test_numeric_dyadic_matches(parts[component], precision,
                            expected[family][result][component]);
                    if (!matched)
                        fprintf(stderr, "Paired case=%u bits=%zu family=%u mode=%u result=%u component=%u errno=%d\n",
                                identity, precision, family, mode, result, component, errno);
                    TEST_ASSERT_TRUE(matched, "complete correctly rounded paired coordinate and signed zero");
                }
                num_destroy(parts);
                num_destroy(parts + 1);
                num_destroy(pending_answers + result);
            }
            char *after = keep_text(num_to_c_string(source), 1);
            TEST_ASSERT_TRUE(after && !strcmp(before, after) && num_eq(source, original), "source preservation");
            TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == precision,
                    "caller policy preservation");
        }
}

static void run_rows(void)
{
    const char *path = getenv("NUMBER_MODERATE_PAIR_DATABASE");
    const char *query = "SELECT c.id,c.bits,c.real_text,c.imaginary_text,r.numerator,r.denominator,i.numerator,i.denominator "
        "FROM paired_moderate_case c JOIN moderate_pair_source_expected r ON r.id=c.id AND r.component=0 "
        "JOIN moderate_pair_source_expected i ON i.id=c.id AND i.component=1 "
        "WHERE (?1=0 OR c.id=?1) AND (?2=0 OR c.bits=?2) ORDER BY c.id";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, selected_identity) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, (sqlite3_int64)selected_precision) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT family,result,component,bits,significand,scale,negative "
                    "FROM moderate_pair_expected WHERE id=?1 ORDER BY family,result,component", -1, &answers, NULL) == SQLITE_OK,
            "read-only original selection and independently captured paired answers");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture();
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count && (!selected_identity || count == 1),
            "complete nonempty original paired selection");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained paired-function identity"); }

/* Register each retained precision group and preserve indexed fixture and database selectors. */
int tests_main(void)
{
    static const struct {
        size_t precision;
        const char *name;
    } cases[] = {
        {31, "budget_31"},
        {32, "budget_32"},
        {33, "budget_33"},
        {52, "budget_52"},
        {53, "budget_53"},
        {54, "budget_54"},
        {64, "budget_64"},
        {65, "budget_65"},
        {80, "budget_80"},
        {89, "budget_89"},
        {90, "budget_90"},
        {91, "budget_91"},
        {95, "budget_95"},
        {96, "budget_96"},
        {105, "budget_105"},
        {106, "budget_106"},
        {107, "budget_107"},
        {127, "budget_127"},
        {128, "budget_128"},
        {160, "budget_160"},
        {192, "budget_192"},
        {256, "budget_256"},
        {511, "budget_511"},
        {512, "budget_512"},
        {513, "budget_513"},
        {1024, "budget_1024"},
    };
    const char *choice = getenv("NUMBER_MODERATE_PAIR_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    TEST_SECTION("Native complete-bit circular and hyperbolic pairs");
    if (choice && (!*choice || *end || requested > UINT_MAX))
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number,paired,isolated");
    else if (requested) {
        selected_identity = (unsigned)requested;
        selected_precision = 0;
        TEST_RUN_IN_GROUP(run_rows, tests, "number,paired,isolated");
    } else
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            selected_identity = 0;
            selected_precision = cases[i].precision;
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number,paired", run_rows);
        }
    return TEST_EXIT_CODE();
}
