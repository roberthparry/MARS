/**
 * @file number2_expint.c
 * @brief Owning scalar and Cartesian dispatch for Number2's native exponential integral.
 *
 * Numf owns original-source real evaluation; Numc owns independent Numr component captures and the
 * principal logarithmic continuation. Only a completed final owner is published into the ordinary
 * numerical scope. No external numerical engine supplies result digits or coefficients.
 */
#include <errno.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

typedef struct {
    numf_t *(*real)(const numr_t *source, size_t precision);
    numc_t *(*complex)(const numr_t *real, const numr_t *imaginary, size_t precision);
} evaluation_t;

enum { EXPINT_EI, EXPINT_E1 };

static const evaluation_t evaluations[] = {
    [EXPINT_EI] = {numf_expint,    numc_expint},
    [EXPINT_E1] = {numf_expint_e1, numc_expint_e1},
};

/* Real/Cartesian finite work keeps its borrowed component frame outside the discrete-limit entry. */
static __attribute__((noinline)) number2_t finite_expint_apply(const number2_t source, unsigned family,
                                                              size_t precision, const number2_backend_t *backend)
{
    if (backend->kind == NUMBER2_COMPLEX) {
        const numc_t *value = num2_payload(&source);
        return num2_complex_publish(evaluations[family].complex(numc_component(value, NUMC_REAL),
                                                numc_component(value, NUMC_IMAGINARY), precision));
    }
    numr_t real = num2_real_borrow(source);
    return num2_float_publish(evaluations[family].real(&real, precision));
}

static number2_t expint_apply(const number2_t source, unsigned family)
{
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend) {
        errno = EINVAL;
        return (number2_t){0};
    }
    size_t precision = num2_get_effective_prec_bits(source);
    number2_t limit = {0};
    int limited = num2_special_limit(source, family == EXPINT_EI ? NUM2_LIMIT_EI : NUM2_LIMIT_E1,
                                     precision, &limit);
    if (limited)
        return limited > 0 ? limit : (number2_t){0};
    return finite_expint_apply(source, family, precision, backend);
}

/* Storage dispatch preserves Cartesian representation and original exact or named component identities. */
number2_t num2_Ei(const number2_t source)
{
    return expint_apply(source, EXPINT_EI);
}

/* Preserve original components while choosing the shared real or Cartesian E1 coordinator. */
number2_t num2_E1(const number2_t source)
{
    return expint_apply(source, EXPINT_E1);
}

static numf_t *inverse_ei(const numr_t *source, size_t precision)
{
    return numf_expint_inverse(source, false, precision);
}

static numf_t *inverse_e1(const numr_t *source, size_t precision)
{
    return numf_expint_inverse(source, true, precision);
}

/* Transfer a real inverse into its original scalar or Cartesian representation without a public temporary. */
static number2_t inverse_axis_result(numf_t *value, bool cartesian)
{
    if (!value || !cartesian)
        return num2_float_publish(value);
    numr_t real = numr_take_float(&value), imaginary = num2_real_borrow(NUM2_ZERO);
    numc_t *result = numr_kind(&real) != NUMR_INVALID ? numc_take(&real, &imaginary) : NULL;
    numr_destroy(&real);
    numr_destroy(&imaginary);
    numf_free(value);
    return num2_complex_publish(result);
}

static number2_t inverse_apply(number2_t source, unsigned family)
{
    static numf_t *(*const functions[])(const numr_t *, size_t) = {
        inverse_ei, inverse_e1, numf_logint_inverse
    };
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend) {
        errno = EINVAL;
        return (number2_t){0};
    }
    bool cartesian = backend->kind == NUMBER2_COMPLEX;
    if (cartesian && !numc_is_real(num2_payload(&source))) {
        return num2_complex_publish(numc_expint_inverse(num2_payload(&source), family,
                                                        num2_get_effective_prec_bits(source)));
    }
    numr_t real = cartesian ? *numc_component(num2_payload(&source), NUMC_REAL) : num2_real_borrow(source);
    return inverse_axis_result(functions[family](&real, num2_get_effective_prec_bits(source)), cartesian);
}

/* Select Ei's positive real inverse without prematurely rounding exact or named targets. */
number2_t num2_invEi(number2_t source)
{
    return inverse_apply(source, 0);
}

/* Select E1's positive real inverse and let the owning real coordinator validate its target. */
number2_t num2_invE1(number2_t source)
{
    return inverse_apply(source, 1);
}

/* Preserve the original real target through Ei inversion and the final guarded exponential. */
number2_t num2_invLi(number2_t source)
{
    return inverse_apply(source, 2);
}
