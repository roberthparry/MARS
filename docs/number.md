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
The selected complex zeta, zeta-derivative, Hurwitz, sinc and dilogarithm inverses
support result precisions through 8192 bits, including both complex components.
The forward Hurwitz functions support up to 16384 bits.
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

The ordinal magnitude must fit a positive C `int`. Current finite resources limit imaginary heights to 1048576,
the right search boundary to 64, indexed target precision to 8192 bits, and contour observations to two million.
For zero targets at larger ordinals, the Riemann–von Mangoldt formula counts every nontrivial zero below
each proposed height. A continuous horizontal argument of zeta and a bounded Stirling expansion of
log-gamma establish the count; an asymptotic height only proposes a bracket. Two endpoint counts must
differ by exactly one before refinement. This does not assume the Riemann hypothesis: an off-line zero
would have a reflected partner and prevent that acceptance. Nonzero targets retain full rectangle counts.
Once the global counts isolate a single zero, bounded Hardy-Z signs narrow its bracket without repeating
the full argument count. Above height 65536, contour work uses a short Riemann–Siegel expansion with
four correction orders and an explicit asymptotic remainder. Cauchy sampling handles the correction
function's removable half-integer points. Ambiguous term boundaries retain the Euler–Maclaurin fallback.
Result digits still come from independently widened native multiprecision Euler–Maclaurin work; its
shorter high-height finite sums retain the original analytic remainder and final agreement checks.
Coarse zero brackets use a bounded cache; significant digits are recomputed for each request.
The [large-index benchmark controls](benchmarks.md#large-indexed-zeta-at-100-digits) cover ordinal 500000
at 100 digits, including native API, calculator and Lab value checks.
The finite height, scratch and computation budgets can still reject a mathematically valid ordinal.
Unresolved boundary roots (including the target −1/2 at s = 0), height ties,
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

Complex inverse Ei, E1 and Li also increase Newton precision in stages planned
backwards from the complete working budget. Original target coordinates are
recaptured at each stage. The final stage must still establish the branch domain,
residual enclosure and both component roundings before publishing a result. Real
inverse polygamma includes its surplus bits inside the same backwards precision
schedule, avoiding a redundant near-final stage.

Real and complex q-digamma can exchange their absolutely convergent double sum
when `abs(q^z) < abs(q)`, so successive numerators decay by `q^z` instead of `q`.
Late terms use decreasing contribution precision while the accumulator keeps the
complete working precision. The complex budget accounts for the smaller nonzero
output coordinate; a zero coordinate retains full work until a usable scale
appears. Geometric tail checks, original pole offsets, reciprocal-base handling
and independently wider final agreement remain required. Mixed exact and ordinary
inputs use the greatest stored operand precision; the process default applies
when all operands are exact. At base one, ordinary digamma supplies the limit for
both real and complex arguments.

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

The general F₁/Lauricella coefficient ring and the four-state F₂/F₃/F₄ recurrence
also shorten late-state precision from 1024 working bits. Their contribution
norms include propagated numerical errors, while the accumulator retains its full
budget. Each operation contributes its actual rounding allowance to the existing
absolute error radius. The defining-series tail and final coordinate checks
remain independent of this precision choice; failure still requires wider work.

At 1024 through 8192 bits, bounded Appell inputs close to small rational
coordinates can use a local expansion. Exact word factors evaluate the rational
centre, while a 256-bit central difference supplies a correction from every
original binary coordinate. Cauchy bounds cover the derivative approximation,
source capture and second-order remainder before the final component endpoint
checks. The centre must have a common denominator at most 256, parameter
one-norms at most four and lower real parts at least 3/2, with a radius-1/64
analytic neighbourhood inside the defining-series domain. F1 also requires a
positive integer centre difference c-a of at most three. Named parameters,
unsupported centres and ambiguous component rounding retain ordinary work.
This path recomputes its numerical value and correction for every request.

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
At 2048–16384 working bits, positive-real-part complex recurrence sums for orders
zero through three use sixteen-factor rising polynomials. Exact integer coefficients
and reusable argument powers provide normalised derivatives; Newton's identities
recover the reciprocal power sums with one reciprocal per block. The 128 working
guard bits cover polynomial and low-order identity cancellation. Real operands
share the zero-imaginary kernel from 3072 output bits, preserving cheaper ordinary
real division below that threshold. Other orders, precisions and left-half-plane
arguments retain individual recurrence shifts. The complex work window includes
the surplus precision required by 8192-bit inverse results. Its shorter reciprocal
prefix balances block evaluation against the contribution-scaled Horner tail,
avoiding repeated long block polynomials at each Newton correction. The original
reciprocal-count, tail-remainder and rounding-interior bounds still decide acceptance.
Real output from 3072 through 8192 bits retains its separately chosen shift target.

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

Use `make -j1 bench-db ARGS='run'` to measure the public `number_t` API and its
independent reference comparisons. Use `make -j1 bench-db ARGS='update-docs'` to
publish the stored results in this guide and the [benchmark guide](benchmarks.md).
Each generated table identifies its run, machine, precision, operands and timing
protocol. Argument preparation and validation take place outside the timed calls.

## Benchmark Coverage

The catalogue covers arithmetic, elementary and special functions at **53 bits**
and **256, 512, 768, 1024, 2048, 4096 and 8192 bits**, alongside unrestricted exact
integer and fraction cases. Standalone qfloat and qcomplex profiles use approximately
**106 bits** and have their own [qfloat](qfloat.md#benchmark-coverage) and
[qcomplex](qcomplex.md#benchmark-coverage) tables.

The dated investigations below retain the implementation and protocol measured in
each pass. Their historical before/after values are not current estimates. The
[native optimisation audit](#native-number-performance-audit-31-december-2026) and
[independent library comparisons](#independent-library-comparisons)
distinguish the complete sweep from focused confirmations against the **1.01×**
elapsed-time target. See the [benchmark guide](benchmarks.md#persistent-mathematical-benchmarks)
for filters, interruption recovery and retained timing samples.

The unrestricted integer cases use 512–1215-bit operands, including a 521-bit prime,
and cover ordinary arithmetic as well as integer-specific functions. The unrestricted
fraction cases time exact rational arithmetic on large numerators and denominators.
Both profiles parse their operands before timing and reject any inexact result.
Factorial, Fibonacci and partition indices remain ordinary integers because those
APIs accept counts; their exact results exceed native integer sizes.

### Historical cold and changing-input timings at 4096 bits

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

### Historical cold and changing-input update at 4096 bits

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

### Historical complex error-function timings at 4096 bits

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

### Historical hypergeometric timings at 4096 bits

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

### Historical cylindrical and Lommel timings at 4096 bits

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

### Uncompared special-function timings

The floating point real and floating point complex tables below include the
532-case refresh in runs **620–621**, covering 38 candidate operations at all seven
precisions. At 8192 bits, complex inverse E1/Ei/Li now take 58–69 ms, q-digamma
takes 91 ms real and 466 ms complex, and the unit-circle Lambert workload takes
157–158 ms. Appell and Lauricella also improve, while several cases remain above
100 ms. The [benchmark guide](benchmarks.md#uncompared-functions-above-100-ms)
records before/after measurements, numerical verification, timing flags and the
complete remaining list. The three 31-sample confirmations in **622–623** replace
their matching table cells; earlier flagged observations remain in the database.

Appell runs **629–630** subsequently refresh all seven columns for F1–F4.
At 8192 bits their complex medians are **52.192, 86.075, 114.250 and 92.150 ms**,
respectively, compared with **617.223, 530.360, 776.878 and 709.022 ms** before
the bounded local correction. Their real counterparts take **20.839, 29.829,
39.146 and 22.388 ms**. Independent widened MPC comparisons include the full
8192-bit complex inputs, last-place variations, tiny components and all four
host rounding modes. The [benchmark update](benchmarks.md#appell-high-precision-update)
records the qualification bounds and retained timing warnings. Two 31-sample
F3 confirmations in **631–632** replace the corresponding 256- and 8192-bit cells.

### Real zeta timings

High-ordinal preimage counting retains centre uncertainty separately from its
input-disk radius and takes the tighter of the original disk, derivative-integral
and quadratic Taylor enclosures for the finite Euler–Maclaurin expression. The
uniform analytic tail and winding-number acceptance checks remain in force.
The initial height uses the requested ordinal as a search hint while the count
still covers the entire region from the real axis. An unresolved initial contour
retries the original height sequence. This removes the calculator timeout for
target zero and ordinal 175 at a 320-bit display precision with its 32 working
guard bits; the ten-second deadline is unchanged. See the
[calculator-precision measurements](benchmarks.md#indexed-zeta-at-calculator-precision).

The earlier real zeta measurements are superseded by the 31-sample confirmations
in runs **624–625**. All 56 real and complex cases passed at the seven precisions
without timing flags. At 8192 bits, real `zetainv`, `zetainvn`, `zetap` and
`zetapinv` take **32.847, 44.614, 9.344 and 106.499 ms** respectively. These
confirm the existing optimisations and are faster than their complex-profile
measurements in the same confirmation. The indexed zero workload returns a
complex result in both profiles. See the [before/after comparison](benchmarks.md#real-zeta-confirmation)
and the complete timing tables below for the actual inputs and all precisions.

### MARS-defined Lambert sum timings

The generated [complete-catalogue tables](#full-catalogue-warm-protocol) below
record the current warm measurements, including **8192-bit** cases. These are timings for the explicitly
[defined Lambert sum](expression.md#mars-defined-lambert-sum), not for Lambert W.
The infinite workload uses `(a,q,z,r,s,N) = (0.5,0.25,1.25,1,-1,inf)`;
the finite workload uses `(-1,0.7,1,1,-1,1000)`. Complex profiles add `0.125i`
to each of the first three arguments. The constant-base workload uses
`(-1,1,1,1,-1,1000)`, with complex profiles perturbing only `a` and `z`, so
that `q` remains exactly one. The unit-circle workload constructs
`q = exp(2i*x)` from real `x = 0.001`, then takes the real component of
`lambert_S(-1,q,1,1,-1,1000)`. Both of its backend columns evaluate that
complex-base calculation; their labels distinguish the phase representation.
The finite Lambert calculation also supports 8192-bit results. A rounded complex
base can lie slightly off the unit circle; any resulting small imaginary component
is retained rather than assumed to be zero.
Finite order-minus-one sections with ordinary stored coordinates, amplitude plus
or minus one, integer starting exponent and a separated phase arc can propagate
the squared-norm defect independently of the Cartesian powers. The initial defect
uses exact significand products; its recurrence preserves the small radial scale.
The rational polylogarithm then computes the small imaginary result directly.
Denominator checks and independently wider final agreement remain mandatory;
exact rational and named sources retain the general evaluator. This path does
not assume that a rounded exponential has unit norm.
For the fixed-precision workloads, see the generated [qfloat](qfloat.md#benchmark-coverage)
and [qcomplex](qcomplex.md#benchmark-coverage) tables. Keeping these values in the
generated tables ensures that later documentation refreshes update every precision consistently.

Historical matched cold runs **272** and **274** used seven samples per case, each forked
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

### Native Number performance audit, 31 December 2026

The paired optimisation confirmations covered **738 Number cases**, including the new **8192-bit** profiles.
All matched their independent references and fell within the **1.01× elapsed-time limit**; the highest
recorded ratio in that cohort was **1.003×**. Runs **443–457** cover the complete directly comparable Number set on the
Intel N95, pinned to CPU 3, using the existing warm protocol. Most pairs use **31 samples**; focused
confirmations use **63 or 101**, and the expensive 8192-bit zeta comparison uses the catalogue's usual
**seven samples**. This qualifies the recorded operands and precisions on this machine. The generated
complete-catalogue tables below show the subsequent refresh, including functions that depend on the
changed arithmetic and elementary functions; its seven-sample observations remain separate from these
larger confirmation cohorts.

The earlier full run **423** recorded 28 timing misses across these Number and standalone fixed-precision
profiles. Representative changes are below; ratios are **MARS time / reference time**, with lower values
favouring MARS. Complete timings, reference versions, sample counts and build provenance follow in the
generated comparison tables.

| Operation | Reference | Precision | Run 423 | Optimised ratio | Confirmation run |
|---|---|---:|---:|---:|---:|
| Inverse hyperbolic sine | MPFR | 8192 bits | 2.176× | 0.960× | 444 |
| Inverse hyperbolic cosine | MPFR | 8192 bits | 1.980× | 0.864× | 444 |
| Beta | MPFR | 8192 bits | 1.820× | 0.967× | 444 |
| Inverse sine | MPFR | 8192 bits | 1.737× | 0.950× | 444 |
| Inverse cosine | MPFR | 8192 bits | 1.670× | 0.826× | 444 |
| Complex power | MPC | 8192 bits | 1.672× | 0.502× | 446 |
| Complex inverse hyperbolic cosine | MPC | 8192 bits | 1.532× | 0.818× | 446 |
| Complex square root | MPC | 512 bits | 1.416× | 0.909× | 446 |
| Bessel J | MPFR | 8192 bits | 1.255× | 0.904× | 444 |

Two further 8192-bit misses in run **444** were corrected: cube root fell from **1.065× to 0.858×**,
and base-two exponential from **1.114× to 0.548×**, in run **445**. The same pass measured base-ten
exponential at **0.379×**. Three smaller misses did not persist in the **101-sample** confirmations:
256-bit complex square root measured **0.781×**, complex subtraction **0.857×**, and exact modulus **0.961×**.

One older warning remains attached to 4096-bit complex division: **11.6 µs**, or **0.100× MPC**, in run
**455**, compared with **15.2 µs** in run **423**. It already carried a warning in run **397**. The observation
and flag remain recorded and excluded from accepted baseline statistics. Other earlier timing misses,
warnings and the 31-sample zeta reference timeout also remain in history; its seven-sample confirmation
in run **449** matched and completed within the existing timeout.

Ordinary regressions passed **13,764 Number cases** and **6,905 qfloat cases**. Independent stored boundary
answers include precisions through **16384 bits**, all four host rounding modes, adjacent dispatch widths,
extreme exponents and principal complex cube roots of negative reals. Standalone qfloat cube root improved
from **1.846× to 0.444× MPFR**. The **34 existing standalone qfloat/qcomplex strict-rounding mismatches**
remain outside the Number timing qualification and are still shown explicitly in their comparison tables.

### Native Number performance audit, 27 December 2026

The paired observations recorded on 27 December for **647 native cases** were within the **1.01×** limit; the highest ratio was **1.0072×**. The comparison combines the 101-sample sweep in run **397**, focused 101-sample confirmations in runs **398, 400–401 and 406–408**, and seven-sample zeta confirmation in run **405**. **19 pairs retain timing-outlier flags**. Their observations remain visible and are excluded from accepted baseline statistics; flags and thresholds have been preserved. These historical measurements qualify the recorded cases on this machine and include several successive confirmation cohorts.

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

These historical focused measurements superseded the matching arithmetic timings in full-catalogue
run **389**. They cover rational squares, real and complex integer powers,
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

### Zeta and Hurwitz confirmation, 31 December 2026

The current native paths retain bounded coefficient generations rather than complete
answers. Riemann value-only work omits log-weighted derivative storage; derivative and
paired requests can share the wider generation. Cartesian Hurwitz endpoints use the
same exponent-polynomial coefficients with a sector-bounded, contribution-scaled Horner
tail. Inverse corrections avoid nested public forward refinement and reuse a rounded
predictor only after branch selection, recapturing the original target at higher work
precision before final agreement. See the [benchmark guide](benchmarks.md#complex-zeta-and-inverse-work)
for the relationship to FLINT's algorithms and the continually refreshed timing tables.
Real continuation germs now receive an explicit floating precision for ordinary short
seeds, including exact integers; near-one germs retain their original exact-distance
policy. Precision-partitioned coefficient sets preserve final-stage work across repeated
calls, and indexed refinement waits for a short correction before widening its budget.
Large Horner stages at integral real endpoints use exact word division; short stages retain
the fused product-sum. Shared Bernoulli
work chooses between exact recovery and an enclosed finite formula using the requested
budget and coefficient order, avoiding an unnecessarily large exact fraction for a finite
tail coefficient. Explicit exact-coefficient requests retain their exact rational result.
The original remainder and rounding checks continue to govern acceptance.
Final complex confirmations **589–595** passed at all seven precisions with 31 samples
and no timing flags. Short Horner stages retain fused evaluation after a reproduced
768-bit real-zeta slowdown; run **588** recorded 126.3 µs and matched MPFR. That run and
**598–603** matched MPFR at all seven real precisions. The complete catalogue tables
retain their published coverage snapshot, with the final filtered observations merged
after retention expired its database anchor; see the benchmark guide for provenance and
the separate warm, cold and changing-input results.

Runs **607–613** subsequently refreshed nine complex Gamma-derivative and inverse
workloads at all seven precisions, with 31 samples each and no timing flags. At 8192
bits, `tetragammainv` measured 256.974 ms, `zetainv` 72.504 ms and `zetainvn`
45.427 ms. The polygamma work window now includes inverse guard bits, and a shorter
blocked recurrence balances the Horner tail. Full-precision composition, independent
forward fixtures and 1024-bit inverse roundings passed; the separate 8192-bit legacy
inverse-oracle comparison was stopped for cost. The benchmark guide records the
complete validation scope and the cold and changing-input observations from runs
**614–615**.

Runs **478–479** checked 196 real and complex workloads across 256, 512, 768, 1024,
2048, 4096 and 8192 bits, with seven timed samples per case. All passed without
numerical failures or timeouts. Runs **480–481** confirmed 56 affected workloads
with 31 samples, including Lerch and the initially flagged complex zeta timings;
none retained a benchmark slowdown flag. Earlier timings and flags remain recorded.
Runs **482–486** also refreshed the three fixed-precision profiles, with 31-sample
confirmations for their two initial timing flags; neither flag reproduced.

Runs **487–493** then checked the six complex inverse families at all seven precisions,
refreshing the main catalogue cells after each completed precision batch. All 42 cases
passed, alongside 269 inverse-function accuracy checks. These further **8192-bit complex,
warm-call** comparisons use run 479 before and run 493 after, with seven samples per case:

| Operation | Before | After | New/previous |
|---|---:|---:|---:|
| `zetainv(2+0.125i)` | 4.321 s | 3.230 s | 0.747× |
| `zetapinv(-1+0.125i)` | 5.907 s | 5.448 s | 0.922× |
| `invzetah_s(1+0.125i, 1.5)` | 5.190 s | 3.478 s | 0.670× |
| `invzetah_a(1+0.125i, 2)` | 2.246 s | 1.859 s | 0.828× |

The initially flagged 512-bit complex `invsinc` timing did not reproduce in the
31-sample confirmation in run **494**, which measured **4.456 ms**. That confirmation
also rechecked `diloginv`; both passed without timing flags. Earlier flags remain stored.

The following **8192-bit real, warm-call** comparisons use the same operands as
the catalogue. Before is full run 458; after is run 478. The ratio is new elapsed
time divided by previous elapsed time, rather than a comparison with an external library.

| Operation | Before | After | New/previous |
|---|---:|---:|---:|
| `zatahp(2.3, 1.4)` | 1.951 s | 26.507 ms | 0.014× |
| `zatahp(-4, 0.75)` | 888.673 ms | 17.877 ms | 0.020× |
| `zeta(2.345)` | 101.429 ms | 101.984 ms | 1.005× |
| `zeta_pair(2.345)` | 137.192 ms | 128.440 ms | 0.936× |
| `zetah(2.3, 1.4)` | 2.007 s | 12.413 ms | 0.006× |
| `zetainv(2)` | 1.752 s | 1.169 s | 0.667× |
| `zetainvn(0, 1)` | 6.639 s | 5.260 s | 0.792× |
| `zetap(2.345)` | 133.348 ms | 130.970 ms | 0.982× |
| `zetapinv(-1)` | 4.379 s | 2.354 s | 0.538× |

At the same precision, complex Hurwitz zeta fell from **5.646 s to 337.958 ms**,
and its order derivative from **5.973 s to 710.547 ms**. The complex catalogue
adds `0.125i` to permitted arguments. The 31-sample complex Riemann zeta
confirmation measured **236.340 ms**, against **248.920 ms** in full run 458.

These are repeated-call timings. In a separate fresh-process public-API probe,
real `zetah(2.3, 1.4)` took **9.193 s before and 7.786 s after** on its first call;
later calls took approximately **2.0 s before and 13 ms after**. Initialisation
and changing operands therefore need separate measurements; the large warm-call
improvements must not be interpreted as equivalent first-call speedups.

All seven direct MPFR Riemann zeta comparisons matched their reference results;
the 8192-bit elapsed-time ratio was **0.019× MPFR**. Those measurements do not
establish ratios for Hurwitz zeta or the inverse functions, which have no direct
MPFR/MPC comparison in this catalogue. A stored independent MPC finite-sum fixture,
generated at 8704 and 8960 working bits, also matched both Lerch coordinates exactly
at 8192 output bits. Ordinary tests use the stored fixture without an oracle dependency.

### Full catalogue, warm protocol

Catalogue coverage comes from the latest full run. Timing cells and independent-library
comparisons include later completed observations from the same environment, with unchanged
operands required for timing-cell replacements and paired provenance for reference comparisons.
See the [performance audit](#native-number-performance-audit-31-december-2026) for the current qualification.

The complete refresh in run **458** measured **3914 cases** sequentially on CPU **3**, using seven warm
samples and a **120-second per-case deadline**. It recorded **3040 native passes**, **874 unsupported
cases**, and no native failures or timeouts. Independent comparisons recorded **782 matches** and the
same **34 standalone qfloat/qcomplex rounding mismatches**; no reference failed or timed out.

The sixteen Number timing misses in that short sweep received **31-sample confirmations** in runs
**459–467**; all matched and fell within **1.01×**. Sixteen further newly flagged native slowdowns were
checked in runs **468–476**, without reproducing their flags. The comparison tables include these later
observations; newer compatible observations also update the corresponding catalogue timing cells.
Earlier observations, warnings and mismatch diagnostics
remain recorded and are not replaced in the stored history.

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
Benchmark run **458**, 2026-12-31T16:27:32.809Z (UTC).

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

### number / double precision

| Operation | Inputs | 53 bits |
|---|---|---:|
| E1 | 2.345678 | 1.3 µs |
| Ei | 2.345678 | 4.8 µs |
| Li | 2.345 | 1.6 µs |
| abs | 0.7 | 11.7 ns |
| acos | 0.7 | 1.2 µs |
| acosec | 2.345 | 1.4 µs |
| acosech | 0.7 | 970.1 ns |
| acosh | 2.345 | 859.9 ns |
| acot | 0.7 | 1.3 µs |
| acoth | 2.345 | 1.3 µs |
| add | 0.7, 0.7 | 25.5 ns |
| add_long | 17, 3 | 223.2 ns |
| addmul | 0.7, 0.7, 0.7 | 45.4 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 31.0 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 459.5 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 688.3 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 290.2 µs |
| arccovercos | 0.5 | 1.4 µs |
| arccoversin | 0.5 | 1.4 µs |
| archacovercos | 0.5 | 529.3 ns |
| archacoversin | 0.5 | 527.8 ns |
| archavercos | 0.5 | 1.3 µs |
| archaversin | 0.5 | 1.3 µs |
| arcvercos | 0.5 | 1.4 µs |
| arcversin | 0.5 | 1.4 µs |
| arg | 0.7 | 280.3 ns |
| asec | 2.345 | 1.4 µs |
| asech | 0.7 | 1.5 µs |
| asin | 0.7 | 1.2 µs |
| asinh | 0.7 | 827.5 ns |
| atan | 0.7 | 1.2 µs |
| atan2 | 0.5, -0.75 | 1.2 µs |
| atanh | 0.7 | 943.9 ns |
| bessel_I | 2, 0.7 | 1.3 µs |
| bessel_J | 2, 0.7 | 1.5 µs |
| bessel_K | 2, 0.7 | 8.2 µs |
| bessel_Y | 2, 0.7 | 10.4 µs |
| beta | 2.3, 4.5 | 33.2 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 8.2 µs |
| binomial | 5, 2 | 1.3 µs |
| ceil | 0.7 | 27.1 ns |
| chebyshev_Tn | 2, 0.7 | 882.5 ns |
| chebyshev_Un | 2, 0.7 | 717.0 ns |
| circ | 0.7 | 20.9 ns |
| clausen | 3, 0.7 | 7.1 µs |
| clausen2 | 0.7 | 3.3 µs |
| clausen2inv | 0.5 | 37.3 µs |
| conj | 0.7 | 6.1 ns |
| cos | 0.7 | 493.3 ns |
| cosec | 0.7 | 591.9 ns |
| cosech | 0.7 | 601.7 ns |
| cosh | 0.7 | 490.7 ns |
| cot | 0.7 | 845.2 ns |
| coth | 0.7 | 829.1 ns |
| covercos | 0.7 | 547.6 ns |
| coversin | 0.7 | 561.5 ns |
| cubrt | 0.7 | 256.6 ns |
| digamma | 2.345 | 2.2 µs |
| digammainv | 1 | 95.4 µs |
| dilog | 0.7 | 3.1 µs |
| diloginv | 0.5 | 16.0 µs |
| div | 0.7, 0.7 | 28.4 ns |
| erf | 0.7 | 220.0 ns |
| erfc | 0.7 | 224.7 ns |
| erfcinv | 0.5 | 244.7 ns |
| erfinv | 0.5 | 243.0 ns |
| exp | 1.23456789 | 714.2 ns |
| exp10 | 0.7 | 965.9 ns |
| exp2 | 0.7 | 906.5 ns |
| expm1 | 0.7 | 211.1 ns |
| factorialinv | 2 | 20.7 µs |
| floor | 0.7 | 30.9 ns |
| gamma | 2.345 | 3.7 µs |
| gammainc_P | 2.3, 1.4 | 6.3 µs |
| gammainc_Q | 2.3, 1.4 | 6.2 µs |
| gammainc_lower | 2.3, 1.4 | 4.1 µs |
| gammainc_upper | 2.3, 1.4 | 6.8 µs |
| gammainv | 9.5 | 22.7 µs |
| gammainv_m1 | 2 | 31.3 µs |
| hacovercos | 0.7 | 638.5 ns |
| hacoversin | 0.7 | 595.5 ns |
| harmonic_poly | 2, 0.7 | 1.2 µs |
| havercos | 0.7 | 685.7 ns |
| haversin | 0.7 | 683.8 ns |
| hermite_Hn | 2, 0.7 | 804.6 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 4.0 µs |
| hypot | 0.7, 1.2 | 170.3 ns |
| imag_part | 0.7 | 6.2 ns |
| inv | 0.7 | 24.6 ns |
| invE1 | 0.25 | 30.8 µs |
| invEi | 1 | 23.1 µs |
| invLi | 1 | 35.9 µs |
| invsinc | 0.5 | 11.9 µs |
| invzetah_a | 1, 2 | 230.2 µs |
| invzetah_s | 1, 1.5 | 2.319 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 10.1 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.4 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 66.5 µs |
| lambert_S (unit-circle base) | 0.001 | 3.316 ms |
| lambert_W0 | 0.7 | 4.2 µs |
| lambert_Wm1 | -0.2 | 4.4 µs |
| lambert_Wn | 1, 0.7 | 12.9 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 199.2 µs |
| ldexp | 1.23456789, 3 | 78.5 ns |
| legendre_chi | 2, 0.7 | 73.5 µs |
| lerch_phi | 0.3, 2, 1.4 | 21.5 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 26.1 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 32.8 µs |
| lg | 2.345678 | 1.1 µs |
| lgamma | 2.345 | 2.2 µs |
| lgammainv | 1 | 23.6 µs |
| lgammainv_m1 | 1 | 30.2 µs |
| ln | 2.345678 | 531.4 ns |
| log | 2.345678 | 586.3 ns |
| log10 | 2.345678 | 1.2 µs |
| log1p | 0.7 | 1.4 µs |
| log2 | 2.345678 | 1.3 µs |
| logbeta | 2.3, 4.5 | 10.8 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 8.3 µs |
| lommel_S | 0.5, 0.7, 1.2 | 11.1 µs |
| mul | 0.7, 0.7 | 38.0 ns |
| mul_long | 17, 3 | 282.0 ns |
| mul_pow10 | 1.23456789, 3 | 81.5 ns |
| neg | 0.7 | 15.0 ns |
| normal_cdf | 0.7 | 69.2 ns |
| normal_logpdf | 0.7 | 20.7 ns |
| normal_logpdfinv | -2 | 99.8 ns |
| normal_pdf | 0.7 | 36.5 ns |
| normal_pdfinv | 0.125 | 1.2 µs |
| polygamma | 3, 2.345 | 2.9 µs |
| polylog | 2, 0.7 | 3.1 µs |
| polylog1 | 0.7 | 1.2 µs |
| polylog1inv | 0.5 | 264.4 ns |
| pow | 1.23456789, 3.5 | 510.2 ns |
| pow10 | 3 | 59.4 ns |
| pow_int | 1.23456789, 3 | 145.6 ns |
| pow_integer | 1.23456789, 3 | 127.9 ns |
| productlog | 0.7 | 4.6 µs |
| qdigamma | 0.5, 2.3 | 8.4 µs |
| real_part | 0.7 | 7.3 ns |
| rect | 0.7 | 26.4 ns |
| root | 1.2345, 3 | 439.9 ns |
| round | 0.7 | 38.4 ns |
| roundn | 1.23456789, 3 | 252.8 ns |
| rounds | 1.23456789, 3 | 423.6 ns |
| sec | 0.7 | 624.1 ns |
| sech | 0.7 | 650.1 ns |
| sgn | 0.7 | 20.8 ns |
| sin | 0.567 | 480.5 ns |
| sinc | 0.7 | 3.3 µs |
| sincos | 0.7 | 720.5 ns |
| sinh | 0.7 | 436.6 ns |
| sinhcosh | 0.7 | 741.8 ns |
| sqr | 0.7 | 21.1 ns |
| sqrt | 1.23456789 | 21.4 ns |
| step | 0.7 | 18.5 ns |
| struve_H | 2, 0.7 | 3.1 µs |
| struve_L | 2, 0.7 | 3.3 µs |
| sub | 0.7, 0.7 | 16.4 ns |
| submul | 0.7, 0.7, 0.7 | 52.0 ns |
| tan | 0.7 | 1.1 µs |
| tanh | 0.7 | 640.3 ns |
| tetragamma | 2.345 | 1.4 µs |
| tetragammainv | -1 | 88.0 µs |
| tri | 0.7 | 108.7 ns |
| trigamma | 2.345 | 1.2 µs |
| trigammainv | 1 | 111.3 µs |
| vercos | 0.7 | 714.9 ns |
| versin | 0.7 | 658.7 ns |
| zatahp | 2.3, 1.4 | 26.6 µs |
| zatahp (integer order) | -4, 0.75 | 32.7 µs |
| zeta | 2.345 | 58.0 µs |
| zeta_pair | 2.345 | 106.3 µs |
| zetah | 2.3, 1.4 | 19.1 µs |
| zetainv | 2 | 1.231 ms |
| zetainvn | 0, 1 | 2.341 ms |
| zetap | 2.345 | 77.7 µs |
| zetapinv | -1 | 4.423 ms |

### Floating point real

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits | 8192 bits |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 16.6 µs | 39.7 µs | 79.0 µs | 133.0 µs | 453.2 µs | 2.362 ms | 11.737 ms |
| Ei | 2.345678 | 15.6 µs | 36.7 µs | 63.9 µs | 126.2 µs | 467.3 µs | 2.329 ms | 9.896 ms |
| Li | 2.345 | 17.3 µs | 39.1 µs | 80.8 µs | 134.7 µs | 442.8 µs | 2.297 ms | 10.953 ms |
| abs | 0.7 | 17.8 ns | 17.2 ns | 20.6 ns | 19.9 ns | 21.5 ns | 44.7 ns | 79.9 ns |
| acos | 0.7 | 7.9 µs | 13.4 µs | 18.5 µs | 28.4 µs | 72.5 µs | 261.2 µs | 1.060 ms |
| acosec | 2.345 | 5.8 µs | 9.8 µs | 15.9 µs | 26.1 µs | 73.3 µs | 231.9 µs | 1.016 ms |
| acosech | 0.7 | 3.8 µs | 8.0 µs | 11.1 µs | 18.4 µs | 40.2 µs | 142.0 µs | 480.8 µs |
| acosh | 2.345 | 3.3 µs | 6.8 µs | 12.7 µs | 17.6 µs | 41.1 µs | 134.8 µs | 462.9 µs |
| acot | 0.7 | 4.1 µs | 10.4 µs | 12.7 µs | 20.5 µs | 71.7 µs | 235.0 µs | 993.0 µs |
| acoth | 2.345 | 3.9 µs | 6.8 µs | 14.4 µs | 12.3 µs | 40.7 µs | 141.5 µs | 464.9 µs |
| add | 0.7, 0.7 | 38.1 ns | 29.7 ns | 36.0 ns | 34.4 ns | 43.5 ns | 70.4 ns | 122.3 ns |
| add_long | 17, 3 | 281.8 ns | 254.2 ns | 263.9 ns | 606.5 ns | 355.5 ns | 262.2 ns | 262.8 ns |
| addmul | 0.7, 0.7, 0.7 | 127.6 ns | 199.4 ns | 306.2 ns | 493.7 ns | 1.0 µs | 1.7 µs | 4.4 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 94.8 µs | 210.1 µs | 377.8 µs | 857.3 µs | 1.856 ms | 6.109 ms | 20.839 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.419 ms | 2.389 ms | 3.988 ms | 3.449 ms | 5.183 ms | 10.779 ms | 29.829 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 2.015 ms | 3.588 ms | 6.316 ms | 5.151 ms | 7.907 ms | 14.877 ms | 39.146 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 883.8 µs | 1.871 ms | 2.988 ms | 2.359 ms | 4.010 ms | 8.080 ms | 22.388 ms |
| arccovercos | 0.5 | 5.0 µs | 10.2 µs | 12.2 µs | 21.4 µs | 73.1 µs | 260.1 µs | 1.039 ms |
| arccoversin | 0.5 | 5.0 µs | 10.9 µs | 12.2 µs | 20.4 µs | 69.9 µs | 194.2 µs | 1.025 ms |
| archacovercos | 0.5 | 633.1 ns | 608.1 ns | 565.2 ns | 590.5 ns | 564.0 ns | 571.7 ns | 614.2 ns |
| archacoversin | 0.5 | 630.9 ns | 634.8 ns | 589.0 ns | 611.5 ns | 541.7 ns | 558.1 ns | 652.8 ns |
| archavercos | 0.5 | 1.5 µs | 1.5 µs | 1.5 µs | 1.5 µs | 1.4 µs | 1.5 µs | 2.1 µs |
| archaversin | 0.5 | 1.6 µs | 1.7 µs | 1.5 µs | 1.6 µs | 1.4 µs | 1.5 µs | 1.8 µs |
| arcvercos | 0.5 | 9.2 µs | 13.5 µs | 14.8 µs | 22.4 µs | 70.8 µs | 242.9 µs | 981.3 µs |
| arcversin | 0.5 | 6.4 µs | 12.8 µs | 15.1 µs | 23.4 µs | 83.8 µs | 237.4 µs | 1.013 ms |
| arg | 0.7 | 378.8 ns | 338.2 ns | 337.3 ns | 371.2 ns | 351.6 ns | 309.6 ns | 374.6 ns |
| asec | 2.345 | 9.0 µs | 10.9 µs | 16.4 µs | 26.4 µs | 73.1 µs | 241.9 µs | 994.0 µs |
| asech | 0.7 | 4.6 µs | 7.2 µs | 10.5 µs | 19.7 µs | 39.8 µs | 175.6 µs | 488.5 µs |
| asin | 0.7 | 6.8 µs | 10.3 µs | 13.8 µs | 19.9 µs | 68.8 µs | 223.8 µs | 997.6 µs |
| asinh | 0.7 | 5.1 µs † | 6.5 µs | 10.8 µs | 17.2 µs | 39.4 µs | 125.8 µs | 444.7 µs |
| atan | 0.7 | 6.0 µs † | 9.0 µs | 12.7 µs | 19.7 µs | 58.4 µs | 207.9 µs | 989.6 µs |
| atan2 | 0.5, -0.75 | 5.8 µs | 10.9 µs | 13.7 µs | 20.4 µs | 67.6 µs | 224.7 µs | 996.7 µs |
| atanh | 0.7 | 3.0 µs | 6.1 µs | 8.4 µs | 16.8 µs | 37.5 µs | 122.9 µs | 434.8 µs |
| bessel_I | 2, 0.7 | 4.8 µs | 13.1 µs | 23.2 µs | 48.7 µs | 169.1 µs | 929.7 µs | 4.391 ms |
| bessel_J | 2, 0.7 | 5.2 µs | 14.5 µs | 24.2 µs | 48.8 µs | 174.1 µs | 891.0 µs | 4.518 ms |
| bessel_K | 2, 0.7 | 26.0 µs | 61.1 µs | 90.8 µs | 159.1 µs | 498.2 µs | 1.998 ms | 10.347 ms |
| bessel_Y | 2, 0.7 | 32.4 µs | 60.2 µs | 93.1 µs | 165.8 µs | 491.1 µs | 2.037 ms | 9.926 ms |
| beta | 2.3, 4.5 | 112.8 µs | 242.9 µs | 398.8 µs | 661.5 µs | 2.467 ms | 11.560 ms | 64.288 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 94.9 µs | 198.0 µs | 320.7 µs | 561.6 µs | 1.965 ms | 10.560 ms | 59.969 ms |
| binomial | 5, 2 | 1.6 µs | 1.7 µs | 1.6 µs | 1.8 µs | 1.6 µs | 1.6 µs | 1.8 µs |
| ceil | 0.7 | 27.9 ns | 28.4 ns | 25.5 ns | 32.0 ns | 27.6 ns | 26.5 ns | 25.8 ns |
| chebyshev_Tn | 2, 0.7 | 922.3 ns | 1.1 µs | 1.1 µs | 1.4 µs | 2.2 µs | 4.2 µs | 9.5 µs |
| chebyshev_Un | 2, 0.7 | 994.6 ns | 1.1 µs | 1.1 µs | 1.7 µs | 2.2 µs | 4.5 µs | 9.3 µs |
| circ | 0.7 | 27.9 ns | 45.0 ns | 24.4 ns | 30.5 ns | 31.2 ns | 25.0 ns | 23.8 ns |
| clausen | 3, 0.7 | 18.1 µs | 39.2 µs | 60.3 µs | 91.7 µs | 454.9 µs | 1.863 ms | 9.456 ms |
| clausen2 | 0.7 | 20.4 µs | 43.7 µs | 67.8 µs | 115.5 µs | 432.7 µs | 2.305 ms | 12.850 ms |
| clausen2inv | 0.5 | 125.2 µs | 240.0 µs | 312.4 µs | 617.5 µs | 1.691 ms | 8.299 ms | 35.675 ms |
| conj | 0.7 | 17.0 ns | 19.8 ns | 22.0 ns | 22.4 ns | 26.5 ns | 37.5 ns | 70.7 ns |
| cos | 0.7 | 2.1 µs | 4.3 µs | 8.1 µs | 13.5 µs | 40.9 µs | 124.6 µs | 404.3 µs |
| cosec | 0.7 | 2.6 µs | 4.8 µs | 9.4 µs | 15.7 µs | 43.0 µs | 158.8 µs | 450.0 µs |
| cosech | 0.7 | 2.7 µs | 5.4 µs | 10.5 µs | 16.2 µs | 42.2 µs | 151.3 µs | 444.8 µs |
| cosh | 0.7 | 2.0 µs | 4.3 µs | 7.9 µs | 13.6 µs | 39.3 µs | 132.1 µs | 431.4 µs |
| cot | 0.7 | 2.6 µs | 6.1 µs | 10.1 µs | 16.8 µs | 42.6 µs | 147.1 µs | 449.9 µs |
| coth | 0.7 | 2.8 µs | 6.0 µs | 9.9 µs | 15.7 µs | 41.2 µs | 153.6 µs | 459.6 µs |
| covercos | 0.7 | 2.8 µs | 4.6 µs | 8.8 µs | 13.7 µs | 42.9 µs | 151.1 µs | 456.9 µs |
| coversin | 0.7 | 2.2 µs | 4.8 µs | 8.7 µs | 14.2 µs | 42.2 µs | 157.6 µs | 462.6 µs |
| cubrt | 0.7 | 687.9 ns | 1.2 µs | 1.4 µs | 1.7 µs | 3.2 µs | 9.3 µs | 22.5 µs |
| digamma | 2.345 | 29.3 µs | 78.9 µs | 142.0 µs | 241.5 µs | 806.9 µs | 3.220 ms | 16.119 ms |
| digammainv | 1 | 325.9 µs | 747.9 µs | 1.380 ms | 1.331 ms | 4.678 ms | 16.879 ms | 79.953 ms |
| dilog | 0.7 | 28.8 µs | 64.7 µs | 109.2 µs | 175.3 µs | 619.9 µs | 2.496 ms | 18.397 ms |
| diloginv | 0.5 | 91.2 µs | 206.9 µs | 477.5 µs | 426.3 µs | 1.655 ms | 7.149 ms | 35.895 ms |
| div | 0.7, 0.7 | 49.8 ns | 59.8 ns | 59.2 ns | 60.7 ns | 61.1 ns | 61.8 ns | 77.8 ns |
| erf | 0.7 | 11.5 µs | 23.8 µs | 45.7 µs | 94.1 µs | 396.6 µs | 1.546 ms | 9.746 ms |
| erfc | 0.7 | 12.2 µs | 22.7 µs | 47.0 µs | 82.0 µs | 296.7 µs | 1.580 ms | 10.857 ms |
| erfcinv | 0.5 | 45.3 µs | 83.8 µs | 137.5 µs | 249.5 µs | 882.7 µs | 3.829 ms | 23.901 ms |
| erfinv | 0.5 | 46.3 µs | 81.7 µs | 135.2 µs | 248.3 µs | 859.5 µs | 4.024 ms | 18.602 ms |
| exp | 1.23456789 | 2.4 µs | 5.4 µs | 9.3 µs | 14.4 µs | 31.9 µs | 99.6 µs | 431.3 µs |
| exp10 | 0.7 | 2.6 µs | 5.9 µs | 9.6 µs | 15.9 µs | 45.8 µs | 115.1 µs | 443.7 µs |
| exp2 | 0.7 | 2.6 µs | 5.9 µs | 8.9 µs | 15.3 µs | 43.6 µs | 98.7 µs | 433.5 µs |
| expm1 | 0.7 | 2.1 µs | 5.7 µs | 8.9 µs | 14.4 µs | 49.9 µs | 142.4 µs | 538.2 µs |
| factorialinv | 2 | 253.0 µs | 542.4 µs | 1.241 ms | 1.170 ms | 4.522 ms | 19.544 ms | 96.933 ms |
| floor | 0.7 | 25.1 ns | 25.3 ns | 27.0 ns | 29.9 ns | 24.8 ns | 24.8 ns | 26.8 ns |
| gamma | 2.345 | 34.9 µs | 72.0 µs | 139.0 µs | 255.3 µs | 734.7 µs | 3.879 ms | 22.131 ms |
| gammainc_P | 2.3, 1.4 | 96.1 µs | 197.9 µs | 332.2 µs | 528.2 µs | 2.140 ms | 8.419 ms | 44.941 ms |
| gammainc_Q | 2.3, 1.4 | 108.3 µs | 197.0 µs | 340.0 µs | 532.6 µs | 1.662 ms | 8.117 ms | 44.602 ms |
| gammainc_lower | 2.3, 1.4 | 58.8 µs | 117.3 µs | 171.8 µs | 307.0 µs | 1.030 ms | 5.103 ms | 24.185 ms |
| gammainc_upper | 2.3, 1.4 | 106.6 µs | 198.8 µs | 317.0 µs | 517.3 µs | 1.785 ms | 8.600 ms | 43.821 ms |
| gammainv | 9.5 | 272.3 µs | 481.8 µs | 876.8 µs | 1.354 ms | 4.565 ms | 18.575 ms | 119.211 ms |
| gammainv_m1 | 2 | 290.2 µs | 515.5 µs | 966.1 µs | 1.320 ms | 4.503 ms | 20.900 ms | 88.288 ms |
| hacovercos | 0.7 | 2.4 µs | 4.9 µs | 7.3 µs | 12.6 µs | 46.8 µs | 151.4 µs | 507.3 µs |
| hacoversin | 0.7 | 2.3 µs | 4.5 µs | 7.4 µs | 12.7 µs | 48.6 µs | 151.4 µs | 504.5 µs |
| harmonic_poly | 2, 0.7 | 2.0 µs | 1.8 µs | 1.9 µs | 2.5 µs | 4.3 µs | 8.3 µs | 21.9 µs |
| havercos | 0.7 | 1.8 µs | 3.7 µs | 6.7 µs | 11.6 µs | 49.2 µs | 149.2 µs | 493.2 µs |
| haversin | 0.7 | 1.8 µs | 3.6 µs | 6.8 µs | 11.6 µs | 49.3 µs | 153.1 µs | 518.1 µs |
| hermite_Hn | 2, 0.7 | 852.7 ns | 938.4 ns | 1.1 µs | 1.3 µs | 2.5 µs | 4.9 µs | 10.6 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 21.4 µs | 43.1 µs | 86.3 µs | 150.3 µs | 625.2 µs | 3.025 ms | 36.946 ms |
| hypot | 0.7, 1.2 | 317.3 ns | 555.2 ns | 851.1 ns | 1.1 µs | 2.8 µs | 6.5 µs | 21.2 µs |
| imag_part | 0.7 | 6.1 ns | 5.9 ns | 6.6 ns | 6.3 ns | 6.8 ns | 6.7 ns | 6.5 ns |
| inv | 0.7 | 148.6 ns | 224.8 ns | 322.4 ns | 508.1 ns | 1.6 µs | 4.9 µs | 14.1 µs |
| invE1 | 0.25 | 78.1 µs | 154.5 µs | 273.3 µs | 354.5 µs | 1.185 ms | 5.270 ms | 20.276 ms |
| invEi | 1 | 72.5 µs | 138.3 µs | 264.4 µs | 331.9 µs | 1.190 ms | 5.013 ms | 19.382 ms |
| invLi | 1 | 128.6 µs | 232.7 µs | 280.7 µs | 642.7 µs | 1.993 ms | 9.495 ms | 38.196 ms |
| invsinc | 0.5 | 30.3 µs | 44.8 µs | 81.5 µs | 83.3 µs | 248.5 µs | 810.5 µs | 2.626 ms |
| invzetah_a | 1, 2 | 458.0 µs | 872.8 µs | 1.395 ms | 1.838 ms | 5.431 ms | 19.620 ms | 80.490 ms |
| invzetah_s | 1, 1.5 | 696.6 µs | 1.173 ms | 1.683 ms | 4.629 ms | 5.550 ms | 13.439 ms | 34.503 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 36.3 µs | 52.5 µs | 63.0 µs | 85.8 µs | 264.6 µs | 861.6 µs | 2.192 ms |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.8 µs | 1.9 µs | 1.7 µs | 1.8 µs | 2.7 µs | 2.0 µs | 1.8 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 136.1 µs | 266.5 µs | 381.6 µs | 1.416 ms | 1.830 ms | 7.167 ms | 25.584 ms |
| lambert_S (unit-circle base) | 0.001 | 4.850 ms | 6.583 ms | 7.153 ms | 12.951 ms | 22.176 ms | 56.536 ms | 157.104 ms |
| lambert_W0 | 0.7 | 24.1 µs | 40.7 µs | 56.6 µs | 99.7 µs | 258.5 µs | 609.5 µs | 1.789 ms |
| lambert_Wm1 | -0.2 | 25.1 µs | 45.2 µs | 57.4 µs | 104.3 µs | 253.1 µs | 748.6 µs | 1.946 ms |
| lambert_Wn | 1, 0.7 | 49.6 µs | 111.8 µs | 122.0 µs | 241.3 µs | 520.8 µs | 1.217 ms | 3.751 ms |
| lauricella_F | 0.5, 0.3, 2.5 | 717.5 µs | 1.643 ms | 2.498 ms | 3.981 ms | 9.445 ms | 33.990 ms | 139.135 ms |
| ldexp | 1.23456789, 3 | 64.8 ns | 62.1 ns | 63.1 ns | 55.4 ns | 62.3 ns | 76.0 ns | 106.1 ns |
| legendre_chi | 2, 0.7 | 135.8 µs | 265.6 µs | 413.0 µs | 767.7 µs | 2.245 ms | 9.119 ms | 55.307 ms |
| lerch_phi | 0.3, 2, 1.4 | 51.4 µs | 1.8 µs | 1.9 µs | 1.7 µs | 2.4 µs | 2.0 µs | 2.0 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 21.8 µs | 22.8 µs | 31.4 µs | 22.9 µs | 31.3 µs | 28.0 µs | 23.0 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 21.4 µs | 26.3 µs | 25.5 µs | 31.0 µs | 31.5 µs | 21.4 µs | 35.0 µs |
| lg | 2.345678 | 2.8 µs | 4.5 µs | 8.0 µs | 11.7 µs | 29.3 µs | 107.8 µs | 460.7 µs |
| lgamma | 2.345 | 47.7 µs † | 78.7 µs | 125.7 µs | 195.5 µs | 683.1 µs | 4.145 ms | 20.497 ms |
| lgammainv | 1 | 276.3 µs | 549.4 µs | 992.6 µs | 1.249 ms | 4.296 ms | 19.635 ms | 92.394 ms |
| lgammainv_m1 | 1 | 277.7 µs | 550.6 µs | 1.002 ms | 1.448 ms | 5.150 ms | 18.738 ms | 97.686 ms |
| ln | 2.345678 | 3.2 µs | 3.8 µs | 6.7 µs | 10.1 µs | 28.4 µs | 121.9 µs | 415.3 µs |
| log | 2.345678 | 3.2 µs | 4.1 µs | 6.6 µs | 10.7 µs | 29.7 µs | 125.9 µs | 446.2 µs |
| log10 | 2.345678 | 3.4 µs | 4.3 µs | 6.7 µs | 11.4 µs | 30.8 µs | 126.7 µs | 484.0 µs |
| log1p | 0.7 | 3.6 µs | 6.0 µs | 9.4 µs | 17.4 µs | 43.7 µs | 124.9 µs | 450.5 µs |
| log2 | 2.345678 | 3.1 µs | 4.6 µs | 6.7 µs | 13.2 µs | 32.2 µs | 128.2 µs | 449.3 µs |
| logbeta | 2.3, 4.5 | 109.3 µs | 213.1 µs | 346.0 µs | 577.2 µs | 3.322 ms | 11.541 ms | 55.082 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 98.5 µs | 188.0 µs | 330.8 µs | 563.9 µs | 2.095 ms | 9.514 ms | 65.532 ms |
| lommel_S | 0.5, 0.7, 1.2 | 26.4 µs | 58.2 µs | 101.8 µs | 322.7 µs | 1.980 ms | 7.244 ms | 33.956 ms |
| mul | 0.7, 0.7 | 78.7 ns | 144.0 ns | 164.2 ns | 255.1 ns | 597.7 ns | 1.4 µs | 3.8 µs |
| mul_long | 17, 3 | 250.1 ns | 378.3 ns | 237.7 ns | 283.4 ns | 249.3 ns | 247.7 ns | 250.4 ns |
| mul_pow10 | 1.23456789, 3 | 104.7 ns | 136.3 ns | 115.6 ns | 131.8 ns | 154.1 ns | 192.8 ns | 317.1 ns |
| neg | 0.7 | 15.1 ns | 21.9 ns | 21.3 ns | 18.4 ns | 27.0 ns | 39.5 ns | 72.0 ns |
| normal_cdf | 0.7 | 4.9 µs | 22.1 µs | 30.0 µs | 74.0 µs | 309.9 µs | 1.526 ms | 9.437 ms |
| normal_logpdf | 0.7 | 145.3 ns | 233.6 ns | 257.9 ns | 469.4 ns | 763.2 ns | 1.6 µs | 3.9 µs |
| normal_logpdfinv | -2 | 309.0 ns | 491.7 ns | 1.2 µs | 1.7 µs | 2.0 µs | 3.8 µs | 10.2 µs |
| normal_pdf | 0.7 | 2.4 µs | 6.4 µs | 10.7 µs | 19.0 µs | 48.3 µs | 107.9 µs | 387.8 µs |
| normal_pdfinv | 0.125 | 1.2 µs | 1.7 µs | 2.1 µs | 2.2 µs | 2.9 µs | 4.8 µs | 11.9 µs |
| polygamma | 3, 2.345 | 43.9 µs | 200.2 µs | 312.6 µs | 477.3 µs | 1.618 ms | 5.181 ms | 28.993 ms |
| polylog | 2, 0.7 | 27.9 µs | 54.2 µs | 113.5 µs | 176.8 µs | 638.9 µs | 2.607 ms | 12.995 ms |
| polylog1 | 0.7 | 2.7 µs | 5.0 µs | 7.9 µs | 15.5 µs | 40.2 µs | 124.4 µs | 440.4 µs |
| polylog1inv | 0.5 | 2.5 µs | 4.6 µs | 6.4 µs | 10.0 µs | 24.9 µs | 59.0 µs | 136.4 µs |
| pow | 1.23456789, 3.5 | 871.0 ns | 2.4 µs | 3.7 µs | 6.8 µs | 14.2 µs | 59.0 µs | 141.1 µs |
| pow10 | 3 | 60.3 ns | 55.7 ns | 62.7 ns | 65.0 ns | 63.2 ns | 59.2 ns | 55.4 ns |
| pow_int | 1.23456789, 3 | 225.6 ns | 411.3 ns | 540.3 ns | 921.5 ns | 1.9 µs | 5.3 µs | 13.4 µs |
| pow_integer | 1.23456789, 3 | 196.1 ns | 389.6 ns | 560.9 ns | 944.0 ns | 1.9 µs | 5.0 µs | 13.2 µs |
| productlog | 0.7 | 25.0 µs | 45.3 µs | 58.2 µs | 124.2 µs | 258.2 µs | 640.6 µs | 1.693 ms |
| qdigamma | 0.5, 2.3 | 224.8 µs | 505.6 µs | 842.4 µs | 3.651 ms | 5.938 ms | 18.900 ms | 91.075 ms |
| real_part | 0.7 | 17.8 ns | 20.0 ns | 21.5 ns | 25.2 ns | 32.9 ns | 41.1 ns | 85.2 ns |
| rect | 0.7 | 27.5 ns | 28.1 ns | 24.9 ns | 25.1 ns | 27.0 ns | 26.8 ns | 25.6 ns |
| root | 1.2345, 3 | 1.3 µs | 1.6 µs | 1.8 µs | 2.3 µs | 4.3 µs | 10.6 µs | 25.2 µs |
| round | 0.7 | 31.0 ns | 31.4 ns | 31.8 ns | 31.5 ns | 31.1 ns | 31.6 ns | 29.5 ns |
| roundn | 1.23456789, 3 | 376.8 ns | 435.9 ns | 435.3 ns | 484.5 ns | 664.9 ns | 1.1 µs | 1.4 µs |
| rounds | 1.23456789, 3 | 659.4 ns | 747.3 ns | 718.6 ns | 825.6 ns | 911.9 ns | 1.5 µs | 1.9 µs |
| sec | 0.7 | 3.0 µs | 4.6 µs | 8.0 µs | 15.5 µs | 42.3 µs | 146.6 µs | 413.5 µs |
| sech | 0.7 | 3.1 µs | 4.3 µs | 10.9 µs | 14.5 µs | 40.8 µs | 143.6 µs | 435.9 µs |
| sgn | 0.7 | 22.0 ns | 20.7 ns | 21.4 ns | 65.5 ns | 20.3 ns | 21.9 ns | 19.8 ns |
| sin | 0.567 | 2.2 µs | 4.7 µs | 9.7 µs | 17.7 µs | 40.3 µs | 151.1 µs | 457.0 µs |
| sinc | 0.7 | 4.4 µs | 6.8 µs | 12.3 µs | 21.9 µs | 46.1 µs | 135.5 µs | 537.1 µs |
| sincos | 0.7 | 2.5 µs | 4.4 µs | 8.9 µs | 17.4 µs | 42.6 µs | 133.8 µs | 458.6 µs |
| sinh | 0.7 | 2.3 µs | 5.1 µs | 10.2 µs | 19.0 µs | 33.9 µs | 108.3 µs | 449.0 µs |
| sinhcosh | 0.7 | 2.5 µs | 4.4 µs | 8.5 µs | 18.5 µs | 41.9 µs | 142.1 µs | 471.9 µs |
| sqr | 0.7 | 70.5 ns | 104.7 ns | 174.4 ns | 228.4 ns | 558.6 ns | 1.4 µs | 4.2 µs |
| sqrt | 1.23456789 | 243.5 ns | 373.1 ns | 531.6 ns | 661.1 ns | 1.3 µs | 3.3 µs | 9.7 µs |
| step | 0.7 | 22.4 ns | 18.2 ns | 19.6 ns | 23.7 ns | 19.4 ns | 19.5 ns | 19.0 ns |
| struve_H | 2, 0.7 | 12.1 µs | 27.1 µs | 42.7 µs | 89.0 µs | 1.433 ms | 1.507 ms | 6.017 ms |
| struve_L | 2, 0.7 | 14.5 µs | 28.4 µs | 45.1 µs | 83.9 µs | 324.7 µs | 1.490 ms | 6.265 ms |
| sub | 0.7, 0.7 | 27.3 ns | 26.9 ns | 27.8 ns | 33.4 ns | 34.9 ns | 35.1 ns | 47.2 ns |
| submul | 0.7, 0.7, 0.7 | 127.9 ns | 209.5 ns | 302.8 ns | 404.5 ns | 754.3 ns | 1.6 µs | 4.0 µs |
| tan | 0.7 | 3.0 µs | 5.9 µs | 9.1 µs | 13.8 µs | 47.6 µs | 137.7 µs | 483.6 µs |
| tanh | 0.7 | 3.3 µs | 6.3 µs | 9.0 µs | 13.8 µs | 46.6 µs | 132.9 µs | 611.6 µs |
| tetragamma | 2.345 | 38.9 µs | 125.1 µs | 215.4 µs | 306.1 µs | 1.085 ms | 4.134 ms | 21.920 ms |
| tetragammainv | -1 | 251.2 µs | 739.3 µs | 989.0 µs | 1.797 ms | 4.343 ms | 15.707 ms | 81.971 ms |
| tri | 0.7 | 127.4 ns | 117.7 ns | 126.7 ns | 125.1 ns | 145.0 ns | 198.6 ns | 315.7 ns |
| trigamma | 2.345 | 35.6 µs | 93.6 µs | 205.3 µs | 245.1 µs | 805.7 µs | 3.625 ms | 19.754 ms |
| trigammainv | 1 | 392.2 µs | 853.4 µs | 1.224 ms | 2.052 ms | 5.352 ms | 18.930 ms | 85.908 ms |
| vercos | 0.7 | 2.2 µs | 3.6 µs | 7.8 µs | 11.4 µs | 44.4 µs | 198.9 µs | 450.5 µs |
| versin | 0.7 | 2.2 µs | 3.8 µs | 10.2 µs | 11.7 µs | 56.0 µs | 214.0 µs | 442.7 µs |
| zatahp | 2.3, 1.4 | 86.9 µs | 147.5 µs | 269.4 µs | 384.1 µs | 1.223 ms | 6.019 ms | 26.507 ms |
| zatahp (integer order) | -4, 0.75 | 65.7 µs | 121.1 µs | 151.9 µs | 320.1 µs | 678.9 µs | 3.431 ms | 17.877 ms |
| zeta | 2.345 | 78.9 µs | 90.4 µs | 126.3 µs | 207.2 µs | 606.0 µs | 1.934 ms | 4.856 ms |
| zeta_pair | 2.345 | 212.5 µs | 180.2 µs | 273.1 µs | 419.5 µs | 1.200 ms | 3.496 ms | 9.148 ms |
| zetah | 2.3, 1.4 | 59.3 µs | 98.2 µs | 150.5 µs | 239.0 µs | 634.4 µs | 3.023 ms | 12.413 ms |
| zetainv | 2 | 1.458 ms | 1.725 ms | 2.180 ms | 3.122 ms | 8.521 ms | 12.681 ms | 32.847 ms |
| zetainvn | 0, 1 | 1.303 ms | 1.243 ms | 2.286 ms | 2.634 ms | 6.777 ms | 17.733 ms | 62.136 ms |
| zetap | 2.345 | 165.5 µs | 136.8 µs | 254.1 µs | 352.7 µs | 969.6 µs | 2.760 ms | 9.344 ms |
| zetapinv | -1 | 6.600 ms | 6.653 ms | 9.011 ms | 10.308 ms | 18.868 ms | 33.587 ms | 106.499 ms |

### Floating point complex

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits | 8192 bits |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 39.3 µs | 87.1 µs | 179.3 µs | 307.7 µs | 1.022 ms | 6.424 ms | 23.704 ms |
| Ei | 2.345678+0.125i | 39.8 µs | 85.1 µs | 173.8 µs | 292.7 µs | 989.8 µs | 4.184 ms | 21.160 ms |
| Li | 2.345+0.125i | 55.5 µs | 110.5 µs | 226.8 µs | 404.0 µs | 1.462 ms | 9.382 ms | 37.384 ms |
| abs | 0.7+0.125i | 375.5 ns | 560.5 ns | 796.9 ns | 1.1 µs | 2.1 µs | 5.0 µs | 14.7 µs |
| acos | 0.7+0.125i | 13.5 µs | 22.4 µs | 43.4 µs † | 62.3 µs | 121.4 µs | 381.5 µs | 1.453 ms |
| acosec | 2.345+0.125i | 24.5 µs | 41.8 µs | 76.0 µs | 112.3 µs | 270.1 µs | 911.3 µs | 3.108 ms |
| acosech | 0.7+0.125i | 13.8 µs | 20.8 µs | 39.3 µs | 52.9 µs | 130.5 µs | 440.7 µs | 1.390 ms |
| acosh | 2.345+0.125i | 11.9 µs | 19.0 µs | 28.8 µs | 50.6 µs | 125.2 µs | 429.9 µs | 1.317 ms |
| acot | 0.7+0.125i | 10.4 µs | 17.2 µs | 27.9 µs | 44.5 µs | 115.5 µs | 417.6 µs | 1.314 ms |
| acoth | 2.345+0.125i | 24.8 µs | 37.7 µs | 56.6 µs | 111.6 µs | 254.4 µs | 823.7 µs | 2.726 ms |
| add | 0.7+0.125i, 0.7+0.125i | 106.4 ns | 124.4 ns | 132.7 ns | 130.2 ns | 133.8 ns | 150.9 ns | 190.0 ns |
| add_long | 17+0.125i, 3 | 342.6 ns | 324.8 ns | 325.4 ns | 442.3 ns | 324.9 ns | 388.1 ns | 310.0 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 452.0 ns | 658.9 ns | 824.9 ns | 907.0 ns | 1.4 µs | 3.1 µs | 10.5 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 2.646 ms | 5.479 ms | 11.182 ms | 7.160 ms | 9.634 ms | 18.660 ms | 52.192 ms |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 4.080 ms | 8.010 ms | 13.633 ms | 12.387 ms | 15.939 ms | 30.549 ms | 86.075 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 4.581 ms | 9.152 ms | 14.284 ms | 12.296 ms | 16.631 ms | 35.283 ms | 114.250 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 4.010 ms | 8.498 ms | 15.495 ms | 11.378 ms | 16.494 ms | 32.588 ms | 92.150 ms |
| arccovercos | 0.5+0.125i | 9.9 µs | 21.2 µs | 29.3 µs | 48.2 µs | 112.4 µs | 456.4 µs | 1.407 ms |
| arccoversin | 0.5+0.125i | 9.8 µs | 17.7 µs | 26.9 µs | 36.0 µs | 95.3 µs | 409.7 µs | 1.760 ms |
| archacovercos | 0.5+0.125i | 24.8 µs | 42.7 µs | 69.7 µs | 86.1 µs | 187.8 µs | 666.6 µs | 2.483 ms |
| archacoversin | 0.5+0.125i | 25.6 µs | 41.6 µs | 64.4 µs | 113.4 µs | 186.3 µs | 622.2 µs | 2.390 ms |
| archavercos | 0.5+0.125i | 30.9 µs | 50.5 µs | 62.2 µs | 106.3 µs | 204.4 µs | 615.1 µs | 1.533 ms |
| archaversin | 0.5+0.125i | 31.2 µs | 46.6 µs | 64.0 µs | 83.8 µs | 198.3 µs | 620.9 µs | 1.686 ms |
| arcvercos | 0.5+0.125i | 14.5 µs | 19.5 µs | 27.1 µs | 48.2 µs | 116.9 µs | 401.3 µs | 1.424 ms |
| arcversin | 0.5+0.125i | 11.1 µs | 18.5 µs | 27.9 µs | 54.9 µs | 104.6 µs | 402.5 µs | 1.299 ms |
| arg | 0.7+0.125i | 5.6 µs | 8.6 µs | 10.1 µs | 23.9 µs | 65.7 µs | 272.9 µs | 891.4 µs |
| asec | 2.345+0.125i | 31.8 µs | 44.5 µs | 65.4 µs | 111.4 µs | 282.2 µs | 1.253 ms | 2.933 ms |
| asech | 0.7+0.125i | 12.7 µs | 18.8 µs | 27.8 µs | 40.9 µs | 108.9 µs | 529.9 µs | 1.340 ms |
| asin | 0.7+0.125i | 11.5 µs | 25.3 µs | 26.2 µs | 42.0 µs | 115.6 µs | 437.6 µs | 1.377 ms |
| asinh | 0.7+0.125i | 13.4 µs | 24.9 µs | 39.4 µs | 58.8 µs | 121.9 µs | 469.5 µs | 1.446 ms |
| atan | 0.7+0.125i | 10.3 µs | 24.0 µs † | 29.0 µs | 42.1 µs | 108.0 µs | 479.1 µs | 1.716 ms |
| atan2 | 0.5+0.125i, -0.75+0.125i | 33.3 µs | 59.0 µs | 100.8 µs | 95.6 µs | 255.5 µs | 861.0 µs | 3.210 ms |
| atanh | 0.7+0.125i | 8.3 µs | 19.6 µs | 34.5 µs | 39.0 µs | 106.0 µs | 466.3 µs | 1.505 ms |
| bessel_I | 2, 0.7+0.125i | 57.7 µs | 118.1 µs | 171.5 µs | 269.9 µs | 1.014 ms | 3.894 ms | 88.824 ms |
| bessel_J | 2, 0.7+0.125i | 59.3 µs | 116.9 µs | 166.2 µs | 355.4 µs | 899.5 µs | 3.919 ms | 97.907 ms |
| bessel_K | 2, 0.7+0.125i | 192.1 µs | 360.9 µs | 520.2 µs | 878.4 µs | 2.668 ms | 11.255 ms | 57.032 ms |
| bessel_Y | 2, 0.7+0.125i | 169.7 µs | 340.1 µs | 541.7 µs | 827.4 µs | 2.767 ms | 11.454 ms | 57.196 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 368.8 µs | 957.6 µs | 1.176 ms | 1.942 ms | 6.138 ms | 25.471 ms | 126.328 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 487.0 µs | 861.9 µs | 1.346 ms | 2.131 ms | 5.252 ms | 20.364 ms | 83.967 ms |
| binomial | 5+0.125i, 2+0.125i | 62.4 µs | 72.2 µs | 68.2 µs | 81.3 µs | 94.3 µs | 183.1 µs | 360.7 µs |
| ceil | 0.7+0.125i | 66.7 ns | 68.1 ns | 75.0 ns | 66.1 ns | 102.7 ns | 68.5 ns | 65.8 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.2 µs | 2.8 µs | 2.7 µs | 3.0 µs | 4.7 µs | 7.4 µs | 14.7 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.6 µs | 2.7 µs | 2.3 µs | 3.3 µs | 5.7 µs | 7.7 µs | 14.6 µs |
| circ | 0.7 | 120.3 ns | 121.2 ns | 114.4 ns | 124.7 ns | 138.6 ns | 130.0 ns | 138.1 ns |
| clausen | 3, 0.7+0.125i | 74.7 µs | 173.4 µs | 302.4 µs | 643.7 µs | 2.677 ms | 9.830 ms | 53.606 ms |
| clausen2 | 0.7+0.125i | 59.1 µs | 132.4 µs | 228.1 µs | 322.0 µs | 1.557 ms | 6.640 ms | 30.738 ms |
| clausen2inv | 0.5+0.125i | 378.5 µs | 671.1 µs | 1.178 ms | 1.473 ms | 3.762 ms | 12.775 ms | 83.607 ms |
| conj | 0.7+0.125i | 66.1 ns | 65.6 ns | 67.0 ns | 65.6 ns | 72.4 ns | 87.0 ns | 125.6 ns |
| cos | 0.7+0.125i | 5.8 µs | 8.6 µs | 17.1 µs | 23.2 µs | 74.4 µs | 188.5 µs | 641.1 µs |
| cosec | 0.7+0.125i | 7.4 µs | 11.2 µs | 19.3 µs | 27.6 µs | 74.3 µs | 202.6 µs | 661.0 µs |
| cosech | 0.7+0.125i | 7.8 µs | 11.2 µs | 18.3 µs | 34.5 µs | 76.3 µs | 206.9 µs | 636.8 µs |
| cosh | 0.7+0.125i | 6.0 µs | 10.0 µs | 17.3 µs | 21.9 µs | 67.2 µs | 190.7 µs | 665.0 µs |
| cot | 0.7+0.125i | 8.2 µs | 12.3 µs | 21.4 µs | 28.2 µs | 74.3 µs | 248.3 µs | 710.2 µs |
| coth | 0.7+0.125i | 8.4 µs | 12.7 µs | 20.6 µs | 25.6 µs | 66.4 µs | 237.2 µs | 581.2 µs |
| covercos | 0.7+0.125i | 6.0 µs | 10.1 µs | 17.0 µs | 26.6 µs | 72.7 µs | 202.6 µs | 633.9 µs |
| coversin | 0.7+0.125i | 5.9 µs | 11.6 µs | 16.3 µs | 25.3 µs | 85.7 µs | 202.6 µs | 631.6 µs |
| cubrt | 0.7+0.125i | 35.7 µs | 57.6 µs | 101.1 µs | 153.8 µs | 483.9 µs | 1.445 ms | 4.925 ms |
| digamma | 2.345+0.125i | 167.9 µs | 280.8 µs | 595.7 µs | 547.5 µs | 1.583 ms | 5.938 ms | 29.822 ms |
| digammainv | 1+0.125i | 6.010 ms | 7.936 ms | 8.590 ms | 9.855 ms | 14.827 ms | 44.482 ms | 148.273 ms |
| dilog | 0.7+0.125i | 56.3 µs | 99.3 µs | 195.2 µs | 304.5 µs | 1.246 ms | 5.461 ms | 20.803 ms |
| diloginv | 0.5+0.125i | 2.252 ms | 2.800 ms | 3.417 ms | 4.055 ms | 8.106 ms | 32.520 ms | 178.930 ms |
| div | 0.7+0.125i, 0.7+0.125i | 725.0 ns | 805.9 ns | 778.9 ns | 1.3 µs | 5.3 µs | 14.1 µs † | 52.2 µs |
| erf | 0.7+0.125i | 41.4 µs | 78.7 µs | 197.3 µs | 354.0 µs | 1.114 ms | 5.025 ms | 25.066 ms |
| erfc | 0.7+0.125i | 40.9 µs | 77.8 µs | 197.5 µs | 331.5 µs | 1.157 ms | 4.976 ms | 22.615 ms |
| erfcinv | 0.5+0.125i | 170.2 µs | 332.0 µs | 645.7 µs | 737.5 µs | 2.804 ms | 12.741 ms | 49.345 ms |
| erfinv | 0.5+0.125i | 164.4 µs | 328.8 µs | 658.3 µs | 741.7 µs | 2.720 ms | 12.515 ms | 49.075 ms |
| exp | 1.23456789+0.125i | 6.6 µs | 9.1 µs | 17.7 µs | 20.7 µs | 64.3 µs | 169.7 µs | 502.1 µs |
| exp10 | 0.7+0.125i | 17.4 µs | 25.5 µs | 47.2 µs | 66.9 µs | 189.6 µs | 568.5 µs | 1.644 ms |
| exp2 | 0.7+0.125i | 16.2 µs | 25.1 µs | 43.1 µs | 63.5 µs | 200.2 µs | 568.1 µs | 1.764 ms |
| expm1 | 0.7+0.125i | 6.8 µs | 10.6 µs | 16.3 µs | 21.9 µs | 66.8 µs | 163.4 µs | 468.3 µs |
| factorialinv | 2+0.125i | 1.859 ms | 3.023 ms | 3.800 ms | 5.812 ms | 16.132 ms | 63.299 ms | 291.512 ms |
| floor | 0.7+0.125i | 60.2 ns | 58.2 ns | 64.5 ns | 56.1 ns | 66.2 ns | 76.7 ns | 57.3 ns |
| gamma | 2.345+0.125i | 140.1 µs | 246.8 µs | 432.9 µs | 655.4 µs | 2.602 ms | 9.980 ms | 49.570 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 334.8 µs | 681.5 µs | 1.021 ms | 1.703 ms | 7.235 ms | 32.389 ms | 122.929 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 438.0 µs | 671.6 µs | 1.038 ms | 1.870 ms | 5.811 ms | 25.022 ms | 137.130 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 309.4 µs | 338.7 µs | 560.8 µs | 1.293 ms | 3.528 ms | 32.557 ms | 177.451 ms |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 316.1 µs | 662.8 µs | 1.067 ms | 1.674 ms | 5.892 ms | 26.258 ms | 122.215 ms |
| gammainv | 9.5+0.125i | 1.812 ms | 2.797 ms | 3.738 ms | 5.337 ms | 16.128 ms | 66.573 ms | 302.136 ms |
| gammainv_m1 | 2+0.125i | 1.912 ms | 2.752 ms | 3.294 ms | 5.166 ms | 15.321 ms | 59.597 ms | 341.961 ms |
| hacovercos | 0.7+0.125i | 5.1 µs | 9.8 µs | 14.9 µs | 22.1 µs | 72.4 µs | 210.8 µs | 834.6 µs |
| hacoversin | 0.7+0.125i | 5.2 µs | 10.0 µs | 17.7 µs | 21.7 µs | 73.0 µs | 216.2 µs | 585.5 µs |
| harmonic_poly | 2, 0.7+0.125i | 6.2 µs | 6.4 µs | 6.8 µs | 8.1 µs | 10.4 µs | 15.7 µs | 27.5 µs |
| havercos | 0.7+0.125i | 5.6 µs | 10.3 µs | 13.1 µs | 25.8 µs | 71.5 µs | 177.9 µs | 813.6 µs |
| haversin | 0.7+0.125i | 5.5 µs | 10.2 µs | 15.1 µs | 23.9 µs | 71.1 µs | 161.5 µs | 645.4 µs |
| hermite_Hn | 2, 0.7+0.125i | 4.2 µs | 3.2 µs | 3.1 µs | 2.7 µs | 4.7 µs | 7.3 µs | 13.8 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 77.0 µs | 76.0 µs | 171.3 µs | 244.9 µs | 941.2 µs | 3.542 ms | 98.660 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 1.6 µs | 2.1 µs | 1.9 µs | 1.9 µs | 3.7 µs | 7.8 µs | 33.6 µs |
| imag_part | 0.7+0.125i | 67.2 ns | 68.2 ns | 73.9 ns | 72.9 ns | 72.8 ns | 73.1 ns | 67.0 ns |
| inv | 0.7+0.125i | 958.7 ns | 1.1 µs | 1.5 µs | 1.9 µs | 4.0 µs | 10.2 µs | 30.8 µs |
| invE1 | 0.25+0.125i | 306.4 µs | 553.5 µs | 668.6 µs | 1.006 ms | 3.250 ms | 18.626 ms | 69.227 ms |
| invEi | 1+0.125i | 248.0 µs | 479.9 µs | 664.3 µs | 992.3 µs | 3.072 ms | 13.711 ms | 58.052 ms |
| invLi | 1+0.125i | 260.9 µs | 522.1 µs | 671.3 µs | 1.038 ms | 3.273 ms | 12.986 ms | 66.945 ms |
| invsinc | 0.5+0.125i | 1.544 ms | 2.532 ms | 3.185 ms | 5.199 ms | 14.237 ms | 47.666 ms | 224.851 ms |
| invzetah_a | 1+0.125i, 2 | 9.819 ms | 15.317 ms | 18.228 ms | 19.711 ms | 36.304 ms | 104.575 ms | 462.379 ms |
| invzetah_s | 1+0.125i, 1.5 | 9.227 ms | 10.761 ms | 10.507 ms | 14.039 ms | 23.236 ms | 58.710 ms | 145.407 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 175.5 µs | 297.7 µs | 567.3 µs | 770.3 µs | 1.872 ms | 6.521 ms | 25.997 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 8.0 µs | 9.6 µs | 9.9 µs | 11.4 µs | 9.6 µs | 10.3 µs | 11.4 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 599.5 µs | 1.036 ms | 1.589 ms | 2.569 ms | 8.834 ms | 29.458 ms | 115.415 ms |
| lambert_S (unit-circle base) | 0.001 | 4.742 ms | 6.374 ms | 8.117 ms | 11.189 ms | 24.304 ms | 56.502 ms | 158.372 ms |
| lambert_W0 | 0.7+0.125i | 42.5 µs | 115.7 µs | 103.3 µs | 217.7 µs | 487.2 µs | 1.194 ms | 3.598 ms |
| lambert_Wm1 | -0.2+0.125i | 40.3 µs | 110.3 µs | 123.4 µs | 243.1 µs | 489.4 µs | 1.299 ms | 4.737 ms |
| lambert_Wn | 1, 0.7+0.125i | 48.2 µs | 141.2 µs | 131.8 µs | 254.2 µs | 524.6 µs | 1.449 ms | 5.823 ms |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 2.386 ms | 5.522 ms | 9.361 ms | 10.817 ms | 41.358 ms | 123.335 ms | 505.037 ms |
| ldexp | 1.23456789+0.125i, 3 | 540.6 ns | 521.0 ns | 612.4 ns | 575.5 ns | 671.9 ns | 796.1 ns | 1.1 µs |
| legendre_chi | 2, 0.7+0.125i | 365.6 µs | 547.4 µs | 814.4 µs | 1.263 ms | 5.160 ms | 27.973 ms | 204.939 ms |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 162.4 µs | 2.0 µs | 1.9 µs | 2.0 µs | 2.4 µs | 2.2 µs | 5.1 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 42.6 µs | 44.4 µs | 44.3 µs | 43.1 µs | 49.4 µs | 43.7 µs | 67.8 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 170.0 µs | 2.0 µs | 1.9 µs | 2.0 µs | 1.9 µs | 2.2 µs | 3.0 µs |
| lg | 2.345678+0.125i | 9.5 µs | 15.4 µs | 25.3 µs | 45.5 µs | 136.3 µs | 494.2 µs | 1.254 ms |
| lgamma | 2.345+0.125i | 147.9 µs | 235.4 µs | 383.2 µs | 675.1 µs | 2.466 ms | 10.104 ms | 42.906 ms |
| lgammainv | 1+0.125i | 2.540 ms | 2.871 ms | 3.506 ms | 5.187 ms | 18.390 ms | 67.991 ms | 327.278 ms |
| lgammainv_m1 | 1+0.125i | 2.202 ms | 2.880 ms | 3.499 ms | 5.459 ms | 18.504 ms | 61.158 ms | 325.716 ms |
| ln | 2.345678+0.125i | 10.6 µs | 13.8 µs | 30.3 µs | 43.1 µs | 125.8 µs | 407.9 µs | 1.186 ms |
| log | 2.345678+0.125i | 10.1 µs | 17.3 µs | 23.5 µs | 44.4 µs | 124.8 µs | 417.8 µs | 1.198 ms |
| log10 | 2.345678+0.125i | 8.9 µs | 17.7 µs | 26.1 µs | 36.0 µs | 124.4 µs | 412.8 µs | 1.243 ms |
| log1p | 0.7+0.125i | 12.2 µs | 26.2 µs | 31.6 µs | 60.5 µs | 132.3 µs | 416.6 µs | 1.419 ms |
| log2 | 2.345678+0.125i | 10.9 µs | 15.9 µs | 26.5 µs | 48.3 µs | 128.2 µs | 419.4 µs | 1.635 ms |
| logbeta | 2.3+0.125i, 4.5+0.125i | 500.4 µs | 722.6 µs | 1.096 ms | 1.594 ms | 6.247 ms | 23.358 ms | 123.138 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 515.9 µs | 886.2 µs | 1.211 ms | 2.010 ms | 5.487 ms | 19.319 ms | 82.688 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 291.4 µs | 523.4 µs | 967.9 µs | 1.705 ms | 7.242 ms | 28.262 ms | 315.530 ms |
| mul | 0.7+0.125i, 0.7+0.125i | 361.8 ns | 440.4 ns | 496.3 ns | 685.6 ns | 1.4 µs | 3.0 µs | 14.7 µs † |
| mul_long | 17+0.125i, 3 | 507.9 ns | 438.8 ns | 490.2 ns | 480.8 ns | 459.9 ns | 505.2 ns | 497.6 ns |
| mul_pow10 | 1.23456789+0.125i, 3 | 291.6 ns | 260.6 ns | 269.6 ns | 294.2 ns | 348.0 ns | 424.0 ns | 568.0 ns |
| neg | 0.7+0.125i | 70.7 ns | 55.1 ns | 61.5 ns | 69.4 ns | 66.9 ns | 79.5 ns | 128.8 ns |
| normal_cdf | 0.7+0.125i | 53.1 µs | 80.3 µs | 209.5 µs | 349.8 µs | 1.078 ms | 5.526 ms | 25.738 ms |
| normal_logpdf | 0.7+0.125i | 849.8 ns | 912.3 ns | 1.1 µs | 1.3 µs | 2.1 µs | 3.7 µs | 11.7 µs |
| normal_logpdfinv | -2+0.125i | 1.5 µs | 2.6 µs | 2.6 µs | 3.5 µs | 5.8 µs | 16.1 µs | 46.2 µs |
| normal_pdf | 0.7+0.125i | 7.6 µs | 16.4 µs | 21.0 µs | 35.2 µs | 98.7 µs | 266.6 µs | 2.041 ms |
| normal_pdfinv | 0.125+0.125i | 2.8 µs | 3.8 µs | 4.7 µs | 5.3 µs | 9.2 µs | 19.3 µs | 53.2 µs |
| polygamma | 3, 2.345+0.125i | 149.6 µs | 360.9 µs | 711.3 µs | 928.2 µs | 2.798 ms | 10.717 ms | 60.247 ms |
| polylog | 2, 0.7+0.125i | 51.9 µs | 109.5 µs | 176.9 µs | 300.5 µs | 1.081 ms | 4.843 ms | 22.443 ms |
| polylog1 | 0.7+0.125i | 9.7 µs | 16.4 µs | 25.8 µs | 38.3 µs | 116.7 µs | 400.9 µs | 1.249 ms |
| polylog1inv | 0.5+0.125i | 6.3 µs | 10.2 µs | 15.4 µs | 19.3 µs | 27.3 µs | 63.6 µs | 189.7 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 21.5 µs | 33.9 µs | 55.2 µs | 102.0 µs | 215.6 µs | 788.5 µs | 2.194 ms |
| pow10 | 3 | 85.8 ns | 84.5 ns | 80.3 ns | 87.0 ns | 85.4 ns | 85.3 ns | 80.7 ns |
| pow_int | 1.23456789+0.125i, 3 | 1.0 µs | 1.2 µs | 1.5 µs | 2.1 µs | 4.8 µs | 10.9 µs | 31.4 µs |
| pow_integer | 1.23456789+0.125i, 3 | 962.7 ns | 1.6 µs | 1.5 µs | 2.1 µs | 4.6 µs | 10.3 µs | 30.7 µs |
| productlog | 0.7+0.125i | 39.9 µs | 93.0 µs | 107.1 µs | 226.9 µs | 520.8 µs | 1.759 ms | 3.720 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 2.033 ms | 3.957 ms | 7.139 ms | 10.426 ms | 31.402 ms | 97.455 ms | 466.186 ms |
| real_part | 0.7+0.125i | 76.5 ns | 70.3 ns | 70.0 ns | 81.8 ns | 88.2 ns | 97.4 ns | 175.2 ns |
| rect | 0.7 | 124.9 ns | 105.7 ns | 103.6 ns | 122.6 ns | 128.4 ns | 137.5 ns | 166.3 ns |
| root | 1.2345+0.125i, 3 | 44.3 µs | 62.6 µs | 104.2 µs | 191.4 µs | 494.2 µs | 1.506 ms | 5.048 ms |
| round | 0.7+0.125i | 59.7 ns | 62.1 ns | 63.2 ns | 69.5 ns | 76.8 ns | 68.5 ns | 72.2 ns |
| roundn | 1.23456789+0.125i, 3 | 445.6 ns | 464.1 ns | 485.9 ns | 581.2 ns | 858.2 ns | 1.1 µs | 1.8 µs |
| rounds | 1.23456789+0.125i, 3 | 1.1 µs | 1.2 µs | 1.1 µs | 1.3 µs | 1.6 µs | 1.9 µs | 2.8 µs |
| sec | 0.7+0.125i | 6.7 µs | 10.4 µs | 17.4 µs | 27.5 µs | 77.2 µs | 213.8 µs | 663.5 µs |
| sech | 0.7+0.125i | 6.4 µs | 11.2 µs | 14.8 µs | 28.8 µs | 76.9 µs | 218.5 µs | 576.4 µs |
| sgn | 0.7 | 64.5 ns | 61.6 ns | 71.4 ns | 69.7 ns | 68.5 ns | 67.5 ns | 66.9 ns |
| sin | 0.567+0.125i | 5.4 µs | 9.6 µs | 17.6 µs | 25.6 µs | 70.6 µs | 231.3 µs | 608.0 µs |
| sinc | 0.7+0.125i | 8.8 µs | 16.6 µs | 28.3 µs | 39.9 µs | 115.7 µs | 425.7 µs | 2.279 ms |
| sincos | 0.7+0.125i | 5.8 µs | 10.1 µs | 18.1 µs | 28.3 µs | 70.6 µs | 228.7 µs | 627.0 µs |
| sinh | 0.7+0.125i | 5.7 µs | 9.8 µs | 18.3 µs | 24.6 µs | 70.6 µs | 234.0 µs | 608.6 µs |
| sinhcosh | 0.7+0.125i | 5.9 µs | 9.7 µs | 18.3 µs | 27.0 µs | 73.7 µs | 264.2 µs | 647.4 µs |
| sqr | 0.7+0.125i | 322.6 ns | 424.0 ns | 448.8 ns | 438.7 ns | 1.2 µs | 2.0 µs | 5.9 µs |
| sqrt | 1.23456789+0.125i | 1.3 µs | 1.5 µs | 2.2 µs | 2.6 µs | 6.1 µs | 14.2 µs | 42.2 µs |
| step | 0.7 | 115.8 ns | 115.3 ns | 109.8 ns | 118.3 ns | 114.0 ns | 156.4 ns | 115.1 ns |
| struve_H | 2, 0.7+0.125i | 81.2 µs | 130.8 µs | 199.7 µs | 289.3 µs | 1.054 ms | 3.702 ms | 131.750 ms |
| struve_L | 2, 0.7+0.125i | 85.7 µs | 134.6 µs | 200.2 µs | 327.4 µs | 1.057 ms | 3.733 ms | 118.530 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 89.6 ns | 117.2 ns | 119.3 ns | 101.0 ns | 98.8 ns | 123.7 ns | 115.6 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 495.8 ns | 550.2 ns | 763.1 ns | 750.3 ns | 1.3 µs | 3.8 µs | 15.9 µs |
| tan | 0.7+0.125i | 7.3 µs | 12.9 µs | 20.7 µs | 24.6 µs | 80.5 µs | 282.2 µs | 812.4 µs |
| tanh | 0.7+0.125i | 7.4 µs | 15.4 µs | 20.5 µs | 27.4 µs | 88.3 µs | 206.9 µs | 794.0 µs |
| tetragamma | 2.345+0.125i | 159.9 µs | 375.9 µs | 778.4 µs | 1.006 ms | 2.261 ms | 8.468 ms | 61.065 ms |
| tetragammainv | -1+0.125i | 6.868 ms | 9.304 ms | 11.557 ms | 14.075 ms | 22.240 ms | 55.539 ms | 262.156 ms |
| tri | 0.7 | 223.8 ns | 228.2 ns | 198.5 ns | 219.7 ns | 252.1 ns | 304.3 ns | 497.9 ns |
| trigamma | 2.345+0.125i | 138.5 µs | 332.9 µs | 641.2 µs | 772.1 µs | 2.119 ms | 7.528 ms | 34.858 ms |
| trigammainv | 1+0.125i | 6.374 ms | 8.889 ms | 11.005 ms | 10.184 ms | 22.106 ms | 47.478 ms | 205.542 ms |
| vercos | 0.7+0.125i | 5.9 µs | 13.6 µs | 17.0 µs | 23.3 µs | 67.7 µs | 181.0 µs | 627.1 µs |
| versin | 0.7+0.125i | 5.7 µs | 12.3 µs | 16.7 µs | 21.3 µs | 67.9 µs | 194.5 µs | 579.5 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 570.7 µs | 723.3 µs | 1.197 ms | 1.784 ms | 6.462 ms | 18.943 ms | 78.215 ms |
| zatahp (integer order) | -4, 0.75+0.125i | 348.7 µs | 454.2 µs | 574.7 µs | 1.267 ms | 3.179 ms | 9.571 ms | 47.788 ms |
| zeta | 2.345+0.125i | 259.7 µs | 221.2 µs | 326.3 µs | 520.4 µs | 1.660 ms | 6.076 ms | 32.307 ms |
| zeta_pair | 2.345+0.125i | 350.9 µs | 384.5 µs | 735.7 µs | 680.4 µs | 2.895 ms | 7.389 ms | 21.286 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 178.3 µs | 282.8 µs | 457.8 µs | 789.8 µs | 2.758 ms | 9.879 ms | 48.234 ms |
| zetainv | 2+0.125i | 12.672 ms | 12.030 ms | 14.742 ms | 14.353 ms | 20.715 ms | 32.862 ms | 73.521 ms |
| zetainvn | 0, 1 | 1.415 ms | 1.402 ms | 2.499 ms | 2.864 ms | 6.732 ms | 17.333 ms | 52.766 ms |
| zetap | 2.345+0.125i | 366.5 µs | 297.8 µs | 450.1 µs | 727.7 µs | 2.278 ms | 6.404 ms | 21.279 ms |
| zetapinv | -1+0.125i | 32.441 ms | 34.458 ms | 36.459 ms | 34.054 ms | 55.612 ms | 73.372 ms | 141.952 ms |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 19.6 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 29.4 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 60.4 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 26.6 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 14.0 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 48.7 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 34.9 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 35.5 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 32.9 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 163.8 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 174.3 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 226.9 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 229.8 ns |
| factorial | 5000 | 117.5 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 199.6 µs |
| fibonacci | 10000 | 3.4 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.6 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.5 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 63.9 µs |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 371.7 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.0 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 237.4 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 3.8 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 157.4 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 17.6 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.895 ms |
| partition | 5000 | 21.286 ms † |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.2 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 1.9 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 67.8 µs |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.913 ms |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 23.9 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 37.8 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 25.9 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 185.4 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 27.7 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 60.1 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 15.4 ns |

### number / unrestricted fraction

`number_t` uses native exact rational arithmetic. The operands below have large integer
numerators and denominators; parsing and canonical reduction precede timing. Every result
is checked to remain an exact fraction. Arithmetic cost depends on operand sizes and
cancellation, rather than a floating-point precision. These workloads use a 16384-bit
rational size budget so intermediate results remain exact; general transcendental
functions usually require inexact real or complex results.

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 23.9 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.2 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.5 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 4.6 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 34.4 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 2.3 µs |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 25.2 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.9 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.7 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 309.9 ns |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.2 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.1 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 458 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue coverage above comes from run 458, with compatible later timing updates. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 4.8 µs | 14.6 µs | 0.330× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 11.7 ns | 31.1 ns | 0.378× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 1.2 µs | 3.6 µs | 0.343× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 859.9 ns | 1.6 µs | 0.534× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 25.5 ns | 34.2 ns | 0.745× | 458 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 45.4 ns | 88.8 ns | 0.511× | 458 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 1.2 µs | 3.3 µs | 0.382× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 827.5 ns | 1.6 µs | 0.511× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 1.2 µs | 2.8 µs | 0.420× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 1.2 µs | 1.3 µs | 0.862× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 943.9 ns | 1.7 µs | 0.553× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 1.5 µs | 2.3 µs | 0.636× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 10.4 µs | 11.0 µs | 0.944× | 467 | 31/31 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 33.2 µs | 85.6 µs | 0.388× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 27.1 ns | 56.9 ns | 0.476× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 6.1 ns | 33.0 ns | 0.185× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 493.3 ns | 818.9 ns | 0.602× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 591.9 ns | 1.3 µs | 0.471× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 601.7 ns | 1.4 µs | 0.425× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 490.7 ns | 1.2 µs | 0.409× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 845.2 ns | 1.6 µs | 0.545× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 829.1 ns | 1.6 µs | 0.531× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 256.6 ns | 440.7 ns | 0.582× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 2.2 µs | 20.4 µs | 0.109× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 3.1 µs | 14.1 µs | 0.217× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 28.4 ns | 45.8 ns | 0.619× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 220.0 ns | 4.0 µs | 0.055× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 224.7 ns | 4.7 µs | 0.048× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 714.2 ns | 1.2 µs | 0.606× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 965.9 ns | 3.4 µs | 0.284× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 906.5 ns | 1.9 µs | 0.488× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 211.1 ns | 1.3 µs | 0.161× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 30.9 ns | 38.3 ns | 0.807× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 3.7 µs | 9.0 µs | 0.417× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 170.3 ns | 298.6 ns | 0.570× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 24.6 ns | 103.0 ns | 0.239× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 1.1 µs | 3.2 µs | 0.347× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 2.2 µs | 9.4 µs | 0.230× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 531.4 ns | 1.6 µs | 0.336× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 586.3 ns | 1.5 µs | 0.393× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 1.2 µs | 3.1 µs | 0.381× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 1.4 µs | 1.6 µs | 0.831× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 1.3 µs | 1.9 µs | 0.677× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 38.0 ns | 56.6 ns | 0.673× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 15.0 ns | 38.7 ns | 0.387× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 510.2 ns | 3.1 µs | 0.165× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 145.6 ns | 314.1 ns | 0.464× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 127.9 ns | 279.2 ns | 0.458× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 38.4 ns | 55.4 ns | 0.693× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 624.1 ns | 1.2 µs | 0.528× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 650.1 ns | 1.4 µs | 0.468× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 480.5 ns | 1.2 µs | 0.385× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 436.6 ns | 1.3 µs | 0.330× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 21.1 ns | 48.7 ns | 0.434× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 21.4 ns | 55.9 ns | 0.382× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 16.4 ns | 40.7 ns | 0.404× | 458 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 52.0 ns | 127.9 ns | 0.407× | 458 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 1.1 µs | 1.5 µs | 0.742× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 640.3 ns | 1.2 µs | 0.513× | 458 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 58.0 µs | 104.6 µs | 0.555× | 482 | 7/7 | MPFR 4.2.2; direct |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 15.6 µs | 52.4 µs | 0.297× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 36.7 µs | 95.3 µs | 0.385× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 63.9 µs | 148.3 µs | 0.431× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 126.2 µs | 221.8 µs | 0.569× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 467.3 µs | 630.5 µs | 0.741× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.329 ms | 2.636 ms | 0.884× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 8192 bits | 9.896 ms | 11.064 ms | 0.894× | 466 | 31/31 | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 17.8 ns | 44.0 ns | 0.404× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 17.2 ns | 42.9 ns | 0.400× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 20.6 ns | 48.5 ns | 0.425× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 19.9 ns | 44.0 ns | 0.453× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 21.5 ns | 48.1 ns | 0.446× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 44.7 ns | 161.1 ns | 0.277× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 8192 bits | 79.9 ns | 395.5 ns | 0.202× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 7.9 µs | 21.4 µs | 0.368× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 13.4 µs | 30.6 µs | 0.440× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 18.5 µs | 41.5 µs | 0.447× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 28.4 µs | 74.6 µs | 0.381× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 72.5 µs | 128.7 µs | 0.564× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 261.2 µs | 399.5 µs | 0.654× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 8192 bits | 1.060 ms | 1.239 ms | 0.855× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 3.3 µs | 7.8 µs | 0.427× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 6.8 µs | 10.9 µs | 0.622× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 12.7 µs | 17.9 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 17.6 µs | 24.9 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 41.1 µs | 53.6 µs | 0.766× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 134.8 µs | 152.4 µs | 0.885× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 8192 bits | 462.9 µs | 488.7 µs | 0.947× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 38.1 ns | 81.4 ns | 0.468× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 29.7 ns | 69.3 ns | 0.428× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 36.0 ns | 86.2 ns | 0.417× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 34.4 ns | 77.8 ns | 0.443× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 43.5 ns | 113.7 ns | 0.383× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 70.4 ns | 278.5 ns | 0.253× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 8192 bits | 122.3 ns | 593.7 ns | 0.206× | 458 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 127.6 ns | 173.9 ns | 0.734× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 199.4 ns | 225.6 ns | 0.884× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 306.2 ns | 377.6 ns | 0.811× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 493.7 ns | 495.5 ns | 0.996× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 1.0 µs | 1.4 µs | 0.719× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 1.7 µs | 3.4 µs | 0.506× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 8192 bits | 4.4 µs | 10.1 µs | 0.433× | 458 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 6.8 µs | 20.1 µs | 0.335× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 10.3 µs | 33.1 µs | 0.312× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 13.8 µs | 45.8 µs | 0.301× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 19.9 µs | 67.3 µs | 0.296× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 68.8 µs | 131.5 µs | 0.523× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 223.8 µs | 351.7 µs | 0.636× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 8192 bits | 997.6 µs | 1.202 ms | 0.830× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 5.1 µs † | 12.2 µs † | 0.413× † | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 6.5 µs | 11.5 µs | 0.563× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 10.8 µs | 16.0 µs | 0.679× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 17.2 µs | 23.3 µs | 0.738× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 39.4 µs | 46.8 µs | 0.842× | 465 | 31/31 | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 125.8 µs | 189.7 µs | 0.663× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 8192 bits | 444.7 µs | 462.3 µs | 0.962× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 6.0 µs † | 18.2 µs | 0.328× † | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 9.0 µs | 29.3 µs | 0.308× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 12.7 µs | 36.9 µs | 0.344× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 19.7 µs | 55.2 µs | 0.356× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 58.4 µs | 131.8 µs | 0.443× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 207.9 µs | 340.6 µs | 0.611× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 8192 bits | 989.6 µs | 1.210 ms | 0.818× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 5.8 µs | 18.3 µs | 0.319× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 10.9 µs | 30.7 µs | 0.353× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 13.7 µs | 36.7 µs | 0.374× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 20.4 µs | 58.3 µs | 0.350× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 67.6 µs | 126.2 µs | 0.535× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 224.7 µs | 320.4 µs | 0.701× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 8192 bits | 996.7 µs | 1.245 ms | 0.800× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 3.0 µs | 6.2 µs | 0.480× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 6.1 µs | 10.9 µs | 0.562× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 8.4 µs | 15.1 µs | 0.560× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 16.8 µs | 22.5 µs | 0.745× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 37.5 µs | 46.9 µs | 0.799× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 122.9 µs | 138.9 µs | 0.884× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 8192 bits | 434.8 µs | 445.9 µs | 0.975× | 466 | 31/31 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 5.2 µs | 8.2 µs | 0.627× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 14.5 µs | 19.2 µs | 0.757× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 24.2 µs | 31.9 µs | 0.759× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 48.8 µs | 61.7 µs | 0.791× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 174.1 µs | 251.6 µs | 0.692× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 891.0 µs | 992.0 µs | 0.898× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 8192 bits | 4.518 ms | 5.165 ms | 0.875× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 32.4 µs | 53.2 µs † | 0.610× † | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 60.2 µs | 87.5 µs | 0.688× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 93.1 µs | 138.8 µs | 0.671× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 165.8 µs | 248.0 µs | 0.668× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 491.1 µs | 1.163 ms | 0.422× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 2.037 ms | 3.952 ms | 0.515× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 8192 bits | 9.926 ms | 19.320 ms | 0.514× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 152.6 µs † | 156.3 µs | 0.976× † | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 222.8 µs | 335.7 µs | 0.664× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 392.3 µs | 553.7 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 749.8 µs | 972.1 µs | 0.771× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 2.232 ms | 3.351 ms | 0.666× | 465 | 31/31 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 10.857 ms | 17.229 ms | 0.630× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 8192 bits | 67.150 ms | 85.282 ms | 0.787× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 27.9 ns | 55.9 ns | 0.499× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 28.4 ns | 55.7 ns | 0.510× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 25.5 ns | 53.6 ns | 0.477× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 32.0 ns | 65.7 ns | 0.488× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 27.6 ns | 60.9 ns | 0.453× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 26.5 ns | 146.9 ns | 0.181× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 8192 bits | 25.8 ns | 323.0 ns | 0.080× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 17.0 ns | 36.5 ns | 0.467× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 19.8 ns | 41.1 ns | 0.482× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 22.0 ns | 44.8 ns | 0.491× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 22.4 ns | 54.1 ns | 0.415× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 26.5 ns | 63.6 ns | 0.416× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 37.5 ns | 142.1 ns | 0.264× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 8192 bits | 70.7 ns | 320.8 ns | 0.220× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 2.1 µs | 2.6 µs | 0.812× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 4.3 µs | 5.2 µs | 0.827× | 462 | 31/31 | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 8.1 µs | 10.1 µs | 0.800× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 13.5 µs | 15.5 µs | 0.869× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 40.9 µs | 46.7 µs | 0.875× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 124.6 µs | 181.1 µs | 0.688× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 8192 bits | 404.3 µs | 707.2 µs | 0.572× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 2.6 µs | 3.8 µs | 0.676× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 4.8 µs | 7.0 µs | 0.679× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 9.4 µs | 12.4 µs | 0.761× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 15.7 µs | 19.4 µs | 0.809× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 43.0 µs | 54.3 µs | 0.793× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 158.8 µs | 211.8 µs | 0.750× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 8192 bits | 450.0 µs | 731.4 µs | 0.615× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.7 µs | 4.1 µs | 0.661× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 5.4 µs | 7.2 µs | 0.743× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 10.5 µs | 13.3 µs | 0.790× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 16.2 µs | 46.2 µs † | 0.350× † | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 42.2 µs | 56.1 µs | 0.752× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 151.3 µs | 227.1 µs | 0.666× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 8192 bits | 444.8 µs | 664.5 µs | 0.669× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 2.0 µs | 3.3 µs | 0.593× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 4.3 µs | 7.4 µs | 0.583× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 7.9 µs | 12.0 µs | 0.660× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 13.6 µs | 21.0 µs | 0.648× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 39.3 µs | 56.4 µs | 0.697× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 132.1 µs | 210.8 µs | 0.627× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 8192 bits | 431.4 µs | 653.7 µs | 0.660× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 2.6 µs | 4.1 µs | 0.643× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 6.1 µs | 8.4 µs | 0.728× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 10.1 µs | 14.2 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 16.8 µs | 21.2 µs | 0.793× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 42.6 µs | 55.9 µs | 0.762× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 147.1 µs | 226.4 µs | 0.650× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 8192 bits | 449.9 µs | 750.7 µs | 0.599× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 2.8 µs | 4.1 µs | 0.677× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 6.0 µs | 8.1 µs | 0.745× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 9.9 µs | 14.0 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 15.7 µs | 20.8 µs | 0.756× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 41.2 µs | 56.3 µs | 0.731× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 153.6 µs | 239.8 µs | 0.640× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 8192 bits | 459.6 µs | 690.1 µs | 0.666× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 687.9 ns | 906.1 ns | 0.759× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 1.2 µs | 1.4 µs | 0.881× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 1.4 µs | 1.8 µs | 0.781× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.7 µs | 2.2 µs | 0.787× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 3.2 µs | 3.8 µs | 0.821× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 9.3 µs | 10.3 µs | 0.903× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 8192 bits | 22.5 µs | 25.5 µs | 0.882× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 29.3 µs | 122.7 µs | 0.239× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 78.9 µs | 332.8 µs | 0.237× | 474 | 31/31 | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 142.0 µs | 687.4 µs | 0.207× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 241.5 µs | 1.035 ms | 0.233× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 806.9 µs | 5.614 ms | 0.144× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 3.220 ms | 21.442 ms | 0.150× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 8192 bits | 16.119 ms | 128.445 ms | 0.125× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 28.8 µs | 121.2 µs | 0.238× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 64.7 µs | 368.8 µs | 0.175× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 109.2 µs | 636.4 µs | 0.172× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 175.3 µs | 1.015 ms | 0.173× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 619.9 µs | 5.040 ms | 0.123× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 2.496 ms | 21.399 ms | 0.117× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 8192 bits | 18.397 ms | 148.760 ms | 0.124× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 49.8 ns | 326.2 ns | 0.153× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 59.8 ns | 669.4 ns | 0.089× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 59.2 ns | 883.2 ns | 0.067× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 60.7 ns | 1.4 µs | 0.045× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 61.1 ns | 3.5 µs | 0.018× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 61.8 ns | 11.6 µs | 0.005× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 8192 bits | 77.8 ns | 36.5 µs | 0.002× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 11.5 µs | 18.6 µs | 0.618× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 23.8 µs | 55.8 µs | 0.427× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 45.7 µs | 85.4 µs | 0.535× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 94.1 µs | 114.2 µs | 0.825× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 396.6 µs | 499.9 µs | 0.793× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 1.546 ms | 2.281 ms | 0.678× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 8192 bits | 9.746 ms | 10.523 ms | 0.926× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 12.2 µs | 23.1 µs | 0.527× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 22.7 µs | 46.6 µs | 0.488× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 47.0 µs | 82.5 µs | 0.570× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 82.0 µs | 133.5 µs | 0.614× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 296.7 µs | 580.2 µs | 0.511× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.580 ms | 2.551 ms | 0.620× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 8192 bits | 10.857 ms | 11.843 ms | 0.917× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.4 µs | 3.1 µs | 0.782× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 5.4 µs | 6.7 µs | 0.809× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 9.3 µs | 11.4 µs | 0.822× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 14.4 µs | 17.7 µs | 0.816× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 31.9 µs | 70.1 µs | 0.455× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 99.6 µs | 204.9 µs | 0.486× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 8192 bits | 431.3 µs | 852.2 µs | 0.506× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 2.6 µs | 9.5 µs | 0.275× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 5.9 µs | 17.6 µs | 0.332× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 9.6 µs | 26.5 µs | 0.363× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 15.9 µs | 37.2 µs | 0.427× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 45.8 µs | 119.5 µs | 0.383× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 115.1 µs | 321.4 µs | 0.358× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 8192 bits | 443.7 µs | 1.271 ms | 0.349× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 2.6 µs | 4.0 µs | 0.650× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 5.9 µs | 7.6 µs | 0.772× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 8.9 µs | 12.1 µs | 0.737× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 15.3 µs | 18.9 µs | 0.810× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 43.6 µs | 55.9 µs | 0.780× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 98.7 µs | 210.8 µs | 0.468× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 8192 bits | 433.5 µs | 812.7 µs | 0.533× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 2.1 µs | 3.1 µs | 0.685× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 5.7 µs | 6.3 µs | 0.901× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 8.9 µs | 10.7 µs | 0.825× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 14.4 µs | 17.3 µs | 0.831× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 49.9 µs | 53.1 µs | 0.940× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 142.4 µs | 183.5 µs | 0.776× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 8192 bits | 538.2 µs | 737.9 µs | 0.729× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 25.1 ns | 35.4 ns | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 25.3 ns | 37.6 ns | 0.672× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 27.0 ns | 38.0 ns | 0.711× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 29.9 ns | 43.2 ns | 0.691× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 24.8 ns | 43.4 ns | 0.571× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 24.8 ns | 126.6 ns | 0.196× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 8192 bits | 26.8 ns | 336.9 ns | 0.080× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 34.9 µs | 39.7 µs | 0.877× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 72.0 µs | 102.4 µs | 0.703× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 139.0 µs | 198.1 µs | 0.702× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 255.3 µs | 312.8 µs | 0.816× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 734.7 µs | 1.021 ms | 0.720× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.879 ms | 5.395 ms | 0.719× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 8192 bits | 22.131 ms | 28.153 ms | 0.786× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 317.3 ns | 627.5 ns | 0.506× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 555.2 ns | 848.3 ns | 0.654× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 851.1 ns | 1.3 µs | 0.674× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.1 µs | 1.6 µs | 0.723× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.8 µs | 3.6 µs | 0.799× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 6.5 µs | 11.0 µs | 0.592× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 8192 bits | 21.2 µs | 32.2 µs | 0.658× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 148.6 ns | 224.2 ns | 0.663× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 224.8 ns | 268.5 ns | 0.837× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 322.4 ns | 375.0 ns | 0.860× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 508.1 ns | 544.2 ns | 0.934× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 1.6 µs | 1.6 µs | 0.981× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 4.9 µs | 5.0 µs | 0.980× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 8192 bits | 14.1 µs | 16.1 µs | 0.874× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 2.8 µs | 12.6 µs | 0.223× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 4.5 µs | 22.1 µs | 0.203× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 8.0 µs | 29.1 µs | 0.276× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 11.7 µs | 42.2 µs | 0.277× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 29.3 µs | 94.0 µs | 0.311× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 107.8 µs | 317.2 µs | 0.340× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 8192 bits | 460.7 µs | 852.3 µs | 0.540× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 47.7 µs † | 152.3 µs † | 0.313× † | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 78.7 µs | 112.2 µs | 0.701× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 125.7 µs | 193.2 µs | 0.651× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 195.5 µs | 291.4 µs | 0.671× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 683.1 µs | 1.064 ms | 0.642× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 4.145 ms | 5.050 ms | 0.821× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 8192 bits | 20.497 ms | 25.777 ms | 0.795× | 466 | 31/31 | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 3.2 µs | 6.2 µs | 0.516× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 3.8 µs | 8.0 µs | 0.477× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 6.7 µs | 13.1 µs | 0.514× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 10.1 µs | 18.5 µs | 0.547× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 28.4 µs | 46.0 µs | 0.616× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 121.9 µs | 129.3 µs | 0.943× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 8192 bits | 415.3 µs | 481.6 µs | 0.862× | 466 | 31/31 | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 3.2 µs | 6.1 µs | 0.516× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 4.1 µs | 9.0 µs | 0.461× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 6.6 µs | 12.4 µs | 0.528× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 10.7 µs | 18.5 µs | 0.577× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 29.7 µs | 48.1 µs | 0.617× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 125.9 µs | 133.8 µs | 0.941× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 8192 bits | 446.2 µs | 454.0 µs | 0.983× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 3.4 µs | 14.6 µs | 0.230× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 4.3 µs | 22.7 µs | 0.190× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 6.7 µs | 27.5 µs | 0.243× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 11.4 µs | 40.3 µs | 0.283× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 30.8 µs | 115.1 µs | 0.267× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 126.7 µs | 273.9 µs | 0.463× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 8192 bits | 484.0 µs | 962.0 µs | 0.503× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 3.6 µs | 6.5 µs | 0.556× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 6.0 µs | 11.1 µs | 0.536× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 9.4 µs | 17.2 µs | 0.546× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 17.4 µs | 22.4 µs | 0.774× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 43.7 µs | 53.0 µs | 0.823× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 124.9 µs | 132.6 µs | 0.942× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 8192 bits | 450.5 µs | 468.3 µs | 0.962× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 3.1 µs | 6.1 µs | 0.515× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 4.6 µs | 11.5 µs | 0.401× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 6.7 µs | 13.9 µs | 0.479× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 13.2 µs | 22.1 µs | 0.600× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 32.2 µs | 50.5 µs | 0.638× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 128.2 µs | 176.8 µs | 0.725× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 8192 bits | 449.3 µs | 489.2 µs | 0.918× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 78.7 ns | 85.7 ns | 0.918× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 144.0 ns | 196.7 ns | 0.732× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 164.2 ns | 266.3 ns | 0.617× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 255.1 ns | 398.8 ns | 0.640× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 597.7 ns | 1.1 µs | 0.541× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 1.4 µs | 3.2 µs | 0.449× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 8192 bits | 3.8 µs | 9.6 µs | 0.403× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 15.1 ns | 38.9 ns | 0.389× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 21.9 ns | 45.9 ns | 0.477× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 21.3 ns | 34.7 ns | 0.612× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 18.4 ns | 35.3 ns | 0.520× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 27.0 ns | 52.1 ns | 0.519× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 39.5 ns | 155.3 ns | 0.255× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 8192 bits | 72.0 ns | 342.7 ns | 0.210× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 871.0 ns | 9.5 µs | 0.091× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 2.4 µs | 16.1 µs | 0.148× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 3.7 µs | 27.0 µs | 0.137× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 6.8 µs | 42.0 µs | 0.162× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 14.2 µs | 110.1 µs | 0.129× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 59.0 µs | 335.3 µs | 0.176× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 8192 bits | 141.1 µs | 1.126 ms | 0.125× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 225.6 ns | 327.0 ns | 0.690× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 411.3 ns | 788.6 ns | 0.522× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 540.3 ns | 693.5 ns | 0.779× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 921.5 ns | 1.0 µs | 0.891× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 1.9 µs | 3.1 µs | 0.629× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 5.3 µs | 9.7 µs | 0.543× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 8192 bits | 13.4 µs | 24.0 µs | 0.560× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 196.1 ns | 386.1 ns | 0.508× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 389.6 ns | 604.8 ns | 0.644× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 560.9 ns | 727.3 ns | 0.771× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 944.0 ns | 1.1 µs | 0.870× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 1.9 µs | 3.2 µs | 0.594× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 5.0 µs | 7.5 µs | 0.669× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 8192 bits | 13.2 µs | 25.7 µs | 0.512× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 31.0 ns | 68.7 ns | 0.452× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 31.4 ns | 58.5 ns | 0.536× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 31.8 ns | 66.6 ns | 0.478× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 31.5 ns | 58.7 ns | 0.536× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 31.1 ns | 67.5 ns | 0.461× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 31.6 ns | 173.4 ns | 0.182× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 8192 bits | 29.5 ns | 341.1 ns | 0.087× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 3.0 µs | 3.4 µs | 0.874× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 4.6 µs | 5.3 µs | 0.853× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 8.0 µs | 14.2 µs † | 0.563× † | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 15.5 µs | 17.1 µs | 0.908× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 42.3 µs | 50.2 µs | 0.842× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 146.6 µs | 212.1 µs | 0.691× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 8192 bits | 413.5 µs | 721.9 µs | 0.573× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 3.1 µs | 4.2 µs | 0.740× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 4.3 µs | 6.7 µs | 0.648× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 10.9 µs | 12.3 µs | 0.887× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 14.5 µs | 25.4 µs | 0.572× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 40.8 µs | 58.5 µs | 0.698× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 143.6 µs | 233.7 µs | 0.614× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 8192 bits | 435.9 µs | 593.8 µs | 0.734× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 2.2 µs | 3.4 µs | 0.647× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 4.7 µs | 6.4 µs | 0.732× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 9.7 µs | 12.3 µs | 0.787× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 17.7 µs | 21.3 µs | 0.832× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 40.3 µs | 45.3 µs | 0.890× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 151.1 µs | 197.9 µs | 0.763× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 8192 bits | 457.0 µs | 722.0 µs | 0.633× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 2.3 µs | 3.5 µs | 0.650× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 5.1 µs | 6.7 µs | 0.763× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 10.2 µs | 13.6 µs | 0.751× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 19.0 µs | 26.3 µs † | 0.720× † | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 33.9 µs | 49.5 µs | 0.684× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 108.3 µs | 194.6 µs | 0.557× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 8192 bits | 449.0 µs | 644.3 µs | 0.697× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 70.5 ns | 90.1 ns | 0.782× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 104.7 ns | 131.3 ns | 0.797× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 174.4 ns | 226.5 ns | 0.770× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 228.4 ns | 293.0 ns | 0.780× | 464 | 31/31 | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 558.6 ns | 600.4 ns | 0.930× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.4 µs | 2.0 µs | 0.701× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 8192 bits | 4.2 µs | 5.7 µs | 0.727× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 243.5 ns | 326.8 ns | 0.745× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 373.1 ns | 432.2 ns | 0.863× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 531.6 ns | 585.0 ns | 0.909× | 463 | 31/31 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 661.1 ns | 916.8 ns | 0.721× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 1.3 µs | 1.5 µs | 0.906× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 3.3 µs | 3.5 µs | 0.947× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 8192 bits | 9.7 µs | 10.9 µs | 0.884× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 27.3 ns | 48.3 ns | 0.564× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 26.9 ns | 64.0 ns | 0.420× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 27.8 ns | 53.3 ns | 0.522× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 33.4 ns | 78.2 ns | 0.428× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 34.9 ns | 114.2 ns | 0.306× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 35.1 ns | 216.4 ns | 0.162× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 8192 bits | 47.2 ns | 457.4 ns | 0.103× | 458 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 127.9 ns | 184.2 ns | 0.695× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 209.5 ns | 258.9 ns | 0.809× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 302.8 ns | 377.9 ns | 0.801× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 404.5 ns | 465.4 ns | 0.869× | 464 | 31/31 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 754.3 ns | 1.3 µs | 0.565× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 1.6 µs | 3.2 µs | 0.491× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 8192 bits | 4.0 µs | 10.9 µs | 0.369× | 458 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 3.0 µs | 4.2 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 5.9 µs | 8.0 µs | 0.732× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 9.1 µs | 11.8 µs | 0.773× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 13.8 µs | 16.5 µs | 0.838× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 47.6 µs | 57.9 µs | 0.823× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 137.7 µs | 246.2 µs | 0.559× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 8192 bits | 483.6 µs | 780.0 µs | 0.620× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 3.3 µs | 3.6 µs | 0.915× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 6.3 µs | 6.8 µs | 0.927× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 9.0 µs | 12.3 µs | 0.735× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 13.8 µs | 16.2 µs | 0.855× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 46.6 µs | 59.2 µs | 0.788× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 132.9 µs | 213.7 µs | 0.622× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 8192 bits | 611.6 µs | 659.1 µs | 0.928× | 458 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 78.9 µs | 948.3 µs | 0.083× | 598 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 90.4 µs | 4.070 ms | 0.022× | 599 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 126.3 µs | 8.928 ms | 0.014× | 588 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 207.2 µs | 21.261 ms | 0.010× | 600 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 606.0 µs | 132.855 ms | 0.005× | 601 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 1.934 ms | 867.349 ms | 0.002× | 602 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 8192 bits | 4.856 ms | 6.029 s | 0.001× | 603 | 7/7 | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 13.5 µs | 64.4 µs | 0.209× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 22.4 µs | 97.0 µs | 0.231× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 43.4 µs † | 186.3 µs † | 0.233× † | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 62.3 µs | 98.7 µs | 0.631× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 121.4 µs | 191.6 µs | 0.634× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 381.5 µs | 519.3 µs | 0.735× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 8192 bits | 1.453 ms | 1.673 ms | 0.868× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 11.9 µs | 44.1 µs | 0.269× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 19.0 µs | 82.4 µs | 0.231× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 28.8 µs | 104.6 µs | 0.275× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 50.6 µs | 85.4 µs | 0.592× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 125.2 µs | 350.1 µs | 0.358× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 429.9 µs | 489.6 µs | 0.878× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 8192 bits | 1.317 ms | 1.515 ms | 0.870× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 106.4 ns | 131.9 ns | 0.807× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 124.4 ns | 138.9 ns | 0.896× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 132.7 ns | 144.3 ns | 0.920× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 130.2 ns | 223.2 ns | 0.583× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 133.8 ns | 321.4 ns | 0.416× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 150.9 ns | 656.1 ns | 0.230× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 8192 bits | 190.0 ns | 1.3 µs | 0.150× | 458 | 7/7 | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 452.0 ns | 573.4 ns | 0.788× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 658.9 ns | 920.3 ns | 0.716× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 824.9 ns | 1.3 µs | 0.618× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 907.0 ns | 2.3 µs | 0.386× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.4 µs | 3.1 µs | 0.444× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.1 µs | 7.7 µs | 0.400× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 8192 bits | 10.5 µs | 16.7 µs | 0.625× | 458 | 7/7 | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 11.5 µs | 61.3 µs | 0.188× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 25.3 µs | 132.7 µs | 0.191× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 26.2 µs | 119.4 µs | 0.220× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 42.0 µs | 170.4 µs | 0.247× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 115.6 µs | 361.9 µs | 0.319× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 437.6 µs | 623.6 µs | 0.702× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 8192 bits | 1.377 ms | 1.534 ms | 0.898× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 13.4 µs | 49.8 µs | 0.268× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 24.9 µs | 94.1 µs | 0.265× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 39.4 µs | 103.8 µs | 0.380× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 58.8 µs | 159.8 µs | 0.368× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 121.9 µs | 375.1 µs | 0.325× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 469.5 µs | 1.205 ms | 0.390× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 8192 bits | 1.446 ms | 1.632 ms | 0.886× | 461 | 31/31 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 10.3 µs | 49.0 µs | 0.210× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 24.0 µs † | 92.2 µs | 0.261× † | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 29.0 µs | 120.9 µs | 0.240× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 42.1 µs | 156.7 µs | 0.269× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 108.0 µs | 420.2 µs | 0.257× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 479.1 µs | 947.0 µs | 0.506× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 8192 bits | 1.716 ms | 3.027 ms | 0.567× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 8.3 µs | 43.1 µs | 0.194× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 19.6 µs | 84.3 µs | 0.233× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 34.5 µs | 94.1 µs | 0.367× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 39.0 µs | 149.1 µs | 0.262× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 106.0 µs | 342.1 µs | 0.310× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 466.3 µs | 1.099 ms | 0.424× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 8192 bits | 1.505 ms | 3.470 ms | 0.434× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 66.1 ns | 83.6 ns | 0.792× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 65.6 ns | 84.9 ns | 0.772× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 67.0 ns | 88.8 ns | 0.754× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 65.6 ns | 99.3 ns | 0.661× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 72.4 ns | 244.6 ns | 0.296× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 87.0 ns | 390.1 ns | 0.223× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 8192 bits | 125.6 ns | 902.4 ns | 0.139× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 5.8 µs | 20.3 µs | 0.284× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 8.6 µs | 15.2 µs | 0.567× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 17.1 µs | 28.5 µs | 0.601× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 23.2 µs | 44.7 µs | 0.518× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 74.4 µs | 128.3 µs | 0.580× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 188.5 µs | 409.7 µs | 0.460× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 8192 bits | 641.1 µs | 1.182 ms | 0.543× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 6.0 µs | 9.2 µs | 0.648× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 10.0 µs | 14.6 µs | 0.687× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 17.3 µs | 24.9 µs | 0.694× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 21.9 µs | 85.8 µs | 0.255× | 470 | 31/31 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 67.2 µs | 101.3 µs | 0.664× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 190.7 µs | 307.9 µs | 0.619× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 8192 bits | 665.0 µs | 1.155 ms | 0.576× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 725.0 ns | 6.8 µs | 0.106× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 805.9 ns | 9.4 µs | 0.086× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 778.9 ns | 17.4 µs | 0.045× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.3 µs | 23.7 µs | 0.054× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 5.3 µs | 50.5 µs | 0.105× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 14.1 µs † | 136.7 µs | 0.103× † | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 8192 bits | 52.2 µs | 386.6 µs | 0.135× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 6.6 µs | 10.1 µs | 0.653× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 9.1 µs | 21.7 µs | 0.420× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 17.7 µs | 43.7 µs | 0.404× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 20.7 µs | 57.6 µs | 0.360× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 64.3 µs | 212.0 µs | 0.303× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 169.7 µs | 761.3 µs | 0.223× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 8192 bits | 502.1 µs | 2.109 ms | 0.238× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 958.7 ns | 2.0 µs | 0.479× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 1.1 µs | 2.3 µs | 0.463× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 1.5 µs | 3.1 µs | 0.477× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 1.9 µs | 3.9 µs | 0.473× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 2048 bits | 4.0 µs | 5.9 µs | 0.677× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 4096 bits | 10.2 µs | 13.3 µs | 0.765× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 8192 bits | 30.8 µs | 39.4 µs | 0.782× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 9.5 µs | 27.4 µs | 0.346× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 15.4 µs | 45.6 µs | 0.338× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 25.3 µs | 58.0 µs | 0.437× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 45.5 µs | 95.0 µs | 0.479× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 136.3 µs | 224.1 µs | 0.608× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 494.2 µs | 798.0 µs | 0.619× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 8192 bits | 1.254 ms | 1.871 ms | 0.670× | 461 | 31/31 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 10.6 µs | 20.8 µs | 0.510× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 13.8 µs | 32.3 µs | 0.429× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 30.3 µs | 51.1 µs | 0.594× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 43.1 µs | 68.6 µs | 0.629× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 125.8 µs | 175.2 µs | 0.718× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 407.9 µs | 517.6 µs | 0.788× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 8192 bits | 1.186 ms | 1.512 ms | 0.785× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 10.1 µs | 20.7 µs | 0.486× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 17.3 µs | 32.5 µs | 0.531× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 23.5 µs | 44.6 µs | 0.527× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 44.4 µs | 69.6 µs | 0.638× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 124.8 µs | 179.3 µs | 0.696× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 417.8 µs | 527.2 µs | 0.793× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 8192 bits | 1.198 ms | 1.512 ms | 0.792× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 8.9 µs | 26.8 µs | 0.331× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 17.7 µs | 251.9 µs † | 0.070× † | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 26.1 µs | 61.8 µs | 0.423× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 36.0 µs | 99.6 µs | 0.361× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 124.4 µs | 236.3 µs | 0.526× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 412.8 µs | 677.7 µs | 0.609× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 8192 bits | 1.243 ms | 2.034 ms | 0.611× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 361.8 ns | 469.6 ns | 0.770× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 440.4 ns | 605.9 ns | 0.727× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 496.3 ns | 1.2 µs | 0.417× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 685.6 ns | 2.1 µs | 0.322× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.4 µs | 3.3 µs | 0.417× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.0 µs | 7.3 µs | 0.407× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 8192 bits | 14.7 µs † | 19.1 µs | 0.766× † | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 70.7 ns | 103.4 ns | 0.683× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 55.1 ns | 76.6 ns | 0.720× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 61.5 ns | 104.3 ns | 0.589× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 69.4 ns | 114.2 ns | 0.608× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 66.9 ns | 196.5 ns | 0.340× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 79.5 ns | 400.0 ns | 0.199× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 8192 bits | 128.8 ns | 958.1 ns | 0.134× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 21.5 µs | 36.3 µs | 0.592× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 33.9 µs | 68.0 µs | 0.499× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 55.2 µs | 104.1 µs | 0.530× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 102.0 µs | 163.3 µs | 0.624× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 215.6 µs | 500.7 µs | 0.431× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 788.5 µs | 1.605 ms | 0.491× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 8192 bits | 2.194 ms | 4.650 ms | 0.472× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 1.0 µs | 1.5 µs | 0.671× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 1.2 µs | 2.0 µs | 0.600× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 1.5 µs | 2.7 µs | 0.538× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 2.1 µs | 3.5 µs | 0.598× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 4.8 µs | 7.1 µs | 0.675× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 10.9 µs | 22.6 µs | 0.483× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 8192 bits | 31.4 µs | 40.5 µs | 0.777× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 962.7 ns | 1.5 µs | 0.653× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 1.6 µs | 2.6 µs | 0.608× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 1.5 µs | 3.0 µs | 0.483× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 2.1 µs | 3.8 µs | 0.550× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 4.6 µs | 7.4 µs | 0.621× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 10.3 µs | 20.4 µs | 0.507× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 8192 bits | 30.7 µs | 41.9 µs | 0.732× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 5.4 µs | 17.3 µs | 0.311× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 9.6 µs | 16.6 µs | 0.580× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 17.6 µs | 30.4 µs | 0.579× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 25.6 µs | 43.4 µs | 0.590× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 70.6 µs | 123.5 µs | 0.572× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 231.3 µs | 595.0 µs | 0.389× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 8192 bits | 608.0 µs | 1.058 ms | 0.575× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 5.7 µs | 8.4 µs | 0.676× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 9.8 µs | 13.9 µs | 0.702× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 18.3 µs | 26.2 µs | 0.699× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 24.6 µs | 106.5 µs | 0.231× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 70.6 µs | 101.8 µs | 0.694× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 234.0 µs | 418.9 µs | 0.559× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 8192 bits | 608.6 µs | 1.158 ms | 0.525× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 322.6 ns | 662.5 ns | 0.487× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 424.0 ns | 926.5 ns | 0.458× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 448.8 ns | 1.1 µs | 0.415× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 438.7 ns | 1.0 µs | 0.422× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 1.2 µs | 2.2 µs | 0.557× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 2.0 µs | 4.7 µs | 0.421× | 471 | 31/31 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 8192 bits | 5.9 µs | 11.3 µs | 0.516× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.3 µs | 1.4 µs | 0.932× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 1.5 µs | 2.3 µs | 0.681× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 2.2 µs | 2.8 µs | 0.760× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 2.6 µs | 3.3 µs | 0.789× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 6.1 µs | 6.7 µs | 0.912× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 14.2 µs | 15.4 µs | 0.917× | 460 | 31/31 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 8192 bits | 42.2 µs | 44.6 µs | 0.948× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 89.6 ns | 112.3 ns | 0.797× | 459 | 31/31 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 117.2 ns | 132.0 ns | 0.888× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 119.3 ns | 139.8 ns | 0.853× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 101.0 ns | 137.7 ns | 0.733× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 98.8 ns | 284.4 ns | 0.347× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 123.7 ns | 710.8 ns | 0.174× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 8192 bits | 115.6 ns | 1.1 µs | 0.105× | 458 | 7/7 | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 495.8 ns | 605.7 ns | 0.819× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 550.2 ns | 1.0 µs | 0.548× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 763.1 ns | 1.6 µs | 0.463× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 750.3 ns | 2.0 µs | 0.374× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.3 µs | 3.2 µs | 0.421× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.8 µs | 7.0 µs | 0.545× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 8192 bits | 15.9 µs | 26.6 µs | 0.598× | 458 | 7/7 | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 7.3 µs | 14.6 µs | 0.500× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 12.9 µs | 23.3 µs | 0.552× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 20.7 µs | 41.0 µs | 0.506× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 24.6 µs | 45.2 µs | 0.544× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 80.5 µs | 149.5 µs | 0.539× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 282.2 µs | 630.0 µs | 0.448× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 8192 bits | 812.4 µs | 1.244 ms | 0.653× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 7.4 µs | 34.1 µs | 0.216× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 15.4 µs | 29.1 µs † | 0.528× † | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 20.5 µs | 97.3 µs | 0.210× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 27.4 µs | 41.2 µs | 0.665× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 88.3 µs | 125.4 µs | 0.704× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 206.9 µs | 352.7 µs | 0.587× | 460 | 31/31 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 8192 bits | 794.0 µs | 1.472 ms | 0.539× | 458 | 7/7 | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 19.6 ns | 37.2 ns | 0.527× | 458 | 7/7 | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 29.4 ns | 64.4 ns | 0.456× | 458 | 7/7 | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 60.4 ns | 76.9 ns | 0.786× | 458 | 7/7 | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 26.6 ns | 41.9 ns | 0.634× | 458 | 7/7 | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 48.7 ns | 72.3 ns | 0.674× | 458 | 7/7 | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 34.9 ns | 46.3 ns | 0.753× | 458 | 7/7 | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 35.5 ns | 36.5 ns | 0.972× | 458 | 7/7 | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 163.8 ns | 184.3 ns | 0.889× | 458 | 7/7 | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 174.3 ns | 197.3 ns | 0.884× | 458 | 7/7 | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 226.9 ns | 269.2 ns | 0.843× | 458 | 7/7 | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 229.8 ns | 265.9 ns | 0.864× | 458 | 7/7 | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 117.5 µs | 123.3 µs | 0.953× | 458 | 7/7 | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 3.4 µs | 6.3 µs | 0.543× | 458 | 7/7 | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.6 µs | 3.5 µs | 0.758× | 458 | 7/7 | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.5 µs | 3.9 µs | 0.893× | 458 | 7/7 | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 63.9 µs | 533.7 µs | 0.120× | 458 | 7/7 | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.0 µs | 3.8 µs | 0.779× | 458 | 7/7 | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 237.4 ns | 250.2 ns | 0.949× | 458 | 7/7 | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 157.4 ns | 193.8 ns | 0.812× | 458 | 7/7 | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 17.6 ns | 37.2 ns | 0.473× | 458 | 7/7 | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.895 ms | 4.405 ms | 0.884× | 458 | 7/7 | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.2 µs | 3.0 µs | 0.710× | 458 | 7/7 | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 1.9 µs | 2.6 µs | 0.705× | 458 | 7/7 | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 67.8 µs | 118.0 µs | 0.574× | 458 | 7/7 | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 37.8 ns | 49.0 ns | 0.771× | 458 | 7/7 | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 25.9 ns | 45.0 ns | 0.575× | 458 | 7/7 | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 185.4 ns | 275.2 ns | 0.674× | 458 | 7/7 | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 27.7 ns | 56.8 ns | 0.487× | 458 | 7/7 | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 60.1 ns | 70.4 ns | 0.853× | 458 | 7/7 | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 23.9 ns | 114.4 ns | 0.209× | 458 | 7/7 | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.2 µs | 5.6 µs | 0.564× | 458 | 7/7 | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.5 µs | 5.0 µs | 0.706× | 458 | 7/7 | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 4.6 µs | 6.6 µs | 0.706× | 458 | 7/7 | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 34.4 ns | 118.2 ns | 0.291× | 458 | 7/7 | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.3 µs | 2.8 µs | 0.849× | 458 | 7/7 | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 25.2 ns | 107.9 ns | 0.234× | 458 | 7/7 | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.9 µs | 3.8 µs | 0.771× | 458 | 7/7 | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.7 µs | 3.5 µs | 0.758× | 458 | 7/7 | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 309.9 ns | 404.1 ns | 0.767× | 458 | 7/7 | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.2 µs | 4.3 µs | 0.759× | 458 | 7/7 | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.1 µs | 4.6 µs | 0.683× | 458 | 7/7 | GMP 6.3.0; composition |

### Comparison run provenance

Reference pairs use both timings from their stated run. Source fingerprints also include newer native-only refreshes;
an em dash marks a run without a reference worker. Older observations remain historical evidence, not a claim about
unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 458 | 2026-12-31T16:27:32.809Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 459 | 2026-12-31T17:07:46.189Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 460 | 2026-12-31T17:07:48.808Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 461 | 2026-12-31T17:07:52.032Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 462 | 2026-12-31T17:07:55.109Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 463 | 2026-12-31T17:07:57.459Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 464 | 2026-12-31T17:07:59.681Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 465 | 2026-12-31T17:08:03.300Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 466 | 2026-12-31T17:08:07.403Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 467 | 2026-12-31T17:08:16.285Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 470 | 2026-12-31T17:10:13.623Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 471 | 2026-12-31T17:10:16.826Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 474 | 2026-12-31T17:10:47.150Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 482 | 2026-12-31T18:20:20.511Z | `a2f9ce4df862417a5a8a0ce408607bdcdce90647ca23941afc5f687c1f7fc960` | `4d4d816031b5d6e53f9922b32c607ea08a016c7c22b24dd1d81d09009b898aa8` | `500bba6dce53325e70d2f229f556a7f0c8f568c7ca3d7604936096feb9719986` |
| 570 | 2026-12-31T22:26:36.777Z | `2ee6e7ff42b6642e111101075570b9326e097afb9159984d11532e37e0c71723` | `984f976df0cd4f80d0e19149f3a1014729e32fd2bfaf36b91df8c2cb16526174` | `121728d5a8a2fc119b6d263f2497fb66930f2c22e2853fbf774fd760cc2c478d` |
| 571 | 2026-12-31T22:27:00.220Z | `2ee6e7ff42b6642e111101075570b9326e097afb9159984d11532e37e0c71723` | `984f976df0cd4f80d0e19149f3a1014729e32fd2bfaf36b91df8c2cb16526174` | `121728d5a8a2fc119b6d263f2497fb66930f2c22e2853fbf774fd760cc2c478d` |
| 581 | 2026-12-31T22:49:53.431Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 582 | 2026-12-31T22:50:11.161Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 583 | 2026-12-31T22:50:28.244Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 584 | 2026-12-31T22:50:47.931Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 585 | 2026-12-31T22:51:05.284Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 588 | 2026-12-31T23:04:59.439Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 598 | 2026-12-31T23:08:22.008Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 599 | 2026-12-31T23:08:23.220Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 600 | 2026-12-31T23:08:24.476Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 601 | 2026-12-31T23:08:26.243Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 602 | 2026-12-31T23:08:28.474Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 603 | 2026-12-31T23:08:39.156Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 607 | 2026-12-31T23:49:31.457Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 608 | 2026-12-31T23:50:13.801Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 609 | 2026-12-31T23:50:27.112Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 610 | 2026-12-31T23:50:35.655Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 611 | 2026-12-31T23:50:42.153Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 612 | 2026-12-31T23:50:48.577Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 613 | 2026-12-31T23:50:54.980Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 616 | 2027-01-01T08:16:24.055Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 617 | 2027-01-01T08:26:23.159Z | `16877dc5a395e0b0902d088a8247240236ca12b3512518f3cc302dce9d78ba57` | `d260d87f98e040bf5dce6317c6fe99ab8c5cea22f5c6764b9a166795f4ddee71` | — |
| 618 | 2027-01-01T08:31:19.857Z | `fdffdea22a7b902244c0b1f16f5f7324dc1c35d4c37bf529c53f781750048029` | `f1d34a8422eb6a4f7a0fa1692f326776f324431810e97a7237120e45dd0e8218` | — |
| 619 | 2027-01-01T08:55:24.965Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 620 | 2027-01-01T09:07:03.064Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 621 | 2027-01-01T09:08:47.206Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 622 | 2027-01-01T09:12:07.018Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 623 | 2027-01-01T09:12:13.506Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 624 | 2027-01-01T09:23:24.495Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 625 | 2027-01-01T09:24:15.506Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 626 | 2027-01-01T11:30:11.454Z | `9d2cc508f49af69b24dd7c1c8ba5a562dc553495d8eb3f814def50f57e8aa3c2` | `4fc713993f440b243f964e26923cc4503a16d5694f6237c224f132d72dbfaf51` | — |
| 627 | 2027-01-01T12:31:32.406Z | `70a7ac12db3ee21bff6a4180ed9eaadadb8f57c2cb9d028c3a20cede64f520df` | `ba43715a674f8c9dff7b37b5a797d7ae3b682d1dff9070093d52b81ddb4f7733` | — |
| 628 | 2027-01-01T14:24:59.816Z | `fa3e29d53d40b9711cee2bdd2398ed73efe1784c95f68564917a06cf1b7c984c` | `c1f5984ef6b8747d6f0b1d71e0bd48bb6820a4e8d4c841c09afc0bb50a0dc9e7` | — |
| 629 | 2027-01-01T15:35:04.315Z | `2d7cfef39347b82518e8871068a06e28b92c25b2fb020d1c0c0c62ee5c62e9ed` | `cd53fbbab9cd42ee55a765b59e69374f7953f83b8fd05cb484d715a05a197c6a` | — |
| 630 | 2027-01-01T15:35:19.832Z | `2d7cfef39347b82518e8871068a06e28b92c25b2fb020d1c0c0c62ee5c62e9ed` | `cd53fbbab9cd42ee55a765b59e69374f7953f83b8fd05cb484d715a05a197c6a` | — |
| 631 | 2027-01-01T15:42:28.353Z | `2d7cfef39347b82518e8871068a06e28b92c25b2fb020d1c0c0c62ee5c62e9ed` | `cd53fbbab9cd42ee55a765b59e69374f7953f83b8fd05cb484d715a05a197c6a` | — |
| 632 | 2027-01-01T15:42:31.084Z | `2d7cfef39347b82518e8871068a06e28b92c25b2fb020d1c0c0c62ee5c62e9ed` | `cd53fbbab9cd42ee55a765b59e69374f7953f83b8fd05cb484d715a05a197c6a` | — |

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
