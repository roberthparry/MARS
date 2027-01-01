# `qfloat_t`

`qfloat_t` is a double-double floating-point type built from the unevaluated sum
of two IEEE-754 `double` values.

`qf_round(x)` returns the nearest integer, with exact halfway values rounded
away from zero. It examines both double-double components, preserves signed
zero and non-finite values, and does not first add one half to the input.

`qf_roundn(x, int n)` rounds to decimal places, allowing negative places for powers
of ten. `qf_rounds(x, unsigned int n)` rounds to significant decimal digits and
returns NaN for zero digits. Both share the same halfway rule and use wider
intermediate exponents before converting back to double-double precision.

## Implementation organisation

`src/qfloat/qfloat_basic.c` contains construction from `double`, equality, error-free transforms
and the four basic arithmetic operations. These primitives depend on binary64 arithmetic, `libm`
and immutable qfloat constants; they can be reused without linking the general number engine.
Powers, roots and decimal rounding retain their existing implementation families and policies.

The implementation groups Bessel I/K/Y and Struve H/L adapters in
`src/qfloat/qfloat_cylindrical.c`, polynomial and signal functions in
`qfloat_special.c`, and immutable constants and approximation tables in
`qfloat_tables.c`. The cylindrical adapters use the guarded number-layer
kernels and retain their real-domain checks; the public API is unchanged.
All four Appell entry points live in `src/qfloat/qfloat_appell.c`; F₁ delegates to
the real two-variable Lauricella F_D implementation, while F₂–F₄ use the native Appell series.

The natural logarithm reduces both stored components by an exact power of two and one of thirteen directly
indexed dyadic anchors. It then evaluates a ten-coefficient symmetric series with reduced argument at most
`1/45` in magnitude; its omitted tail is below `2e-36`. All anchors and coefficients are native constants in C.
The anchor at one has a zero logarithm, avoiding cancellation for small offsets. Offsets below `2^-108`
use their linear limit, including subnormal offsets that would be lost by an intermediate division by two.
Zero returns negative infinity, positive infinity remains positive infinity, and negative arguments or NaN
return NaN. The finite positive range includes subnormal inputs; accuracy still follows the fixed
double-double representation rather than a configurable precision.

Multiplication, multiplication by a double and squaring recover the leading product's rounding residual with
`fma`, avoiding operand splitting and its intermediate overflow. Squaring also retains the low-component square.
Division recovers its quotient correction with two fused residuals when both leading components are between
`2^-450` and `2^450`, avoiding intermediate double-double products and subtractions. Other magnitudes keep
the established division path; the optimisation does not extend its extreme-range guarantees.
Square roots correct a native square root using fused and double-double residuals instead of repeated
double-double division. Power-of-two scaling supports finite positive inputs across the stored exponent range,
including subnormals; negative arguments and NaN return NaN, while positive infinity remains infinity.

The exponential uses a 13-coefficient polynomial for a reduced increment, followed by five squarings.
Zero returns one; infinities and finite overflow or underflow are handled before an unsafe integer conversion.
Component-wise scaling preserves finite results when the power-of-two scale itself would overflow.
Subnormal results have the precision available in their stored doubles.

Hyperbolic sine and cosine share one exponential. Near zero they use the exponential increment directly,
avoiding cancellation between nearly equal exponentials. Hyperbolic tangent uses a decaying exponential and
retains its finite large-argument limits. The reciprocal functions preserve representable small tails even
when sinh or cosh overflows. Sinh and tanh preserve signed zero; cosech and coth retain NaN at their zero poles.

Riemann and Hurwitz zeta kernels use integer powers directly for exact orders from −128 to 128, omitting
logarithms when no exponent derivative needs them. This also reduces cancellation from exponential round trips
at non-positive integral orders. Non-integral orders retain their full fractional component.

General powers also select binary powering for exactly integral exponents in the native `int` range.
Fractional low components are retained, so an exponent close to an integer stays fractional. Negative real bases
require an exactly integral exponent; larger finite integers use the magnitude logarithm and the parity of both
stored components, without an out-of-range conversion to `int`.

## Signal functions

`qf_sgn`, `qf_step`, `qf_rect`, `qf_tri`, `qf_circ` and `qf_sinc` implement the
[signal definitions](expression.md#signal-functions-and-distributions).
Sinc is normalised by pi and has value one at zero. Pulse discontinuities use
the symmetric half-value convention; NaN inputs remain NaN. Dirac impulses
and principal values are expression-level distributions, not scalar numbers.

`qf_sgn(x)` returns -1 for negative inputs, zero for either signed zero, and +1
for positive inputs. This includes signed infinities; NaN remains NaN.

README signum example:

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    fmt_print("sgn(-2), sgn(0), sgn(2) = {negative:.0f}, {zero:.0f}, {positive:.0f}\n",
        FMT(negative, qf_to_double(qf_sgn(qf_neg(QF_TWO)))),
        FMT(zero, qf_to_double(qf_sgn(QF_ZERO))),
        FMT(positive, qf_to_double(qf_sgn(QF_TWO))));
    return 0;
}
```

Output:

```text
sgn(-2), sgn(0), sgn(2) = -1, 0, 1
```

README example:

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    double half = qf_to_double(qf_step(QF_ZERO));
    fmt_print("step(0) = {half:.1f}\n", FMT(half));
    return 0;
}
```

Output:

```text
step(0) = 0.5
```

## Representation

```text
qfloat_t = hi + lo
```

`hi` carries the leading 53 bits of precision and `lo` carries the trailing
correction term. Together they provide approximately 106 bits of precision
(about 31–32 decimal digits). Normalised finite results satisfy
`|lo| <= 0.5 * ulp(hi)`.

## Capabilities

- ~106 bits of precision (~31–32 decimal digits)
- arithmetic: add, subtract, multiply, divide, power
- elementary functions: exp, natural logarithm, common logarithm, sqrt, sin, cos, tan, atan2, hypot, the
  versine/haversine family, and inverses
- special functions: gamma, polygamma, erf, Lambert W, beta, incomplete gamma,
  exponential integrals, polylogarithms, generalised hypergeometric pFq,
  Lauricella F_D, Appell F₁–F₄, Bessel J/Y/I/K, Struve H/L, Lommel s, Riemann and Hurwitz zeta,
  and the normal distribution
- decimal parsing and formatting
- `printf` support through `%q` and `%Q`

## Example

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void) {
    const char *inputs[] = {
        "0", "1e-6", "0.1", "1", "5",
        "-0.3678794411714423215955237701614609",
        NULL
    };
    for (int i = 0; inputs[i] != NULL; i++) {
        qfloat_t x = qf_from_string(inputs[i]);
        qfloat_t w = qf_lambert_W0(x);
        fmt_print("W0({input}) = {w}\n", FMT(input, inputs[i]), FMT(w));
    }
    return 0;
}
```

Expected output:

```text
W0(0) = 0
W0(1e-6) = 9.999990000014999973333385416558757e-7
W0(0.1) = 0.09127652716086226429989572142317946
W0(1) = 0.5671432904097838729999686622103525
W0(5) = 1.326724665242200223635099297758082
W0(-0.3678794411714423215955237701614609) = -1
```

## Design Notes

### Arithmetic Core

The implementation is based on standard error-free transformation routines:

- `TwoSum` / `QuickTwoSum` — exact representation of addition error
- `TwoProd` (Dekker) — exact representation of multiplication error

These make the rounding error explicit so that it can be captured in `lo` and
the result renormalised into a stable `(hi, lo)` pair.

### Function Implementation

Functions such as `exp`, `ln`, `lg`, `sin`, `cos`, `sqrt`, `pow`, and `atan2` are
built from argument reduction, polynomial or rational approximation,
Newton-style refinement, and renormalisation back into `(hi, lo)` form.
Special functions build on the same arithmetic core.

`qf_sin` and `qf_cos` evaluate only the polynomial required by the reduced
quadrant. `qf_tan`, `qf_cot` and the digamma and tetragamma reflection formulas
share argument reduction and the two polynomials when both sine and cosine
are needed. The coefficients, arithmetic within each polynomial and existing
pole handling are unchanged.

`qf_coth` shares the two exponentials needed for hyperbolic sine and cosine.
Controlled internal helpers also let the native complex module reuse paired
circular and hyperbolic evaluations without changing the public API.

The exponential evaluates a reduced increment with 13 coefficients and reconstructs it with five squarings.
Square root refines the hardware result with fused and double-double residual corrections.
Independent reference values in `tests/qfloat/test_qfloat.sql` cover reduction boundaries,
endpoint cancellation and finite arguments across the stored exponent range, with assertions in C.
Integer powers start with the first selected power instead of multiplying by an initial one, and use the
specialised square kernel throughout. They omit the final unused square and form negative exponent magnitudes
without signed overflow, including `INT_MIN`. Explicit self-products in the real mathematical algorithms also
use the square kernel rather than general multiplication.

Inverse tangent uses 17 directly indexed anchors `atan(j/16)` and a ten-coefficient Taylor tail.
Reciprocal reduction bounds the initial magnitude by one; the anchor transformation bounds the final argument
by `1/32`. The omitted alternating tail is at most `|t|^23/23`, below the rounding scale of the representation.
All constants are native double-double pairs in the C implementation. Tiny arguments, including signed zero,
retain their input; infinite arguments return signed pi/2.

`qf_atan2` divides the smaller coordinate by the larger one, avoiding quotient overflow and a second reciprocal.
Inverse sine and cosine use `sqrt((1-x)*(1+x))` rather than subtracting a rounded square from one.
Cosine's inverse forms its angle directly, preserving small results near `x = 1` without subtraction from pi/2.
The existing `atan2` axis convention remains: `y = 0, x < 0` returns +pi, and both coordinates zero return +0.

Inverse hyperbolic sine evaluates the positive magnitude and restores odd symmetry, avoiding cancellation
for negative arguments. Inverse hyperbolic cosine uses one square root of `(x-1)*(x+1)` near its endpoint.
Both compensate for low bits lost when forming `1+increment` before taking a logarithm, preserving
small results. Inverse hyperbolic tangent also uses logarithmic increments, with separate logarithms
when a subnormal complement would overflow a ratio. Arguments with magnitude at least one still return NaN.
For magnitudes above `2^54`, `asinh` and `acosh` use `log(|x|)+log(2)` with the appropriate sign, avoiding overflowing squares
or doubled inputs. Tiny inverse hyperbolic sine arguments retain their input, including signed zero.
Positive infinity remains infinity for those two functions; inverse hyperbolic sine also preserves negative infinity,
while inverse hyperbolic cosine rejects inputs below one.

### Formatting and Parsing

`qfloat_t` supports decimal parsing and high-precision formatting, making it
suitable for both numeric work and regression tests. The `%q`/`%Q` specifiers
extend `printf` for `qfloat_t` arguments passed by value.
Decimal parsing scales the significand directly, retaining trailing-component
precision when a long decimal significand has a small scientific exponent.
The `%q` formatter takes its digits and exponent directly from native decimal
conversion, avoiding a scientific-text round trip. The complex formatter shares
resolved real-format options through a controlled internal interface; public
format strings are parsed once, including dynamic width and precision.
Generated decimal digits are ASCII, so native output uses direct byte indexing
and copying rather than repeated grapheme scans.
With `qfloat-t.h` included, the [format module](format.md) additionally accepts `FMT(qfloat_value)` and
explicit `f`/`e`/`g` presentations. Those round the exact sum of the stored
binary components to nearest with ties to even, using native bounded integer
conversion. More digits reveal the stored approximation rather than adding
mathematical precision; existing `q`/`Q` conventions remain available.
Use `fmt_arg_qfloat()` for an explicit binding. No additional formatting
header or runtime registration is needed. Capturing allocates no memory;
the immutable module-owned adapter validates presentations and preserves native
rendering and borrowing rules.

## Tradeoffs

Compared with `double`, `qfloat_t` offers more precision at higher runtime cost.
Compared with arbitrary-precision libraries it is lighter-weight and simpler
to integrate into a C17 codebase.

## Platform Notes

`qfloat_t` is built on IEEE-754 `double` arithmetic and relies on the usual
double-double assumptions: predictable round-to-nearest behaviour, stable
error-free transforms, and the ordinary floating-point semantics expected on
modern x86_64-class CPUs.

Earlier compiler experiments on the project machine found `Ei`/`E1`
regressions with `-march=native -mtune=native`, while `-O2` and `-O2 -flto`
passed those checks. These observations describe the configurations tested.
The current root Makefile defaults to `RELEASE_OPT_FLAGS=-O2` for public
qfloat and qcomplex objects. The separate native Number backend uses its
own `-O3` numerical-object rule in `packaging/number.mk`.

The following targets use the current library build and its recorded flags:

- `make test_qfloat`
- `make memtest_qfloat`
- `make bench_qfloat_gamma_maths`

Changing release flags requires rebuilding and rechecking the affected objects;
the benchmark provenance records the flags used for each measurement.

---

## API Reference

All declarations are in `include/qfloat-t.h`.

### Constants

| Name | Value |
|---|---|
| `QF_NAN` | Not-a-number |
| `QF_INF` | +∞ |
| `QF_NINF` | -∞ |
| `QF_MAX` | Maximum finite `qfloat_t` value |
| `QF_PI` | π |
| `QF_2PI` | 2π |
| `QF_PI_2` | π/2 |
| `QF_PI_4` | π/4 |
| `QF_3PI_4` | 3π/4 |
| `QF_PI_6` | π/6 |
| `QF_PI_3` | π/3 |
| `QF_2_PI` | 2/π |
| `QF_E` | e |
| `QF_INV_E` | 1/e |
| `QF_LN2` | ln 2 |
| `QF_LN10` | ln 10 |
| `QF_INVLN2` | 1/ln 2 |
| `QF_SQRT_HALF` | √(1/2) |
| `QF_SQRT_PI` | √π |
| `QF_SQRT1ONPI` | √(1/π) |
| `QF_2_SQRTPI` | 2√(1/π) |
| `QF_INV_SQRT_2PI` | 1/√(2π) |
| `QF_LOG_SQRT_2PI` | ln √(2π) |
| `QF_LN_2PI` | ln(2π) |
| `QF_PHI` | golden ratio φ |
| `QF_EULER_MASCHERONI` | Euler–Mascheroni constant γ |

### Construction and Conversion

- `qfloat_t qf_from_double(double x)`  
  Construct a `qfloat_t` from a `double`. Exact: `hi = x`, `lo = 0`.

- `double qf_to_double(qfloat_t x)`  
  Convert a `qfloat_t` to the nearest `double`.

- `qfloat_t qf_from_string(const char *s)`  
  Parse a decimal string (integer, fractional, optional sign, scientific
  notation). Uses exact decimal accumulation for full precision.

- `string_t *qf_to_text(qfloat_t x)`
  Return a newly allocated string containing normalised scientific notation
  with 32 significant digits. The caller owns the returned `string_t` and must
  release it with `string_free()`.

- `string_t *qf_to_string(qfloat_t x)`
  Convenience alias for `qf_to_text(...)`.

### Comparison and Classification

- `bool qf_eq(qfloat_t a, qfloat_t b)` — true if `a == b`
- `bool qf_lt(qfloat_t a, qfloat_t b)` — true if `a < b`
- `bool qf_le(qfloat_t a, qfloat_t b)` — true if `a <= b`
- `bool qf_gt(qfloat_t a, qfloat_t b)` — true if `a > b`
- `bool qf_ge(qfloat_t a, qfloat_t b)` — true if `a >= b`
- `int  qf_cmp(qfloat_t a, qfloat_t b)` — returns -1, 0, or +1
- `int  qf_signbit(qfloat_t x)` — sign bit of `x`
- `bool qf_isnan(qfloat_t x)` — true if either component is IEEE-754 NaN
- `bool qf_isinf(qfloat_t x)` — true if `x` is ±∞
- `bool qf_isposinf(qfloat_t x)` — true if `x` is +∞
- `bool qf_isneginf(qfloat_t x)` — true if `x` is -∞

### Arithmetic

- `qfloat_t qf_neg(qfloat_t x)` — unary negation `-x`
- `qfloat_t qf_abs(qfloat_t x)` — absolute value `|x|`
- `qfloat_t qf_add(qfloat_t a, qfloat_t b)` — `a + b` using TwoSum + renormalisation
- `qfloat_t qf_add_double(qfloat_t x, double y)` — `x + y`
- `qfloat_t qf_sub(qfloat_t a, qfloat_t b)` — `a - b`
- `qfloat_t qf_mul(qfloat_t a, qfloat_t b)` — `a * b` using Dekker TwoProd
- `qfloat_t qf_mul_double(qfloat_t x, double a)` — `x * a`
- `qfloat_t qf_mul_pow10(qfloat_t x, int k)` — `x * 10^k` exactly
- `qfloat_t qf_div(qfloat_t a, qfloat_t b)` — `a / b` via Newton quotient
- `qfloat_t qf_sqr(qfloat_t x)` — `x^2` exactly
- `qfloat_t qf_floor(qfloat_t x)` — floor of `x`
- `qfloat_t qf_ldexp(qfloat_t x, int k)` — `x * 2^k`
- `qfloat_t qf_pow_int(qfloat_t x, int n)` — `x^n` by exponentiation-by-squaring; negative exponents supported
- `qfloat_t qf_pow(qfloat_t x, qfloat_t y)` — `x^y` via `exp(y * ln(x))`; returns NaN on domain error
- `qfloat_t qf_pow10(int n)` — `10^n` exactly

### Elementary Functions

- `qfloat_t qf_sqrt(qfloat_t x)` — square root via Newton refinement
- `qfloat_t qf_cubrt(qfloat_t x)` — principal real cube root, equivalent to `qf_root(x, 3)`; the real-only
  qfloat layer returns NaN for a negative radicand. Zero retains its sign, positive infinity remains positive
  infinity, and finite roots retain low components across the exponent range.
- `qfloat_t qf_root(qfloat_t x, unsigned int n)` — principal real `n`-th root for an integer order greater than one;
  returns NaN for a negative radicand or an invalid order. Positive infinity remains positive infinity.
- `qfloat_t qf_exp(qfloat_t x)` — natural exponential
- `qfloat_t qf_log(qfloat_t x)` — natural logarithm (`x > 0`)
- `qfloat_t qf_ln(qfloat_t x)` — shorthand for `qf_log(x)`
- `qfloat_t qf_log10(qfloat_t x)` — common logarithm (`x > 0`)
- `qfloat_t qf_lg(qfloat_t x)` — shorthand for `qf_log10(x)`
- `qfloat_t qf_hypot(qfloat_t x, qfloat_t y)` — `sqrt(x^2 + y^2)` without overflow
- `qfloat_t qf_sin(qfloat_t x)` — sine (radians)
- `qfloat_t qf_cos(qfloat_t x)` — cosine (radians)
- `qfloat_t qf_tan(qfloat_t x)` — tangent; NaN at poles
- `qfloat_t qf_sec(qfloat_t x)` — secant `1/cos(x)`
- `qfloat_t qf_cosec(qfloat_t x)` — cosecant `1/sin(x)`
- `qfloat_t qf_cot(qfloat_t x)` — cotangent `1/tan(x)`
- `qfloat_t qf_versin(qfloat_t x)` — versed sine `1 - cos(x)`
- `qfloat_t qf_vercos(qfloat_t x)` — versed cosine `1 + cos(x)`
- `qfloat_t qf_coversin(qfloat_t x)` — coversed sine `1 - sin(x)`
- `qfloat_t qf_covercos(qfloat_t x)` — coversed cosine `1 + sin(x)`
- `qfloat_t qf_haversin(qfloat_t x)` — haversine `(1 - cos(x)) / 2`
- `qfloat_t qf_havercos(qfloat_t x)` — havercosine `(1 + cos(x)) / 2`
- `qfloat_t qf_hacoversin(qfloat_t x)` — hacoversine `(1 - sin(x)) / 2`
- `qfloat_t qf_hacovercos(qfloat_t x)` — hacovercosine `(1 + sin(x)) / 2`
- `qfloat_t qf_asin(qfloat_t x)` — inverse sine
- `qfloat_t qf_acos(qfloat_t x)` — inverse cosine
- `qfloat_t qf_atan(qfloat_t x)` — inverse tangent
- `qfloat_t qf_asec(qfloat_t x)` — inverse secant
- `qfloat_t qf_acosec(qfloat_t x)` — inverse cosecant
- `qfloat_t qf_acot(qfloat_t x)` — inverse cotangent
- `qfloat_t qf_arcversin(qfloat_t x)` — inverse versed sine `acos(1 - x)`
- `qfloat_t qf_arcvercos(qfloat_t x)` — inverse versed cosine `acos(x - 1)`
- `qfloat_t qf_arccoversin(qfloat_t x)` — inverse coversed sine `asin(1 - x)`
- `qfloat_t qf_arccovercos(qfloat_t x)` — inverse coversed cosine `asin(x - 1)`
- `qfloat_t qf_archaversin(qfloat_t x)` — inverse haversine `acos(1 - 2x)`
- `qfloat_t qf_archavercos(qfloat_t x)` — inverse havercosine `acos(2x - 1)`
- `qfloat_t qf_archacoversin(qfloat_t x)` — inverse hacoversine `asin(1 - 2x)`
- `qfloat_t qf_archacovercos(qfloat_t x)` — inverse hacovercosine `asin(2x - 1)`
- `qfloat_t qf_atan2(qfloat_t y, qfloat_t x)` — four-quadrant inverse tangent
- `qfloat_t qf_sinh(qfloat_t x)` — hyperbolic sine
- `qfloat_t qf_cosh(qfloat_t x)` — hyperbolic cosine
- `qfloat_t qf_tanh(qfloat_t x)` — hyperbolic tangent
- `qfloat_t qf_sech(qfloat_t x)` — hyperbolic secant `1/cosh(x)`
- `qfloat_t qf_cosech(qfloat_t x)` — hyperbolic cosecant `1/sinh(x)`
- `qfloat_t qf_coth(qfloat_t x)` — hyperbolic cotangent `1/tanh(x)`
- `qfloat_t qf_asinh(qfloat_t x)` — inverse hyperbolic sine
- `qfloat_t qf_acosh(qfloat_t x)` — inverse hyperbolic cosine
- `qfloat_t qf_atanh(qfloat_t x)` — inverse hyperbolic tangent
- `qfloat_t qf_asech(qfloat_t x)` — inverse hyperbolic secant
- `qfloat_t qf_acosech(qfloat_t x)` — inverse hyperbolic cosecant
- `qfloat_t qf_acoth(qfloat_t x)` — inverse hyperbolic cotangent

### Special Functions

**Gamma family**

- `qfloat_t qf_gamma(qfloat_t x)` — Γ(x)
- `qfloat_t qf_lgamma(qfloat_t x)` — ln|Γ(x)|. Positive-branch inverses: `qf_lgammainv(y)` and `qf_lgammainv_m1(y)`.
- `qfloat_t qf_digamma(qfloat_t x)` — ψ(x) = d/dx ln Γ(x). Selected inverse: `qf_digammainv(y)`.
- `qfloat_t qf_qdigamma(qfloat_t q, qfloat_t x)` — the q-digamma ψ_q(x), using the real defining
  series for `0 < q < 1`, reciprocal-q continuation for `q > 1`, and ordinary digamma at `q = 1`
- `qfloat_t qf_trigamma(qfloat_t x)` — ψ'(x); pole at non-positive integers. Selected inverse: `qf_trigammainv(y)`.
- `qfloat_t qf_tetragamma(qfloat_t x)` — ψ''(x); pole at non-positive integers. Selected inverse: `qf_tetragammainv(y)`.
- `qfloat_t qf_polygamma(unsigned int order, qfloat_t x)` — ψ⁽ⁿ⁾(x)
- `qfloat_t qf_gammainv(qfloat_t y)` — increasing positive inverse gamma Γ₀⁻¹, returning x ≥ α ≈ 1.46163214497; `qf_gammainv(1)` is 2
- `qfloat_t qf_gammainv_m1(qfloat_t y)` — decreasing positive inverse gamma Γ₋₁⁻¹, returning 0 < x ≤ α; `qf_gammainv_m1(1)` is 1. The guarded solver requires y ≥ Γ(α) ≈ 0.8856031944 and returns NaN on invalid domains or unresolved work.
- `qfloat_t qf_lgammainv_m1(qfloat_t y)` — decreasing positive inverse of lnΓ(x), requiring y ≥ lnΓ(α); this is not the logarithm of `qf_gammainv_m1(y)`
- `qfloat_t qf_gammainc_lower(qfloat_t s, qfloat_t x)` — lower incomplete γ(s, x)
- `qfloat_t qf_gammainc_upper(qfloat_t s, qfloat_t x)` — upper incomplete Γ(s, x)
- `qfloat_t qf_gammainc_P(qfloat_t s, qfloat_t x)` — regularised P(s, x) = γ(s,x)/Γ(s)
- `qfloat_t qf_gammainc_Q(qfloat_t s, qfloat_t x)` — regularised Q(s, x) = Γ(s,x)/Γ(s)

For positive shape and argument, the lower-series recurrence follows
[DLMF 8.7.3](https://dlmf.nist.gov/8.7.E3), with term ratio `x/(s+n)`.
The upper continued fraction starts from `1/(x+1-s)` and uses coefficients `n*(s-n)` and `x+2*n+1-s`.
Both stop when their requested correction is small enough or the stored double-double result no longer changes.
Real-valued qcomplex calls share these real kernels.

**MARS-defined Lambert sum**

- `qfloat_t qf_lambert_S(a, q, z, r, s, N)` — MARS-defined Lambert sum; all arguments
  are `qfloat_t`. Non-positive orders with positive real bases use a real
  double-double kernel; other branches use the native complex kernel and return
  NaN when the principal result is non-real. Finite `q=1` sections of weight zero
  or one use exact polynomial moments. See [the definition, calculus and
  parameter limits](expression.md#mars-defined-lambert-sum).

**Zeta family**

- `qfloat_t qf_zeta(qfloat_t s)` — Riemann zeta ζ(s), analytically continued away from its pole at `s = 1`. Selected inverse: `qf_zetainv(y)`.
- `qfloat_t qf_zetap(qfloat_t s)` — derivative ζ′(s) with respect to `s`. Selected inverse: `qf_zetapinv(y)`.
- `qfloat_t qf_zetah(qfloat_t s, qfloat_t a)` — Hurwitz zeta ζ(s, a)
- `qfloat_t qf_zatahp(qfloat_t s, qfloat_t a)` — partial derivative ∂ζ(s, a)/∂s

The trailing `p` consistently denotes differentiation with respect to the
first argument. The real Hurwitz implementation requires a positive shift
`a`; its meromorphic continuation in `s` retains the pole at `s = 1`.

Euler–Maclaurin corrections reuse successive products and endpoint powers.
Value-only calls omit derivative work; derivative calls retain the product
derivative even when a rising-product factor is zero. These optimisations do
not change the fixed truncation or supported domain.

**Error functions**

- `qfloat_t qf_erf(qfloat_t x)` — error function
- `qfloat_t qf_erfc(qfloat_t x)` — complementary error function
- `qfloat_t qf_erfinv(qfloat_t x)` — inverse error function
- `qfloat_t qf_erfcinv(qfloat_t x)` — inverse complementary error function

Small `erf` arguments use a fixed odd polynomial rather than an iterative division-based series. Central
`erfc` values use directly indexed Taylor expansions of `exp(x*x)*erfc(x)` at integer centres, with packed
coefficient rows and no unused slots. The coefficients were rounded from 512-bit MPFR calculations; native
evaluation has no MPFR dependency. The polynomial truncation errors lie well below double-double rounding.

The functions share one continued fraction beyond the central range. A decaying exponential replaces division
by an overflowing positive exponential, and delayed power-of-two scaling preserves complementary probabilities
through the subnormal range. `erfc` no longer discards representable tails above 26.3; the same correction
preserves small negative-tail normal CDF values. Signed zero is preserved by `erf`, and the error functions and
normal PDF, CDF and log-PDF classify NaN and infinite arguments before unsafe arithmetic. Native exponent limits
still apply, and subnormal results necessarily have fewer significant digits.

For an upper-tail probability, use `qf_normal_cdf(qf_neg(x))` directly. Subtracting a stored near-one CDF
can recover only the precision carried by its trailing machine double, rather than a full double-double tail.

Inverse erf uses the reduced Halley correction and recognises unchanged values or deterministic rounding cycles.
It keeps the iterate with the smallest computed residual instead of repeating iterations at the native rounding
limit. Near-one inverse-erf arguments and small inverse-erfc probabilities use complementary residuals, avoiding
loss of precision through subtraction from one. The correction tolerance and initial endpoint restrictions remain.

Both inverse functions use directly indexed inverse Taylor polynomials for central arguments, avoiding
rounding-limited iteration. Their coefficients come from 512-bit arithmetic, with positive-coefficient
remainder bounds below `1e-39`; packed rows omit unused slots and evaluation uses native double-double arithmetic.
Exact table centres return their stored double-double inverse directly.
Outside that range they share a machine-double starting approximation, polished before double-double
Halley refinement. This keeps logarithms and square roots used only for the starting guess out of the
double-double path. `erfcinv` refines the original probability once, avoiding a completed inverse-erf solve
followed by a second solve. Final iterative refinement and its stopping rules still use double-double arithmetic.

**Bessel functions**

- `qfloat_t qf_bessel_J(qfloat_t order, qfloat_t argument)` — Bessel function of the first kind J_order(argument), for real order and argument
- `qfloat_t qf_bessel_Y(qfloat_t order, qfloat_t argument)` — Bessel function of the second kind Y_order(argument), for real order and argument

The J function uses qfloat arithmetic. The Y function delegates to the
[guarded number-layer evaluator](number.md#bessel-y) and rounds its
multiprecision result to double-double precision. Integer orders use native real kernels;
non-integer orders use the J/Y connection formula with extra precision near
integer orders. Orders must have magnitude at most 1000. Non-integer orders
also require arguments at most 1000; integer orders support larger finite
positive arguments. Negative arguments return NaN: use
[`qc_bessel_Y`](qcomplex.md#bessel-y) for their principal complex values.
At zero argument, negative half-integer orders return zero; other orders,
including Y₀, return NaN. Non-finite inputs and exhausted numerical guards
also return NaN.

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    qfloat_t value = qf_bessel_Y(QF_ZERO, QF_ONE);
    fmt_print("Y_0(1) = {value:.15f}\n", FMT(value, qf_to_double(value)));
    return 0;
}
```

```text
Y_0(1) = 0.088256964215677
```

**Lommel function**

- `qfloat_t qf_lommel_S(qfloat_t mu, qfloat_t nu, qfloat_t argument)` — lower-case Lommel function s_mu,nu(argument), evaluated from its convergent series

**Lambert W**

- `qfloat_t qf_lambert_W0(qfloat_t x)` — principal branch W₀(x)
- `qfloat_t qf_lambert_Wm1(qfloat_t x)` — branch W₋₁(x)
- `qfloat_t qf_productlog(qfloat_t x)` — alias for `qf_lambert_W0`

**Beta and binomial**

- `qfloat_t qf_beta(qfloat_t a, qfloat_t b)` — B(a, b)
- `qfloat_t qf_logbeta(qfloat_t a, qfloat_t b)` — ln B(a, b)
- `qfloat_t qf_binomial(qfloat_t a, qfloat_t b)` — generalised binomial coefficient.
  Bounded non-negative integer lower arguments use the falling product, including fractional and negative upper
  arguments: C(0.5, 2) = −0.125. Non-integral lower arguments use signed log-gamma continuation.
- `qfloat_t qf_beta_pdf(qfloat_t x, qfloat_t a, qfloat_t b)` — beta distribution PDF
- `qfloat_t qf_logbeta_pdf(qfloat_t x, qfloat_t a, qfloat_t b)` — log beta distribution PDF

**Normal distribution**

- `qfloat_t qf_normal_pdf(qfloat_t x)` — φ(x), standard normal PDF. Selected inverse: `qf_normal_pdfinv(y)`.
- `qfloat_t qf_normal_cdf(qfloat_t x)` — Φ(x), standard normal CDF
- `qfloat_t qf_normal_logpdf(qfloat_t x)` — ln φ(x). Selected inverse: `qf_normal_logpdfinv(y)`.

The standard normal CDF uses `erfc(-x/sqrt(2))/2` to retain small negative-tail
probabilities without subtracting nearly equal quantities.

**Exponential integrals**

- `qfloat_t qf_Ei(qfloat_t x)` — Ei(x) = −PV∫_{-x}^∞ (e^{-t}/t) dt, principal value; branch cut on (−∞, 0]. Selected inverse: `qf_invEi(y)`.
- `qfloat_t qf_Li(qfloat_t x)` — logarithmic integral Li(x) = Ei(ln(x)), using the principal branch. Selected inverse: `qf_invLi(y)`.
- `qfloat_t qf_E1(qfloat_t x)` — E₁(x) = ∫_x^∞ (e^{-t}/t) dt, for x > 0. Selected inverse: `qf_invE1(y)`.

**Polylogarithms**

- `qfloat_t qf_dilog(qfloat_t x)` — principal dilogarithm Li₂(x). Selected inverse: `qf_diloginv(y)`.
- `qfloat_t qf_clausen2(qfloat_t theta)` — real periodic Clausen function Cl₂(θ). Selected inverse: `qf_clausen2inv(y)`.
- `qfloat_t qf_clausen(unsigned long order, qfloat_t theta)` — positive integer-order Clausen family, evaluated using real arithmetic
- `qfloat_t qf_polylog1(qfloat_t x)` — order-one polylogarithm Li₁(x) = −ln(1−x) on the real principal branch. Selected inverse: `qf_polylog1inv(y)`.
- `qfloat_t qf_polylog(qfloat_t s, qfloat_t x)` — polylogarithm Li_s(x) for integer real orders currently supported by the implementation
- `qfloat_t qf_lerch_phi(qfloat_t z, qfloat_t s, qfloat_t a)` — Lerch transcendent Φ(z,s,a) in the defining disc |z| < 1, with exact reductions at z = 0, z = 1 and s = 0
- `qfloat_t qf_harmonic_poly(unsigned long degree, qfloat_t argument)` — finite harmonic polynomial Hₙ(x) = Σₖ₌₁ⁿ xᵏ/k
- `qfloat_t qf_legendre_chi(qfloat_t s, qfloat_t x)` — Legendre chi χ_s(x) for integer real orders currently supported by the implementation

For Lerch Phi, orders representable by the supported integer-power kernel use
integer powers directly inside the series. Other orders retain the general
power calculation; the convergence domain and double-double output are unchanged.

**Clausen functions**

`qf_clausen(order, theta)` selects a positive integer order;
`qf_clausen2(theta)` is exactly `qf_clausen(2, theta)`. These C names differ
from the [expression parser's spellings](expression.md#clausen-functions):
MARS Lab accepts both `clausen(theta)` and `clausen2(theta)` for order two,
and `Cl(n,theta)` for an explicit order.

The Clausen functions take angles in radians and are `2*pi`-periodic. For a
positive integer order, even orders use the sine Fourier series and odd orders
use the cosine Fourier series:

$\quad\begin{array}{l}\displaystyle \operatorname{Cl}_{2m}(\theta)=\sum_{k=1}^{\infty}\frac{\sin(k\theta)}{k^{2m}}, \qquad \operatorname{Cl}_{2m-1}(\theta)=\sum_{k=1}^{\infty}\frac{\cos(k\theta)}{k^{2m-1}}.\end{array}$

Order one is `-ln(2*abs(sin(theta/2)))`, with logarithmic poles at multiples
of `2*pi`. Higher orders are continuous on the real axis. Evaluation uses
convergent log-sine expansions and accurate periodic range reduction, entirely
in native real arithmetic. Order zero and non-finite angles return NaN.

**Hypergeometric families**

- `qfloat_t qf_hypergeometric_pFq(const qfloat_t *upper, size_t upper_count, const qfloat_t *lower, size_t lower_count, qfloat_t argument)` — generalised hypergeometric pFq; either parameter array may be `NULL` when its count is zero
- `qfloat_t qf_lauricella_F(qfloat_t a, const qfloat_t *b, qfloat_t c, const qfloat_t *x, size_t variable_count)` — Lauricella F_D in the implemented convergence polydisc
- `qfloat_t qf_appell_F1(qfloat_t a, qfloat_t b1, qfloat_t b2, qfloat_t c, qfloat_t x, qfloat_t y)` — Appell F₁, implemented as the two-variable Lauricella F_D member
- `qfloat_t qf_appell_F2(a, b1, b2, c1, c2, x, y)` — Appell F₂; every argument has type `qfloat_t`.
- `qfloat_t qf_appell_F3(a1, a2, b1, b2, c, x, y)` — Appell F₃; every argument has type `qfloat_t`.
- `qfloat_t qf_appell_F4(a, b, c1, c2, x, y)` — Appell F₄; every argument has type `qfloat_t`.

F₂–F₄ evaluate the defining series in `|x|+|y|<1`, `max(|x|,|y|)<1`, and
`sqrt(|x|)+sqrt(|y|)<1`, respectively, and finite terminating polynomials beyond those regions.
They use native double-double arithmetic. Non-positive integer lower parameters, unsupported
continuation, non-finite inputs, excessive parameter bounds, severe cancellation or exhausted
degree/storage budgets return NaN. See the [runnable cross-module Appell example](number.md#appell-functions-f₂-f₃-and-f₄)
for an example and its output; use qcomplex for supported complex values.

The defining series use convergence tests and grow temporary storage only as
needed; they do not reserve a fixed maximum-sized term array. The qfloat
hypergeometric implementation remains independent of MPFR and MPC. This does
not describe every special function: Bessel Y/I/K and Struve H/L delegate to
guarded number-layer kernels that use multiprecision internally.

Input and output for a simple pFq identity:

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    qfloat_t x = qf_from_string("0.2");
    qfloat_t value = qf_hypergeometric_pFq(NULL, 0, NULL, 0, x);
    fmt_print("0F0(0.2) = {value:.34q}\n", FMT(value));
    return 0;
}
```

```text
0F0(0.2) = 1.2214027581601698339210719946396940
```

### Selected special-function inverses

The following APIs share the [number module's selected inverse branches](number.md#selected-special-function-inverses):

| Family | APIs |
| --- | --- |
| Zeta | `qf_zetainv`, `qf_zetapinv`, `qf_invzetah_s`, `qf_invzetah_a` |
| Indexed zeta | `qf_zetainvn(y, n)` returns NaN: its non-real result requires `qc_zetainvn` or `num_zetainvn`. |
| Gamma | `qf_digammainv`, `qf_trigammainv`, `qf_tetragammainv`, `qf_gammainv`, `qf_gammainv_m1`, `qf_lgammainv`, `qf_lgammainv_m1`, `qf_factorialinv` |
| Exponential integrals | `qf_invE1`, `qf_invEi`, `qf_invLi` |
| Polylogarithms | `qf_diloginv`, `qf_polylog1inv`, `qf_clausen2inv` |
| Density and signal | `qf_normal_pdfinv`, `qf_normal_logpdfinv`, `qf_invsinc` |

Each unary function accepts and returns `qfloat_t`; the Hurwitz functions accept
the target followed by the fixed shift or exponent. The Number-backed adapters
preserve both input components, use a participating budget of 106 bits and
convert the result back to double-double.
There is no decimal-string conversion and no change to the caller's precision.
Invalid real domains, non-finite inputs or unresolved guarded work return NaN.
The decreasing gamma inverse, both log-gamma inverses and inverse factorial share the
[real inverse-gamma solver](number.md#selected-special-function-inverses),
including its enclosed minimum, staged Newton work and final root-rounding checks.

`qf_gammainv` retains a separate fixed double-double Newton implementation.
It checks an approximate stored minimum, uses log-gamma refinement for targets
at most 100 and gamma refinement above 100, and returns its final iterate after
at most 20 or 10 steps respectively. It has no independent final residual
certificate, so targets near the minimum and exhausted iteration budgets do not
carry the guarded Number solver's rounding guarantee.

See the [current qfloat table](#benchmark-coverage) for the measured 106-bit
profile. The [historical inverse timings](benchmarks.md#historical-special-function-inverse-timings)
retain earlier implementations and protocols.
For example, `qf_factorialinv(qf_from_double(120))` returns 5, while
`qf_invsinc(QF_ZERO)` returns 1 for the normalised sinc branch.

### Modified Bessel K

`qf_bessel_K(order, argument)` evaluates K of a finite real order at a positive
real argument. Both input magnitudes must be at most 1000. Zero or negative
arguments, non-finite operands and exhausted numerical guards return `QF_NAN`.
Use [the complex API](qcomplex.md#modified-bessel-k) when a complex branch value
is required.

The wrapper calls [the number-layer evaluator](number.md#modified-bessel-k),
which uses guarded multiprecision internally, and rounds its result to qfloat.
The public result remains a double-double value; it does not acquire an
arbitrary-precision representation.

### Modified Bessel I

`qf_bessel_I(order, argument)` evaluates the real modified Bessel function of
the first kind, including `I_0(x)` by passing order zero. Positive arguments
accept any finite real order. Negative arguments require integral order and
obey `I_n(-x) = (-1)^n I_n(x)`. Negative integer orders satisfy `I_-n(x) = I_n(x)`;
their vanishing initial reciprocal-gamma coefficients are handled explicitly.
At zero, order zero gives one, positive orders and negative integer orders
give zero, and other orders return NaN.

The implementation uses [DLMF 10.25.2](https://dlmf.nist.gov/10.25.E2), sharing
the [guarded number-layer series](number.md#modified-bessel-i) and complex
gamma calculation with Struve L. Both input magnitudes must be at most 1000.
Non-finite inputs, non-real branches, undefined zero limits and exhausted
numerical guards return NaN. Work precision is limited to 65536 bits and the
forward sum to series index 20000. Results are unscaled; final qfloat conversion
can overflow to infinity or underflow to zero. There is no asymptotic kernel.

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    qfloat_t bessel = qf_bessel_I(QF_ZERO, QF_ONE);
    fmt_print("I_0(1) = {bessel:.16q}\n", FMT(bessel));
    return 0;
}
```

```text
I_0(1) = 1.2660658777520083
```

### Ordinary Struve H

`qf_struve_H(order, argument)` evaluates the unscaled ordinary Struve function
`H_order(argument)`. Positive arguments accept finite real orders. Negative
arguments require integral orders, with `H_n(-x) = (-1)^(n+1) H_n(x)`; use
[qcomplex](qcomplex.md#ordinary-struve-h) for other negative arguments.

The [guarded number-layer series](number.md#ordinary-struve-h) follows
[DLMF 11.2.1](https://dlmf.nist.gov/11.2.E1), with alternating coefficients
and the correct shifted-seed sign. Negative half-integer orders retain the
non-zero tail after reciprocal-gamma zeros. At zero, orders greater than
`-1` and orders `-3/2, -5/2, ...` give zero; order `-1` gives `2/pi`.
Other zero limits return NaN.

Both input magnitudes must be at most 1000. The shared kernel rejects work
above 65536 bits, series beyond index 20000, non-finite inputs, non-real
branches, unresolved zeros and failed convergence or cancellation guards.
These failures and number-layer exponent overflow/underflow return NaN.
Final double-double conversion can overflow to infinity or underflow to
zero. No scaled or large-argument asymptotic evaluator is provided; the
input bounds do not guarantee success at every point.

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    qfloat_t ordinary = qf_struve_H(QF_ZERO, QF_ONE);
    fmt_print("H_0(1) = {ordinary:.15q}\n", FMT(ordinary));
    return 0;
}
```

```text
H_0(1) = 0.568656627048288
```

### Modified Struve L

`qf_struve_L(order, argument)` evaluates the real modified Struve function
`L_order(argument)`. Positive arguments accept any finite real order; negative
arguments require integral order, with parity `L_n(-x) = (-1)^(n+1) L_n(x)`.
Use [the complex API](qcomplex.md#modified-struve-l) for other negative arguments.

The implementation follows [DLMF 11.2.2](https://dlmf.nist.gov/11.2.E2), using
the [number-layer guarded series](number.md#modified-struve-l) and rounding to
double-double precision. In particular, orders `-3/2, -5/2, ...` retain the
non-zero tail after the initial reciprocal-gamma coefficients vanish.
At zero, the result is zero for orders greater than `-1` and for these
exceptional half-integers; order `-1` gives `2/pi`. Other zero limits return NaN.

Both input magnitudes must be at most 1000. Non-finite inputs, non-real
branches, undefined zero limits, exhausted convergence or cancellation guards,
and number-layer exponent overflow or underflow return NaN. Final conversion
to qfloat can overflow to infinity or underflow to zero. These are unscaled
values; there is no asymptotic large-argument implementation. The numerical
kernel uses MARS's native number-layer arithmetic, as does `qf_bessel_K`.

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    qfloat_t value = qf_struve_L(QF_ZERO, QF_ONE);
    fmt_print("L_0(1) = {value:.16q}\n", FMT(value));
    return 0;
}
```

```text
L_0(1) = 0.7102431859378909
```

### Formatted Output

Pass `qfloat_t` values **by value** to `%q`/`%Q` specifiers.

- `int qf_printf(const char *fmt, ...)` — deprecated stdout compatibility formatter; use `fmt_print()` with `FMT()`
- `int qf_sprintf(char *out, size_t n, const char *fmt, ...)` — like `snprintf`
- `int qf_vsprintf(char *out, size_t n, const char *fmt, va_list ap)` — `va_list` variant

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    qfloat_t x = qf_from_string("1");
    qfloat_t w = qf_lambert_W0(x);
    fmt_print("W0(1) = {w:.34q}\n", FMT(w));   // 34 significant digits
    fmt_print("W0(1) = {w:Q}\n", FMT(w));    // scientific notation
    return 0;
}
```

```text
W0(1) = 0.5671432904097838729999686622103525
W0(1) = 5.671432904097838729999686622103525E-1
```

---

### `qf_from_text()`

Creates or reconstructs the public value described by from text.

```c
qfloat_t qf_from_text(const string_t *text);
```

### `qf_get_exponent2()`

Returns the public result described by get exponent2.

```c
long qf_get_exponent2(qfloat_t x);
```

### `qf_inline_quick_two_sum()`

Stores the rounded sum in `s` and its rounding residual in `e`, assuming the
magnitude of `a` is at least that of `b`. This is now an out-of-line library
function; its existing name is retained for source compatibility.

```c
void qf_inline_quick_two_sum(double a, double b, double *s, double *e);
```

### `qf_inline_renorm()`

Renormalises a leading component and a smaller residual into a double-double
value. This is an out-of-line library function with its existing name retained.

```c
qfloat_t qf_inline_renorm(double hi, double lo);
```

### `qf_inline_two_sum()`

Stores the rounded sum in `s` and its rounding residual in `e`. This is an
out-of-line library function with its existing name retained.

```c
void qf_inline_two_sum(double a, double b, double *s, double *e);
```

The public arithmetic functions `qf_add`, `qf_sub`, `qf_mul` and `qf_div` also
use their out-of-line library implementations. Their error-free transformations
and arithmetic ordering are unchanged. Clients must link the MARS library;
`MARS_QFLOAT_IMPLEMENTATION` and `MARS_QFLOAT_NO_INLINE_DIV` no longer select
separate header implementations.

### `qf_sprintf_text()`

Returns the public result described by sprintf text.

```c
string_t *qf_sprintf_text(const char *fmt, ...);
```

### `qf_vsprintf_text()`

Returns the public result described by vsprintf text.

```c
string_t *qf_vsprintf_text(const char *fmt, va_list ap);
```

## Benchmark Coverage

The persistent catalogue measures `qfloat_t` arithmetic, elementary and special
functions at approximately **106 bits**.

This is the representation's nominal precision, not a universal correct-rounding
guarantee for every special function. Independent comparisons preserve strict
rounding mismatches explicitly and omit their speed ratios.

Persistent timings are now recorded by `make bench-db ARGS='run'` and published
with `make bench-db ARGS='update-docs'`. These tables identify the exact run,
machine, backend and precision. See [the benchmark guide](benchmarks.md#persistent-mathematical-benchmarks)
for selection, interruption recovery and raw sample storage.

<!-- MARS-BENCHMARKS:BEGIN -->
Benchmark run **635**, 2027-01-01T17:29:08.168Z (UTC).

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

Catalogue coverage comes from the full run above. Each timing cell uses the newest completed observation for the identical operands, profile and precision in the same machine, CPU, system, compiler, build flags and timing protocol. New failures and timeouts replace earlier successes; retained outlier flags are preserved. Filtered confirmations may have different sample counts, recorded with their run in the benchmark database. Explicit run reports remain historical.

### `qfloat`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678 | 3.1 µs |
| Ei | 2.345678 | 3.5 µs |
| Li | 2.345 | 3.0 µs |
| abs | 0.7 | 2.9 ns |
| acos | 0.7 | 621.5 ns |
| acosec | 2.345 | 634.4 ns |
| acosech | 0.7 | 730.4 ns |
| acosh | 2.345 | 743.1 ns |
| acot | 0.7 | 500.9 ns |
| acoth | 2.345 | 575.9 ns |
| add | 0.7, 0.7 | 8.5 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 78.8 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 511.4 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 863.4 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 342.0 µs |
| arccovercos | 0.5 | 637.9 ns |
| arccoversin | 0.5 | 635.4 ns |
| archacovercos | 0.5 | 26.1 ns |
| archacoversin | 0.5 | 25.4 ns |
| archavercos | 0.5 | 128.7 ns |
| archaversin | 0.5 | 125.7 ns |
| arcvercos | 0.5 | 638.3 ns |
| arcversin | 0.5 | 626.5 ns |
| asec | 2.345 | 636.6 ns |
| asech | 0.7 | 665.2 ns |
| asin | 0.7 | 633.1 ns |
| asinh | 0.7 | 733.8 ns |
| atan | 0.7 | 504.6 ns |
| atan2 | 0.5, -0.75 | 512.6 ns |
| atanh | 0.7 | 505.1 ns |
| bessel_I | 2, 0.7 | 2.9 µs |
| bessel_J | 2, 0.7 | 1.4 µs |
| bessel_K | 2, 0.7 | 14.4 µs |
| bessel_Y | 2, 0.7 | 14.5 µs |
| beta | 2.3, 4.5 | 5.3 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 8.6 µs |
| binomial | 5, 2 | 138.5 ns |
| chebyshev_Tn | 2, 0.7 | 39.2 ns |
| chebyshev_Un | 2, 0.7 | 40.5 ns |
| circ | 0.7 | 16.6 ns |
| clausen | 3, 0.7 | 8.6 µs |
| clausen2 | 0.7 | 2.3 µs |
| clausen2inv | 0.5 | 45.2 µs |
| cos | 0.7 | 541.1 ns |
| cosec | 0.7 | 534.7 ns |
| cosech | 0.7 | 715.1 ns |
| cosh | 0.7 | 657.0 ns |
| cot | 0.7 | 953.0 ns |
| coth | 0.7 | 805.5 ns |
| covercos | 0.7 | 655.5 ns |
| coversin | 0.7 | 525.5 ns |
| cubrt | 0.7 | 288.9 ns |
| digamma | 2.345 | 2.7 µs |
| digammainv | 1 | 120.2 µs |
| dilog | 0.7 | 6.0 µs |
| diloginv | 0.5 | 40.6 µs |
| div | 0.7, 0.7 | 14.9 ns |
| erf | 0.7 | 1.3 µs |
| erfc | 0.7 | 1.3 µs |
| erfcinv | 0.5 | 44.9 ns |
| erfinv | 0.5 | 33.5 ns |
| exp | 1.23456789 | 704.8 ns |
| factorialinv | 2 | 29.6 µs |
| floor | 0.7 | 18.6 ns |
| gamma | 2.345 | 1.7 µs |
| gammainc_P | 2.3, 1.4 | 6.2 µs |
| gammainc_Q | 2.3, 1.4 | 6.3 µs |
| gammainc_lower | 2.3, 1.4 | 9.2 µs |
| gammainc_upper | 2.3, 1.4 | 7.7 µs |
| gammainv | 9.5 | 46.6 µs |
| gammainv_m1 | 2 | 46.8 µs |
| hacovercos | 0.7 | 497.9 ns |
| hacoversin | 0.7 | 521.2 ns |
| harmonic_poly | 2, 0.7 | 75.3 ns |
| havercos | 0.7 | 503.7 ns |
| haversin | 0.7 | 641.5 ns |
| hermite_Hn | 2, 0.7 | 49.7 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.0 µs |
| hypot | 0.7, 1.2 | 146.6 ns |
| invE1 | 0.25 | 48.4 µs |
| invEi | 1 | 30.8 µs |
| invLi | 1 | 70.5 µs |
| invsinc | 0.5 | 17.0 µs |
| invzetah_a | 1, 2 | 234.3 µs |
| invzetah_s | 1, 1.5 | 535.8 µs |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 11.8 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 333.8 ns |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 49.4 µs |
| lambert_S (unit-circle base) | 0.001 | 393.8 µs |
| lambert_W0 | 0.7 | 38.6 µs |
| lambert_Wm1 | -0.2 | 6.5 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 16.4 µs |
| ldexp | 1.23456789, 3 | 12.3 ns |
| legendre_chi | 2, 0.7 | 14.3 µs |
| lerch_phi | 0.3, 2, 1.4 | 6.0 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 20.1 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 21.5 µs |
| lg | 2.345678 | 592.3 ns |
| lgamma | 2.345 | 3.3 µs |
| lgammainv | 1 | 37.5 µs |
| lgammainv_m1 | 1 | 37.8 µs |
| ln | 2.345678 | 493.5 ns |
| log | 2.345678 | 422.0 ns |
| log10 | 2.345678 | 651.3 ns |
| logbeta | 2.3, 4.5 | 12.4 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 7.3 µs |
| lommel_S | 0.5, 0.7, 1.2 | 3.1 µs |
| mul | 0.7, 0.7 | 8.2 ns |
| mul_pow10 | 1.23456789, 3 | 42.1 ns |
| neg | 0.7 | 2.3 ns |
| normal_cdf | 0.7 | 1.4 µs |
| normal_logpdf | 0.7 | 36.0 ns |
| normal_logpdfinv | -2 | 765.0 ns |
| normal_pdf | 0.7 | 818.2 ns |
| normal_pdfinv | 0.125 | 2.7 µs |
| polygamma | 3, 2.345 | 3.2 µs |
| polylog | 2, 0.7 | 5.8 µs |
| polylog1 | 0.7 | 488.8 ns |
| polylog1inv | 0.5 | 2.2 µs |
| pow | 1.23456789, 3.5 | 1.4 µs |
| pow10 | 3 | 27.9 ns |
| pow_int | 1.23456789, 3 | 28.9 ns |
| pow_integer | 1.23456789, 3 | 41.3 ns |
| productlog | 0.7 | 122.0 µs |
| qdigamma | 0.5, 2.3 | 12.1 µs |
| rect | 0.7 | 19.0 ns |
| root | 1.2345, 3 | 324.7 ns |
| round | 0.7 | 49.7 ns |
| roundn | 1.23456789, 3 | 549.3 ns |
| rounds | 1.23456789, 3 | 759.5 ns |
| sec | 0.7 | 558.5 ns |
| sech | 0.7 | 702.2 ns |
| sgn | 0.7 | 8.9 ns |
| sin | 0.567 | 513.1 ns |
| sinc | 0.7 | 649.1 ns |
| sinh | 0.7 | 800.4 ns |
| sqr | 0.7 | 7.4 ns |
| sqrt | 1.23456789 | 51.1 ns |
| step | 0.7 | 10.1 ns |
| struve_H | 2, 0.7 | 7.6 µs |
| struve_L | 2, 0.7 | 10.3 µs |
| sub | 0.7, 0.7 | 8.5 ns |
| tan | 0.7 | 1.1 µs |
| tanh | 0.7 | 758.5 ns |
| tetragamma | 2.345 | 2.5 µs |
| tetragammainv | -1 | 104.2 µs |
| tri | 0.7 | 14.8 ns |
| trigamma | 2.345 | 1.9 µs |
| trigammainv | 1 | 157.5 µs |
| vercos | 0.7 | 506.9 ns |
| versin | 0.7 | 527.1 ns |
| zatahp | 2.3, 1.4 | 106.9 µs |
| zatahp (integer order) | -4, 0.75 | 37.6 µs |
| zeta | 2.345 | 79.4 µs |
| zetah | 2.3, 1.4 | 86.9 µs |
| zetainv | 2 | 976.6 µs |
| zetap | 2.345 | 85.7 µs |
| zetapinv | -1 | 4.203 ms |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 635 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue coverage above comes from run 635, with compatible later timing updates. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### qfloat (106 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 106 bits | 3.5 µs | 23.9 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| abs | 0.7 | 106 bits | 2.9 ns | 33.5 ns | 0.087× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 106 bits | 621.5 ns | 6.7 µs | 0.093× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 106 bits | 743.1 ns | 3.3 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| add | 0.7, 0.7 | 106 bits | 8.5 ns | 42.9 ns | 0.197× | 635 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 106 bits | 633.1 ns | 6.6 µs | 0.096× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 106 bits | 733.8 ns | 4.1 µs | 0.180× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 106 bits | 504.6 ns | 4.2 µs | 0.120× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 106 bits | 512.6 ns | 5.9 µs | 0.088× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 106 bits | 505.1 ns | 3.3 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_J | 2, 0.7 | 106 bits | 1.4 µs | 7.0 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_Y | 2, 0.7 | 106 bits | 14.5 µs | 15.0 µs | 0.965× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 106 bits | 5.3 µs | 135.5 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cos | 0.7 | 106 bits | 541.1 ns | 1.1 µs | 0.478× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 106 bits | 534.7 ns | 1.7 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosech | 0.7 | 106 bits | 715.1 ns | 1.7 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosh | 0.7 | 106 bits | 657.0 ns | 1.5 µs | 0.424× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 106 bits | 953.0 ns | 2.3 µs | 0.411× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 106 bits | 805.5 ns | 2.0 µs | 0.404× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 106 bits | 288.9 ns | 592.4 ns | 0.488× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 106 bits | 2.7 µs | 34.2 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| dilog | 0.7 | 106 bits | 6.0 µs | 24.6 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| div | 0.7, 0.7 | 106 bits | 14.9 ns | 66.0 ns | 0.226× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 106 bits | 1.3 µs | 6.0 µs | 0.216× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 106 bits | 1.3 µs | 7.6 µs | 0.167× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 106 bits | 704.8 ns | 1.7 µs | 0.409× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 106 bits | 18.6 ns | 37.8 ns | 0.492× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 106 bits | 1.7 µs | 17.2 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| hypot | 0.7, 1.2 | 106 bits | 146.6 ns | 310.0 ns | 0.473× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 106 bits | 592.3 ns | 15.0 µs | 0.040× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 106 bits | 3.3 µs | 16.9 µs | 0.197× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 106 bits | 493.5 ns | 3.5 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log | 2.345678 | 106 bits | 422.0 ns | 3.2 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log10 | 2.345678 | 106 bits | 651.3 ns | 16.0 µs | 0.041× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 106 bits | 8.2 ns | 61.8 ns | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| neg | 0.7 | 106 bits | 2.3 ns | 38.9 ns | 0.059× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 106 bits | 1.4 µs | 4.6 µs | 0.310× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 106 bits | 28.9 ns | 339.8 ns | 0.085× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 106 bits | 41.3 ns | 335.4 ns | 0.123× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 106 bits | 49.7 ns | 49.1 ns | 1.011× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 106 bits | 558.5 ns | 1.4 µs | 0.388× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 106 bits | 702.2 ns | 2.1 µs | 0.333× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 106 bits | 513.1 ns | 1.7 µs | 0.301× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 106 bits | 800.4 ns | 1.5 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqr | 0.7 | 106 bits | 7.4 ns | 46.5 ns | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqrt | 1.23456789 | 106 bits | 51.1 ns | 66.6 ns | 0.768× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 106 bits | 8.5 ns | 35.0 ns | 0.242× | 635 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 106 bits | 1.1 µs | 1.9 µs | 0.606× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 106 bits | 758.5 ns | 1.5 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| zeta | 2.345 | 106 bits | 79.4 µs | 232.2 µs | 0.342× | 635 | 7/7 | MPFR 4.2.2; direct |

### Comparison run provenance

Each row above uses both timings from its stated run. Source fingerprints identify the builds measured; older observations remain historical evidence, not a claim about unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 635 | 2027-01-01T17:29:08.168Z | `58e68cad80033befe60b5843481c0f3db54da611ec60d991d374cfb3bb8e2837` | `adff2a4a9b4e9ef72b066f91092a4fa97714cceea52f6c7d999e024936fb2e18` | `8ba2a68fdeccb82b2165fef00d00ff0d534f2fcc1d58258816756e8d67f6f0f7` |

<!-- MARS-BENCHMARKS:END -->

The `lambert_S` rows in the generated table above measure the infinite sum,
constant base, finite section and unit-circle workloads at approximately **106 bits**.
The unit-circle workload constructs a complex base; the other real workloads use
positive real bases and non-positive orders. See the
[stored operands and multiprecision timings](number.md#mars-defined-lambert-sum-timings).

For a broader benchmark overview, see
[`docs/benchmarks.md`](./benchmarks.md).


## Chebyshev and Hermite polynomials

| API | Family |
| :--- | :--- |
| `qf_chebyshev_Tn` | First-kind Chebyshev, $T_0=1$, $T_1=x$ |
| `qf_chebyshev_Un` | Second-kind Chebyshev, $U_0=1$, $U_1=2x$ |
| `qf_hermite_Hn` | Physicists' Hermite, $H_0=1$, $H_1=2x$ |

These APIs take an unsigned long degree followed by the argument and evaluate
the three-term polynomial recurrence. Chebyshev steps reuse the preceding term directly, avoiding a multiply
by one. Hermite steps scale it by the native double `2*k` while retaining both stored components.
The existing harmonic-polynomial API is unchanged. See the
[expression naming table](expression.md#chebyshev-and-hermite-polynomials)
for `Tn`, `Un` and the distinct script-H Hermite notation.

README example:

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    qfloat_t value = qf_chebyshev_Tn(3, qf_from_double(2));
    fmt_print("T3(2) = {value:.0q}\n", FMT(value));
    return 0;
}
```

Output:

```text
T3(2) = 26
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

Typed interpolation also accepts [spreadsheet cell format masks](format.md#spreadsheet-cell-format-masks).
Their [counted placeholders](format.md#counted-placeholders-and-global-precision) support literal or named repeat
counts and a final `#(*)` run using the global numerical significant-digit budget. Explicit extra places expose
the stored binary approximation; they do not increase qfloat accuracy.
Its decimal and scientific fields use the exact sum of the stored components,
with halves rounded away from zero. This does not change native `q`/`Q` output
or the ties-to-even rule for ordinary typed `f`/`e`/`g` presentations. Custom codes
support signed zero, sign sections, conditions, ANSI colours and numeric dates.

## Random values

`qfloat_t qf_rand(void)` draws uniformly from `k/2^106`, where `0 <= k < 2^106`.
It fills all 106 bits directly and returns a normalised double-double value. Zero is possible; one is excluded,
including samples whose leading double rounds to one and whose residual is negative. The global number precision
does not change this fixed sampling grid. The existing libsodium source is automatically seeded and thread-safe
with its default implementation; `srand()` has no effect. Source initialisation failure returns `QF_NAN`.

This example checks the sample's range so that its output is repeatable although the sample changes:

```c
#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    qfloat_t value = qf_rand();
    bool valid = !qf_isnan(value) && qf_ge(value, QF_ZERO) && qf_lt(value, QF_ONE);
    fmt_print("106-bit sample in [0, 1): {status}\n", FMT(status, valid ? "yes" : "no"));
    return !valid;
}
```

Output:

```text
106-bit sample in [0, 1): yes
```

Sampling creates a value immediately; it is not a symbolic function with a derivative, integral or sum rule.
