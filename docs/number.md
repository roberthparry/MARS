# `number_t`

`number_t` provides arithmetic and adjustable numerical precision through one API. It supports:

- exact arbitrary-width integers
- exact reduced rational numbers
- real floating-point values at the selected precision
- complex values whose real and imaginary components retain their own exactness

The API is available from the `libmarsnum` numerical runtime and from full
`libmars`, using the same `number-t.h` header and `num_*` function names.
See the [numerical runtime build guide](building.md#numerical-runtime-libraries)
for the library scope and linking options.

Compatible numerical values can be combined without manually choosing their
representation.

With `number-t.h` included, the [format module](format.md) accepts `FMT(number_value)` with native `n`/`N`
presentations. It borrows the handle and preserves the value's precision and
exact output, including Unicode fractions; callers retain normal ownership.
Use `fmt_arg_number()` for an explicit binding. No additional formatting
header or runtime registration is needed.

## API organisation

The declarations in [`number-t.h`](../include/number-t.h) and the [API reference](#api-reference)
follow the same order. Related functions stay together within each group; shared constants and
their lookup and snapshot helpers form the final group.

| Group | Facilities |
| :--- | :--- |
| [1. Types and handle](#1-types-and-handle) | Numerical values, presentation policies, scopes, generators and factorisation results. |
| [2. Construction, replacement and lifetime](#2-construction-replacement-and-lifetime) | Constructors, setters, cloning, destruction, temporary scopes and random real values. |
| [3. Queries and comparisons](#3-queries-and-comparisons) | Validity, exactness, classification, signs, components and ordering. |
| [4. Arithmetic](#4-arithmetic) | Basic operations, accumulated products, powers, scaling and integer division. |
| [5. Number theory and integer operations](#5-number-theory-and-integer-operations) | GCD, modular arithmetic, roots, primes, factors, sequences, bit operations and integer generators. |
| [6. Precision and conversion](#6-precision-and-conversion) | Precision settings, significand queries, primitive conversions and text or byte interchange. |
| [7. Elementary functions](#7-elementary-functions) | Exponentials, logarithms, circular and hyperbolic functions, roots and rounding. |
| [8. Special functions](#8-special-functions) | Gamma, zeta, probability, cylindrical, hypergeometric and polynomial families. |
| [9. Formatting and scanning](#9-formatting-and-scanning) | Presentation queries, DMS, printf-style output and `FMT`/`SCAN` adapters. |
| [10. Constants](#10-constants) | Immortal values, names, lookup and owned precision snapshots. |

## Values, precision and presentation

Constructing a number from `qfloat_t` retains the complete supplied value with a
106-bit working precision. Cloning or increasing its precision preserves those
supplied digits; subsequent arithmetic rounds its
result to the selected working precision. Exact fractions keep their fraction
spelling in `num_to_string()`, independently of a decimal presentation preference.
Owned mathematical constant snapshots use their selected decimal digit budget
for ordinary output, including at 53 and 106 bits.

Square roots of exact catalogue radicands retain their mathematical identity,
including when captured at a particular precision. Increasing the precision of
such a value regenerates the root's digits. An ordinary floating-point value
near a root does not acquire that identity.

Comparisons between exact real values remain exact. When a real comparison
includes a floating-point operand, exact operands are rounded to the common
working precision before comparison; no tolerance is added. Complex equality
compares both coordinates, while ordering requires real values. NaN is unequal
to every value, including itself.

Numeric [format masks](format.md#custom-masks) provide a separate fraction
presentation: `0/0` selects an improper fraction, while `# 0/0` selects a mixed
number. Their denominator fields control the approximation bound, up to 10000
positions. Exact rationals are formatted directly; other values receive a bounded
rational approximation without changing the stored number. These masks use different
acceptance rules from [Marscalc's Frac presentation](marscalc.md#percentages-and-fractions).

## Angle presentation

`num_to_dms(angle, radians, decimal_places)` returns owned UTF-8 text, released
with `string_free()`. Set `radians` true for radian input or false for degrees;
output always uses degrees, minutes and seconds. Fractional seconds use at most
the requested decimal places, with trailing zeros omitted. Pass `-1` for a
precision-derived default, or 0–100000 explicitly.

The native `dms` format specifier assumes radians. It does not need a separate
radian suffix. For an angle carrying a physical unit, use
[quantity formatting](quantity.md#formatting), which determines the input unit
automatically.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t angle = num_div(num_const(NUM_PI), num_create_from_long(2));
    int bytes = fmt_print("Angle: {angle:.3dms}\n", FMT(angle));
    return bytes < 0;
}
```

Output:

```text
Angle: 90°00′00″
```

The renderer rounds total arcseconds before decomposing the angle, so rounding
can carry into minutes and degrees. Negative sub-degree angles retain their
sign, including negative zero. Angles are not wrapped to a single turn.
Non-finite and non-real inputs are rejected. Inputs and the caller's precision
are unchanged. Output is independent of the process's numeric locale.

## Signal functions

The signal APIs `num_sgn`, `num_step`, `num_rect`, `num_tri`, `num_circ` and `num_sinc`
follow the [expression-level definitions](expression.md#signal-functions-and-distributions),
using the existing numeric precision policy. Step and pulse functions require real
arguments; sinc has an entire complex continuation and an exact removable value
of one at zero. Distributional impulses and principal values are not numeric APIs.
At either real infinity, the rectangular, triangular and circular profiles return
zero. Step returns zero at negative infinity and one at positive infinity. These
limits do not admit NaN or genuinely non-real arguments to the ordered profiles.

`num_sgn(x)` compares real inputs at their existing precision and returns an
owning exact integer -1, zero or +1. Either signed zero gives zero, and signed
infinities give their signs. Finite non-real values return `x/abs(x)`: their
direction with unit magnitude. Purely imaginary values give `i` or `-i`.
Scaling avoids overflow when the unscaled magnitude would be too large.
NaN and non-real infinite inputs return NaN. The input is unchanged.

Principal logarithms on coordinate axes retain their proved rational multiples
of π through precision changes. Complex powers can therefore retain a structural
zero component when their phase is exactly a whole or half turn. Nearby non-axis
inputs keep their nonzero components; no numerical zero tolerance is applied.

README signum example:

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t sign = num_sgn(num_create_from_frac(-2, 3));
    fmt_print("sgn(-2/3) = {value:.0f}\n", FMT(value, num_to_double(sign)));
    number_t direction = num_sgn(num_create_from_string("3+4i"));
    fmt_print("sgn(3 + 4i) = {direction:0.0}\n", FMT(direction));
    return 0;
}
```

Output:

```text
sgn(-2/3) = -1
sgn(3 + 4i) = 0.6 + 0.8i
```

The `0.0` mask requests decimal components. Native `n` presentation preserves the exact result
`⅗ + ⅘i` for this input.

README example (the scope owns temporary numbers):

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t edge = num_rect(NUM_HALF);
    fmt_print("rect(1/2) = {value:.1f}\n", FMT(value, num_to_double(edge)));
    return 0;
}
```

Output:

```text
rect(1/2) = 0.5
```

## Process Shutdown

Most `number_t` values are ordinary owning values and should be released with
`num_destroy(...)` when the caller is finished with them. Built-in constants
such as `NUM_ZERO`, `NUM_HALF`, `NUM_PI`, `NUM_INF`, `NUM_I`, and their related
tables are intentionally immortal during normal execution so shared constants
cannot be cleared accidentally by ordinary value destruction.

Applications must release ordinary owned values or put their temporaries in a
`NUM_SCOPE()`. The built-in constants require no application cleanup.

## Public Representation

Treat `number_t` as an opaque value. Callers may:

- pass it by value
- return it by value
- store it on the stack

Use the API to inspect or change a number; do not read or write its fields.

## Parsing Policy

`num_create_from_string(...)` interprets its input by syntax:

- integer text -> exact integer
- `a/b` fraction text, Unicode fraction glyphs, or stacked Unicode fractions
  -> exact rational
- decimal or scientific real text -> multiprecision real
- complex text -> a complex value, preserving exact real and
  imaginary parts where possible

Rational inputs accept one leading `+` or `-`, including Unicode forms. Repeated
signs and zero denominators are rejected with NaN. Rational real and imaginary
components remain exact when parsing complex values.

Named numerical constants also accept a single leading `+`, including `+inf`
and `+infinity`. This applies to real and imaginary components; repeated or
combined leading signs are rejected.

Examples:

- `"42"` -> exact integer
- `"5/6"` -> exact rational
- `"⅚"` -> exact rational
- `"³⁵⁵⁄₁₁₃"` -> exact rational
- `"32.123"` -> multiprecision real
- `"1 + 2i"` -> multiprecision complex

Accepted examples:

- `"1 + i"` -> parsed as `1 + i`
- `"1 - i"` -> parsed as `1 - i`
- `"1e-23 + 2.3e12i"` -> scientific notation in both parts is accepted
- `"1e-23 + (2.3e12)i"` -> parenthesised imaginary coefficients are accepted
- `"1/2 - 3/2i"` -> rational real and imaginary parts are accepted
- `"3i"` -> pure imaginary form is accepted

Not currently accepted:

- `"1/i"` -> algebraic expression syntax

Return convention:

- on success, returns a live `number_t` by value
- on parse failure, returns an invalid `number_t`

## Precision Model

For multiprecision construction, `number_t` uses a default working precision of
`1024` bits unless the caller requests something else explicitly.

This applies to:

- `num_create_from_string(...)` for decimal/scientific real input
- inexact components of `num_create_from_string(...)` complex input
- `num_const(...)` when materialising inexact constants such as `NUM_PI`
- promotion from exact values into multiprecision real or complex work

`num_new()` constructs an exact zero. Use `num_new_with_prec_bits(bits)` when a
floating zero at an explicit precision is required.

Ordinary mixed arithmetic uses the greatest stored floating precision among its operands.
The Bessel J, Y, I and K functions follow the same rule for their order and argument,
using the current default only when both inputs are exact.
Exact operands do not raise that budget. When all operands are exact and an operation needs
a floating result, it uses the current default. Individual functions document exceptions,
including precision-neutral order and branch selectors.

Fixed-precision constructors deliberately keep their fixed precision:

- `num_create_from_double(...)` creates a double-precision value
- `num_create_from_cdouble(...)` creates a double-complex value
- `num_create_from_qfloat(...)` creates a `qfloat_t` precision value
- `num_create_from_qcomplex(...)` creates a `qcomplex_t` precision value

`NUM_SQRT_PI_OVER_TWO` and its `sqrt(pi/2)`, `sqrt(@pi/2)` and
`√(π/2)` aliases denote √(π/2), approximately 1.2533141373, at the
requested precision. The division by two is inside the square root.

`NUM_CATALAN` and `NUM_APERY` supply Catalan's constant G and Apéry's
constant ζ(3). The constant registry accepts `catalan` / `G` and
`apery` / `ζ(3)`; both retain their identities through clones and storage.
Their digits are generated by the native numerical implementation and checked
against independent, wider reference values in the test suite.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    num_set_default_prec_bits(256);
    number_t catalan = num_const(NUM_CATALAN);
    number_t apery = num_const(NUM_APERY);
    int bytes = fmt_print("Catalan: {catalan:0.0(12)}\nApéry: {apery:0.0(12)}\n", FMT(catalan), FMT(apery));
    num_destroy(&catalan);
    num_destroy(&apery);
    return bytes < 0;
}
```

Output:

```text
Catalan: 0.915965594177
Apéry: 1.202056903160
```

Explicit precision materialisation is available for constants and existing
values:

- `num_new_with_prec_bits(...)`
- `num_const_prec(...)`
- `num_const_prec_digits(...)`

Cloning a named mathematical constant retains its identity. An explicit
precision increase can therefore recompute that constant, rather than simply
padding its previously rounded approximation with more digits. Ordinary
computed values retain their existing approximation when widened.
Borrowed shared mathematical constants also grow to the current working precision
when it increases. Explicitly materialised, owned snapshots retain their chosen precision.

Named mathematical constants are evaluated at the requested binary precision.
Native lower and upper bounds settle the final rounding for composed constants,
including φ, π/6 and √(2π). Repeated reads and same-precision clones share immutable
constant data, while explicit precision increases retain the mathematical identity.

Native decimal output and the `n` / `N` brace presentations certify the final
decimal rounding separately, using the retained identity rather than rounding
the stored binary approximation a second time. Numeric masks use the same
enclosures, within their existing 10,000-place limit. A failure to certify a
result returns a formatting failure rather than an unverified approximation.
The regression suite compares all 35 finite inexact mathematical constants
against independent, wider MPFR references through 262,144 bits, including
complete decimal output at 78,913 significant digits and explicit requests
beyond that default digit budget.

This applies to named constants. It does not certify every computed
special-function result or recover precision lost in ordinary numerical inputs.
Exact rational and defined physical constants retain their exact integer ratios;
measured physical accuracy remains separate from numerical precision.

Precision control helpers use the same naming convention:

- `num_set_default_prec_bits(...)`
- `num_get_default_prec_bits(...)`
- `num_set_default_prec_digits(...)`
- `num_get_default_prec_digits(...)`
- `num_set_prec_bits(...)`
- `num_get_prec_bits(...)`
- `num_set_prec_digits(...)`
- `num_get_prec_digits(...)`

Return conventions in this area:

- `num_set_default_prec_bits(...)`, `num_set_default_prec_digits(...)`,
  `num_set_prec_bits(...)`, and `num_set_prec_digits(...)` return `0` on
  success and `-1` on invalid input or unsupported conversion.
- `num_get_default_prec_bits(...)` and `num_get_default_prec_digits(...)`
  return the current default precision directly.
- `num_get_prec_bits(...)` and `num_get_prec_digits(...)` return the current
  value precision directly, or `0` when precision is not meaningful for the
  value.

Exact integer and rational values remain exact rather than being rounded to the
default floating precision.

Setter precision follows the current value where that makes sense:

- `num_set_long(...)` and `num_set_frac(...)` replace the destination with exact
  integer or rational storage.
- `num_set_double(...)`, `num_set_cdouble(...)`, `num_set_qfloat(...)`, and
  `num_set_qcomplex(...)` preserve an existing multiprecision destination's
  precision instead of silently dropping it to the source precision.
- If the destination is already fixed precision, the matching fixed-precision
  setter keeps that precision.

## Ownership Model

`number_t` uses a by-value API with explicit ownership.

That means:

- functions returning `number_t` return a live value
- callers should call `num_destroy(&value)` when finished with such a value
- passing a `number_t` by value performs only a shallow copy
- use `num_clone(...)` when an independent live copy is required

`num_clone()` shares an immortal `NUM_*` constant without allocating a copy;
`num_destroy()` does not free that shared constant. `num_const_prec()` instead
materialises a value at a requested precision. Finite inexact constants such as
π retain their identities in those owned snapshots, while exact values, NaN and
infinities can remain shared when no materialisation is needed.

Example:

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t a = num_create_from_string("2");
    number_t b = num_create_from_string("5/6");
    number_t c = num_add(a, b);

    fmt_print("sum = {c}\n", FMT(c));
    num_destroy(&a);
    num_destroy(&b);
    num_destroy(&c);
    return 0;
}
```

Output:

```text
sum = ¹⁷⁄₆
```

Example with explicit precision:

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    num_set_default_prec_bits(768);

    number_t x = num_create_from_string("1.25");
    number_t y = num_const_prec(NUM_PI, 512);

    fmt_print("default bits: {default_bits}\n", FMT(default_bits, num_get_default_prec_bits()));
    fmt_print("x bits: {x_bits}\n", FMT(x_bits, num_get_prec_bits(x)));
    fmt_print("y bits: {y_bits}\n", FMT(y_bits, num_get_prec_bits(y)));

    num_destroy(&x);
    num_destroy(&y);
    return 0;
}
```

Output:

```text
default bits: 768
x bits: 768
y bits: 512
```

Named constants such as `NUM_PI`, `NUM_E`, `NUM_LN10`, `NUM_PHI`, and
`NUM_EULER_MASCHERONI` are safe to clear as well:

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t pi = NUM_PI;
    num_destroy(&pi);
    fmt_print("constant cleared safely\n");
    return 0;
}
```

Output:

```text
constant cleared safely
```

## Temporary Scopes

`number_t` also supports optional temporary scopes for automatically releasing results.

Outside any active scope, constructors and arithmetic helpers behave normally:

- functions returning `number_t` return an owning live value
- callers later release that value with `num_destroy(...)`

Inside an active scope:

- newly created temporary results are reclaimed automatically by
  `num_scope_leave(...)`
- scoped temporaries must not outlive the scope unless they are detached first
  with `num_scope_detach(...)`

Function results remain valid until their owning scope ends or they are explicitly
destroyed. Assign the result of `num_scope_detach(value)` to keep a value beyond its
scope, then release it with `num_destroy()` when finished.

Example with the public cleanup macro:

```c
#include "format-t.h"
#include "number-t.h"

number_t make_sum(void) {
    NUM_SCOPE(scope);

    number_t a = num_create_from_string("1/3");
    number_t b = num_create_from_string("1/6");
    number_t sum = num_add(a, b);
    return num_scope_detach(sum);
}

int main(void) {
    number_t kept = make_sum();
    fmt_print("kept = {kept}\n", FMT(kept));
    num_destroy(&kept);
    return 0;
}
```

Output:

```text
kept = ½
```

If you need a portable manual form instead of `NUM_SCOPE(...)`, the equivalent
sequence is:

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    num_scope_t *scope = num_scope_enter();
    number_t sum = num_add(NUM_ONE, NUM_HALF);
    fmt_print("sum = {sum}\n", FMT(sum));
    num_scope_leave(&scope);
    return 0;
}
```

Output:

```text
sum = ³⁄₂
```

The intended fast pattern is:

- put only short-lived intermediates inside the scope
- keep rolling state or returned values as ordinary owned `number_t` values
- destroy that rolling state explicitly when replacing it

This keeps long-lived values separate from temporaries that the scope releases together.

## Result-display categories

Numeric storage, mathematical exactness and preferred result display are separate properties.
`num_display_kind(value)` reports `NUM_DISPLAY_EXACT`, `NUM_DISPLAY_FLOATING` or
`NUM_DISPLAY_MIXED`. A mixed complex value has different real and imaginary policies;
`num_component_display(value, false)` inspects the real part and `true` inspects the imaginary part.
Neither query allocates, rounds or changes ownership.

Floating functions can return exact special values: `num_cos(NUM_ZERO)`
returns exact one with a floating display category. `NUM_ONE` itself
remains unchanged. Factorial, Fibonacci and partition results retain exact display. Factorial's
gamma extension and ordinary gamma results use floating display. Arithmetic on exact values
preserves an exact result where possible: negative integer
powers remain exact fractions, while numerical irrational results remain floating.

Policies survive clones, precision changes and lossless numeric storage. Complex components retain
independent categories; a floating component does not reclassify the other component. A function may
advertise a fixed floating result or supply categories based on a proved special value or selected branch.
The display policy never changes comparison, storage exactness or an explicitly selected format mask.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    number_t cosine = num_cos(NUM_ZERO), factorial = num_factorial(5);
    bool exact_storage = num_is_exact(cosine);
    bool floating_display = num_display_kind(cosine) == NUM_DISPLAY_FLOATING;
    bool factorial_exact = num_display_kind(factorial) == NUM_DISPLAY_EXACT;
    number_t decimal = num_create_from_double(79.25);
    number_t imaginary = num_mul(NUM_I, decimal), mixed = num_add(NUM_HALF, imaginary);
    bool mixed_display = num_display_kind(mixed) == NUM_DISPLAY_MIXED;
    bool real_exact = num_component_display(mixed, false) == NUM_DISPLAY_EXACT;
    bool imaginary_floating = num_component_display(mixed, true) == NUM_DISPLAY_FLOATING;
    int bytes = fmt_print("cos(0): exact storage={exact_storage}, floating display={floating_display}\n"
                          "5!: exact display={factorial_exact}\n"
                          "1/2 + 79.25i: mixed display={mixed_display}, real exact={real_exact}, "
                          "imaginary floating={imaginary_floating}\n",
                          FMT(exact_storage), FMT(floating_display), FMT(factorial_exact), FMT(mixed_display),
                          FMT(real_exact), FMT(imaginary_floating));
    num_destroy(&mixed);
    num_destroy(&imaginary);
    num_destroy(&decimal);
    num_destroy(&factorial);
    num_destroy(&cosine);
    return bytes < 0;
}
```

Output:

```text
cos(0): exact storage=true, floating display=true
5!: exact display=true
1/2 + 79.25i: mixed display=true, real exact=true, imaginary floating=true
```

## Formatting

The same owning header registers numerical input for `fmt_scan()` and `SCAN(value)`.
It accepts finite native numerical literals, including exact ASCII fractions,
single Unicode fraction glyphs and superscript/subscript fraction notation.
Every destination remains unchanged if any field fails. See the
[exact fraction input example](format.md#scanning-structured-text) for parsing,
arithmetic, output and ownership in one programme.

The README examples use `fmt_print()` with `FMT(number)`. The `{}` or `{:n}`
presentation keeps the native human-readable form; `{:N}` selects scientific
output for inexact values. See the [format guide](format.md) for named fields,
spreadsheet cell format masks and appending with `fmt_append()`.

`number_t` provides its own formatting helpers:

- `num_printf(...)` — deprecated; use `fmt_print()` with `FMT(number)`
- `num_sprintf(...)`
- `num_vsprintf(...)`
- `num_to_string(...)`

Return conventions:

- `num_to_string(...)` returns a newly allocated `string_t *` that must be
  released with `string_free()`.
- `num_sprintf(...)`, `num_vsprintf(...)`, and `num_printf(...)` follow the
  usual `snprintf` / `printf` return conventions.

Supported format specifiers:

- `%n` — pretty human-readable form
- `%N` — scientific form for floating-point and complex values, otherwise the
  ordinary exact form

Both specifiers render an exactly zero complex value as `0`. A nonzero
value with zero imaginary part is formatted as its real component, without
a redundant zero imaginary suffix. Small nonzero imaginary components
are not treated as zero; field width, padding and explicit sign flags still apply.

Complex values with exact real and imaginary components retain those components'
native integer or fractional spelling in the default pretty `n` presentation,
including when a precision is supplied. The explicit `N` presentation keeps its
scientific output for non-real complex values. Complex values with any inexact
component use numerical formatting at the requested precision.
Use `num_real_part()` and `num_imag_part()` with `num_is_exact()` to check each
component independently; `num_is_exact()` on a complex value does not classify its components individually.
The [complex Taylor example](expression.md#taylor-coefficients-of-a-complex-function)
computes and prints fractional coefficients through this path.

Examples:

- integer and rational values print exactly:
  - `42`
  - `⅚`
  - `³⁵⁵⁄₁₁₃`
- inexact floating and complex values print in a human-friendly form rather
  than a full exact binary-to-decimal dump

## Comparisons

`number_t` compares compatible numerical values without requiring manual conversion.

- `num_eq(a, b)` works across integer, rational, real and complex values
- ordering helpers:
  - `num_lt`
  - `num_le`
  - `num_gt`
  - `num_ge`
  - `num_cmp`
  are only meaningful for real values

For non-real values:

- the ordering predicates return `false`
- `num_cmp(...)` returns `0`

This avoids pretending complex values have a natural total order.

Return conventions in this area:

- predicate helpers such as `num_is_real(...)`, `num_is_zero(...)`, and
  `num_eq(...)` return `true` or `false`
- scalar query helpers such as `num_get_sign(...)` and `num_get_exponent2(...)`
  return the requested property directly
- `num_cmp(...)` returns an integer ordering result for real values

## Arithmetic and Functions

Compatible numerical values can be combined directly. Unless a
status or predicate return is stated explicitly, each operation returns a new
owning `number_t`.

### Core Arithmetic and Components

| Function | Meaning |
| --- | --- |
| `num_add(a, b)` | Returns the sum `a + b`. |
| `num_sub(a, b)` | Returns the difference `a - b`. |
| `num_mul(a, b)` | Returns the product `a b`. |
| `num_div(a, b)` | Returns the quotient `a / b`. |
| `num_inv(x)` | Returns the reciprocal `1 / x`. |
| `num_neg(x)` | Returns the additive inverse `-x`. |
| `num_add_long(x, n)` | Adds the machine integer `n` without requiring the caller to construct a `number_t`. |
| `num_mul_long(x, n)` | Multiplies by the machine integer `n`. |
| `num_pow(x, y)` | Returns the principal value of `x` raised to the `y` power, including complex results for negative real bases and non-integer exponents in inexact calculations. |
| `num_pow_int(x, n)` | Raises `x` to an integer power; negative powers return the reciprocal of the corresponding positive power. |
| `num_ldexp(x, n)` | Multiplies `x` by the exact binary scale `2^n`. |
| `num_mul_pow10(x, n)` | Multiplies `x` by the decimal scale `10^n`. |
| `num_sqr(x)` | Returns `x²`, preserving exact integer and rational arithmetic. |
| `num_abs(x)` | Returns the real magnitude `\|x\|`. |
| `num_conj(x)` | Returns the complex conjugate; real inputs are unchanged. |
| `num_real_part(x)` | Extracts the real component. |
| `num_imag_part(x)` | Extracts the imaginary component. |
| `num_arg(x)` | Returns the principal complex argument in radians. |
| `num_floor(x)` | Returns the greatest integer not exceeding a real input; exact integer and rational inputs retain exactness regardless of the precision budget. |
| `num_round(x)` | Returns the nearest integer, with exact halves away from zero; complex components are rounded independently. Exact integers and rationals are not converted to double, and non-finite inputs are preserved. |
| `num_roundn(x, n)` | Rounds to signed decimal places; negative n rounds to powers of ten. Exact halves round away from zero. |
| `num_rounds(x, n)` | Rounds to an unsigned count of significant decimal digits; zero digits returns an invalid value with `EDOM`. Complex components are rounded independently. |
| `num_ceil(x)` | Returns the least integer not less than a real input. |
| `num_hypot(x, y)` | Returns the non-negative real norm `sqrt(abs(x)² + abs(y)²)`, including for complex operands. |

The arithmetic functions automatically select the appropriate exact, floating-point or
complex implementation and apply the operation's precision and promotion rules.
Arithmetic and `num_destroy()` are provided by the MARS library, which callers must link.

Rational squares remain exact and reduced, including when the same operand is supplied
twice to `num_mul()`. Ordinary finite real values raised to a bounded positive integer
power retain their complete stored binary value until one final nearest-even rounding;
no intermediate decimal conversion or rounding of the source is involved. Larger powers
retain the guarded numerical path. Named constants retain their precision-growing
identities rather than being frozen to an earlier approximation. Arithmetic borrows its
inputs and returns an independently owned result, including for complex operands.

### Elementary, Trigonometric, and Hyperbolic Functions

Finite exponential arguments beyond the supported exponent range underflow to
positive zero or overflow to positive infinity. For sufficiently negative arguments,
`num_expm1` rounds to minus one. Representable tiny results remain nonzero;
this range handling does not round small numbers to zero according to display precision.

Named π constants retain their identity when materialised at a chosen precision.
Addition or subtraction of rational π multiples, multiplication or division by a
rational scalar, negation, copies and precision changes preserve the exact π
coefficient. Dividing two π multiples cancels π and returns an exact rational.
Lossless session storage retains this identity too; no operation history is required.
Arithmetic on an explicitly materialised π value keeps the result's selected
precision when it remains a π multiple, even if the caller later changes the default precision.

Circular functions use direct special-angle lookup before numerical evaluation.
They return existing constants where available: `num_sin(NUM_PI)` is `NUM_ZERO`,
`num_cos(NUM_PI_2)` is `NUM_ZERO`, `num_tan(NUM_PI_4)` is `NUM_ONE`, and
`num_atan(NUM_ONE)` is `NUM_PI_4`. Supported angles include integer multiples
of π/2, π/3, π/4 and π/6, in every quadrant. Pure imaginary hyperbolic arguments
share these identities through their real angle components.

Ordinary decimal approximations are never promoted to named π identities.
Adding a non-zero scalar offset leaves ordinary finite-precision arithmetic in
charge; use enough precision to resolve that offset. There is no general
small-number threshold that turns numerical results into zero.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t sine = num_sin(NUM_PI);
    number_t cosine = num_cos(num_div(NUM_PI, NUM_TWO));
    number_t tangent = num_tan(num_div(NUM_PI, num_create_from_long(4)));
    return fmt_print("sin(π) = {sine}\ncos(π/2) = {cosine}\ntan(π/4) = {tangent}\n",
                     FMT(sine), FMT(cosine), FMT(tangent)) < 0;
}
```

Output:

```text
sin(π) = 0
cos(π/2) = 0
tan(π/4) = 1
```


| Function | Meaning |
| --- | --- |
| `num_exp(x)` | Returns the natural exponential `e^x`. |
| `num_log(x)` | Returns the principal natural logarithm. |
| `num_ln(x)` | Returns `num_log(x)`; this is the conventional natural-logarithm shorthand. |
| `num_log10(x)` | Returns the principal base-10 logarithm. |
| `num_lg(x)` | Returns `num_log10(x)`; this is the conventional common-logarithm shorthand. |
| `num_sqrt(x)` | Returns the principal square root. |
| `num_cubrt(x)` | Returns the principal cube root. |
| `num_root(x, n)` | Returns the principal root for a finite, non-zero real or complex order `n`. |
| `num_sin(x)` | Returns the sine. |
| `num_cos(x)` | Returns the cosine. |
| `num_tan(x)` | Returns the tangent, `sin(x) / cos(x)`. |
| `num_sincos(x, &s, &c)` | Computes sine and cosine together; returns `0` on success and `-1` for invalid output pointers. |
| `num_sec(x)` | Returns the secant, `1 / cos(x)`. |
| `num_cosec(x)` | Returns the cosecant, `1 / sin(x)`. |
| `num_cot(x)` | Returns the cotangent, `1 / tan(x)`. |
| `num_versin(x)` | Returns the versed sine, `1 - cos(x)`. |
| `num_vercos(x)` | Returns the versed cosine, `1 + cos(x)`. |
| `num_coversin(x)` | Returns the coversed sine, `1 - sin(x)`. |
| `num_covercos(x)` | Returns the coversed cosine, `1 + sin(x)`. |
| `num_haversin(x)` | Returns the haversine, `(1 - cos(x)) / 2`. |
| `num_havercos(x)` | Returns the havercosine, `(1 + cos(x)) / 2`. |
| `num_hacoversin(x)` | Returns the hacoversine, `(1 - sin(x)) / 2`. |
| `num_hacovercos(x)` | Returns the hacovercosine, `(1 + sin(x)) / 2`. |
| `num_asin(x)` | Returns the principal inverse sine. |
| `num_acos(x)` | Returns the principal inverse cosine. |
| `num_atan(x)` | Returns the principal inverse tangent. |
| `num_atan2(y, x)` | Returns the quadrant-aware angle of the real coordinate pair `(x, y)`. |
| `num_asec(x)` | Returns the principal inverse secant. |
| `num_acosec(x)` | Returns the principal inverse cosecant. |
| `num_acot(x)` | Returns the principal inverse cotangent. |
| `num_arcversin(x)` | Returns the principal inverse of `versin`. |
| `num_arcvercos(x)` | Returns the principal inverse of `vercos`. |
| `num_arccoversin(x)` | Returns the principal inverse of `coversin`. |
| `num_arccovercos(x)` | Returns the principal inverse of `covercos`. |
| `num_archaversin(x)` | Returns the principal inverse haversine. |
| `num_archavercos(x)` | Returns the principal inverse havercosine. |
| `num_archacoversin(x)` | Returns the principal inverse hacoversine. |
| `num_archacovercos(x)` | Returns the principal inverse hacovercosine. |
| `num_sinh(x)` | Returns the hyperbolic sine. |
| `num_cosh(x)` | Returns the hyperbolic cosine. |
| `num_sinhcosh(x, &s, &c)` | Computes hyperbolic sine and cosine together; returns `0` on success and `-1` for invalid output pointers. |
| `num_tanh(x)` | Returns the hyperbolic tangent, `sinh(x) / cosh(x)`. |
| `num_sech(x)` | Returns the hyperbolic secant, `1 / cosh(x)`. |
| `num_cosech(x)` | Returns the hyperbolic cosecant, `1 / sinh(x)`. |
| `num_coth(x)` | Returns the hyperbolic cotangent, `1 / tanh(x)`. |
| `num_asinh(x)` | Returns the principal inverse hyperbolic sine. |
| `num_acosh(x)` | Returns the principal inverse hyperbolic cosine. |
| `num_atanh(x)` | Returns the principal inverse hyperbolic tangent. |
| `num_asech(x)` | Returns the principal inverse hyperbolic secant. |
| `num_acosech(x)` | Returns the principal inverse hyperbolic cosecant. |
| `num_acoth(x)` | Returns the principal inverse hyperbolic cotangent. |

`num_sqrt`, `num_cubrt`, and `num_root` return one principal value.
`num_root(number, order)` promotes a negative real radicand to a complex result
when the selected principal root is not real. The order can be any finite, non-zero
real or complex number. For a non-zero radicand the selected value is
`exp(ln(number)/order)`, using the principal natural logarithm. Order one returns the
radicand unchanged; negative orders select reciprocal roots. Zero and non-finite
orders are domain errors. Integer orders retain their existing precision rules;
other orders use the combined precision of the radicand and order.
For a zero radicand, an order with a positive real part gives zero; other orders
are domain errors.

An imaginary order follows the same rule:

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    num_set_default_prec_bits(256);
    number_t value = num_root(NUM_I, NUM_I);
    int bytes = fmt_print("root(i, i): {value:0.0(12)}\n", FMT(value));
    num_destroy(&value);
    return bytes < 0;
}
```

Output:

```text
root(i, i): 4.810477380965
```

Arbitrary-precision `number_t` values likewise support complex results across
the principal branch cuts of inverse circular and hyperbolic functions. Thus
`num_asin(2)` and `num_acosh(1/2)` return complex principal values rather than
discarding the imaginary component. Values constructed from `double` or `qfloat_t`
retain their fixed-precision behaviour.

For non-zero real `x` with `-1 < x < 1`, `num_acoth(x)` has real part `num_atanh(x)` and
an imaginary part of magnitude `π/2`. Its sign follows the signed-zero rules of
the composition `num_atanh(num_inv(x))`. Preserve the imaginary zero's sign
when constructing complex inputs to select that composition's cut side.

### Special Functions

| Function | Meaning |
| --- | --- |
| `num_gamma(x)` | Evaluates Euler's gamma function `Γ(x)`. |
| `num_lgamma(x)` | Evaluates the principal logarithm of `Γ(x)`. Positive-branch inverses: `num_lgammainv(y)` and `num_lgammainv_m1(y)`. |
| `num_digamma(x)` | Evaluates `ψ(x)`, the logarithmic derivative of gamma; arbitrary-precision complex inputs retain the active precision and use recurrence and reflection across the complex plane. Selected inverse: `num_digammainv(y)`. |
| `number_qdigamma(q, x)` | Evaluates the q-digamma `ψ_q(x)` for real or complex values at their working precision. |
| `num_qdigamma(q, x)` | Compatibility spelling for `number_qdigamma(q, x)`. |
| `num_lambert_S(a, q, z, r, s, N)` | MARS-defined generalised Lambert sum; all six arguments are `number_t`. See the definition, domains and calculus in [the expression guide](expression.md#mars-defined-lambert-sum). Finite sections and convergent infinite sums preserve the selected real or complex precision. |
| `num_trigamma(x)` | Evaluates `ψ⁽¹⁾(x)`, the derivative of digamma. Selected inverse: `num_trigammainv(y)`. |
| `num_tetragamma(x)` | Evaluates `ψ⁽²⁾(x)`, the derivative of trigamma. Selected inverse: `num_tetragammainv(y)`. |
| `num_polygamma(m, x)` | Evaluates the order-`m` polygamma function `ψ⁽ᵐ⁾(x)`. |
| `num_zeta(s)` | Evaluates the analytically continued Riemann zeta function `ζ(s)`. Selected inverse: `num_zetainv(y)`. |
| `num_zetap(s)` | Evaluates the derivative `ζ′(s)` with respect to `s`. Selected inverse: `num_zetapinv(y)`. |
| `num_zeta_pair(s, &derivative)` | Returns `ζ(s)` and writes its independently owned derivative, sharing multiprecision work. |
| `num_zetah(s, a)` | Evaluates the analytically continued Hurwitz zeta function `ζ(s, a)`. |
| `num_zatahp(s, a)` | Evaluates the derivative of Hurwitz zeta with respect to its first argument. |
| `num_gammainv(y)` | Increasing positive inverse gamma branch Γ₀⁻¹; `num_gammainv(1)` returns 2. |
| `num_gammainv_m1(y)` | Decreasing positive inverse gamma branch Γ₋₁⁻¹; `num_gammainv_m1(1)` returns 1. |
| `num_erf(x)` | Evaluates the Gaussian error function. |
| `num_erfc(x)` | Evaluates the complementary error function `1 - erf(x)`. |
| `num_erfinv(x)` | Evaluates the principal inverse error function. |
| `num_erfcinv(x)` | Evaluates the principal inverse complementary error function. |
| `num_lambert_Wn(k, x)` | Evaluates branch `k` of Lambert W, the inverse of `w e^w`. |
| `num_lambert_W0(x)` | Evaluates the principal branch `W₀(x)`. |
| `num_lambert_Wm1(x)` | Evaluates the real lower branch `W₋₁(x)` where it exists, with branch −1 complex continuation otherwise. |
| `num_productlog(x)` | Evaluates the principal product logarithm, an alias of principal Lambert W. |
| `num_beta(a, b)` | Evaluates Euler's beta function `B(a, b)`; positive exact integer arguments retain exact fractions within the rational-size budget. |
| `num_logbeta(a, b)` | Evaluates the principal logarithm of `B(a, b)`. |
| `num_binomial(n, k)` | Generalised coefficient; fractional, negative and complex upper arguments are supported. |
| `num_beta_pdf(x, a, b)` | Evaluates the beta-distribution probability density at `x`. |
| `num_logbeta_pdf(x, a, b)` | Evaluates the natural logarithm of the beta density. |
| `num_normal_pdf(x)` | Evaluates the standard normal probability density. Selected inverse: `num_normal_pdfinv(y)`. |
| `num_normal_cdf(x)` | Evaluates the standard normal cumulative distribution. |
| `num_normal_logpdf(x)` | Evaluates the natural logarithm of the standard normal density. Selected inverse: `num_normal_logpdfinv(y)`. |
| `num_gammainc_lower(s, x)` | Evaluates the lower incomplete gamma function `γ(s, x)`. |
| `num_gammainc_upper(s, x)` | Evaluates the upper incomplete gamma function `Γ(s, x)`. |
| `num_gammainc_P(s, x)` | Evaluates the regularised lower incomplete gamma function. |
| `num_gammainc_Q(s, x)` | Evaluates the regularised upper incomplete gamma function. |
| `num_E1(x)` | Evaluates the exponential integral `E₁(x)`. Selected inverse: `num_invE1(y)`. |
| `num_Ei(x)` | Evaluates the principal exponential integral `Ei(x)`. Selected inverse: `num_invEi(y)`. |
| `num_Li(x)` | Evaluates the principal logarithmic integral `Li(x) = Ei(log(x))`. Selected inverse: `num_invLi(y)`. |
| `num_dilog(x)` | Evaluates the dilogarithm `Li₂(x)`. Selected inverse: `num_diloginv(y)`. |
| `num_clausen2(theta)` | Evaluates the Clausen function `Cl₂(theta)` at native precision. Selected inverse: `num_clausen2inv(y)`. |
| `num_clausen(order, theta)` | Evaluates the positive integer-order Clausen family, with real arithmetic for real inputs. |
| `num_polylog1(x)` | Evaluates the order-one polylogarithm `Li₁(x) = −Log(1−x)` on its principal branch. Selected inverse: `num_polylog1inv(y)`. |
| `num_polylog(s, x)` | Evaluates the polylogarithm `Liₛ(x)`. |
| `number_lerch_phi(z, s, a)` | Evaluates the Lerch transcendent `Φ(z,s,a)` for real or complex values at their working precision. |
| `num_lerch_phi(z, s, a)` | Compatibility spelling for `number_lerch_phi(z, s, a)`. |
| `num_harmonic_poly(degree, x)` | Evaluates the finite harmonic polynomial Hₙ(x) = Σₖ₌₁ⁿ xᵏ/k; the degree must be an exact non-negative integer. |
| `num_legendre_chi(s, x)` | Evaluates Legendre's chi function `χₛ(x)`. |
| `num_bessel_J(ν, x)` | Evaluates the Bessel function of the first kind `Jν(x)`. |
| `num_bessel_I(ν, x)` | Evaluates the principal modified Bessel function `Iν(x)`, including `I₀(x)` at order zero. |
| `num_bessel_K(ν, x)` | Evaluates the principal modified Bessel function `Kν(x)` for real or complex order and non-zero argument. |
| `num_bessel_Y(ν, x)` | Evaluates the Bessel function of the second kind `Yν(x)`. |
| `num_struve_L(ν, x)` | Evaluates the principal modified Struve function `Lν(x)` for real or complex inputs. |
| `num_struve_H(ν, x)` | Evaluates the principal ordinary Struve function `Hν(x)` for real or complex inputs. |
| `num_lommel_S(μ, ν, x)` | Evaluates the Lommel function `sμ,ν(x)`. |
| `num_appell_F1(a, b1, b2, c, x, y)` | Evaluates the two-variable Appell `F₁` hypergeometric function. |
| `num_appell_F2(a, b1, b2, c1, c2, x, y)` | Appell F₂, with one shared upper parameter and two separate lower parameters. |
| `num_appell_F3(a1, a2, b1, b2, c, x, y)` | Appell F₃, with two separate upper pairs and one shared lower parameter. |
| `num_appell_F4(a, b, c1, c2, x, y)` | Appell F₄, with two shared upper parameters and two separate lower parameters. |
| `num_lauricella_F(a, b, c, x, count)` | Evaluates Lauricella `F_D` for the paired parameter and argument arrays. |
| `num_hypergeometric_pFq(upper, p, lower, q, x)` | Evaluates the generalised hypergeometric function with `p` upper and `q` lower parameters. |

Lambert W preserves the participating numerical precision on complex branches as
well as real ones. Native multiprecision values use guarded refinement; `qfloat_t` and
`qcomplex_t` retain their fixed double-double precision. For example, `W₋₁(5)`
is complex, and applying `w eʷ` recovers 5 to working precision. Neither the
number module nor the calculator substitutes a 31-digit intermediate for this
complex result. As with other floating-point inverses, the final round trip can
retain a rounding residual; it is not an exact symbolic identity.

For real targets, `num_gammainv(y)` consistently selects the increasing positive
branch, with root x ≥ α, where α ≈ 1.46163214497 is the positive zero of digamma.
`num_gammainv_m1(y)` selects the decreasing branch, with 0 < x ≤ α.
Both accept y ≥ β, where β = Γ(α) ≈ 0.8856031944. In particular,
`num_gammainv(1)` returns 2 and `num_gammainv_m1(1)` returns 1.
Real targets below β return NaN.
Gamma also has negative-argument lobes with valid real preimages below β;
those are outside these routines' selected branches, not mathematically impossible.
The log-gamma family has the corresponding `num_lgammainv` and
`num_lgammainv_m1` branches. These invert lnΓ(x), rather than taking the logarithm
of an inverse gamma result. The decreasing gamma branch uses logarithmic
refinement too, preserving relative accuracy for tiny roots such as `1e-47`.

#### Selected special-function inverses

These functions choose a documented monotone real branch. They preserve the input
and the caller's default precision. Results are owned `number_t` values; release
them with `num_destroy()`.

Forward and inverse functions follow the ordinary precision rules for their inputs
and preserve the branch restrictions described below.
Inverse zeta shares its forward value and derivative through `num_zeta_pair()`.
The Hurwitz exponent inverse likewise shares its forward value and order
derivative (`num_zatahp()`) in one series and tail evaluation. Inverse factorial
reuses Γ(x + 1) for its value and Newton slope, and inverse sinc reuses πx and
sin(πx), with the same precision rules as the forward sinc function.
For non-negative log-gamma targets, the selected root is at least two, so
`num_lgammainv()` avoids locating the gamma minimum again. Negative targets
retain the minimum calculation and its domain check; `num_factorialinv()`
shares this real log-gamma refinement.
The shared continuation used by complex zeta, Hurwitz, sinc and dilogarithm inverses
traces the selected branch at a coarse working precision, then refines the endpoint
at successively higher precision. Every stage
recaptures the original target and parameter; the final forward-residual checks
and independently wider agreement still apply. Targets extremely close to one
retain full-precision tracing to preserve their distance from the pole.
Both positive log-gamma branches and the positive digamma inverse refine real
roots at progressively increasing precision, using native value and slope callbacks. The original branch
bracket is restored at each precision increase, so rounded coarse evaluations
cannot exclude the root. A zero coarse slope near the minimum triggers a higher
precision stage; the final stage retains the full residual and relative-correction
checks. `num_gammainv_m1()` shares this refinement after taking the target's
logarithm. Complex continuation also uses this real refinement to establish
its starting value, retaining its existing complex value and slope evaluations.
Complex continuation retains the checked derivative at an accepted endpoint for
the next predictor. Rejected trial steps cannot replace that endpoint derivative.
Forward and slope evaluations share their original argument and native working
values. Symbolic constants retain their precision-dependent materialisation.
The tetragamma inverse uses the ordinary third-order polygamma kernel for its
Newton slope in the right half-plane, retaining Hurwitz continuation elsewhere.
Positive integral Hurwitz orders from 2 through 32 use the same
polygamma family when the shift has positive real part; other orders and shifts
retain Euler–Maclaurin evaluation. These paths preserve the selected precision.
Higher polygamma orders also accept real values held in complex storage;
multiprecision arguments retain their component precision.
See the [historical inverse timings](benchmarks.md#historical-special-function-inverse-timings)
for measured real and complex comparisons.

| API | Real target | Returned branch |
| --- | --- | --- |
| `num_zetainv(y)` | y > 1 | x > 1 |
| `num_zetainv(y)` | finite real y ≤ 1 | first upper non-real preimage with Re(x) > 0 |
| `num_zetainvn(y, n)` | finite real or complex y; non-zero integer n | height-ordered non-real preimage |
| `num_digammainv(y)` | any finite real y | x > 0 |
| `num_trigammainv(y)` | y > 0 | x > 0 |
| `num_tetragammainv(y)` | y < 0 | x > 0 |
| `num_invE1(y)` | y > 0 | x > 0 |
| `num_invEi(y)` | any finite real y | x > 0 |
| `num_invLi(y)` | any finite real y | x > 1 |
| `num_diloginv(y)` | y ≤ π²/6 | x ≤ 1 |
| `num_polylog1inv(y)` | any finite real y | x < 1 |
| `num_lgammainv(y)` | y ≥ log Γ(xₘᵢₙ) | x ≥ xₘᵢₙ |
| `num_lgammainv_m1(y)` | y ≥ log Γ(xₘᵢₙ) | 0 < x ≤ xₘᵢₙ |
| `num_gammainv(y)` | y ≥ Γ(xₘᵢₙ) | x ≥ xₘᵢₙ |
| `num_gammainv_m1(y)` | y ≥ Γ(xₘᵢₙ) | 0 < x ≤ xₘᵢₙ |
| `num_factorialinv(y)` | y ≥ Γ(xₘᵢₙ) | x ≥ xₘᵢₙ − 1 |
| `num_normal_pdfinv(y)` | 0 < y ≤ 1/√(2π) | x ≥ 0 |
| `num_normal_logpdfinv(y)` | y ≤ −log(2π)/2 | x ≥ 0 |
| `num_invsinc(y)` | 0 ≤ y ≤ 1 | 0 ≤ x ≤ 1 |
| `num_clausen2inv(y)` | 0 ≤ y ≤ Cl₂(π/3) | 0 ≤ x ≤ π/3 |
| `num_zetapinv(y)` | y < 0 | x > 1 |

Here xₘᵢₙ is the unique positive zero of digamma, approximately 1.46163.
`num_factorialinv()` inverts Γ(x + 1), including non-integer arguments.
`invsinc` uses MARS's **normalised** sinc, sin(πx)/(πx). The density inverses
return the non-negative root; they differ from `num_normal_inv()`, which
inverts cumulative probability.
The density and log-density peaks rounded to the operand's precision return
zero, preserving that endpoint despite rounding in the forward calculation.

Hurwitz zeta has two distinct inverses:

- `num_invzetah_s(y, a)` recovers the exponent s > 1 with a fixed real shift
  a ≥ 1. The target must be positive, and must exceed 1 when a = 1.
- `num_invzetah_a(y, s)` recovers the positive shift a with a fixed real
  exponent s > 1 and positive target y.

With multiprecision operands, forward and inverse Hurwitz functions use the wider
operand precision without changing either input or the caller's default.

These domains follow the positive defining series and its derivatives.
See [DLMF, Hurwitz zeta](https://dlmf.nist.gov/25.11) and
[DLMF, polygamma functions](https://dlmf.nist.gov/5.15).

For non-real targets, most iterative inverses continue a real inverse germ along
a straight path in the target plane. The starting point is the real inverse of
Re(y) when available and regular; otherwise it is the forward value at x = 2,
or x = 1/2 for decreasing log gamma, dilogarithm, sinc and Clausen inverses.
`gammainv_m1` takes the principal complex logarithm of its target and continues
the log-gamma inverse in that log-target plane. The principal `gammainv` keeps
its dedicated guarded complex Newton refinement.
`polylog1inv` instead
uses the analytic identity 1 − exp(−y), with cancellation-safe evaluation near
zero, restricted to −π < Im(y) < π for the forward function's principal logarithm.
The normal-density inverse uses √(−2 Log(y) − log(2π)); its log-density counterpart
uses √(−2y − log(2π)). Their principal logarithm and square root continue the
non-negative real root along the same straight target path, without iterative
refinement. The real-domain and rounded-peak rules above still apply.
This selects a continuation branch; it does not enumerate every complex
root or assert that all the forward functions are globally one-to-one.
Hurwitz parameters remain real in the domains above. Purely real targets outside
the specified real domain are rejected, except that inverse zeta selects its first upper non-real preimage.

`num_zetainvn(y, n)` orders non-real solutions of ζ(s) = y with Re(s) > 0 at the supplied target.
Positive n counts upwards in the upper half-plane; negative n counts downwards in the lower half-plane.
Real preimages and trivial preimages with Re(s) ≤ 0 are excluded. For nonzero targets, qualifying
preimages can have Re(s) > 1. Complex targets have independently ordered upper and lower solutions;
the negative index is not generally the conjugate of the positive-index result at the same complex target.
This is height ordering, not continuation of numbered zeroes as the target varies.

Current finite resources limit indices and imaginary heights to 512, the right search boundary to 64, target precision
to 65536 bits, and contour observations to two million. Unresolved boundary roots (including the target −1/2 at s = 0), height ties,
cancellation or failed refinement return NaN rather than another branch. Native elementary error
allowances and agreement at increasing precision remain experimental, not a universal rounding proof.
The target's precision selects the result precision; exact targets use the current default and the
index does not increase it. `num_zetainv(0)` therefore returns the first upper nontrivial zero.

Native multiprecision work supports operands up to 32768 bits. Fixed double and
double-double operands retain their representation. Safeguarded iterations check
both the forward residual and the root correction, and honour computation
cancellation and work limits. Invalid domains, non-finite inputs or unresolved
continuation return NaN; mathematical infinities at limiting inputs are not
returned by these APIs.

A known zeta value, the two Hurwitz inverses and both positive gamma branches:

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t pi = num_const(NUM_PI);
    number_t zeta_two = num_div(num_sqr(pi), num_create_from_long(6));
    number_t exponent = num_zetainv(zeta_two);
    number_t zero = num_zetainvn(NUM_ZERO, NUM_ONE);
    number_t zero_real = num_real_part(zero), zero_imaginary = num_imag_part(zero);
    number_t shift = num_create_from_frac(3, 2);
    number_t target = num_zetah(NUM_TWO, shift);
    number_t recovered_s = num_invzetah_s(target, shift);
    number_t recovered_a = num_invzetah_a(target, NUM_TWO);
    number_t upper = num_gammainv(NUM_ONE), lower = num_gammainv_m1(NUM_ONE);
    number_t log_upper = num_lgammainv(NUM_ZERO), log_lower = num_lgammainv_m1(NUM_ZERO);
    int bytes = fmt_print("zeta inverse: {exponent:0.0(12)}\n"
                          "First upper zeta zero: {zero_real:0.0(12)} + {zero_imaginary:0.0(12)}i\n"
                          "Hurwitz exponent: {recovered_s:0.0(12)}\n"
                          "Hurwitz shift: {recovered_a:0.0(12)}\n"
                          "Gamma branches: {upper:0.0(12)}, {lower:0.0(12)}\n"
                          "Log-gamma branches: {log_upper:0.0(12)}, {log_lower:0.0(12)}\n",
                          FMT(exponent), FMT(zero_real), FMT(zero_imaginary), FMT(recovered_s), FMT(recovered_a), FMT(upper), FMT(lower),
                          FMT(log_upper), FMT(log_lower));
    return bytes < 0;
}
```

Output:

```text
zeta inverse: 2.000000000000
First upper zeta zero: 0.500000000000 + 14.134725141735i
Hurwitz exponent: 2.000000000000
Hurwitz shift: 1.500000000000
Gamma branches: 2.000000000000, 1.000000000000
Log-gamma branches: 2.000000000000, 1.000000000000
```

#### Appell functions F₂, F₃ and F₄

The parameter conventions follow the [NIST definitions](https://dlmf.nist.gov/16.13).
The real and complex evaluators support the defining series: `|x| + |y| < 1` for F₂,
`max(|x|, |y|) < 1` for F₃, and `sqrt(|x|) + sqrt(|y|) < 1` for F₄.
Finite terminating polynomials can also be evaluated outside these regions. Lower parameters at
non-positive integer poles are rejected, including apparent upper/lower cancellations.

Exact integer and rational parameters retain their values when converted to the working precision.
Multiprecision evaluation uses guarded total-degree recurrences, with an independent tail bound;
terminating, resonant or unstable auxiliary recurrences use direct triangular summation.
Fixed qfloat and qcomplex inputs stay in the native double-double implementation.
Separate-axis coefficient ratios are calculated once per index and reused across total-degree rows.
The fixed evaluator bounds each term's modulus by the sum of its component magnitudes for the
cancellation check, avoiding a square root per term.
Unsupported continuation, non-finite arguments, excessive parameter bounds, severe fixed-precision
cancellation or exhausted work budgets return NaN. Multiprecision work is limited to 32768 bits,
20000 total degrees and two million direct-series cells; fixed evaluation has smaller bounded budgets.

The following runnable example covers the corresponding [qfloat](qfloat.md), [qcomplex](qcomplex.md),
[expression](expression.md) and [matrix](matrix.md) APIs as well.

```c
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"
#include "matrix-t.h"
#include "number-t.h"
#include "qcomplex-t.h"
#include "qfloat-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    qfloat_t fixed = qf_appell_F2(QF_ONE, QF_ONE, QF_ONE, QF_ONE, QF_ONE,
                                 qf_from_double(0.125), qf_from_double(0.25));
    qcomplex_t minus_one = qc_make(qf_from_double(-1), QF_ZERO);
    qcomplex_t complex_value = qc_appell_F3(minus_one, minus_one, QC_ONE, QC_ONE, QC_ONE,
                                     qc_make(qf_from_double(0.125), QF_ZERO),
                                     qc_make(qf_from_double(0.25), QF_ZERO));
    number_t polynomial = num_appell_F4(NUM_NEG_ONE, NUM_ONE, NUM_ONE, NUM_ONE, NUM_TWO,
                                        num_create_from_long(3));
    expr_t *expression = expr_from_string("appell_F2(1,1,1,1,1,1/8,1/4)", NULL);
    matrix_t *x = mat_from_string("(0,1/16;0,0)");
    matrix_t *y = mat_from_string("(0,1/32;0,0)");
    matrix_t *matrix = mat_appell_F2(NUM_ONE, NUM_ONE, NUM_ONE, NUM_ONE, NUM_ONE, x, y);
    if (!expression || !matrix) {
        mat_free(matrix); mat_free(y); mat_free(x); expr_free(expression);
        return 1;
    }
    fmt_print("qfloat F2 = {qfloat_f2:.6f}\n", FMT(qfloat_f2, qf_to_double(fixed)));
    fmt_print("qcomplex F3 = {qcomplex_f3:.6f}\n", FMT(qcomplex_f3, qf_to_double(qc_real(complex_value))));
    fmt_print("number F4 = {number_f4:.6f}\n", FMT(number_f4, num_to_double(polynomial)));
    fmt_print("expression F2 = {expression_f2:.6f}\n", FMT(expression_f2, num_to_double(expr_eval(expression))));
    fmt_print("matrix F2[0,1] = {value:.6f}\n", FMT(value, num_to_double(mat_get_num(matrix, 0, 1))));
    mat_free(matrix); mat_free(y); mat_free(x); expr_free(expression);
    return 0;
}
```

Output:

```text
qfloat F2 = 1.600000
qcomplex F3 = 0.640625
number F4 = -4.000000
expression F2 = 1.600000
matrix F2[0,1] = 0.093750
```

Fixed-precision timings below are seven-sample medians from benchmark runs **223** (cold)
and **224** (changing), at **106 bits**. Operand parsing, result checks and disposal are
outside the timer. The argument tuples are stored in the benchmark database; complex profiles
add the catalogue's imaginary components. These are current timings, separate from the
earlier full-catalogue tables further below.

| Function | qfloat cold | qcomplex cold | qfloat changing | qcomplex changing |
| --- | ---: | ---: | ---: | ---: |
| `appell_F2` | 1.105 ms | 2.367 ms | 849.4 µs | 1.634 ms |
| `appell_F3` | 1.819 ms | 2.175 ms | 1.169 ms | 1.385 ms |
| `appell_F4` | 394.0 µs | 3.878 ms | 786.5 µs | 4.922 ms |

#### Incomplete gamma precision

For finite real `a > 0` and `0 <= x <= a + 1`, the multiprecision
implementations of `num_gammainc_lower(a, x)` and `num_gammainc_P(a, x)`
evaluate the lower tail directly. They use the positive series with initial
term `1` and recurrence `term[n] = term[n-1] * x / (a + n)`.
The sum is scaled by `exp(a*log(x) - x)/a` for the unnormalised lower gamma,
or by `exp(a*log(x) - x - log(Gamma(a+1)))` for P. Logarithmic scaling avoids
unnecessarily overflowing intermediate powers or complete gamma values.
Both lower-tail functions return zero at `x = 0` in this domain.

At higher precision, a checked binary-splitting attempt forms a common
denominator for consecutive Pochhammer factors. It reuses powers of the argument
and avoids a complex division at each term. This attempt covers orders with
real part in `[0.125,16]`, imaginary part in `[-1,1]`, and argument modulus at
most eight, with at most 8192 terms. Directed absolute-sum majorants and a
geometric tail must pass before the result is accepted; other requests retain
the ordinary recurrence. Both real and complex incomplete-gamma callers use
this kernel within their existing direct-series regions.

This preserves small tails that would otherwise lose significant digits when
subtracting the upper incomplete gamma from the complete gamma. Working
precision includes 64 guard bits, plus the positive binary exponent of `a`
when needed for the logarithmic prefactor. Convergence uses a geometric bound
on the entire remaining positive tail and the shared relative series criterion,
requiring more than the requested precision plus 16 bits of exponent separation.
The computation is bounded to 200 000 series terms; exhaustion or an
unrepresentable working precision returns an invalid numeric result rather than
silently reverting to cancellation-prone subtraction. Native finite exponent-range
underflow and overflow still apply.

In this region, `num_gammainc_upper` and `num_gammainc_Q` can also use the lower
series and a guarded complement. Unresolved cancellation retains the native direct
upper-tail calculation, including its continued-fraction path. An unregularised
upper-tail call omits an unused complete gamma value. Outside this region the
direct upper calculation and complete-minus-upper calculation remain available.

Complex lower, upper, P and Q calculations use native series, principal powers and
the native complex gamma implementation, retaining the participating precision.
They check the remaining geometric tail and cancellation before accepting a result.
The complex series excludes non-positive integer orders, limits `abs(x)` to 8 000,
uses at most 100 000 terms and limits guarded work to 65536 bits. Unsupported
inputs or unresolved cancellation return an invalid result.

#### Precision-preserving series and inverse functions

Multiprecision `num_hypergeometric_pFq` retains upper parameters, lower parameters
and the argument at the widest participating precision. Its defining series supports
`p <= q`, `p = q + 1` with `abs(z) < 1`, and terminating polynomials. It rejects
denominator poles, unsupported continuation and exhausted convergence limits.
The native series uses at most 200 000 terms and 65536 guarded working bits.
Exact parameters and arguments contribute the current default working precision.

Bounded positive parameters have additional native evaluation paths. For `1F1`,
ratio polynomials advance by addition between 64-step refreshes; rationalising
a complex lower parameter leaves a real denominator. Late terms may use shorter
significands only while an explicitly propagated absolute error stays within
the final budget. Other small parameter sets can use a balanced product tree,
with a single final division and independent geometric-tail and roundoff checks.
The product tree starts at 1024 working bits when any input is complex and 3072
for wholly real inputs, retaining the faster recurrence below those crossovers.
These paths require parameter real parts in `[1/8,16]`, imaginary magnitudes
at most one, and argument modulus at most eight. The tree admits up to eight
parameters and restricts `p = q + 1` arguments to modulus at most `5/8`;
both kernels use at most 8192 terms and 16384 working bits.
Both accelerated paths use local storage and fall back to the ordinary series
outside their parameter, precision or convergence bounds. Bounded `0F0` and
`1F0` inputs use their exponential and binomial identities instead of summation;
terminating polynomials and denominator poles retain their original handling.

`number_lerch_phi` and its `num_lerch_phi` alias use native arithmetic for real and
complex arguments. Non-positive integer orders through minus 64 use rational
generating functions derived from the [defining series](https://dlmf.nist.gov/25.14.E1).
Exact inputs retain exact rational results; ordinary stored inputs round at the
final quotient. Zero argument, zero order and unit argument use the corresponding
power, geometric and Hurwitz-zeta identities.

Other admitted inputs require `abs(z) < 0.99` and `abs(s), abs(a) <= 128`.
Non-positive real shifts are excluded. The general disk calculation uses at most
65536 terms and supports result precisions through 8192 bits. It retains the
greatest stored input precision, or the default when all inputs are exact.
Original exact and named inputs are recaptured during guarded refinement.
Unsupported inputs and exhausted convergence or cancellation guards return NaN.

The native defining series shares immutable shifted-power generations with the
zeta family. Bounded integer grids can accumulate coefficients and their errors
without a floating-point owner per term; other cases retain native floating-point
work. Analytic tail bounds, arithmetic allowances and independently wider
agreement precede publication. This guarded policy is experimental and is not a
universal correct-rounding certificate.

Complex `num_gamma`, `num_lgamma` and `num_gammainv` retain their participating precision instead
of converting to qcomplex. Gamma uses recurrence and a guarded Stirling expansion;
log gamma tracks the logarithm's branch through that recurrence. Inverse gamma
refines the established logarithmic branch with increasing precision and checks
the final defining residual. Both real and complex inverse gamma plan their precision
stages backwards from the target, avoiding a redundant almost-full-precision stage.
Their Newton slopes use half-stage precision plus guard bits, while the final
correction and residual retain the full accuracy checks. Intermediate stages apply
a correction once half-stage accuracy is established. When a final iterate already passes both the correction and
logarithmic-residual checks, it is retained without a redundant final gamma evaluation.
At higher precision, rising factorials use short polynomials with exact integer
coefficients and reusable powers. An argument bound preserves the recurrence's
complete-turn count. The Stirling correction uses rectangular splitting and
shortens coefficient precision using an absolute Bernoulli bound; complex powers
and accumulators retain full working precision.
A rejected input or unresolved calculation
returns an invalid number rather than a lower-precision answer.

Real inverse erf and erfc use guarded native refinement that preserves very small
complementary probabilities. Complex inverse
secant and cosecant use guarded logarithmic identities with the same principal
branches. Legendre chi reuses small blocks of powers, with a geometric remainder
bound determining the required terms. Appell F₁ also recognises the exact reduction
`F1(a,b1,b2;a;x,y) = (1-x)^(-b1)*(1-y)^(-b2)` before summing its general recurrence.

#### Clausen functions

`num_clausen(order, theta)` takes a positive integer order and an angle in
radians; `num_clausen2(theta)` is exactly `num_clausen(2, theta)`.
Real-valued angles held in multiprecision complex storage use the ordinary real
kernel at their component precision. This also permits inverse continuation to
start from a real anchor when the target's real part is outside the real inverse
range.
The C API requires the order in `num_clausen`. In contrast, MARS Lab's
one-argument input names `clausen(theta)` and `clausen2(theta)` both select
order two; use `Cl(n,theta)` for another order. See the
[expression spellings](expression.md#clausen-functions).

For real angles, even
orders use the sine Fourier series and odd orders the cosine Fourier series.
Order one is `-ln(2*abs(sin(theta/2)))`, with logarithmic poles at multiples
of `2*pi`; higher orders are continuous and periodic on the real axis.

Real inputs are evaluated using real arithmetic. Fixed-precision and
arbitrary-precision inputs retain their native precision. Nonreal inputs use
the [holomorphic Clausen continuation](qcomplex.md#clausen-functions),
including its exclusion of nonreal points on `Re(z) = 2*k*pi`. Order zero
and non-finite inputs return NaN. Each call returns an owning number.

### Bessel Y

`num_bessel_Y(order, argument)` returns an owning principal Bessel function
of the second kind, including Y₀. Real and complex inputs use native arithmetic at
the greatest input precision; exact inputs contribute the current default
precision. The calculation does not change the input values or the default
precision setting. Positive real arguments and real orders return real
numbers; other non-zero arguments can return complex numbers.

The branch is `-pi < arg(z) <= pi`. An exactly negative real argument uses
the upper bank even if its imaginary zero is negative. Approaching the cut
from below gives the lower-bank limit. For integer `n`,
`Y_-n(z) = (-1)^n*Y_n(z)` and
`Y_n(-x+i0) = (-1)^n*(Y_n(x)+2*i*J_n(x))`, where `x > 0`.
At the origin, negative half-integer orders have the finite value zero.
Other origin values, including Y₀, return NaN.

Integer orders and real arguments use native real kernels. Complex integer-order values
use the logarithmic and harmonic-number series, avoiding division by
`sin(pi*order)`. Non-integer orders use the J/Y connection formula and the
native arbitrary-precision I series, with rotations towards the right
half-plane and explicit principal-branch phase corrections. Extra bits
resolve orders close to integers. The series checks its remaining tail
and accumulated cancellation before returning a value.

Order magnitudes must be at most 1000. Complex arguments and non-integer
orders also require argument magnitude at most 1000. Real arguments with
integer orders can exceed that argument limit. Work precision is limited
to 65536 bits, including any nested I evaluation; series stop after 20000
terms. Non-finite inputs, unresolved cancellation, unsupported ranges and
exhausted guards return NaN. Results are unscaled. The qfloat and qcomplex
wrappers additionally have the exponent range of their component type.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t value = num_bessel_Y(NUM_ZERO, NUM_ONE);
    fmt_print("Y_0(1) = {value:.15f}\n", FMT(value, num_to_double(value)));
    num_destroy(&value);
    return 0;
}
```

```text
Y_0(1) = 0.088256964215677
```

The result is detached from numeric scopes and must be released explicitly.
The example rounds only its displayed output to double precision. See also
the [qfloat](qfloat.md) and [qcomplex](qcomplex.md#bessel-y) APIs.

### Modified Bessel K

`num_bessel_K(order, argument)` returns an owning number containing the
principal modified Bessel function of the second kind. Both operands may be
real or complex. Non-finite operands, a zero argument, or an operand magnitude
greater than 1000 return NaN. Real orders with positive real arguments return
real values; other supported arguments follow the principal logarithm and power
branches and may return complex values. The input values are not modified.
The result is detached from numeric scopes and must be released explicitly
with `num_destroy(...)`.

The result uses the greatest input precision, with exact inputs contributing
the current default precision, including exact Cartesian components. Evaluation
adds working precision for cancellation and proximity to integer orders, then
rounds the result back to the requested precision. Integer orders use harmonic
series for K₀ and K₁ followed by recurrence. These calculations reuse native
working values throughout the series and recurrence.
Non-integer orders use two reduced
I-series with gamma factors. Each series is limited to 20000 iterations; failure
to converge returns NaN. The near-integer guard also rejects an unrepresentable
distance estimate or a required distance correction above 65536 bits. This is
not a uniform 65536-bit cap on the total working precision.

The qfloat and qcomplex interfaces delegate to this evaluator and round to
double-double components. Symbolic argument derivatives, affine primitives and
finite sums belong to the [expression layer](expression.md#inverse-hyperbolic-sine-fourier-pair).

### Modified Bessel I

`num_bessel_I(order, argument)` returns an owning number containing the
unscaled modified Bessel function of the first kind. Order zero selects
`I_0(z)`. Real, complex, exact rational and fixed-precision inputs use the
widest input precision; exact inputs contribute the current default precision.
The result is a multiprecision real or complex number, except for exact
zero-argument limits. Inputs and the default precision setting are preserved.
The [qfloat](qfloat.md#modified-bessel-i) and
[qcomplex](qcomplex.md#modified-bessel-i) APIs round this same kernel.

The defining series, from [DLMF 10.25.2](https://dlmf.nist.gov/10.25.E2), is

$\quad\begin{array}{l}\displaystyle I_\nu(z)=\sum_{k=0}^{\infty} \frac{(z/2)^{\nu+2k}}{\Gamma(k+1)\Gamma(k+\nu+1)}.\end{array}$

Its principal power uses `-pi < arg(z) <= pi`. An exactly negative real
argument takes the upper-bank value irrespective of signed zero. Real
integral orders give real results on either real half-axis; other real
orders can give complex results on the negative axis. The shifted series
retains the non-zero tail at negative integer orders, satisfying
`I_-n(z) = I_n(z)`, and preserves small coefficients at nearby orders.

At zero, order zero gives one; orders with positive real part and negative
integer orders give zero. Other zero limits return NaN, including purely
imaginary non-zero orders and negative non-integral real orders.

Bessel I and [Struve L](#modified-struve-l) share one guarded series engine
and complex gamma values at the working precision. Both input magnitudes
must be at most 1000. Work precision adds 96 bits plus
`ceil(4*(abs(order)+abs(argument)))`, with additional bits near non-positive
half-integers, and may not exceed 65536 bits. The forward sum stops by series
index 20000. Tail and cancellation checks reject unresolved values, and
exponent overflow/underflow or non-finite inputs return NaN. These bounds
describe supported numerical coverage, not a guarantee of convergence at
every point. No scaled or large-argument asymptotic evaluator is provided.

For bounded positive-real-part denominator parameters, high-precision forward
sums use a product tree with one final division. The tree works directly
with the two denominator factors of each Bessel or Struve recurrence.
Directed tail and accumulated roundoff bounds must pass before a sum
is accepted; the ordinary recurrence remains the fallback. Non-negative
integer orders also use integer powers and factorial identities for the
normalisation, avoiding logarithms and exponentials without replacing
division by an approximate reciprocal.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t bessel = num_bessel_I(NUM_ZERO, NUM_ONE);
    fmt_print("I_0(1) = {bessel:.16n}\n", FMT(bessel));
    return 0;
}
```

```text
I_0(1) = 1.266065877752008
```

### Ordinary Struve H

`num_struve_H(order, argument)` returns an owning number containing the
unscaled principal ordinary Struve function. Real and complex orders and
arguments are accepted, including exact integer and rational inputs. The
result retains the greater input precision; exact inputs contribute the
current default precision. Neither inputs nor the default precision setting
are changed. Results use multiprecision real or complex storage, except for
exact zero limits. The [qfloat](qfloat.md#ordinary-struve-h) and
[qcomplex](qcomplex.md#ordinary-struve-h) APIs round the same kernel.

The defining series is

$\quad\begin{array}{l}\displaystyle \mathbf H_\nu(z)=\sum_{k=0}^{\infty} \frac{(-1)^k(z/2)^{\nu+1+2k}}{\Gamma(k+3/2)\Gamma(k+\nu+3/2)}.\end{array}$

See [DLMF 11.2.1](https://dlmf.nist.gov/11.2.E1). The principal power uses
the original argument, with `-pi < arg(z) <= pi`; the negative axis itself
uses the upper bank, irrespective of signed zero. Integral real orders
give real results on either real half-axis. Other orders can produce
complex values for negative real arguments.

H shares the guarded gamma and series engine with [Struve L](#modified-struve-l)
and [Bessel I](#modified-bessel-i). It negates the recurrence's squared
argument and includes the shifted seed's `(-1)^k` factor, rather than using
a branch-sensitive power rotation. Backwards multiplication crosses
reciprocal-gamma zeros without division by poles. In particular,
`H_(-m-1/2)(z) = (-1)^m J_(m+1/2)(z)` for integers `m >= 0`.
Nearby orders retain their small, non-zero coefficients. Complex gamma
coefficients use the guarded multiprecision expansion, not a fixed-precision
complex gamma fallback.

At zero, `Re(order) > -1` and real orders `-3/2, -5/2, ...` give zero;
real order `-1` gives `2/pi`. Other zero limits return NaN, including
divergent real cases and oscillatory complex cases.

Finite input magnitudes are limited to 1000. Work precision adds 96 bits
plus `ceil(4*(abs(order)+abs(argument)))` and extra bits near non-positive
half-integer orders, up to 65536 total bits. The forward series is limited
to index 20000. Decreasing term ratios bound the remaining tail; the absolute
term sum checks cancellation, including the alternating real-axis case.
Failed numerical guards, unresolved zeros and exponent overflow/underflow
return NaN. There is no scaled or asymptotic evaluator, so the input bounds
do not guarantee success at every point.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t ordinary = num_struve_H(NUM_ZERO, NUM_ONE);
    fmt_print("H_0(1) = {ordinary:.15n}\n", FMT(ordinary));
    return 0;
}
```

```text
H_0(1) = 0.568656627048288
```

### Modified Struve L

`num_struve_L(order, argument)` returns an owning number containing the
unscaled principal modified Struve function. It accepts real and complex
orders and arguments, including exact integers and rationals, and uses the
greater input precision; exact inputs contribute the current default
precision. Inputs and the default precision setting are preserved. The result
is a real or complex value at that precision, except for exact zero limits.
The [qfloat](qfloat.md#modified-struve-l) and
[qcomplex](qcomplex.md#modified-struve-l) entry points round this same kernel.

The defining series is

$\quad\begin{array}{l}\displaystyle \mathbf L_\nu(z)=\sum_{k=0}^{\infty} \frac{(z/2)^{\nu+1+2k}}{\Gamma(k+3/2)\Gamma(k+\nu+3/2)}.\end{array}$

See [DLMF 11.2.2](https://dlmf.nist.gov/11.2.E2). The principal power uses
`-pi < arg(z) <= pi`; the negative real axis itself takes the upper-bank
value, irrespective of signed zero. Real integral orders give real values
on either real half-axis. Real non-integral orders can give complex results
on the negative axis.

The series shares its engine with [Bessel I](#modified-bessel-i) and is
seeded where both gamma arguments have positive real parts,
then summed backwards and forwards. Consequently reciprocal-gamma poles
contribute zero coefficients, rather than making the function undefined.
In particular, `L_(-m-1/2)(z) = I_(m+1/2)(z)` for integers `m >= 0`.
Nearby orders retain their small, non-zero coefficients.

At `z = 0`, the result is zero for `Re(order) > -1` and real orders
`-3/2, -5/2, ...`; real order `-1` gives `2/pi`. Other zero limits return NaN,
including divergent real cases and oscillatory complex cases.

Numerical coverage is restricted to finite inputs with `abs(order) <= 1000`
and `abs(argument) <= 1000`. Work precision adds 96 guard bits plus
`ceil(4*(abs(order)+abs(argument)))`, with extra bits for the distance of
non-positive orders from half-integers. Work above 65536 bits is rejected.
The forward sum is limited to series index 20000. A decreasing ratio bounds
the remaining tail, and the absolute term sum checks whether cancellation
has consumed the guard precision. Failure of these checks, unresolved zeros,
or exponent overflow/underflow returns NaN. There is no scaled or asymptotic
large-argument evaluator, and the finite input bounds do not guarantee that
every point passes the numerical guards.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t value = num_struve_L(NUM_ZERO, NUM_ONE);
    fmt_print("L_0(1) = {value:.16n}\n", FMT(value));
    return 0;
}
```

```text
L_0(1) = 0.7102431859378909
```

### Exact Integer and Number-Theory Functions

| Function | Meaning |
| --- | --- |
| `num_factorial(n)` | Returns the exact factorial `n!`. |
| `num_fibonacci(n)` | Returns the exact `n`th Fibonacci number. |
| `num_partition(n)` | Returns the exact number of unrestricted integer partitions of `n`. |
| `num_gcd(a, b)` | Returns the greatest common divisor. |
| `num_lcm(a, b)` | Returns the least common multiple. |
| `num_mod(a, m)` | Returns the canonical remainder modulo `m`. |
| `num_divmod(a, b, &q, &r)` | Produces quotient `q` and remainder `r`; returns `0` on success. |
| `num_gcdext(a, b, &g, &x, &y)` | Produces Bézout coefficients satisfying `ax + by = g = gcd(a, b)`; returns `0` on success. |
| `num_powmod(a, e, m)` | Returns modular exponentiation `a^e mod m`. |
| `num_modinv(a, m)` | Returns the multiplicative inverse of `a` modulo `m`, or an invalid value when none exists. |
| `num_is_prime(n)` | Returns `true` when `n` passes the library's primality test. |
| `num_prove_prime(n)` | Returns `PRIME`, `COMPOSITE`, or `UNKNOWN` according to the proof result. |
| `num_next_prime(n)` | Returns the least prime strictly greater than `n`. |
| `num_prev_prime(n)` | Returns the greatest prime strictly less than `n`. |
| `num_factors(n)` | Returns the exact prime factorisation as an owned `number_factors_t`. |
| `num_bit_length(n)` | Returns the number of significant bits in the absolute integer value. |
| `num_test_bit(n, i)` | Tests whether bit `i` is set. |
| `num_set_bit(n, i)` | Returns `n` with bit `i` set. |
| `num_clear_bit(n, i)` | Returns `n` with bit `i` cleared. |
| `num_bit_not(n)` | Returns the bitwise complement. |
| `num_bit_and(a, b)` | Returns the bitwise AND. |
| `num_bit_or(a, b)` | Returns the bitwise OR. |
| `num_bit_xor(a, b)` | Returns the bitwise exclusive OR. |
| `num_shl(n, bits)` | Shifts left; a negative count delegates to a right shift. |
| `num_shr(n, bits)` | Shifts right; a negative count delegates to a left shift. |
| `num_isqrt(n)` | Returns `floor(sqrt(n))` exactly for a non-negative integer. |

`num_partition()` uses Euler's pentagonal recurrence for small indices and a
Hardy–Ramanujan–Rademacher series for larger individual counts. Directed rounding
and a proved remainder bound must isolate one integer before the result is
accepted; this is an exact computation, independent of the selected decimal
precision. It uses the existing numerical libraries and retains no growing
table between calls. Both paths poll the current `computation_t` for cancellation,
work limits and deadlines, returning `NUM_NAN` after a stop without publishing a
partial count. Negative exact integers return zero; non-integral and inexact
arguments are rejected.

The scalar integer operations are also exposed by the native expression parser
and MARS Lab, including three-argument `powmod(a,e,m)`. No floating-point
conversion is used for its operands. Multi-result routines use an explicit
component selector in scalar expressions; see the [expression guide](expression.md#value-only-functions-owning)
for the callable spellings and examples.

Binary arithmetic combines compatible numerical values automatically.

`num_factors()` honours the current `computation_run()` control during trial
division and repeated factor removal. Cancellation, a deadline or an exhausted
work budget returns `NULL` and discards partial factors. Without a control,
factorisation is unrestricted and a difficult composite can take a long time;
operand size alone does not predict its cost.

Appell F₁ is the two-variable member of `num_lauricella_F(...)`. Its native real and
complex paths group the defining double series by total degree and generate the
coefficients with a three-term recurrence. This avoids nested summation and
retains the participating precision for real and complex parameters. The
convergent-series domain is `|x|, |y| < 0.95`. A non-positive integer `a`, or terminating upper parameters
on both nonzero axes, also permits finite polynomial evaluation outside that region when the total degree
is below 100000. Poles, exhausted iteration or
cancellation guards, and work above 65536 bits return NaN. General pFq and
higher-dimensional Lauricella calls retain native multiprecision through the
ordinary `number_t` precision and promotion rules.

Complex Bessel J shares the guarded cylindrical series used for Bessel I and
Struve H/L. Complex Lommel s uses its defining power series and differentiates
the same terms for argument derivatives. Both support argument magnitudes up
to 1000 with a 65536-bit work limit; singular parameters, undefined limits and
failed convergence or cancellation guards return NaN. Principal powers take
the upper bank on the negative real axis.

Bounded complex Lommel parameters share the cylinder product tree after
factoring the quadratic series denominator into two rising factorials.
Argument derivatives use the same tree with linear term weights and one
final division by the argument. The tail bound includes these weights,
including a vanishing leading derivative term. Unsupported tree parameters
retain the original recurrence, and real Lommel retains its existing real
series, which was faster in the measured workloads.

The complex error functions use an entire Kummer series with additional
precision for exponential cancellation. At high precision and squared argument
modulus at most eight, they share the guarded lower-gamma binary split with
order one-half. This evaluates the same series with one final division rather
than a complex division for every term. The split checks its tail and roundoff;
the error-function caller also checks cancellation after the exponential
prefactor, carrying the split's error allowance through that check. Arguments
outside the split's working limits retain the ordinary recurrence.
Purely imaginary inputs also retain that recurrence below 1536 working bits,
where their real series terms are cheaper than constructing the split tree.
Shared guarded products use two real multiplications when one operand is real,
retaining either input's permitted aliasing. The supported complex magnitude is
at most 140, subject to a 65536-bit work limit. Real erf/erfc use native arithmetic at the
participating precision. Real and complex inverse erf/erfc refine an initial
estimate with checked Halley iteration, increasing working precision as the
estimate improves, and verify the final forward residual. The precision schedule
is planned backwards from the final budget, avoiding an almost full-size
intermediate stage. When the current final iterate already passes both the
correction and forward-residual checks, it is returned directly.
Near the real erf endpoints, the solver uses the small complementary probability
as its residual; reflection likewise protects erfc inputs close to two. This
avoids losing that probability when an early, shorter stage rounds erf to one;
the starting estimate does not limit the result to double precision. Inverse
erfc works directly with small complementary probabilities. Non-convergence
returns NaN, rather than an unchecked finite result. Real endpoint values
retain their signed infinities.

Native real inverse gamma similarly increases Newton working precision in stages and
checks the final logarithmic gamma residual. It retains the existing real branch
selection; an approximate seed never determines the returned accuracy. Newton's
slope uses half the current working precision plus 32 guard bits: its rounding
error is multiplied by the small residual. The correction and final logarithmic
residual still have to satisfy the full result-precision checks.

For non-negative integer orders of at least two, native real and complex Legendre chi use
the direct odd-power series inside `|z| < 0.95`. A geometric tail bound and a
roundoff check control convergence. Outside this region the existing
polylogarithm continuation remains available.

Real [Appell F₁](https://dlmf.nist.gov/16.13) uses native real arithmetic throughout. Both real and complex paths sum
by total degree and advance their linear coefficients by addition, refreshing
them every 64 terms. Shifted upper and lower parameters retain all their input
bits and every permitted integer shift, while simple dyadic parameters avoid
full-width zero padding. When complex parameter products fit exactly in the
working precision, an exact quadratic recurrence supplies the numerator and
real squared denominator of their ratio. Other parameters retain ordinary
complex division. When `a` has positive real part, `c-a` is a positive integer
at most eight and both parameters have short binary significands, the ratio instead uses a finite
rising-factorial quotient whose polynomials remain exact. Guarded complex
products use three real multiplications inside the existing absolute roundoff
allowance. Terminating numerators use their finite degree rather than the infinite-series radius restriction.
Lower-parameter poles and cancellation checks remain enforced.

For those short rising-factorial quotients, both native real and complex kernels can reduce
the precision of late coefficient states at 1024–8320 working bits. The checked
region requires `|x|, |y| <= 7/16`, `|b1| + |b2| <= 8` and
`|x+y| + |x*y| <= 7/8`, using conservative magnitude bounds. Initial terms,
recurrence factors and final accumulators keep their full precision. Directed
absolute errors advance through the two-state recurrence, including input
rounding and the remaining homogeneous error tail. The positive-real-part
rising-factorial quotient has modulus at most one, so these errors also bound
the weighted sum. A failed final error check retries the full-precision
recurrence before writing an aliased output; other parameters retain their
existing evaluator.

Appell F₁, complex error functions, complex polylogarithms and integer-order Bessel K use directed
upper and lower magnitude bounds for convergence checks where a square root
is unnecessary. These conservative bounds leave the mathematical modulus and
the returned function definitions unchanged.

Appell, Legendre chi and polylogarithm series compare binary exponents of their
directed bounds before accepting a small term. This avoids repeated products of
full-width significands. Chi's exponent test includes an upper bound for its
geometric tail factor. An inconclusive comparison continues summation, so this
shortcut can require an extra term rather than accepting one prematurely.
Integer polylogarithms of orders two through 32 attempt rectangular splitting
at 384 through 16384 result bits when the transformed argument has modulus at
most 0.9. Short powers are reused within each block; late blocks use fewer
relative bits under an explicit absolute roundoff allowance. Directed geometric
tails and cancellation checks validate each result. Real dilogarithms use the
same native block evaluator and retain ordinary native continuation outside this region. The complex
continuation chooses a smaller reflected argument before inversion when
available, avoiding repeated reciprocal transformations near the unit circle.

Dilogarithm and polylogarithm paths propagate NaN components before comparing
inputs with finite special values such as zero and one.

The related Gaussian PDF, log PDF and CDF also retain complex working precision.
The CDF uses `erfc(-x/sqrt(2))/2` so small negative-tail probabilities survive
instead of cancelling in `1 + erf(x/sqrt(2))`.

Return conventions in this area:

- functions returning `number_t` return an owning by-value result
- the caller should later pass that result to `num_destroy(...)`
- paired-output helpers such as `num_sincos(...)` and `num_sinhcosh(...)`
  return an `int` status code, with `0` for success and `-1` for invalid input

## Examples

### Basic Arithmetic and Beta

For positive exact integer arguments, `num_beta()` uses
`B(m,n) = 1 / (n × binomial(m+n−1,m−1))`, with the smaller argument as `m`.
This avoids rounding through gamma functions. The smaller argument must fit
`unsigned long`; larger pairs use numerical evaluation. Fractions exceeding
the working precision's normal rational-size budget are rounded as usual.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"
#include "string-t.h"

int main(void) {
    number_t a = num_create_from_string("2");
    number_t b = num_create_from_string("3");
    number_t c = num_create_from_string("5/6");
    number_t sum = num_add(a, c);
    number_t beta = num_beta(a, b);
    fmt_print("2 + 5/6 = {sum}\nbeta(2, 3) = {beta}\n", FMT(sum), FMT(beta));
    num_destroy(&a);
    num_destroy(&b);
    num_destroy(&c);
    num_destroy(&sum);
    num_destroy(&beta);
    return 0;
}
```

```text
2 + 5/6 = ¹⁷⁄₆
beta(2, 3) = ¹⁄₁₂
```

### Runnable README Output Examples

These examples are mirrored by `tests/number/test_number_readme.c`, so the
documented output stays tied to the public `number_t` API.

### Exact Rational Arithmetic

```c
#include <stdio.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t a = num_create_from_frac(2, 3);
    number_t b = num_create_from_string("5/4");
    number_t product = num_mul(a, b);
    fmt_print("(2/3) * (5/4) = {product}\n", FMT(product));
    return 0;
}
```

```text
(2/3) * (5/4) = ⅚
```

### Exact Combinatorics

The upper argument of `num_binomial(n, k)` may be fractional, negative, irrational or complex. For bounded
non-negative integer orders, the falling product `n(n−1)…(n−k+1)/k!` avoids gamma poles and retains exact rational
coefficients within the usual precision budget. Thus C(1/2, 2) = −1/8 and C(−4, 3) = −20. Inexact operands,
including π, keep their working precision; C(π, 3) is approximately 1.280108130702. Other lower arguments use
the supported gamma continuation, retaining the signs of real gamma factors.
For a non-integral lower argument, a denominator Gamma pole gives zero when the numerator is regular;
for example C(−1/2, 1/2) = 0. A negative integral upper argument with a non-integral lower argument has
an uncancelled numerator pole and fails with `EDOM`. These cases are distinct from the exact
integer-order polynomial continuation described above.

```c
#include <stdio.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t n = num_create_from_long(52);
    number_t k = num_create_from_long(5);
    number_t c = num_binomial(n, k);
    fmt_print("C(52, 5) = {c}\n", FMT(c));
    return 0;
}
```

```text
C(52, 5) = 2598960
```

### Multiprecision Special Functions

The generic special-function layer includes `num_zeta(s)` and `num_zetap(s)`
for the Riemann zeta function and its derivative, together with
`num_zetah(s, a)` and `num_zatahp(s, a)` for the Hurwitz zeta function and its
partial derivative with respect to `s`. The trailing `p` denotes a derivative.
Dispatch preserves the participating native real or complex precision, including
values constructed from qfloat and qcomplex inputs.

The native Euler–Maclaurin zeta paths share a scaled recurrence for the combined
rising product and endpoint power. Its quadratic factor advances by finite
differences, avoiding separate factorial products and powers at each correction.
One endpoint exponential supplies the integral, endpoint and correction terms.
Analytic derivatives advance alongside the value without dividing by a possibly
zero rising product; value-only calls omit derivative work. This also applies to
[Hurwitz zeta](https://dlmf.nist.gov/25.11#iii). Riemann finite sums evaluate prime powers once and
construct composite powers by multiplication, using a directly indexed sieve.
Derivative sums also reuse the prime logarithms, constructing composite
logarithms by addition.
Above 512 working bits, their finite sums grow with
precision instead of retaining a fixed 128-term length. Both value and derivative
paths also extend the finite sum with the magnitude of the imaginary argument, so higher zero-search windows
do not retain a summation length suited only to small heights. Both paths retain their convergence checks and
precision-dependent Bernoulli corrections; an
exhausted correction allowance still returns NaN rather than an unchecked value.

At 1024–8192 bits, moderate complex derivative parameters also allow shorter rising-product state.
The arithmetic check scales its absolute error by `32^(-k)`, since the normalised
Bernoulli coefficient has magnitude below `4/32^k`. Value and derivative errors
advance together through the quadratic recurrence; zeros require no relative-error
division. Factors and final sums retain their full precision. The shortened path
commits only after convergence and a successful propagated-error check; unsupported
parameters, large intermediate magnitudes and exhausted bounds retain the original
full-state recurrence. Native real kernels and value-only calls retain their ordinary
full-state recurrence, avoiding the extra checking overhead on those paths.

For moderate Hurwitz parameters, the finite shifted sum groups thirty-two
consecutive bases around one inverse-power anchor. The
[binomial expansion](https://dlmf.nist.gov/4.6.E7) supplies coefficients shared
between block centres. Symmetric centres make all odd moments zero, halving the
Horner polynomial; even moments use sixteen positive scalar recurrences. Analytic coefficient derivatives
remain valid at zero and negative integral orders. A common positive-coefficient
majorant bounds both polynomial tails, while guarded arithmetic and explicit
absolute roundoff checks protect the completed sum. The Euler–Maclaurin tail
and branch conventions remain unchanged.
Coefficient and moment precision decrease with degree using a proved
three-eighths bound on block radii and a 320-bit allowance for coefficient growth.
The final sum retains its full guarded precision. Coefficient storage is local,
limited to 4 864 even-degree entries per requested output, and released on return.

The attempt applies to finite-sum precisions of 1024–8320 bits, exponent and
offset moduli at most sixteen, offset real part at least one quarter, and
64–4 096 terms. Other inputs and exhausted bounds retain the ordinary sum.
Public Hurwitz derivative kernels also attempt these blocks at integral orders,
including zero and negative orders: differentiating the rising-factorial
recurrence does not divide by a factor that can vanish. Value-only integral
orders retain the ordinary finite sum. The complex kernel uses direct powers for
value-only machine-word orders; its ordinary derivative fallback shares each
base logarithm between the term and its derivative.
Riemann zeta, real Hurwitz zeta at positive offsets and their order derivatives
use native finite sums and checked Euler–Maclaurin tails. Positive integer and
half-integer Hurwitz shifts can reduce to the Riemann family and finite
corrections. Identical captured points share transient powers across separately
guarded expansions; their sums, endpoint terms and tails remain separate.
Other supported arguments retain native continuation or recurrence paths.
The shared kernel follows the
[Euler–Maclaurin representation](https://dlmf.nist.gov/25.2#iii). No reference
library supplies a production fallback; unsupported inputs and exhausted guards
return an invalid result without modifying the input.

`num_zeta_pair(s, &derivative)` returns the zeta value and writes its analytic
derivative to `derivative`. Use it when both results are needed.
Both outputs belong to the caller and must be released independently. Passing
NULL for the derivative requests only the value; invalid arguments and exhausted
convergence guards retain the ordinary NaN behaviour.

The following README example requests both values at 256 bits:

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(256);
    number_t s = num_create_from_string("2.25"), derivative;
    number_t value = num_zeta_pair(s, &derivative);
    fmt_print("zeta(2.25) = {value:.6f}; derivative = {derivative:.6f}\n",
        FMT(value, num_to_double(value)),
        FMT(derivative, num_to_double(derivative)));
    num_destroy(&value);
    num_destroy(&derivative);
    num_destroy(&s);
    num_set_default_prec_bits(saved);
    return 0;
}
```

```text
zeta(2.25) = 1.460212; derivative = -0.580229
```

Complex asymptotic corrections test component exponents directly, reserving an
extra bit for their sum. This avoids allocating a magnitude temporary for each
correction. Polylogarithm and Legendre chi series also use exact integer division
when their denominator fits `unsigned long`; checked binary exponentiation detects
overflow and retains the full native denominator path. Complex polylogarithm and
exponential-integral convergence tests use conservative component bounds rather
than repeated square roots. The [polylogarithm series](https://dlmf.nist.gov/25.12#ii)
and its existing continuation and domain restrictions remain in use.

Multiprecision digamma and polygamma balance argument shifts against their
asymptotic correction series. Trigamma and tetragamma share this kernel for native
real and complex operands. Corrections stop below the guarded precision target.
At 640–32768 working bits, positive-real-part complex recurrence sums for orders
zero through three use sixteen-factor rising polynomials. Exact integer coefficients
and reusable argument powers provide normalised derivatives; Newton's identities
recover the reciprocal power sums with one reciprocal per block. The 128 working
guard bits cover polynomial and low-order identity cancellation. Real operands
share the zero-imaginary kernel from 3072 output bits, preserving cheaper ordinary
real division below that threshold. Other orders, precisions and left-half-plane
arguments retain individual recurrence shifts. For supported low orders at
512–8192 complex output bits or 3072–8192 real output bits, the cheaper blocks
permit a larger shift target, reducing the required Bernoulli prefix without
excessive work on changing inputs.

For complex digamma and both real and complex polygamma orders up to 64,
Bernoulli coefficient precision decreases as the weighted terms shrink.
A directed factorial bound uses `abs(B_(2n)) < 4*(2n)!/32^n`, retaining at least
128 coefficient bits and keeping each shortened coefficient's weighted absolute
error below `2^(-work-32)`. Powers, terms and accumulators retain their full
guarded precision. Working budgets outside 640–65536 bits and higher orders keep
the original full coefficient precision. Real digamma uses the native real kernel.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    num_set_default_prec_bits(256);

    number_t x = num_create_from_string("2.345");
    number_t gamma_x = num_gamma(x);
    number_t lgamma_x = num_lgamma(x);

    fmt_print("gamma(2.345)  = {gamma_x:.77n}\nlgamma(2.345) = {lgamma_x:.77n}\n", FMT(gamma_x), FMT(lgamma_x));
    return 0;
}
```

```text
gamma(2.345)  = 1.1992978294153192855268153358879569120923525584905703781289979370034378685904
lgamma(2.345) = 0.18173624337757203797862933229995978550118791690492470651875093221924437275614
```

### Multiprecision Complex Functions

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    num_set_default_prec_digits(50);

    number_t z = num_create_from_string("1 + i");
    number_t exp_z = num_exp(z);

    fmt_print("exp(1 + i) = {exp_z}\n", FMT(exp_z));
    return 0;
}
```

```text
exp(1 + i) = 1.468693939915885157138967597326604261326956736629 + 2.2873552871788423912081719067005018089555862566684i
```

## Benchmarks

The generic numeric layer has a matching benchmark target:

```sh
make bench_number_maths
```

It exercises the public `number_t` API across the representative arithmetic,
elementary, and special-function workload used to track numeric performance.

## Benchmark Coverage

The dated tables below retain the implementation and protocol measured in each
pass. Archived GNU-backed results remain historical evidence; newer native
measurements identify their independent reference libraries separately. The
[latest native audit](#native-number-performance-audit-27-december-2026) and
[independent library comparisons](#independent-library-comparisons)
distinguish the broad sweep from its confirmations and give the current qualification
against the native implementation's 1.01× elapsed-time target.

The dedicated `number_t` maths benchmark includes matching timing cases at:

- `256` bits
- `512` bits
- `768` bits
- `1024` bits
- `2048` bits
- `4096` bits

across the broad maths slice used to track the multiprecision backend.

Benchmark source:

- [`bench/number/bench_number_maths.c`](../bench/number/bench_number_maths.c)

There is also a scope-focused benchmark target:

```sh
make bench_number_scope
```

That benchmark compares:

- ordinary manual ownership with explicit `num_destroy(...)`
- broad whole-scope temporary accumulation
- the preferred `scoped temporaries + owned rolling state` pattern

Recent sample results on this tree showed the preferred rolling pattern beating
the fully manual path, while the "scope everything and destroy nothing until
leave" pattern remained slower:

```text
real chain               manual= 129.082 ms  scoped= 125.772 ms  ratio= 1.026x
real scoped+roll         manual= 129.082 ms  scoped= 110.554 ms  ratio= 1.168x
complex chain            manual= 221.584 ms  scoped= 225.807 ms  ratio= 0.981x
complex scoped+roll      manual= 221.584 ms  scoped= 198.489 ms  ratio= 1.116x
```

Run it from the repository root with:

```sh
make bench_number_maths
MARS_BENCH_SCALE=10 ./build/release/bench/number/bench_number_maths
MARS_BENCH_FORMAT=md ./build/release/bench/number/bench_number_maths
```

Persistent timings are now recorded by `make bench-db ARGS='run'` and published
with `make bench-db ARGS='update-docs'`. These tables identify the exact run,
machine, backend and precision; the focused benchmark above remains available
for separate investigations. See [the benchmark guide](benchmarks.md#persistent-mathematical-benchmarks)
for selection, interruption recovery and raw sample storage.

The unrestricted integer cases use 512–1215-bit operands, including a 521-bit prime,
and cover ordinary arithmetic as well as integer-specific functions. The unrestricted
fraction cases time exact rational arithmetic on large numerators and denominators.
Both profiles parse their operands before timing and reject any inexact result.
Factorial, Fibonacci and partition indices remain ordinary integers because those
APIs accept counts; their exact results exceed native integer sizes.

### Cold and changing-input timings at 4096 bits

Measured on 15 November 2026 on the Intel N95, using seven samples per case.
The digamma, trigamma, tetragamma, polygamma, inverse erf/erfc, inverse gamma and
integer-order Hurwitz derivative rows use matched comparison runs: cold **133**
and changing-input **135**. The remaining rows use cold **138** and
changing-input **139**. All four runs use the same library archive as the
historical full-catalogue run **140**, with no CPU affinity restriction.
Cold samples fork from an unevaluated worker; changing samples have no warm-up
and increase eligible real parts by `(sample + 1)/128`. Parsing, setup, validation
and disposal are excluded. These are separate protocols from the warmed catalogue.

Complex operands receive `+0.125i` according to the stored mask. Both labelled
Lerch workloads call the public `num_lerch_phi` function, which selects its
algorithm from the parameters. The `lerch_phi` (integer order) workload keeps
order -15 real and changes only `z` and `a`; `lerch_phi` (negative order) permits
the order itself to change. Consequently, only the integer-order workload
consistently exercises the finite rational kernel.
The real `lerch_phi` cold case has integer order 2; changing its order selects the
non-integral block algorithm, so those two columns exercise different paths.
The `zeta_pair` workload requests both the zeta value and its order derivative.

The `zatahp` (integer order) workload keeps order -4 real and varies only the
offset. † marks a retained timing outlier, excluded from baseline statistics.

**Historical real inputs (original MPFR label)**

| Operation | Base operands | Cold | Changing inputs |
|---|---|---:|---:|
| `appell_F1` | `0.5, 0.7, 0.8, 2.5, 0.2, 0.3` | 33.188 ms | 36.075 ms |
| `digamma` | `2.345` | 67.141 ms | 21.426 ms |
| `erfcinv` | `0.5` | 8.601 ms | 6.131 ms |
| `erfinv` | `0.5` | 7.662 ms | 6.408 ms |
| `gamma` | `2.345` | 65.841 ms | 6.400 ms |
| `gammainv` | `9.5` | 72.075 ms | 24.476 ms |
| `lerch_phi` | `0.3, 2, 1.4` | 30.115 ms † | 108.044 ms |
| `lerch_phi` (integer order) | `0.3125, -15, 0.375` | 215.7 µs | 55.2 µs |
| `lerch_phi` (negative order) | `0.3125, -15, 0.375` | 325.7 µs † | 127.969 ms † |
| `lgamma` | `2.345` | 91.333 ms † | 7.960 ms † |
| `polygamma` | `3, 2.345` | 106.498 ms | 10.838 ms |
| `tetragamma` | `2.345` | 110.677 ms | 11.885 ms |
| `trigamma` | `2.345` | 106.536 ms | 7.737 ms |
| `zatahp` | `2.3, 1.4` | 298.127 ms † | 136.227 ms |
| `zatahp` (integer order) | `-4, 0.75` | 159.316 ms | 48.205 ms |
| `zeta_pair` | `2.345` | 261.514 ms † | 49.544 ms |
| `zetah` | `2.3, 1.4` | 199.035 ms | 79.820 ms |
| `zetap` | `2.345` | 217.933 ms | 46.511 ms † |

**Historical complex inputs (original MPC label)**

| Operation | Base operands | Cold | Changing inputs |
|---|---|---:|---:|
| `appell_F1` | `0.5, 0.7, 0.8, 2.5, 0.2, 0.3` | 165.150 ms | 166.946 ms |
| `digamma` | `2.345` | 123.098 ms | 21.479 ms |
| `erfcinv` | `0.5` | 26.673 ms | 26.476 ms |
| `erfinv` | `0.5` | 26.740 ms | 28.387 ms |
| `gamma` | `2.345` | 111.167 ms † | 11.445 ms |
| `gammainv` | `9.5` | 122.604 ms | 35.889 ms |
| `lerch_phi` | `0.3, 2, 1.4` | 333.877 ms | 331.119 ms |
| `lerch_phi` (integer order) | `0.3125, -15, 0.375` | 288.7 µs | 98.3 µs |
| `lerch_phi` (negative order) | `0.3125, -15, 0.375` | 354.181 ms | 351.249 ms |
| `lgamma` | `2.345` | 98.270 ms | 9.715 ms |
| `polygamma` | `3, 2.345` | 130.513 ms | 31.006 ms |
| `tetragamma` | `2.345` | 132.787 ms | 31.208 ms |
| `trigamma` | `2.345` | 125.635 ms | 27.181 ms |
| `zatahp` | `2.3, 1.4` | 445.181 ms | 355.436 ms |
| `zatahp` (integer order) | `-4, 0.75` | 295.369 ms | 185.889 ms |
| `zeta_pair` | `2.345` | 298.783 ms | 154.218 ms |
| `zetah` | `2.3, 1.4` | 362.444 ms | 254.142 ms |
| `zetap` | `2.345` | 326.049 ms | 142.053 ms |

### Updated cold and changing-input timings at 4096 bits

Measured on 17 November 2026 on the Intel N95, using seven samples per case and
the cold and changing-input protocols described above, with cold run **205**
and changing-input run **206**. Operands follow the
full catalogue below, including its stored masks for complex components.
These measurements use the accepted evaluation paths, including the real
Clausen series with exact preparation of useful coefficient prefixes,
Appell F₁'s checked late-state precision reduction, and polygamma's guarded
polynomial shifts and exact ordinary Bernoulli preparation.

| Operation | Real cold | Complex cold | Real changing | Complex changing |
|---|---:|---:|---:|---:|
| `clausen` (order 3) | 75.755 ms | 96.183 ms | 4.970 ms | 26.916 ms |
| `clausen2` | 80.418 ms † | 13.052 ms | 4.935 ms | 13.049 ms |
| `appell_F1` | 12.737 ms | 38.355 ms | 12.722 ms | 43.789 ms |
| `gammainc_P` | 52.017 ms | 100.929 ms | 11.233 ms | 26.492 ms |
| `struve_H` | 6.436 ms | 10.547 ms | 3.553 ms | 8.564 ms |
| `bessel_I` | 4.894 ms | 10.537 ms | 3.810 ms | 8.380 ms |
| `dilog` | 5.582 ms | 7.290 ms | 5.076 ms | 5.036 ms |
| `digamma` | 64.645 ms | 37.352 ms | 21.662 ms | 12.892 ms |
| `trigamma` | 27.331 ms | 40.004 ms | 6.030 ms | 16.399 ms |
| `tetragamma` | 27.596 ms | 42.702 ms | 6.629 ms | 21.525 ms |
| `polygamma` (order 3) | 29.697 ms | 45.311 ms | 7.792 ms | 26.993 ms |
| `gammainv` | 65.729 ms | 114.959 ms | 19.479 ms | 28.234 ms |

† retains the recorded slowdown flag against an intermediate dilogarithm-based
variant that reduced real cold cost at the expense of changing-input speed.
The accepted Clausen selection preserves the faster changing-input series;
this flagged cold timing remains excluded from baseline statistics.
No threshold or baseline was reset.

Incomplete gamma's first-call cost still includes complete-gamma normalisation;
binary splitting improves its lower-tail series, particularly for changing
inputs. The full catalogue below publishes separate warmed measurements at
every configured precision.

### Updated complex error-function timings at 4096 bits

Measured on 17 November 2026 on the Intel N95, with seven samples per case,
using cold run **234** and changing-input run **235**. These are complex
4096-bit calls; the shared Kummer binary split and real-operand product path
retain the existing convergence and cancellation checks. Inputs are
`0.7 + 0.125i` for `erf`, `erfc` and `normal_cdf`, and `0.5 + 0.125i` for
the inverses. The changing protocol varies their real part as described above.

| Operation | Complex cold | Complex changing |
|---|---:|---:|
| `erf` | 6.080 ms | 4.565 ms |
| `erfc` | 5.977 ms | 4.468 ms |
| `erfinv` | 19.471 ms | 16.870 ms |
| `erfcinv` | 21.173 ms | 15.958 ms |
| `normal_cdf` | 4.901 ms | 4.573 ms |

The complex rows above carry no slowdown flags. They measure local computation, with
argument preparation and disposal outside the timer, and introduce no
input-result cache. Existing mathematical identities and independent Maclaurin
references check accuracy separately from these timing measurements.

### Updated hypergeometric timings at 4096 bits

Measured on 17 November 2026 on the Intel N95, with seven samples per case,
using cold run **242** and changing-input run **243**. The catalogue workload
calls `num_hypergeometric_pFq` with `p = q = 1`: upper parameter `0.7`, lower
parameter `2.5` and argument `0.3`. Its complex profile adds `0.125i` to all
three inputs; the changing protocol varies their real parts as described above.

| Input type | Cold | Changing |
|---|---:|---:|
| Real | 2.817 ms | 3.149 ms |
| Complex | 6.214 ms | 5.901 ms |

These measurements exercise the additive `1F1` ratio recurrence and its checked
late-term precision. They use local scratch storage and no input-result cache.
All four observations passed without a slowdown flag. Independent full-width
series references also cover `0F0`, `0F1`, `1F0`, `2F1`, `2F2` and `3F2`,
including poles, cancellation and fallbacks outside the accelerated bounds.

### Updated cylindrical and Lommel timings at 4096 bits

Measured on 17 November 2026 on the Intel N95, with seven samples per case,
using cold run **250** and changing-input run **251**. Bessel and Struve
operands are order `2` and argument `0.7`; the complex profile adds `0.125i`
to the argument. Lommel operands are `0.5, 0.7, 1.2`, with `0.125i` added to
all three operands in the complex profile. Changing inputs follow the
protocol above.

| Operation | Real cold | Complex cold | Real changing | Complex changing |
|---|---:|---:|---:|---:|
| `bessel_I` | 2.068 ms | 5.796 ms | 1.929 ms | 4.772 ms |
| `bessel_J` | 1.085 ms | 5.328 ms | 1.767 ms † | 5.082 ms |
| `struve_H` | 3.038 ms | 5.234 ms | 1.802 ms | 4.762 ms |
| `struve_L` | 2.120 ms | 4.966 ms | 1.857 ms | 4.608 ms |
| `lommel_S` | 4.554 ms | 15.473 ms | 3.359 ms | 16.872 ms |

The accelerated paths share the checked two-factor product tree and use
integer-order factorial normalisation where applicable. Lommel argument
derivatives use a weighted tree. Real Bessel J and real Lommel retain their
existing evaluation paths; their rows are controls rather than claimed
algorithmic improvements. No input-result cache is introduced.

† The unchanged real Bessel J control retained a slowdown flag in run 251;
its cold measurement passed without a flag. An isolated changing-input repeat
in run **252** measured **0.908 ms**, also without a flag. The original observation
remains stored and excluded from baseline statistics. The other 19 observations carry no
slowdown flags. Independent full-width series references cover both precision
crossovers, complex orders, negative-axis branches, derivative weights and
fallbacks; accepted and rejected attempts also check output aliases.

### MARS-defined Lambert sum timings

Full benchmark run **278**, measured on 23 November 2026 on the Intel N95,
records seven warm samples per case. These are timings for the explicitly
[defined Lambert sum](expression.md#mars-defined-lambert-sum), not for Lambert W.
The infinite workload uses `(a,q,z,r,s,N) = (0.5,0.25,1.25,1,-1,inf)`;
the finite workload uses `(-1,0.7,1,1,-1,1000)`. Complex profiles add `0.125i`
to each of the first three arguments. The constant-base workload uses
`(-1,1,1,1,-1,1000)`, with complex profiles perturbing only `a` and `z`, so
that `q` remains exactly one. The unit-circle workload constructs
`q = exp(2i*x)` from real `x = 0.001`, then takes the real component of
`lambert_S(-1,q,1,1,-1,1000)`. Both of its backend columns evaluate that
complex-base calculation; their labels distinguish the phase representation.
All 60 supported Lambert cases passed without timing-outlier flags; all precision
profiles remain in the benchmark database.

| Workload | Real, 106 bits | Complex, 106 bits | Real, 4096 bits | Complex, 4096 bits |
|---|---:|---:|---:|---:|
| `lambert_S` (infinite) | 17.4 µs | 85.2 µs | 1.043 ms | 5.217 ms |
| `lambert_S` (constant base) | 339 ns | 4.4 µs | 19.5 µs | 30.8 µs |
| `lambert_S` (finite section) | 61.5 µs | 260.3 µs | 2.796 ms | 15.024 ms |
| `lambert_S` (unit-circle base) | 396.6 µs | 391.0 µs | 32.552 ms | 32.703 ms |

Matched cold runs **272** and **274** use seven samples per case, each forked
from an unevaluated worker. The updated 4096-bit real/complex medians in run
274 are **274.3/336.7 µs** for the constant-base workload and
**34.688/30.114 ms** for the unit-circle workload; these observations have no
slowdown flags. Cold timings include precision and temporary-storage setup.
No input-result cache is used, and borrowed operands retain their precision.

Changing-input repeats retain their recorded slowdown flags. An alternating
old/new-kernel diagnostic on identical real finite-section operands did not
reproduce the magnitude of the flagged fixed-precision slowdown; this unchanged
path is not claimed as an improvement. The real finite-section cold control
also retained a flag in run 274; its isolated repeat in run **277** measured
**3.097 ms** without a flag. Full run 278's five flags concern other functions;
isolated repeats in runs **279–282** passed without flags. Flagged observations
remain excluded from baseline statistics rather than becoming new baselines.

For finite `q = 1` and weights zero or one, exact polynomial moments reduce
the calculation to one polylogarithm, including positive orders. The accelerated
non-positive-order kernels reuse working storage. Small decaying tails at
weights zero or one and orders -4 through zero use bounded geometric moments.
Long complex-base sections at order -1 near the unit circle instead recur on
the reciprocal denominator, re-anchoring every 32 terms. They fall back to the
direct quotient near poles and preserve both complex components. Independent
Stirling-polynomial references, complex branches, high weights and orders,
mid-block near-pole inputs, repeated calls and computation cancellation cover
these paths at the requested precision.

### Native Number performance audit, 27 December 2026

The latest paired observations for **647 native cases** are within the **1.01×** limit; the highest ratio is **1.0072×**. The comparison combines the 101-sample sweep in run **397**, focused 101-sample confirmations in runs **398, 400–401 and 406–408**, and seven-sample zeta confirmation in run **405**. **19 pairs retain timing-outlier flags**. Their observations remain visible and are excluded from accepted baseline statistics; flags and thresholds have been preserved. These measurements qualify the recorded cases on this machine and include several successive confirmation cohorts.

Run 397 recorded four timing misses. The first changes cleared those cases but exposed neighbouring root cases, so every root precision was checked again. Short `exp`/`expm1` now use the existing factorial coefficients with a conservative endpoint enclosure; unresolved midpoints retain the full series. Short inverse-angle work admits exact 128-bit affine forms across their full supported width. Integral floating Bessel orders enter the same bounded path as primitive integer orders. Cartesian sums share one exact accumulation call, while extended GCD borrows complete integer spans and reuses scalar multiplication and fused coefficient arithmetic.

For full-word real roots through 1024 bits, an integer remainder enclosure removes an unnecessary guard limb. Wider complex roots propagate their existing error bound through the final quotient, allowing the smaller coordinate to round directly to the requested precision. Ambiguous cases retain the ordinary guarded path. Native and portable root oracles each passed **600,993 assertions**. Both Number backends passed **12,200 cases and seven README examples**, including all four host rounding modes, exact root midpoints, adjacent values, quadrants and extreme exponent spans. A further **276 independent Hurwitz and inverse regression checks** passed.

The two formerly timed-out 4096-bit inverse cases also passed their unchanged **15-second worker limit** in run **404**, with seven samples and the original warm-up and calibration protocol. Inverse Hurwitz shares the paired forward value and slope, and identical captured inputs share transient integer-base powers across the two guarded expansions. Their sums, endpoint terms, analytic tails and roundings remain separate. Its median fell to **874.59 ms** per call; inverse zeta-derivative took **1290.97 ms**. Earlier timeout outcomes, including the additional Hurwitz timeout in run 403, remain recorded.

Standalone `qfloat`/`qcomplex` accuracy mismatches and functions without independent reference measurements are outside the 647-case qualification. The full catalogue's historical outcomes remain visible below. Wall-clock samples varied under background indexing; alternating CPU-clock diagnostics provide additional evidence alongside the recorded catalogue protocol. Aggregate test-suite timing warnings and portable-backend warnings also remain recorded; the numerical timing qualification uses the matched native benchmark pairs. Investigation of the largest aggregate warning compared the same 53 Lambert cases with a saved earlier build: both passed, taking 7.79 s previously and 4.81 s currently. That separate check supports the regression review and does not replace the paired benchmark measurements.

<!-- MARS-OPTIMISED-NUMBER:BEGIN -->
#### Confirmation of the observed timing misses

Ratios are **MARS time / reference time**. Every row retains both timings from the same run. The complete comparison tables below now update automatically from the latest completed same-environment pairs and include run, sample and build provenance.

| Operation | Native profile | Precision | Earlier run | Earlier ratio | Latest run | Latest ratio |
|---|---|---:|---:|---:|---:|---:|
| acos | number-double | 53 bits | 396 | 1.0186× | 397 | 0.3622× |
| bessel_Y | number-double | 53 bits | 396 | 1.0844× | 397 | 0.9339× |
| expm1 | number-double | 53 bits | 397 | 1.1502× | 398 | 0.1766× |
| gcdext | exact-integer | Exact | 397 | 1.0738× | 398 | 0.8698× |
| sub | mpc | 256 bits | 396 | 1.0289× | 397 | 0.9456× |
| inv | mpfr | 768 bits | 397 | 1.0268× | 400 | 0.9238× |
| sqrt | mpfr | 768 bits | 398 | 1.0524× | 401 | 0.9720× |
| sqrt | mpfr | 1024 bits | 398 | 1.0855× | 401 | 0.8351× |
| sqrt | mpfr | 4096 bits | 397 | 1.1254× | 401 | 0.9622× |
| sqrt | mpc | 2048 bits | 399 | 1.0141× | 401 | 0.8990× |
| pow_int | number-double | 53 bits | 389 | 7.2022× | 406 | 0.3863× |
| pow_integer | number-double | 53 bits | 389 | 8.2452× | 407 | 0.4701× |
| next_prime | exact-integer | Exact | 389 | 13.6139× | 408 | 0.8758× |

<!-- MARS-OPTIMISED-NUMBER:END -->

<details>
<summary>Earlier focused measurements and implementation notes</summary>

The following observations use the same Intel N95 and matched captured operands
as the tables below. Ratios are **MARS time / reference time**. Before observations
use seven samples; these focused confirmations use **21 samples** and have no
timing-outlier flags. Every timed batch constructs fresh results, keeps up to 512
results live, and releases them after the timer. Parsing and reference validation
are excluded for both implementations.

| Case | Reference | Before | Focused confirmation |
|---|---|---:|---:|
| Exact factorial, index 5000 | GMP | 1.402× | 0.922× |
| Natural logarithm, 53 bits | MPFR | 1.242× | 0.397× |
| Bessel J, order 2, 1024 bits | MPFR | 1.126× | 0.884× |
| Bessel J, order 2, 2048 bits | MPFR | 1.323× | 0.877× |
| Bessel J, order 2, 4096 bits | MPFR | 1.409× | 0.876× |
| Complex subtraction, 256 bits | MPC | 1.376× | 0.987× |
| Complex subtraction, 512 bits | MPC | 1.255× | 0.894× |
| Complex subtraction, 768 bits | MPC | 1.011× | 0.681× |

Further focused measurements cover the following changes, using 21 samples unless
stated otherwise. These are recorded
focused results; they do not establish that the complete catalogue meets the limit.
The run numbers refer to the isolated comparison database retained with the local
verification evidence.

| Case | Reference | Focused ratio | Run |
|---|---|---:|---:|
| Floating square, 256 bits | MPFR | 0.922× | 56 |
| Floating square, 1024 bits | MPFR | 0.766× | 56 |
| Inverse hyperbolic sine, 53 bits | MPFR | 0.528× | 59 |
| Error function, 53 bits | MPFR | 0.053× | 64 |
| Complementary error function, 53 bits | MPFR | 0.043× | 64 |
| Natural logarithm, 2048 bits | MPFR | 0.980× | 65 |
| Modular power, 521-bit modulus | GMP | 0.607× | 66 |
| Exact fraction square | GMP | 0.688× | 69 |
| Cartesian addmul, 256 bits | MPC | 0.798× | 71 |
| Cartesian submul, 256 bits | MPC | 0.788× | 71 |
| Natural logarithm, 2048 bits | MPFR | 0.901× | 72 |
| Inverse hyperbolic cosine, 2048 bits | MPFR | 0.971× | 72 |
| Real multiplication, 2048 bits | MPFR | 0.596× | 73 |
| Real multiplication, 4096 bits | MPFR | 0.450× | 73 |
| Exact modulus | GMP | 0.877× | 73 |
| Real zeta, 4096 bits; seven samples | MPFR | 0.0173× | 74 |
| Exact integer multiplication; 31 samples | GMP | 0.810× | 75 |
| Exact integer square; 31 samples | GMP | 0.791× | 75 |
| Cartesian square root, 512 bits; 31 samples | MPC | 0.966× | 76 |
| Cartesian square root, 4096 bits; 31 samples | MPC | 0.982× | 76 |
| Natural exponential minus one, 256 bits; 31 samples | MPFR | 0.668× | 78 |
| Real native-index integer power, 1024 bits; 31 samples | MPFR | 0.785× | 81 |
| Real square root, 1024 bits; 31 samples | MPFR | 0.943× | 83 |
| Real native-index integer power, 1024 bits; 31 samples | MPFR | 0.888× | 83 |
| Real Number-index integer power, 1024 bits; 31 samples | MPFR | 0.860× | 83 |
| Bessel Y, order 2, 256 bits; 31 samples | MPFR | 0.880× | 85 |
| Bessel Y, order 2, 512 bits; 31 samples | MPFR | 0.980× | 85 |
| Exact truncating division; 31 samples | GMP | 0.977× | 93 |
| Exact rounded division; 31 samples | GMP | 1.006× | 93 |
| Real multiplication, 256 bits; 31 samples | MPFR | 0.965× | 94 |
| Base-two exponential, 4096 bits; 31 samples | MPFR | 0.483× | 95 |
| Next-prime search; 31 samples | GMP | 1.364× | 98 |
| Inverse hyperbolic sine, 4096 bits; 31 samples | MPFR | 0.964× | 100 |
| Inverse hyperbolic cosine, 4096 bits; 31 samples | MPFR | 0.966× | 100 |
| Inverse hyperbolic tangent, 4096 bits; 31 samples | MPFR | 0.893× | 100 |
| Real sine, 2048 bits; 31 samples | MPFR | 0.869× | 103 |
| Real cosine, 2048 bits; 31 samples | MPFR | 0.874× | 103 |
| Cartesian reciprocal, 2048 bits; 31 samples | MPC | 0.706× | 105 |
| Cartesian reciprocal, 4096 bits; 31 samples | MPC | 0.811× | 105 |
| Cartesian square root, 512 bits; 31 samples | MPC | 0.905× | 105 |
| Cartesian square root, 4096 bits; 31 samples | MPC | 0.986× | 105 |
| Next-prime search; 31 samples | GMP | 1.205× | 106 |
| Bessel Y, order 2, 256 bits; 31 samples | MPFR | 0.887× | 107 |
| Bessel Y, order 2, 2048 bits; 31 samples | MPFR | 0.583× | 107 |
| Bessel Y, order 2, 4096 bits; 31 samples | MPFR | 0.464× | 107 |
| Base-two logarithm, 2048 bits; 31 samples | MPFR | 0.963× | 109 |
| Next-prime search, approved BPSW policy; 31 samples | GMP | 0.878× | 112 |
| Real cube root, 256 bits; 31 samples | MPFR | 0.863× | 113 |
| Real native-index integer power, 768 bits; 31 samples | MPFR | 0.798× | 113 |
| Natural logarithm of one plus the argument, 768 bits; 31 samples | MPFR | 0.772× | 114 |
| Inverse hyperbolic cosine, 512 bits; 31 samples | MPFR | 0.651× | 114 |
| Exact division by a short integer; 63 samples | GMP | 0.869× | 115 |
| Real reciprocal, 256 bits; 63 samples | MPFR | 0.915× | 115 |
| Hyperbolic cotangent, 256 bits; 31 samples | MPFR | 0.763× | 118 |
| Exact factorial, index 5000; 31 samples | GMP | 0.824× | 118 |
| Common logarithm, 2048 bits; 31 samples | MPFR | 0.753× | 118 |
| Cartesian square root, 2048 bits; 63 samples | MPC | 0.913× | 119 |
| Natural logarithm, 2048 bits; 31 samples | MPFR | 0.854× | 121 |
| Inverse hyperbolic sine, 2048 bits; 31 samples | MPFR | 0.887× | 121 |
| Inverse hyperbolic tangent, 2048 bits; 31 samples | MPFR | 0.877× | 121 |
| Cartesian square root, 4096 bits; 63 samples | MPC | 0.921× | 124 |
| Exact left shift, 257 places; 101 samples | GMP | 0.877× | 126 |
| Natural logarithm, 512 bits; 63 samples | MPFR | 0.460× | 135 |
| Natural logarithm, 1024 bits; 63 samples | MPFR | 0.606× | 135 |
| Natural logarithm, 2048 bits; 63 samples | MPFR | 0.620× | 135 |
| Extended GCD; 63 samples | GMP | 0.890× | 135 |
| Real reciprocal, 4096 bits; 101 samples | MPFR | 0.972× | 138 |
| Cartesian square root, 512 bits; 101 samples | MPC | 1.001× | 139 |
| Real zeta, 4096 bits; seven samples | MPFR | 0.0202× | 149 |

The earlier losses remain available for comparison. Before the approved primality-policy change, run **106** recorded
next-prime search at **1.205× GMP** and run **109** at **1.306× GMP**, retaining all 32 witnesses. The eight-word
modular cancellation schedule prepares the following row's coefficient while
the current carry chains finish. A width sweep on Alder Lake-N also favoured
single-carry normalised division; loader selection keeps that choice outside
arithmetic loops. The later confirmations above retain those older observations and their warnings.

Dense circular and hyperbolic inputs use directly indexed eight-bit dyadic
anchors for their initial windows. Every remaining source bit is evaluated;
the immutable anchors retain older precision generations. The exact Euclidean
norm path admits 32-word significands separated by up to 2048 binary places,
with enough scratch for complete squares, alignment and their sum. Wide inexact
Cartesian quotients share one denominator inverse. Exact denominator paths
retain direct division, and every approximate component must still pass the
same rounding enclosure.

Once the integer-order Y/K recurrences enter their contracting region, later
terms retain the significant bits needed on the original absolute work grid.
The final sums, analytic tail and endpoint certificate keep their existing
budgets. The shared bounded-division dispatch keeps tighter reconstruction for
dense numerators and root work, reserving shortened remainder products for
power-of-two numerators. Its complete upper-quotient bound still determines
acceptance. No rounding requirement has been reduced.

The Bessel and logarithm paths retain explicit error enclosures and accept a result
only when both endpoints round identically. Unsupported spans and ambiguous rounding
retain the general implementation. Factorials remain exact integers. Accumulation
continues to round the product before the sum; it has not become fused multiply-add.
Independent stored oracle cases cover precision boundaries, signed zeros, source
immutability and all four host rounding modes. The selected native suite
passed **11,064 ordinary checks and seven README examples**. The fresh portable C
confirmation passed the same **11,064 checks and seven examples**. Both include
independent inverse-hyperbolic and gamma-family answers, host rounding modes and
unchanged-source checks. Stateful
division verification additionally passed **100,553,298 assertions**, including fresh result destinations as
well as existing aliases, and buffered
modular powers passed **929,756 assertions**, including every final-word binary
boundary and non-canonical intermediate residues. Aligned numerical ownership
checks passed **7,393,588 assertions**. Wide floating quotient verification passed
**308,492 assertions** through 32,769 bits on both native and portable builds;
rounded integer roots passed **251,859 assertions**. The extended integer fixture
passed **1,351,350 assertions**, including exhaustive 16-bit and generated wider checked
integer conversions. Returned integer products passed **803,091 assertions**
across bounded native admission edges, signs, independent copies and source destruction. Native exact
quotient results also have a scope-free thread-lifetime regression: successful and
rejected results retain matching allocation and release policies.

The expanded bounded-norm verification passed **206,578 assertions** across
significand and exponent-gap limits, including mixed component lengths. Paired dyadic anchors passed **159,749 assertions**,
including precision growth, older borrowed generations and all four host rounding modes.
The nested logarithm grids additionally passed **139,045 assertions**, including all dyadic anchors,
shared coarser entries and older generations after cache growth. Independent stored logarithm
answers extend through **16,384 bits**. A short-divisor division entry forwards borrowed handles
directly to canonical quotient/reduction work, preserving signed and non-integral results.
Short tangent and cotangent families share directly certified factors, including the existing
binary range reduction for moderate arguments. The prime-swing factorial recurrence retains
exact integers and has independent fixtures through index **32,769**. Medium logarithms use
finer immutable dyadic grids with denominators 256 and 1024; wider work retains AGM. Coincident
points share their existing precision generations. Base-two and base-ten logarithms share
guarded reciprocal-constant scaling with the same final endpoint requirements.
Short tangents compute both independently enclosed polynomial factors directly, avoiding
complementary-root reconstruction. Additional stored answers cover the compact-grid
crossover from 46 to 65 bits, in all four host rounding modes. Ordinary bounded products
and word-backed squares avoid inline-conversion setup; their exact product and final
rounding policies are unchanged. Alternating CPU-clock measurements at 256 bits recorded
multiplication at **0.90× MPFR**, against **0.99×** for the saved implementation in that
same comparison. These focused observations do not replace the broad sweep above.
Alternating measurements of the finer medium grid recorded 1024-bit `log1p` at
**0.75× MPFR**, using **0.84×** the saved implementation's time in the same comparison.
Exact rational products and quotients cancel equal cross magnitudes before constructing
temporary GCD and quotient owners. Independent GMP fixtures cover one or both cross factors,
all sign combinations and 16- to 2048-bit magnitudes; the remaining factors still undergo
ordinary exact reduction.
The finer grid exposed a slow generic path when logarithm residuals fell just below
the earlier fixed-grid admission. The bounded odd-power work now also handles residuals
down to the extended dyadic boundary, retaining its original guard and error budgets.
Extended-GCD reconstruction uses checked exact division for its second coefficient and
bounded automatic scratch for moderate widths. Independent wide reduction checks passed
**311,080 assertions**, including aliases, signs, allocation failures and source preservation.
Focused run **135**, using 63 samples, matched **88 native comparisons** across logarithms,
exponentials, hyperbolic sine, extended GCD and subtraction. All met the **1.01×** limit and
none carried timing-outlier flags. The subsequent broad sweep and latest-per-case confirmations
are distinguished above.
Large positive logarithmic arguments now use the same bounded reconstruction as ordinary
arguments: the source exponent scales both the logarithm and its error, preserving the relative
enclosure. Cancellation near logarithmic zero still retains the general refinement path.
Independent stored cases cover arguments as large as `1e10000` through 16,384-bit precision.
Released Cartesian owners just over one KiB now share directly indexed 128-byte allocation classes
through two KiB, within the unchanged **512-KiB per-thread idle-storage bound**. Stateful numerical
checks cover independent results and thread exit through **8192-bit precision**. Three- and four-word
shift prefixes use bounded stores; larger spans retain their ordinary clearing path. Independent word-shift,
alias and protected-boundary verification passed **89,108,896 assertions**.

Close timings remain sensitive to machine load; historical flags and unsuccessful observations are retained.
From run **111**, the approved policy replaces the 32 fixed Miller–Rabin witnesses with
Baillie–PSW and one additional reproducibly selected Miller–Rabin witness.
Historical measurements retain their original policy. Timing thresholds,
rounding requirements and recorded warning flags remain unchanged.

### Earlier optimised native arithmetic, 26 December 2026

These focused measurements supersede the matching arithmetic timings in full-catalogue
run **389** below. They cover rational squares, real and complex integer powers,
complex copies and direct Cartesian sums; the other full-catalogue rows retain
their original observations.
This earlier pass did **not** meet the complete 1.01× target. Its losses are retained here;
the later qualification is recorded in the preceding section.

Ratios are **MARS elapsed time / GMP, MPFR or MPC elapsed time**. A ratio below one
favours MARS; **bold ratios exceed the 1.01× limit**. Both time columns are median
time per call, including fresh result creation. Parsing, validation, final disposal
and database writes are outside the timer. Each MARS/reference pair uses the same
captured operands, output precision and sample count, and runs sequentially.

Measured on the **Intel N95**, Linux **7.0.0-27-generic x86_64**, with GCC **15.2.0**,
using CPU **3**. The warm protocol uses a **100 ms** warm-up, a **5 ms** target batch,
and **7 samples** per case. The later arithmetic sweep, exact-fraction confirmations,
2048-bit real multiplication and complex division use **21 samples**; sample counts
are shown individually. References are GMP **6.3.0**, MPFR **4.2.2** and MPC **1.3.1**.
These are focused observations from the local optimisation investigation. The first
pass ran between **02:30 and 02:36 UTC**; 116 matching rows were subsequently
remeasured between **08:07:55 and 08:09:29 UTC**. The integer-square confirmation
finished at **08:13:15 UTC**, and all 48 complex rows were confirmed again between
**08:20:42 and 08:21:19 UTC** after the final precision-metadata change. They are
not another complete catalogue run. All native/reference pairs in these sweeps matched exactly and
carry no timing-outlier flags. Its four pre-existing fixed `qfloat`/`qcomplex`
mismatches remain separate from these native Number tables.

The before ratios use the same operands from the saved pre-optimisation executables,
measured sequentially on CPU 3 with seven samples per case. They are independent
matched controls, rather than ratios inferred from run 389. The latest ratios and
sample counts below use the final focused cohorts and their confirmation runs.
The 146 rows cover only the native `number_t` API. Separate fixed `qfloat` and
`qcomplex` results, including their existing accuracy mismatches in these cohorts,
are excluded from these tables.

| Selected case | Reference | Before | Optimised |
|---|---|---:|---:|
| Exact fraction square | GMP | 14.346× | 0.919× |
| Real integer-valued exponent, 512 bits | MPFR | 8.431× | 0.743× |
| Real C-integer exponent, 4096 bits | MPFR | 1.641× | 0.584× |
| Complex integer-valued exponent, 512 bits | MPC | 5.421× | 0.486× |
| Complex subtraction, 4096 bits | MPC | 1.087× | 0.216× |
| Complex conjugation, 512 bits | MPC | 2.971× | **1.242×** |

Workloads use the same inputs as the corresponding full-catalogue rows below.
For the power cases, the base is `1.23456789`: `pow_int` uses C integer exponent
`3`, `pow (integer exponent)` passes an integer-valued `number_t` exponent `3`,
and general `pow` uses exponent `3.5`. Complex bases have an additional `0.125i`;
the general complex `pow` exponent also has `0.125i`, while the two integer-power
exponents remain real. The other floating arithmetic cases use `0.7`, with
`0.125i` added to each permitted complex operand. Exact operands are unchanged
from the unrestricted integer and fraction tables below.

All eight confirmed exact-fraction operations fall below 1.01× GMP, and the measured
real integer-power cases fall below 1.01× MPFR. All twelve complex integer-power
cases now take **0.486×–0.736× MPC**. At 4096 bits, complex addition takes
**0.580× MPC** and subtraction takes **0.216× MPC**. Their 256–1024-bit cases
still take **1.116×–1.770× MPC**, and 2048-bit addition takes **1.274× MPC**.
Several other arithmetic and sign-copy cases exceed the limit.
Each row below is a strict reference match. The remaining losses are retained
explicitly rather than omitted from the report.

Earlier outlier observations remain recorded with their flags and stay excluded
from baseline statistics. The previously flagged 2048-bit real multiplication
repeated at **0.922× MPFR** without a new warning; the two flagged MPC division
reference cases also repeated without warnings. The confirmed rows below carry
no outlier flags. A temporary workspace trial increased short-sum timings and was
replaced by direct coordinate capture; its observations remain preserved. An early
complex-power timing flag also repeated without a flag in the final sweep. No
warning threshold or stored baseline was reset. An unflagged integer-square spike
repeated at **1.238× GMP**, with its unchanged integer kernel verified against the
saved build. The generated full-catalogue
tables retain their original flags.

#### Native real arithmetic at 53 bits, compared with MPFR

| Operation | Precision | Before ratio | MARS | Reference | Optimised ratio | Samples |
|---|---:|---:|---:|---:|---:|---:|
| add | 53 bits | 1.887× | 65.5 ns | 43.8 ns | **1.495×** | 21 |
| conj | 53 bits | 0.155× | 7.3 ns | 43.7 ns | 0.167× | 21 |
| div | 53 bits | 1.362× | 65.5 ns | 51.1 ns | **1.283×** | 7 |
| mul | 53 bits | 1.161× | 67.6 ns | 67.3 ns | 1.004× | 21 |
| neg | 53 bits | 0.407× | 19.0 ns | 43.6 ns | 0.436× | 21 |
| pow | 53 bits | 1.266× | 3.5 µs | 2.8 µs | **1.245×** | 7 |
| pow_int | 53 bits | 5.457× | 178.2 ns | 391.6 ns | 0.455× | 21 |
| pow (integer exponent) | 53 bits | 8.316× | 184.3 ns | 391.6 ns | 0.471× | 21 |
| sqr | 53 bits | 1.313× | 78.2 ns | 62.8 ns | **1.246×** | 21 |
| sub | 53 bits | 1.518× | 67.5 ns | 48.6 ns | **1.389×** | 21 |

#### Native multiprecision real arithmetic, compared with MPFR

| Operation | Precision | Before ratio | MARS | Reference | Optimised ratio | Samples |
|---|---:|---:|---:|---:|---:|---:|
| add | 256 bits | 1.630× | 103.8 ns | 75.0 ns | **1.384×** | 21 |
| add | 512 bits | 1.225× | 108.1 ns | 77.6 ns | **1.394×** | 21 |
| add | 768 bits | 1.378× | 121.9 ns | 95.3 ns | **1.279×** | 21 |
| add | 1024 bits | 1.225× | 119.1 ns | 101.8 ns | **1.169×** | 21 |
| add | 2048 bits | 1.396× | 153.0 ns | 137.0 ns | **1.117×** | 21 |
| add | 4096 bits | 1.154× | 278.5 ns | 310.3 ns | 0.898× | 21 |
| conj | 256 bits | 1.280× | 62.5 ns | 45.4 ns | **1.377×** | 21 |
| conj | 512 bits | 1.259× | 72.5 ns | 47.5 ns | **1.526×** | 21 |
| conj | 768 bits | 1.400× | 74.5 ns | 47.4 ns | **1.573×** | 21 |
| conj | 1024 bits | 1.540× | 68.8 ns | 50.0 ns | **1.376×** | 21 |
| conj | 2048 bits | 1.479× | 96.9 ns | 63.2 ns | **1.533×** | 21 |
| conj | 4096 bits | 1.087× | 199.5 ns | 186.4 ns | **1.070×** | 21 |
| div | 256 bits | 0.195× | 57.3 ns | 303.6 ns | 0.189× | 7 |
| div | 512 bits | 0.113× | 55.3 ns | 530.4 ns | 0.104× | 7 |
| div | 768 bits | 0.070× | 54.5 ns | 754.9 ns | 0.072× | 7 |
| div | 1024 bits | 0.048× | 55.4 ns | 1.1 µs | 0.049× | 7 |
| div | 2048 bits | 0.018× | 59.7 ns | 3.4 µs | 0.018× | 7 |
| div | 4096 bits | 0.006× | 62.6 ns | 10.7 µs | 0.006× | 7 |
| mul | 256 bits | 1.108× | 107.5 ns | 105.0 ns | **1.024×** | 21 |
| mul | 512 bits | 0.986× | 177.8 ns | 197.2 ns | 0.902× | 21 |
| mul | 768 bits | 0.770× | 275.4 ns | 307.5 ns | 0.896× | 21 |
| mul | 1024 bits | 1.000× | 410.4 ns | 428.6 ns | 0.957× | 21 |
| mul | 2048 bits | 0.932× | 1.3 µs | 1.1 µs | **1.190×** | 21 |
| mul | 4096 bits | 0.712× | 3.3 µs | 3.9 µs | 0.841× | 21 |
| neg | 256 bits | 1.758× | 76.1 ns | 43.2 ns | **1.761×** | 21 |
| neg | 512 bits | 1.839× | 78.4 ns | 49.8 ns | **1.574×** | 21 |
| neg | 768 bits | 1.498× | 98.5 ns | 50.2 ns | **1.962×** | 21 |
| neg | 1024 bits | 1.504× | 81.9 ns | 49.6 ns | **1.650×** | 21 |
| neg | 2048 bits | 1.817× | 118.8 ns | 66.5 ns | **1.785×** | 21 |
| neg | 4096 bits | 1.266× | 278.3 ns | 190.4 ns | **1.462×** | 21 |
| pow | 256 bits | 0.593× | 5.6 µs | 8.3 µs | 0.674× | 7 |
| pow | 512 bits | 0.401× | 6.1 µs | 14.8 µs | 0.410× | 7 |
| pow | 768 bits | 0.267× | 7.0 µs | 23.2 µs | 0.303× | 7 |
| pow | 1024 bits | 0.243× | 8.3 µs | 34.1 µs | 0.244× | 7 |
| pow | 2048 bits | 0.139× | 15.0 µs | 99.6 µs | 0.151× | 7 |
| pow | 4096 bits | 0.090× | 26.9 µs | 286.4 µs | 0.094× | 7 |
| pow_int | 256 bits | 5.247× | 250.5 ns | 391.5 ns | 0.640× | 21 |
| pow_int | 512 bits | 4.017× | 474.8 ns | 606.5 ns | 0.783× | 21 |
| pow_int | 768 bits | 4.014× | 1.3 µs | 1.6 µs | 0.804× | 21 |
| pow_int | 1024 bits | 3.192× | 1.1 µs | 1.2 µs | 0.958× | 21 |
| pow_int | 2048 bits | 1.929× | 2.3 µs | 3.6 µs | 0.652× | 21 |
| pow_int | 4096 bits | 1.641× | 5.8 µs | 9.9 µs | 0.584× | 21 |
| pow (integer exponent) | 256 bits | 10.886× | 257.7 ns | 364.3 ns | 0.707× | 21 |
| pow (integer exponent) | 512 bits | 8.431× | 469.2 ns | 631.8 ns | 0.743× | 21 |
| pow (integer exponent) | 768 bits | 6.414× | 771.0 ns | 763.7 ns | 1.010× | 21 |
| pow (integer exponent) | 1024 bits | 5.332× | 1.1 µs | 1.2 µs | 0.908× | 21 |
| pow (integer exponent) | 2048 bits | 2.840× | 2.3 µs | 3.4 µs | 0.682× | 21 |
| pow (integer exponent) | 4096 bits | 1.740× | 5.8 µs | 10.1 µs | 0.577× | 21 |
| sqr | 256 bits | 1.220× | 118.7 ns | 94.8 ns | **1.251×** | 21 |
| sqr | 512 bits | 0.996× | 149.4 ns | 146.2 ns | **1.022×** | 21 |
| sqr | 768 bits | 0.872× | 214.0 ns | 275.7 ns | 0.776× | 21 |
| sqr | 1024 bits | 1.129× | 338.2 ns | 383.0 ns | 0.883× | 21 |
| sqr | 2048 bits | 0.997× | 857.5 ns | 739.4 ns | **1.160×** | 21 |
| sqr | 4096 bits | 0.801× | 2.0 µs | 2.5 µs | 0.810× | 21 |
| sub | 256 bits | 1.611× | 85.9 ns | 51.2 ns | **1.678×** | 21 |
| sub | 512 bits | 1.620× | 85.9 ns | 54.2 ns | **1.587×** | 21 |
| sub | 768 bits | 1.749× | 97.2 ns | 71.1 ns | **1.366×** | 21 |
| sub | 1024 bits | 1.585× | 99.5 ns | 77.3 ns | **1.287×** | 21 |
| sub | 2048 bits | 1.013× | 86.1 ns | 101.2 ns | 0.850× | 21 |
| sub | 4096 bits | 0.543× | 91.8 ns | 258.2 ns | 0.356× | 21 |

#### Native complex arithmetic, compared with MPC

| Operation | Precision | Before ratio | MARS | Reference | Optimised ratio | Samples |
|---|---:|---:|---:|---:|---:|---:|
| add | 256 bits | 2.954× | 284.2 ns | 168.5 ns | **1.686×** | 21 |
| add | 512 bits | 2.711× | 220.9 ns | 167.4 ns | **1.319×** | 21 |
| add | 768 bits | 2.899× | 219.2 ns | 174.3 ns | **1.257×** | 21 |
| add | 1024 bits | 3.207× | 233.4 ns | 204.1 ns | **1.144×** | 21 |
| add | 2048 bits | 1.619× | 582.6 ns | 457.3 ns | **1.274×** | 21 |
| add | 4096 bits | 1.148× | 493.1 ns | 849.8 ns | 0.580× | 21 |
| conj | 256 bits | 2.416× | 121.5 ns | 98.1 ns | **1.238×** | 21 |
| conj | 512 bits | 2.971× | 130.4 ns | 105.0 ns | **1.242×** | 21 |
| conj | 768 bits | 2.537× | 117.6 ns | 91.3 ns | **1.288×** | 21 |
| conj | 1024 bits | 2.049× | 158.5 ns | 140.8 ns | **1.126×** | 21 |
| conj | 2048 bits | 1.276× | 241.6 ns | 269.7 ns | 0.896× | 21 |
| conj | 4096 bits | 0.964× | 299.9 ns | 646.9 ns | 0.464× | 21 |
| div | 256 bits | 0.207× | 1.2 µs | 5.8 µs | 0.208× | 21 |
| div | 512 bits | 0.151× | 1.3 µs | 10.4 µs | 0.126× | 21 |
| div | 768 bits | 0.114× | 1.7 µs | 16.2 µs | 0.105× | 21 |
| div | 1024 bits | 0.095× | 2.0 µs | 19.0 µs | 0.106× | 21 |
| div | 2048 bits | 0.067× | 2.6 µs | 40.3 µs | 0.065× | 21 |
| div | 4096 bits | 0.041× | 4.7 µs | 105.3 µs | 0.045× | 21 |
| mul | 256 bits | 2.724× | 1.1 µs | 560.2 ns | **1.945×** | 21 |
| mul | 512 bits | 1.565× | 1.2 µs | 868.9 ns | **1.390×** | 21 |
| mul | 768 bits | 1.027× | 1.2 µs | 1.3 µs | 0.953× | 21 |
| mul | 1024 bits | 0.735× | 1.5 µs | 2.4 µs | 0.636× | 21 |
| mul | 2048 bits | 0.780× | 2.9 µs | 4.2 µs | 0.682× | 21 |
| mul | 4096 bits | 0.598× | 5.0 µs | 10.1 µs | 0.500× | 21 |
| neg | 256 bits | 2.473× | 127.0 ns | 79.0 ns | **1.607×** | 21 |
| neg | 512 bits | 2.488× | 136.9 ns | 97.7 ns | **1.402×** | 21 |
| neg | 768 bits | 2.689× | 125.8 ns | 95.0 ns | **1.324×** | 21 |
| neg | 1024 bits | 2.321× | 151.7 ns | 138.3 ns | **1.097×** | 21 |
| neg | 2048 bits | 1.398× | 226.7 ns | 274.8 ns | 0.825× | 21 |
| neg | 4096 bits | 0.921× | 435.7 ns | 514.7 ns | 0.847× | 21 |
| pow | 256 bits | 1.595× | 52.6 µs | 32.0 µs | **1.647×** | 7 |
| pow | 512 bits | 1.685× | 98.3 µs | 58.0 µs | **1.694×** | 7 |
| pow | 768 bits | 1.569× | 174.5 µs | 89.8 µs | **1.944×** | 7 |
| pow | 1024 bits | 1.418× | 182.5 µs | 127.7 µs | **1.429×** | 7 |
| pow | 2048 bits | 1.290× | 505.4 µs | 390.5 µs | **1.294×** | 7 |
| pow | 4096 bits | 1.033× | 1.8 ms | 1.2 ms | **1.437×** | 7 |
| pow_int | 256 bits | 6.335× | 1.2 µs | 1.6 µs | 0.736× | 21 |
| pow_int | 512 bits | 4.094× | 1.8 µs | 2.5 µs | 0.696× | 21 |
| pow_int | 768 bits | 4.504× | 1.9 µs | 3.6 µs | 0.522× | 21 |
| pow_int | 1024 bits | 3.065× | 2.4 µs | 4.3 µs | 0.563× | 21 |
| pow_int | 2048 bits | 2.256× | 6.5 µs | 10.2 µs | 0.637× | 21 |
| pow_int | 4096 bits | 1.496× | 14.0 µs | 28.3 µs | 0.497× | 21 |
| pow (integer exponent) | 256 bits | 6.000× | 1.2 µs | 1.7 µs | 0.680× | 21 |
| pow (integer exponent) | 512 bits | 5.421× | 1.3 µs | 2.7 µs | 0.486× | 21 |
| pow (integer exponent) | 768 bits | 3.741× | 2.0 µs | 3.4 µs | 0.599× | 21 |
| pow (integer exponent) | 1024 bits | 3.764× | 2.5 µs | 4.2 µs | 0.600× | 21 |
| pow (integer exponent) | 2048 bits | 2.337× | 6.5 µs | 9.8 µs | 0.663× | 21 |
| pow (integer exponent) | 4096 bits | 1.493× | 15.4 µs | 23.7 µs | 0.649× | 21 |
| sqr | 256 bits | 1.581× | 964.3 ns | 857.5 ns | **1.125×** | 21 |
| sqr | 512 bits | 1.427× | 1.1 µs | 993.1 ns | **1.123×** | 21 |
| sqr | 768 bits | 1.246× | 1.4 µs | 1.2 µs | **1.154×** | 21 |
| sqr | 1024 bits | 1.393× | 1.5 µs | 1.3 µs | **1.180×** | 21 |
| sqr | 2048 bits | 1.167× | 1.9 µs | 2.4 µs | 0.808× | 21 |
| sqr | 4096 bits | 0.888× | 3.7 µs | 6.5 µs | 0.568× | 21 |
| sub | 256 bits | 4.142× | 194.7 ns | 110.0 ns | **1.770×** | 21 |
| sub | 512 bits | 3.532× | 198.0 ns | 127.1 ns | **1.558×** | 21 |
| sub | 768 bits | 2.719× | 227.0 ns | 178.8 ns | **1.270×** | 21 |
| sub | 1024 bits | 2.995× | 204.6 ns | 183.4 ns | **1.116×** | 21 |
| sub | 2048 bits | 1.569× | 272.1 ns | 496.7 ns | 0.548× | 21 |
| sub | 4096 bits | 1.087× | 202.0 ns | 935.8 ns | 0.216× | 21 |

#### Native exact integer arithmetic, compared with GMP

| Operation | Precision | Before ratio | MARS | Reference | Optimised ratio | Samples |
|---|---:|---:|---:|---:|---:|---:|
| add | Exact | 0.705× | 50.4 ns | 72.0 ns | 0.700× | 21 |
| div | Exact | 3.122× | 511.5 ns | 169.6 ns | **3.016×** | 7 |
| mul | Exact | 1.072× | 271.0 ns | 256.2 ns | **1.058×** | 21 |
| neg | Exact | 1.139× | 40.9 ns | 47.6 ns | 0.861× | 21 |
| pow | Exact | 0.937× | 1.9 µs | 2.4 µs | 0.780× | 7 |
| pow_int | Exact | 0.840× | 2.2 µs | 3.4 µs | 0.660× | 21 |
| sqr | Exact | 1.143× | 359.6 ns | 290.5 ns | **1.238×** | 21 |
| sub | Exact | 0.758× | 49.0 ns | 65.5 ns | 0.749× | 21 |

#### Native exact fraction arithmetic, compared with GMP

| Operation | Precision | Before ratio | MARS | Reference | Optimised ratio | Samples |
|---|---:|---:|---:|---:|---:|---:|
| add | Exact | 0.667× | 3.8 µs | 5.4 µs | 0.705× | 21 |
| div | Exact | 0.718× | 4.1 µs | 5.7 µs | 0.724× | 21 |
| mul | Exact | 0.830× | 2.9 µs | 3.2 µs | 0.905× | 21 |
| neg | Exact | 0.326× | 52.3 ns | 141.5 ns | 0.370× | 21 |
| pow | Exact | 0.895× | 3.0 µs | 3.1 µs | 0.951× | 21 |
| pow_int | Exact | 1.026× | 4.2 µs | 4.8 µs | 0.870× | 21 |
| sqr | Exact | 14.346× | 527.8 ns | 574.4 ns | 0.919× | 21 |
| sub | Exact | 0.721× | 3.7 µs | 4.9 µs | 0.749× | 21 |

</details>

### Full catalogue, warm protocol

The catalogue tables retain the latest full run. Independent-library comparisons below them
include later completed pairs from the same environment, with run and build provenance.
See the [performance audit](#native-number-performance-audit-27-december-2026) for the investigation.

Retained slowdown outliers are marked below and excluded from baseline statistics; they are not accepted new
performance baselines. Use matched runs when attributing a timing change to an
implementation change.

Run 207 retains 57 timing flags. Focused repeats in runs 208–219 reproduced
54 of those cases without a flag. MPFR `asin` at 256 bits, `hacoversin` at
768 bits and `zatahp` at 1024 bits retained warnings; separate before/after
library controls showed timing variation and partly overlapping ranges.
The original observations and flags remain recorded, without resetting their
baselines or replacing the full-catalogue measurements below.

<!-- MARS-BENCHMARKS:BEGIN -->
Benchmark run **419**, 2026-12-30T02:46:55.911Z (UTC).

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

### number / double precision

| Operation | Inputs | 53 bits |
|---|---|---:|
| E1 | 2.345678 | 1.2 µs |
| Ei | 2.345678 | 4.9 µs |
| Li | 2.345 | 1.3 µs |
| abs | 0.7 | 10.0 ns |
| acos | 0.7 | 1.2 µs |
| acosec | 2.345 | 1.4 µs |
| acosech | 0.7 | 873.2 ns |
| acosh | 2.345 | 842.3 ns |
| acot | 0.7 | 1.2 µs |
| acoth | 2.345 | 1.2 µs |
| add | 0.7, 0.7 | 27.8 ns |
| add_long | 17, 3 | 206.4 ns |
| addmul | 0.7, 0.7, 0.7 | 46.2 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 28.7 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 409.2 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 617.0 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 268.2 µs |
| arccovercos | 0.5 | 1.5 µs |
| arccoversin | 0.5 | 1.3 µs |
| archacovercos | 0.5 | 470.7 ns |
| archacoversin | 0.5 | 500.7 ns |
| archavercos | 0.5 | 1.2 µs |
| archaversin | 0.5 | 1.4 µs |
| arcvercos | 0.5 | 1.5 µs |
| arcversin | 0.5 | 1.4 µs |
| arg | 0.7 | 237.9 ns |
| asec | 2.345 | 1.4 µs |
| asech | 0.7 | 1.3 µs |
| asin | 0.7 | 1.2 µs |
| asinh | 0.7 | 766.9 ns |
| atan | 0.7 | 1.1 µs |
| atan2 | 0.5, -0.75 | 1.1 µs |
| atanh | 0.7 | 777.9 ns |
| bessel_I | 2, 0.7 | 1.2 µs |
| bessel_J | 2, 0.7 | 1.2 µs |
| bessel_K | 2, 0.7 | 7.8 µs |
| bessel_Y | 2, 0.7 | 7.5 µs |
| beta | 2.3, 4.5 | 23.8 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 8.0 µs |
| binomial | 5, 2 | 1.1 µs |
| ceil | 0.7 | 27.9 ns |
| chebyshev_Tn | 2, 0.7 | 667.3 ns |
| chebyshev_Un | 2, 0.7 | 655.8 ns |
| circ | 0.7 | 21.9 ns |
| clausen | 3, 0.7 | 6.7 µs |
| clausen2 | 0.7 | 3.0 µs |
| clausen2inv | 0.5 | 29.2 µs |
| conj | 0.7 | 6.2 ns |
| cos | 0.7 | 501.4 ns |
| cosec | 0.7 | 568.3 ns |
| cosech | 0.7 | 592.5 ns |
| cosh | 0.7 | 428.1 ns |
| cot | 0.7 | 754.3 ns |
| coth | 0.7 | 780.5 ns |
| covercos | 0.7 | 505.6 ns |
| coversin | 0.7 | 499.0 ns |
| cubrt | 0.7 | 251.0 ns |
| digamma | 2.345 | 2.0 µs |
| digammainv | 1 | 91.3 µs |
| dilog | 0.7 | 2.7 µs |
| diloginv | 0.5 | 14.7 µs |
| div | 0.7, 0.7 | 25.2 ns |
| erf | 0.7 | 199.5 ns |
| erfc | 0.7 | 206.1 ns |
| erfcinv | 0.5 | 223.0 ns |
| erfinv | 0.5 | 217.0 ns |
| exp | 1.23456789 | 712.6 ns |
| exp10 | 0.7 | 816.1 ns |
| exp2 | 0.7 | 784.5 ns |
| expm1 | 0.7 | 174.4 ns |
| factorialinv | 2 | 16.9 µs |
| floor | 0.7 | 25.3 ns |
| gamma | 2.345 | 2.9 µs |
| gammainc_P | 2.3, 1.4 | 5.0 µs |
| gammainc_Q | 2.3, 1.4 | 5.4 µs |
| gammainc_lower | 2.3, 1.4 | 3.5 µs |
| gammainc_upper | 2.3, 1.4 | 5.7 µs |
| gammainv | 9.5 | 19.6 µs |
| gammainv_m1 | 2 | 26.0 µs |
| hacovercos | 0.7 | 541.1 ns |
| hacoversin | 0.7 | 491.1 ns |
| harmonic_poly | 2, 0.7 | 1.1 µs |
| havercos | 0.7 | 597.6 ns |
| haversin | 0.7 | 613.0 ns |
| hermite_Hn | 2, 0.7 | 658.7 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.2 µs |
| hypot | 0.7, 1.2 | 150.8 ns |
| imag_part | 0.7 | 5.3 ns |
| inv | 0.7 | 20.6 ns |
| invE1 | 0.25 | 25.1 µs |
| invEi | 1 | 22.1 µs |
| invLi | 1 | 30.3 µs |
| invsinc | 0.5 | 11.4 µs |
| invzetah_a | 1, 2 | 172.5 µs |
| invzetah_s | 1, 1.5 | 1.773 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 9.5 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.2 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 69.5 µs |
| lambert_S (unit-circle base) | 0.001 | 2.910 ms |
| lambert_W0 | 0.7 | 4.4 µs |
| lambert_Wm1 | -0.2 | 4.1 µs |
| lambert_Wn | 1, 0.7 | 11.8 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 177.4 µs |
| ldexp | 1.23456789, 3 | 64.3 ns |
| legendre_chi | 2, 0.7 | 59.7 µs |
| lerch_phi | 0.3, 2, 1.4 | 15.6 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 20.9 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 19.8 µs |
| lg | 2.345678 | 997.6 ns |
| lgamma | 2.345 | 1.6 µs |
| lgammainv | 1 | 20.6 µs |
| lgammainv_m1 | 1 | 25.4 µs |
| ln | 2.345678 | 485.5 ns |
| log | 2.345678 | 445.5 ns |
| log10 | 2.345678 | 928.0 ns |
| log1p | 0.7 | 1.1 µs |
| log2 | 2.345678 | 1.0 µs |
| logbeta | 2.3, 4.5 | 6.7 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 6.1 µs |
| lommel_S | 0.5, 0.7, 1.2 | 8.3 µs |
| mul | 0.7, 0.7 | 30.7 ns |
| mul_long | 17, 3 | 231.6 ns |
| mul_pow10 | 1.23456789, 3 | 83.3 ns |
| neg | 0.7 | 12.0 ns |
| normal_cdf | 0.7 | 48.3 ns |
| normal_logpdf | 0.7 | 18.6 ns |
| normal_logpdfinv | -2 | 94.5 ns |
| normal_pdf | 0.7 | 33.8 ns |
| normal_pdfinv | 0.125 | 941.3 ns |
| polygamma | 3, 2.345 | 2.6 µs |
| polylog | 2, 0.7 | 2.8 µs |
| polylog1 | 0.7 | 1.0 µs |
| polylog1inv | 0.5 | 233.3 ns |
| pow | 1.23456789, 3.5 | 377.2 ns |
| pow10 | 3 | 50.3 ns |
| pow_int | 1.23456789, 3 | 113.4 ns |
| pow_integer | 1.23456789, 3 | 107.5 ns |
| productlog | 0.7 | 3.9 µs |
| qdigamma | 0.5, 2.3 | 7.3 µs |
| real_part | 0.7 | 6.5 ns |
| rect | 0.7 | 22.0 ns |
| root | 1.2345, 3 | 384.8 ns |
| round | 0.7 | 29.6 ns |
| roundn | 1.23456789, 3 | 211.4 ns |
| rounds | 1.23456789, 3 | 430.3 ns |
| sec | 0.7 | 554.3 ns |
| sech | 0.7 | 538.4 ns |
| sgn | 0.7 | 18.7 ns |
| sin | 0.567 | 405.3 ns |
| sinc | 0.7 | 2.0 µs |
| sincos | 0.7 | 659.2 ns |
| sinh | 0.7 | 395.5 ns |
| sinhcosh | 0.7 | 664.7 ns |
| sqr | 0.7 | 23.6 ns |
| sqrt | 1.23456789 | 19.2 ns |
| step | 0.7 | 16.1 ns |
| struve_H | 2, 0.7 | 2.6 µs |
| struve_L | 2, 0.7 | 2.5 µs |
| sub | 0.7, 0.7 | 13.6 ns |
| submul | 0.7, 0.7, 0.7 | 56.5 ns |
| tan | 0.7 | 642.1 ns |
| tanh | 0.7 | 617.6 ns |
| tetragamma | 2.345 | 1.2 µs |
| tetragammainv | -1 | 77.0 µs |
| tri | 0.7 | 89.0 ns |
| trigamma | 2.345 | 1.1 µs |
| trigammainv | 1 | 97.8 µs |
| vercos | 0.7 | 590.9 ns |
| versin | 0.7 | 608.5 ns |
| zatahp | 2.3, 1.4 | 23.3 µs |
| zatahp (integer order) | -4, 0.75 | 22.6 µs |
| zeta | 2.345 | 45.0 µs |
| zeta_pair | 2.345 | 65.3 µs |
| zetah | 2.3, 1.4 | 15.7 µs |
| zetainv | 2 | 1.131 ms |
| zetainvn | 0, 1 | 2.164 ms |
| zetap | 2.345 | 64.2 µs |
| zetapinv | -1 | 3.743 ms |

### number / multi-precision floating point

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 14.6 µs | 30.7 µs | 73.5 µs | 108.3 µs | 415.1 µs | 1.938 ms |
| Ei | 2.345678 | 12.7 µs | 30.9 µs | 64.5 µs | 98.0 µs | 405.3 µs | 2.705 ms |
| Li | 2.345 | 14.4 µs | 32.2 µs | 63.4 µs | 105.3 µs | 416.1 µs | 1.776 ms |
| abs | 0.7 | 12.7 ns | 14.1 ns | 15.2 ns | 16.8 ns | 19.2 ns | 31.2 ns |
| acos | 0.7 | 6.2 µs | 10.9 µs | 14.1 µs | 20.4 µs | 64.7 µs | 229.1 µs |
| acosec | 2.345 | 4.9 µs | 8.0 µs | 12.9 µs | 23.6 µs | 74.3 µs | 344.4 µs |
| acosech | 0.7 | 2.9 µs | 5.4 µs | 8.7 µs | 16.2 µs | 41.9 µs | 163.4 µs |
| acosh | 2.345 | 2.7 µs | 5.4 µs | 9.1 µs | 14.4 µs | 34.5 µs | 115.1 µs |
| acot | 0.7 | 4.0 µs | 7.9 µs | 14.0 µs | 17.5 µs | 59.0 µs | 203.5 µs |
| acoth | 2.345 | 2.9 µs | 5.0 µs | 11.8 µs | 13.8 µs | 39.2 µs | 118.3 µs |
| add | 0.7, 0.7 | 27.2 ns | 28.6 ns | 39.8 ns | 39.0 ns | 48.5 ns | 58.7 ns |
| add_long | 17, 3 | 225.6 ns | 223.2 ns | 261.9 ns | 315.0 ns | 215.6 ns | 303.7 ns |
| addmul | 0.7, 0.7, 0.7 | 118.5 ns | 182.0 ns | 318.2 ns | 395.5 ns | 651.8 ns | 1.5 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 95.0 µs | 208.6 µs | 400.8 µs | 633.6 µs | 2.755 ms | 13.161 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.196 ms | 2.654 ms | 3.901 ms | 5.774 ms | 16.162 ms | 63.215 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 2.058 ms | 3.792 ms | 8.139 ms | 12.220 ms | 31.217 ms | 117.706 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 980.6 µs | 1.779 ms | 3.208 ms | 4.512 ms | 16.573 ms | 69.931 ms |
| arccovercos | 0.5 | 4.4 µs | 8.2 µs | 11.4 µs | 20.2 µs | 69.1 µs | 243.5 µs |
| arccoversin | 0.5 | 4.3 µs | 8.3 µs | 10.3 µs | 17.9 µs | 72.2 µs | 209.2 µs |
| archacovercos | 0.5 | 537.9 ns | 673.8 ns | 575.4 ns | 507.4 ns | 749.3 ns | 501.6 ns |
| archacoversin | 0.5 | 496.3 ns | 645.7 ns | 532.9 ns | 525.3 ns | 448.1 ns | 528.1 ns |
| archavercos | 0.5 | 1.3 µs | 1.3 µs | 1.6 µs | 1.4 µs | 1.5 µs | 1.6 µs |
| archaversin | 0.5 | 1.3 µs | 1.6 µs | 1.4 µs | 1.6 µs | 1.3 µs | 1.3 µs |
| arcvercos | 0.5 | 7.0 µs | 11.4 µs | 13.6 µs | 22.5 µs | 64.5 µs | 255.3 µs |
| arcversin | 0.5 | 6.5 µs | 9.1 µs | 14.6 µs | 22.4 µs | 69.0 µs | 260.0 µs |
| arg | 0.7 | 301.4 ns | 314.5 ns | 361.9 ns | 342.9 ns | 319.5 ns | 271.1 ns |
| asec | 2.345 | 6.1 µs | 9.2 µs | 20.7 µs | 24.6 µs | 62.0 µs | 233.9 µs |
| asech | 0.7 | 3.5 µs | 5.7 µs | 9.2 µs | 17.5 µs | 36.0 µs | 130.1 µs |
| asin | 0.7 | 4.4 µs | 8.0 µs | 12.6 µs | 18.6 µs | 60.2 µs | 210.0 µs |
| asinh | 0.7 | 3.0 µs | 5.8 µs | 11.2 µs | 12.9 µs | 36.4 µs | 105.8 µs |
| atan | 0.7 | 3.7 µs | 7.9 µs | 18.1 µs † | 13.7 µs | 54.9 µs | 208.2 µs |
| atan2 | 0.5, -0.75 | 4.6 µs | 8.2 µs | 13.8 µs | 16.7 µs | 68.7 µs | 459.4 µs † |
| atanh | 0.7 | 2.9 µs | 5.0 µs | 10.1 µs | 17.1 µs | 35.3 µs | 116.4 µs |
| bessel_I | 2, 0.7 | 4.6 µs | 11.6 µs | 21.0 µs | 41.1 µs | 170.8 µs | 1.069 ms † |
| bessel_J | 2, 0.7 | 4.6 µs | 11.9 µs | 25.9 µs | 40.4 µs | 158.6 µs | 804.7 µs |
| bessel_K | 2, 0.7 | 24.1 µs | 53.0 µs | 86.8 µs | 142.1 µs | 444.7 µs | 1.873 ms |
| bessel_Y | 2, 0.7 | 25.1 µs | 53.6 µs | 84.6 µs | 148.7 µs | 470.7 µs | 1.910 ms |
| beta | 2.3, 4.5 | 87.4 µs | 193.9 µs | 431.3 µs | 591.7 µs | 1.975 ms | 11.483 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 81.2 µs | 168.5 µs | 348.6 µs | 541.0 µs | 1.673 ms | 10.854 ms |
| binomial | 5, 2 | 1.5 µs | 1.5 µs | 1.4 µs | 1.6 µs | 1.4 µs | 1.6 µs |
| ceil | 0.7 | 25.6 ns | 26.8 ns | 24.2 ns | 26.9 ns | 27.2 ns | 24.2 ns |
| chebyshev_Tn | 2, 0.7 | 786.3 ns | 1.0 µs | 1.5 µs † | 1.2 µs | 2.2 µs | 4.4 µs |
| chebyshev_Un | 2, 0.7 | 792.3 ns | 945.6 ns | 1.2 µs | 1.4 µs | 2.7 µs | 4.3 µs |
| circ | 0.7 | 24.5 ns | 23.9 ns | 25.7 ns | 24.9 ns | 27.7 ns | 29.9 ns |
| clausen | 3, 0.7 | 16.3 µs | 32.3 µs | 58.4 µs | 103.6 µs | 406.7 µs | 1.821 ms |
| clausen2 | 0.7 | 18.2 µs | 35.5 µs | 67.9 µs | 119.6 µs | 459.1 µs | 2.096 ms |
| clausen2inv | 0.5 | 110.6 µs | 227.1 µs | 243.5 µs | 552.8 µs | 1.788 ms | 8.362 ms |
| conj | 0.7 | 15.2 ns | 18.1 ns | 17.6 ns | 21.6 ns | 26.7 ns | 38.4 ns |
| cos | 0.7 | 2.0 µs | 4.0 µs | 7.6 µs | 12.0 µs | 46.7 µs | 126.7 µs |
| cosec | 0.7 | 2.4 µs | 4.8 µs | 8.3 µs | 13.4 µs | 38.9 µs | 145.6 µs |
| cosech | 0.7 | 2.3 µs | 5.4 µs | 9.7 µs | 14.6 µs | 39.5 µs | 138.7 µs |
| cosh | 0.7 | 2.1 µs | 4.2 µs | 7.8 µs | 12.3 µs | 34.9 µs | 136.0 µs |
| cot | 0.7 | 2.5 µs | 5.1 µs | 8.2 µs | 15.9 µs | 40.5 µs | 145.4 µs |
| coth | 0.7 | 2.6 µs | 5.1 µs | 9.3 µs | 13.9 µs | 43.3 µs | 134.3 µs |
| covercos | 0.7 | 2.1 µs | 3.6 µs | 7.0 µs | 12.1 µs | 50.3 µs | 131.3 µs |
| coversin | 0.7 | 2.8 µs | 3.9 µs | 7.0 µs | 11.5 µs | 43.0 µs | 128.3 µs |
| cubrt | 0.7 | 828.9 ns | 955.6 ns | 1.3 µs | 1.5 µs | 3.1 µs | 8.1 µs |
| digamma | 2.345 | 28.9 µs | 66.7 µs | 117.1 µs | 219.8 µs | 737.1 µs | 3.161 ms |
| digammainv | 1 | 306.7 µs | 826.3 µs | 1.173 ms | 1.895 ms | 6.014 ms | 21.240 ms |
| dilog | 0.7 | 24.9 µs | 55.4 µs | 93.1 µs | 166.7 µs | 583.6 µs | 2.956 ms |
| diloginv | 0.5 | 80.3 µs | 173.3 µs | 336.4 µs | 431.9 µs | 1.594 ms | 7.242 ms |
| div | 0.7, 0.7 | 47.5 ns | 43.6 ns | 54.1 ns | 50.3 ns | 61.2 ns | 64.7 ns |
| erf | 0.7 | 13.9 µs | 23.2 µs | 40.6 µs | 79.2 µs | 326.0 µs | 1.440 ms |
| erfc | 0.7 | 13.2 µs | 20.0 µs | 41.7 µs | 76.0 µs | 320.4 µs | 1.462 ms |
| erfcinv | 0.5 | 47.1 µs | 85.4 µs | 114.7 µs | 237.9 µs | 948.2 µs | 3.650 ms |
| erfinv | 0.5 | 38.3 µs | 86.8 µs | 118.8 µs | 233.8 µs | 845.7 µs | 3.371 ms |
| exp | 1.23456789 | 2.4 µs | 5.6 µs | 8.0 µs | 13.6 µs | 38.7 µs | 104.6 µs |
| exp10 | 0.7 | 2.5 µs | 5.4 µs | 10.6 µs | 14.7 µs | 34.6 µs | 109.0 µs |
| exp2 | 0.7 | 2.2 µs | 5.9 µs | 8.4 µs | 14.1 µs | 36.0 µs | 93.3 µs |
| expm1 | 0.7 | 1.9 µs | 4.6 µs | 7.8 µs | 14.0 µs | 41.6 µs | 140.7 µs |
| factorialinv | 2 | 226.1 µs | 428.2 µs | 860.0 µs | 1.258 ms | 3.826 ms | 19.515 ms |
| floor | 0.7 | 22.8 ns | 23.8 ns | 23.1 ns | 25.9 ns | 24.3 ns | 26.5 ns |
| gamma | 2.345 | 36.2 µs | 62.3 µs | 116.4 µs | 203.3 µs | 754.7 µs | 3.577 ms |
| gammainc_P | 2.3, 1.4 | 89.3 µs | 183.1 µs | 308.8 µs | 543.6 µs | 1.923 ms | 8.980 ms |
| gammainc_Q | 2.3, 1.4 | 84.9 µs | 166.3 µs | 305.3 µs | 517.9 µs | 1.841 ms | 8.504 ms |
| gammainc_lower | 2.3, 1.4 | 55.4 µs | 108.0 µs | 161.4 µs | 336.7 µs | 1.075 ms | 4.953 ms |
| gammainc_upper | 2.3, 1.4 | 88.0 µs | 167.0 µs | 311.6 µs | 537.6 µs | 2.214 ms | 8.958 ms |
| gammainv | 9.5 | 246.8 µs | 450.4 µs | 905.7 µs | 1.398 ms | 4.615 ms | 23.062 ms |
| gammainv_m1 | 2 | 246.3 µs | 476.2 µs | 955.7 µs | 1.440 ms | 4.653 ms | 17.684 ms |
| hacovercos | 0.7 | 2.2 µs | 4.4 µs | 7.2 µs | 14.2 µs | 42.8 µs | 135.8 µs |
| hacoversin | 0.7 | 2.3 µs | 4.3 µs | 7.0 µs | 13.6 µs | 42.9 µs | 136.0 µs |
| harmonic_poly | 2, 0.7 | 1.5 µs | 1.6 µs | 1.8 µs | 2.5 µs | 4.0 µs | 7.4 µs |
| havercos | 0.7 | 1.8 µs | 3.5 µs | 7.0 µs | 11.0 µs | 43.5 µs | 136.5 µs |
| haversin | 0.7 | 1.9 µs | 3.6 µs | 7.6 µs | 11.7 µs | 48.3 µs | 137.2 µs |
| hermite_Hn | 2, 0.7 | 803.6 ns | 979.6 ns | 1.0 µs | 1.2 µs | 2.5 µs | 4.4 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 20.1 µs | 45.7 µs | 70.4 µs | 127.3 µs | 562.1 µs | 2.705 ms |
| hypot | 0.7, 1.2 | 276.2 ns | 550.7 ns | 758.0 ns | 1.1 µs | 2.5 µs | 6.2 µs |
| imag_part | 0.7 | 5.7 ns | 6.4 ns | 6.1 ns | 5.7 ns | 6.7 ns | 6.2 ns |
| inv | 0.7 | 149.0 ns | 227.6 ns | 331.4 ns | 487.5 ns | 1.5 µs | 4.6 µs |
| invE1 | 0.25 | 71.4 µs | 140.4 µs | 247.3 µs | 335.9 µs | 1.125 ms | 4.861 ms |
| invEi | 1 | 67.7 µs | 130.0 µs | 242.0 µs | 298.8 µs | 1.380 ms | 4.490 ms |
| invLi | 1 | 114.8 µs | 220.8 µs | 294.5 µs | 561.8 µs | 2.463 ms | 9.069 ms |
| invsinc | 0.5 | 27.9 µs | 41.4 µs | 70.5 µs | 83.9 µs | 378.9 µs † | 727.8 µs |
| invzetah_a | 1, 2 | 390.4 µs | 856.6 µs | 1.367 ms | 2.441 ms | 7.093 ms | 25.289 ms |
| invzetah_s | 1, 1.5 | 5.835 ms | 9.297 ms | 10.294 ms | 18.909 ms | 70.656 ms | 299.003 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 33.1 µs | 49.1 µs | 63.4 µs | 68.9 µs | 245.1 µs | 777.6 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.8 µs | 1.6 µs | 1.6 µs | 1.9 µs | 2.0 µs | 1.9 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 111.5 µs | 283.6 µs | 458.7 µs | 580.1 µs | 1.782 ms | 5.986 ms |
| lambert_S (unit-circle base) | 0.001 | 13.824 ms | 22.591 ms | 52.466 ms | 69.505 ms | 210.550 ms | 690.205 ms |
| lambert_W0 | 0.7 | 21.7 µs | 35.6 µs | 50.0 µs | 108.1 µs | 218.7 µs | 600.6 µs |
| lambert_Wm1 | -0.2 | 21.1 µs | 39.2 µs | 53.9 µs | 95.0 µs | 261.8 µs | 640.1 µs |
| lambert_Wn | 1, 0.7 | 41.8 µs | 96.3 µs | 112.4 µs | 209.5 µs | 527.6 µs | 1.293 ms |
| lauricella_F | 0.5, 0.3, 2.5 | 656.0 µs | 1.319 ms | 2.365 ms | 4.200 ms | 12.482 ms | 54.206 ms |
| ldexp | 1.23456789, 3 | 60.7 ns | 50.0 ns | 50.5 ns | 57.1 ns | 65.2 ns | 74.6 ns |
| legendre_chi | 2, 0.7 | 136.7 µs | 219.3 µs | 411.4 µs | 651.2 µs | 2.125 ms | 10.737 ms |
| lerch_phi | 0.3, 2, 1.4 | 60.9 µs | 1.5 µs | 1.5 µs | 1.8 µs | 1.7 µs | 1.8 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 22.1 µs | 33.8 µs † | 22.2 µs | 21.8 µs | 24.7 µs | 25.0 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 25.4 µs | 20.3 µs | 21.7 µs | 21.2 µs | 31.3 µs | 24.4 µs |
| lg | 2.345678 | 2.5 µs | 5.0 µs | 6.4 µs | 9.5 µs | 34.4 µs | 131.4 µs |
| lgamma | 2.345 | 33.1 µs | 69.1 µs | 133.4 µs | 205.7 µs | 803.4 µs | 3.540 ms |
| lgammainv | 1 | 216.8 µs | 482.8 µs | 934.1 µs | 1.640 ms | 4.078 ms | 16.651 ms |
| lgammainv_m1 | 1 | 241.4 µs | 495.4 µs | 904.4 µs | 1.378 ms | 5.221 ms | 19.257 ms |
| ln | 2.345678 | 2.5 µs | 3.6 µs | 6.1 µs | 10.6 µs | 29.6 µs | 123.0 µs |
| log | 2.345678 | 2.3 µs | 3.9 µs | 6.2 µs | 10.0 µs | 30.2 µs | 120.7 µs |
| log10 | 2.345678 | 2.6 µs | 4.1 µs | 6.4 µs | 9.8 µs | 31.6 µs | 123.7 µs |
| log1p | 0.7 | 2.8 µs | 4.8 µs | 10.3 µs | 12.1 µs | 37.7 µs | 112.3 µs |
| log2 | 2.345678 | 2.4 µs | 4.0 µs | 6.4 µs | 9.7 µs | 33.7 µs | 118.3 µs |
| logbeta | 2.3, 4.5 | 97.6 µs | 193.2 µs | 378.2 µs | 507.8 µs | 2.205 ms | 10.401 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 72.9 µs | 181.5 µs | 269.6 µs | 503.6 µs | 2.263 ms | 9.668 ms |
| lommel_S | 0.5, 0.7, 1.2 | 28.2 µs | 58.8 µs | 94.1 µs | 400.6 µs | 1.678 ms | 6.707 ms |
| mul | 0.7, 0.7 | 68.3 ns | 102.7 ns | 150.6 ns | 234.3 ns | 549.4 ns | 1.5 µs |
| mul_long | 17, 3 | 254.7 ns | 238.2 ns | 229.3 ns | 228.6 ns | 237.0 ns | 254.6 ns |
| mul_pow10 | 1.23456789, 3 | 110.0 ns | 104.8 ns | 100.9 ns | 109.2 ns | 135.2 ns | 202.2 ns |
| neg | 0.7 | 12.5 ns | 15.2 ns | 15.0 ns | 18.3 ns | 19.3 ns | 30.6 ns |
| normal_cdf | 0.7 | 4.4 µs | 11.2 µs | 28.5 µs | 72.9 µs | 275.6 µs | 1.364 ms |
| normal_logpdf | 0.7 | 123.4 ns | 170.1 ns | 212.7 ns | 287.0 ns | 709.2 ns | 1.5 µs |
| normal_logpdfinv | -2 | 340.5 ns | 469.0 ns | 986.8 ns | 1.1 µs | 1.9 µs | 3.8 µs |
| normal_pdf | 0.7 | 2.8 µs | 5.9 µs | 9.6 µs | 13.6 µs | 49.6 µs | 94.8 µs |
| normal_pdfinv | 0.125 | 1.1 µs | 1.5 µs | 1.5 µs | 1.6 µs | 2.6 µs | 4.8 µs |
| polygamma | 3, 2.345 | 44.9 µs | 161.4 µs | 254.5 µs | 404.0 µs | 1.428 ms | 5.392 ms |
| polylog | 2, 0.7 | 25.1 µs | 49.3 µs | 85.3 µs | 141.1 µs | 579.6 µs | 2.463 ms |
| polylog1 | 0.7 | 2.8 µs | 4.4 µs | 8.8 µs | 12.2 µs | 37.6 µs | 117.6 µs |
| polylog1inv | 0.5 | 2.5 µs | 4.4 µs | 6.1 µs | 9.3 µs | 24.8 µs | 46.1 µs |
| pow | 1.23456789, 3.5 | 748.9 ns | 2.1 µs | 3.3 µs | 5.2 µs | 15.8 µs | 46.1 µs |
| pow10 | 3 | 56.4 ns | 53.2 ns | 53.6 ns | 52.2 ns | 65.6 ns | 58.1 ns |
| pow_int | 1.23456789, 3 | 171.1 ns | 321.8 ns | 582.0 ns | 754.0 ns | 1.6 µs | 4.1 µs |
| pow_integer | 1.23456789, 3 | 159.7 ns | 301.3 ns | 578.1 ns | 748.2 ns | 1.7 µs | 4.1 µs |
| productlog | 0.7 | 23.6 µs | 37.5 µs | 50.8 µs | 94.9 µs | 205.5 µs | 535.0 µs |
| qdigamma | 0.5, 2.3 | 452.3 µs | 938.2 µs | 1.955 ms | 2.897 ms | 11.877 ms | 62.292 ms |
| real_part | 0.7 | 15.5 ns | 24.4 ns | 18.0 ns | 22.2 ns | 28.4 ns | 36.6 ns |
| rect | 0.7 | 25.3 ns | 25.1 ns | 23.6 ns | 28.2 ns | 28.5 ns | 24.6 ns |
| root | 1.2345, 3 | 1.2 µs | 1.6 µs | 1.5 µs | 2.2 µs | 4.1 µs | 9.1 µs |
| round | 0.7 | 27.5 ns | 27.3 ns | 32.0 ns | 26.3 ns | 32.1 ns | 25.9 ns |
| roundn | 1.23456789, 3 | 327.7 ns | 338.4 ns | 446.0 ns | 395.8 ns | 539.2 ns | 770.4 ns |
| rounds | 1.23456789, 3 | 583.3 ns | 610.2 ns | 615.9 ns | 591.5 ns | 1.0 µs | 1.2 µs |
| sec | 0.7 | 2.2 µs | 4.1 µs | 6.8 µs | 13.6 µs | 43.6 µs | 125.3 µs |
| sech | 0.7 | 2.3 µs | 3.9 µs | 7.0 µs | 13.6 µs | 43.7 µs | 124.5 µs |
| sgn | 0.7 | 20.3 ns | 22.3 ns | 22.2 ns | 19.1 ns | 17.9 ns | 22.0 ns |
| sin | 0.567 | 2.1 µs | 4.5 µs | 7.3 µs | 12.7 µs | 45.5 µs | 137.0 µs |
| sinc | 0.7 | 3.7 µs | 6.3 µs | 9.6 µs | 15.9 µs | 44.8 µs | 137.0 µs |
| sincos | 0.7 | 2.1 µs | 4.1 µs | 7.1 µs | 16.0 µs | 39.5 µs | 147.2 µs |
| sinh | 0.7 | 2.1 µs | 5.3 µs | 7.8 µs | 14.9 µs | 36.8 µs | 123.5 µs |
| sinhcosh | 0.7 | 2.0 µs | 4.1 µs | 7.2 µs | 14.9 µs | 38.9 µs | 139.5 µs |
| sqr | 0.7 | 76.0 ns | 93.8 ns | 144.2 ns | 206.2 ns | 510.0 ns | 1.3 µs |
| sqrt | 1.23456789 | 182.0 ns | 383.1 ns | 487.6 ns | 565.8 ns | 1.4 µs | 2.7 µs |
| step | 0.7 | 16.2 ns | 17.5 ns | 18.0 ns | 18.9 ns | 21.9 ns | 21.4 ns |
| struve_H | 2, 0.7 | 12.0 µs | 23.5 µs | 45.2 µs | 76.4 µs | 319.8 µs | 1.286 ms |
| struve_L | 2, 0.7 | 11.2 µs | 24.0 µs | 46.1 µs | 74.3 µs | 307.7 µs | 1.342 ms |
| sub | 0.7, 0.7 | 23.9 ns | 24.6 ns | 24.8 ns | 28.1 ns | 30.4 ns | 39.6 ns |
| submul | 0.7, 0.7, 0.7 | 114.4 ns | 170.6 ns | 308.6 ns | 360.9 ns | 752.5 ns | 1.7 µs |
| tan | 0.7 | 2.7 µs | 4.8 µs | 8.1 µs | 18.2 µs | 43.8 µs | 132.9 µs |
| tanh | 0.7 | 2.5 µs | 5.0 µs | 8.5 µs | 17.8 µs | 38.6 µs | 121.1 µs |
| tetragamma | 2.345 | 35.6 µs | 122.0 µs | 182.5 µs | 330.6 µs | 1.002 ms | 3.954 ms |
| tetragammainv | -1 | 288.1 µs | 728.7 µs | 1.118 ms | 2.570 ms | 5.195 ms | 20.290 ms |
| tri | 0.7 | 105.9 ns | 118.6 ns | 116.7 ns | 138.1 ns | 138.0 ns | 177.8 ns |
| trigamma | 2.345 | 28.8 µs | 89.1 µs | 155.9 µs | 254.4 µs | 730.9 µs | 3.547 ms |
| trigammainv | 1 | 358.4 µs | 902.7 µs | 1.279 ms | 2.462 ms | 6.547 ms | 26.749 ms |
| vercos | 0.7 | 1.8 µs | 3.5 µs | 6.2 µs | 10.9 µs | 39.9 µs | 143.7 µs |
| versin | 0.7 | 1.7 µs | 3.4 µs | 7.4 µs | 10.4 µs | 62.3 µs † | 129.1 µs |
| zatahp | 2.3, 1.4 | 67.4 µs | 135.5 µs | 217.0 µs | 322.0 µs | 1.218 ms | 6.407 ms |
| zatahp (integer order) | -4, 0.75 | 53.3 µs | 104.7 µs | 152.3 µs | 256.2 µs | 673.3 µs | 2.537 ms |
| zeta | 2.345 | 164.8 µs | 243.4 µs | 546.6 µs | 971.9 µs | 3.773 ms | 14.817 ms |
| zeta_pair | 2.345 | 248.3 µs | 311.8 µs | 849.2 µs | 1.229 ms | 4.929 ms | 18.907 ms |
| zetah | 2.3, 1.4 | 40.0 µs | 73.1 µs | 149.3 µs | 166.5 µs | 552.0 µs | 2.498 ms |
| zetainv | 2 | 2.771 ms | 4.502 ms | 10.220 ms | 14.508 ms | 68.254 ms | 263.107 ms |
| zetainvn | 0, 1 | 5.952 ms | 16.004 ms | 34.690 ms | 60.365 ms | 268.834 ms | 1.244 s |
| zetap | 2.345 | 242.0 µs | 390.6 µs | 631.6 µs | 1.057 ms | 4.964 ms | 17.668 ms |
| zetapinv | -1 | 8.185 ms | 16.764 ms | 32.970 ms | 45.072 ms | 191.686 ms | 840.503 ms |

### number / multi-precision complex floating point

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 41.7 µs | 79.7 µs | 149.4 µs | 273.7 µs | 1.063 ms | 4.463 ms |
| Ei | 2.345678+0.125i | 39.0 µs | 82.9 µs | 157.0 µs | 272.4 µs | 875.7 µs | 4.393 ms |
| Li | 2.345+0.125i | 55.4 µs | 103.1 µs | 204.7 µs | 392.7 µs | 1.344 ms | 6.537 ms |
| abs | 0.7+0.125i | 367.7 ns | 569.7 ns | 795.3 ns | 850.3 ns | 2.1 µs | 4.5 µs |
| acos | 0.7+0.125i | 13.6 µs | 22.4 µs | 28.1 µs | 41.9 µs | 109.8 µs | 388.1 µs |
| acosec | 2.345+0.125i | 26.9 µs | 38.3 µs | 60.5 µs | 87.6 µs | 292.8 µs | 967.9 µs |
| acosech | 0.7+0.125i | 13.0 µs | 19.0 µs | 31.1 µs | 41.6 µs | 116.5 µs | 452.6 µs |
| acosh | 2.345+0.125i | 11.4 µs | 17.5 µs | 28.7 µs | 43.2 µs | 102.0 µs | 413.0 µs |
| acot | 0.7+0.125i | 11.1 µs | 15.6 µs | 24.3 µs | 35.8 µs | 110.4 µs | 412.4 µs |
| acoth | 2.345+0.125i | 27.2 µs | 34.1 µs | 51.8 µs | 83.0 µs | 200.6 µs | 931.8 µs |
| add | 0.7+0.125i, 0.7+0.125i | 102.6 ns | 116.6 ns | 114.0 ns | 112.8 ns | 102.3 ns | 153.6 ns |
| add_long | 17+0.125i, 3 | 332.4 ns | 306.6 ns | 335.8 ns | 418.4 ns | 330.7 ns | 303.7 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 468.7 ns | 512.1 ns | 551.0 ns | 830.2 ns | 1.2 µs | 2.9 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 3.263 ms | 6.815 ms | 14.006 ms | 18.370 ms | 71.175 ms | 298.587 ms |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 4.626 ms | 9.023 ms | 16.841 ms | 22.770 ms | 74.844 ms | 339.089 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 4.828 ms | 9.408 ms | 14.580 ms | 25.810 ms | 92.219 ms | 336.007 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 4.739 ms | 8.992 ms | 17.419 ms | 24.838 ms | 101.715 ms | 438.141 ms |
| arccovercos | 0.5+0.125i | 10.6 µs | 18.4 µs | 22.6 µs | 34.8 µs | 111.2 µs | 396.5 µs |
| arccoversin | 0.5+0.125i | 9.1 µs | 15.7 µs | 25.0 µs | 37.3 µs | 100.7 µs | 394.5 µs |
| archacovercos | 0.5+0.125i | 27.5 µs | 40.0 µs | 52.3 µs | 78.5 µs | 183.7 µs | 588.4 µs |
| archacoversin | 0.5+0.125i | 27.4 µs | 38.2 µs | 55.6 µs | 89.8 µs | 181.2 µs | 586.1 µs |
| archavercos | 0.5+0.125i | 29.6 µs | 44.1 µs | 61.6 µs | 95.9 µs | 195.7 µs | 564.8 µs |
| archaversin | 0.5+0.125i | 30.2 µs | 41.3 µs | 59.4 µs | 81.4 µs | 186.8 µs | 600.0 µs |
| arcvercos | 0.5+0.125i | 10.9 µs | 20.3 µs | 25.7 µs | 43.6 µs | 113.9 µs | 387.1 µs |
| arcversin | 0.5+0.125i | 13.7 µs | 17.5 µs | 23.1 µs | 35.1 µs | 103.5 µs | 400.9 µs |
| arg | 0.7+0.125i | 3.5 µs | 8.0 µs | 12.6 µs | 16.5 µs | 66.0 µs | 232.0 µs |
| asec | 2.345+0.125i | 26.9 µs | 45.7 µs | 90.4 µs | 108.9 µs | 257.4 µs | 1.021 ms |
| asech | 0.7+0.125i | 11.2 µs | 20.0 µs | 24.6 µs | 40.7 µs | 103.9 µs | 381.2 µs |
| asin | 0.7+0.125i | 9.9 µs | 22.2 µs | 28.2 µs | 40.7 µs | 117.5 µs | 413.6 µs |
| asinh | 0.7+0.125i | 11.0 µs | 23.2 µs | 31.7 µs | 51.3 µs | 142.8 µs | 405.4 µs |
| atan | 0.7+0.125i | 11.1 µs | 18.4 µs | 24.7 µs | 37.7 µs | 110.5 µs | 446.5 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 34.7 µs | 50.1 µs | 74.1 µs | 98.1 µs | 274.5 µs | 798.8 µs |
| atanh | 0.7+0.125i | 9.0 µs | 17.7 µs | 21.5 µs | 32.6 µs | 104.9 µs | 388.9 µs |
| bessel_I | 2, 0.7+0.125i | 59.8 µs | 122.2 µs | 184.2 µs | 259.4 µs | 863.0 µs | 3.562 ms |
| bessel_J | 2, 0.7+0.125i | 58.6 µs | 149.7 µs † | 163.9 µs | 345.1 µs | 854.3 µs | 3.806 ms |
| bessel_K | 2, 0.7+0.125i | 158.9 µs | 331.7 µs | 480.1 µs | 1.020 ms | 2.723 ms | 10.629 ms |
| bessel_Y | 2, 0.7+0.125i | 175.4 µs | 347.2 µs | 466.5 µs | 963.2 µs | 2.741 ms | 10.622 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 408.1 µs | 671.5 µs | 1.084 ms | 1.919 ms | 6.056 ms | 24.358 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 448.1 µs | 786.9 µs | 1.115 ms | 1.858 ms | 4.722 ms | 18.502 ms |
| binomial | 5+0.125i, 2+0.125i | 59.2 µs | 55.2 µs | 62.8 µs | 66.5 µs | 91.7 µs | 157.1 µs |
| ceil | 0.7+0.125i | 61.6 ns | 62.4 ns | 55.6 ns | 61.3 ns | 65.1 ns | 60.9 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.3 µs | 2.5 µs | 2.7 µs | 2.3 µs | 4.0 µs | 6.6 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.4 µs | 2.4 µs | 2.4 µs | 2.5 µs | 4.9 µs | 6.9 µs |
| circ | 0.7 | 104.9 ns | 120.3 ns | 105.8 ns | 108.4 ns | 111.4 ns | 126.8 ns |
| clausen | 3, 0.7+0.125i | 74.3 µs | 161.7 µs | 300.5 µs | 520.7 µs | 1.817 ms | 9.189 ms |
| clausen2 | 0.7+0.125i | 53.8 µs | 111.1 µs | 208.6 µs | 336.0 µs | 1.415 ms | 6.523 ms |
| clausen2inv | 0.5+0.125i | 344.3 µs | 564.9 µs | 1.015 ms | 1.095 ms | 3.521 ms | 14.488 ms |
| conj | 0.7+0.125i | 56.9 ns | 60.4 ns | 62.2 ns | 59.5 ns | 64.7 ns | 76.6 ns |
| cos | 0.7+0.125i | 5.1 µs | 9.3 µs | 14.3 µs | 21.7 µs | 62.8 µs | 214.0 µs |
| cosec | 0.7+0.125i | 6.5 µs | 11.3 µs | 16.4 µs | 24.1 µs | 64.3 µs | 210.7 µs |
| cosech | 0.7+0.125i | 6.1 µs | 12.1 µs | 15.9 µs | 22.9 µs | 69.3 µs | 220.5 µs |
| cosh | 0.7+0.125i | 5.5 µs | 9.6 µs | 14.9 µs | 23.7 µs | 71.4 µs | 208.6 µs |
| cot | 0.7+0.125i | 10.0 µs | 12.7 µs | 17.9 µs | 29.3 µs | 73.4 µs | 232.8 µs |
| coth | 0.7+0.125i | 7.8 µs | 12.1 µs | 18.7 µs | 27.6 µs | 82.5 µs | 225.3 µs |
| covercos | 0.7+0.125i | 5.1 µs | 9.5 µs | 15.2 µs | 21.7 µs | 61.3 µs | 187.4 µs |
| coversin | 0.7+0.125i | 5.0 µs | 10.0 µs | 14.6 µs | 22.1 µs | 67.8 µs | 187.0 µs |
| cubrt | 0.7+0.125i | 29.3 µs | 59.1 µs | 89.6 µs | 131.1 µs | 357.3 µs | 1.391 ms |
| digamma | 2.345+0.125i | 144.5 µs | 314.9 µs | 632.4 µs | 617.4 µs | 2.164 ms | 7.754 ms |
| digammainv | 1+0.125i | 5.427 ms | 7.434 ms | 8.572 ms | 9.650 ms | 20.465 ms | 56.978 ms |
| dilog | 0.7+0.125i | 52.1 µs | 112.6 µs | 178.1 µs | 278.9 µs | 840.6 µs | 4.782 ms |
| diloginv | 0.5+0.125i | 3.432 ms | 4.560 ms | 5.939 ms | 6.361 ms | 12.378 ms | 36.565 ms |
| div | 0.7+0.125i, 0.7+0.125i | 744.1 ns | 775.2 ns | 964.4 ns | 1.2 µs | 4.8 µs | 12.0 µs † |
| erf | 0.7+0.125i | 42.9 µs | 84.8 µs | 184.9 µs | 270.8 µs | 990.0 µs | 4.487 ms |
| erfc | 0.7+0.125i | 44.9 µs | 88.1 µs | 185.2 µs | 297.1 µs | 1.043 ms | 4.845 ms |
| erfcinv | 0.5+0.125i | 168.5 µs | 347.6 µs | 671.6 µs | 775.8 µs | 2.362 ms | 10.172 ms |
| erfinv | 0.5+0.125i | 154.9 µs | 362.1 µs | 657.9 µs | 770.8 µs | 2.321 ms | 10.498 ms |
| exp | 1.23456789+0.125i | 7.8 µs | 10.4 µs | 14.6 µs | 54.1 µs † | 56.5 µs | 137.5 µs |
| exp10 | 0.7+0.125i | 15.9 µs | 26.6 µs | 41.0 µs | 69.8 µs | 187.0 µs | 579.6 µs |
| exp2 | 0.7+0.125i | 17.6 µs | 23.7 µs | 36.4 µs | 62.1 µs | 172.2 µs | 482.8 µs |
| expm1 | 0.7+0.125i | 7.4 µs | 10.5 µs | 14.6 µs | 23.2 µs | 60.2 µs | 146.1 µs |
| factorialinv | 2+0.125i | 2.197 ms | 2.923 ms | 3.579 ms | 5.690 ms | 19.273 ms | 69.033 ms |
| floor | 0.7+0.125i | 55.3 ns | 68.3 ns | 66.4 ns | 58.7 ns | 66.2 ns | 73.8 ns |
| gamma | 2.345+0.125i | 134.1 µs | 217.3 µs | 382.2 µs | 516.0 µs | 2.327 ms | 10.833 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 388.1 µs | 585.1 µs | 885.9 µs | 1.522 ms | 5.724 ms | 24.678 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 315.3 µs | 652.1 µs | 997.1 µs | 1.647 ms | 6.134 ms | 24.707 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 152.3 µs | 297.3 µs | 550.8 µs | 915.3 µs | 3.590 ms | 36.349 ms |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 324.1 µs | 552.9 µs | 1.013 ms | 1.930 ms | 5.714 ms | 29.013 ms |
| gammainv | 9.5+0.125i | 1.800 ms | 2.978 ms | 3.331 ms | 5.213 ms | 17.750 ms | 80.633 ms |
| gammainv_m1 | 2+0.125i | 2.211 ms | 2.842 ms | 3.789 ms | 5.464 ms | 20.259 ms | 81.293 ms |
| hacovercos | 0.7+0.125i | 5.8 µs | 9.0 µs | 13.8 µs | 21.8 µs | 59.4 µs | 200.1 µs |
| hacoversin | 0.7+0.125i | 5.9 µs | 8.5 µs | 17.0 µs | 23.5 µs | 58.8 µs | 167.8 µs |
| harmonic_poly | 2, 0.7+0.125i | 5.5 µs | 5.2 µs | 6.8 µs | 6.5 µs | 7.9 µs | 11.6 µs |
| havercos | 0.7+0.125i | 5.9 µs | 11.0 µs | 17.8 µs | 21.1 µs | 74.1 µs | 199.0 µs |
| haversin | 0.7+0.125i | 6.5 µs | 10.5 µs | 15.9 µs | 21.1 µs | 77.4 µs | 168.7 µs |
| hermite_Hn | 2, 0.7+0.125i | 2.6 µs | 2.2 µs | 2.4 µs | 2.5 µs | 3.8 µs | 6.2 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 45.1 µs | 78.6 µs | 142.6 µs | 233.4 µs | 896.5 µs | 3.152 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 1.1 µs | 1.4 µs | 1.6 µs | 1.9 µs | 3.5 µs | 6.4 µs |
| imag_part | 0.7+0.125i | 67.9 ns | 64.9 ns | 61.2 ns | 65.3 ns | 58.2 ns | 86.3 ns |
| inv | 0.7+0.125i | 965.9 ns | 1.0 µs | 1.3 µs | 1.7 µs | 3.3 µs | 9.7 µs |
| invE1 | 0.25+0.125i | 481.7 µs | 1.200 ms | 1.952 ms | 3.656 ms | 14.702 ms | 80.830 ms |
| invEi | 1+0.125i | 350.0 µs | 905.1 µs | 1.637 ms | 2.979 ms | 13.142 ms | 62.947 ms |
| invLi | 1+0.125i | 408.5 µs | 1.017 ms | 1.526 ms | 3.084 ms | 13.645 ms | 64.919 ms |
| invsinc | 0.5+0.125i | 2.612 ms | 4.257 ms | 6.152 ms | 10.752 ms | 28.909 ms | 96.580 ms |
| invzetah_a | 1+0.125i, 2 | 16.164 ms | 22.306 ms | 29.034 ms | 38.985 ms | 81.659 ms | 231.881 ms |
| invzetah_s | 1+0.125i, 1.5 | 67.483 ms | 67.533 ms | 99.478 ms | 114.954 ms | 256.916 ms | 963.792 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 182.6 µs | 320.1 µs | 504.4 µs | 647.5 µs | 1.962 ms | 7.278 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 9.4 µs | 10.4 µs | 9.4 µs | 9.9 µs | 10.1 µs | 12.1 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 393.0 µs | 1.004 ms | 1.643 ms | 2.421 ms | 8.658 ms | 27.634 ms |
| lambert_S (unit-circle base) | 0.001 | 11.621 ms | 26.442 ms | 57.253 ms | 70.918 ms | 215.820 ms | 732.951 ms |
| lambert_W0 | 0.7+0.125i | 40.9 µs | 87.4 µs | 106.3 µs | 188.7 µs | 451.6 µs | 1.075 ms |
| lambert_Wm1 | -0.2+0.125i | 41.1 µs | 95.0 µs | 116.2 µs | 225.0 µs | 461.8 µs | 1.235 ms |
| lambert_Wn | 1, 0.7+0.125i | 54.8 µs | 100.9 µs | 125.7 µs | 227.0 µs | 571.5 µs | 1.333 ms |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 2.608 ms | 4.425 ms | 9.526 ms | 17.172 ms | 61.217 ms | 249.174 ms |
| ldexp | 1.23456789+0.125i, 3 | 472.4 ns | 494.3 ns | 520.5 ns | 505.8 ns | 594.4 ns | 665.1 ns |
| legendre_chi | 2, 0.7+0.125i | 257.5 µs | 475.8 µs | 869.9 µs | 1.261 ms | 4.949 ms | 26.033 ms |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 149.2 µs | 1.9 µs | 2.1 µs | 2.1 µs | 2.1 µs | 2.1 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 42.9 µs | 37.8 µs | 42.4 µs | 42.2 µs | 47.2 µs | 48.3 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 115.5 µs | 216.5 µs | 345.5 µs | 537.2 µs | 4.183 ms | 2.2 µs |
| lg | 2.345678+0.125i | 10.3 µs | 14.3 µs | 25.4 µs | 38.3 µs | 115.4 µs | 344.0 µs |
| lgamma | 2.345+0.125i | 117.8 µs | 203.2 µs | 518.5 µs | 620.6 µs | 2.120 ms | 9.548 ms |
| lgammainv | 1+0.125i | 1.780 ms | 2.822 ms | 4.606 ms | 5.949 ms | 21.396 ms | 79.390 ms |
| lgammainv_m1 | 1+0.125i | 1.776 ms | 2.775 ms | 4.287 ms | 6.386 ms | 20.440 ms | 79.072 ms |
| ln | 2.345678+0.125i | 8.3 µs | 13.8 µs | 37.5 µs † | 36.9 µs | 119.7 µs | 356.7 µs |
| log | 2.345678+0.125i | 9.4 µs | 13.8 µs | 27.4 µs | 38.4 µs | 113.5 µs | 342.2 µs |
| log10 | 2.345678+0.125i | 10.9 µs | 14.5 µs | 27.5 µs | 38.3 µs | 116.9 µs | 358.6 µs |
| log1p | 0.7+0.125i | 13.0 µs | 17.6 µs | 31.8 µs | 50.4 µs | 123.5 µs | 338.8 µs |
| log2 | 2.345678+0.125i | 8.4 µs | 14.2 µs | 23.6 µs | 41.5 µs | 120.3 µs | 376.4 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 353.0 µs | 641.3 µs | 1.331 ms | 1.872 ms | 6.241 ms | 21.563 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 507.3 µs | 793.3 µs | 1.421 ms | 2.217 ms | 5.535 ms | 16.975 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 230.7 µs | 518.9 µs | 1.115 ms | 1.550 ms | 7.174 ms | 27.242 ms |
| mul | 0.7+0.125i, 0.7+0.125i | 324.6 ns | 409.7 ns | 554.3 ns | 665.6 ns | 1.2 µs | 2.7 µs |
| mul_long | 17+0.125i, 3 | 499.6 ns | 484.9 ns | 377.6 ns | 431.1 ns | 458.9 ns | 463.5 ns |
| mul_pow10 | 1.23456789+0.125i, 3 | 242.7 ns | 244.8 ns | 261.1 ns | 288.4 ns | 294.4 ns | 360.3 ns |
| neg | 0.7+0.125i | 48.8 ns | 60.6 ns | 56.1 ns | 55.5 ns | 71.2 ns | 69.9 ns |
| normal_cdf | 0.7+0.125i | 41.3 µs | 77.9 µs | 162.4 µs | 278.0 µs | 1.012 ms | 4.366 ms |
| normal_logpdf | 0.7+0.125i | 959.7 ns | 961.3 ns | 1.1 µs | 1.1 µs | 2.0 µs | 3.3 µs |
| normal_logpdfinv | -2+0.125i | 1.5 µs | 2.1 µs | 2.3 µs | 2.8 µs | 5.9 µs | 13.3 µs |
| normal_pdf | 0.7+0.125i | 7.1 µs | 11.1 µs | 18.8 µs | 31.3 µs | 87.4 µs | 229.1 µs |
| normal_pdfinv | 0.125+0.125i | 2.5 µs | 3.4 µs | 3.6 µs | 4.5 µs | 8.4 µs | 16.2 µs |
| polygamma | 3, 2.345+0.125i | 186.8 µs | 364.0 µs | 741.9 µs | 851.1 µs | 4.999 ms | 20.718 ms |
| polylog | 2, 0.7+0.125i | 66.5 µs | 122.1 µs | 172.5 µs | 292.8 µs | 1.141 ms | 4.353 ms |
| polylog1 | 0.7+0.125i | 11.0 µs | 19.3 µs | 26.3 µs | 39.0 µs | 120.0 µs | 364.7 µs |
| polylog1inv | 0.5+0.125i | 7.0 µs | 9.8 µs | 12.5 µs | 17.9 µs | 27.5 µs | 53.3 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 20.4 µs | 36.0 µs | 52.2 µs | 78.9 µs | 247.3 µs | 663.5 µs |
| pow10 | 3 | 88.8 ns | 79.2 ns | 80.2 ns | 73.6 ns | 91.4 ns | 80.6 ns |
| pow_int | 1.23456789+0.125i, 3 | 1.0 µs | 1.2 µs | 1.6 µs | 1.9 µs | 4.5 µs | 9.4 µs |
| pow_integer | 1.23456789+0.125i, 3 | 910.2 ns | 1.1 µs | 1.4 µs | 1.8 µs | 4.6 µs | 9.4 µs |
| productlog | 0.7+0.125i | 40.0 µs | 77.9 µs | 97.8 µs | 195.8 µs | 502.4 µs | 1.170 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 2.857 ms | 7.107 ms | 11.852 ms | 20.491 ms | 89.571 ms | 395.431 ms |
| real_part | 0.7+0.125i | 82.8 ns | 64.0 ns | 66.7 ns | 72.2 ns | 81.3 ns | 99.2 ns |
| rect | 0.7 | 108.9 ns | 97.4 ns | 105.8 ns | 123.7 ns | 120.3 ns | 120.5 ns |
| root | 1.2345+0.125i, 3 | 41.1 µs | 59.4 µs | 109.3 µs | 179.9 µs | 530.7 µs | 1.368 ms |
| round | 0.7+0.125i | 60.3 ns | 59.1 ns | 59.0 ns | 69.5 ns | 73.5 ns | 68.8 ns |
| roundn | 1.23456789+0.125i, 3 | 434.9 ns | 434.2 ns | 514.5 ns | 525.5 ns | 707.8 ns | 981.2 ns |
| rounds | 1.23456789+0.125i, 3 | 1.2 µs | 1.4 µs | 1.4 µs | 1.1 µs | 1.4 µs | 1.7 µs |
| sec | 0.7+0.125i | 6.1 µs | 9.9 µs | 17.7 µs | 27.0 µs | 73.4 µs | 206.5 µs |
| sech | 0.7+0.125i | 6.2 µs | 12.0 µs | 18.2 µs | 22.1 µs | 63.2 µs | 196.2 µs |
| sgn | 0.7 | 61.0 ns | 73.7 ns | 62.0 ns | 55.3 ns | 63.6 ns | 66.1 ns |
| sin | 0.567+0.125i | 5.1 µs | 9.0 µs | 14.4 µs | 22.8 µs | 59.2 µs | 182.1 µs |
| sinc | 0.7+0.125i | 9.1 µs | 17.0 µs | 21.5 µs | 38.1 µs | 111.1 µs | 307.6 µs |
| sincos | 0.7+0.125i | 5.2 µs | 10.7 µs | 13.3 µs | 21.8 µs | 63.2 µs | 181.2 µs |
| sinh | 0.7+0.125i | 5.0 µs | 10.3 µs | 15.4 µs | 20.8 µs | 61.7 µs | 190.4 µs |
| sinhcosh | 0.7+0.125i | 5.4 µs | 9.2 µs | 14.5 µs | 23.0 µs | 66.3 µs | 198.1 µs |
| sqr | 0.7+0.125i | 299.2 ns | 324.3 ns | 419.2 ns | 474.3 ns | 918.9 ns | 2.1 µs |
| sqrt | 1.23456789+0.125i | 1.3 µs | 2.0 µs | 1.7 µs | 2.5 µs | 5.8 µs | 14.0 µs |
| step | 0.7 | 112.2 ns | 99.1 ns | 100.6 ns | 102.0 ns | 114.1 ns | 107.0 ns |
| struve_H | 2, 0.7+0.125i | 113.9 µs | 119.7 µs | 196.6 µs | 274.7 µs | 1.130 ms | 4.362 ms |
| struve_L | 2, 0.7+0.125i | 101.6 µs | 125.3 µs | 202.1 µs | 290.9 µs | 1.130 ms | 5.107 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 80.9 ns | 79.6 ns | 88.1 ns | 93.8 ns | 101.6 ns | 109.5 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 514.7 ns | 527.7 ns | 553.0 ns | 786.1 ns | 1.3 µs | 3.4 µs |
| tan | 0.7+0.125i | 8.8 µs | 10.6 µs | 16.1 µs | 24.6 µs | 74.6 µs | 216.2 µs |
| tanh | 0.7+0.125i | 7.6 µs | 11.6 µs | 16.7 µs | 23.6 µs | 69.4 µs | 188.1 µs |
| tetragamma | 2.345+0.125i | 184.3 µs | 395.1 µs | 883.2 µs | 882.9 µs | 4.245 ms | 15.358 ms |
| tetragammainv | -1+0.125i | 8.287 ms | 8.444 ms | 10.439 ms | 12.609 ms | 35.456 ms | 103.860 ms |
| tri | 0.7 | 241.2 ns | 206.4 ns | 202.8 ns | 207.5 ns | 242.8 ns | 307.3 ns |
| trigamma | 2.345+0.125i | 141.5 µs | 374.1 µs | 617.4 µs | 678.3 µs | 2.821 ms | 11.449 ms |
| trigammainv | 1+0.125i | 6.514 ms | 8.223 ms | 11.179 ms | 13.656 ms | 24.798 ms | 80.488 ms |
| vercos | 0.7+0.125i | 5.3 µs | 9.1 µs | 13.9 µs | 24.9 µs | 64.6 µs | 188.2 µs |
| versin | 0.7+0.125i | 5.4 µs | 9.1 µs | 13.9 µs | 22.7 µs | 62.9 µs | 181.7 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 2.637 ms | 7.185 ms | 17.042 ms | 26.357 ms | 177.886 ms | 996.469 ms |
| zatahp (integer order) | -4, 0.75+0.125i | 1.357 ms | 3.628 ms | 7.580 ms | 15.371 ms | 80.890 ms | 455.550 ms |
| zeta | 2.345+0.125i | 309.0 µs | 403.2 µs | 969.4 µs | 1.758 ms | 7.631 ms | 36.293 ms |
| zeta_pair | 2.345+0.125i | 503.7 µs | 735.7 µs | 1.516 ms | 2.348 ms | 10.606 ms | 43.385 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 2.502 ms | 6.255 ms | 13.287 ms | 28.321 ms | 150.687 ms | 870.220 ms |
| zetainv | 2+0.125i | 36.108 ms | 42.083 ms | 60.536 ms | 80.855 ms | 220.417 ms | 839.597 ms |
| zetainvn | 0, 1 | 6.195 ms | 16.659 ms | 35.420 ms | 63.607 ms | 262.698 ms | 1.345 s |
| zetap | 2.345+0.125i | 483.4 µs | 667.4 µs | 1.330 ms | 2.405 ms | 9.867 ms | 47.864 ms |
| zetapinv | -1+0.125i | 106.003 ms | 116.650 ms | 158.397 ms | 184.140 ms | 396.010 ms | 1.431 s |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 16.3 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 42.1 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 65.9 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 29.0 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 14.6 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 50.6 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 30.4 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 36.4 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 27.8 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 198.0 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 141.8 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 258.8 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 230.7 ns |
| factorial | 5000 | 105.7 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 155.6 µs |
| fibonacci | 10000 | 3.7 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.3 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.7 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 58.2 µs |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 317.0 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.7 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 298.3 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 3.8 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 154.6 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 16.7 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.770 ms |
| partition | 5000 | 21.089 ms † |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 1.9 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 1.9 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 70.6 µs |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.828 ms |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 23.6 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 37.1 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 27.5 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 181.2 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 40.7 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 58.8 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 17.4 ns |

### number / unrestricted fraction

`number_t` uses native exact rational arithmetic. The operands below have large integer
numerators and denominators; parsing and canonical reduction precede timing. Every result
is checked to remain an exact fraction. Arithmetic cost depends on operand sizes and
cancellation, rather than a floating-point precision. These workloads use a 16384-bit
rational size budget so intermediate results remain exact; general transcendental
functions usually require inexact real or complex results.

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 23.1 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.0 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.0 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 4.5 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 31.6 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 5.7 µs † |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 31.9 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.6 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.6 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 276.2 ns |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.0 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.1 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 419 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue tables above retain run 419. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 4.9 µs | 15.9 µs | 0.306× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 10.0 ns | 27.7 ns | 0.362× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 1.2 µs | 3.3 µs | 0.367× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 842.3 ns | 1.5 µs | 0.550× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 27.8 ns | 33.5 ns | 0.830× | 419 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 46.2 ns | 89.9 ns | 0.514× | 419 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 1.2 µs | 3.2 µs | 0.385× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 766.9 ns | 1.4 µs | 0.531× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 1.1 µs | 2.5 µs | 0.450× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 1.1 µs | 1.2 µs | 0.907× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 777.9 ns | 1.5 µs | 0.525× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 1.2 µs | 1.9 µs | 0.650× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 7.5 µs | 8.4 µs | 0.896× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 23.8 µs | 81.1 µs | 0.294× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 27.9 ns | 42.4 ns | 0.658× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 6.2 ns | 33.4 ns | 0.186× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 501.4 ns | 721.8 ns | 0.695× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 568.3 ns | 1.4 µs | 0.421× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 592.5 ns | 1.3 µs | 0.441× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 428.1 ns | 994.3 ns | 0.431× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 754.3 ns | 1.5 µs | 0.507× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 780.5 ns | 1.4 µs | 0.571× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 251.0 ns | 451.0 ns | 0.557× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 2.0 µs | 18.8 µs | 0.106× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 2.7 µs | 12.4 µs | 0.220× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 25.2 ns | 39.9 ns | 0.633× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 199.5 ns | 3.7 µs | 0.054× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 206.1 ns | 4.5 µs | 0.046× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 712.6 ns | 1.0 µs | 0.688× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 816.1 ns | 3.0 µs | 0.276× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 784.5 ns | 1.3 µs | 0.588× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 174.4 ns | 1.0 µs | 0.168× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 25.3 ns | 29.2 ns | 0.865× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 2.9 µs | 7.9 µs | 0.373× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 150.8 ns | 256.6 ns | 0.588× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 20.6 ns | 98.6 ns | 0.209× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 997.6 ns | 2.7 µs | 0.371× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 1.6 µs | 8.5 µs | 0.186× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 485.5 ns | 1.4 µs | 0.342× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 445.5 ns | 1.2 µs | 0.367× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 928.0 ns | 2.6 µs | 0.357× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 1.1 µs | 1.3 µs | 0.784× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 1.0 µs | 1.3 µs | 0.791× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 30.7 ns | 42.2 ns | 0.728× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 12.0 ns | 29.9 ns | 0.401× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 377.2 ns | 2.5 µs | 0.149× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 113.4 ns | 233.5 ns | 0.486× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 107.5 ns | 215.2 ns | 0.499× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 29.6 ns | 43.3 ns | 0.685× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 554.3 ns | 953.4 ns | 0.581× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 538.4 ns | 1.3 µs | 0.401× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 405.3 ns | 979.4 ns | 0.414× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 395.5 ns | 1.0 µs | 0.378× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 23.6 ns | 42.0 ns | 0.560× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 19.2 ns | 48.4 ns | 0.397× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 13.6 ns | 33.7 ns | 0.404× | 419 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 56.5 ns | 85.5 ns | 0.660× | 419 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 642.1 ns | 1.2 µs | 0.519× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 617.6 ns | 1.2 µs | 0.505× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 45.0 µs | 74.8 µs | 0.601× | 419 | 7/7 | MPFR 4.2.2; direct |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 12.7 µs | 38.9 µs | 0.327× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 30.9 µs | 79.3 µs | 0.390× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 64.5 µs | 121.6 µs | 0.530× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 98.0 µs | 172.6 µs | 0.568× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 405.3 µs | 537.8 µs | 0.754× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.705 ms | 2.895 ms | 0.934× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 12.7 ns | 30.8 ns | 0.412× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 14.1 ns | 33.7 ns | 0.419× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 15.2 ns | 35.2 ns | 0.431× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 16.8 ns | 37.8 ns | 0.443× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 19.2 ns | 55.8 ns | 0.345× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 31.2 ns | 161.3 ns | 0.194× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 6.2 µs | 17.0 µs | 0.366× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 10.9 µs | 26.5 µs | 0.409× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 14.1 µs | 36.6 µs | 0.386× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 20.4 µs | 52.8 µs | 0.386× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 64.7 µs | 110.9 µs | 0.583× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 229.1 µs | 332.1 µs | 0.690× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 2.7 µs | 5.2 µs | 0.511× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 5.4 µs | 9.5 µs | 0.567× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 9.1 µs | 14.3 µs | 0.637× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 14.4 µs | 17.9 µs | 0.803× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 34.5 µs | 44.5 µs | 0.776× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 115.1 µs | 144.4 µs | 0.797× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 27.2 ns | 66.0 ns | 0.412× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 28.6 ns | 67.5 ns | 0.423× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 39.8 ns | 73.5 ns | 0.542× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 39.0 ns | 84.8 ns | 0.459× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 48.5 ns | 117.9 ns | 0.411× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 58.7 ns | 229.8 ns | 0.255× | 419 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 118.5 ns | 154.4 ns | 0.767× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 182.0 ns | 206.0 ns | 0.884× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 318.2 ns | 370.8 ns | 0.858× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 395.5 ns | 419.9 ns | 0.942× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 651.8 ns | 1.1 µs | 0.592× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 1.5 µs | 2.9 µs | 0.501× | 419 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 4.4 µs | 17.6 µs | 0.252× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 8.0 µs | 26.9 µs | 0.299× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 12.6 µs | 34.8 µs | 0.363× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 18.6 µs | 58.7 µs | 0.317× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 60.2 µs | 111.4 µs | 0.540× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 210.0 µs | 361.8 µs | 0.580× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 3.0 µs | 5.7 µs | 0.527× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 5.8 µs | 9.1 µs | 0.635× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 11.2 µs | 24.3 µs † | 0.462× † | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 12.9 µs | 17.4 µs | 0.743× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 36.4 µs | 43.9 µs | 0.828× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 105.8 µs | 109.5 µs | 0.966× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 3.7 µs | 14.2 µs | 0.258× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 7.9 µs | 21.7 µs | 0.365× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 18.1 µs † | 51.3 µs | 0.352× † | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 13.7 µs | 42.5 µs | 0.323× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 54.9 µs | 108.1 µs | 0.508× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 208.2 µs | 329.5 µs | 0.632× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 4.6 µs | 15.4 µs | 0.301× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 8.2 µs | 26.5 µs | 0.309× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 13.8 µs | 44.2 µs | 0.313× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 16.7 µs | 46.5 µs | 0.359× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 68.7 µs | 114.5 µs | 0.599× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 459.4 µs † | 411.5 µs | 1.116× † | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 2.9 µs | 5.8 µs | 0.493× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 5.0 µs | 9.7 µs | 0.517× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 10.1 µs | 13.9 µs | 0.724× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 17.1 µs | 20.2 µs | 0.846× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 35.3 µs | 47.8 µs | 0.739× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 116.4 µs | 118.1 µs | 0.986× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 4.6 µs | 6.6 µs | 0.701× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 11.9 µs | 17.1 µs | 0.698× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 25.9 µs | 32.2 µs | 0.803× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 40.4 µs | 52.8 µs | 0.766× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 158.6 µs | 188.8 µs | 0.840× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 804.7 µs | 1.024 ms | 0.786× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 25.1 µs | 30.9 µs | 0.811× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 53.6 µs | 75.5 µs | 0.709× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 84.6 µs | 139.6 µs | 0.606× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 148.7 µs | 217.6 µs | 0.683× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 470.7 µs | 798.0 µs | 0.590× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 1.910 ms | 3.731 ms | 0.512× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 87.4 µs | 119.5 µs | 0.731× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 193.9 µs | 294.8 µs | 0.658× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 431.3 µs | 750.9 µs | 0.574× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 591.7 µs | 899.3 µs | 0.658× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 1.975 ms | 3.242 ms | 0.609× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 11.483 ms | 14.892 ms | 0.771× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 25.6 ns | 46.8 ns | 0.548× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 26.8 ns | 49.6 ns | 0.540× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 24.2 ns | 56.7 ns | 0.426× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 26.9 ns | 46.6 ns | 0.578× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 27.2 ns | 58.3 ns | 0.467× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 24.2 ns | 134.8 ns | 0.179× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 15.2 ns | 33.5 ns | 0.454× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 18.1 ns | 34.4 ns | 0.527× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 17.6 ns | 34.6 ns | 0.509× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 21.6 ns | 42.0 ns | 0.515× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 26.7 ns | 44.5 ns | 0.601× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 38.4 ns | 143.5 ns | 0.267× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 2.0 µs | 2.4 µs | 0.822× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 4.0 µs | 5.0 µs | 0.805× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 7.6 µs | 8.1 µs | 0.936× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 12.0 µs | 14.0 µs | 0.862× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 46.7 µs | 42.2 µs | 1.108× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 126.7 µs | 174.0 µs | 0.728× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 2.4 µs | 3.3 µs | 0.733× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 4.8 µs | 6.1 µs | 0.790× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 8.3 µs | 12.2 µs | 0.679× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 13.4 µs | 17.6 µs | 0.760× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 38.9 µs | 48.7 µs | 0.798× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 145.6 µs | 195.4 µs | 0.745× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.3 µs | 3.5 µs | 0.652× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 5.4 µs | 6.4 µs | 0.845× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 9.7 µs | 10.0 µs | 0.969× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 14.6 µs | 18.7 µs | 0.780× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 39.5 µs | 51.0 µs | 0.775× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 138.7 µs | 212.0 µs | 0.654× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 2.1 µs | 2.9 µs | 0.730× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 4.2 µs | 5.8 µs | 0.724× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 7.8 µs | 10.4 µs | 0.749× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 12.3 µs | 18.2 µs | 0.677× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 34.9 µs | 53.3 µs | 0.656× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 136.0 µs | 197.4 µs | 0.689× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 2.5 µs | 3.9 µs | 0.636× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 5.1 µs | 7.1 µs | 0.718× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 8.2 µs | 12.4 µs | 0.660× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 15.9 µs | 19.9 µs | 0.802× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 40.5 µs | 50.5 µs | 0.802× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 145.4 µs | 191.2 µs | 0.760× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 2.6 µs | 3.6 µs | 0.724× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 5.1 µs | 6.3 µs | 0.813× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 9.3 µs | 13.3 µs | 0.702× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 13.9 µs | 18.4 µs | 0.758× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 43.3 µs | 61.6 µs | 0.702× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 134.3 µs | 219.8 µs | 0.611× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 828.9 ns | 1.1 µs | 0.758× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 955.6 ns | 1.1 µs | 0.885× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 1.3 µs | 1.4 µs | 0.933× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.5 µs | 2.0 µs | 0.790× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 3.1 µs | 4.0 µs | 0.762× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 8.1 µs | 9.5 µs | 0.854× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 28.9 µs | 113.0 µs | 0.256× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 66.7 µs | 284.3 µs | 0.235× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 117.1 µs | 587.0 µs | 0.199× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 219.8 µs | 1.057 ms | 0.208× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 737.1 µs | 4.627 ms | 0.159× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 3.161 ms | 25.389 ms | 0.125× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 24.9 µs | 111.4 µs | 0.223× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 55.4 µs | 266.5 µs | 0.208× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 93.1 µs | 487.7 µs | 0.191× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 166.7 µs | 972.8 µs | 0.171× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 583.6 µs | 4.718 ms | 0.124× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 2.956 ms | 21.106 ms | 0.140× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 47.5 ns | 293.0 ns | 0.162× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 43.6 ns | 509.8 ns | 0.085× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 54.1 ns | 1.1 µs | 0.050× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 50.3 ns | 1.3 µs | 0.038× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 61.2 ns | 4.3 µs | 0.014× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 64.7 ns | 10.4 µs | 0.006× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 13.9 µs | 18.3 µs | 0.762× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 23.2 µs | 42.1 µs | 0.552× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 40.6 µs | 71.7 µs | 0.566× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 79.2 µs | 114.4 µs | 0.693× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 326.0 µs | 553.1 µs | 0.589× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 1.440 ms | 2.001 ms | 0.720× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 13.2 µs | 27.8 µs † | 0.476× † | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 20.0 µs | 48.0 µs | 0.416× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 41.7 µs | 87.2 µs | 0.478× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 76.0 µs | 140.0 µs | 0.543× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 320.4 µs | 570.0 µs | 0.562× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.462 ms | 2.139 ms | 0.683× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.4 µs | 3.1 µs | 0.771× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 5.6 µs | 5.6 µs | 0.997× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 8.0 µs | 10.0 µs | 0.800× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 13.6 µs | 16.8 µs | 0.811× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 38.7 µs | 61.7 µs | 0.628× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 104.6 µs | 200.2 µs | 0.522× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 2.5 µs | 9.1 µs | 0.279× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 5.4 µs | 17.6 µs | 0.306× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 10.6 µs | 24.5 µs | 0.433× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 14.7 µs | 37.1 µs | 0.396× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 34.6 µs | 92.4 µs | 0.375× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 109.0 µs | 315.9 µs | 0.345× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 2.2 µs | 3.1 µs | 0.713× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 5.9 µs | 6.2 µs | 0.958× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 8.4 µs | 12.3 µs | 0.683× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 14.1 µs | 18.1 µs | 0.781× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 36.0 µs | 51.1 µs | 0.705× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 93.3 µs | 183.4 µs | 0.509× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 1.9 µs | 2.8 µs | 0.677× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 4.6 µs | 6.3 µs | 0.731× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 7.8 µs | 10.1 µs | 0.775× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 14.0 µs | 16.3 µs | 0.857× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 41.6 µs | 50.0 µs | 0.833× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 140.7 µs | 181.2 µs | 0.776× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 22.8 ns | 34.5 ns | 0.661× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 23.8 ns | 36.5 ns | 0.651× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 23.1 ns | 41.7 ns | 0.555× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 25.9 ns | 33.1 ns | 0.783× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 24.3 ns | 49.2 ns | 0.495× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 26.5 ns | 124.8 ns | 0.212× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 36.2 µs | 43.4 µs | 0.833× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 62.3 µs | 98.3 µs | 0.633× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 116.4 µs | 171.0 µs | 0.681× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 203.3 µs | 297.6 µs | 0.683× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 754.7 µs | 1.176 ms | 0.642× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.577 ms | 5.132 ms | 0.697× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 276.2 ns | 593.5 ns | 0.465× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 550.7 ns | 801.4 ns | 0.687× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 758.0 ns | 1.0 µs | 0.725× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.1 µs | 1.5 µs | 0.740× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.5 µs | 3.1 µs | 0.816× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 6.2 µs | 9.9 µs | 0.631× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 149.0 ns | 176.2 ns | 0.846× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 227.6 ns | 235.4 ns | 0.967× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 331.4 ns | 392.4 ns | 0.845× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 487.5 ns | 522.7 ns | 0.933× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 1.5 µs | 1.5 µs | 0.966× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 4.6 µs | 4.6 µs | 1.016× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 2.5 µs | 10.9 µs | 0.232× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 5.0 µs | 21.9 µs | 0.228× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 6.4 µs | 26.4 µs | 0.241× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 9.5 µs | 33.0 µs | 0.289× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 34.4 µs | 116.9 µs | 0.294× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 131.4 µs | 227.7 µs | 0.577× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 33.1 µs | 35.3 µs | 0.937× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 69.1 µs | 93.9 µs | 0.736× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 133.4 µs | 202.6 µs | 0.659× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 205.7 µs | 278.1 µs | 0.740× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 803.4 µs | 919.8 µs | 0.873× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 3.540 ms | 4.852 ms | 0.730× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 2.5 µs | 4.5 µs | 0.549× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 3.6 µs | 8.9 µs | 0.408× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 6.1 µs | 11.4 µs | 0.531× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 10.6 µs | 18.3 µs | 0.576× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 29.6 µs | 47.1 µs | 0.628× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 123.0 µs | 126.6 µs | 0.972× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 2.3 µs | 4.8 µs | 0.478× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 3.9 µs | 8.0 µs | 0.483× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 6.2 µs | 12.2 µs | 0.511× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 10.0 µs | 17.4 µs | 0.575× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 30.2 µs | 46.0 µs | 0.657× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 120.7 µs | 117.6 µs | 1.027× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 2.6 µs | 11.0 µs | 0.234× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 4.1 µs | 18.0 µs | 0.227× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 6.4 µs | 31.7 µs | 0.201× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 9.8 µs | 34.2 µs | 0.288× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 31.6 µs | 92.1 µs | 0.343× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 123.7 µs | 242.8 µs | 0.509× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 2.8 µs | 5.6 µs | 0.487× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 4.8 µs | 9.0 µs | 0.533× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 10.3 µs | 11.8 µs | 0.873× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 12.1 µs | 21.0 µs | 0.578× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 37.7 µs | 48.2 µs | 0.782× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 112.3 µs | 127.1 µs | 0.884× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 2.4 µs | 5.1 µs | 0.470× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 4.0 µs | 8.7 µs | 0.464× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 6.4 µs | 13.6 µs | 0.471× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 9.7 µs | 16.9 µs | 0.573× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 33.7 µs | 45.4 µs | 0.743× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 118.3 µs | 128.0 µs | 0.924× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 68.3 ns | 93.3 ns | 0.732× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 102.7 ns | 145.4 ns | 0.706× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 150.6 ns | 245.6 ns | 0.613× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 234.3 ns | 310.4 ns | 0.755× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 549.4 ns | 957.6 ns | 0.574× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 1.5 µs | 3.0 µs | 0.486× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 12.5 ns | 37.8 ns | 0.332× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 15.2 ns | 34.4 ns | 0.442× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 15.0 ns | 32.9 ns | 0.457× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 18.3 ns | 40.6 ns | 0.451× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 19.3 ns | 47.5 ns | 0.407× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 30.6 ns | 144.0 ns | 0.212× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 748.9 ns | 7.8 µs | 0.096× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 2.1 µs | 15.4 µs | 0.138× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 3.3 µs | 27.8 µs | 0.117× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 5.2 µs | 31.3 µs | 0.167× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 15.8 µs | 101.0 µs | 0.156× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 46.1 µs | 302.4 µs | 0.153× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 171.1 ns | 314.8 ns | 0.543× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 321.8 ns | 464.9 ns | 0.692× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 582.0 ns | 705.7 ns | 0.825× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 754.0 ns | 867.0 ns | 0.870× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 1.6 µs | 2.6 µs | 0.624× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 4.1 µs | 7.8 µs | 0.522× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 159.7 ns | 292.0 ns | 0.547× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 301.3 ns | 425.6 ns | 0.708× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 578.1 ns | 739.5 ns | 0.782× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 748.2 ns | 868.7 ns | 0.861× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 1.7 µs | 3.0 µs | 0.584× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 4.1 µs | 8.0 µs | 0.511× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 27.5 ns | 46.2 ns | 0.596× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 27.3 ns | 43.2 ns | 0.633× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 32.0 ns | 71.2 ns | 0.449× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 26.3 ns | 49.7 ns | 0.530× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 32.1 ns | 65.8 ns | 0.488× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 25.9 ns | 149.6 ns | 0.173× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 2.2 µs | 2.7 µs | 0.788× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 4.1 µs | 5.9 µs | 0.692× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 6.8 µs | 8.8 µs | 0.768× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 13.6 µs | 13.8 µs | 0.983× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 43.6 µs | 48.5 µs | 0.900× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 125.3 µs | 172.6 µs | 0.726× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 2.3 µs | 3.5 µs | 0.650× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 3.9 µs | 7.0 µs | 0.557× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 7.0 µs | 11.1 µs | 0.626× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 13.6 µs | 15.4 µs | 0.880× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 43.7 µs | 58.0 µs | 0.754× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 124.5 µs | 212.7 µs | 0.585× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 2.1 µs | 3.0 µs | 0.685× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 4.5 µs | 6.5 µs | 0.690× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 7.3 µs | 10.9 µs | 0.667× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 12.7 µs | 17.7 µs | 0.719× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 45.5 µs | 48.8 µs | 0.932× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 137.0 µs | 160.1 µs | 0.856× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 2.1 µs | 3.2 µs | 0.648× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 5.3 µs | 6.0 µs | 0.876× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 7.8 µs | 11.4 µs | 0.680× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 14.9 µs | 15.6 µs | 0.957× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 36.8 µs | 51.3 µs | 0.718× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 123.5 µs | 202.7 µs | 0.609× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 76.0 ns | 70.3 ns | 1.082× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 93.8 ns | 114.9 ns | 0.816× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 144.2 ns | 186.3 ns | 0.774× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 206.2 ns | 295.1 ns | 0.699× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 510.0 ns | 675.9 ns | 0.755× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.3 µs | 1.9 µs | 0.708× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 182.0 ns | 257.9 ns | 0.706× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 383.1 ns | 465.6 ns | 0.823× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 487.6 ns | 530.5 ns | 0.919× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 565.8 ns | 695.1 ns | 0.814× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 1.4 µs | 1.5 µs | 0.930× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 2.7 µs | 2.9 µs | 0.932× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 23.9 ns | 39.8 ns | 0.600× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 24.6 ns | 43.9 ns | 0.561× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 24.8 ns | 43.9 ns | 0.565× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 28.1 ns | 63.7 ns | 0.440× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 30.4 ns | 76.9 ns | 0.395× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 39.6 ns | 221.2 ns | 0.179× | 419 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 114.4 ns | 161.9 ns | 0.707× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 170.6 ns | 207.6 ns | 0.822× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 308.6 ns | 390.7 ns | 0.790× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 360.9 ns | 504.3 ns | 0.716× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 752.5 ns | 1.1 µs | 0.679× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 1.7 µs | 3.1 µs | 0.533× | 419 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 2.7 µs | 3.7 µs | 0.731× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 4.8 µs | 6.8 µs | 0.703× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 8.1 µs | 10.4 µs | 0.776× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 18.2 µs | 24.1 µs | 0.755× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 43.8 µs | 52.9 µs | 0.828× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 132.9 µs | 166.4 µs | 0.799× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 2.5 µs | 3.0 µs | 0.846× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 5.0 µs | 6.6 µs | 0.756× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 8.5 µs | 11.0 µs | 0.778× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 17.8 µs | 19.3 µs | 0.919× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 38.6 µs | 47.1 µs | 0.818× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 121.1 µs | 171.0 µs | 0.708× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 164.8 µs | 974.1 µs | 0.169× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 243.4 µs | 3.946 ms | 0.062× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 546.6 µs | 12.161 ms | 0.045× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 971.9 µs | 22.358 ms | 0.043× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 3.773 ms | 130.463 ms | 0.029× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 14.817 ms | 786.056 ms | 0.019× | 419 | 7/7 | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 13.6 µs | 65.5 µs | 0.208× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 22.4 µs | 90.6 µs | 0.248× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 28.1 µs | 116.4 µs | 0.241× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 41.9 µs | 83.2 µs | 0.504× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 109.8 µs | 208.3 µs | 0.527× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 388.1 µs | 470.8 µs | 0.824× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 11.4 µs | 53.8 µs | 0.212× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 17.5 µs | 73.7 µs | 0.237× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 28.7 µs | 96.3 µs | 0.298× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 43.2 µs | 66.8 µs | 0.647× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 102.0 µs | 302.4 µs | 0.337× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 413.0 µs | 419.0 µs | 0.986× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 102.6 ns | 140.2 ns | 0.732× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 116.6 ns | 159.0 ns | 0.733× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 114.0 ns | 148.3 ns | 0.769× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 112.8 ns | 166.1 ns | 0.679× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 102.3 ns | 326.2 ns | 0.314× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 153.6 ns | 596.0 ns | 0.258× | 419 | 7/7 | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 468.7 ns | 551.1 ns | 0.851× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 512.1 ns | 866.3 ns | 0.591× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 551.0 ns | 1.3 µs | 0.422× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 830.2 ns | 1.9 µs | 0.427× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.2 µs | 2.7 µs | 0.439× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.9 µs | 7.0 µs | 0.409× | 419 | 7/7 | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 9.9 µs | 73.7 µs | 0.134× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 22.2 µs | 98.2 µs | 0.226× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 28.2 µs | 124.2 µs | 0.227× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 40.7 µs | 166.3 µs | 0.245× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 117.5 µs | 365.7 µs | 0.321× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 413.6 µs | 568.9 µs | 0.727× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 11.0 µs | 43.6 µs | 0.251× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 23.2 µs | 88.4 µs | 0.262× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 31.7 µs | 101.5 µs | 0.312× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 51.3 µs | 149.4 µs | 0.343× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 142.8 µs | 489.0 µs | 0.292× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 405.4 µs | 1.103 ms | 0.368× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 11.1 µs | 48.2 µs | 0.229× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 18.4 µs | 85.2 µs | 0.216× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 24.7 µs | 93.6 µs | 0.264× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 37.7 µs | 134.7 µs | 0.280× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 110.5 µs | 401.8 µs | 0.275× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 446.5 µs | 1.062 ms | 0.420× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 9.0 µs | 45.7 µs | 0.196× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 17.7 µs | 73.2 µs | 0.242× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 21.5 µs | 112.3 µs | 0.192× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 32.6 µs | 134.5 µs | 0.242× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 104.9 µs | 323.7 µs | 0.324× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 388.9 µs | 993.2 µs | 0.392× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 56.9 ns | 89.1 ns | 0.639× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 60.4 ns | 73.6 ns | 0.822× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 62.2 ns | 74.7 ns | 0.833× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 59.5 ns | 92.4 ns | 0.644× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 64.7 ns | 187.1 ns | 0.346× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 76.6 ns | 384.2 ns | 0.199× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 5.1 µs | 18.8 µs | 0.270× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 9.3 µs | 15.4 µs | 0.607× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 14.3 µs | 25.1 µs | 0.569× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 21.7 µs | 35.6 µs | 0.610× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 62.8 µs | 104.5 µs | 0.601× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 214.0 µs | 438.6 µs | 0.488× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 5.5 µs | 8.2 µs | 0.670× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 9.6 µs | 14.0 µs | 0.686× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 14.9 µs | 22.5 µs | 0.662× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 23.7 µs | 86.1 µs | 0.276× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 71.4 µs | 84.1 µs | 0.848× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 208.6 µs | 328.8 µs | 0.634× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 744.1 ns | 5.9 µs | 0.126× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 775.2 ns | 10.2 µs | 0.076× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 964.4 ns | 15.7 µs | 0.061× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.2 µs | 21.7 µs | 0.055× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 4.8 µs | 42.6 µs | 0.113× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 12.0 µs † | 114.5 µs | 0.105× † | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 7.8 µs | 11.2 µs | 0.698× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 10.4 µs | 23.1 µs | 0.452× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 14.6 µs | 34.4 µs | 0.424× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 54.1 µs † | 79.1 µs | 0.684× † | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 56.5 µs | 176.4 µs | 0.320× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 137.5 µs | 708.9 µs | 0.194× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 965.9 ns | 1.8 µs | 0.535× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 1.0 µs | 2.1 µs | 0.474× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 1.3 µs | 2.5 µs | 0.522× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 1.7 µs | 3.0 µs | 0.567× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 2048 bits | 3.3 µs | 4.9 µs | 0.681× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 4096 bits | 9.7 µs | 12.7 µs | 0.765× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 10.3 µs | 25.1 µs | 0.408× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 14.3 µs | 40.6 µs | 0.353× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 25.4 µs | 60.5 µs | 0.420× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 38.3 µs | 81.2 µs | 0.472× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 115.4 µs | 211.4 µs | 0.546× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 344.0 µs | 868.5 µs | 0.396× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 8.3 µs | 18.0 µs | 0.462× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 13.8 µs | 31.4 µs | 0.439× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 37.5 µs † | 48.8 µs | 0.769× † | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 36.9 µs | 60.4 µs | 0.611× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 119.7 µs | 164.7 µs | 0.727× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 356.7 µs | 435.1 µs | 0.820× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 9.4 µs | 16.6 µs | 0.570× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 13.8 µs | 31.1 µs | 0.446× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 27.4 µs | 43.6 µs | 0.629× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 38.4 µs | 60.8 µs | 0.631× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 113.5 µs | 165.7 µs | 0.685× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 342.2 µs | 411.1 µs | 0.833× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 10.9 µs | 32.1 µs | 0.339× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 14.5 µs | 43.9 µs | 0.330× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 27.5 µs | 61.1 µs | 0.450× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 38.3 µs | 86.5 µs | 0.443× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 116.9 µs | 203.6 µs | 0.574× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 358.6 µs | 548.8 µs | 0.653× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 324.6 ns | 424.1 ns | 0.765× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 409.7 ns | 675.1 ns | 0.607× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 554.3 ns | 1.1 µs | 0.491× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 665.6 ns | 1.9 µs | 0.356× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.2 µs | 3.1 µs | 0.377× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.7 µs | 6.9 µs | 0.387× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 48.8 ns | 70.7 ns | 0.690× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 60.6 ns | 73.2 ns | 0.827× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 56.1 ns | 77.6 ns | 0.722× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 55.5 ns | 108.2 ns | 0.513× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 71.2 ns | 207.6 ns | 0.343× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 69.9 ns | 342.7 ns | 0.204× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 20.4 µs | 38.9 µs | 0.525× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 36.0 µs | 64.2 µs | 0.561× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 52.2 µs | 98.4 µs | 0.531× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 78.9 µs | 159.2 µs | 0.496× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 247.3 µs | 524.7 µs | 0.471× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 663.5 µs | 1.459 ms | 0.455× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 1.0 µs | 1.7 µs | 0.630× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 1.2 µs | 2.1 µs | 0.546× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 1.6 µs | 2.8 µs | 0.562× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 1.9 µs | 3.2 µs | 0.607× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 4.5 µs | 6.9 µs | 0.651× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 9.4 µs | 18.5 µs | 0.507× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 910.2 ns | 1.4 µs | 0.673× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 1.1 µs | 1.8 µs | 0.592× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 1.4 µs | 2.4 µs | 0.588× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 1.8 µs | 3.5 µs | 0.522× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 4.6 µs | 6.8 µs | 0.673× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 9.4 µs | 18.7 µs | 0.504× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 5.1 µs | 16.7 µs | 0.306× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 9.0 µs | 16.4 µs | 0.550× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 14.4 µs | 23.4 µs | 0.615× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 22.8 µs | 33.7 µs | 0.676× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 59.2 µs | 118.1 µs | 0.501× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 182.1 µs | 380.9 µs | 0.478× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 5.0 µs | 8.3 µs | 0.598× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 10.3 µs | 12.5 µs | 0.829× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 15.4 µs | 20.8 µs | 0.738× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 20.8 µs | 95.8 µs | 0.217× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 61.7 µs | 88.6 µs | 0.696× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 190.4 µs | 303.7 µs | 0.627× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 299.2 ns | 593.1 ns | 0.505× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 324.3 ns | 717.4 ns | 0.452× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 419.2 ns | 864.9 ns | 0.485× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 474.3 ns | 944.9 ns | 0.502× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 918.9 ns | 2.0 µs | 0.469× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 2.1 µs | 4.5 µs | 0.469× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.3 µs | 1.3 µs | 1.051× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 2.0 µs | 2.3 µs | 0.874× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 1.7 µs | 2.2 µs | 0.757× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 2.5 µs | 3.2 µs | 0.772× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 5.8 µs | 6.3 µs | 0.911× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 14.0 µs | 14.0 µs | 0.995× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 80.9 ns | 86.2 ns | 0.939× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 79.6 ns | 102.6 ns | 0.776× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 88.1 ns | 108.1 ns | 0.815× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 93.8 ns | 135.6 ns | 0.692× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 101.6 ns | 281.5 ns | 0.361× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 109.5 ns | 482.4 ns | 0.227× | 419 | 7/7 | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 514.7 ns | 606.7 ns | 0.848× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 527.7 ns | 798.0 ns | 0.661× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 553.0 ns | 1.2 µs | 0.449× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 786.1 ns | 1.9 µs | 0.406× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.3 µs | 3.0 µs | 0.447× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.4 µs | 6.8 µs | 0.491× | 419 | 7/7 | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 8.8 µs | 16.4 µs | 0.537× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 10.6 µs | 21.8 µs | 0.487× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 16.1 µs | 28.7 µs | 0.560× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 24.6 µs | 43.5 µs | 0.567× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 74.6 µs | 131.0 µs | 0.569× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 216.2 µs | 423.6 µs | 0.511× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 7.6 µs | 31.8 µs | 0.238× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 11.6 µs | 21.0 µs | 0.551× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 16.7 µs | 67.1 µs | 0.249× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 23.6 µs | 35.8 µs | 0.660× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 69.4 µs | 106.6 µs | 0.651× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 188.1 µs | 327.6 µs | 0.574× | 419 | 7/7 | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 16.3 ns | 34.6 ns | 0.471× | 419 | 7/7 | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 42.1 ns | 58.0 ns | 0.726× | 419 | 7/7 | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 65.9 ns | 65.7 ns | 1.003× | 419 | 7/7 | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 29.0 ns | 32.1 ns | 0.903× | 419 | 7/7 | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 50.6 ns | 72.2 ns | 0.702× | 419 | 7/7 | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 30.4 ns | 36.5 ns | 0.832× | 419 | 7/7 | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 36.4 ns | 37.2 ns | 0.980× | 419 | 7/7 | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 198.0 ns | 194.8 ns | 1.016× | 419 | 7/7 | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 141.8 ns | 235.8 ns | 0.601× | 419 | 7/7 | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 258.8 ns | 238.6 ns | 1.084× | 419 | 7/7 | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 230.7 ns | 264.4 ns | 0.873× | 419 | 7/7 | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 105.7 µs | 123.6 µs | 0.855× | 419 | 7/7 | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 3.7 µs | 5.5 µs | 0.681× | 419 | 7/7 | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.3 µs | 2.7 µs | 0.829× | 419 | 7/7 | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.7 µs | 3.4 µs | 0.804× | 419 | 7/7 | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 58.2 µs | 488.7 µs | 0.119× | 419 | 7/7 | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.7 µs | 3.4 µs | 0.789× | 419 | 7/7 | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 298.3 ns | 253.6 ns | 1.176× | 419 | 7/7 | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 154.6 ns | 193.9 ns | 0.797× | 419 | 7/7 | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 16.7 ns | 36.8 ns | 0.453× | 419 | 7/7 | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.770 ms | 4.037 ms | 0.934× | 419 | 7/7 | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 1.9 µs | 2.4 µs | 0.814× | 419 | 7/7 | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 1.9 µs | 2.9 µs | 0.647× | 419 | 7/7 | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 70.6 µs | 123.7 µs | 0.570× | 419 | 7/7 | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 37.1 ns | 47.2 ns | 0.785× | 419 | 7/7 | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 27.5 ns | 51.1 ns | 0.538× | 419 | 7/7 | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 181.2 ns | 231.9 ns | 0.781× | 419 | 7/7 | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 40.7 ns | 53.7 ns | 0.757× | 419 | 7/7 | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 58.8 ns | 85.1 ns | 0.690× | 419 | 7/7 | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 23.1 ns | 100.6 ns | 0.230× | 419 | 7/7 | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.0 µs | 4.3 µs | 0.683× | 419 | 7/7 | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.0 µs | 4.5 µs | 0.676× | 419 | 7/7 | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 4.5 µs | 6.1 µs | 0.745× | 419 | 7/7 | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 31.6 ns | 119.7 ns | 0.264× | 419 | 7/7 | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 5.7 µs † | 2.4 µs | 2.345× † | 419 | 7/7 | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 31.9 ns | 118.5 ns | 0.269× | 419 | 7/7 | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.6 µs | 3.5 µs | 0.732× | 419 | 7/7 | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.6 µs | 3.3 µs | 0.805× | 419 | 7/7 | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 276.2 ns | 406.0 ns | 0.680× | 419 | 7/7 | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.0 µs | 4.4 µs | 0.680× | 419 | 7/7 | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.1 µs | 4.9 µs | 0.637× | 419 | 7/7 | GMP 6.3.0; composition |

### Comparison run provenance

Each row above uses both timings from its stated run. Source fingerprints identify the builds measured; older observations remain historical evidence, not a claim about unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 419 | 2026-12-30T02:46:55.911Z | `314d5e700336b91c87b38529ca3b543270a9e06593cc2145aafa4c657dfef34c` | `e919559748412b9151f2c2c89b0d9a444edef9df950d358e227c1279a351b4fe` | `a854143d5cae91e2d611662b4e93e335e9226c471d28bfe2309338efb2c100f8` |

<!-- MARS-BENCHMARKS:END -->

For broader benchmark notes, see [`docs/benchmarks.md`](./benchmarks.md).

## API Reference

The following groups follow the declaration order in [`number-t.h`](../include/number-t.h).
Inputs are borrowed unless stated otherwise. Release owned numbers with `num_destroy()`,
MARS strings with `string_free()` and allocated C strings with `free()`. The header gives
each function's precise domain, branch, precision and failure contract.

### 1. Types and handle

| Type | Purpose |
| :--- | :--- |
| `number_t` | Owning numerical handle, passed and returned by value; treat its storage as opaque. |
| `num_display_t` | Presentation preference, separate from the stored numerical value. |
| `number_round_t` | Truncation, floor or ceiling policy for integer division. |
| `num_random_t` | Opaque reproducible integer generator. |
| `string_t` | MARS text type used by string conversions and formatting. |
| `num_scope_t` | Opaque temporary lifetime scope belonging to the calling thread. |
| `number_primality_t` | Proven-prime, composite or unresolved result. |
| `number_factor_t` | One owned prime and its positive multiplicity. |
| `number_factors_t` | Complete factorisation, released with `num_factors_free()`. |

See [Public Representation](#public-representation) for the handle's ownership boundary.

### 2. Construction, replacement and lifetime

`num_new()` creates exact zero. The typed constructors capture their supplied values;
`num_create_from_double()` and `num_create_from_cdouble()` use 53 bits, while their qfloat
counterparts use 106 bits. Use `num_new_with_prec_bits()` for a floating zero at an explicit
precision. [Parsing Policy](#parsing-policy) describes text literals.

| API | Use and result |
| :--- | :--- |
| `num_create_from_base(text, base)` | Parse a signed integer without surrounding whitespace, in radix 2–62. Letters are case-insensitive through radix 36; higher radices distinguish uppercase and lowercase. |
| `num_create_from_bytes(bytes, count, negative)` | Copy a big-endian unsigned magnitude and a separate sign into an exact integer. Leading zero bytes are accepted. |
| `num_create_from_parts(real, imaginary)` | Copy two independently represented real coordinates into an owning complex value. |
| `num_clone(value)` | Obtain independent ownership; shared immortal constants retain their identity. |
| `num_destroy(value)` | Release an owned value and clear its handle. |

Assignment alone does not create independent ownership. See [Ownership Model](#ownership-model)
and [Temporary Scopes](#temporary-scopes) for cloning, cleanup and `NUM_SCOPE()`.

`num_rand()` returns a uniform finite real in `[0,1)` at the default precision.
`num_rand_norm()` returns a standard normal real sample with mean zero and standard deviation one,
rounded at that precision. Rounding discretises the distribution; its finite-precision variance
need not be exactly one. Both use the automatically seeded per-thread stream. Neither API is a
cryptographic interface. See [Random values](#random-values) for the runnable uniform example.

#### `num_create_from_text()`

Parse the same numerical literals as `num_create_from_string()` from a borrowed MARS string,
including fractions, finite decimals and complex components. The result is owned; the input
is not retained. Invalid text returns an invalid handle.

```c
number_t num_create_from_text(const string_t *text);
```

#### `num_set_from_string()`

Replace a live or cleared owning destination using the ordinary numerical literal parser.
Return zero on success or minus one on failure, preserving the previous value on failure.

```c
int num_set_from_string(number_t *number, const char *text);
```

#### `num_set_from_text()`

Perform the same transactional replacement from a borrowed MARS string. The string is not
retained, and the return convention matches `num_set_from_string()`.

```c
int num_set_from_text(number_t *number, const string_t *text);
```

#### `num_scope_is_active()`

Return whether the calling thread has an active numerical lifetime scope. No scope is
created and no value is adopted by this query.

```c
bool num_scope_is_active(void);
```

### 3. Queries and comparisons

Classification, sign, component and comparison queries are grouped together. Use
`num_is_valid()` to distinguish a live value from a cleared handle. The [comparison rules](#comparisons)
explain ordered real comparisons and equality of complex coordinates. `num_real_part()` and
`num_imag_part()` return independently owned real values.

#### `num_is_exact()`

True for an exact integer or rational, or a complex value whose two components are exact.
Invalid values return false. Mathematical integrality is a separate property: an ordinary
floating value such as `3.0` can be integral without being an exact-arithmetic value.

```c
bool num_is_exact(const number_t number);
```

#### `num_is_integer()`

True for a mathematically integral finite value, including an integral floating value or a
complex value with an integral real component and zero imaginary component. The query does
not change the value's representation or precision.

```c
bool num_is_integer(const number_t number);
```

#### `num_is_finite()`

True when the value, including both complex components, is finite. Invalid values return false.

```c
bool num_is_finite(const number_t number);
```

#### `num_is_nan()`

True for an invalid handle or a value with a NaN component. A complex value can have NaN in
one component and infinity in the other, so this and `num_is_inf()` can both return true.

```c
bool num_is_nan(const number_t number);
```

#### `num_is_inf()`

True when either component is an infinity of either sign, even if the other component is NaN.
Invalid handles return false.

```c
bool num_is_inf(const number_t number);
```

#### `num_is_one()`

Test whether the numerical value is one without modifying it. Invalid input returns false.

```c
bool num_is_one(const number_t number);
```

#### `num_sign()`

Return minus one, zero or one for a real value; either signed zero gives zero. A non-real
value gives zero with `EDOM`. Use `num_sgn()` for a complex unit direction instead.

```c
int num_sign(const number_t number);
```

### 4. Arithmetic

The [core arithmetic and component table](#core-arithmetic-and-components) covers sums,
products, division, powers and scaling. Exact arithmetic retains exact results where defined.
Floating division follows its classified zero, infinity and NaN rules; exact division by zero
fails with `EDOM`.

| API | Use and result |
| :--- | :--- |
| `num_addmul(accumulator, left, right)` | Compute `accumulator + left*right`; exact inputs stay exact. Floating work is not promised a single fused rounding. |
| `num_submul(accumulator, left, right)` | Compute `accumulator - left*right` with the same precision and ownership rules. |
| `num_divmod_round(a, b, rounding, quotient, remainder)` | Divide integers using `NUMBER_TRUNCATE`, `NUMBER_FLOOR` or `NUMBER_CEILING`, preserving `a = quotient*b + remainder`. |
| `num_divexact(a, b)` | Return an integer quotient only when the non-zero divisor divides the dividend exactly. |

Integer division outputs must be distinct, initialised owning handles or cleared handles.
Successful calls replace and release preceding values; failure preserves the destinations.

#### `num_pow10()`

Return the exact power `10^exponent10`. Negative exponents produce exact fractions.
The result is owned and must be released with `num_destroy()` or a temporary scope.

```c
number_t num_pow10(int exponent10);
```

### 5. Number theory and integer operations

Integer operations include divisibility, GCD, modular arithmetic, residue symbols, roots,
primality, factors, exact sequences and bit operations. See the extended
[integer and number-theory reference](#exact-integer-and-number-theory-functions).
Primality is deterministic through 64 bits. Larger ordinary candidates pass
Baillie–PSW (base-two strong Miller–Rabin plus a strong Lucas–Selfridge test)
and one additional Miller–Rabin witness selected reproducibly from
`[3, (n-1)/2]`. A successful result is probable-prime evidence, not a proof;
`num_prove_prime()` retains `UNKNOWN` for unresolved larger candidates. The
bounded Mersenne family keeps its separate Lucas–Lehmer proof route.
Output handles must be initialised or already own valid values, and must be distinct where
several outputs are required. Failures preserve them; release successful numerical results
with `num_destroy()`.

| API | Use and result |
| :--- | :--- |
| `num_is_divisible(value, divisor)` | Test exact divisibility; a zero divisor divides only zero. |
| `num_is_congruent(left, right, modulus)` | Test congruence; zero modulus requests ordinary equality. |
| `num_kronecker(numerator, denominator)` | Return the generalised residue symbol, also admitting zero, negative and even denominators. |
| `num_jacobi(numerator, denominator)` | Return the Jacobi symbol for a positive odd denominator. |
| `num_legendre(numerator, prime)` | Return the Legendre symbol; the caller must supply a positive odd prime. |
| `num_remove_factor(value, factor, reduced, multiplicity)` | Remove every occurrence of a factor of magnitude greater than one from a non-zero integer, retaining its sign. |
| `num_iroot(value, degree)` | Return a truncated integer root. The degree must be positive, and negative values require an odd degree. |
| `num_irootrem(value, degree, root, remainder)` | Also return the exact difference `value - root^degree`. |
| `num_is_square(value)` | Test whether a non-negative integer is a perfect square. |
| `num_is_power(value)` | Test whether an integer is a perfect power with exponent greater than one. |
| `num_popcount(value)` | Count set bits; negative integers have infinitely many and report `SIZE_MAX`. |
| `num_hamdist(left, right)` | Count differing bits; differing signs report `SIZE_MAX`. |
| `num_scan_bit(value, start, set)` | Find a one or zero bit at or above `start`, using infinite sign extension. Report `SIZE_MAX` when no representable position exists. |
| `num_toggle_bit(value, index)` | Return an independent integer with the selected bit inverted. |
| `num_powmod_sec(base, exponent, modulus)` | Use the fixed-schedule modular-power interface with positive exponent and positive odd modulus. Its experimental security limitations are documented in the header. |

The residue-symbol calls return −1, 0 or 1; a failure also returns zero and sets `errno`.
Clear `errno` first when distinguishing a genuine zero symbol from an error.
Bit-count and bit-search functions also use `SIZE_MAX` for invalid input or an unrepresentable result.

#### Exact sequences

| API | Use and result |
| :--- | :--- |
| `num_multifactorial(n, step)` | Return the exact product `n*(n-step)*...`; the decrement must be positive. |
| `num_primorial(n)` | Return the exact product of all primes not exceeding `n`. |
| `num_fibonacci_pair(n, current, previous)` | Return `F(n)` and `F(n-1)` together; at zero the previous value is `F(-1)=1`. |
| `num_lucas(n)` | Return the exact Lucas number, with `L(0)=2` and `L(1)=1`. |
| `num_lucas_pair(n, current, previous)` | Return `L(n)` and `L(n-1)` together; at zero the previous value is `L(-1)=-1`. |

The sequence functions return owning exact integers. Paired functions return zero on success
and replace both initialised destinations, preserving them on failure.

#### `num_factors_free()`

Release a factorisation returned by `num_factors()`, including every owned prime and its
array of entries. A null pointer is harmless; individual entries must not be freed separately.

```c
void num_factors_free(number_factors_t *factors);
```

#### Reproducible integer streams

| API | Use and result |
| :--- | :--- |
| `num_random_new(seed)` | Create a reproducible, independently owned integer generator. |
| `num_random_free(random)` | Release that generator; a null pointer is allowed. |
| `num_random_bits(random, bits)` | Return a uniform owning integer in `[0, 2^bits)`. |
| `num_random_below(random, bound)` | Return a uniform owning integer below a positive integer bound. |
| `num_random_runs(random, bits)` | Return an owning integer with alternating random-length bit runs for stress testing; this distribution is deliberately non-uniform. |

Release generated numbers with `num_destroy()` and generators with `num_random_free()`.
Generator state may advance on failure. Use separate generators in different threads, or serialise
access to a shared generator. These reproducible streams are unsuitable for cryptography.

### 6. Precision and conversion

The [Precision Model](#precision-model) describes default and per-value budgets. Exact values
have no stored floating precision. Ordinary mixed arithmetic uses the greatest stored floating
precision, falling back to the default when all inputs are exact and a floating result is needed.

#### `num_get_effective_prec_bits()`

Return the stored precision of an inexact value, the current default for an exact value, or
zero for an invalid handle. This does not round the value or change the default.

```c
size_t num_get_effective_prec_bits(const number_t number);
```

#### `num_get_mantissa_bits()`

Return the significant-bit length of a floating value's odd unsigned significand, excluding
binary trailing zeros. This measures stored digits rather than precision capacity. Zero,
invalid and exact integer/rational inputs return zero; complex inputs inspect their real component.

```c
size_t num_get_mantissa_bits(const number_t number);
```

#### `num_get_mantissa_u64()`

Copy that non-zero unsigned significand when it fits in 64 bits. Return false and preserve
the output otherwise. The sign is queried separately.

```c
bool num_get_mantissa_u64(const number_t number, uint64_t *out);
```

#### Exact interchange and checked conversions

Failed checked conversions preserve their output arguments. The header documents individual
size and domain limits.

| API | Use and result |
| :--- | :--- |
| `num_to_long(value, output)` | Convert an integer exactly to a signed native long; return false if it does not fit. |
| `num_to_ulong(value, output)` | Convert an integer exactly to an unsigned native long; negative inputs fail. |
| `num_fits_integer(value, bits, is_signed)` | Test whether an integer fits the requested positive primitive width. |
| `num_to_double_exp(value, exponent)` | Return a signed binary mantissa and separate exponent for an exact integer or fraction. Integer mantissas truncate; fraction mantissas round to nearest even. |
| `num_to_bytes(value, bytes, capacity, used)` | Export a minimal big-endian magnitude; query its required length with a null buffer. Zero requires zero bytes. The sign is obtained separately. |
| `num_to_base(value, base)` | Return an allocated signed integer spelling in radix 2–62. |
| `num_to_c_string(value)` | Return allocated numerical C text. Integers and fractions retain exact ASCII spelling; floating and complex values use their numerical text presentation, including signed zero. |
| `num_to_string(value)` | Return an owned MARS string with native mathematical typography, including Unicode fractions. |

#### `num_to_double()`

Convert a real value to IEEE binary64 with nearest-even rounding, including a complex value
whose imaginary component is zero. Invalid or non-real values return `NAN` with `EINVAL` or
`EDOM`. Overflow produces signed infinity and underflow can produce signed zero. The source,
its precision, the default precision and the host rounding mode are preserved.

```c
double num_to_double(const number_t number);
```

#### `num_to_qfloat()`

Convert a real value to a nearest-leading-double and nearest exact-residual pair, including
real-valued complex storage. Non-real or invalid values return `QF_NAN`. The input and default
precision are preserved; values outside the scalar's range may overflow.

```c
qfloat_t num_to_qfloat(const number_t number);
```

The leading double and its separately rounded residual can retain a sparse low component more than
106 binary positions below the leading value. Give the source sufficient precision before doing the
arithmetic: the double constructor itself always captures at 53 bits.

```c
#include <stdio.h>

#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(256)) return 1;
    number_t one = num_create_from_double(1.0);
    if (!num_is_valid(one) || num_set_prec_bits(&one, 256)) return 1;
    number_t value = num_add(one, num_ldexp(one, -200));
    qfloat_t pair = num_to_qfloat(value);
    printf("hi=%a; lo=%a\n", pair.hi, pair.lo);
    return pair.hi != 1.0 || pair.lo != 0x1p-200;
}
```

```text
hi=0x1p+0; lo=0x1p-200
```

### 7. Elementary functions

See [Elementary, Trigonometric, and Hyperbolic Functions](#elementary-trigonometric-and-hyperbolic-functions)
for the circular, inverse, hyperbolic and root families. Circular angles use radians.
Rounding functions follow the root and norm functions in the header.

| API | Use and result |
| :--- | :--- |
| `num_expm1(value)` | Evaluate `exp(value)-1`, retaining small non-zero inputs. |
| `num_exp2(value)` | Evaluate the base-two exponential. |
| `num_exp10(value)` | Evaluate the base-ten exponential. |
| `num_log1p(value)` | Evaluate `log(1+value)`, retaining small inputs and principal complex branches. |
| `num_log2(value)` | Evaluate the principal base-two logarithm. |

Elementary results follow their source's effective precision, domain and failure rules.
Named-angle identities can retain exact results; ordinary rounded values do not acquire those identities.

### 8. Special functions

The header keeps each mathematical family together, including selected inverse branches and
paired evaluations. Its current domain and accuracy limits apply to the native implementation.

| Family | Entry points and further reading |
| :--- | :--- |
| Gamma and beta | `num_gamma`, `num_lgamma`, their selected inverses, incomplete gamma and beta densities; see [Special Functions](#special-functions) and [Incomplete gamma precision](#incomplete-gamma-precision). |
| Digamma and derivatives | `num_digamma`, `num_trigamma`, `num_tetragamma`, `num_polygamma` and selected inverses. |
| Gaussian and probability | `num_erf`, `num_erfc`, their inverses, `num_normal_cdf`, `num_normal_pdf` and log-density variants. |
| Exponential integrals | `num_Ei`, `num_E1`, `num_Li` and their selected inverses. |
| Zeta and Lerch | `num_zeta`, `num_zetap`, `num_zeta_pair`, indexed preimages, Hurwitz variants and `num_lerch_phi`. |
| Polylogarithm and Clausen | `num_polylog`, `num_polylog1`, `num_dilog`, selected inverses, `num_legendre_chi` and [Clausen functions](#clausen-functions). |
| Lambert | `num_lambert_W0`, `num_lambert_Wm1`, `num_lambert_Wn`, `num_productlog` and the MARS-defined `num_lambert_S`. |
| Cylindrical and hypergeometric | Bessel, Struve, Lommel, `num_hypergeometric_pFq`, Appell and Lauricella functions. |
| Polynomials and profiles | Chebyshev, Hermite and harmonic polynomials, with step and pulse profiles; see [Signal functions](#signal-functions). |

### 9. Formatting and scanning

Presentation queries, `num_to_dms()`, printf-style helpers and the typed adapters follow the
mathematical functions. See [Formatting](#formatting), [Result-display categories](#result-display-categories)
and [Angle presentation](#angle-presentation).

`fmt_arg_number()` captures a borrowed value for `FMT()`; keep it alive and unchanged while
rendering. `fmt_scan_adapter_number()` returns a borrowed read-only adapter, selected by
`SCAN(value)`. Initialise scan destinations to cleared handles or valid unique owners;
successful scans replace their values, while parse failures preserve them.

#### `num_sprintf_text()`

Return owned MARS text using the Number printf-style conversions. Numerical arguments are
borrowed by value, never consumed. Release the result with `string_free()`; failures return null.

```c
string_t *num_sprintf_text(const char *fmt, ...);
```

#### `num_vsprintf_text()`

The `va_list` form of `num_sprintf_text()`, with the same conversion and ownership rules.
Use `va_copy()` if the argument list must remain available after formatting.

```c
string_t *num_vsprintf_text(const char *fmt, va_list ap);
```

### 10. Constants

The final header group contains shared immortal constants, their names, lookup functions and
owned precision snapshots. See [Physical immortal constants](#physical-immortal-constants)
for defined physical values and units.

| API | Use and result |
| :--- | :--- |
| `num_pi()` | Return the shared immortal `NUM_PI` identity. |
| `num_e()` | Return the shared immortal `NUM_E` identity. |
| `num_is_immortal(value)` | Identify shared constants; destroying a local alias is harmless. Never mutate a global constant directly. |
| `num_const(value)` | Obtain an owned snapshot at the current default precision. |
| `num_const_prec(value, bits)` | Obtain an owned snapshot at an explicit binary precision. |
| `num_const_prec_digits(value, digits)` | Obtain an owned snapshot using a decimal digit budget. |

Release snapshots with `num_destroy()`. Increasing the precision of a named floating snapshot
regenerates its mathematical digits; widening an ordinary rounded value does not recover discarded
information. Shared exact constants can produce rounded snapshots when their ratio does not fit the
requested budget. The shared constant remains exact; ordinary exact inputs remain exact.

#### `num_constant_name()`

Return the canonical name of a shared constant or named floating snapshot, or null for an
unnamed or invalid value. The returned text has static lifetime and must not be freed or modified.

```c
const char *num_constant_name(number_t value);
```

#### `num_constant_value()`

Look up a canonical constant name and write its shared handle into a fresh output slot.
Return true on success; an unknown name or invalid argument returns false with `EINVAL`
and preserves the output. The name is borrowed and not retained.

```c
bool num_constant_value(const char *text, number_t *out);
```

#### `num_constant_value_text()`

Perform the same lookup from a borrowed MARS string. Embedded NUL bytes are invalid;
ownership, output preservation and return conventions match `num_constant_value()`.

```c
bool num_constant_value_text(const string_t *text, number_t *out);
```


## Chebyshev and Hermite polynomials

| API | Family |
| :--- | :--- |
| `num_chebyshev_Tn` | First-kind Chebyshev, $T_0=1$, $T_1=x$ |
| `num_chebyshev_Un` | Second-kind Chebyshev, $U_0=1$, $U_1=2x$ |
| `num_hermite_Hn` | Physicists' Hermite, $H_0=1$, $H_1=2x$ |

These APIs take the degree followed by the argument. Degrees must be real,
non-negative integers no larger than INT_MAX; invalid degrees return NaN.
Ordinary number arithmetic preserves exact values and the chosen precision.
The existing harmonic-polynomial API is unchanged. See the
[expression naming table](expression.md#chebyshev-and-hermite-polynomials)
for `Tn`, `Un` and the distinct script-H Hermite notation.

README example:

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t value = num_hermite_Hn(num_create_from_long(3), NUM_TWO);
    fmt_print("Hermite H3(2) = {value}\n", FMT(value));
    return 0;
}
```

Output:

```text
Hermite H3(2) = 40
```

## Physical immortal constants

These `number_t` globals are exact, process-lifetime scalar definitions, alongside
the mathematical immortals. They carry no dimensions; use
[quantity_t](quantity.md#shared-constants-and-selected-precision) to attach units.

| Constant | Exact SI value | Unit |
| --- | --- | --- |
| `NUM_SPEED_OF_LIGHT` | 299792458 | m/s |
| `NUM_ELEMENTARY_CHARGE` | 1.602176634 × 10⁻¹⁹ | C (A s) |
| `NUM_PLANCK` | 6.62607015 × 10⁻³⁴ | J s |
| `NUM_BOLTZMANN` | 1.380649 × 10⁻²³ | J/K |
| `NUM_AVOGADRO` | 6.02214076 × 10²³ | mol⁻¹ |
| `NUM_STANDARD_GRAVITY` | 9.80665 | m/s² |
| `NUM_ASTRONOMICAL_UNIT` | 149597870700 | m |
| `NUM_JULIAN_YEAR` | 31557600 | s |

The first five follow the [BIPM defining constants](https://www.bipm.org/en/measurement-units/si-defining-constants).
Standard gravity is the [NIST conventional acceleration](https://physics.nist.gov/cgi-bin/cuu/Value?gn),
not a prediction of local gravity. Astronomical units and Julian years follow
the [IAU conventions](https://iauarchive.eso.org/public/themes/measuring/).
No measured constant is presented as having unlimited physical accuracy.

Copies can be passed to `num_destroy()` safely. Never pass the global objects
themselves to mutating APIs. Exact definitions survive precision changes and
the existing numeric shutdown/reinitialisation lifecycle. They are C API names,
not new mathematical parser aliases; this avoids ambiguous symbols such as c,
e and h.

`num_const()` materialises at the current precision. Integers and rationals
within its size budget stay exact; larger fractions become rounded numeric
values. `num_const_prec()` applies the explicitly requested precision and
rational budget independently of the default. The immortal source is unchanged.

`num_get_fraction_parts(value, &numerator, &denominator)` extracts independently
owned exact integer components without applying the floating-point budget.
It accepts exact integers and rationals, with a positive denominator; inexact,
complex or invalid input fails without changing the outputs. Initialise both
outputs and pass distinct addresses. Release them with `num_destroy()`.

README example: retrieve the elementary charge's exact ratio even at 53 bits.

```c
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"

int main(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(53);
    number_t numerator = {0}, denominator = {0};
    bool ok = num_get_fraction_parts(NUM_ELEMENTARY_CHARGE, &numerator, &denominator);
    if (!ok)
        return 1;
    string_t *top = num_to_string(numerator), *bottom = num_to_string(denominator);
    fmt_print("elementary charge: {top}/{bottom} C\n", FMT(top), FMT(bottom));
    if (!top || !bottom || strcmp(string_c_str(top), "801088317") ||
        strcmp(string_c_str(bottom), "5000000000000000000000000000"))
        return 1;
    string_free(top);
    string_free(bottom);
    num_destroy(&numerator);
    num_destroy(&denominator);
    num_set_default_prec_bits(saved);
    return 0;
}
```

Output:

```text
elementary charge: 801088317/5000000000000000000000000000 C
```

## Bounded Mersenne prime search

This README example searches exponents from 2 to 2203, finding the first 16
Mersenne primes. The bound keeps the corresponding sequential memory test
manageable; it is not a limit of the number API.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void)
{
    number_t two = num_create_from_long(2);
    number_t one = num_create_from_long(1);
    unsigned found = 0u;

    for (unsigned p = 2u; p <= 2203u; ++p) {
        number_t exponent = num_create_from_long((long)p);
        if (num_is_prime(exponent)) {
            number_t mersenne_base = num_pow_int(two, (int)p);
            number_t mersenne = num_sub(mersenne_base, one);
            if (num_is_prime(mersenne)) {
                if ((found % 4u) == 3u)
                    fmt_print("M_{p:<4d} is prime\n", FMT(p));
                else
                    fmt_print("M_{p:<4d} is prime    ", FMT(p));
                found++;
            }
            num_destroy(&mersenne);
            num_destroy(&mersenne_base);
        }
        num_destroy(&exponent);
    }
    num_destroy(&two);
    num_destroy(&one);
    return 0;
}
```

Output:

```text
M_2    is prime    M_3    is prime    M_5    is prime    M_7    is prime
M_13   is prime    M_17   is prime    M_19   is prime    M_31   is prime
M_61   is prime    M_89   is prime    M_107  is prime    M_127  is prime
M_521  is prime    M_607  is prime    M_1279 is prime    M_2203 is prime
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

/* Keep benchmark fraction digits readable without wrapping math in raw HTML. */
body td > .katex:has(.mfrac) {
    display: inline-block;
    font-size: 1em;
    margin: 0.6em 0;
}
</style>

Spreadsheet cell format masks are also accepted by typed interpolation. Exact integers,
floating-point values and native low components retain their stored precision in decimal
and scientific fields; rational fields use a guarded decimal coefficient.
Positive/negative/zero/text sections, conditions, ANSI colours, percentages,
scaling, fractions and numeric date serials follow the
[format module's documented conventions](format.md#spreadsheet-cell-format-masks).
Non-real complex values require the ordinary native presentations.

[Counted placeholders](format.md#counted-placeholders-and-global-precision) avoid spelling long precision masks.
`0.0(128)#(32)` supplies 128 mandatory and 32 optional fractional positions; named counts are read per render.
The final `#(*)` run uses the current global numerical precision, including for values created at a higher precision.
Changing `num_set_default_prec_bits()` or `num_set_default_prec_digits()` updates that display budget without
altering existing values or requiring compiled templates to be rebuilt.


## Legendre and Jacobi approximations with complex coefficients

This example computes two degree-39 orthogonal projections of
$f(x)=1/(2-x)+i/(3-x)$ on $[-1,1]$: Legendre with weight 1 and Jacobi
$P_n^{(1,1)}$ with weight $1-x^2$. These are genuine weighted projection coefficients,
not interpolation at sample points. See the [orthogonal-series conventions](https://dlmf.nist.gov/18.18.i).

For $a>1$, define $Q_n(a)=\frac12\int_{-1}^{1}P_n(t)/(a-t)\,dt$. The initial values and recurrence are

$\quad\begin{array}{l}\displaystyle Q_0(a)=\frac12\log\frac{a+1}{a-1},\quad Q_1(a)=aQ_0(a)-1,\quad Q_{n+1}(a)=\frac{(2n+1)aQ_n(a)-nQ_{n-1}(a)}{n+1}.\end{array}$

The Legendre coefficients are $\ell_n=(2n+1)(Q_n(2)+iQ_n(3))$.
Using $P_n^{(1,1)}=2P'_{n+1}/(n+2)$ and integrating the weighted projection by parts gives

$\quad\begin{array}{l}\displaystyle j_n=\frac{2n+3}{2}\left(Q_n(2)-2Q_{n+1}(2) +i\bigl(Q_n(3)-3Q_{n+1}(3)\bigr)\right).\end{array}$

Forward recurrence for $Q_n$ amplifies errors because this solution decays while its independent
companion grows. The programme therefore generates these 40 coefficients at 80 decimal digits,
then converts them once to double-double components for repeated evaluation. This precision is
chosen for these degrees and arguments; it is not a general-purpose high-order $Q_n$ algorithm.
The previous default precision in bits is restored on every exit. Coefficients involving logarithms
are numerical, rather than exact fractions.

Both bases use one forward recurrence per query, costing $O(N)$ operations. The Jacobi recurrence is

$\quad\begin{array}{l}\displaystyle P_{n+1}^{(1,1)}(x)=\frac{(n+2)(2n+3)}{(n+1)(n+3)}xP_n^{(1,1)}(x) -\frac{n+2}{n+3}P_{n-1}^{(1,1)}(x),\end{array}$

with $P_0^{(1,1)}=1$, $P_1^{(1,1)}=2x$. The two evaluators require at least two coefficients.
Only the first six coefficient pairs are printed; all 40 are used. Each projection must achieve
absolute complex error below $10^{-18}$ at all 513 checked points, including the endpoints.
The reported maxima are sampled errors, not rigorous bounds between points.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"
#include "qcomplex-t.h"

static bool second_kind(number_t *q, size_t count, long a)
{
    number_t ratio = num_create_from_frac(a + 1, a - 1);
    number_t logarithm = num_log(ratio);
    q[0] = num_mul(logarithm, NUM_HALF);
    num_destroy(&logarithm);
    num_destroy(&ratio);
    number_t product = num_mul_long(q[0], a);
    q[1] = num_sub(product, NUM_ONE);
    num_destroy(&product);
    for (size_t n = 1; n + 1 < count; ++n) {
        number_t first = num_mul_long(q[n], (2 * (long)n + 1) * a);
        number_t second = num_mul_long(q[n - 1], (long)n);
        number_t difference = num_sub(first, second);
        number_t divisor = num_create_from_long((long)n + 1);
        q[n + 1] = num_div(difference, divisor);
        num_destroy(&divisor);
        num_destroy(&difference);
        num_destroy(&second);
        num_destroy(&first);
    }
    return num_is_finite(q[count - 1]);
}

static qfloat_t jacobi_coefficient(const number_t *q, size_t n, long a)
{
    number_t next = num_mul_long(q[n + 1], a);
    number_t difference = num_sub(q[n], next);
    number_t factor = num_create_from_frac(2 * (long)n + 3, 2);
    number_t result = num_mul(difference, factor);
    qfloat_t value = num_to_qfloat(result);
    num_destroy(&result);
    num_destroy(&factor);
    num_destroy(&difference);
    num_destroy(&next);
    return value;
}

static void projection_values(const qcomplex_t *legendre, const qcomplex_t *jacobi, size_t count,
                              qfloat_t x, qcomplex_t *lp, qcomplex_t *jp)
{
    qfloat_t lprev = QF_ONE, lcur = x, jprev = QF_ONE, jcur = qf_mul_double(x, 2.0);
    *lp = qc_add(legendre[0], qc_mul(legendre[1], qc_make(lcur, QF_ZERO)));
    *jp = qc_add(jacobi[0], qc_mul(jacobi[1], qc_make(jcur, QF_ZERO)));
    for (size_t k = 2; k < count; ++k) {
        qfloat_t degree = qf_from_double((double)k);
        qfloat_t ln = qf_div(qf_sub(qf_mul_double(qf_mul(x, lcur), 2.0 * (double)k - 1.0),
                                    qf_mul_double(lprev, (double)k - 1.0)), degree);
        qfloat_t ja = qf_div(qf_from_double(((double)k + 1.0) * (2.0 * (double)k + 1.0)),
                            qf_from_double((double)k * ((double)k + 2.0)));
        qfloat_t jb = qf_div(qf_add_double(degree, 1.0), qf_add_double(degree, 2.0));
        qfloat_t jn = qf_sub(qf_mul(ja, qf_mul(x, jcur)), qf_mul(jb, jprev));
        *lp = qc_add(*lp, qc_mul(legendre[k], qc_make(ln, QF_ZERO)));
        *jp = qc_add(*jp, qc_mul(jacobi[k], qc_make(jn, QF_ZERO)));
        lprev = lcur;
        lcur = ln;
        jprev = jcur;
        jcur = jn;
    }
}

int main(void)
{
    enum { TERMS = 40 };
    size_t previous_precision = num_get_default_prec_bits();
    number_t q2[TERMS + 1], q3[TERMS + 1];
    for (size_t k = 0; k <= TERMS; ++k)
        q2[k] = q3[k] = NUM_ZERO;
    qcomplex_t legendre[TERMS], jacobi[TERMS];
    int status = 1;
    if (num_set_default_prec_digits(80) != 0 || !second_kind(q2, TERMS + 1, 2) ||
        !second_kind(q3, TERMS + 1, 3))
        goto done;
    if (fmt_print("f(x)=1/(2-x)+i/(3-x); 40 terms on [-1, 1]\nFirst 6 Legendre and Jacobi(1,1) coefficients\n") < 0)
        goto done;
    for (size_t n = 0; n < TERMS; ++n) {
        number_t real = num_mul_long(q2[n], 2 * (long)n + 1);
        number_t imaginary = num_mul_long(q3[n], 2 * (long)n + 1);
        legendre[n] = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
        num_destroy(&real);
        num_destroy(&imaginary);
        jacobi[n] = qc_make(jacobi_coefficient(q2, n, 2), jacobi_coefficient(q3, n, 3));
        if (n < 6 && fmt_print("n={n}: L={l:.12e}; J={j:.12e}\n",
                              FMT(n), FMT(l, legendre[n]), FMT(j, jacobi[n])) < 0)
            goto done;
    }
    qfloat_t legendre_error = QF_ZERO, jacobi_error = QF_ZERO;
    for (size_t k = 0; k <= 512; ++k) {
        qfloat_t x = qf_from_double(-1.0 + (double)k / 256.0);
        qcomplex_t lp, jp;
        projection_values(legendre, jacobi, TERMS, x, &lp, &jp);
        qcomplex_t actual = qc_make(qf_div(QF_ONE, qf_sub(QF_TWO, x)),
                                   qf_div(QF_ONE, qf_sub(qf_from_double(3.0), x)));
        qfloat_t le = qc_abs(qc_sub(lp, actual)), je = qc_abs(qc_sub(jp, actual));
        if (qf_isnan(le) || qf_isinf(le) || qf_isnan(je) || qf_isinf(je))
            goto done;
        if (qf_gt(le, legendre_error))
            legendre_error = le;
        if (qf_gt(je, jacobi_error))
            jacobi_error = je;
        if (k % 128 == 0 && fmt_print("x={x:+.1f}: Legendre={lp:.16f}; Jacobi={jp:.16f}\n",
                                     FMT(x), FMT(lp), FMT(jp)) < 0)
            goto done;
    }
    status = qf_gt(legendre_error, qf_from_double(1e-18)) || qf_gt(jacobi_error, qf_from_double(1e-18)) ||
             fmt_print("Largest errors on 513 points: Legendre={legendre_error:.3e}; Jacobi={jacobi_error:.3e}\n"
                       "Accuracy target for each: 1e-18\n", FMT(legendre_error), FMT(jacobi_error)) < 0;
done:
    for (size_t k = 0; k <= TERMS; ++k) {
        num_destroy(&q2[k]);
        num_destroy(&q3[k]);
    }
    if (num_set_default_prec_bits(previous_precision) != 0)
        status = 1;
    return status;
}
```

Output:

```text
f(x)=1/(2-x)+i/(3-x); 40 terms on [-1, 1]
First 6 Legendre and Jacobi(1,1) coefficients
n=0: L=5.493061443341e-01 + 3.465735902800e-01i; J=5.281223504968e-01 + 3.411169166403e-01i
n=1: L=2.958368660043e-01 + 1.191623125198e-01i; J=1.406117524838e-01 + 5.837687480246e-02i
n=2: L=1.059189691865e-01 + 2.728336819822e-02i; J=4.004543601136e-02 + 1.066838753684e-02i
n=3: L=3.409784241919e-02 + 5.619980134607e-03i; J=1.147035907061e-02 + 1.959366110748e-03i
n=4: L=1.044968248458e-02 + 1.102318840999e-03i; J=3.273173183015e-03 + 3.583595910870e-04i
n=5: L=3.112743890897e-03 + 2.101864670900e-04i; J=9.291133114710e-04 + 6.518094742259e-05i
x=-1.0: Legendre=0.3333333333333333 + 0.2500000000000000i; Jacobi=0.3333333333333333 + 0.2500000000000000i
x=-0.5: Legendre=0.4000000000000000 + 0.2857142857142857i; Jacobi=0.4000000000000000 + 0.2857142857142857i
x=+0.0: Legendre=0.5000000000000000 + 0.3333333333333333i; Jacobi=0.5000000000000000 + 0.3333333333333333i
x=+0.5: Legendre=0.6666666666666667 + 0.4000000000000000i; Jacobi=0.6666666666666667 + 0.4000000000000000i
x=+1.0: Legendre=1.0000000000000000 + 0.5000000000000000i; Jacobi=1.0000000000000000 + 0.5000000000000000i
Largest errors on 513 points: Legendre=1.136e-22; Jacobi=1.133e-21
Accuracy target for each: 1e-18
```

## Random values

`number_t num_rand(void)` returns an owned multiprecision real in `[0, 1)` at
`num_get_default_prec_bits()`. For precision `p`, it samples uniformly from `k/2^p`, where `0 <= k < 2^p`.
All `p` bits are captured without a double or qfloat intermediate. Each thread has an automatically
seeded stream, which is reseeded after a process fork; this is not a cryptographic interface.
Set the default precision in bits or decimal digits before drawing. Changing it affects subsequent draws,
while existing values keep their precision. Release the result with `num_destroy()` or an active numeric scope.

No manual seeding is required, and `srand()` does not control this source. An unsupported precision, source
initialisation failure or payload allocation failure returns an invalid value. The usual number-module rules
for shared ownership and process-wide precision apply; do not change the default precision concurrently with draws.
Sampling creates a concrete value immediately and has no symbolic derivative, integral or sum rule.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    num_set_default_prec_bits(256);
    number_t value = num_rand();
    size_t precision = num_get_prec_bits(value);
    bool valid = num_is_finite(value) && num_ge(value, NUM_ZERO) && num_lt(value, NUM_ONE);
    fmt_print("Precision: {precision} bits; sample in [0, 1): {status}\n",
              FMT(precision), FMT(status, valid ? "yes" : "no"));
    num_destroy(&value);
    return !valid || precision != 256;
}
```

Output:

```text
Precision: 256 bits; sample in [0, 1): yes
```
