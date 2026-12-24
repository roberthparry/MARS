/**
 * @file number2_special_limits.c
 * @brief Discrete poles and non-finite limits for error, Gaussian, Gamma, zeta and integral families.
 *
 * The dense family/source table separates mathematical limits from finite approximation kernels.
 * Original exact integers and ordinary dyadics identify endpoints; regenerating named identities
 * never become poles merely because a short snapshot resembles an integer. Cartesian real axes
 * retain their representation and derivative-signed imaginary zeros. No reference digits are used.
 */
#include <errno.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

typedef enum {
    LIMIT_NONE, LIMIT_ZERO, LIMIT_NEG_ZERO, LIMIT_ONE, LIMIT_NEG_ONE, LIMIT_TWO,
    LIMIT_INF, LIMIT_NEG_INF, LIMIT_NAN
} result_kind_t;

static const result_kind_t limits[NUM2_LIMIT_COUNT][NUMF_ENDPOINT_COUNT] = {
    /* Sources: zero, minus one, one, two, minus infinity, infinity, NaN. */
    [NUM2_LIMIT_ERF]     = {0,              0,             0,             0,             LIMIT_NEG_ONE,  LIMIT_ONE,  LIMIT_NAN},
    [NUM2_LIMIT_ERFC]    = {0,              0,             0,             0,             LIMIT_TWO,      LIMIT_ZERO, LIMIT_NAN},
    [NUM2_LIMIT_ERFINV]  = {0,              LIMIT_NEG_INF, LIMIT_INF,     0,             0,              0,          LIMIT_NAN},
    [NUM2_LIMIT_ERFCINV] = {LIMIT_INF,      0,             LIMIT_ZERO,    LIMIT_NEG_INF, 0,              0,          LIMIT_NAN},
    [NUM2_LIMIT_EI]      = {LIMIT_NEG_INF,  0,             0,             0,             LIMIT_NEG_ZERO, LIMIT_INF,  LIMIT_NAN},
    [NUM2_LIMIT_E1]      = {LIMIT_INF,      0,             0,             0,             LIMIT_NEG_INF,  LIMIT_ZERO, LIMIT_NAN},
    [NUM2_LIMIT_LI]      = {LIMIT_NEG_ZERO, 0,             LIMIT_NEG_INF, 0,             0,              LIMIT_INF,  LIMIT_NAN},
    [NUM2_LIMIT_NORMAL_CDF]       = {0,         0, 0, 0, LIMIT_ZERO,    LIMIT_ONE,     LIMIT_NAN},
    [NUM2_LIMIT_NORMAL_PDF]       = {0,         0, 0, 0, LIMIT_ZERO,    LIMIT_ZERO,    LIMIT_NAN},
    [NUM2_LIMIT_NORMAL_LOGPDF]    = {0,         0, 0, 0, LIMIT_NEG_INF, LIMIT_NEG_INF, LIMIT_NAN},
    [NUM2_LIMIT_NORMAL_PDFINV]    = {LIMIT_INF, 0, 0, 0, 0,             0,             LIMIT_NAN},
    [NUM2_LIMIT_NORMAL_LOGPDFINV] = {0,         0, 0, 0, LIMIT_INF,     0,             LIMIT_NAN},
    [NUM2_LIMIT_GAMMA]           = {0,         0, 0, 0, LIMIT_NAN,     LIMIT_INF,      LIMIT_NAN},
    [NUM2_LIMIT_LOGGAMMA]        = {0,         0, 0, 0, LIMIT_INF,     LIMIT_INF,      LIMIT_NAN},
    [NUM2_LIMIT_DIGAMMA]         = {0,         0, 0, 0, LIMIT_NAN,     LIMIT_INF,      LIMIT_NAN},
    [NUM2_LIMIT_TRIGAMMA]        = {0,         0, 0, 0, LIMIT_NAN,     LIMIT_ZERO,     LIMIT_NAN},
    [NUM2_LIMIT_TETRAGAMMA]      = {0,         0, 0, 0, LIMIT_NAN,     LIMIT_NEG_ZERO, LIMIT_NAN},
    [NUM2_LIMIT_GAMMA_INVERSE]   = {0,         0, 0, 0, LIMIT_NAN,     LIMIT_NAN,      LIMIT_NAN},
    [NUM2_LIMIT_ZETA]            = {0,         0, 0, 0, LIMIT_NAN,     LIMIT_ONE,      LIMIT_NAN},
    [NUM2_LIMIT_ZETA_DERIVATIVE] = {0,         0, 0, 0, LIMIT_NAN,     LIMIT_ZERO,     LIMIT_NAN},
};

/* These scalar conventions do not prescribe an analytic continuation from complex infinity. */
static const bool scalar_only[NUM2_LIMIT_COUNT] = {
    [NUM2_LIMIT_GAMMA]           = true,
    [NUM2_LIMIT_LOGGAMMA]        = true,
    [NUM2_LIMIT_DIGAMMA]         = true,
    [NUM2_LIMIT_TRIGAMMA]        = true,
    [NUM2_LIMIT_TETRAGAMMA]      = true,
    [NUM2_LIMIT_GAMMA_INVERSE]   = true,
    [NUM2_LIMIT_ZETA]            = true,
    [NUM2_LIMIT_ZETA_DERIVATIVE] = true,
};

/* Each mask is indexed by source sign plus twice the zero-endpoint flag, retaining branch-side zeros. */
static const unsigned char derivative_signs[NUM2_LIMIT_COUNT] = {
    [NUM2_LIMIT_ERF]              = 0x0,
    [NUM2_LIMIT_ERFC]             = 0xf,
    [NUM2_LIMIT_ERFINV]           = 0x0,
    [NUM2_LIMIT_ERFCINV]          = 0xf,
    [NUM2_LIMIT_EI]               = 0xa,
    [NUM2_LIMIT_E1]               = 0x5,
    [NUM2_LIMIT_LI]               = 0xc,
    [NUM2_LIMIT_NORMAL_CDF]       = 0x0,
    [NUM2_LIMIT_NORMAL_PDF]       = 0x5,
    [NUM2_LIMIT_NORMAL_LOGPDF]    = 0x5,
    [NUM2_LIMIT_NORMAL_PDFINV]    = 0xf,
    [NUM2_LIMIT_NORMAL_LOGPDFINV] = 0xf,
};

static const numf_literal_t recipes[] = {
    [LIMIT_ZERO]     = {0, NUMF_CLASS_FINITE,   false},
    [LIMIT_NEG_ZERO] = {0, NUMF_CLASS_FINITE,   true},
    [LIMIT_ONE]      = {1, NUMF_CLASS_FINITE,   false},
    [LIMIT_NEG_ONE]  = {1, NUMF_CLASS_FINITE,   true},
    [LIMIT_TWO]      = {2, NUMF_CLASS_FINITE,   false},
    [LIMIT_INF]      = {0, NUMF_CLASS_INFINITY, false},
    [LIMIT_NEG_INF]  = {0, NUMF_CLASS_INFINITY, true},
    [LIMIT_NAN]      = {0, NUMF_CLASS_NAN,      false},
};

static int source_kind(number2_t source, const numr_t *real)
{
    const numf_t *floating = numr_float_borrow(real);
    if (floating)
        return numf_endpoint_kind(floating);
    if (numr_kind(real) != NUMR_INTEGER)
        return NUMF_ENDPOINT_COUNT;
    if (numr_is_zero(real))
        return NUMF_ENDPOINT_ZERO;
    if (num2_eq(source, NUM2_ONE))
        return NUMF_ENDPOINT_ONE;
    if (num2_eq(source, NUM2_NEG_ONE))
        return NUMF_ENDPOINT_NEG_ONE;
    return num2_eq(source, NUM2_TWO) ? NUMF_ENDPOINT_TWO : NUMF_ENDPOINT_COUNT;
}

static int scalar_result(unsigned kind, num2_limit_family_t family, size_t precision, number2_t *result)
{
    result_kind_t value = kind == NUMF_ENDPOINT_COUNT ? LIMIT_NONE : limits[family][kind];
    if (!value)
        return 0;
    number2_t answer = num2_float_literal(recipes + value, precision);
    if (!num2_is_valid(answer))
        return -1;
    *result = answer;
    return 1;
}

/* Keep the Cartesian scratch frame away from the common scalar metadata-only entry. */
static __attribute__((noinline)) int structured_limit(number2_t source, const number2_backend_t *backend,
                                                      num2_limit_family_t family, size_t precision, number2_t *result)
{
    bool cartesian = backend->kind == NUMBER2_COMPLEX;
    if (cartesian && scalar_only[family])
        return 0;
    const numc_t *pair = cartesian ? num2_payload(&source) : NULL;
    if (pair && !numc_is_real(pair))
        return 0;
    numr_t real = pair ? *numc_component(pair, NUMC_REAL) : num2_real_borrow(source);
    int kind = source_kind(source, &real);
    if (!precision && kind != NUMF_ENDPOINT_COUNT && limits[family][kind])
        precision = num2_get_effective_prec_bits(source);
    if (!cartesian)
        return scalar_result(kind, family, precision, result);
    result_kind_t value = kind == NUMF_ENDPOINT_COUNT ? LIMIT_NONE : limits[family][kind];
    if (!value)
        return 0;
    numf_literal_t literals[2] = {{0, NUMF_CLASS_FINITE, false}, {0, NUMF_CLASS_FINITE, false}};
    literals[0] = recipes[value];
    bool imaginary_negative = numr_signbit(numc_component(pair, NUMC_IMAGINARY));
    unsigned column = numr_signbit(&real) + 2u * (kind == NUMF_ENDPOINT_ZERO);
    bool flip = (derivative_signs[family] >> column) & 1u;
    literals[1].negative = imaginary_negative != flip;
    if (kind == NUMF_ENDPOINT_NAN)
        literals[1] = literals[0];
    number2_t answer = num2_complex_publish(numc_literal_pair(literals, precision));
    if (!num2_is_valid(answer))
        return -1;
    *result = answer;
    return 1;
}

/* Publish only proved limits; every other source continues through its owning finite coordinator. */
int num2_special_limit(number2_t source, num2_limit_family_t family, size_t precision, number2_t *result)
{
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend || !result || family >= NUM2_LIMIT_COUNT) {
        errno = EINVAL;
        return -1;
    }
    if (backend->kind == NUMBER2_FLOAT) {
        const numf_t *value = num2_payload(&source);
        numf_endpoint_t kind = precision ? numf_endpoint_kind(value) : numf_endpoint_info(value, &precision);
        return scalar_result(kind, family, precision, result);
    }
    return structured_limit(source, backend, family, precision, result);
}
