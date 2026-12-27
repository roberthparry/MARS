# `qcomplex_t`

`qcomplex_t` is a double-double complex number with `qfloat_t` real and imaginary parts, providing approximately 106 bits of precision (~31–32 decimal digits) across the full complex plane.

`qc_round(z)` rounds the real and imaginary components independently to their
nearest integers, with exact halves away from zero. This is component-wise
rounding, not rounding the magnitude; each component follows `qf_round`.

`qc_roundn(z, int n)` rounds each component to decimal places, and
`qc_rounds(z, unsigned int n)` rounds each component to significant decimal digits.
The latter rejects zero digits with NaN components. These follow the corresponding
qfloat functions, not the magnitude or phase of the complex number.

## Implementation organisation


The implementation groups Bessel J/I/K/Y, Lommel s and Struve H/L adapters in
`src/qcomplex/qcomplex_cylindrical.c` and polynomial and signal functions in
`qcomplex_special.c`. These groups preserve the existing conversions, branch
behaviour and numeric-scope cleanup. Core value operations, constants and
larger mathematical algorithms remain separate. Error-function adapters use
`qcomplex_error.c` and the checked native number-layer evaluator.
All four Appell entry points live in `src/qcomplex/qcomplex_appell.c`; F₁ delegates to
the complex two-variable Lauricella F_D implementation, while F₂–F₄ use the native Appell series.

Circular and hyperbolic functions share their real sine/cosine and exponential
factors. Tangent and cotangent evaluate both components of their ratios together;
digamma and tetragamma reflection formulas reuse the same paired evaluations.
Polar construction, complex exponentials and polar parsing also
share trigonometric argument reduction. Sharing preserves the arithmetic within
each component and the existing branch conventions; the underlying real-kernel
optimisations are described in the [qfloat guide](qfloat.md).
The real factors now share one exponential or a cancellation-free small increment, benefiting complex circular
and hyperbolic functions as well as their paired evaluations. Large finite factors near the real overflow
boundary use a half-exponential so that representable sine and cosine components remain available.

Principal square roots use scaled Cartesian arithmetic, avoiding angle evaluation and trigonometry.
Power-of-two scaling protects the magnitude calculation, and independent scaling of the smaller root component
preserves representable results even when the input components differ greatly in size. Signed imaginary zero
selects the corresponding side of the negative-real branch cut. The components retain fixed double-double
precision, with underflow where a resulting component is too small for its stored doubles.

Special-function kernels apply real coefficients directly to the two complex coordinates, avoiding the zero
cross-products and additions of a full complex multiplication. Machine-double coefficients use the specialised
real-by-double product. Gamma, polygamma, zeta, Lambert W, normal-distribution and sinc calculations share these
private scaling helpers; Clausen calculations also share the specialised complex square.

Complex arguments share the real inverse tangent's directly indexed anchors and short reduced polynomial.
Their quadrant calculation uses a bounded coordinate ratio, avoiding overflow when the coordinates differ
greatly in magnitude. Complex logarithms, powers and inverse circular functions reuse this phase calculation;
their existing branch conventions remain in place.

The real logarithmic factors use thirteen directly indexed anchors and a ten-coefficient reduced series.
This also benefits complex powers, roots and inverse hyperbolic functions without changing their branch rules.
Real inverse hyperbolic sine inputs, real inverse hyperbolic cosine inputs at least one, and real inverse
hyperbolic tangent inputs strictly between minus one and one share their stable scalar kernels directly.
Other arguments retain the principal complex formulas.

Riemann and Hurwitz zeta kernels also use direct integer powers for exact real orders from −128 to 128.
Exponent derivatives still evaluate the required principal logarithms. Non-integral and non-real orders use
the logarithmic power path, preserving their branch conventions.

Complex squares use two real products: `(re-im)*(re+im)` retains close differences in the real part, while
doubling the smaller component before the imaginary product avoids premature underflow. A shared internal
binary-power kernel uses these squares for integer powers, polygamma and Lambert calculations, beginning
with the first selected power rather than multiplying by an initial one.
Integer powers omit the unused final square and safely form the magnitude of
`INT_MIN`. General powers select that path only for exactly integral real exponents in the native `int` range.
Fractional low components are retained; larger real integer powers of real bases keep their real branch without
an out-of-range integer conversion. The shared real quotient correction also benefits complex division and the
functions built on it. The logarithm's existing near-axis threshold is stored in native
double-double form instead of being parsed from text during evaluation.
Implicit imaginary coefficients use native zero and unit values rather than
manufactured numeric strings. Complex output forwards resolved formatting options
to the real formatter without constructing another format string. Accepted input
forms, component signs and output conventions are preserved.
With `qcomplex-t.h` included, the [format module](format.md) accepts `FMT(complex_value)` with native defaults
or component-wise `f`/`e`/`g` presentation. Decimal modes round exact stored
components without narrowing; native zero and unit conventions still apply.
Use `fmt_arg_qcomplex()` for an explicit binding. No additional formatting
header or runtime registration is needed. Capturing allocates no memory;
the immutable module-owned adapter validates presentations and preserves native
rendering and borrowing rules.

## Signal functions

`qc_sinc` is the entire complex continuation of normalised sinc, with value one
at zero. `qc_step`, `qc_rect`, `qc_tri` and `qc_circ` follow the
[real signal definitions](expression.md#signal-functions-and-distributions)
and return NaN for non-real arguments; they are not applied separately to the
real and imaginary components.

`qc_sgn(z)` returns `z/abs(z)` for finite nonzero values, preserving direction
with unit magnitude, and zero for zero. Purely real values retain their -1,
zero or +1 convention, including signed infinities. Purely imaginary values
give `i` or `-i`. Scaling avoids overflow in the intermediate magnitude.
NaN inputs and non-real infinities return complex NaN.

README signum example:

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"

int main(void)
{
    qcomplex_t sign = qc_sgn(qc_make(QF_NEG_ONE, QF_ZERO));
    fmt_print("sgn(-1 + 0i) = {real:.0f} + {imaginary:.0f}i\n",
        FMT(real, qf_to_double(qc_real(sign))),
        FMT(imaginary, qf_to_double(qc_imag(sign))));
    qcomplex_t direction = qc_sgn(qc_make(qf_from_double(3), qf_from_double(4)));
    fmt_print("sgn(3 + 4i) = {direction:.1q}\n", FMT(direction));
    return 0;
}
```

Output:

```text
sgn(-1 + 0i) = -1 + 0i
sgn(3 + 4i) = 0.6 + 0.8i
```

README example:

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"

int main(void)
{
    qcomplex_t value = qc_sinc(qc_make(QF_ZERO, QF_ZERO));
    fmt_print("sinc(0) = {real:.0f} + {imaginary:.0f}i\n",
        FMT(real, qf_to_double(qc_real(value))),
        FMT(imaginary, qf_to_double(qc_imag(value))));
    return 0;
}
```

Output:

```text
sinc(0) = 1 + 0i
```

## Representation

```c
typedef struct {
    qfloat_t re;  /* real part */
    qfloat_t im;  /* imaginary part */
} qcomplex_t;
```

In day-to-day code, prefer the semantic helpers:

- `qc_real(z)` for the real component
- `qc_imag(z)` for the imaginary component

That keeps call sites aligned with the public API even though `qcomplex_t`
currently remains a transparent by-value struct.

## Capabilities

- ~106 bits of precision (~31–32 decimal digits)
- arithmetic: add, subtract, multiply, divide, negate, conjugate
- magnitude and argument
- elementary functions: exp, natural logarithm, common logarithm, pow, sqrt
- trigonometric, versine/haversine, and hyperbolic functions (and their inverses)
- special functions: erf, gamma, polygamma, beta, Lambert W, incomplete gamma,
  exponential integrals, polylogarithms, generalised hypergeometric pFq,
  Lauricella F_D, Appell F₁, Bessel J/Y/I/K, Struve H/L, Riemann and Hurwitz zeta, and the normal
  distribution
- polar form conversion
- parsing from string
- printf-style formatting and printing

## Constants

Common real constants are also available on the real axis, including
`QC_PI`, `QC_E`, `QC_LN2`, `QC_LN10`, `QC_SQRT2`, and `QC_LN_2PI`.

## Example

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"
#include "qfloat-t.h"

int main(void) {
    /* Euler's identity: exp(iπ) + 1 = 0 */
    qcomplex_t z   = qc_make(qf_from_double(0.0), QF_PI);
    qcomplex_t r   = qc_add(qc_exp(z), qc_make(qf_from_double(1.0), qf_from_double(0.0)));
    qfloat_t real  = qc_real(r);
    qfloat_t imag  = qc_imag(r);

    fmt_print("exp(iπ) + 1 = {r:.34q}\n", FMT(r));
    fmt_print("real part    = {real:.34q}\n", FMT(real));
    fmt_print("imag part    = {imag:.34q}\n", FMT(imag));
    return 0;
}
```

```text
exp(iπ) + 1 = 0
real part    = 0
imag part    = 0
```

---

## API Reference

All declarations are in `include/qcomplex-t.h`.

### Construction

- `qcomplex_t qc_make(qfloat_t re, qfloat_t im)` — construct from real and imaginary parts (inline).

### Component Access

- `qfloat_t qc_real(qcomplex_t z)` — return the real component.
- `qfloat_t qc_imag(qcomplex_t z)` — return the imaginary component.

### Basic Arithmetic

| Function | Description |
|---|---|
| `qc_add(a, b)` | `a + b` |
| `qc_sub(a, b)` | `a - b` |
| `qc_mul(a, b)` | `a * b` |
| `qc_div(a, b)` | `a / b` |
| `qc_neg(a)` | `-a` |
| `qc_conj(a)` | complex conjugate `re - i*im` |
| `qc_conjugate(a)` | long-form alias of `qc_conj(a)` |

`qc_div(QC_ONE, z)` uses a specialised reciprocal kernel, also shared by reciprocal circular and hyperbolic
functions, polygamma recurrences and other special-function kernels. It omits the zero cross-products of a
general quotient. Extreme finite denominators are scaled by a power of two before forming their squared norm,
so representable reciprocals survive intermediate overflow and underflow. A zero denominator returns NaN;
result coordinates can still underflow or overflow at the native exponent limits.

Internal divisions by known real scalars divide the coordinates directly, without squaring the divisor or
forming complex cross-products. These paths include normal CDF, exponential-integral, harmonic-polynomial,
Appell and Lauricella calculations. General complex quotients retain their existing algorithm and exponent limits.

Special-function convergence and domain checks compare magnitudes without computing a full modulus when
component bounds or squared norms settle the comparison. Strict and inclusive tests remain distinct. Near a
boundary, the native magnitude kernel retains its rounding behaviour; extreme bounds are scaled before comparison.
NaN operands never satisfy these internal comparisons. This avoids repeated square roots and divisions without
relaxing the convergence tolerances. `qc_abs()` itself continues to return the actual native modulus.

### Magnitude and Argument

| Function | Description |
|---|---|
| `qc_abs(z)` → `qfloat_t` | `|z|` — modulus |
| `qc_arg(z)` → `qfloat_t` | `arg(z)` — principal argument in `(-π, π]` |

### Polar Form

| Function | Description |
|---|---|
| `qc_from_polar(r, theta)` | construct from polar coordinates |
| `qc_to_polar(z, &r, &theta)` | extract polar coordinates |

### Elementary Functions

| Function | Description |
|---|---|
| `qc_exp(z)` | `e^z` |
| `qc_log(z)` | principal logarithm `ln(z)` |
| `qc_ln(z)` | shorthand for `qc_log(z)` |
| `qc_log10(z)` | principal common logarithm `lg(z)` |
| `qc_lg(z)` | shorthand for `qc_log10(z)` |
| `qc_pow(a, b)` | `a^b = exp(b * ln(a))` (principal branch) |
| `qc_sqrt(z)` | principal square root |
| `qc_cubrt(z)` | single principal cube root, equivalent to `qc_root(z, 3)` |
| `qc_root(z, n)` | single principal `n`-th root for an integer order greater than one |

`qc_sqrt`, `qc_cubrt`, and `qc_root` return single-valued principal roots rather than the complete family.
Cube roots and roots of order greater than two use the principal logarithmic branch, with argument in
`(-π, π]`. Square roots, including `qc_root(z, 2)`, honour signed imaginary zero on the negative-real branch cut.

### Trigonometric Functions

For real or purely imaginary inputs, `qc_sin` and `qc_cos` use the corresponding
real trigonometric or hyperbolic kernel directly. Paired evaluations share that
one kernel; general complex inputs retain both coordinates. Purely imaginary
`qc_tan` and `qc_cot` use real hyperbolic ratios, retaining their finite limits
even when individual sine and cosine components would overflow.

| Function | Description |
|---|---|
| `qc_sin(z)` | sine |
| `qc_cos(z)` | cosine |
| `qc_tan(z)` | tangent |
| `qc_sec(z)` | secant `1/cos(z)` |
| `qc_cosec(z)` | cosecant `1/sin(z)` |
| `qc_cot(z)` | cotangent `1/tan(z)` |
| `qc_versin(z)` | versed sine `1 - cos(z)` |
| `qc_vercos(z)` | versed cosine `1 + cos(z)` |
| `qc_coversin(z)` | coversed sine `1 - sin(z)` |
| `qc_covercos(z)` | coversed cosine `1 + sin(z)` |
| `qc_haversin(z)` | haversine `(1 - cos(z)) / 2` |
| `qc_havercos(z)` | havercosine `(1 + cos(z)) / 2` |
| `qc_hacoversin(z)` | hacoversine `(1 - sin(z)) / 2` |
| `qc_hacovercos(z)` | hacovercosine `(1 + sin(z)) / 2` |
| `qc_asin(z)` | arcsine (principal branch) |
| `qc_acos(z)` | arccosine (principal branch) |
| `qc_atan(z)` | arctangent |
| `qc_asec(z)` | arcsecant (principal branch) |
| `qc_acosec(z)` | arccosecant (principal branch) |
| `qc_acot(z)` | arccotangent (principal branch) |
| `qc_arcversin(z)` | inverse versed sine `acos(1 - z)` |
| `qc_arcvercos(z)` | inverse versed cosine `acos(z - 1)` |
| `qc_arccoversin(z)` | inverse coversed sine `asin(1 - z)` |
| `qc_arccovercos(z)` | inverse coversed cosine `asin(z - 1)` |
| `qc_archaversin(z)` | inverse haversine `acos(1 - 2z)` |
| `qc_archavercos(z)` | inverse havercosine `acos(2z - 1)` |
| `qc_archacoversin(z)` | inverse hacoversine `asin(1 - 2z)` |
| `qc_archacovercos(z)` | inverse hacovercosine `asin(2z - 1)` |
| `qc_atan2(y, x)` | four-quadrant arctangent |

### Hyperbolic Functions

`qc_sinh` and `qc_cosh` likewise use scalar kernels on either axis. Real
`qc_tanh` and nonzero real `qc_coth` use the bounded real ratios directly.
An identically zero coordinate remains zero when the other coordinate overflows,
rather than becoming NaN through an intermediate multiplication by zero.
Zero-angle `qc_from_polar` returns its radius directly, which also avoids
redundant trigonometric evaluation for real `qc_exp` inputs.

| Function | Description |
|---|---|
| `qc_sinh(z)` | hyperbolic sine |
| `qc_cosh(z)` | hyperbolic cosine |
| `qc_tanh(z)` | hyperbolic tangent |
| `qc_sech(z)` | hyperbolic secant `1/cosh(z)` |
| `qc_cosech(z)` | hyperbolic cosecant `1/sinh(z)` |
| `qc_coth(z)` | hyperbolic cotangent `1/tanh(z)` |
| `qc_asinh(z)` | inverse hyperbolic sine |
| `qc_acosh(z)` | inverse hyperbolic cosine (principal branch) |
| `qc_atanh(z)` | inverse hyperbolic tangent |
| `qc_asech(z)` | inverse hyperbolic secant (principal branch) |
| `qc_acosech(z)` | inverse hyperbolic cosecant (principal branch) |
| `qc_acoth(z)` | inverse hyperbolic cotangent (principal branch) |

Principal inverse functions follow the upper-side convention when an exactly
real input lies on a branch cut. In particular, `qc_asin(2)` is
`1.570796326794896619231321691639751 + 1.316957896924816708625046347307968i`,
while `qc_acos(2)` is
`-1.316957896924816708625046347307968i`.

### Special Functions

Finite Lambert sections with `q=1` and weight zero or one use exact polynomial
moments. Order -1 sections near the unit circle can use a reciprocal recurrence
with regular geometric resets and a direct fallback near poles; both complex
components remain present. See [the shared numerical description](expression.md#mars-defined-lambert-sum).

| Function | Description |
|---|---|
| `qc_erf(z)` | error function |
| `qc_erfc(z)` | complementary error function `1 - erf(z)` |
| `qc_erfinv(z)` | inverse error function |
| `qc_erfcinv(z)` | inverse complementary error function |
| `qc_bessel_J(order, z)` | principal Bessel function of the first kind |
| `qc_lommel_S(mu, nu, z)` | principal Lommel s function |
| `qc_gamma(z)` | Γ(z) |
| `qc_lgamma(z)` | ln Γ(z). Positive-branch inverses: `qc_lgammainv(y)` and `qc_lgammainv_m1(y)`. |
| `qc_digamma(z)` | ψ(z) = Γ′(z)/Γ(z). Selected inverse: `qc_digammainv(y)`. |
| `qc_qdigamma(q, z)` | q-digamma ψ_q(z), defined by its principal complex series for `abs(q) < 1`, reciprocal-q continuation for `abs(q) > 1`, and ordinary digamma at `q = 1` |
| `qc_lambert_S(a, q, z, r, s, N)` | MARS-defined Lambert sum, evaluated natively at double-double precision; every argument is `qcomplex_t`. Discrete parameters must be real integers. See [the definition and limits](expression.md#mars-defined-lambert-sum); invalid inputs or poles return NaN. |
| `qc_trigamma(z)` | ψ₁(z) = ψ′(z). Selected inverse: `qc_trigammainv(y)`. |
| `qc_tetragamma(z)` | ψ⁽²⁾(z), the ordinary second digamma derivative, equal to −2Σ 1/(z+k)³ for Re(z) > 0. Selected inverse: `qc_tetragammainv(y)`. |
| `qc_polygamma(n, z)` | ψ⁽ⁿ⁾(z) |
| `qc_zeta(s)` | Riemann zeta ζ(s), analytically continued away from `s = 1`. Selected inverse: `qc_zetainv(y)`. |
| `qc_zetap(s)` | derivative ζ′(s) with respect to `s`. Selected inverse: `qc_zetapinv(y)`. |
| `qc_zetah(s, a)` | Hurwitz zeta ζ(s, a) |
| `qc_zatahp(s, a)` | partial derivative ∂ζ(s, a)/∂s |
| `qc_gammainv(z)` | Increasing positive inverse gamma Γ₀⁻¹; real targets use `qf_gammainv`, while non-real targets use checked complex iteration. |
| `qc_gammainv_m1(z)` | Decreasing positive inverse gamma Γ₋₁⁻¹ and its checked complex continuation. Real roots satisfy 0 < x ≤ α, where digamma(α) = 0. |
| `qc_lgammainv_m1(z)` | Decreasing positive inverse of lnΓ(x) and its checked complex continuation; distinct from ln(gammainv_m1(z)). |
| `qc_beta(a, b)` | B(a,b) = Γ(a)Γ(b)/Γ(a+b) |
| `qc_logbeta(a, b)` | ln B(a,b) |
| `qc_binomial(a, b)` | generalised binomial coefficient; bounded non-negative integer b uses a(a−1)…(a−b+1)/b!, avoiding gamma poles |
| `qc_beta_pdf(x, a, b)` | beta distribution PDF |
| `qc_logbeta_pdf(x, a, b)` | log beta distribution PDF |
| `qc_normal_pdf(z)` | standard normal PDF φ(z). Selected inverse: `qc_normal_pdfinv(y)`. |
| `qc_normal_cdf(z)` | standard normal CDF Φ(z) |
| `qc_normal_logpdf(z)` | log standard normal PDF. Selected inverse: `qc_normal_logpdfinv(y)`. |
| `qc_lambert_Wm1(z)` | Lambert W branch W₋₁(z) |
| `qc_productlog(z)` | principal Lambert W function W₀(z): W·e^W = z |
| `qc_gammainc_lower(s, x)` | lower incomplete gamma γ(s,x) |
| `qc_gammainc_upper(s, x)` | upper incomplete gamma Γ(s,x) |
| `qc_gammainc_P(s, x)` | regularised lower incomplete gamma P(s,x) = γ(s,x)/Γ(s) |
| `qc_gammainc_Q(s, x)` | regularised upper incomplete gamma Q(s,x) = Γ(s,x)/Γ(s) |
| `qc_Ei(z)` | exponential integral Ei(z). Selected inverse: `qc_invEi(y)`. |
| `qc_Li(z)` | logarithmic integral Li(z) = Ei(log(z)), using the principal branch. Selected inverse: `qc_invLi(y)`. |
| `qc_E1(z)` | exponential integral E₁(z); satisfies E₁(z) = −Ei(−z) for real z > 0. Selected inverse: `qc_invE1(y)`. |
| `qc_dilog(z)` | principal dilogarithm Li₂(z). Selected inverse: `qc_diloginv(y)`. |
| `qc_clausen2(z)` | order-two Clausen function, with a real-axis bridge. Selected inverse: `qc_clausen2inv(y)`. |
| `qc_clausen(order, z)` | positive integer-order Clausen continuation, analytic between its vertical branch cuts |
| `qc_polylog1(z)` | order-one polylogarithm Li₁(z) = −Log(1−z) on the principal branch. Selected inverse: `qc_polylog1inv(y)`. |
| `qc_polylog(s, z)` | polylogarithm Li_s(z) for integer real orders currently supported by the implementation |
| `qc_lerch_phi(z, s, a)` | Lerch transcendent Φ(z,s,a) in the defining disc `abs(z) < 1`, with exact reductions at z = 0, z = 1 and s = 0 |
| `qc_harmonic_poly(degree, z)` | finite harmonic polynomial Hₙ(z) = Σₖ₌₁ⁿ zᵏ/k for an `unsigned long` degree |
| `qc_legendre_chi(s, z)` | Legendre chi χ_s(z) for integer real orders currently supported by the implementation |
| `qc_hypergeometric_pFq(upper, upper_count, lower, lower_count, argument)` | generalised hypergeometric pFq; either parameter array may be `NULL` when its count is zero |
| `qc_lauricella_F(a, b, c, x, variable_count)` | Lauricella F_D in `variable_count` variables within the implemented convergence polydisc |
| `qc_appell_F1(a, b1, b2, c, x, y)` | Appell F₁, implemented as the two-variable Lauricella F_D member |
| `qc_appell_F2(a, b1, b2, c1, c2, x, y)` | Appell F₂ in `abs(x)+abs(y)<1`, or as a terminating polynomial |
| `qc_appell_F3(a1, a2, b1, b2, c, x, y)` | Appell F₃ in `max(abs(x),abs(y))<1`, or as a terminating polynomial |
| `qc_appell_F4(a, b, c1, c2, x, y)` | Appell F₄ in `sqrt(abs(x))+sqrt(abs(y))<1`, or as a terminating polynomial |

F₂–F₄ use native double-double arithmetic, independent of MPFR/MPC. Lower parameters at
non-positive integer poles are rejected. Separate-axis coefficient ratios are reused across rows,
and the cancellation bound uses component magnitudes without a square root per term.
Unsupported continuation, non-finite arguments,
excessive parameter bounds, severe cancellation or exhausted degree/storage budgets return
complex NaN; values close to a convergence boundary are not guaranteed to pass these guards.
See the [runnable Appell example](number.md#appell-functions-f₂-f₃-and-f₄) for output and
the shared parameter conventions. Real-only callers can use the corresponding qfloat APIs.

Non-real digamma and trigamma use the full double-double Bernoulli expansion shared
with higher polygamma orders. Their real and imaginary components retain qfloat
precision, including reflection across the left half-plane. Independent widened
references cover ordinary arguments, large imaginary parts and points near a pole.

The Riemann and Hurwitz zeta Euler–Maclaurin paths reuse successive rising
products and endpoint powers, and omit derivative work for value-only calls.
The truncation and branch conventions are unchanged; real arguments still
use the real implementation where applicable.

#### Selected special-function inverses

The following APIs share the [number module's selected inverse branches](number.md#selected-special-function-inverses):

Complex gamma, log gamma and their inverses use the same guarded native family
kernels, rounding once to double-double components. The inverse therefore refines
against the full-precision forward function. Real inputs retain their direct
`qfloat` paths. The decreasing gamma and log-gamma branches also preserve relative
accuracy for tiny positive roots; the [number example](number.md#selected-special-function-inverses)
shows both branch choices and their output.

| Family | APIs |
| --- | --- |
| Zeta | `qc_zetainv`, `qc_zetapinv`, `qc_invzetah_s`, `qc_invzetah_a` |
| Indexed zeta | `qc_zetainvn(y, n)` selects the non-real positive-real-part preimage at height index n. |
| Gamma | `qc_digammainv`, `qc_trigammainv`, `qc_tetragammainv`, `qc_gammainv`, `qc_gammainv_m1`, `qc_lgammainv`, `qc_lgammainv_m1`, `qc_factorialinv` |
| Exponential integrals | `qc_invE1`, `qc_invEi`, `qc_invLi` |
| Polylogarithms | `qc_diloginv`, `qc_polylog1inv`, `qc_clausen2inv` |
| Density and signal | `qc_normal_pdfinv`, `qc_normal_logpdfinv`, `qc_invsinc` |

`qc_zetainvn` uses a non-zero real integral index: positive above the real axis, negative below it.
It follows the [Number ordering and finite-resource limits](number.md#selected-special-function-inverses),
then rounds the real and imaginary components to double-double precision. `qc_zetainv` retains its
real branch for real targets greater than one; finite real targets at or below one select index +1.

Each unary function accepts and returns `qcomplex_t`; the Hurwitz functions take
the target followed by a fixed parameter whose imaginary component must be zero.
Most iterative inverses continue the documented real inverse germ along a checked
straight path to a non-real target. An obstructed path returns NaN; these APIs
do not enumerate all roots or promise a globally single-valued inverse.
The decreasing gamma inverse continues through log gamma after taking the
principal `Log(y)`; its path lies in that log-target plane. The principal gamma
inverse uses its dedicated guarded complex Newton refinement.
Other real targets retain the documented real-domain restrictions. Results have
fixed double-double components and the caller's precision remains unchanged.
The density inverses use the closed forms
`sqrt(-2*Log(y)-log(2*pi))` and `sqrt(-2*y-log(2*pi))`, with the principal
logarithm and square root selecting the documented continuation branch.
Iterative inverses reuse checked endpoint derivatives between continuation steps;
see the [historical inverse timings](benchmarks.md#historical-special-function-inverse-timings),
including the 106-bit qcomplex profile.
For example, `qc_polylog1inv(QC_ZERO)` returns zero and
`qc_factorialinv(qc_make(qf_from_double(120), QF_ZERO))` returns 5.

#### Clausen functions

`qc_clausen(order, z)` takes a positive integer order and an angle in radians.
`qc_clausen2(z)` is exactly `qc_clausen(2, z)`. The C API requires the order
in `qc_clausen`; MARS Lab's one-argument `clausen(z)` instead aliases
`clausen2(z)`. Use `Cl(n,z)` for an explicit order in
[expression input](expression.md#clausen-functions).

Real arguments use the corresponding real, periodic `qf_clausen` function.
For complex arguments, even orders use
`(Li_order(exp(i*z)) - Li_order(exp(-i*z)))/(2*i)` and odd orders use the
half-sum, with principal polylogarithms. These are analytic continuations,
not the imaginary or real part of a single polylogarithm at an arbitrary
complex argument.

The continuation is holomorphic inside each strip
`2*k*pi < Re(z) < 2*(k+1)*pi`; nonreal points on the strip boundaries are
excluded and return NaN. In the central strip, order one is
`-log(2*sin(z/2))`. For orders `n >= 2`, differentiation with respect to the
argument gives `(-1)^n*Cl_(n-1)(z)`. Order zero and non-finite inputs return
NaN. `qc_clausen2` uses the same branch and domain for order two.

### Bessel Y

`qc_bessel_Y(order, argument)` evaluates the principal Bessel function of
the second kind for real or complex orders and arguments, including Y₀.
It uses the [native arbitrary-precision evaluator](number.md#bessel-y),
then rounds the real and imaginary components to qfloat precision.
The branch is `-pi < arg(z) <= pi`; an exactly negative real argument
takes the upper-bank value, including a negative imaginary zero.
Values approaching the cut from below retain their lower-bank limit.
Negative integer orders obey `Y_-n(z) = (-1)^n*Y_n(z)`.

Negative half-integer orders return zero at the origin; other zero limits,
including Y₀, return NaN. Order magnitudes must be at most 1000.
Non-integer orders or genuinely complex arguments also require argument
magnitude at most 1000. Larger real arguments are supported for integer
orders. Non-finite inputs and exhausted numerical guards return NaN.
The shared evaluator limits work precision to 65536 bits and series to
20000 terms; unscaled output remains subject to qfloat's exponent range.

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"

int main(void)
{
    qcomplex_t value = qc_bessel_Y(QC_ZERO, QC_ONE);
    fmt_print("Y_0(1) = {real:.15f} + {imaginary:.0f}i\n",
        FMT(real, qf_to_double(qc_real(value))),
        FMT(imaginary, qf_to_double(qc_imag(value))));
    return 0;
}
```

```text
Y_0(1) = 0.088256964215677 + 0i
```

### Modified Bessel K

`qc_bessel_K(order, argument)` evaluates the principal modified Bessel function
of the second kind for finite real or complex operands and a non-zero argument.
Both operand magnitudes must be at most 1000. A zero argument, non-finite input,
unsupported magnitude or exhausted numerical guard produces a NaN result.

The wrapper calls [the number-layer evaluator](number.md#modified-bessel-k)
and rounds its real and imaginary components to qfloat precision. Complex branch
values are preserved rather than routing every real argument through the
positive-argument-only qfloat wrapper. The public result remains `qcomplex_t`;
the working multiprecision representation is internal to the number layer.
Integer-order evaluations reuse native complex working values throughout the harmonic
series and recurrence before rounding the completed value to double-double
components.

### Modified Bessel I

`qc_bessel_I(order, argument)` evaluates the principal modified Bessel
function of the first kind for complex orders and arguments. Order zero
selects `I_0(z)`. The leading power `(z/2)^order` uses
`-pi < arg(z) <= pi`; an exactly negative real argument takes the upper-bank
value, including negative imaginary zero. Approaching from below gives the
lower-bank limit. Integral orders have no cut and satisfy `I_-n(z) = I_n(z)`.
See [DLMF 10.25.2](https://dlmf.nist.gov/10.25.E2).

At zero, order zero gives one, `Re(order) > 0` and negative integer orders
give zero, and other orders return NaN, including non-zero imaginary orders.
The [number-layer kernel](number.md#modified-bessel-i) preserves complex
coefficient precision before rounding to qcomplex. It shares its gamma and
series machinery with Struve L and accepts input magnitudes at most 1000.
Work above 65536 bits, series beyond index 20000, non-finite inputs,
undefined zero limits and exhausted numerical guards return NaN. Results
are unscaled and conversion remains subject to qfloat's exponent range;
there is no asymptotic large-argument implementation.

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"

int main(void)
{
    qcomplex_t bessel = qc_bessel_I(QC_ZERO, QC_ONE);
    fmt_print("I_0(1) = {bessel:.16q}\n", FMT(bessel));
    return 0;
}
```

```text
I_0(1) = 1.2660658777520083
```

### Ordinary Struve H

`qc_struve_H(order, argument)` accepts finite complex orders and arguments
and returns the unscaled principal ordinary Struve function. The leading
power `(z/2)^(order+1)` uses `-pi < arg(z) <= pi`. Exactly negative real
arguments use the upper bank, even with negative imaginary zero; approaches
from below give the lower-bank limit. Integral orders have no branch cut.

The [number-layer kernel](number.md#ordinary-struve-h) evaluates the
alternating series in [DLMF 11.2.1](https://dlmf.nist.gov/11.2.E1) directly,
without rotating an argument across a power branch. Orders `-3/2, -5/2, ...`
retain their non-zero tail after reciprocal-gamma zeros. At zero, the result
is zero for `Re(order) > -1` and these exceptional half-integers; real order
`-1` gives `2/pi`. Other zero limits, including oscillatory complex limits,
return NaN.

Both input magnitudes must be at most 1000. Work above 65536 bits, series
beyond index 20000, non-finite inputs, unresolved zeros, exhausted numerical
guards and number-layer exponent overflow/underflow return NaN. Results
are rounded to complex double-double and remain subject to qfloat's exponent
range. No scaled or asymptotic kernel is provided, and not every point
inside the input bounds is guaranteed to pass the numerical guards.

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"

int main(void)
{
    qcomplex_t ordinary = qc_struve_H(QC_ZERO, QC_ONE);
    fmt_print("H_0(1) = {ordinary:.15q}\n", FMT(ordinary));
    return 0;
}
```

```text
H_0(1) = 0.568656627048288
```

### Modified Struve L

`qc_struve_L(order, argument)` accepts finite complex orders and arguments.
It evaluates the principal value, with the power `(z/2)^(order+1)` defined
using `-pi < arg(z) <= pi`. An exactly negative real argument takes the upper
bank, including an imaginary component of negative zero; approaching from
below gives the lower-bank limit. Integral orders have no branch cut.
This convention follows [DLMF 11.2.2](https://dlmf.nist.gov/11.2.E2).

The [number-layer implementation](number.md#modified-struve-l) supplies a
guarded multiprecision result before conversion to complex double-double.
Orders `-3/2, -5/2, ...` include the non-zero series tail after the initial
reciprocal-gamma zeros. At zero the result is zero when `Re(order) > -1` or
the order is one of these negative half-integers; real order `-1` gives `2/pi`.
All remaining zero limits, including `Re(order) = -1` with non-zero imaginary
part, return NaN.

Both input magnitudes must be at most 1000. Non-finite inputs, exhausted
convergence or cancellation guards, and number-layer exponent overflow or
underflow return NaN. Conversion of the unscaled result to qcomplex remains
subject to qfloat's exponent range. No large-argument asymptotic kernel is
provided. See the number guide for the work-precision and iteration limits.

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"

int main(void)
{
    qcomplex_t value = qc_struve_L(QC_ZERO, QC_ONE);
    fmt_print("L_0(1) = {value:.16q}\n", FMT(value));
    return 0;
}
```

```text
L_0(1) = 0.7102431859378909
```

Complex erf/erfc and their inverses use the guarded number-layer evaluator and
round back to double-double components. Real inputs retain the direct qfloat
path. The complex forward evaluator supports `|z| <= 140`, subject to its
65536-bit work limit. Inverses use checked Halley refinement with increasing
working precision and reject an
unresolved forward residual. Failed guards return `QC_NAN`.

`qc_bessel_J` and `qc_lommel_S` also round guarded number-layer series. Their
complex argument magnitudes are limited to 1000, with a 65536-bit work limit.
Principal powers use the upper bank on the negative real axis. Singular
parameters, undefined zero limits and exhausted guards return `QC_NAN`.

The normal CDF uses `erfc(-z/sqrt(2))/2`, including the real qfloat path, to
retain small negative-tail probabilities. Generic `number_t` calls to the
Gaussian PDF, log PDF and CDF use native complex arithmetic when multiprecision is
requested rather than rounding through this fixed-precision interface.

### Utility

| Function | Description |
|---|---|
| `qc_ldexp(z, k)` | `z * 2^k` (exact, no rounding) |
| `qc_floor(z)` | component-wise floor |
| `qc_hypot(x, y)` | `sqrt(|x|² + |y|²)` |

### Additional Utilities

| Function | Description |
|---|---|
| `qc_real(z)` → `qfloat_t` | real part |
| `qc_imag(z)` → `qfloat_t` | imaginary part |
| `qc_inv(z)` | multiplicative inverse `1/z` |

### Comparison and Predicates

| Function | Description |
|---|---|
| `qc_eq(a, b)` → `bool` | bitwise equality of both components |
| `qc_isnan(z)` → `bool` | true if either component is NaN |
| `qc_isinf(z)` → `bool` | true if either component is ±∞ |
| `qc_isposinf(z)` → `bool` | true if real part is +∞ and imaginary part is 0 |
| `qc_isneginf(z)` → `bool` | true if real part is −∞ and imaginary part is 0 |

### Formatting and Parsing

| Function | Description |
|---|---|
| `string_t *qc_to_text(qcomplex_t z);` | Returns a newly allocated human-readable representation of `z`; release it with `string_free()`. |
| `string_t *qc_to_string(qcomplex_t z);` | Convenience alias for `qc_to_text(...)`. |
| `qcomplex_t qc_from_string(const char *s);` | Parses a complex number from a string (e.g. `"3+4i"`, `"2e-5-1.2e3i"`, `"5i"`, `"7"`). |

### Printf-style Formatting

| Function | Description |
|---|---|
| `string_t *qc_vsprintf_text(const char *fmt, va_list ap);` | String-owning formatter with full `qcomplex_t` and `qfloat_t` support. |
| `string_t *qc_sprintf_text(const char *fmt, ...);` | String-owning formatter with full `qcomplex_t` and `qfloat_t` support. |
| `int qc_vsprintf(char *out, size_t out_size, const char *fmt, va_list ap);` | Compatibility formatter for caller-supplied C buffers. |
| `int qc_sprintf(char *out, size_t out_size, const char *fmt, ...);` | Printf-style formatter with full `qcomplex_t` and `qfloat_t` support. |
| `int qc_printf(const char *fmt, ...);` | Deprecated stdout compatibility formatter; use `fmt_print()` with `FMT()`. |

---

### `qc_from_text()`

Parses Cartesian, purely imaginary, tuple and exponential-polar input into a
value. Signed decimal exponents remain attached to their
coefficient, rather than being mistaken for component separators. The result
is returned by value.

```c
qcomplex_t qc_from_text(const string_t *text);
```

### `qc_lambert_Wn()`

Returns the public result described by lambert wn.

```c
qcomplex_t qc_lambert_Wn(int branch, qcomplex_t z);
```

## Implementation Notes

- **Precision:** All arithmetic and elementary functions operate at full `qfloat_t` precision (~31–32 decimal digits, ~106 bits), both for real and complex arguments, unless otherwise noted.
- **Special functions:** Real-valued fast paths are used where the function's domain and branch permit them. Real arguments can still require complex results. Bessel J/Y/I/K, Lommel s and Struve H/L use guarded number-layer evaluators before rounding to double-double components. Complex error functions and their inverses use the same native precision and convergence policy. Numerical limits are documented with each family.
- **Gamma and polygamma:** Implemented using high-precision algorithms (e.g., Lanczos, asymptotic expansions) to maintain as much precision as possible for both real and complex arguments.
- **Lambert W, incomplete gamma, exponential integrals, polylogarithms and the hypergeometric families:** Use iterative or dynamically converged series/continued-fraction methods adapted for complex arguments, with careful attention to branch cuts and principal values. Appell F₁ delegates to the two-variable Lauricella F_D implementation.
- **Parsing and formatting:** Parsing from string and printf-style formatting are supported for all complex numbers, with full control over decimal/scientific notation and alignment.
- **Numeric boundary:** Storage and core arithmetic use `qfloat_t`. Delegated special functions use MARS's native `number_t` implementation; production calculations have no GMP/MPFR/MPC arithmetic dependency. Multiprecision work stays behind the number module's public API; it does not change the public qcomplex representation. External numerical libraries are optional references for verification and benchmarks.

If you need details about the implementation of a specific function or want to know about accuracy in a particular region of the complex plane, see the source code or contact the maintainers.

---

## Benchmark Coverage

`qcomplex_t` has a focused arithmetic and special-functions benchmark here:

- [bench/qcomplex/bench_qcomplex_maths.c](/home/rparry/Projects/MARS/bench/qcomplex/bench_qcomplex_maths.c)

Run it with:

```sh
make bench_qcomplex_maths
```

Persistent timings are now recorded by `make bench-db ARGS='run'` and published
with `make bench-db ARGS='update-docs'`. These tables identify the exact run,
machine, backend and precision; the focused benchmark above remains available
for separate investigations. See [the benchmark guide](benchmarks.md#persistent-mathematical-benchmarks)
for selection, interruption recovery and raw sample storage.

<!-- MARS-BENCHMARKS:BEGIN -->
Benchmark run **390**, 2026-12-26T23:38:05.016Z (UTC).

Machine: Intel(R) N95.

System: Linux 7.0.0-27-generic x86_64.

Compiler: 15.2.0; build flags: gcc -Wall -Wextra -Werror -O2 -fPIC -std=gnu17 -D_GNU_SOURCE -pthread -DHAVE_UNISTRING -I/usr/include/sqlcipher -DSQLITE_HAS_CODEC   -I/usr/include/x86_64-linux-gnu -isystem /usr/include/mit-krb5 -isystem /usr/include/mit-krb5 -I/usr/include/p11-kit-1.

Median per call from 7 timed batches.

Timing method: CLOCK_MONOTONIC; warmup=100ms; target_batch=5ms; max_batch=1048576; storage_chunk=512.

Argument parsing, output validation, disposal and database writes are outside timing.
Timings use spaces for thousands grouping and a decimal point; bit counts are ungrouped.
Inputs show the actual operands, including +0.125i for permitted complex arguments; integer orders remain real.
Parenthesised qualifiers describe parameter-specific workloads of the same public function.
`number-double` includes generic number dispatch; the other fixed profiles call qfloat/qcomplex directly.
Requested multiprecision bits do not guarantee that every algorithm achieves that accuracy.
The historical profile keys `mpfr` and `mpc` identify native MARS real/complex calculations.
Actual external-library timings, when measured, appear separately below.
Operations and precision columns with only unsupported results are omitted; — denotes an unsupported cell.
Failures and timeouts remain visible. † marks a retained slowdown outlier.

### `qcomplex`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678+0.125i | 13.3 µs |
| Ei | 2.345678+0.125i | 13.7 µs |
| Li | 2.345+0.125i | 11.3 µs |
| abs | 0.7+0.125i | 155.8 ns |
| acos | 0.7+0.125i | 1.5 µs |
| acosec | 2.345+0.125i | 1.5 µs |
| acosech | 0.7+0.125i | 1.5 µs |
| acosh | 2.345+0.125i | 1.8 µs |
| acot | 0.7+0.125i | 2.2 µs |
| acoth | 2.345+0.125i | 1.3 µs |
| add | 0.7+0.125i, 0.7+0.125i | 16.7 ns |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 584.7 µs |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 860.8 µs |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 1.164 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 1.038 ms |
| arccovercos | 0.5+0.125i | 1.6 µs |
| arccoversin | 0.5+0.125i | 1.5 µs |
| archacovercos | 0.5+0.125i | 760.0 ns |
| archacoversin | 0.5+0.125i | 739.2 ns |
| archavercos | 0.5+0.125i | 763.0 ns |
| archaversin | 0.5+0.125i | 733.0 ns |
| arcvercos | 0.5+0.125i | 1.5 µs |
| arcversin | 0.5+0.125i | 1.4 µs |
| arg | 0.7+0.125i | 433.1 ns |
| asec | 2.345+0.125i | 1.6 µs |
| asech | 0.7+0.125i | 2.1 µs |
| asin | 0.7+0.125i | 1.5 µs |
| asinh | 0.7+0.125i | 1.6 µs |
| atan | 0.7+0.125i | 2.2 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 2.4 µs |
| atanh | 0.7+0.125i | 1.3 µs |
| bessel_I | 2, 0.7+0.125i | 44.5 µs † |
| bessel_J | 2, 0.7+0.125i | 43.9 µs † |
| bessel_K | 2, 0.7+0.125i | 85.9 µs |
| bessel_Y | 2, 0.7+0.125i | 86.6 µs |
| beta | 2.3+0.125i, 4.5+0.125i | 199.8 µs † |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 191.0 µs † |
| binomial | 5+0.125i, 2+0.125i | 171.4 µs † |
| chebyshev_Tn | 2, 0.7+0.125i | 138.5 ns |
| chebyshev_Un | 2, 0.7+0.125i | 112.8 ns |
| circ | 0.7 | 20.1 ns |
| clausen | 3, 0.7+0.125i | 13.1 µs |
| clausen2 | 0.7+0.125i | 7.4 µs |
| clausen2inv | 0.5+0.125i | 224.4 µs |
| conj | 0.7+0.125i | 4.7 ns |
| cos | 0.7+0.125i | 1.5 µs |
| cosec | 0.7+0.125i | 1.8 µs |
| cosech | 0.7+0.125i | 1.7 µs |
| cosh | 0.7+0.125i | 1.5 µs |
| cot | 0.7+0.125i | 1.7 µs |
| coth | 0.7+0.125i | 1.7 µs |
| covercos | 0.7+0.125i | 1.5 µs |
| coversin | 0.7+0.125i | 1.5 µs |
| cubrt | 0.7+0.125i | 2.9 µs |
| digamma | 2.345+0.125i | 7.4 µs † |
| digammainv | 1+0.125i | 4.635 ms |
| dilog | 0.7+0.125i | 23.7 µs |
| diloginv | 0.5+0.125i | 3.470 ms |
| div | 0.7+0.125i, 0.7+0.125i | 156.7 ns |
| erf | 0.7+0.125i | 20.2 µs |
| erfc | 0.7+0.125i | 20.2 µs |
| erfcinv | 0.5+0.125i | 78.2 µs |
| erfinv | 0.5+0.125i | 87.3 µs |
| exp | 1.23456789+0.125i | 1.7 µs |
| factorialinv | 2+0.125i | 1.418 ms |
| floor | 0.7+0.125i | 39.2 ns |
| gamma | 2.345+0.125i | 76.7 µs † |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 95.6 µs † |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 80.3 µs |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 15.8 µs |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 89.6 µs † |
| gammainv | 9.5+0.125i | 1.113 ms † |
| gammainv_m1 | 2+0.125i | 1.126 ms |
| hacovercos | 0.7+0.125i | 1.5 µs |
| hacoversin | 0.7+0.125i | 1.7 µs |
| harmonic_poly | 2, 0.7+0.125i | 456.9 ns |
| havercos | 0.7+0.125i | 1.7 µs |
| haversin | 0.7+0.125i | 1.7 µs |
| hermite_Hn | 2, 0.7+0.125i | 123.9 ns |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 14.4 µs |
| hypot | 0.7+0.125i, 1.2+0.125i | 418.5 ns |
| imag_part | 0.7+0.125i | 2.7 ns |
| inv | 0.7+0.125i | 76.2 ns |
| invE1 | 0.25+0.125i | 233.9 µs |
| invEi | 1+0.125i | 196.0 µs |
| invLi | 1+0.125i | 181.5 µs |
| invsinc | 0.5+0.125i | 2.538 ms |
| invzetah_a | 1+0.125i, 2 | 20.111 ms |
| invzetah_s | 1+0.125i, 1.5 | 96.437 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 44.6 µs |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 1.0 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 172.0 µs |
| lambert_S (unit-circle base) | 0.001 | 301.7 µs |
| lambert_W0 | 0.7+0.125i | 13.6 µs |
| lambert_Wm1 | -0.2+0.125i | 10.7 µs |
| lambert_Wn | 1, 0.7+0.125i | 10.2 µs |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 68.8 µs |
| ldexp | 1.23456789+0.125i, 3 | 23.4 ns |
| legendre_chi | 2, 0.7+0.125i | 85.9 µs |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 182.6 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 83.3 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 372.6 µs |
| lg | 2.345678+0.125i | 1.2 µs |
| lgamma | 2.345+0.125i | 71.4 µs † |
| lgammainv | 1+0.125i | 1.292 ms |
| lgammainv_m1 | 1+0.125i | 1.098 ms |
| ln | 2.345678+0.125i | 1.0 µs |
| log | 2.345678+0.125i | 1.0 µs |
| log10 | 2.345678+0.125i | 1.1 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 193.3 µs † |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 178.8 µs † |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 133.4 µs |
| mul | 0.7+0.125i, 0.7+0.125i | 45.4 ns |
| neg | 0.7+0.125i | 6.6 ns |
| normal_cdf | 0.7+0.125i | 20.1 µs |
| normal_logpdf | 0.7+0.125i | 76.2 ns |
| normal_logpdfinv | -2+0.125i | 2.4 µs |
| normal_pdf | 0.7+0.125i | 1.5 µs |
| normal_pdfinv | 0.125+0.125i | 3.7 µs |
| polygamma | 3, 2.345+0.125i | 8.2 µs |
| polylog | 2, 0.7+0.125i | 23.7 µs |
| polylog1 | 0.7+0.125i | 1.1 µs |
| polylog1inv | 0.5+0.125i | 5.7 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2.9 µs |
| pow_integer | 1.23456789+0.125i, 3 | 129.4 ns |
| productlog | 0.7+0.125i | 13.7 µs |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 62.1 µs |
| real_part | 0.7+0.125i | 2.6 ns |
| rect | 0.7 | 20.1 ns |
| root | 1.2345+0.125i, 3 | 2.6 µs |
| round | 0.7+0.125i | 80.2 ns |
| roundn | 1.23456789+0.125i, 3 | 636.0 ns |
| rounds | 1.23456789+0.125i, 3 | 1.2 µs |
| sec | 0.7+0.125i | 1.7 µs |
| sech | 0.7+0.125i | 1.7 µs |
| sgn | 0.7 | 12.2 ns |
| sin | 0.567+0.125i | 1.6 µs |
| sinc | 0.7+0.125i | 1.8 µs |
| sinh | 0.7+0.125i | 1.6 µs |
| sqr | 0.7+0.125i | 49.1 ns |
| sqrt | 1.23456789+0.125i | 385.8 ns |
| step | 0.7 | 11.3 ns |
| struve_H | 2, 0.7+0.125i | 61.5 µs |
| struve_L | 2, 0.7+0.125i | 66.3 µs |
| sub | 0.7+0.125i, 0.7+0.125i | 17.0 ns |
| tan | 0.7+0.125i | 1.8 µs |
| tanh | 0.7+0.125i | 1.8 µs |
| tetragamma | 2.345+0.125i | 8.6 µs † |
| tetragammainv | -1+0.125i | 5.422 ms |
| tri | 0.7 | 17.8 ns |
| trigamma | 2.345+0.125i | 6.4 µs † |
| trigammainv | 1+0.125i | 4.964 ms |
| vercos | 0.7+0.125i | 1.6 µs |
| versin | 0.7+0.125i | 1.6 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 209.4 µs |
| zatahp (integer order) | -4, 0.75+0.125i | 102.4 µs |
| zeta | 2.345+0.125i | 131.6 µs |
| zetah | 2.3+0.125i, 1.4+0.125i | 199.1 µs |
| zetainv | 2+0.125i | 53.735 ms |
| zetainvn | 0, 1 | 2.862 ms |
| zetap | 2.345+0.125i | 141.2 µs |
| zetapinv | -1+0.125i | 126.111 ms |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 390 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue tables above retain run 390. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### qcomplex (106 bits) compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 106 bits | 1.8 µs | 27.4 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| acosh | 2.345+0.125i | 106 bits | 2.0 µs | 55.0 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| add | 0.7+0.125i, 0.7+0.125i | 106 bits | 17.6 ns | 84.3 ns | 0.209× | 397 | 101/101 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 106 bits | 1.5 µs | 26.2 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| asinh | 0.7+0.125i | 106 bits | 1.6 µs | 25.0 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| atan | 0.7+0.125i | 106 bits | 2.3 µs | 19.4 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| atanh | 0.7+0.125i | 106 bits | 1.3 µs | 18.2 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| conj | 0.7+0.125i | 106 bits | 4.4 ns | 68.5 ns | 0.064× | 397 | 101/101 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 106 bits | 1.7 µs | 13.3 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| cosh | 0.7+0.125i | 106 bits | 1.7 µs | 4.5 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| div | 0.7+0.125i, 0.7+0.125i | 106 bits | 166.6 ns | 5.0 µs | 0.033× | 397 | 101/101 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 106 bits | 1.9 µs | 6.1 µs | — | 398 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 106 bits | 79.1 ns | 1.2 µs | — | 400 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| lg | 2.345678+0.125i | 106 bits | 1.1 µs | 12.7 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| ln | 2.345678+0.125i | 106 bits | 1.1 µs | 8.8 µs | 0.124× | 397 | 101/101 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 106 bits | 1.1 µs | 8.5 µs | 0.130× | 397 | 101/101 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 106 bits | 1.2 µs | 12.5 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| mul | 0.7+0.125i, 0.7+0.125i | 106 bits | 48.3 ns | 306.6 ns | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| neg | 0.7+0.125i | 106 bits | 7.0 ns | 71.8 ns | 0.097× | 397 | 101/101 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 106 bits | 2.8 µs | 17.8 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| pow_integer | 1.23456789+0.125i, 3 | 106 bits | 118.8 ns | 1.1 µs | 0.104× | 397 | 101/101 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 106 bits | 1.8 µs | 9.0 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| sinh | 0.7+0.125i | 106 bits | 1.8 µs | 5.1 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| sqr | 0.7+0.125i | 106 bits | 54.8 ns | 393.7 ns | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| sqrt | 1.23456789+0.125i | 106 bits | 403.1 ns | 636.9 ns | 0.633× | 401 | 101/101 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 106 bits | 17.4 ns | 81.1 ns | 0.214× | 397 | 101/101 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 106 bits | 1.9 µs | 21.0 µs | 0.091× | 397 | 101/101 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 106 bits | 1.9 µs | 26.8 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |

### Comparison run provenance

Each row above uses both timings from its stated run. Source fingerprints identify the builds measured; older observations remain historical evidence, not a claim about unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 397 | 2026-12-27T01:13:18.368Z | `a5126f7651dfec644b146de90f44cf169065fce74fe0d4d312b20c0b97e52590` | `d4b3ccc2e29ca244c7c272bdcdf2b5a7e61ea77454ff821784f9d8accb895e77` | `ccb874fb51b11092a36a888471e9ced4c433dbd5285e975181674b1ad0163b8a` |
| 398 | 2026-12-27T01:45:16.003Z | `a61092785df9c05fdc6e3bad9aa5ef57350c3e7f1fbd3ffc703f098cca21c2d6` | `6435d2fa7c7f688bae966e5627ceda97f2f43c892236b630484df85a0f4bf74e` | `58ee2691a3e7cbd491e0b2c795177bcf01e51ecf8c97cb11c07f56162dfb3758` |
| 400 | 2026-12-27T02:18:59.703Z | `f9504a10c2cf93e5893e7ab2f24f7a35e283f50f5e332783e9398642cb07b699` | `6f4a6cf53ce265c76c1aaf26b66572cfe889dc196ad3c1dffe4718f33f998cf9` | `b53d3793447039052ce152af531154baef281d7712d1e08bb2e47746c05b23fc` |
| 401 | 2026-12-27T02:19:40.367Z | `f9504a10c2cf93e5893e7ab2f24f7a35e283f50f5e332783e9398642cb07b699` | `6f4a6cf53ce265c76c1aaf26b66572cfe889dc196ad3c1dffe4718f33f998cf9` | `b53d3793447039052ce152af531154baef281d7712d1e08bb2e47746c05b23fc` |

<!-- MARS-BENCHMARKS:END -->

The MARS-defined `lambert_S` workloads in full benchmark run **278** on
23 November 2026 use seven warm samples at 106 bits: **85.2 µs** for the
infinite sum, **4.4 µs** for the constant base, **260.3 µs** for the finite section and **391.0 µs** for the
unit-circle workload. Starting coordinates zero and one avoid a general
principal-power evaluation. See the
[stored operands and multiprecision timings](number.md#mars-defined-lambert-sum-timings).

For a broader benchmark overview, see
[`docs/benchmarks.md`](./benchmarks.md).


## Chebyshev and Hermite polynomials

| API | Family |
| :--- | :--- |
| `qc_chebyshev_Tn` | First-kind Chebyshev, $T_0=1$, $T_1=x$ |
| `qc_chebyshev_Un` | Second-kind Chebyshev, $U_0=1$, $U_1=2x$ |
| `qc_hermite_Hn` | Physicists' Hermite, $H_0=1$, $H_1=2x$ |

These APIs take an unsigned long degree followed by the argument and evaluate
the three-term polynomial recurrence. Chebyshev steps avoid multiplying the previous term by one; Hermite
steps apply the real `2*k` factor directly to each component instead of using general complex multiplication.
The existing harmonic-polynomial API is unchanged. See the
[expression naming table](expression.md#chebyshev-and-hermite-polynomials)
for `Tn`, `Un` and the distinct script-H Hermite notation.

README example:

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"

int main(void)
{
    qcomplex_t value = qc_hermite_Hn(3, qc_make(QF_ZERO, QF_ONE));
    fmt_print("Hermite H3(i) = {value:.0q}\n", FMT(value));
    return 0;
}
```

Output:

```text
Hermite H3(i) = -20i
```

<style data-mars-formula-preview>
/* Formula placement belongs to the preview container, not to the alignment
 * of columns inside a TeX array. Apply this to every Markdown guide. */
body .katex-display {
    margin: 1em 0;
    padding-left: 1em;
    text-align: left;
    overflow-x: auto;
    overflow-y: hidden;
}

body .katex-display > .katex {
    text-align: left;
    white-space: nowrap;
}

/* Standalone inline formulae already contain their small TeX indentation.
 * Do not add padding here or prevent ordinary prose from wrapping. */
body p:has(> .katex) {
    text-align: left;
}
</style>

[Spreadsheet cell format masks](format.md#spreadsheet-cell-format-masks) are accepted by typed
interpolation when the imaginary component is zero; the real component retains
its native precision. Non-real values produce a checked type error because
numeric spreadsheet cell format masks have no complex-number presentation. Use the ordinary
native complex modes to display both components.

For real-valued complex inputs, [counted mask placeholders](format.md#counted-placeholders-and-global-precision)
also support literal and named repetition counts and a final `#(*)` run using the global numerical digit budget.



## Chebyshev approximation of a complex function

The [Taylor example](expression.md#taylor-coefficients-of-a-complex-function) computes exact local
coefficients. Here the same complex-valued function $f(z)=e^{\sin z}/(1-iz/2)$ is approximated
on the real interval $[-1,1]$. With $m=32$, the numerical complex coefficients are

$\quad\begin{array}{l}\displaystyle \theta_j=\frac{(j+1/2)\pi}{m},\quad x_j=\cos\theta_j,\quad c_k=\frac{2}{m}\sum_{j=0}^{m-1}f(x_j)\cos(k\theta_j).\end{array}$

The degree-31 interpolant uses the convention

$\quad\begin{array}{l}\displaystyle p(x)=\frac{c_0}{2}+\sum_{k=1}^{31}c_kT_k(x).\end{array}$

The factor of one half on `c[0]` matters. Each function sample is computed once and reused
for every coefficient. A forward Chebyshev recurrence supplies the weights, avoiding a
trigonometric call for each coefficient. This bounded direct transform costs $O(m^2)$ operations;
reuse the resulting coefficients across queries. The programme prints the first eight of all
32 coefficients and checks the complex modulus error at 257 points against $10^{-18}$.

The evaluator uses [Clenshaw's recurrence](https://dlmf.nist.gov/3.11.ii), requiring $O(m)$ work
and constant extra storage per query. It avoids independently evaluating every basis polynomial.
All numerical complex work uses double-double components. `chebyshev_value()` requires at least
one coefficient; the coefficient-generation code below requires at least two and always uses 32.

```c
#include <stdio.h>

#include "format-t.h"
#include "qcomplex-t.h"
#include "qfloat-t.h"

static qcomplex_t function(qcomplex_t z)
{
    qcomplex_t half_iz = qc_mul(qc_make(QF_ZERO, QF_HALF), z);
    return qc_div(qc_exp(qc_sin(z)), qc_sub(QC_ONE, half_iz));
}

static qcomplex_t chebyshev_value(const qcomplex_t *coefficients, size_t count, qfloat_t x)
{
    qcomplex_t next = QC_ZERO, after = QC_ZERO;
    qcomplex_t twice_x = qc_make(qf_mul_double(x, 2.0), QF_ZERO);
    for (size_t k = count; k-- > 1;) {
        qcomplex_t current = qc_add(coefficients[k], qc_sub(qc_mul(twice_x, next), after));
        after = next;
        next = current;
    }
    return qc_add(qc_mul(coefficients[0], QC_HALF), qc_sub(qc_mul(qc_make(x, QF_ZERO), next), after));
}

int main(void)
{
    enum { TERMS = 32 };
    qcomplex_t coefficients[TERMS];
    for (size_t k = 0; k < TERMS; ++k)
        coefficients[k] = QC_ZERO;
    for (size_t j = 0; j < TERMS; ++j) {
        qfloat_t theta = qf_mul_double(QF_PI, ((double)j + 0.5) / TERMS);
        qfloat_t x = qf_cos(theta);
        qcomplex_t sample = function(qc_make(x, QF_ZERO));
        qfloat_t previous = QF_ONE, current = x;
        coefficients[0] = qc_add(coefficients[0], sample);
        coefficients[1] = qc_add(coefficients[1], qc_mul(sample, qc_make(x, QF_ZERO)));
        for (size_t k = 2; k < TERMS; ++k) {
            qfloat_t next = qf_sub(qf_mul_double(qf_mul(x, current), 2.0), previous);
            coefficients[k] = qc_add(coefficients[k], qc_mul(sample, qc_make(next, QF_ZERO)));
            previous = current;
            current = next;
        }
    }
    qcomplex_t scale = qc_make(qf_from_double(2.0 / TERMS), QF_ZERO);
    if (fmt_print("Degree-31 Chebyshev interpolant on [-1, 1]; first 8 coefficients\n") < 0)
        return 1;
    for (size_t k = 0; k < TERMS; ++k) {
        coefficients[k] = qc_mul(coefficients[k], scale);
        if (k < 8 && fmt_print("c[{k:02}] = {coefficient:.8e}\n", FMT(k), FMT(coefficient, coefficients[k])) < 0)
            return 1;
    }
    const double points[] = {-1.0, -0.5, 0.0, 0.5, 1.0};
    for (size_t j = 0; j < sizeof(points) / sizeof(points[0]); ++j) {
        qfloat_t x = qf_from_double(points[j]);
        qcomplex_t approximation = chebyshev_value(coefficients, TERMS, x);
        qfloat_t error = qc_abs(qc_sub(approximation, function(qc_make(x, QF_ZERO))));
        if (qf_isnan(error) || qf_isinf(error) ||
            fmt_print("x={x:+.1f}: p(x)={approximation:.10f}; error={error:.2e}\n",
                      FMT(x), FMT(approximation), FMT(error)) < 0)
            return 1;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 256; ++j) {
        qfloat_t x = qf_from_double(-1.0 + 2.0 * (double)j / 256.0);
        qcomplex_t approximation = chebyshev_value(coefficients, TERMS, x);
        qfloat_t error = qc_abs(qc_sub(approximation, function(qc_make(x, QF_ZERO))));
        if (qf_isnan(error) || qf_isinf(error))
            return 1;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
    }
    return qf_gt(maximum_error, qf_from_double(1e-18)) ||
           fmt_print("Largest error on 257 grid points: {maximum_error:.2e}\nAccuracy target: 1e-18\n",
                     FMT(maximum_error)) < 0;
}
```

Output:

```text
Degree-31 Chebyshev interpolant on [-1, 1]; first 8 coefficients
c[00] = 2.13338511e+00 + 4.07647580e-01i
c[01] = 8.15295160e-01 + 5.45628740e-01i
c[02] = 4.91298501e-02 + 1.88664176e-01i
c[03] = -6.06384576e-02 + 8.16040564e-03i
c[04] = -1.64882275e-02 - 1.49788100e-02i
c[05] = 7.23217642e-04 - 3.86203977e-03i
c[06] = 1.04006845e-03 + 2.07757039e-04i
c[07] = 1.07810512e-04 + 2.51577978e-04i
x=-1.0: p(x)=0.3448607605 - 0.1724303803i; error=1.55e-20
x=-0.5: p(x)=0.5827190222 - 0.1456797556i; error=8.39e-21
x=+0.0: p(x)=1.0000000000 - 0.0000000000i; error=1.73e-20
x=+0.5: p(x)=1.5201376908 + 0.3800344227i; error=8.39e-21
x=+1.0: p(x)=1.8558214598 + 0.9279107299i; error=1.55e-20
Largest error on 257 grid points: 1.73e-20
Accuracy target: 1e-18
```

The grid maximum is an observed modulus error, not a rigorous bound between points or
a minimax guarantee. These are interpolation coefficients, not exact integral projections.
For another interval $[a,b]$, use $t=(2x-a-b)/(b-a)$ and sample the physical function at
$x=(a+b)/2+(b-a)t/2$. The real interpolation interval differs from Taylor's convergence disc.

## Fourier expansion of a complex periodic function

For the smooth $2\pi$-periodic function $f(\theta)=\exp(\exp(i\theta))$, its defining exponential
series gives the [complex Fourier expansion](https://dlmf.nist.gov/1.8)

$\quad\begin{array}{l}\displaystyle f(\theta)=\sum_{n=0}^{\infty}\frac{e^{in\theta}}{n!}.\end{array}$

All negative-frequency coefficients are zero. The programme calculates the non-negative coefficients
as exact fractions with $a_0=1$, $a_n=a_{n-1}/n$, then converts each once to double-double precision.
It prints the first eight and evaluates all 32 terms using Horner's method in $w=e^{i\theta}$.
This costs $O(N)$ per query and one polar conversion, rather than a trigonometric call for every term.

The exact truncation error is uniformly at most $\frac{33}{32\,32!}$, before rounding, since the
omitted terms have unit-modulus Fourier factors. The separate numerical check covers 257 angles
including both endpoints and fails above $10^{-26}$. Its reference is the direct complex exponential.
This is a one-sided spectrum of a complex-valued function; conjugate symmetry is not assumed.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"
#include "qcomplex-t.h"

static qcomplex_t fourier_value(const qfloat_t *c, size_t count, qcomplex_t w)
{
    qcomplex_t value = qc_make(c[count - 1], QF_ZERO);
    for (size_t k = count - 1; k > 0; --k)
        value = qc_add(qc_mul(value, w), qc_make(c[k - 1], QF_ZERO));
    return value;
}

int main(void)
{
    enum { TERMS = 32 };
    qfloat_t coefficients[TERMS];
    number_t coefficient = NUM_ONE;
    int status = 1;
    if (fmt_print("Fourier: exp(exp(i theta)); first 8 of 32 coefficients\n") < 0)
        goto done;
    for (size_t k = 0; k < TERMS; ++k) {
        if (k) {
            number_t divisor = num_create_from_long((long)k);
            number_t next = num_div(coefficient, divisor);
            num_destroy(&coefficient);
            num_destroy(&divisor);
            coefficient = next;
        }
        if (!num_is_exact(coefficient))
            goto done;
        coefficients[k] = num_to_qfloat(coefficient);
        if (k < 8 && fmt_print("a[{k}] = {coefficient}\n", FMT(k), FMT(coefficient)) < 0)
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 256; ++j) {
        qfloat_t theta = qf_mul_double(QF_PI, -1.0 + (double)j / 128.0);
        qcomplex_t w = qc_from_polar(QF_ONE, theta);
        qcomplex_t value = fourier_value(coefficients, TERMS, w);
        qfloat_t error = qc_abs(qc_sub(value, qc_exp(w)));
        if (qf_isnan(error) || qf_isinf(error))
            goto done;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
        if (j % 64 == 0 &&
            fmt_print("theta/pi={angle:+.1f}: {value:.16f}\n", FMT(angle, -1.0 + (double)j / 128.0), FMT(value)) < 0)
            goto done;
    }
    status = qf_gt(maximum_error, qf_from_double(1e-26)) ||
             fmt_print("Largest error on 257 angles: {maximum_error:.3e}\nAccuracy target: 1e-26\n",
                       FMT(maximum_error)) < 0;
done:
    num_destroy(&coefficient);
    return status;
}
```

Output:

```text
Fourier: exp(exp(i theta)); first 8 of 32 coefficients
a[0] = 1
a[1] = 1
a[2] = ½
a[3] = ⅙
a[4] = ¹⁄₂₄
a[5] = ¹⁄₁₂₀
a[6] = ¹⁄₇₂₀
a[7] = ¹⁄₅₀₄₀
theta/pi=-1.0: 0.3678794411714423
theta/pi=-0.5: 0.5403023058681397 - 0.8414709848078965i
theta/pi=+0.0: 2.7182818284590452
theta/pi=+0.5: 0.5403023058681397 + 0.8414709848078965i
theta/pi=+1.0: 0.3678794411714423
Largest error on 257 angles: 4.940e-32
Accuracy target: 1e-26
```

## Hermite expansion of an oscillatory complex function

The physicists' Hermite polynomials use the weight $e^{-x^2}$ on the real line and the
[generating function](https://dlmf.nist.gov/18.12.E15)
$e^{2xt-t^2}=\sum H_n(x)t^n/n!$. Taking $t=i/2$ gives

$\quad\begin{array}{l}\displaystyle e^{ix}=e^{-1/4}\sum_{n=0}^{\infty}\frac{(i/2)^n}{n!}H_n(x).\end{array}$

The programme generates the exact complex rational coefficients by
$c_0=1$, $c_n=i c_{n-1}/(2n)$. It prints eight, converts all 40 once, and computes the common
factor $e^{-1/4}$ once. The evaluator uses $H_0=1$, $H_1=2x$ and
$H_{n+1}=2xH_n-2nH_{n-1}$ in one forward pass: $O(N)$ arithmetic and constant working storage.
It requires at least two coefficients; the programme supplies 40.

The numerical check compares with $\cos x+i\sin x$ at 257 points in $[-3,3]$ and fails above
$10^{-24}$. The infinite expansion applies to every real $x$, but this finite polynomial's accuracy
check concerns that interval. A finite polynomial cannot approximate a bounded oscillation uniformly
over the entire real line. Higher degrees or larger intervals also need care with cancellation and
large intermediate Hermite values.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"
#include "qcomplex-t.h"

static qcomplex_t hermite_value(const qcomplex_t *c, size_t count, qfloat_t x, qfloat_t scale)
{
    qfloat_t previous = QF_ONE, current = qf_mul_double(x, 2.0);
    qcomplex_t value = qc_add(c[0], qc_mul(c[1], qc_make(current, QF_ZERO)));
    for (size_t k = 2; k < count; ++k) {
        qfloat_t next = qf_sub(qf_mul_double(qf_mul(x, current), 2.0),
                              qf_mul_double(previous, 2.0 * (double)(k - 1)));
        value = qc_add(value, qc_mul(c[k], qc_make(next, QF_ZERO)));
        previous = current;
        current = next;
    }
    return qc_mul(value, qc_make(scale, QF_ZERO));
}

int main(void)
{
    enum { TERMS = 40 };
    qcomplex_t coefficients[TERMS];
    number_t coefficient = NUM_ONE;
    qfloat_t scale = qf_exp(qf_neg(QF_QUARTER));
    int status = 1;
    if (fmt_print("Hermite: exp(i x) = exp(-1/4) sum c[n] H_n(x)\nFirst 8 of 40 coefficients\n") < 0)
        goto done;
    for (size_t k = 0; k < TERMS; ++k) {
        if (k) {
            number_t product = num_mul(coefficient, NUM_I);
            number_t divisor = num_create_from_long(2 * (long)k);
            number_t next = num_div(product, divisor);
            num_destroy(&coefficient);
            num_destroy(&product);
            num_destroy(&divisor);
            coefficient = next;
        }
        number_t real = num_real_part(coefficient), imaginary = num_imag_part(coefficient);
        bool exact = num_is_exact(real) && num_is_exact(imaginary);
        coefficients[k] = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
        num_destroy(&real);
        num_destroy(&imaginary);
        if (!exact || (k < 8 && fmt_print("c[{k}] = {coefficient}\n", FMT(k), FMT(coefficient)) < 0))
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 256; ++j) {
        qfloat_t x = qf_from_double(-3.0 + 6.0 * (double)j / 256.0);
        qcomplex_t value = hermite_value(coefficients, TERMS, x, scale);
        qfloat_t error = qc_abs(qc_sub(value, qc_from_polar(QF_ONE, x)));
        if (qf_isnan(error) || qf_isinf(error))
            goto done;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
        if (j % 64 == 0 && fmt_print("x={x:+.1f}: {value:.16f}\n", FMT(x), FMT(value)) < 0)
            goto done;
    }
    status = qf_gt(maximum_error, qf_from_double(1e-24)) ||
             fmt_print("Largest error on 257 points in [-3, 3]: {maximum_error:.3e}\nAccuracy target: 1e-24\n",
                       FMT(maximum_error)) < 0;
done:
    num_destroy(&coefficient);
    return status;
}
```

Output:

```text
Hermite: exp(i x) = exp(-1/4) sum c[n] H_n(x)
First 8 of 40 coefficients
c[0] = 1
c[1] = ½i
c[2] = -⅛
c[3] = -¹⁄₄₈i
c[4] = ¹⁄₃₈₄
c[5] = ¹⁄₃₈₄₀i
c[6] = -¹⁄₄₆₀₈₀
c[7] = -¹⁄₆₄₅₁₂₀i
x=-3.0: -0.9899924966004455 - 0.1411200080598672i
x=-1.5: 0.0707372016677029 - 0.9974949866040544i
x=+0.0: 1.0000000000000000
x=+1.5: 0.0707372016677029 + 0.9974949866040544i
x=+3.0: -0.9899924966004455 + 0.1411200080598672i
Largest error on 257 points in [-3, 3]: 1.799e-29
Accuracy target: 1e-24
```

## Laguerre expansion of a decaying complex function

Ordinary Laguerre polynomials are orthogonal with weight $e^{-x}$ on $[0,\infty)$.
Their [generating function](https://dlmf.nist.gov/18.12.E13) yields

$\quad\begin{array}{l}\displaystyle e^{-(1+i)x/2}=\sum_{n=0}^{\infty}a_nL_n(x),\qquad  a_n=\frac{3-i}{5}\left(\frac{2+i}{5}\right)^n.\end{array}$

Here $|(2+i)/5|=1/\sqrt5<1$. The programme calculates all 80 coefficients as exact complex
fractions with one multiplication per new coefficient, checks both components for exactness, and
converts each once for repeated numerical evaluation. It prints the first six.
The evaluator uses $L_0=1$, $L_1=1-x$ and
$L_n=((2n-1-x)L_{n-1}-(n-1)L_{n-2})/n$ in $O(N)$ work and constant extra storage.
It requires at least two coefficients; this programme supplies 80.

The exact squared truncation error in the weighted $L^2(e^{-x}\,dx)$ norm is
$\sum_{n=N}^{\infty}|a_n|^2=\frac12\,5^{-N}$, before numerical rounding.
That weighted integral error is distinct from a pointwise error. The separate numerical check
compares with the direct complex exponential at 257 points in $[0,10]$ and fails above $10^{-23}$.
It does not claim a uniform pointwise bound over the unbounded half-line.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"
#include "qcomplex-t.h"

static qcomplex_t laguerre_value(const qcomplex_t *c, size_t count, qfloat_t x)
{
    qfloat_t previous = QF_ONE, current = qf_sub(QF_ONE, x);
    qcomplex_t value = qc_add(c[0], qc_mul(c[1], qc_make(current, QF_ZERO)));
    for (size_t k = 2; k < count; ++k) {
        qfloat_t factor = qf_sub(qf_from_double(2.0 * (double)k - 1.0), x);
        qfloat_t next = qf_div(qf_sub(qf_mul(factor, current), qf_mul_double(previous, (double)(k - 1))),
                              qf_from_double((double)k));
        value = qc_add(value, qc_mul(c[k], qc_make(next, QF_ZERO)));
        previous = current;
        current = next;
    }
    return value;
}

int main(void)
{
    enum { TERMS = 80 };
    qcomplex_t coefficients[TERMS];
    number_t fifth = num_create_from_frac(1, 5);
    number_t imaginary = num_mul(fifth, NUM_I);
    number_t real = num_mul_long(fifth, 3);
    number_t coefficient = num_sub(real, imaginary);
    num_destroy(&real);
    real = num_mul_long(fifth, 2);
    number_t ratio = num_add(real, imaginary);
    num_destroy(&real);
    num_destroy(&imaginary);
    num_destroy(&fifth);
    int status = 1;
    if (fmt_print("Laguerre: exp(-(1+i)x/2); first 6 of 80 coefficients\n") < 0)
        goto done;
    for (size_t k = 0; k < TERMS; ++k) {
        if (k) {
            number_t next = num_mul(coefficient, ratio);
            num_destroy(&coefficient);
            coefficient = next;
        }
        real = num_real_part(coefficient);
        imaginary = num_imag_part(coefficient);
        bool exact = num_is_exact(real) && num_is_exact(imaginary);
        coefficients[k] = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
        num_destroy(&real);
        num_destroy(&imaginary);
        if (!exact || (k < 6 && fmt_print("a[{k}] = {coefficient}\n", FMT(k), FMT(coefficient)) < 0))
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 256; ++j) {
        qfloat_t x = qf_from_double(10.0 * (double)j / 256.0);
        qcomplex_t value = laguerre_value(coefficients, TERMS, x);
        qcomplex_t actual = qc_exp(qc_make(qf_mul_double(x, -0.5), qf_mul_double(x, -0.5)));
        qfloat_t error = qc_abs(qc_sub(value, actual));
        if (qf_isnan(error) || qf_isinf(error))
            goto done;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
        if (j % 64 == 0 && fmt_print("x={x:.1f}: {value:.16f}\n", FMT(x), FMT(value)) < 0)
            goto done;
    }
    status = qf_gt(maximum_error, qf_from_double(1e-23)) ||
             fmt_print("Largest error on 257 points in [0, 10]: {maximum_error:.3e}\nAccuracy target: 1e-23\n",
                       FMT(maximum_error)) < 0;
done:
    num_destroy(&coefficient);
    num_destroy(&ratio);
    return status;
}
```

Output:

```text
Laguerre: exp(-(1+i)x/2); first 6 of 80 coefficients
a[0] = ⅗ - ⅕i
a[1] = ⁷⁄₂₅ + ¹⁄₂₅i
a[2] = ¹³⁄₁₂₅ + ⁹⁄₁₂₅i
a[3] = ¹⁷⁄₆₂₅ + ³¹⁄₆₂₅i
a[4] = ³⁄₃₁₂₅ + ⁷⁹⁄₃₁₂₅i
a[5] = -⁷³⁄₁₅₆₂₅ + ¹⁶¹⁄₁₅₆₂₅i
x=0.0: 1.0000000000000000 + 0.0000000000000000i
x=2.5: 0.0903413693835317 - 0.2718886455919171i
x=5.0: -0.0657618725797154 - 0.0491255851252150i
x=7.5: -0.0192977064256820 + 0.0134418338353079i
x=10.0: 0.0019113007712960 + 0.0064611809388167i
Largest error on 257 points in [0, 10]: 1.301e-27
Accuracy target: 1e-23
```

## Random values

`qcomplex_t qc_rand(void)` draws independent real and imaginary components using `qf_rand()`.
Each component is uniform on the 106-bit grid in `[0, 1)`, so the distribution covers the Cartesian unit square.
It does not sample uniformly inside the unit disc or on its circumference. No manual seeding is required;
source initialisation failure returns `QC_NAN`. The result is a fixed-size by-value object with no cleanup.

```c
#include "format-t.h"
#include "qcomplex-t.h"

int main(void)
{
    qcomplex_t value = qc_rand();
    bool valid = !qc_isnan(value) && qf_ge(value.re, QF_ZERO) && qf_lt(value.re, QF_ONE) &&
                 qf_ge(value.im, QF_ZERO) && qf_lt(value.im, QF_ONE);
    fmt_print("Independent 106-bit components in [0, 1): {status}\n", FMT(status, valid ? "yes" : "no"));
    return !valid;
}
```

Output:

```text
Independent 106-bit components in [0, 1): yes
```

Sampling creates a concrete value immediately and has no symbolic calculus rule.
