/**
 * @file test_qfloat_gamma_family.c
 * @brief Double-double gamma-family regressions.
 *
 * Checks gamma, logarithmic gamma, digamma and inverse-gamma behaviour over supported inputs. These tests protect
 * specialised approximations and their domain handling.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include "test_qfloat.h"

static void test_qf_gamma(void);
static void test_qf_erf(void);
static void test_qf_erfc(void);
static void test_qf_erfinv(void);
static void test_qf_erfcinv(void);
static void test_qf_lgamma(void);
static void test_qf_digamma(void);
static void test_qf_gammainv(void);

static int qf_close_value(qfloat_t got, qfloat_t want, double tol)
{
    if (qf_eq(want, qf_from_double(0.0)))
        return qf_close(got, want, tol);
    return qf_close_rel(got, want, tol);
}

static void test_qf_hypot(void)
{
    printf(C_CYAN "TEST: qf_hypot\n" C_RESET);

    char buf[128], buf_ref[128];

    /* 1) Full-precision qfloat_t reference (safe magnitudes) */
    struct {
        const char *xs, *ys, *label;
    } precise[] = {
        {"1", "0", "hypot(1,0)"},
        {"0", "1", "hypot(0,1)"},
        {"3", "4", "hypot(3,4)"},
        {"-3", "4", "hypot(-3,4)"},
        {"3", "-4", "hypot(3,-4)"},
        {"-3", "-4", "hypot(-3,-4)"},

        {"1", "1e-30", "hypot(1,1e-30)"},
        {"1e-30", "1", "hypot(1e-30,1)"},

        {"1e100", "3e99", "hypot(1e100,3e99)"},
        {"5e-100", "7e-100", "hypot(5e-100,7e-100)"},
    };

    int Np = (int)(sizeof(precise) / sizeof(precise[0]));

    for (int i = 0; i < Np; i++) {
        qfloat_t x = qf_from_string(precise[i].xs);
        qfloat_t y = qf_from_string(precise[i].ys);

        qfloat_t got = qf_hypot(x, y);

        /* direct qfloat_t reference: sqrt(x*x + y*y) */
        qfloat_t xx = qf_mul(x, x);
        qfloat_t yy = qf_mul(y, y);
        qfloat_t sum = qf_add(xx, yy);
        qfloat_t ref = qf_sqrt(sum);

        test_qf_to_buffer(got, buf, sizeof(buf));
        test_qf_to_buffer(ref, buf_ref, sizeof(buf_ref));

        if (qf_close_rel(got, ref, 1e-31)) {
            printf("%s  OK: %s%s\n", C_GREEN, precise[i].label, C_RESET);
            printf("    got      = %s\n", buf);
            printf("    want = %s\n", buf_ref);
        } else {
            printf("%s  FAIL: %s%s  [%s:%d]\n", C_RED, precise[i].label, C_RESET, __FILE__, __LINE__);
            printf("    got      = %s\n", buf);
            printf("    want = %s\n", buf_ref);
            TEST_FAIL();
        }
    }

    /* symmetry (full precision) */
    {
        qfloat_t a = qf_from_double(1.2345);
        qfloat_t b = qf_from_double(9.8765);

        qfloat_t h1 = qf_hypot(a, b);
        qfloat_t h2 = qf_hypot(b, a);

        if (qf_close(h1, h2, 1e-32)) {
            printf("%s  OK: symmetry%s\n", C_GREEN, C_RESET);
        } else {
            printf("%s  FAIL: symmetry%s  [%s:%d]\n", C_RED, C_RESET, __FILE__, __LINE__);
            TEST_FAIL();
        }
    }

    /* Extreme magnitudes: test qf_hypot via double projection only */
    struct {
        double x, y;
        const char *label;
    } extreme[] = {
        {1e300, 1e300, "hypot(1e300,1e300)"},
        {1e300, 1e-300, "hypot(1e300,1e-300)"},
        {1e200, 1e200, "hypot(1e200,1e200)"},
        {1e200, 1e-200, "hypot(1e200,1e-200)"},
    };

    int Ne = (int)(sizeof(extreme) / sizeof(extreme[0]));

    for (int i = 0; i < Ne; i++) {
        double xd = extreme[i].x;
        double yd = extreme[i].y;

        qfloat_t x = qf_from_double(xd);
        qfloat_t y = qf_from_double(yd);

        qfloat_t hq = qf_hypot(x, y);
        double hq_d = qf_to_double(hq);
        double href = hypot(xd, yd);
        double err = hq_d - href;

        test_qf_to_buffer(hq, buf, sizeof(buf));

        if (fabs(err) <= 1e-15 * fabs(href)) {
            printf("%s  OK: %s%s\n", C_GREEN, extreme[i].label, C_RESET);
            printf("    got      = %s\n", buf);
            printf("    double   = %.17g\n", href);
            printf("    err      = %.3e\n", err);
        } else {
            printf("%s  FAIL: %s%s  [%s:%d]\n", C_RED, extreme[i].label, C_RESET, __FILE__, __LINE__);
            printf("    got      = %s\n", buf);
            printf("    double   = %.17g\n", href);
            printf("    err      = %.3e\n", err);
            TEST_FAIL();
        }
    }

    printf("\n");
}

void test_hypotenus(void)
{
    TEST_RUN_SUBTEST(test_qf_hypot, NULL);
}

void test_gamma_erf_erfc_erfinv_erfcinv_digamma(void)
{
    TEST_RUN_SUBTEST(test_qf_gamma, NULL);
    TEST_RUN_SUBTEST(test_qf_erf, NULL);
    TEST_RUN_SUBTEST(test_qf_erfc, NULL);
    TEST_RUN_SUBTEST(test_qf_erfinv, NULL);
    TEST_RUN_SUBTEST(test_qf_erfcinv, NULL);
    TEST_RUN_SUBTEST(test_qf_lgamma, NULL);
    TEST_RUN_SUBTEST(test_qf_digamma, NULL);
    TEST_RUN_SUBTEST(test_qf_gammainv, NULL);
    TEST_RUN_SUBTEST(test_qf_trigamma, NULL);
    TEST_RUN_SUBTEST(test_qf_tetragamma, NULL);
    TEST_RUN_SUBTEST(test_qf_polygamma, NULL);
    TEST_RUN_SUBTEST(test_qf_polylog, NULL);
}

static void test_qf_gamma(void)
{
    printf(C_CYAN "TEST: qf_gamma\n" C_RESET);

    char buf[256], buf_exp[256];

    /* ------------------------------------------------------------
       1. High-precision want values (fill these in yourself)
       ------------------------------------------------------------ */
    struct {
        const char *xs;       /* input x */
        const char *want; /* want gamma(x) as qfloat_t string */
        double tol;
    } tests[] = {

        /* Positive integers */
        {"1", "1", 1e-30},
        {"2", "1", 1e-30},
        {"3", "2", 1e-30},
        {"4", "6", 1e-30},
        {"5", "24", 1e-30},

        /* Half-integers */
        {"0.5", "1.7724538509055160272981674833411451827975494561", 1e-30},
        {"1.5", "0.8862269254527580136490837416705725913987747281", 1e-30},
        {"2.5", "1.3293403881791370204736256125058588870981620921", 1e-30},
        {"3.5", "3.3233509704478425511840640312646472177454052302", 1e-30},

        /* Positive non-integers */
        {"1.1", "0.9513507698668731836292487177265402192550578626", 1e-30},
        {"1.7", "0.9086387328532904499768198254069681324488988194", 1e-30},
        {"2.3", "1.1667119051981603450418814412029179385339943497", 1e-30},
        {"3.8", "4.694174205740423202501646023091891", 1e-30},
        {"4.2", "7.7566895357931776386947595830098952250022722531", 1e-30},
        {"7.1", "868.95685880064040628832030517751832751591170159", 1e-30},
        {"9.9", "289867.7038401094067839862075034651", 1e-30},

        /* Negative non-integers */
        {"-0.3", "-4.326851108825192618937237263842705392613803902", 1e-30},
        {"-0.7", "-4.273669982410843754732166451292739701589722893", 1e-30},
        {"-1.2", "4.850957140522097390151337242778876", 1e-30},
        {"-2.3", "-1.447107394255917263858607780549399796860803981", 1e-30},
        {"-3.8", "0.2996321345028458550807199167142564747437676221", 1e-30},

        /* End marker */
        {NULL, NULL, 0.0},
    };

    /* ------------------------------------------------------------
       2. Compare qf_gamma(x) against want
       ------------------------------------------------------------ */
    for (int i = 0; tests[i].xs != NULL; i++) {

        qfloat_t x = qf_from_string(tests[i].xs);
        qfloat_t got = qf_gamma(x);
        qfloat_t exp = qf_from_string(tests[i].want);

        test_qf_to_buffer(got, buf, sizeof(buf));
        test_qf_to_buffer(exp, buf_exp, sizeof(buf_exp));

        TEST_ASSERT_QFLOAT_CLOSE(got, exp);
        printf("%s  OK: gamma(%s)%s\n", C_GREEN, tests[i].xs, C_RESET);
        printf("    got      = %s\n", buf);
        printf("    want = %s\n", buf_exp);
    }

    /* ------------------------------------------------------------
       3. Poles (should be NaN)
       ------------------------------------------------------------ */
    const char *poles[] = {"0", "-1", "-2", "-3", "-4"};
    for (size_t i = 0; i < sizeof(poles) / sizeof(poles[0]); i++) {
        qfloat_t x = qf_from_string(poles[i]);
        qfloat_t g = qf_gamma(x);

        if (isnan(g.hi)) {
            printf("%s  OK: gamma(%s) is NaN%s\n", C_GREEN, poles[i], C_RESET);
        } else {
            test_qf_to_buffer(g, buf, sizeof(buf));
            printf("%s  FAIL: gamma(%s) should be NaN%s  [%s:%d]\n", C_RED, poles[i], C_RESET, __FILE__, __LINE__);
            printf("    got = %s\n", buf);
            TEST_FAIL();
        }
    }

    /* ------------------------------------------------------------
       4. Extreme magnitudes (should be NaN)
       ------------------------------------------------------------ */
    const char *extreme[] = {"1e300", "-1e300"};
    for (size_t i = 0; i < sizeof(extreme) / sizeof(extreme[0]); i++) {
        qfloat_t x = qf_from_string(extreme[i]);
        qfloat_t g = qf_gamma(x);

        if (isnan(g.hi)) {
            printf("%s  OK: gamma(%s) extreme -> NaN%s\n", C_GREEN, extreme[i], C_RESET);
        } else {
            test_qf_to_buffer(g, buf, sizeof(buf));
            printf("%s  FAIL: gamma(%s) should be NaN%s  [%s:%d]\n", C_RED, extreme[i], C_RESET, __FILE__, __LINE__);
            printf("    got = %s\n", buf);
            TEST_FAIL();
        }
    }

    printf("\n");
}

static void test_qf_erf(void)
{
    printf(C_CYAN "TEST: qf_erf\n" C_RESET);

    char buf[256], buf_exp[256];

    /* ------------------------------------------------------------
       1. Want values (fill these in yourself)
       ------------------------------------------------------------ */
    struct {
        const char *xs;       /* input x */
        const char *want; /* want erf(x) as qfloat_t string */
    } tests[] = {

        /* Basic values */
        {"0", "0"},
        {"0.5", "0.5204998778130465376827466538919645287364515758"},
        {"1.0", "0.8427007929497148693412206350826092592960669980"},
        {"1.2", "0.9103139782296353802384057757153736772278970560"},
        {"1.5", "0.9661051464753107270669762616459478586814104793"},
        {"2.0", "0.9953222650189527341620692563672529286108917970"},
        {"2.5", "0.9995930479825550410604357842600250872796513226"},
        {"3.0", "0.9999779095030014145586272238704176796201522929"},

        /* Negative values */
        {"-0.5", "-0.520499877813046537682746653891964528736451576"},
        {"-1.0", "-0.842700792949714869341220635082609259296066998"},
        {"-1.7", "-0.983790458590774563626242588121881213432720496"},
        {"-2.3", "-0.998856823402643348534652540619230859805851309"},
        {"-3.0", "-0.999977909503001414558627223870417679620152293"},

        /* Values near the cutoff (1.5) */
        {"1.49", "0.9648978648432042121029072375635501433975444954"},
        {"1.51", "0.9672767481287116359138259912486972279263387115"},

        /* Large but safe values */
        {"5.0", "0.9999999999984625402055719651498116565146166211"},
        {"-5.0", "-0.999999999998462540205571965149811656514616621"},

        /* extreme values */
        {"26.0", "1"},
        {"30.0", "1"},
        {"-30.0", "-1"},
        {"1e300", "1"},
        {"-1e300", "-1"},

        /* End marker */
        {NULL, NULL}};

    for (int i = 0; tests[i].xs != NULL; i++) {

        qfloat_t x = qf_from_string(tests[i].xs);
        qfloat_t got = qf_erf(x);
        qfloat_t exp = qf_from_string(tests[i].want);

        test_qf_to_buffer(got, buf, sizeof(buf));
        test_qf_to_buffer(exp, buf_exp, sizeof(buf_exp));

        TEST_ASSERT_QFLOAT_CLOSE(got, exp);
        printf("%s  OK: erf(%s)%s\n", C_GREEN, tests[i].xs, C_RESET);
        printf("    got      = %s\n", buf);
        printf("    want = %s\n", buf_exp);
    }

    printf("\n");
}

static void test_qf_erfc(void)
{
    printf(C_CYAN "TEST: qf_erfc\n" C_RESET);

    char buf[256], buf_exp[256];

    struct {
        const char *xs;       /* input x */
        const char *want; /* want erfc(x) as qfloat_t string */
    } tests[] = {

        /* Basic values */
        {"0", "1"},
        {"0.5", "0.47950012218695346231725334610803547"},
        {"1.0", "0.15729920705028513065877936491739074"},
        {"1.2", "0.089686021770364619761594224284626322"},
        {"1.5", "0.03389485352468927293302373835395015"},
        {"2.0", "0.004677734981047265837930743632739447"},
        {"2.5", "0.0004069520174449589395642157399749127203"},
        {"3.0", "0.00002209049699858544137277612958232037985"},

        /* Negative values */
        {"-0.5", "1.52049987781304653768274665389196453"},
        {"-1.0", "1.84270079294971486934122063508260926"},
        {"-1.7", "1.98379045859077456362624258812188121"},
        {"-2.3", "1.99885682340264334853465254061923086"},
        {"-3.0", "1.99997790950300141455862722387041768"},

        /* Values near the cutoff (1.5) */
        {"1.49", "0.03510213515679578789709276243649683"},
        {"1.51", "0.03272325187128836408617400875119170"},

        /* Larger but safe values */
        {"5.0", "1.53745979442803485018834348538337889e-12"},
        {"-5.0", "1.99999999999846254020557196514981166"},

        /* extreme values */
        {"26.0", "5.6631924088561428464757278969260925e-296"},
        {"30.0", "0"},
        {"-30.0", "2"},
        {"1e300", "0"},
        {"-1e300", "2"},

        /* End marker */
        {NULL, NULL}};

    for (int i = 0; tests[i].xs != NULL; i++) {

        qfloat_t x = qf_from_string(tests[i].xs);
        qfloat_t got = qf_erfc(x);
        qfloat_t exp = qf_from_string(tests[i].want);

        test_qf_to_buffer(got, buf, sizeof(buf));
        test_qf_to_buffer(exp, buf_exp, sizeof(buf_exp));

        TEST_ASSERT_QFLOAT_CLOSE(got, exp);
        printf("%s  OK: erfc(%s)%s\n", C_GREEN, tests[i].xs, C_RESET);
        printf("    got      = %s\n", buf);
        printf("    want = %s\n", buf_exp);
    }

    printf("\n");
}

static void test_qf_erfinv(void)
{
    printf(C_CYAN "TEST: qf_erfinv\n" C_RESET);

    char buf[256], buf_exp[256];

    /* Independent 2048-bit MPFR bisection references for the exact parsed native inputs. */
    struct {
        const char *xs;       /* input x */
        const char *want; /* inverse error-function reference */
        double acceptable_error;
    } tests[] = {

        /* Basic values */
        {"-0.9", "-1.1630871536766740867262542605629433680889397714380406281658831343939758787340843", 1e-30},
        {"-0.87", "-1.0706317121429474352146226654103187248020709845748630469183030868083632239452967", 1e-30},
        {"-0.85", "-1.0179024648320276436087299282450369629832240543357428728808155142545979612177195", 1e-30},
        {"-0.8", "-0.90619380243682322007116270309565790035637499424738912995722155131021627520607441", 1e-30},
        {"-0.7", "-0.73286907795921685221881746105800058307601409877642767423983982325612395177719483", 1e-30},
        {"-0.3", "-0.2724627147267543556219575985875634595932011932536003074659354836227807184813344", 1e-30},
        {"-0.1", "-0.088855990494257687015737250567791502317612941801624178405804402148662539992740054", 1e-30},
        {"0", "0", 1e-30},
        {"0.1", "0.088855990494257687015737250567791502317612941801624178405804402148662539992740054", 1e-30},
        {"0.3", "0.2724627147267543556219575985875634595932011932536003074659354836227807184813344", 1e-30},
        {"0.7", "0.73286907795921685221881746105800058307601409877642767423983982325612395177719483", 1e-30},
        {"0.8", "0.90619380243682322007116270309565790035637499424738912995722155131021627520607441", 1e-30},
        {"0.85", "1.0179024648320276436087299282450369629832240543357428728808155142545979612177195", 1e-30},
        {"0.87", "1.0706317121429474352146226654103187248020709845748630469183030868083632239452967", 1e-30},
        {"0.9", "1.1630871536766740867262542605629433680889397714380406281658831343939758787340843", 1e-30},

        /* Values near the cutoff */
        {"-0.9999999999", "-4.5728249673894852787410423623315410281838579947519319836891856390853621364138438", 1e-22},
        {"-0.99999999", "-4.0522372438713892052307738973092977340294173657352773038774043168168883820901107", 1e-24},
        {"-0.9999", "-2.7510639057120607961455131685406987644416992748302875028901845581643479295649565", 1e-30},
        {"0.9999", "2.7510639057120607961455131685406987644416992748302875028901845581643479295649565", 1e-30},
        {"0.99999999", "4.0522372438713892052307738973092977340294173657352773038774043168168883820901107", 1e-24},
        {"0.9999999999", "4.5728249673894852787410423623315410281838579947519319836891856390853621364138438", 1e-22},

        /* extreme values */
        {"1", "NAN", 0.0},
        {"-1", "NAN", 0.0},

        /* End marker */
        {NULL, NULL, 0.0}};

    for (int i = 0; tests[i].xs != NULL; i++) {

        qfloat_t x = qf_from_string(tests[i].xs);
        qfloat_t got = qf_erfinv(x);
        if (strcmp(tests[i].want, "NAN") == 0) {
            if (qf_isnan(got)) {
                printf("%s  OK: erfinv(%s)%s\n", C_GREEN, tests[i].xs, C_RESET);
            } else {
                printf("%s  FAIL: erfinv(%s)%s  [%s:%d]\n", C_RED, tests[i].xs, C_RESET, __FILE__, __LINE__);
                printf("    want = NAN\n");
                TEST_FAIL();
            }
            continue;
        } else {
            qfloat_t exp = qf_from_string(tests[i].want);

            test_qf_to_buffer(got, buf, sizeof(buf));
            test_qf_to_buffer(exp, buf_exp, sizeof(buf_exp));

            TEST_ASSERT_QFLOAT_CLOSE_TOL(got, exp, tests[i].acceptable_error);
            printf("%s  OK: erfinv(%s)%s\n", C_GREEN, tests[i].xs, C_RESET);
            printf("    got      = %s\n", buf);
            printf("    want = %s\n", buf_exp);
        }
    }

    printf("\n");
}

static void test_qf_erfcinv(void)
{
    printf(C_CYAN "TEST: qf_erfcinv\n" C_RESET);

    char buf[256], buf_exp[256];

    /* Independent 2048-bit MPFR bisection references for the exact parsed native inputs. */
    struct {
        const char *xs;       /* input x */
        const char *want; /* want erfcinv(x) as qfloat_t string */
        double acceptable_error;
    } tests[] = {

        /* Basic values */
        {"0.1", "1.1630871536766740867262542605629486498251807446430919069494293865497357394146629", 1e-30},
        {"0.13", "1.070631712142947435214622665410316576692399953197527437637012863096730266781441", 1e-30},
        {"0.15", "1.0179024648320276436087299282450331147714041337923703677502838077006784067438615", 1e-30},
        {"0.2", "0.90619380243682322007116270309566410822448984487092854434241863359569301188407716", 1e-30},
        {"0.3", "0.73286907795921685221881746105801927369570581376559356344680023951042480033169864", 1e-30},
        {"0.7", "0.27246271472675435562195759858757522496498755014066481056690601583506624469230645", 1e-30},
        {"0.9", "0.088855990494257687015737250567792878589809454459487805154925893319243489016268067", 1e-30},
        {"1", "0", 1e-30},
        {"1.1", "-0.088855990494257687015737250567787373501023403828033298158439928638939345327519212", 1e-30},
        {"1.3", "-0.2724627147267543556219575985875634595932011932536003074659354836227807184813344", 1e-30},
        {"1.7", "-0.73286907795921685221881746105800058307601409877642767423983982325612395177719483", 1e-30},
        {"1.8", "-0.90619380243682322007116270309565790035637499424738912995722155131021627520607441", 1e-30},
        {"1.85", "-1.0179024648320276436087299282450215701359443721622528523586886882198059079750277", 1e-30},
        {"1.87", "-1.0706317121429474352146226654103273172407551100842054840434639817537009801349787", 1e-30},
        {"1.9", "-1.1630871536766740867262542605628799872540480929774252827633281135864861647964027", 1e-30},

        /* Values near the cutoff */
        {"2e-10", "4.4981472895292597414585342562082281107200317289771630854037374583778527328033735", 1e-30},
        {"2e-8", "3.9682841357833348003564647404656111603173596000505868146911818581525607854343443", 1e-30},
        {"2e-4", "2.629741776210272920620350592795100227634005030297449742915011799627314919882874", 1e-30},
        {"1.9998", "-2.6297417762102729206203505927930387317902722579781143621918439177182083098248486", 1e-30},
        {"1.99999998", "-3.9682841357833348003564647482219743578623354117793102573824776753453173786411016", 1e-23},
        {"1.9999999998", "-4.4981472895292597414585329245930292481201963157250175572665975349275468179751828", 1e-21},

        /* extreme values */
        {"0", "POSINF", 0.0},
        {"2", "NEGINF", 0.0},

        /* End marker */
        {NULL, NULL, 0.0}};

    for (int i = 0; tests[i].xs != NULL; i++) {

        qfloat_t x = qf_from_string(tests[i].xs);
        qfloat_t got = qf_erfcinv(x);

        /* Handle infinities */
        if (strcmp(tests[i].want, "POSINF") == 0) {
            if (qf_isposinf(got)) {
                printf("%s  OK: erfcinv(%s)%s\n", C_GREEN, tests[i].xs, C_RESET);
            } else {
                printf("%s  FAIL: erfcinv(%s)%s  [%s:%d]\n", C_RED, tests[i].xs, C_RESET, __FILE__, __LINE__);
                printf("    want = +INF\n");
                TEST_FAIL();
            }
            continue;
        }

        if (strcmp(tests[i].want, "NEGINF") == 0) {
            if (qf_isneginf(got)) {
                printf("%s  OK: erfcinv(%s)%s\n", C_GREEN, tests[i].xs, C_RESET);
            } else {
                printf("%s  FAIL: erfcinv(%s)%s  [%s:%d]\n", C_RED, tests[i].xs, C_RESET, __FILE__, __LINE__);
                printf("    want = -INF\n");
                TEST_FAIL();
            }
            continue;
        }

        /* Normal numeric case */
        qfloat_t exp = qf_from_string(tests[i].want);

        test_qf_to_buffer(got, buf, sizeof(buf));
        test_qf_to_buffer(exp, buf_exp, sizeof(buf_exp));

        TEST_ASSERT_QFLOAT_CLOSE_TOL(got, exp, tests[i].acceptable_error);
        printf("%s  OK: erfcinv(%s)%s\n", C_GREEN, tests[i].xs, C_RESET);
        printf("    got      = %s\n", buf);
        printf("    want = %s\n", buf_exp);
    }

    printf("\n");
}

static void test_qf_lgamma(void)
{
    printf(C_CYAN "TEST: qf_lgamma\n" C_RESET);

    char buf[256], buf_exp[256];

    struct {
        const char *xs;
        const char *want;
        double acceptable_error;
    } tests[] = {

        /* Basic values */
        {"0.5", "0.572364942924700087071713675676529", 1e-30},
        {"1", "0", 1e-32},
        {"2", "0", 1e-32},
        {"3", "0.693147180559945309417232121458176", 1e-30},
        {"4", "1.79175946922805500081247735838070", 1e-30},

        /* Non-integers */
        {"1.5", "-0.120782237635245222345518445781647", 1e-30},
        {"2.5", "0.284682870472919159632494669682701", 1e-30},

        /* Larger x */
        {"4.5", "2.4537365708424422205041425034357162", 1e-30},
        {"5.5", "3.957813967618716293877400855822591", 1e-30},
        {"6.5", "5.6625620598571415285221123123295437", 1e-30},
        {"7.5", "7.5343642367587329551583676324366858", 1e-30},
        {"8.0", "8.5251613610654143001655310363471251", 1e-30},
        {"9.0", "10.6046029027452502284172274007216548", 1e-30},
        {"10", "12.8018274800814696112077178745667", 1e-30},
        {"12", "17.5023078458738858392876529072162", 1e-30},
        {"14", "22.5521638531234228855708498286204", 1e-30},
        {"16", "27.899271383840891566089439263670467", 1e-30},
        {"18", "33.505073450136888884007902367376300", 1e-30},
        {"20", "39.3398841871994940362246523945670", 1e-30},

        /* Poles */
        {"0", "NAN", 0.0},
        {"-1", "NAN", 0.0},
        {"-2", "NAN", 0.0},

        {NULL, NULL, 0.0}};

    for (int i = 0; tests[i].xs != NULL; i++) {

        qfloat_t x = qf_from_string(tests[i].xs);
        qfloat_t got = qf_lgamma(x);

        if (strcmp(tests[i].want, "NAN") == 0) {
            if (qf_isnan(got)) {
                printf(C_GREEN "  OK: lgamma(%s)\n" C_RESET, tests[i].xs);
            } else {
                printf(C_RED "  FAIL: lgamma(%s)  [%s:%d]\n" C_RESET, tests[i].xs, __FILE__, __LINE__);
                printf("    want = NAN\n");
                test_qf_to_buffer(got, buf, sizeof(buf));
                printf("    got      = %s\n", buf);
                TEST_FAIL();
            }
            continue;
        }

        qfloat_t exp = qf_from_string(tests[i].want);

        test_qf_to_buffer(got, buf, sizeof(buf));
        test_qf_to_buffer(exp, buf_exp, sizeof(buf_exp));

        if (qf_close_value(got, exp, tests[i].acceptable_error)) {
            printf(C_GREEN "  OK: lgamma(%s)\n" C_RESET, tests[i].xs);
        } else {
            printf(C_RED "  FAIL: lgamma(%s)  [%s:%d]\n" C_RESET, tests[i].xs, __FILE__, __LINE__);
            TEST_FAIL();
        }

        printf("    got      = %s\n", buf);
        printf("    want = %s\n", buf_exp);
    }

    printf("\n");
}

static void test_qf_digamma(void)
{
    printf(C_CYAN "TEST: qf_digamma\n" C_RESET);

    char buf[256], buf_exp[256];

    struct {
        const char *xs;
        const char *want;
        double acceptable_error;
    } tests[] = {

        /* Known values */
        {"1", "-0.577215664901532860606512090082402", 1e-30},
        {"2", "0.422784335098467139393487909917598", 1e-30},
        {"3", "0.922784335098467139393487909917598", 1e-30},
        {"4", "1.25611766843180047272682124325093", 1e-30},

        /* Non-integers */
        {"1.5", "0.036489973978576520559023667001244", 1e-30},
        {"2.5", "0.703156640645243187225690333667911", 1e-30},

        /* Larger x */
        {"4.5", "1.388870926359528901511404619382172", 1e-30},
        {"5.5", "1.611093148581751123733626841604400", 1e-30},
        {"6.5", "1.792911330399932941915445023422581", 1e-30},
        {"7.5", "1.946757484246086788069291177268746", 1e-30},
        {"8.0", "2.015641477955609996536345052774742", 1e-30},
        {"9.0", "2.140641477955609996536345052774718", 1e-30},
        {"10", "2.251752589066721107647456163885856", 1e-30},
        {"12", "2.442661679975812016738365254794945", 1e-30},
        {"14", "2.602918090232222273148621665051354", 1e-30},
        {"16", "2.741013328327460368386716903146574", 1e-30},
        {"18", "2.862336857739225074269069844323042", 1e-30},
        {"20", "2.970523992242149050877256978825989", 1e-30},

        /* Poles */
        {"0", "NAN", 0.0},
        {"-1", "NAN", 0.0},
        {"-2", "NAN", 0.0},

        {NULL, NULL, 0.0}};

    for (int i = 0; tests[i].xs != NULL; i++) {

        qfloat_t x = qf_from_string(tests[i].xs);
        qfloat_t got = qf_digamma(x);

        if (strcmp(tests[i].want, "NAN") == 0) {
            if (qf_isnan(got)) {
                printf(C_GREEN "  OK: digamma(%s)\n" C_RESET, tests[i].xs);
            } else {
                printf(C_RED "  FAIL: digamma(%s)  [%s:%d]\n" C_RESET, tests[i].xs, __FILE__, __LINE__);
                printf("    want = NAN\n");
                test_qf_to_buffer(got, buf, sizeof(buf));
                printf("    got      = %s\n", buf);
                TEST_FAIL();
            }
            continue;
        }

        qfloat_t exp = qf_from_string(tests[i].want);

        test_qf_to_buffer(got, buf, sizeof(buf));
        test_qf_to_buffer(exp, buf_exp, sizeof(buf_exp));

        if (qf_close_value(got, exp, tests[i].acceptable_error)) {
            printf(C_GREEN "  OK: digamma(%s)\n" C_RESET, tests[i].xs);
        } else {
            printf(C_RED "  FAIL: digamma(%s)  [%s:%d]\n" C_RESET, tests[i].xs, __FILE__, __LINE__);
            TEST_FAIL();
        }

        printf("    got      = %s\n", buf);
        printf("    want = %s\n", buf_exp);
    }

    printf("\n");
}

static void test_qf_gammainv(void)
{
    printf(C_CYAN "TEST: qf_gammainv\n" C_RESET);

    char buf[256], buf_exp[256];

    struct {
        const char *xs;
        double acceptable_error;
    } tests[] = {

        {"1", 1e-30},   {"3", 1e-30},  {"4", 1e-30},  {"5", 1e-30},  {"7", 1e-30},  {"9", 1e-30},
        {"9.5", 1e-30}, {"10", 1e-30}, {"12", 1e-30}, {"15", 1e-30}, {"20", 1e-30},

        {NULL, 0.0}};

    for (int i = 0; tests[i].xs != NULL; i++) {

        qfloat_t x = qf_from_string(tests[i].xs);
        qfloat_t y = qf_gamma(x);
        qfloat_t got = qf_gammainv(y);

        qfloat_t exp = qf_eq(x, QF_ONE) ? QF_TWO : x;

        test_qf_to_buffer(got, buf, sizeof(buf));
        test_qf_to_buffer(exp, buf_exp, sizeof(buf_exp));

        if (qf_close_value(got, exp, tests[i].acceptable_error)) {
            printf(C_GREEN "  OK: gammainv(gamma(%s))\n" C_RESET, tests[i].xs);
        } else {
            printf(C_RED "  FAIL: gammainv(%s)  [%s:%d]\n" C_RESET, tests[i].xs, __FILE__, __LINE__);
            TEST_FAIL();
        }

        printf("    got      = %s\n", buf);
        printf("    want = %s\n", buf_exp);
    }

    printf("\n");
}
