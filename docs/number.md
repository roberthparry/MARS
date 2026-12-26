# `number_t`

`number_t` is MARS's generic numeric value cluster.

With `number-t.h` included, the [format module](format.md) accepts `FMT(number_value)` with native `n`/`N`
presentations. It borrows the handle and preserves its backend precision and
exact output, including Unicode fractions; callers retain normal ownership.
Use `fmt_arg_number()` for an explicit binding. No additional formatting
header or runtime registration is needed. Capturing allocates no memory;
the immutable module-owned adapter validates presentations and preserves native
rendering and borrowing rules.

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

## Implementation organisation

The public API is declared in `include/number-t.h`. Numerical code lives in
`src/number/`, with private concrete modules grouped by responsibility:

- `numz/` supplies exact integers and their portable or selected assembly kernels.
- `numq/` supplies reduced rational arithmetic.
- `numf/` supplies real floating-point arithmetic and mathematical kernels.
- `numr/` groups real integer, rational and floating values.
- `numc/` supplies complex values with two independently represented real components.

The `number_*.c` files coordinate these modules, ownership, precision, presentation
and mathematical families. Their dispatch, concrete-value interfaces and mathematical work declarations
belong to `src/number/internal/`, for Number's implementation and its own verification clients.
Other modules use only three declaration-only facades in `src/internal/`: `number_internal.h`
for symbolic identities, precision conversion and scoped results; `number_format_internal.h`
for native presentation; and `number_storage_internal.h` for lossless session records.
These facades expose numerical handles and bounded views, rather than backend layouts or dispatch tables.
Concrete storage remains private to its owning module.
Applications include `number-t.h` and use the ordinary public ownership rules.
The ordinary Number regression target builds without external numerical development libraries.
Live GMP, MPFR and MPC comparisons remain available through `make -j1 bench-reference-tests`,
with their original cases retained in a separate reference build; see [Testing MARS](testing.md#optional-reference-benchmarks).
The main Makefile compiles the numerical objects directly into the MARS and Marscalc libraries.
Shared build rules in `packaging/number.mk` select portable or native kernels for both the full
repository and calculator-only source distributions; they also track each C source's actual header
dependencies. The optional developer checks and comparative benchmarks have their own coordinators
under `tests/number/native/` and `bench/number/native/`, as described in [Testing MARS](testing.md).
The native handle has a new binary layout: rebuild C consumers against the current
header and library, as described in the [build guide](building.md).

The former GNU-backed implementation is retained under `bench/number/reference/`
for independent numerical verification and comparative benchmarks. Backend-specific
notes below that refer to GMP, MPFR or MPC describe that archived implementation.
They do not introduce a production dependency on those libraries. Historical
timings remain recorded separately from native implementation qualification.

Native application snapshots, including [Marscalc sessions](marscalc.md#what-is-remembered),
retain numeric representations independently of display text: exact fractions,
native floating-point words, signed zeros and floating significands with their
original precision. Restoring a snapshot does not re-evaluate expressions or
resample a saved random value. Exact rational components remain exact even when
the caller's current arithmetic precision is smaller than their denominators.
Marscalc uses the same lossless records for its retained Undo and Redo values,
including when those histories are restored after reopening the application.
The storage codec is a controlled internal
interface; `num_to_string()` remains the ordinary display conversion API.

Native qfloat construction retains the complete supplied value with a 106-bit
working precision, including any small low component. Cloning or increasing its
precision preserves those supplied digits; subsequent arithmetic rounds its
result to the selected working precision. Exact fractions keep their fraction
spelling in `num_to_string()`, independently of a decimal presentation preference.
Session records preserve every supplied binary component too, even when their
exact sum needs more digits than the selected working precision.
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

The controlled numeric formatting interface also supports
[Marscalc's explicit Frac presentation](marscalc.md#percentages-and-fractions).
It recognises bounded rational approximations at the selected precision without
changing the stored number or the public `num_to_string()` convention. Exact
fractions keep their exact storage. Consumers can request mixed-number output:
`17/6` is rendered as `2⅚` and `-17/6` as `-2⅚`, using exact integer quotient
and remainder operations. Proper fractions and integers keep their usual
spellings. This presentation also applies to inferred ratios; the inference
does not convert the stored arithmetic value.

Numeric [format masks](format.md#custom-masks) provide a separate fraction
presentation: `0/0` selects an improper fraction, while `# 0/0` selects a mixed
number. Their denominator fields control the approximation bound, up to 10000
positions. Exact rationals are passed directly to the format engine; stored
floating-point values use exact integer comparisons without narrowing, and
named constants retain interval certification. These masks always choose a
bounded approximation and do not apply Marscalc's Frac acceptance rules.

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

It gives the library a single by-value public numeric handle that can represent:

- exact arbitrary-width integers
- exact reduced rational numbers
- real floating-point values at the selected precision
- complex values whose real and imaginary components retain their own exactness

These operations use MARS's native numerical implementation. GMP, MPFR and MPC
are optional independent references for numerical verification and benchmarking;
they are not production arithmetic dependencies.

The goal is to let callers work at the level of "a number" without having to
manually pick a backend for every operation.

## Process Shutdown

Most `number_t` values are ordinary owning values and should be released with
`num_destroy(...)` when the caller is finished with them. Built-in constants
such as `NUM_ZERO`, `NUM_HALF`, `NUM_PI`, `NUM_INF`, `NUM_I`, and their related
tables are intentionally immortal during normal execution so shared constants
cannot be cleared accidentally by ordinary value destruction.

Shared constant and coefficient data may remain available for the lifetime of
the process. Applications must still release ordinary owned values or put their
temporaries in a `NUM_SCOPE()`. No GNU numerical cache-cleanup call is required
by the production implementation. Memory-tool verification is separate from
ordinary accuracy tests; cache retention alone is not an ownership test.

## Public Representation

`number_t` is a fixed-size public storage envelope:

```c
typedef struct _number_t {
    uintptr_t storage[3];
} number_t;
```

Callers may:

- pass it by value
- return it by value
- store it on the stack

but must treat the storage as opaque.

## Parsing Policy

`num_create_from_string(...)` chooses the most suitable backend by syntax:

- integer text -> exact integer
- `a/b` fraction text, Unicode fraction glyphs, or stacked Unicode fractions
  -> exact rational
- decimal or scientific real text -> multiprecision real
- complex text -> internal complex representation, preserving exact real and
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
  current backend.

Exact integer and rational values remain exact rather than being rounded to the
default floating precision.

Setter precision follows the current value where that makes sense:

- `num_set_long(...)` and `num_set_frac(...)` replace the destination with exact
  integer or rational storage.
- `num_set_double(...)`, `num_set_cdouble(...)`, `num_set_qfloat(...)`, and
  `num_set_qcomplex(...)` preserve an existing multiprecision destination's
  precision instead of silently dropping it to the source precision.
- If the destination is already fixed precision, the matching fixed-precision
  setter keeps that fixed-precision backend.

## Ownership Model

`number_t` uses a by-value public API, but some values may manage heap-backed
internal state.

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

`number_t` also supports optional temporary scopes for heap-backed results.

Outside any active scope, constructors and arithmetic helpers behave normally:

- functions returning `number_t` return an owning live value
- callers later release that value with `num_destroy(...)`

Inside an active scope:

- newly created heap-backed temporary results are reclaimed automatically by
  `num_scope_leave(...)`
- scoped temporaries must not outlive the scope unless they are detached first
  with `num_scope_detach(...)`

Arithmetic helpers that use an internal scope return their results to the
caller's scope. This includes rounding, integer addition and multiplication,
arguments, complex sign, pulse functions, Bessel K/Y and exact negative-constant shortcuts;
their internal cleanup must neither free the returned result nor bypass the
caller's automatic cleanup.
Calculator angle conversions and the normal quantile follow the same rule through
the controlled numerical interface, so repeated display and replay operations do
not leave detached numeric temporaries behind.

The active scope chain indexes backend and payload ownership. A fixed 256-slot
direct index handles small live sets without per-entry allocation; colliding keys
use a dictionary that also accommodates larger scopes.
Registration, duplicate-owner checks, explicit destruction and detachment use
indexed lookup rather than scanning all live temporary numbers. Scope teardown
visits each remaining record once; leaving the outermost scope releases the
index and its storage. Nested scopes retain the same ownership and lifetime rules.

Detaching behaves differently depending on how the scoped value is stored:

- plain heap-backed scoped values are transferred out of the scope directly
- arena-backed scoped values are copied into an ordinary owning value so they
  can survive scope teardown safely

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

That avoids repeated detach/copy work and lets the scope reclaim the cheap
temporary churn.

## Result-display categories

Numeric storage, mathematical exactness and preferred result display are separate properties.
`num_display_kind(value)` reports `NUM_DISPLAY_EXACT`, `NUM_DISPLAY_FLOATING` or
`NUM_DISPLAY_MIXED`. A mixed complex value has different real and imaginary policies;
`num_component_display(value, false)` inspects the real part and `true` inspects the imaginary part.
Neither query allocates, rounds or changes ownership.

Floating functions can retain compact exact storage for special values: `num_cos(NUM_ZERO)`
returns the integer-backed immortal value one with floating display metadata. `NUM_ONE` itself
remains unchanged. Factorial, Fibonacci and partition results retain exact display. Factorial's
gamma extension and ordinary gamma results use floating display. The native operator definitions
advertise fixed or operand-dependent policies; arithmetic and powers use an explicit two-by-two
exact/floating policy matrix. Exact/exact preserves the native result category: negative integer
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

Native applications such as [MARS Lab](mars-lab.md#result-card-conventions) can
request bounded scientific presentation of exceptionally large integers through
the controlled formatting interface. That path uses a temporary rounded real
value and leaves the exact operand intact. The ordinary conversions below retain
their existing exact-integer behaviour.

Return conventions:

- `num_to_string(...)` returns a newly allocated `string_t *` that must be
  released with `string_free()`.
- `num_sprintf(...)`, `num_vsprintf(...)`, and `num_printf(...)` follow the
  usual `snprintf` / `printf` return conventions.

Supported format specifiers:

- `%n` — pretty human-readable form
- `%N` — scientific form for floating-point and complex values, otherwise the
  ordinary exact form

Both specifiers render an exactly zero complex value as `0`. A nonzero real
value stored in a complex backend is formatted as its real component, without
a redundant zero imaginary suffix. Small nonzero imaginary components
are not treated as zero; field width, padding and explicit sign flags still apply.

Complex values with exact real and imaginary components retain those components'
native integer or fractional spelling in the default pretty `n` presentation,
including when a precision is supplied. The explicit `N` presentation keeps its
scientific output for non-real complex values. Complex values with any inexact
component use numerical formatting at the requested precision.
Use `num_real_part()` and `num_imag_part()` with `num_is_exact()` to check each
component independently: the complex backend itself is not an exact scalar backend.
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

`number_t` supports cross-backend equality by promoting operands to a sensible
common representation.

- `num_eq(a, b)` works across mixed backends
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

The generic layer promotes compatible mixed backends before dispatch. Unless a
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
| `num_pow(x, y)` | Returns the principal value of `x` raised to the `y` power, including complex results for negative real bases and non-integer exponents on inexact backends. |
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
| `num_root(x, n)` | Returns the principal `n`th root, where `n` is an exact integer greater than one. |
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
when the selected principal root is not real.

The arbitrary-precision `number_t` backends likewise promote real inputs across
the principal branch cuts of inverse circular and hyperbolic functions. Thus
`num_asin(2)` and `num_acosh(1/2)` return complex principal values rather than
discarding the imaginary component. The double and double-double backends keep
their existing backend-specific precision and representation.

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
| `number_qdigamma(q, x)` | Evaluates the q-digamma `ψ_q(x)` while preserving the active real or complex backend. |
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
| `num_polylog1(x)` | Evaluates the order-one polylogarithm `Li₁(x) = −Log(1−x)` on the active backend's principal branch. Selected inverse: `num_polylog1inv(y)`. |
| `num_polylog(s, x)` | Evaluates the polylogarithm `Liₛ(x)`. |
| `number_lerch_phi(z, s, a)` | Evaluates the Lerch transcendent `Φ(z,s,a)` while preserving the active real or complex backend. |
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
well as real ones. MPFR/MPC values use guarded refinement; `qfloat_t` and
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

Forward and inverse functions use the ordinary scalar backend dispatch, including
fixed double, double-double and multiprecision real and complex values. Their
shared numerical refinement preserves the branch restrictions described below.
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
Forward and slope evaluations share their wrapped argument, and ordinary MPFR
intermediates are copied without allocating another number. Symbolic constants
retain their precision-dependent materialisation.
The tetragamma inverse uses the ordinary third-order polygamma kernel for its
Newton slope in the right half-plane, retaining Hurwitz continuation elsewhere.
Positive integral Hurwitz orders from 2 through 32 use the same
polygamma family when the shift has positive real part; other orders and shifts
retain Euler–Maclaurin evaluation. These paths preserve the selected precision
and use no cache of inverse arguments or results.
Higher polygamma orders also accept real values held in complex storage;
multiprecision arguments retain their component precision.
See the [matched inverse timings](benchmarks.md#special-function-inverse-timings)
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

Native contours establish the ordinal before guarded arbitrary-precision refinement. Upper-half-plane
searches select the requested height interval without isolating preceding or later preimages. Each zero's
copied search rectangle is cached independently; a cached higher index never implies that lower entries exist.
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
silently reverting to cancellation-prone subtraction. Ordinary MPFR exponent-range
underflow and overflow still apply.

In this region, `num_gammainc_upper` and `num_gammainc_Q` can also use the lower
series and a guarded complement. They retain 64 extra bits and accept that route
only when subtraction loses fewer than 32 bits; otherwise they use MPFR's direct
upper-tail calculation. An unregularised upper-tail call no longer calculates
an unused complete gamma value. Outside this region the direct upper calculation
and complete-minus-upper calculation remain available.

Complex lower, upper, P and Q calculations use MPC series, principal powers and
the native complex gamma implementation, retaining the participating precision.
They check the remaining geometric tail and cancellation before accepting a result.
The complex series excludes non-positive integer orders, limits `abs(x)` to 8 000,
uses at most 100 000 terms and limits guarded work to 65536 bits. Unsupported
inputs or unresolved cancellation return an invalid result. The fixed-precision
qfloat backend retains its existing implementation.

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

`number_lerch_phi` and `num_lerch_phi` use native arithmetic for real and complex
arguments in `abs(z) < 1`, with the existing zero-argument, zero-order and Hurwitz
zeta reductions. Integer orders use integer powers. Negative integer orders
`s = -m`, with `1 <= m <= 64`, `abs(z) <= 15/16` and `abs(a) <= 16`, first
attempt the finite rational form `P_m(z)/(1-z)^(m+1)`. Applying `a + z*d/dz`
to the [defining series](https://dlmf.nist.gov/25.14.E1) gives a descending
polynomial coefficient recurrence, without numerical differentiation. Short dyadic
components use exact Gaussian-integer coefficients and rational division; wider
components use guarded MPC arithmetic. Input conversion is repeated at the required
guarded precision, including exact rational operands. A bound covering coefficient
growth, the denominator and cancellation checks the final relative accuracy.
Unsupported inputs and unresolved cancellation retain the checked defining-series
fallback. Integer-power fallback terms also avoid reciprocal operations that cancel
each other. The caller prepares ordinary-series powers only if a specialised attempt fails.

At 512–8192 bits, moderate
non-integral orders and offsets (both of modulus at most 16) and
`0.01 <= abs(z) <= 0.9` use finite weighted binomial blocks. Each block sums 64
consecutive terms around one inverse-power anchor, using the
[binomial expansion](https://dlmf.nist.gov/4.6.E7) and shared geometric moments.
The first 64 terms retain their principal powers; later blocks stay in the right
half-plane. Binomial-weighted moments are generated once per call and reused
by Horner evaluation at each block centre, then released afterwards. Explicit bounds
cover the binomial remainder, defining-series tail and accumulated absolute
roundoff, including shortened moment arithmetic. Unresolved cases fall back to
the ordinary series. One checked result, keyed by exact arguments, signed zeros
and verified precision, retains at most 16 KiB of significands under a mutex;
this avoids repeating unchanged calculations. Cold and changing-input timings
must be measured separately from that reuse.

Geometric weights at equal distances from the centre share even and odd moment
recurrences, halving their updates. Guarded coefficient products share the
native series multiplication helper. The common one-half bound on block radii
also permits progressively shorter moment and binomial-coefficient arithmetic.
Stored coefficients retain at least the precision required by every later
Horner block; accumulation and the final relative error check keep their
guarded precision.
Geometric weights use GMP fixed-point integers, with 96 fractional guard bits
beyond the current moment precision. Their updates contract by a squared distance
below one; the bounded truncation error fits inside the existing absolute error
allowance. Integer sums preserve cancellation until conversion to a floating-point
moment, and weights that reach zero need no later updates. This applies to both
real and complex weights; it does not depend on a previous result being cached.
Block precision accounts for the inverse-power anchor and its phase as well as
`z^k`, so negative orders retain the bits needed for growing powers. The real
defining-series path likewise includes that growth when planning coefficient precision.

Real inputs with positive offsets outside the binomial-block path use MPFR inverse powers and Horner
accumulation, with the same explicit roundoff checks. For non-negative orders,
the real defining-series term ratio is bounded directly by `abs(z)`; negative
orders retain a decreasing bound for the additional power factor. This avoids
complex arithmetic for real sums without weakening the stopping condition.

The ordinary series for general orders reuses shifted
inverse powers across calls: the additional power cache retains
one exact offset/order pair, at most 4 096 entries, 16384 bits per entry and eight
MiB of significands. Entries are copied under a mutex, higher precision can serve
lower requests with the same exact key, and changing either key releases the old
entries. This bounds memory use in a persistent server. First use still calculates
the required powers; subsequent calls can reuse them. Guarded logarithms are shared
when the order changes. As `z^k` decreases, non-integral powers use fewer significant
bits; a separate absolute error bound for every weighted power remains part of the
convergence check. At larger precisions, sixteen-term Horner blocks reduce full-width complex products,
with directed magnitude bounds controlling the same geometric remainder. Each
block also uses its required coefficient precision for Horner evaluation, including
rounded copies of the argument and power; their rounding errors remain in the bound. If
cancellation exhausts that allowance, the calculation retries
at uniform precision. Convergence and accumulated rounding checks apply to both
cached and uncached evaluations. The native benchmark
`build/release/bench/number/bench_number_lerch` measures separate fresh-process
calls and calls changing all three arguments, rather than timing repeated cache
hits as evidence of algorithmic speed.

Complex `num_gamma`, `num_lgamma` and `num_gammainv` retain MPC precision instead
of converting to qcomplex. Gamma uses recurrence and a guarded Stirling expansion;
log gamma tracks the logarithm's branch through that recurrence. Inverse gamma
refines the established logarithmic branch with increasing precision and checks
the final defining residual. Both real and complex inverse gamma plan their precision
stages backwards from the target, avoiding a redundant almost-full-precision stage.
Their Newton slopes use half-stage precision plus guard bits, while the final
correction and residual retain the full accuracy checks. Intermediate stages apply
a correction once half-stage accuracy is established. When a final iterate already passes both the correction and
logarithmic-residual checks, it is retained without a redundant final gamma evaluation.
Working storage is local apart from the bounded, synchronised coefficient cache.
At higher precision, rising factorials use short polynomials with exact integer
coefficients and reusable powers. An argument bound preserves the recurrence's
complete-turn count. The Stirling correction uses rectangular splitting and
shortens coefficient precision using an absolute Bernoulli bound; complex powers
and accumulators retain full working precision.
A rejected input or unresolved calculation
returns an invalid number rather than a lower-precision answer.

The shared Bernoulli cache builds even coefficient prefixes from the
[Bernoulli generating function](https://dlmf.nist.gov/24.2.E1), retaining 96 arithmetic
guard bits and bounding the omitted convolution tail. Normalised coefficients,
ordinary coefficients and the recurrence's inverse factorials share the existing
eight-MiB limit. Oversized requests keep the direct integer-zeta formula. Hurwitz
zeta and its order derivative share Lerch's guarded inverse powers for their finite
sums; their Euler–Maclaurin tails and branch conventions are unchanged.
Small convolution products and Euler–Maclaurin corrections use fewer significant
bits, with absolute roundoff bounds derived from the accumulator scale and the
normalised Bernoulli-coefficient bound. Rising products and final sums retain their
full working precision outside the checked zeta-tail path described below.

Double-backed inverse erf and erfc use cheap starting estimates followed by libc
Halley refinement; very small complementary probabilities use MPFR. Complex inverse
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
Moderate complex order-two arguments use native dilogarithm identities and
the known logarithm of `exp(i*theta)` in the
reduced strip, avoiding an unnecessarily expensive correctly rounded logarithm
near the unit circle. Real angles and other orders retain their coefficient
series. Even integer-zeta coefficients share the bounded Bernoulli prefix,
while distant isolated requests keep direct evaluation. At 1024 bits and above,
Clausen can prepare a known prefix of 32 through 1024 even-zeta coefficients
using the exact positive tangent-number recurrence described by
[Brent and Harvey](https://maths-people.anu.edu.au/brent/pd/rpb242.pdf).
Guarded conversion also supplies normalised Bernoulli coefficients, and successive
powers replace independent exponentiation for every zeta value. A directed
logarithm estimates the useful prefix length; the series retains its existing
convergence checks. The shared eight MiB cache bound, precision upgrades and
ordinary fallbacks remain in force. Higher-precision entries are preserved,
and small prefix extensions use the ordinary coefficient evaluator.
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
of the second kind, including Y₀. Real and complex inputs use MPFR/MPC at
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

Integer orders and real arguments use MPFR. Complex integer-order values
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
series for K₀ and K₁ followed by recurrence. These calculations reuse local MPC
scratch values, avoiding numeric wrapper allocations inside the series loop.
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
and private multiprecision complex gamma calculation. Both input magnitudes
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
uses a multiprecision real or complex backend, except for exact zero limits.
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
Nearby orders retain their small, non-zero coefficients. Complex gamma factors
use a private shifted Stirling expansion with a remainder bound, based on
[DLMF 5.11](https://dlmf.nist.gov/5.11); they do not pass through fixed-precision
complex gamma dispatch.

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

Binary arithmetic mixes supported backends automatically by promoting to a
common target representation before dispatch.

`num_factors()` honours the current `computation_run()` control during trial
division and repeated factor removal. Cancellation, a deadline or an exhausted
work budget returns `NULL` and discards partial factors. Without a control,
factorisation is unrestricted and a difficult composite can take a long time;
operand size alone does not predict its cost.

Appell F₁ is the two-variable member of `num_lauricella_F(...)`. Its MPFR and
MPC paths group the defining double series by total degree and generate the
coefficients with a three-term recurrence. This avoids nested summation and
retains the participating precision for real and complex parameters. The
convergent-series domain is `|x|, |y| < 0.95`. A non-positive integer `a`, or terminating upper parameters
on both nonzero axes, also permits finite polynomial evaluation outside that region when the total degree
is below 100000. Poles, exhausted iteration or
cancellation guards, and work above 65536 bits return NaN. General pFq and
higher-dimensional Lauricella calls use the native qfloat or qcomplex
implementation after ordinary `number_t` promotion.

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
at most 140, subject to a 65536-bit work limit. Real erf/erfc use MPFR at the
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

MPFR inverse gamma similarly increases Newton working precision in stages and
checks the final logarithmic gamma residual. It retains the existing real branch
selection; an approximate seed never determines the returned accuracy. Newton's
slope uses half the current working precision plus 32 guard bits: its rounding
error is multiplied by the small residual. The correction and final logarithmic
residual still have to satisfy the full result-precision checks.

For non-negative integer orders of at least two, MPFR and MPC Legendre chi use
the direct odd-power series inside `|z| < 0.95`. A geometric tail bound and a
roundoff check control convergence. Outside this region the existing
polylogarithm continuation remains available.

MPFR [Appell F₁](https://dlmf.nist.gov/16.13) uses real arithmetic throughout. Both real and complex paths sum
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

For those short rising-factorial quotients, both MPFR and MPC kernels can reduce
the precision of late coefficient states at 1024–8320 working bits. The checked
region requires `|x|, |y| <= 7/16`, `|b1| + |b2| <= 8` and
`|x+y| + |x*y| <= 7/8`, using conservative magnitude bounds. Initial terms,
recurrence factors and final accumulators keep their full precision. Directed
absolute errors advance through the two-state recurrence, including input
rounding and the remaining homogeneous error tail. The positive-real-part
rising-factorial quotient has modulus at most one, so these errors also bound
the weighted sum. A failed final error check retries the full-precision
recurrence before writing an aliased output; other parameters retain their
existing evaluator. No result cache is added.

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
same native block evaluator and retain MPFR outside this region. The complex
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
Dispatch preserves the active `number_t` backend, including qfloat, qcomplex,
MPFR and MPC values.

The native Euler–Maclaurin zeta paths share a scaled recurrence for the combined
rising product and endpoint power. Its quadratic factor advances by finite
differences, avoiding separate factorial products and powers at each correction.
One endpoint exponential supplies the integral, endpoint and correction terms.
Analytic derivatives advance alongside the value without dividing by a possibly
zero rising product; value-only calls omit derivative work. This also applies to
[Hurwitz zeta](https://dlmf.nist.gov/25.11#iii). Riemann finite sums evaluate prime powers once and
construct composite powers by multiplication, using a directly indexed sieve.
Derivative sums also reuse the prime logarithms, constructing composite
logarithms by addition. Integer logarithms are retained across evaluations in the
shared coefficient cache, including rounded copies from higher working precision.
Temporary power and logarithm storage together are
bounded to eight MiB and 4096 indices; larger sums use direct evaluation.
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
full-state recurrence. Real MPFR kernels and value-only calls retain their ordinary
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
One checked finite-sum entry, using at most sixteen KiB of retained significands,
is keyed by exact inputs, signed zeros, term count and verified precision.
It preserves warmed calls; cold and changing-input benchmarks still execute
the block calculation independently.
For finite positive non-integer real arguments up to 64, working precision of
1024–8192 bits selects an MPFR Euler–Maclaurin kernel. Real Hurwitz zeta at positive
offsets and real order derivatives also use MPFR finite sums and tail recurrences.
Their bounded shifted-power cache keeps its shared exact-key representation.
Integer arguments, other real arguments and other precisions
retain MPFR's direct zeta calculation. An unsuccessful native evaluation falls
back to MPFR without modifying the input. The shared kernel follows the
[Euler–Maclaurin representation](https://dlmf.nist.gov/25.2#iii); selection changes
the algorithm, not the precision or real result type.

`num_zeta_pair(s, &derivative)` shares the finite sum and Euler–Maclaurin
corrections between the value and its analytic derivative for MPFR and MPC
arguments. Other backends use their ordinary value and derivative kernels.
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
overflow and retains the full MPFR denominator path. Complex polylogarithm and
exponential-integral convergence tests use conservative component bounds rather
than repeated square roots. The [polylogarithm series](https://dlmf.nist.gov/25.12#ii)
and its existing continuation and domain restrictions remain in use.

Multiprecision digamma and polygamma balance argument shifts against their
asymptotic correction series. Trigamma and tetragamma share this kernel for MPFR
and MPC operands. Corrections stop below the guarded precision target.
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
the original full coefficient precision. Real digamma continues to use MPFR.

Clausen, zeta and polygamma reuse precision-aware, directly indexed coefficients
and integer logarithms.
Ordinary Bernoulli coefficients and their factorial-normalised equivalents are
cached separately, avoiding repeated factorials in Euler–Maclaurin sums. Integer
zeta coefficients are shared by Clausen evaluations. A mutex protects lazy
precision upgrades; callers receive copies. Cached significands are bounded to
eight MiB, plus fixed index metadata, and are released at process shutdown.
Larger requests are calculated without retention, so cache limits do not cap accuracy.
For guarded polygamma work in 1024–8320 bits, a directed factorial/power bound
estimates the useful prefix length. Known prefixes of at most 1024 ordinary
Bernoulli coefficients can be prepared from exact positive tangent numbers,
without calculating unused zeta values, factorials or powers of pi. Existing
higher-precision entries remain valid; unsupported preparation requests retain
ordinary coefficient lookup.

Hurwitz evaluations also retain `log(a+n)` for the most recently used exact
offset `a`, independently of the varying exponent. Direct indexing avoids a
search. A separate eight-MiB cache retains at most 4096 logarithms and 16384
working bits, plus fixed metadata. Offset changes release its previous entries;
signed zeros distinguish logarithmic branch-cut sides. A mutex protects copied
values, while logarithms are calculated outside the lock. Larger requests use
direct calculation. Both caches are released at process shutdown.

Double-backed Riemann zeta uses MPFR at 53 bits. Its derivative, real Hurwitz
variants and Clausen functions use the corresponding native kernels at that
precision, rather than first performing a qfloat calculation. Other backends
retain their own precision.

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
[latest native comparisons](#further-native-arithmetic-comparisons-26-december-2026)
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

**Real inputs (MPFR)**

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

**Complex inputs (MPC)**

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

### Further native arithmetic comparisons, 26 December 2026

Further measurements cover bounded owner recycling, separately rounded accumulation,
short Cartesian arguments, bounded logarithms, dense Bessel recurrences and exact
factorials. These are additional observations, rather than a replacement for the
older generated full-catalogue tables. The **latest comparison for each of 647 matched
native cases meets the 1.01× limit**, without timing-outlier flags; the highest ratio is **1.0008×**.
This qualification combines the broad sweep and subsequent confirmations, rather than claiming
that one uninterrupted sweep recorded no losses. Functions without a direct reference are outside this count.

The latest broad direct-reference sweep, local run **136**, matched **640 native results**
exactly: **629 timings** met the target and **11** exceeded it. Eleven matched pairs carried
timing warnings; two of those were losses. Their recorded samples and flags remain
available; flagged observations do not establish an accepted performance baseline.
This sweep used 31 samples and excluded zeta: that many evaluations of its 4096-bit MPFR reference take longer
than the unchanged 15-second deadline. Background indexing was also active during this sweep.
Run **137** rechecked every profile of the affected operations with 63 samples, followed by
101-sample confirmations in runs **138–148** for the remaining misses and flagged pairs.
Run **149** separately confirmed all seven native zeta profiles with seven samples, within the
unchanged deadline. Taking the latest observation for each case across runs **136–149** gives
the 647-case qualification above. Separate fixed `qfloat` and `qcomplex` accuracy discrepancies
remain recorded outside these native counts.

<!-- MARS-OPTIMISED-NUMBER:BEGIN -->
#### Complete optimised comparison tables

These **647 rows** contain the actual paired median times from the latest observation for each matched native case
in local runs **136–149**, on the Intel N95. They include every matched native profile in the broad sweep and the
separate zeta comparison. They combine confirmations from several runs, rather than describing one uninterrupted
zero-loss sweep.

Ratios are **MARS time / reference time**. A ratio below **1.0000×** favours MARS; every row is within **1.01×**,
with no timing-outlier flag. Within each row, operands, output precision, sample count and timing protocol match.
Fresh result creation is timed; parsing, validation and final disposal are outside the timer. Original unsuccessful
and flagged observations remain recorded.

References are **GMP 6.3.0**, **MPFR 4.2.2** and **MPC 1.3.1**. The reference-method column identifies compositions
explicitly. Inputs retain their captured real or complex spelling; long exact inputs wrap without dropping digits.
Run identifiers belong to the isolated local comparison database, independently of full-catalogue run 389 below.
Functions without a matched direct-reference observation and standalone `qfloat`/`qcomplex` results are outside
these tables.

#### Native Number, 53 bits compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Samples | Local run | Reference method |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 4.5 µs | 13.3 µs | 0.3363× | 31 | 136 | direct |
| abs | 0.7 | 53 bits | 12.9 ns | 37.0 ns | 0.3483× | 31 | 136 | direct |
| acos | 0.7 | 53 bits | 4.2 µs | 4.4 µs | 0.9484× | 31 | 136 | direct |
| acosh | 2.345 | 53 bits | 982.8 ns | 1.4 µs | 0.6842× | 31 | 136 | direct |
| add | 0.7, 0.7 | 53 bits | 27.9 ns | 44.8 ns | 0.6226× | 63 | 137 | direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 43.7 ns | 85.6 ns | 0.5107× | 31 | 136 | composition |
| asin | 0.7 | 53 bits | 1.7 µs | 3.2 µs | 0.5260× | 31 | 136 | direct |
| asinh | 0.7 | 53 bits | 801.6 ns | 1.4 µs | 0.5575× | 31 | 136 | direct |
| atan | 0.7 | 53 bits | 1.1 µs | 2.8 µs | 0.4163× | 31 | 136 | direct |
| atan2 | 0.5, -0.75 | 53 bits | 1.1 µs | 1.1 µs | 0.9479× | 31 | 136 | direct |
| atanh | 0.7 | 53 bits | 791.6 ns | 1.5 µs | 0.5450× | 31 | 136 | direct |
| bessel_J | 2, 0.7 | 53 bits | 1.5 µs | 2.3 µs | 0.6665× | 63 | 137 | direct |
| bessel_Y | 2, 0.7 | 53 bits | 8.9 µs | 9.1 µs | 0.9788× | 31 | 136 | direct |
| beta | 2.3, 4.5 | 53 bits | 26.6 µs | 79.6 µs | 0.3341× | 31 | 136 | direct |
| ceil | 0.7 | 53 bits | 26.7 ns | 42.4 ns | 0.6309× | 31 | 136 | direct |
| conj | 0.7 | 53 bits | 6.4 ns | 34.2 ns | 0.1866× | 63 | 137 | direct |
| cos | 0.7 | 53 bits | 550.7 ns | 793.8 ns | 0.6938× | 31 | 136 | direct |
| cosec | 0.7 | 53 bits | 578.6 ns | 1.2 µs | 0.4722× | 31 | 136 | direct |
| cosech | 0.7 | 53 bits | 591.1 ns | 1.3 µs | 0.4587× | 31 | 136 | direct |
| cosh | 0.7 | 53 bits | 477.8 ns | 1.2 µs | 0.3964× | 31 | 136 | direct |
| cot | 0.7 | 53 bits | 854.8 ns | 1.5 µs | 0.5689× | 31 | 136 | direct |
| coth | 0.7 | 53 bits | 858.9 ns | 1.7 µs | 0.5065× | 31 | 136 | direct |
| cubrt | 0.7 | 53 bits | 265.5 ns | 519.1 ns | 0.5115× | 101 | 140 | direct |
| digamma | 2.345 | 53 bits | 2.7 µs | 23.0 µs | 0.1164× | 31 | 136 | direct |
| dilog | 0.7 | 53 bits | 3.1 µs | 14.1 µs | 0.2203× | 31 | 136 | direct |
| div | 0.7, 0.7 | 53 bits | 29.9 ns | 44.2 ns | 0.6754× | 31 | 136 | direct |
| erf | 0.7 | 53 bits | 230.0 ns | 4.0 µs | 0.0577× | 31 | 136 | direct |
| erfc | 0.7 | 53 bits | 222.0 ns | 4.8 µs | 0.0462× | 31 | 136 | direct |
| exp | 1.23456789 | 53 bits | 793.5 ns | 1.3 µs | 0.5965× | 31 | 136 | direct |
| exp10 | 0.7 | 53 bits | 1.1 µs | 3.4 µs | 0.3109× | 31 | 136 | direct |
| exp2 | 0.7 | 53 bits | 917.3 ns | 1.7 µs | 0.5450× | 63 | 137 | direct |
| expm1 | 0.7 | 53 bits | 1.1 µs | 1.3 µs | 0.8933× | 63 | 137 | direct |
| floor | 0.7 | 53 bits | 26.6 ns | 37.4 ns | 0.7121× | 31 | 136 | direct |
| gamma | 2.345 | 53 bits | 3.5 µs | 8.9 µs | 0.3867× | 31 | 136 | direct |
| hypot | 0.7, 1.2 | 53 bits | 186.6 ns | 275.7 ns | 0.6768× | 31 | 136 | direct |
| inv | 0.7 | 53 bits | 21.9 ns | 108.6 ns | 0.2014× | 63 | 137 | direct |
| lg | 2.345678 | 53 bits | 989.8 ns | 2.6 µs | 0.3736× | 31 | 136 | direct |
| lgamma | 2.345 | 53 bits | 1.8 µs | 7.6 µs | 0.2398× | 31 | 136 | direct |
| ln | 2.345678 | 53 bits | 484.1 ns | 1.2 µs | 0.4027× | 31 | 136 | direct |
| log | 2.345678 | 53 bits | 576.9 ns | 1.5 µs | 0.3904× | 101 | 145 | direct |
| log10 | 2.345678 | 53 bits | 1.3 µs | 4.1 µs | 0.3110× | 31 | 136 | direct |
| log1p | 0.7 | 53 bits | 1.3 µs | 1.7 µs | 0.7724× | 31 | 136 | direct |
| log2 | 2.345678 | 53 bits | 1.2 µs | 1.8 µs | 0.6506× | 63 | 137 | direct |
| mul | 0.7, 0.7 | 53 bits | 33.8 ns | 57.9 ns | 0.5837× | 31 | 136 | direct |
| neg | 0.7 | 53 bits | 13.5 ns | 33.6 ns | 0.4002× | 31 | 136 | direct |
| pow | 1.23456789, 3.5 | 53 bits | 442.0 ns | 3.3 µs | 0.1336× | 31 | 136 | direct |
| pow_int | 1.23456789, 3 | 53 bits | 139.4 ns | 257.9 ns | 0.5407× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789, 3 | 53 bits | 120.7 ns | 257.2 ns | 0.4692× | 31 | 136 | direct |
| round | 0.7 | 53 bits | 33.2 ns | 93.1 ns | 0.3562× | 31 | 136 | direct |
| sec | 0.7 | 53 bits | 697.4 ns | 1.0 µs | 0.6864× | 31 | 136 | direct |
| sech | 0.7 | 53 bits | 693.3 ns | 1.4 µs | 0.4957× | 31 | 136 | direct |
| sin | 0.567 | 53 bits | 398.6 ns | 1.0 µs | 0.3801× | 31 | 136 | direct |
| sinh | 0.7 | 53 bits | 444.4 ns | 1.1 µs | 0.3906× | 31 | 136 | direct |
| sqr | 0.7 | 53 bits | 21.9 ns | 45.4 ns | 0.4823× | 63 | 137 | direct |
| sqrt | 1.23456789 | 53 bits | 20.1 ns | 52.1 ns | 0.3859× | 63 | 137 | direct |
| sub | 0.7, 0.7 | 53 bits | 14.0 ns | 33.0 ns | 0.4252× | 31 | 136 | direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 58.3 ns | 96.3 ns | 0.6053× | 31 | 136 | composition |
| tan | 0.7 | 53 bits | 696.2 ns | 1.2 µs | 0.5857× | 31 | 136 | direct |
| tanh | 0.7 | 53 bits | 692.4 ns | 1.4 µs | 0.5091× | 31 | 136 | direct |
| zeta | 2.345 | 53 bits | 51.0 µs | 88.5 µs | 0.5757× | 7 | 149 | direct |

#### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Samples | Local run | Reference method |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 13.4 µs | 42.7 µs | 0.3143× | 31 | 136 | direct |
| Ei | 2.345678 | 512 bits | 39.4 µs | 90.5 µs | 0.4353× | 31 | 136 | direct |
| Ei | 2.345678 | 768 bits | 60.5 µs | 120.3 µs | 0.5024× | 31 | 136 | direct |
| Ei | 2.345678 | 1024 bits | 105.4 µs | 179.4 µs | 0.5874× | 31 | 136 | direct |
| Ei | 2.345678 | 2048 bits | 516.3 µs | 622.8 µs | 0.8290× | 31 | 136 | direct |
| Ei | 2.345678 | 4096 bits | 2.556 ms | 2.897 ms | 0.8823× | 31 | 136 | direct |
| abs | 0.7 | 256 bits | 13.5 ns | 33.9 ns | 0.3984× | 31 | 136 | direct |
| abs | 0.7 | 512 bits | 14.4 ns | 33.2 ns | 0.4324× | 31 | 136 | direct |
| abs | 0.7 | 768 bits | 14.9 ns | 35.2 ns | 0.4231× | 31 | 136 | direct |
| abs | 0.7 | 1024 bits | 16.9 ns | 39.4 ns | 0.4304× | 31 | 136 | direct |
| abs | 0.7 | 2048 bits | 19.9 ns | 44.5 ns | 0.4461× | 31 | 136 | direct |
| abs | 0.7 | 4096 bits | 33.2 ns | 140.2 ns | 0.2369× | 31 | 136 | direct |
| acos | 0.7 | 256 bits | 7.8 µs | 17.0 µs | 0.4596× | 31 | 136 | direct |
| acos | 0.7 | 512 bits | 11.3 µs | 27.4 µs | 0.4116× | 31 | 136 | direct |
| acos | 0.7 | 768 bits | 14.3 µs | 35.8 µs | 0.3987× | 31 | 136 | direct |
| acos | 0.7 | 1024 bits | 23.3 µs | 62.0 µs | 0.3764× | 31 | 136 | direct |
| acos | 0.7 | 2048 bits | 67.4 µs | 116.2 µs | 0.5797× | 31 | 136 | direct |
| acos | 0.7 | 4096 bits | 227.8 µs | 435.9 µs | 0.5225× | 31 | 136 | direct |
| acosh | 2.345 | 256 bits | 3.2 µs | 5.7 µs | 0.5568× | 31 | 136 | direct |
| acosh | 2.345 | 512 bits | 5.6 µs | 9.5 µs | 0.5869× | 31 | 136 | direct |
| acosh | 2.345 | 768 bits | 9.1 µs | 17.6 µs | 0.5195× | 31 | 136 | direct |
| acosh | 2.345 | 1024 bits | 16.1 µs | 20.5 µs | 0.7837× | 31 | 136 | direct |
| acosh | 2.345 | 2048 bits | 36.7 µs | 43.1 µs | 0.8501× | 31 | 136 | direct |
| acosh | 2.345 | 4096 bits | 146.0 µs | 150.5 µs | 0.9706× | 31 | 136 | direct |
| add | 0.7, 0.7 | 256 bits | 33.0 ns | 76.6 ns | 0.4313× | 63 | 137 | direct |
| add | 0.7, 0.7 | 512 bits | 30.9 ns | 64.5 ns | 0.4788× | 63 | 137 | direct |
| add | 0.7, 0.7 | 768 bits | 31.6 ns | 70.0 ns | 0.4509× | 63 | 137 | direct |
| add | 0.7, 0.7 | 1024 bits | 33.2 ns | 72.4 ns | 0.4582× | 63 | 137 | direct |
| add | 0.7, 0.7 | 2048 bits | 40.1 ns | 101.8 ns | 0.3942× | 63 | 137 | direct |
| add | 0.7, 0.7 | 4096 bits | 49.6 ns | 308.5 ns | 0.1608× | 63 | 137 | direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 112.3 ns | 140.0 ns | 0.8021× | 31 | 136 | composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 202.8 ns | 220.0 ns | 0.9219× | 31 | 136 | composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 295.7 ns | 332.8 ns | 0.8885× | 31 | 136 | composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 367.0 ns | 401.7 ns | 0.9136× | 31 | 136 | composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 714.3 ns | 1.0 µs | 0.6840× | 31 | 136 | composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 1.7 µs | 3.4 µs | 0.4972× | 31 | 136 | composition |
| asin | 0.7 | 256 bits | 5.4 µs | 16.4 µs | 0.3281× | 31 | 136 | direct |
| asin | 0.7 | 512 bits | 10.1 µs | 29.6 µs | 0.3423× | 31 | 136 | direct |
| asin | 0.7 | 768 bits | 12.6 µs | 38.0 µs | 0.3321× | 31 | 136 | direct |
| asin | 0.7 | 1024 bits | 18.3 µs | 54.4 µs | 0.3353× | 31 | 136 | direct |
| asin | 0.7 | 2048 bits | 64.7 µs | 123.5 µs | 0.5241× | 31 | 136 | direct |
| asin | 0.7 | 4096 bits | 253.6 µs | 379.1 µs | 0.6689× | 31 | 136 | direct |
| asinh | 0.7 | 256 bits | 2.9 µs | 5.7 µs | 0.5197× | 31 | 136 | direct |
| asinh | 0.7 | 512 bits | 6.0 µs | 10.2 µs | 0.5892× | 31 | 136 | direct |
| asinh | 0.7 | 768 bits | 9.5 µs | 14.0 µs | 0.6811× | 31 | 136 | direct |
| asinh | 0.7 | 1024 bits | 15.0 µs | 18.7 µs | 0.8010× | 31 | 136 | direct |
| asinh | 0.7 | 2048 bits | 47.2 µs | 59.0 µs | 0.7998× | 31 | 136 | direct |
| asinh | 0.7 | 4096 bits | 131.0 µs | 139.8 µs | 0.9373× | 31 | 136 | direct |
| atan | 0.7 | 256 bits | 3.5 µs | 13.8 µs | 0.2567× | 31 | 136 | direct |
| atan | 0.7 | 512 bits | 8.3 µs | 25.1 µs | 0.3314× | 31 | 136 | direct |
| atan | 0.7 | 768 bits | 11.1 µs | 32.0 µs | 0.3471× | 31 | 136 | direct |
| atan | 0.7 | 1024 bits | 20.5 µs | 48.2 µs | 0.4260× | 31 | 136 | direct |
| atan | 0.7 | 2048 bits | 59.0 µs | 117.6 µs | 0.5019× | 31 | 136 | direct |
| atan | 0.7 | 4096 bits | 224.3 µs | 358.3 µs | 0.6260× | 31 | 136 | direct |
| atan2 | 0.5, -0.75 | 256 bits | 6.5 µs | 15.9 µs | 0.4089× | 31 | 136 | direct |
| atan2 | 0.5, -0.75 | 512 bits | 9.2 µs | 26.9 µs | 0.3431× | 31 | 136 | direct |
| atan2 | 0.5, -0.75 | 768 bits | 11.8 µs | 34.1 µs | 0.3468× | 31 | 136 | direct |
| atan2 | 0.5, -0.75 | 1024 bits | 18.9 µs | 63.2 µs | 0.2984× | 31 | 136 | direct |
| atan2 | 0.5, -0.75 | 2048 bits | 63.3 µs | 121.8 µs | 0.5194× | 31 | 136 | direct |
| atan2 | 0.5, -0.75 | 4096 bits | 224.5 µs | 363.7 µs | 0.6171× | 31 | 136 | direct |
| atanh | 0.7 | 256 bits | 2.8 µs | 5.5 µs | 0.5034× | 31 | 136 | direct |
| atanh | 0.7 | 512 bits | 5.5 µs | 10.4 µs | 0.5262× | 31 | 136 | direct |
| atanh | 0.7 | 768 bits | 8.4 µs | 14.3 µs | 0.5874× | 31 | 136 | direct |
| atanh | 0.7 | 1024 bits | 16.8 µs | 24.2 µs | 0.6952× | 31 | 136 | direct |
| atanh | 0.7 | 2048 bits | 39.0 µs | 49.5 µs | 0.7886× | 31 | 136 | direct |
| atanh | 0.7 | 4096 bits | 131.6 µs | 139.2 µs | 0.9455× | 31 | 136 | direct |
| bessel_J | 2, 0.7 | 256 bits | 4.7 µs | 6.7 µs | 0.7001× | 63 | 137 | direct |
| bessel_J | 2, 0.7 | 512 bits | 12.6 µs | 16.3 µs | 0.7731× | 63 | 137 | direct |
| bessel_J | 2, 0.7 | 768 bits | 22.5 µs | 28.5 µs | 0.7886× | 63 | 137 | direct |
| bessel_J | 2, 0.7 | 1024 bits | 41.2 µs | 49.1 µs | 0.8382× | 63 | 137 | direct |
| bessel_J | 2, 0.7 | 2048 bits | 172.2 µs | 202.9 µs | 0.8487× | 63 | 137 | direct |
| bessel_J | 2, 0.7 | 4096 bits | 838.8 µs | 877.9 µs | 0.9555× | 63 | 137 | direct |
| bessel_Y | 2, 0.7 | 256 bits | 26.5 µs | 29.6 µs | 0.8956× | 31 | 136 | direct |
| bessel_Y | 2, 0.7 | 512 bits | 52.0 µs | 68.7 µs | 0.7560× | 31 | 136 | direct |
| bessel_Y | 2, 0.7 | 768 bits | 86.2 µs | 121.3 µs | 0.7113× | 31 | 136 | direct |
| bessel_Y | 2, 0.7 | 1024 bits | 149.7 µs | 236.0 µs | 0.6343× | 31 | 136 | direct |
| bessel_Y | 2, 0.7 | 2048 bits | 488.8 µs | 859.4 µs | 0.5688× | 31 | 136 | direct |
| bessel_Y | 2, 0.7 | 4096 bits | 1.658 ms | 4.120 ms | 0.4025× | 31 | 136 | direct |
| beta | 2.3, 4.5 | 256 bits | 95.1 µs | 114.3 µs | 0.8318× | 31 | 136 | direct |
| beta | 2.3, 4.5 | 512 bits | 214.6 µs | 276.7 µs | 0.7755× | 31 | 136 | direct |
| beta | 2.3, 4.5 | 768 bits | 319.5 µs | 505.0 µs | 0.6326× | 31 | 136 | direct |
| beta | 2.3, 4.5 | 1024 bits | 635.8 µs | 926.8 µs | 0.6860× | 31 | 136 | direct |
| beta | 2.3, 4.5 | 2048 bits | 2.148 ms | 3.491 ms | 0.6151× | 31 | 136 | direct |
| beta | 2.3, 4.5 | 4096 bits | 10.884 ms | 17.530 ms | 0.6209× | 31 | 136 | direct |
| ceil | 0.7 | 256 bits | 35.6 ns | 44.4 ns | 0.8004× | 31 | 136 | direct |
| ceil | 0.7 | 512 bits | 35.0 ns | 45.6 ns | 0.7675× | 31 | 136 | direct |
| ceil | 0.7 | 768 bits | 28.5 ns | 46.8 ns | 0.6099× | 31 | 136 | direct |
| ceil | 0.7 | 1024 bits | 25.5 ns | 54.2 ns | 0.4711× | 31 | 136 | direct |
| ceil | 0.7 | 2048 bits | 25.8 ns | 58.1 ns | 0.4436× | 31 | 136 | direct |
| ceil | 0.7 | 4096 bits | 26.3 ns | 156.4 ns | 0.1682× | 31 | 136 | direct |
| conj | 0.7 | 256 bits | 15.3 ns | 37.5 ns | 0.4097× | 63 | 137 | direct |
| conj | 0.7 | 512 bits | 18.9 ns | 38.6 ns | 0.4888× | 63 | 137 | direct |
| conj | 0.7 | 768 bits | 18.2 ns | 40.8 ns | 0.4445× | 63 | 137 | direct |
| conj | 0.7 | 1024 bits | 20.7 ns | 38.9 ns | 0.5309× | 63 | 137 | direct |
| conj | 0.7 | 2048 bits | 25.2 ns | 52.0 ns | 0.4845× | 63 | 137 | direct |
| conj | 0.7 | 4096 bits | 35.7 ns | 162.3 ns | 0.2198× | 63 | 137 | direct |
| cos | 0.7 | 256 bits | 2.5 µs | 2.7 µs | 0.9269× | 31 | 136 | direct |
| cos | 0.7 | 512 bits | 4.2 µs | 5.4 µs | 0.7832× | 31 | 136 | direct |
| cos | 0.7 | 768 bits | 7.0 µs | 8.5 µs | 0.8247× | 31 | 136 | direct |
| cos | 0.7 | 1024 bits | 12.4 µs | 13.3 µs | 0.9341× | 31 | 136 | direct |
| cos | 0.7 | 2048 bits | 37.3 µs | 42.3 µs | 0.8818× | 31 | 136 | direct |
| cos | 0.7 | 4096 bits | 126.8 µs | 180.4 µs | 0.7030× | 31 | 136 | direct |
| cosec | 0.7 | 256 bits | 2.6 µs | 3.7 µs | 0.6872× | 31 | 136 | direct |
| cosec | 0.7 | 512 bits | 5.9 µs | 6.7 µs | 0.8835× | 31 | 136 | direct |
| cosec | 0.7 | 768 bits | 8.6 µs | 12.3 µs | 0.6972× | 31 | 136 | direct |
| cosec | 0.7 | 1024 bits | 14.4 µs | 16.3 µs | 0.8867× | 31 | 136 | direct |
| cosec | 0.7 | 2048 bits | 39.5 µs | 49.6 µs | 0.7963× | 31 | 136 | direct |
| cosec | 0.7 | 4096 bits | 161.9 µs | 215.2 µs | 0.7525× | 31 | 136 | direct |
| cosech | 0.7 | 256 bits | 2.6 µs | 3.6 µs | 0.7205× | 31 | 136 | direct |
| cosech | 0.7 | 512 bits | 5.2 µs | 6.6 µs | 0.7837× | 31 | 136 | direct |
| cosech | 0.7 | 768 bits | 7.9 µs | 10.6 µs | 0.7468× | 31 | 136 | direct |
| cosech | 0.7 | 1024 bits | 13.7 µs | 17.9 µs | 0.7657× | 31 | 136 | direct |
| cosech | 0.7 | 2048 bits | 39.7 µs | 51.8 µs | 0.7670× | 31 | 136 | direct |
| cosech | 0.7 | 4096 bits | 124.1 µs | 185.6 µs | 0.6687× | 31 | 136 | direct |
| cosh | 0.7 | 256 bits | 2.1 µs | 3.1 µs | 0.6872× | 31 | 136 | direct |
| cosh | 0.7 | 512 bits | 4.0 µs | 6.0 µs | 0.6622× | 31 | 136 | direct |
| cosh | 0.7 | 768 bits | 6.8 µs | 10.1 µs | 0.6721× | 31 | 136 | direct |
| cosh | 0.7 | 1024 bits | 11.3 µs | 17.5 µs | 0.6419× | 31 | 136 | direct |
| cosh | 0.7 | 2048 bits | 37.5 µs | 51.4 µs | 0.7310× | 31 | 136 | direct |
| cosh | 0.7 | 4096 bits | 127.4 µs | 196.4 µs | 0.6489× | 31 | 136 | direct |
| cot | 0.7 | 256 bits | 2.9 µs | 4.2 µs | 0.6806× | 31 | 136 | direct |
| cot | 0.7 | 512 bits | 5.1 µs | 7.2 µs | 0.7115× | 31 | 136 | direct |
| cot | 0.7 | 768 bits | 7.9 µs | 11.1 µs | 0.7125× | 31 | 136 | direct |
| cot | 0.7 | 1024 bits | 14.0 µs | 17.9 µs | 0.7834× | 31 | 136 | direct |
| cot | 0.7 | 2048 bits | 41.1 µs | 49.6 µs | 0.8293× | 31 | 136 | direct |
| cot | 0.7 | 4096 bits | 134.0 µs | 187.5 µs | 0.7145× | 31 | 136 | direct |
| coth | 0.7 | 256 bits | 2.9 µs | 3.7 µs | 0.7808× | 31 | 136 | direct |
| coth | 0.7 | 512 bits | 5.5 µs | 8.1 µs | 0.6772× | 31 | 136 | direct |
| coth | 0.7 | 768 bits | 8.2 µs | 11.3 µs | 0.7288× | 31 | 136 | direct |
| coth | 0.7 | 1024 bits | 14.2 µs | 18.7 µs | 0.7581× | 31 | 136 | direct |
| coth | 0.7 | 2048 bits | 41.0 µs | 53.5 µs | 0.7674× | 31 | 136 | direct |
| coth | 0.7 | 4096 bits | 165.9 µs | 197.5 µs | 0.8400× | 31 | 136 | direct |
| cubrt | 0.7 | 256 bits | 701.3 ns | 906.9 ns | 0.7733× | 31 | 136 | direct |
| cubrt | 0.7 | 512 bits | 888.4 ns | 1.3 µs | 0.6750× | 31 | 136 | direct |
| cubrt | 0.7 | 768 bits | 1.2 µs | 1.5 µs | 0.7925× | 31 | 136 | direct |
| cubrt | 0.7 | 1024 bits | 1.5 µs | 2.1 µs | 0.7128× | 31 | 136 | direct |
| cubrt | 0.7 | 2048 bits | 3.0 µs | 3.6 µs | 0.8281× | 31 | 136 | direct |
| cubrt | 0.7 | 4096 bits | 7.7 µs | 8.8 µs | 0.8783× | 31 | 136 | direct |
| digamma | 2.345 | 256 bits | 31.1 µs | 133.5 µs | 0.2331× | 31 | 136 | direct |
| digamma | 2.345 | 512 bits | 79.3 µs | 332.7 µs | 0.2383× | 31 | 136 | direct |
| digamma | 2.345 | 768 bits | 122.3 µs | 580.7 µs | 0.2106× | 31 | 136 | direct |
| digamma | 2.345 | 1024 bits | 267.9 µs | 1.164 ms | 0.2302× | 31 | 136 | direct |
| digamma | 2.345 | 2048 bits | 678.9 µs | 4.893 ms | 0.1387× | 31 | 136 | direct |
| digamma | 2.345 | 4096 bits | 2.775 ms | 21.853 ms | 0.1270× | 31 | 136 | direct |
| dilog | 0.7 | 256 bits | 27.4 µs | 114.7 µs | 0.2390× | 31 | 136 | direct |
| dilog | 0.7 | 512 bits | 52.8 µs | 292.7 µs | 0.1803× | 31 | 136 | direct |
| dilog | 0.7 | 768 bits | 88.2 µs | 505.5 µs | 0.1746× | 31 | 136 | direct |
| dilog | 0.7 | 1024 bits | 150.7 µs | 959.2 µs | 0.1571× | 31 | 136 | direct |
| dilog | 0.7 | 2048 bits | 495.0 µs | 3.811 ms | 0.1299× | 31 | 136 | direct |
| dilog | 0.7 | 4096 bits | 2.466 ms | 19.421 ms | 0.1270× | 31 | 136 | direct |
| div | 0.7, 0.7 | 256 bits | 48.7 ns | 336.3 ns | 0.1448× | 31 | 136 | direct |
| div | 0.7, 0.7 | 512 bits | 49.5 ns | 592.7 ns | 0.0834× | 31 | 136 | direct |
| div | 0.7, 0.7 | 768 bits | 47.7 ns | 964.4 ns | 0.0494× | 31 | 136 | direct |
| div | 0.7, 0.7 | 1024 bits | 56.0 ns | 1.3 µs | 0.0423× | 31 | 136 | direct |
| div | 0.7, 0.7 | 2048 bits | 64.6 ns | 4.4 µs | 0.0147× | 101 | 141 | direct |
| div | 0.7, 0.7 | 4096 bits | 55.4 ns | 11.2 µs | 0.0049× | 31 | 136 | direct |
| erf | 0.7 | 256 bits | 11.6 µs | 19.0 µs | 0.6107× | 31 | 136 | direct |
| erf | 0.7 | 512 bits | 23.1 µs | 43.7 µs | 0.5296× | 31 | 136 | direct |
| erf | 0.7 | 768 bits | 42.4 µs | 72.8 µs | 0.5822× | 31 | 136 | direct |
| erf | 0.7 | 1024 bits | 95.2 µs | 135.3 µs | 0.7037× | 31 | 136 | direct |
| erf | 0.7 | 2048 bits | 370.1 µs | 558.7 µs | 0.6624× | 101 | 142 | direct |
| erf | 0.7 | 4096 bits | 1.524 ms | 2.236 ms | 0.6815× | 31 | 136 | direct |
| erfc | 0.7 | 256 bits | 11.3 µs | 19.7 µs | 0.5711× | 31 | 136 | direct |
| erfc | 0.7 | 512 bits | 22.2 µs | 43.8 µs | 0.5071× | 31 | 136 | direct |
| erfc | 0.7 | 768 bits | 41.7 µs | 73.7 µs | 0.5661× | 31 | 136 | direct |
| erfc | 0.7 | 1024 bits | 75.9 µs | 128.5 µs | 0.5906× | 31 | 136 | direct |
| erfc | 0.7 | 2048 bits | 374.8 µs | 588.6 µs | 0.6367× | 31 | 136 | direct |
| erfc | 0.7 | 4096 bits | 1.500 ms | 2.239 ms | 0.6697× | 31 | 136 | direct |
| exp | 1.23456789 | 256 bits | 2.5 µs | 3.2 µs | 0.7911× | 31 | 136 | direct |
| exp | 1.23456789 | 512 bits | 5.1 µs | 5.9 µs | 0.8656× | 31 | 136 | direct |
| exp | 1.23456789 | 768 bits | 8.3 µs | 10.2 µs | 0.8179× | 31 | 136 | direct |
| exp | 1.23456789 | 1024 bits | 13.9 µs | 19.8 µs | 0.7021× | 31 | 136 | direct |
| exp | 1.23456789 | 2048 bits | 37.4 µs | 60.3 µs | 0.6191× | 31 | 136 | direct |
| exp | 1.23456789 | 4096 bits | 98.5 µs | 197.4 µs | 0.4988× | 31 | 136 | direct |
| exp10 | 0.7 | 256 bits | 2.8 µs | 9.4 µs | 0.2946× | 31 | 136 | direct |
| exp10 | 0.7 | 512 bits | 8.2 µs | 18.8 µs | 0.4371× | 31 | 136 | direct |
| exp10 | 0.7 | 768 bits | 8.9 µs | 24.4 µs | 0.3674× | 31 | 136 | direct |
| exp10 | 0.7 | 1024 bits | 14.9 µs | 35.6 µs | 0.4189× | 101 | 143 | direct |
| exp10 | 0.7 | 2048 bits | 39.5 µs | 109.0 µs | 0.3626× | 31 | 136 | direct |
| exp10 | 0.7 | 4096 bits | 103.2 µs | 321.7 µs | 0.3208× | 31 | 136 | direct |
| exp2 | 0.7 | 256 bits | 2.4 µs | 3.5 µs | 0.6823× | 63 | 137 | direct |
| exp2 | 0.7 | 512 bits | 6.0 µs | 7.4 µs | 0.8150× | 63 | 137 | direct |
| exp2 | 0.7 | 768 bits | 10.7 µs | 15.7 µs | 0.6795× | 63 | 137 | direct |
| exp2 | 0.7 | 1024 bits | 15.3 µs | 19.7 µs | 0.7776× | 63 | 137 | direct |
| exp2 | 0.7 | 2048 bits | 37.9 µs | 60.3 µs | 0.6285× | 63 | 137 | direct |
| exp2 | 0.7 | 4096 bits | 97.3 µs | 193.6 µs | 0.5023× | 63 | 137 | direct |
| expm1 | 0.7 | 256 bits | 1.9 µs | 2.9 µs | 0.6522× | 63 | 137 | direct |
| expm1 | 0.7 | 512 bits | 5.6 µs | 6.3 µs | 0.8896× | 63 | 137 | direct |
| expm1 | 0.7 | 768 bits | 9.6 µs | 10.1 µs | 0.9503× | 63 | 137 | direct |
| expm1 | 0.7 | 1024 bits | 14.8 µs | 16.6 µs | 0.8917× | 63 | 137 | direct |
| expm1 | 0.7 | 2048 bits | 43.7 µs | 52.1 µs | 0.8392× | 63 | 137 | direct |
| expm1 | 0.7 | 4096 bits | 129.4 µs | 176.1 µs | 0.7347× | 63 | 137 | direct |
| floor | 0.7 | 256 bits | 25.1 ns | 35.1 ns | 0.7137× | 31 | 136 | direct |
| floor | 0.7 | 512 bits | 34.0 ns | 35.5 ns | 0.9579× | 31 | 136 | direct |
| floor | 0.7 | 768 bits | 23.0 ns | 39.9 ns | 0.5768× | 31 | 136 | direct |
| floor | 0.7 | 1024 bits | 25.4 ns | 34.6 ns | 0.7326× | 31 | 136 | direct |
| floor | 0.7 | 2048 bits | 22.5 ns | 50.3 ns | 0.4464× | 31 | 136 | direct |
| floor | 0.7 | 4096 bits | 24.1 ns | 137.1 ns | 0.1759× | 31 | 136 | direct |
| gamma | 2.345 | 256 bits | 35.1 µs | 39.9 µs | 0.8799× | 31 | 136 | direct |
| gamma | 2.345 | 512 bits | 68.6 µs | 95.7 µs | 0.7168× | 31 | 136 | direct |
| gamma | 2.345 | 768 bits | 124.8 µs | 171.0 µs | 0.7300× | 31 | 136 | direct |
| gamma | 2.345 | 1024 bits | 198.1 µs | 274.7 µs | 0.7210× | 31 | 136 | direct |
| gamma | 2.345 | 2048 bits | 813.6 µs | 1.180 ms | 0.6895× | 31 | 136 | direct |
| gamma | 2.345 | 4096 bits | 5.017 ms | 5.605 ms | 0.8951× | 31 | 136 | direct |
| hypot | 0.7, 1.2 | 256 bits | 316.4 ns | 591.0 ns | 0.5353× | 31 | 136 | direct |
| hypot | 0.7, 1.2 | 512 bits | 533.3 ns | 823.8 ns | 0.6474× | 31 | 136 | direct |
| hypot | 0.7, 1.2 | 768 bits | 788.6 ns | 1.0 µs | 0.7511× | 31 | 136 | direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.0 µs | 1.5 µs | 0.6995× | 31 | 136 | direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.7 µs | 3.3 µs | 0.8139× | 31 | 136 | direct |
| hypot | 0.7, 1.2 | 4096 bits | 6.1 µs | 9.3 µs | 0.6619× | 31 | 136 | direct |
| inv | 0.7 | 256 bits | 153.8 ns | 176.8 ns | 0.8700× | 63 | 137 | direct |
| inv | 0.7 | 512 bits | 256.3 ns | 287.5 ns | 0.8917× | 63 | 137 | direct |
| inv | 0.7 | 768 bits | 347.7 ns | 359.2 ns | 0.9679× | 63 | 137 | direct |
| inv | 0.7 | 1024 bits | 489.9 ns | 552.1 ns | 0.8874× | 63 | 137 | direct |
| inv | 0.7 | 2048 bits | 1.5 µs | 1.6 µs | 0.9677× | 63 | 137 | direct |
| inv | 0.7 | 4096 bits | 4.1 µs | 4.3 µs | 0.9722× | 101 | 138 | direct |
| lg | 2.345678 | 256 bits | 2.8 µs | 11.9 µs | 0.2352× | 31 | 136 | direct |
| lg | 2.345678 | 512 bits | 4.0 µs | 19.1 µs | 0.2082× | 31 | 136 | direct |
| lg | 2.345678 | 768 bits | 7.3 µs | 29.9 µs | 0.2441× | 31 | 136 | direct |
| lg | 2.345678 | 1024 bits | 10.9 µs | 39.3 µs | 0.2782× | 31 | 136 | direct |
| lg | 2.345678 | 2048 bits | 30.4 µs | 109.4 µs | 0.2782× | 31 | 136 | direct |
| lg | 2.345678 | 4096 bits | 119.5 µs | 258.5 µs | 0.4623× | 31 | 136 | direct |
| lgamma | 2.345 | 256 bits | 34.4 µs | 41.8 µs | 0.8235× | 31 | 136 | direct |
| lgamma | 2.345 | 512 bits | 69.1 µs | 96.7 µs | 0.7145× | 31 | 136 | direct |
| lgamma | 2.345 | 768 bits | 132.8 µs | 189.1 µs | 0.7024× | 31 | 136 | direct |
| lgamma | 2.345 | 1024 bits | 214.5 µs | 342.5 µs | 0.6262× | 31 | 136 | direct |
| lgamma | 2.345 | 2048 bits | 792.8 µs | 1.179 ms | 0.6724× | 31 | 136 | direct |
| lgamma | 2.345 | 4096 bits | 3.633 ms | 4.992 ms | 0.7276× | 31 | 136 | direct |
| ln | 2.345678 | 256 bits | 2.7 µs | 5.1 µs | 0.5316× | 31 | 136 | direct |
| ln | 2.345678 | 512 bits | 3.8 µs | 8.7 µs | 0.4420× | 31 | 136 | direct |
| ln | 2.345678 | 768 bits | 6.7 µs | 13.2 µs | 0.5065× | 31 | 136 | direct |
| ln | 2.345678 | 1024 bits | 12.4 µs | 19.2 µs | 0.6420× | 31 | 136 | direct |
| ln | 2.345678 | 2048 bits | 30.2 µs | 47.2 µs | 0.6395× | 31 | 136 | direct |
| ln | 2.345678 | 4096 bits | 118.6 µs | 127.7 µs | 0.9290× | 31 | 136 | direct |
| log | 2.345678 | 256 bits | 2.7 µs | 6.2 µs | 0.4315× | 31 | 136 | direct |
| log | 2.345678 | 512 bits | 3.8 µs | 8.6 µs | 0.4402× | 31 | 136 | direct |
| log | 2.345678 | 768 bits | 6.8 µs | 12.9 µs | 0.5298× | 31 | 136 | direct |
| log | 2.345678 | 1024 bits | 11.7 µs | 18.2 µs | 0.6442× | 31 | 136 | direct |
| log | 2.345678 | 2048 bits | 30.1 µs | 46.5 µs | 0.6463× | 31 | 136 | direct |
| log | 2.345678 | 4096 bits | 119.6 µs | 126.9 µs | 0.9423× | 31 | 136 | direct |
| log10 | 2.345678 | 256 bits | 3.1 µs | 13.6 µs | 0.2310× | 31 | 136 | direct |
| log10 | 2.345678 | 512 bits | 4.1 µs | 22.3 µs | 0.1820× | 31 | 136 | direct |
| log10 | 2.345678 | 768 bits | 7.2 µs | 33.6 µs | 0.2127× | 31 | 136 | direct |
| log10 | 2.345678 | 1024 bits | 10.7 µs | 36.2 µs | 0.2956× | 31 | 136 | direct |
| log10 | 2.345678 | 2048 bits | 28.4 µs | 84.3 µs | 0.3367× | 31 | 136 | direct |
| log10 | 2.345678 | 4096 bits | 113.6 µs | 242.6 µs | 0.4680× | 101 | 146 | direct |
| log1p | 0.7 | 256 bits | 3.3 µs | 5.2 µs | 0.6308× | 31 | 136 | direct |
| log1p | 0.7 | 512 bits | 6.1 µs | 9.4 µs | 0.6457× | 31 | 136 | direct |
| log1p | 0.7 | 768 bits | 8.0 µs | 13.9 µs | 0.5748× | 31 | 136 | direct |
| log1p | 0.7 | 1024 bits | 13.2 µs | 18.6 µs | 0.7087× | 31 | 136 | direct |
| log1p | 0.7 | 2048 bits | 34.0 µs | 41.6 µs | 0.8163× | 31 | 136 | direct |
| log1p | 0.7 | 4096 bits | 113.4 µs | 118.6 µs | 0.9564× | 101 | 147 | direct |
| log2 | 2.345678 | 256 bits | 2.8 µs | 5.3 µs | 0.5164× | 63 | 137 | direct |
| log2 | 2.345678 | 512 bits | 4.3 µs | 9.8 µs | 0.4379× | 63 | 137 | direct |
| log2 | 2.345678 | 768 bits | 6.6 µs | 13.9 µs | 0.4721× | 63 | 137 | direct |
| log2 | 2.345678 | 1024 bits | 11.3 µs | 19.1 µs | 0.5936× | 63 | 137 | direct |
| log2 | 2.345678 | 2048 bits | 29.9 µs | 42.8 µs | 0.6985× | 63 | 137 | direct |
| log2 | 2.345678 | 4096 bits | 117.7 µs | 125.1 µs | 0.9408× | 63 | 137 | direct |
| mul | 0.7, 0.7 | 256 bits | 76.1 ns | 79.9 ns | 0.9521× | 31 | 136 | direct |
| mul | 0.7, 0.7 | 512 bits | 130.9 ns | 141.6 ns | 0.9245× | 31 | 136 | direct |
| mul | 0.7, 0.7 | 768 bits | 166.6 ns | 287.0 ns | 0.5805× | 31 | 136 | direct |
| mul | 0.7, 0.7 | 1024 bits | 216.9 ns | 346.8 ns | 0.6254× | 31 | 136 | direct |
| mul | 0.7, 0.7 | 2048 bits | 564.5 ns | 928.8 ns | 0.6078× | 31 | 136 | direct |
| mul | 0.7, 0.7 | 4096 bits | 1.6 µs | 3.5 µs | 0.4469× | 31 | 136 | direct |
| neg | 0.7 | 256 bits | 12.7 ns | 33.3 ns | 0.3809× | 31 | 136 | direct |
| neg | 0.7 | 512 bits | 14.4 ns | 34.4 ns | 0.4193× | 31 | 136 | direct |
| neg | 0.7 | 768 bits | 16.6 ns | 38.9 ns | 0.4262× | 31 | 136 | direct |
| neg | 0.7 | 1024 bits | 18.5 ns | 39.1 ns | 0.4737× | 31 | 136 | direct |
| neg | 0.7 | 2048 bits | 18.4 ns | 48.0 ns | 0.3829× | 31 | 136 | direct |
| neg | 0.7 | 4096 bits | 40.1 ns | 144.9 ns | 0.2765× | 31 | 136 | direct |
| pow | 1.23456789, 3.5 | 256 bits | 812.9 ns | 8.6 µs | 0.0949× | 31 | 136 | direct |
| pow | 1.23456789, 3.5 | 512 bits | 2.3 µs | 15.6 µs | 0.1482× | 31 | 136 | direct |
| pow | 1.23456789, 3.5 | 768 bits | 3.8 µs | 26.7 µs | 0.1439× | 31 | 136 | direct |
| pow | 1.23456789, 3.5 | 1024 bits | 6.8 µs | 40.1 µs | 0.1701× | 31 | 136 | direct |
| pow | 1.23456789, 3.5 | 2048 bits | 15.9 µs | 102.1 µs | 0.1553× | 31 | 136 | direct |
| pow | 1.23456789, 3.5 | 4096 bits | 48.9 µs | 348.7 µs | 0.1403× | 31 | 136 | direct |
| pow_int | 1.23456789, 3 | 256 bits | 162.9 ns | 279.7 ns | 0.5825× | 31 | 136 | direct |
| pow_int | 1.23456789, 3 | 512 bits | 309.4 ns | 420.1 ns | 0.7364× | 31 | 136 | direct |
| pow_int | 1.23456789, 3 | 768 bits | 539.9 ns | 654.1 ns | 0.8255× | 31 | 136 | direct |
| pow_int | 1.23456789, 3 | 1024 bits | 960.4 ns | 973.3 ns | 0.9867× | 31 | 136 | direct |
| pow_int | 1.23456789, 3 | 2048 bits | 1.6 µs | 3.3 µs | 0.5009× | 31 | 136 | direct |
| pow_int | 1.23456789, 3 | 4096 bits | 4.6 µs | 8.8 µs | 0.5254× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789, 3 | 256 bits | 180.1 ns | 303.2 ns | 0.5939× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789, 3 | 512 bits | 299.6 ns | 482.1 ns | 0.6215× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789, 3 | 768 bits | 534.1 ns | 653.0 ns | 0.8179× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789, 3 | 1024 bits | 902.3 ns | 935.5 ns | 0.9646× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789, 3 | 2048 bits | 1.7 µs | 2.7 µs | 0.6319× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789, 3 | 4096 bits | 4.6 µs | 8.7 µs | 0.5342× | 31 | 136 | direct |
| round | 0.7 | 256 bits | 25.9 ns | 46.4 ns | 0.5585× | 31 | 136 | direct |
| round | 0.7 | 512 bits | 29.4 ns | 46.3 ns | 0.6343× | 31 | 136 | direct |
| round | 0.7 | 768 bits | 26.5 ns | 53.3 ns | 0.4971× | 31 | 136 | direct |
| round | 0.7 | 1024 bits | 29.2 ns | 52.8 ns | 0.5517× | 31 | 136 | direct |
| round | 0.7 | 2048 bits | 26.2 ns | 62.0 ns | 0.4219× | 31 | 136 | direct |
| round | 0.7 | 4096 bits | 29.5 ns | 154.5 ns | 0.1911× | 31 | 136 | direct |
| sec | 0.7 | 256 bits | 2.2 µs | 2.6 µs | 0.8279× | 31 | 136 | direct |
| sec | 0.7 | 512 bits | 4.2 µs | 5.1 µs | 0.8239× | 31 | 136 | direct |
| sec | 0.7 | 768 bits | 8.5 µs | 9.1 µs | 0.9350× | 31 | 136 | direct |
| sec | 0.7 | 1024 bits | 12.3 µs | 14.8 µs | 0.8318× | 31 | 136 | direct |
| sec | 0.7 | 2048 bits | 40.1 µs | 46.4 µs | 0.8639× | 31 | 136 | direct |
| sec | 0.7 | 4096 bits | 125.7 µs | 173.5 µs | 0.7242× | 31 | 136 | direct |
| sech | 0.7 | 256 bits | 2.2 µs | 3.2 µs | 0.6797× | 31 | 136 | direct |
| sech | 0.7 | 512 bits | 4.2 µs | 6.5 µs | 0.6473× | 31 | 136 | direct |
| sech | 0.7 | 768 bits | 7.2 µs | 10.6 µs | 0.6776× | 31 | 136 | direct |
| sech | 0.7 | 1024 bits | 12.1 µs | 17.2 µs | 0.7033× | 31 | 136 | direct |
| sech | 0.7 | 2048 bits | 38.7 µs | 51.7 µs | 0.7478× | 31 | 136 | direct |
| sech | 0.7 | 4096 bits | 131.6 µs | 206.5 µs | 0.6372× | 31 | 136 | direct |
| sin | 0.567 | 256 bits | 2.0 µs | 2.8 µs | 0.7157× | 31 | 136 | direct |
| sin | 0.567 | 512 bits | 6.2 µs | 6.7 µs | 0.9284× | 31 | 136 | direct |
| sin | 0.567 | 768 bits | 7.8 µs | 9.5 µs | 0.8134× | 31 | 136 | direct |
| sin | 0.567 | 1024 bits | 12.7 µs | 15.5 µs | 0.8212× | 31 | 136 | direct |
| sin | 0.567 | 2048 bits | 38.1 µs | 44.2 µs | 0.8619× | 31 | 136 | direct |
| sin | 0.567 | 4096 bits | 138.4 µs | 186.8 µs | 0.7413× | 31 | 136 | direct |
| sinh | 0.7 | 256 bits | 1.9 µs | 2.9 µs | 0.6611× | 31 | 136 | direct |
| sinh | 0.7 | 512 bits | 5.1 µs | 6.6 µs | 0.7741× | 31 | 136 | direct |
| sinh | 0.7 | 768 bits | 7.7 µs | 10.5 µs | 0.7378× | 31 | 136 | direct |
| sinh | 0.7 | 1024 bits | 13.0 µs | 17.8 µs | 0.7281× | 31 | 136 | direct |
| sinh | 0.7 | 2048 bits | 36.7 µs | 50.2 µs | 0.7317× | 31 | 136 | direct |
| sinh | 0.7 | 4096 bits | 148.6 µs | 237.1 µs | 0.6267× | 31 | 136 | direct |
| sqr | 0.7 | 256 bits | 66.6 ns | 82.2 ns | 0.8095× | 63 | 137 | direct |
| sqr | 0.7 | 512 bits | 102.3 ns | 126.1 ns | 0.8110× | 63 | 137 | direct |
| sqr | 0.7 | 768 bits | 148.5 ns | 193.1 ns | 0.7687× | 63 | 137 | direct |
| sqr | 0.7 | 1024 bits | 221.6 ns | 294.2 ns | 0.7535× | 63 | 137 | direct |
| sqr | 0.7 | 2048 bits | 534.0 ns | 561.6 ns | 0.9509× | 63 | 137 | direct |
| sqr | 0.7 | 4096 bits | 1.4 µs | 1.7 µs | 0.7838× | 63 | 137 | direct |
| sqrt | 1.23456789 | 256 bits | 199.3 ns | 308.6 ns | 0.6457× | 63 | 137 | direct |
| sqrt | 1.23456789 | 512 bits | 350.0 ns | 421.3 ns | 0.8308× | 63 | 137 | direct |
| sqrt | 1.23456789 | 768 bits | 525.4 ns | 552.3 ns | 0.9512× | 63 | 137 | direct |
| sqrt | 1.23456789 | 1024 bits | 685.5 ns | 734.5 ns | 0.9333× | 63 | 137 | direct |
| sqrt | 1.23456789 | 2048 bits | 1.2 µs | 1.3 µs | 0.8628× | 63 | 137 | direct |
| sqrt | 1.23456789 | 4096 bits | 2.8 µs | 3.1 µs | 0.9293× | 63 | 137 | direct |
| sub | 0.7, 0.7 | 256 bits | 24.6 ns | 42.9 ns | 0.5726× | 31 | 136 | direct |
| sub | 0.7, 0.7 | 512 bits | 27.7 ns | 47.2 ns | 0.5872× | 31 | 136 | direct |
| sub | 0.7, 0.7 | 768 bits | 27.9 ns | 52.3 ns | 0.5334× | 31 | 136 | direct |
| sub | 0.7, 0.7 | 1024 bits | 26.0 ns | 54.6 ns | 0.4775× | 31 | 136 | direct |
| sub | 0.7, 0.7 | 2048 bits | 28.8 ns | 82.4 ns | 0.3492× | 31 | 136 | direct |
| sub | 0.7, 0.7 | 4096 bits | 33.8 ns | 206.7 ns | 0.1634× | 31 | 136 | direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 111.4 ns | 150.4 ns | 0.7407× | 31 | 136 | composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 215.3 ns | 221.4 ns | 0.9725× | 31 | 136 | composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 283.4 ns | 342.2 ns | 0.8281× | 31 | 136 | composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 379.7 ns | 416.3 ns | 0.9121× | 31 | 136 | composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 700.1 ns | 1.1 µs | 0.6302× | 31 | 136 | composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 1.5 µs | 3.0 µs | 0.5160× | 31 | 136 | composition |
| tan | 0.7 | 256 bits | 2.7 µs | 3.6 µs | 0.7384× | 31 | 136 | direct |
| tan | 0.7 | 512 bits | 5.0 µs | 6.3 µs | 0.7838× | 31 | 136 | direct |
| tan | 0.7 | 768 bits | 10.9 µs | 12.2 µs | 0.8965× | 31 | 136 | direct |
| tan | 0.7 | 1024 bits | 12.5 µs | 16.1 µs | 0.7770× | 31 | 136 | direct |
| tan | 0.7 | 2048 bits | 39.6 µs | 49.8 µs | 0.7946× | 31 | 136 | direct |
| tan | 0.7 | 4096 bits | 129.6 µs | 198.7 µs | 0.6520× | 31 | 136 | direct |
| tanh | 0.7 | 256 bits | 2.7 µs | 3.1 µs | 0.8663× | 31 | 136 | direct |
| tanh | 0.7 | 512 bits | 4.8 µs | 6.0 µs | 0.8039× | 31 | 136 | direct |
| tanh | 0.7 | 768 bits | 9.0 µs | 10.8 µs | 0.8334× | 31 | 136 | direct |
| tanh | 0.7 | 1024 bits | 13.0 µs | 21.6 µs | 0.6027× | 31 | 136 | direct |
| tanh | 0.7 | 2048 bits | 42.3 µs | 50.8 µs | 0.8330× | 31 | 136 | direct |
| tanh | 0.7 | 4096 bits | 124.2 µs | 195.4 µs | 0.6353× | 31 | 136 | direct |
| zeta | 2.345 | 256 bits | 216.3 µs | 1.123 ms | 0.1926× | 7 | 149 | direct |
| zeta | 2.345 | 512 bits | 277.7 µs | 4.513 ms | 0.0615× | 7 | 149 | direct |
| zeta | 2.345 | 768 bits | 535.5 µs | 10.893 ms | 0.0492× | 7 | 149 | direct |
| zeta | 2.345 | 1024 bits | 851.0 µs | 22.272 ms | 0.0382× | 7 | 149 | direct |
| zeta | 2.345 | 2048 bits | 3.478 ms | 134.777 ms | 0.0258× | 7 | 149 | direct |
| zeta | 2.345 | 4096 bits | 16.784 ms | 832.813 ms | 0.0202× | 7 | 149 | direct |

#### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Samples | Local run | Reference method |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 12.6 µs | 58.4 µs | 0.2155× | 31 | 136 | direct |
| acos | 0.7+0.125i | 512 bits | 21.6 µs | 89.2 µs | 0.2418× | 31 | 136 | direct |
| acos | 0.7+0.125i | 768 bits | 30.8 µs | 128.9 µs | 0.2393× | 31 | 136 | direct |
| acos | 0.7+0.125i | 1024 bits | 44.3 µs | 89.3 µs | 0.4963× | 31 | 136 | direct |
| acos | 0.7+0.125i | 2048 bits | 118.6 µs | 184.8 µs | 0.6418× | 31 | 136 | direct |
| acos | 0.7+0.125i | 4096 bits | 375.6 µs | 521.1 µs | 0.7208× | 31 | 136 | direct |
| acosh | 2.345+0.125i | 256 bits | 10.8 µs | 44.9 µs | 0.2409× | 31 | 136 | direct |
| acosh | 2.345+0.125i | 512 bits | 17.4 µs | 72.8 µs | 0.2394× | 31 | 136 | direct |
| acosh | 2.345+0.125i | 768 bits | 29.9 µs | 105.8 µs | 0.2826× | 31 | 136 | direct |
| acosh | 2.345+0.125i | 1024 bits | 48.1 µs | 68.3 µs | 0.7045× | 31 | 136 | direct |
| acosh | 2.345+0.125i | 2048 bits | 118.4 µs | 326.2 µs | 0.3630× | 31 | 136 | direct |
| acosh | 2.345+0.125i | 4096 bits | 409.9 µs | 477.0 µs | 0.8592× | 31 | 136 | direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 112.3 ns | 128.7 ns | 0.8723× | 63 | 137 | direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 125.1 ns | 136.1 ns | 0.9189× | 63 | 137 | direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 117.8 ns | 155.3 ns | 0.7585× | 63 | 137 | direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 113.8 ns | 183.1 ns | 0.6214× | 63 | 137 | direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 123.5 ns | 341.4 ns | 0.3618× | 63 | 137 | direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 135.9 ns | 616.7 ns | 0.2203× | 63 | 137 | direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 450.3 ns | 534.5 ns | 0.8426× | 31 | 136 | composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 551.9 ns | 813.9 ns | 0.6780× | 31 | 136 | composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 747.6 ns | 1.4 µs | 0.5360× | 31 | 136 | composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 806.6 ns | 2.1 µs | 0.3889× | 31 | 136 | composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.3 µs | 3.0 µs | 0.4393× | 31 | 136 | composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.0 µs | 6.4 µs | 0.4658× | 31 | 136 | composition |
| asin | 0.7+0.125i | 256 bits | 10.4 µs | 56.7 µs | 0.1835× | 31 | 136 | direct |
| asin | 0.7+0.125i | 512 bits | 18.9 µs | 111.1 µs | 0.1704× | 31 | 136 | direct |
| asin | 0.7+0.125i | 768 bits | 28.0 µs | 124.8 µs | 0.2242× | 31 | 136 | direct |
| asin | 0.7+0.125i | 1024 bits | 41.7 µs | 175.4 µs | 0.2377× | 31 | 136 | direct |
| asin | 0.7+0.125i | 2048 bits | 114.4 µs | 364.1 µs | 0.3144× | 31 | 136 | direct |
| asin | 0.7+0.125i | 4096 bits | 375.0 µs | 570.7 µs | 0.6570× | 31 | 136 | direct |
| asinh | 0.7+0.125i | 256 bits | 13.2 µs | 48.4 µs | 0.2724× | 31 | 136 | direct |
| asinh | 0.7+0.125i | 512 bits | 22.5 µs | 78.7 µs | 0.2856× | 31 | 136 | direct |
| asinh | 0.7+0.125i | 768 bits | 30.5 µs | 104.5 µs | 0.2918× | 31 | 136 | direct |
| asinh | 0.7+0.125i | 1024 bits | 56.2 µs | 157.6 µs | 0.3563× | 31 | 136 | direct |
| asinh | 0.7+0.125i | 2048 bits | 123.5 µs | 358.7 µs | 0.3444× | 31 | 136 | direct |
| asinh | 0.7+0.125i | 4096 bits | 376.4 µs | 1.116 ms | 0.3372× | 31 | 136 | direct |
| atan | 0.7+0.125i | 256 bits | 10.2 µs | 57.3 µs | 0.1787× | 31 | 136 | direct |
| atan | 0.7+0.125i | 512 bits | 16.2 µs | 73.4 µs | 0.2214× | 31 | 136 | direct |
| atan | 0.7+0.125i | 768 bits | 24.7 µs | 100.4 µs | 0.2463× | 31 | 136 | direct |
| atan | 0.7+0.125i | 1024 bits | 42.0 µs | 155.5 µs | 0.2701× | 31 | 136 | direct |
| atan | 0.7+0.125i | 2048 bits | 110.1 µs | 336.9 µs | 0.3267× | 31 | 136 | direct |
| atan | 0.7+0.125i | 4096 bits | 409.3 µs | 985.5 µs | 0.4153× | 31 | 136 | direct |
| atanh | 0.7+0.125i | 256 bits | 8.3 µs | 40.8 µs | 0.2034× | 31 | 136 | direct |
| atanh | 0.7+0.125i | 512 bits | 16.3 µs | 71.1 µs | 0.2291× | 31 | 136 | direct |
| atanh | 0.7+0.125i | 768 bits | 22.0 µs | 94.8 µs | 0.2320× | 31 | 136 | direct |
| atanh | 0.7+0.125i | 1024 bits | 33.7 µs | 133.7 µs | 0.2523× | 31 | 136 | direct |
| atanh | 0.7+0.125i | 2048 bits | 105.2 µs | 330.1 µs | 0.3186× | 31 | 136 | direct |
| atanh | 0.7+0.125i | 4096 bits | 347.2 µs | 978.9 µs | 0.3547× | 31 | 136 | direct |
| conj | 0.7+0.125i | 256 bits | 54.6 ns | 72.3 ns | 0.7558× | 63 | 137 | direct |
| conj | 0.7+0.125i | 512 bits | 66.2 ns | 73.7 ns | 0.8981× | 63 | 137 | direct |
| conj | 0.7+0.125i | 768 bits | 63.7 ns | 79.3 ns | 0.8040× | 63 | 137 | direct |
| conj | 0.7+0.125i | 1024 bits | 61.1 ns | 99.2 ns | 0.6163× | 63 | 137 | direct |
| conj | 0.7+0.125i | 2048 bits | 61.7 ns | 192.4 ns | 0.3204× | 63 | 137 | direct |
| conj | 0.7+0.125i | 4096 bits | 82.4 ns | 370.1 ns | 0.2227× | 63 | 137 | direct |
| cos | 0.7+0.125i | 256 bits | 5.4 µs | 18.1 µs | 0.3000× | 31 | 136 | direct |
| cos | 0.7+0.125i | 512 bits | 8.8 µs | 14.7 µs | 0.5978× | 31 | 136 | direct |
| cos | 0.7+0.125i | 768 bits | 15.9 µs | 23.9 µs | 0.6673× | 31 | 136 | direct |
| cos | 0.7+0.125i | 1024 bits | 21.2 µs | 34.8 µs | 0.6077× | 31 | 136 | direct |
| cos | 0.7+0.125i | 2048 bits | 60.6 µs | 109.7 µs | 0.5529× | 31 | 136 | direct |
| cos | 0.7+0.125i | 4096 bits | 195.9 µs | 421.1 µs | 0.4652× | 31 | 136 | direct |
| cosh | 0.7+0.125i | 256 bits | 5.3 µs | 8.7 µs | 0.6072× | 31 | 136 | direct |
| cosh | 0.7+0.125i | 512 bits | 9.1 µs | 14.0 µs | 0.6504× | 31 | 136 | direct |
| cosh | 0.7+0.125i | 768 bits | 14.0 µs | 21.6 µs | 0.6514× | 31 | 136 | direct |
| cosh | 0.7+0.125i | 1024 bits | 20.6 µs | 83.2 µs | 0.2471× | 31 | 136 | direct |
| cosh | 0.7+0.125i | 2048 bits | 62.5 µs | 88.5 µs | 0.7067× | 31 | 136 | direct |
| cosh | 0.7+0.125i | 4096 bits | 193.8 µs | 323.6 µs | 0.5991× | 31 | 136 | direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 715.5 ns | 6.6 µs | 0.1087× | 31 | 136 | direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 805.1 ns | 9.4 µs | 0.0855× | 31 | 136 | direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 950.7 ns | 14.2 µs | 0.0668× | 31 | 136 | direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.2 µs | 21.4 µs | 0.0566× | 31 | 136 | direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 4.6 µs | 43.5 µs | 0.1059× | 31 | 136 | direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 13.0 µs | 127.0 µs | 0.1026× | 31 | 136 | direct |
| exp | 1.23456789+0.125i | 256 bits | 6.7 µs | 10.8 µs | 0.6190× | 31 | 136 | direct |
| exp | 1.23456789+0.125i | 512 bits | 9.6 µs | 20.6 µs | 0.4685× | 31 | 136 | direct |
| exp | 1.23456789+0.125i | 768 bits | 14.2 µs | 36.1 µs | 0.3928× | 31 | 136 | direct |
| exp | 1.23456789+0.125i | 1024 bits | 24.1 µs | 61.9 µs | 0.3890× | 31 | 136 | direct |
| exp | 1.23456789+0.125i | 2048 bits | 55.0 µs | 184.6 µs | 0.2981× | 31 | 136 | direct |
| exp | 1.23456789+0.125i | 4096 bits | 168.3 µs | 710.7 µs | 0.2368× | 31 | 136 | direct |
| inv | 0.7+0.125i | 256 bits | 1.0 µs | 1.8 µs | 0.5900× | 63 | 137 | direct |
| inv | 0.7+0.125i | 512 bits | 993.0 ns | 2.3 µs | 0.4373× | 63 | 137 | direct |
| inv | 0.7+0.125i | 768 bits | 1.7 µs | 3.1 µs | 0.5396× | 63 | 137 | direct |
| inv | 0.7+0.125i | 1024 bits | 1.9 µs | 3.3 µs | 0.5867× | 63 | 137 | direct |
| inv | 0.7+0.125i | 2048 bits | 3.8 µs | 5.4 µs | 0.7120× | 63 | 137 | direct |
| inv | 0.7+0.125i | 4096 bits | 10.8 µs | 11.2 µs | 0.9650× | 63 | 137 | direct |
| lg | 2.345678+0.125i | 256 bits | 8.6 µs | 24.8 µs | 0.3484× | 31 | 136 | direct |
| lg | 2.345678+0.125i | 512 bits | 14.5 µs | 43.0 µs | 0.3362× | 31 | 136 | direct |
| lg | 2.345678+0.125i | 768 bits | 27.1 µs | 62.8 µs | 0.4322× | 31 | 136 | direct |
| lg | 2.345678+0.125i | 1024 bits | 39.1 µs | 80.7 µs | 0.4845× | 31 | 136 | direct |
| lg | 2.345678+0.125i | 2048 bits | 143.4 µs | 247.8 µs | 0.5789× | 31 | 136 | direct |
| lg | 2.345678+0.125i | 4096 bits | 405.2 µs | 682.0 µs | 0.5941× | 31 | 136 | direct |
| ln | 2.345678+0.125i | 256 bits | 8.2 µs | 17.4 µs | 0.4692× | 31 | 136 | direct |
| ln | 2.345678+0.125i | 512 bits | 14.1 µs | 36.4 µs | 0.3862× | 31 | 136 | direct |
| ln | 2.345678+0.125i | 768 bits | 25.2 µs | 44.0 µs | 0.5729× | 31 | 136 | direct |
| ln | 2.345678+0.125i | 1024 bits | 37.9 µs | 60.8 µs | 0.6231× | 31 | 136 | direct |
| ln | 2.345678+0.125i | 2048 bits | 104.0 µs | 152.8 µs | 0.6804× | 31 | 136 | direct |
| ln | 2.345678+0.125i | 4096 bits | 351.5 µs | 442.8 µs | 0.7938× | 101 | 144 | direct |
| log | 2.345678+0.125i | 256 bits | 10.4 µs | 17.6 µs | 0.5889× | 31 | 136 | direct |
| log | 2.345678+0.125i | 512 bits | 15.7 µs | 35.1 µs | 0.4477× | 31 | 136 | direct |
| log | 2.345678+0.125i | 768 bits | 20.2 µs | 45.3 µs | 0.4448× | 31 | 136 | direct |
| log | 2.345678+0.125i | 1024 bits | 37.5 µs | 61.8 µs | 0.6067× | 31 | 136 | direct |
| log | 2.345678+0.125i | 2048 bits | 110.6 µs | 154.6 µs | 0.7154× | 31 | 136 | direct |
| log | 2.345678+0.125i | 4096 bits | 388.9 µs | 463.4 µs | 0.8392× | 31 | 136 | direct |
| log10 | 2.345678+0.125i | 256 bits | 8.8 µs | 30.7 µs | 0.2879× | 31 | 136 | direct |
| log10 | 2.345678+0.125i | 512 bits | 16.4 µs | 47.7 µs | 0.3439× | 31 | 136 | direct |
| log10 | 2.345678+0.125i | 768 bits | 26.7 µs | 64.2 µs | 0.4162× | 31 | 136 | direct |
| log10 | 2.345678+0.125i | 1024 bits | 39.5 µs | 84.8 µs | 0.4653× | 31 | 136 | direct |
| log10 | 2.345678+0.125i | 2048 bits | 109.7 µs | 198.8 µs | 0.5516× | 31 | 136 | direct |
| log10 | 2.345678+0.125i | 4096 bits | 390.2 µs | 688.4 µs | 0.5668× | 31 | 136 | direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 345.3 ns | 421.4 ns | 0.8194× | 31 | 136 | direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 422.0 ns | 736.6 ns | 0.5729× | 31 | 136 | direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 572.4 ns | 1.2 µs | 0.4751× | 31 | 136 | direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 633.9 ns | 1.8 µs | 0.3616× | 31 | 136 | direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.2 µs | 2.8 µs | 0.4433× | 31 | 136 | direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.9 µs | 6.7 µs | 0.4281× | 31 | 136 | direct |
| neg | 0.7+0.125i | 256 bits | 56.3 ns | 79.5 ns | 0.7073× | 31 | 136 | direct |
| neg | 0.7+0.125i | 512 bits | 70.8 ns | 78.2 ns | 0.9055× | 31 | 136 | direct |
| neg | 0.7+0.125i | 768 bits | 58.0 ns | 83.3 ns | 0.6954× | 31 | 136 | direct |
| neg | 0.7+0.125i | 1024 bits | 53.3 ns | 105.0 ns | 0.5072× | 31 | 136 | direct |
| neg | 0.7+0.125i | 2048 bits | 59.0 ns | 227.0 ns | 0.2598× | 31 | 136 | direct |
| neg | 0.7+0.125i | 4096 bits | 73.0 ns | 401.3 ns | 0.1820× | 31 | 136 | direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 22.8 µs | 36.6 µs | 0.6235× | 31 | 136 | direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 34.3 µs | 67.7 µs | 0.5067× | 31 | 136 | direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 52.3 µs | 96.9 µs | 0.5394× | 31 | 136 | direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 77.0 µs | 132.7 µs | 0.5799× | 31 | 136 | direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 226.8 µs | 433.8 µs | 0.5229× | 31 | 136 | direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 716.6 µs | 1.511 ms | 0.4744× | 31 | 136 | direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 1.0 µs | 1.5 µs | 0.6693× | 31 | 136 | direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 1.2 µs | 2.0 µs | 0.6322× | 31 | 136 | direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 1.6 µs | 2.8 µs | 0.5676× | 31 | 136 | direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 1.8 µs | 3.0 µs | 0.6154× | 31 | 136 | direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 4.9 µs | 8.2 µs | 0.5981× | 31 | 136 | direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 10.3 µs | 19.6 µs | 0.5277× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789+0.125i, 3 | 256 bits | 1.0 µs | 1.5 µs | 0.6914× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789+0.125i, 3 | 512 bits | 1.2 µs | 2.7 µs | 0.4551× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789+0.125i, 3 | 768 bits | 1.6 µs | 2.8 µs | 0.5770× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789+0.125i, 3 | 1024 bits | 1.8 µs | 3.1 µs | 0.5897× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789+0.125i, 3 | 2048 bits | 4.5 µs | 6.1 µs | 0.7412× | 31 | 136 | direct |
| pow (integer exponent) | 1.23456789+0.125i, 3 | 4096 bits | 10.0 µs | 19.7 µs | 0.5095× | 31 | 136 | direct |
| sin | 0.567+0.125i | 256 bits | 4.5 µs | 15.9 µs | 0.2854× | 31 | 136 | direct |
| sin | 0.567+0.125i | 512 bits | 11.3 µs | 24.2 µs | 0.4691× | 31 | 136 | direct |
| sin | 0.567+0.125i | 768 bits | 13.6 µs | 25.4 µs | 0.5365× | 31 | 136 | direct |
| sin | 0.567+0.125i | 1024 bits | 21.9 µs | 36.3 µs | 0.6046× | 31 | 136 | direct |
| sin | 0.567+0.125i | 2048 bits | 60.3 µs | 104.7 µs | 0.5759× | 31 | 136 | direct |
| sin | 0.567+0.125i | 4096 bits | 159.5 µs | 373.2 µs | 0.4273× | 31 | 136 | direct |
| sinh | 0.7+0.125i | 256 bits | 4.9 µs | 8.0 µs | 0.6190× | 31 | 136 | direct |
| sinh | 0.7+0.125i | 512 bits | 9.4 µs | 12.9 µs | 0.7262× | 101 | 148 | direct |
| sinh | 0.7+0.125i | 768 bits | 14.4 µs | 21.0 µs | 0.6865× | 31 | 136 | direct |
| sinh | 0.7+0.125i | 1024 bits | 21.7 µs | 88.0 µs | 0.2465× | 31 | 136 | direct |
| sinh | 0.7+0.125i | 2048 bits | 65.5 µs | 80.3 µs | 0.8158× | 31 | 136 | direct |
| sinh | 0.7+0.125i | 4096 bits | 177.8 µs | 283.0 µs | 0.6284× | 31 | 136 | direct |
| sqr | 0.7+0.125i | 256 bits | 321.3 ns | 567.1 ns | 0.5666× | 63 | 137 | direct |
| sqr | 0.7+0.125i | 512 bits | 402.6 ns | 842.7 ns | 0.4778× | 63 | 137 | direct |
| sqr | 0.7+0.125i | 768 bits | 435.9 ns | 1.0 µs | 0.4303× | 63 | 137 | direct |
| sqr | 0.7+0.125i | 1024 bits | 540.4 ns | 1.0 µs | 0.5294× | 63 | 137 | direct |
| sqr | 0.7+0.125i | 2048 bits | 1.0 µs | 1.9 µs | 0.5250× | 63 | 137 | direct |
| sqr | 0.7+0.125i | 4096 bits | 2.2 µs | 5.2 µs | 0.4148× | 63 | 137 | direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.2 µs | 1.2 µs | 0.9896× | 63 | 137 | direct |
| sqrt | 1.23456789+0.125i | 512 bits | 1.8 µs | 1.8 µs | 1.0008× | 101 | 139 | direct |
| sqrt | 1.23456789+0.125i | 768 bits | 2.2 µs | 2.4 µs | 0.9188× | 63 | 137 | direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 2.9 µs | 3.4 µs | 0.8670× | 63 | 137 | direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 5.5 µs | 6.1 µs | 0.8973× | 63 | 137 | direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 13.2 µs | 13.8 µs | 0.9569× | 63 | 137 | direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 81.9 ns | 84.2 ns | 0.9717× | 31 | 136 | direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 91.1 ns | 106.2 ns | 0.8579× | 31 | 136 | direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 88.6 ns | 109.4 ns | 0.8102× | 31 | 136 | direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 88.3 ns | 136.4 ns | 0.6477× | 31 | 136 | direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 88.6 ns | 261.1 ns | 0.3393× | 31 | 136 | direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 93.3 ns | 496.3 ns | 0.1881× | 31 | 136 | direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 439.1 ns | 525.9 ns | 0.8351× | 31 | 136 | composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 600.2 ns | 826.6 ns | 0.7261× | 31 | 136 | composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 624.0 ns | 1.3 µs | 0.4696× | 31 | 136 | composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 859.9 ns | 1.8 µs | 0.4697× | 31 | 136 | composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.4 µs | 2.9 µs | 0.4655× | 31 | 136 | composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.8 µs | 5.9 µs | 0.4725× | 31 | 136 | composition |
| tan | 0.7+0.125i | 256 bits | 6.2 µs | 12.6 µs | 0.4914× | 31 | 136 | direct |
| tan | 0.7+0.125i | 512 bits | 13.5 µs | 19.3 µs | 0.6976× | 31 | 136 | direct |
| tan | 0.7+0.125i | 768 bits | 14.9 µs | 32.9 µs | 0.4514× | 31 | 136 | direct |
| tan | 0.7+0.125i | 1024 bits | 24.8 µs | 44.7 µs | 0.5556× | 31 | 136 | direct |
| tan | 0.7+0.125i | 2048 bits | 68.7 µs | 121.0 µs | 0.5672× | 31 | 136 | direct |
| tan | 0.7+0.125i | 4096 bits | 183.0 µs | 408.0 µs | 0.4485× | 31 | 136 | direct |
| tanh | 0.7+0.125i | 256 bits | 6.4 µs | 26.7 µs | 0.2387× | 31 | 136 | direct |
| tanh | 0.7+0.125i | 512 bits | 10.1 µs | 17.7 µs | 0.5683× | 31 | 136 | direct |
| tanh | 0.7+0.125i | 768 bits | 17.5 µs | 78.1 µs | 0.2245× | 31 | 136 | direct |
| tanh | 0.7+0.125i | 1024 bits | 24.5 µs | 38.6 µs | 0.6347× | 31 | 136 | direct |
| tanh | 0.7+0.125i | 2048 bits | 71.3 µs | 123.4 µs | 0.5777× | 31 | 136 | direct |
| tanh | 0.7+0.125i | 4096 bits | 180.8 µs | 361.0 µs | 0.5007× | 31 | 136 | direct |

#### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Samples | Local run | Reference method |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | -9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776 | Exact | 16.2 ns | 34.9 ns | 0.4639× | 31 | 136 | direct |
| add | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 26.7 ns | 57.5 ns | 0.4635× | 63 | 137 | direct |
| addmul | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662, 5 | Exact | 58.7 ns | 80.8 ns | 0.7261× | 31 | 136 | composition |
| bit_and | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 24.3 ns | 38.6 ns | 0.6311× | 31 | 136 | direct |
| bit_not | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776 | Exact | 44.0 ns | 65.7 ns | 0.6690× | 31 | 136 | composition |
| bit_or | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 32.0 ns | 42.3 ns | 0.7562× | 31 | 136 | direct |
| bit_xor | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 33.1 ns | 43.4 ns | 0.7628× | 31 | 136 | direct |
| div | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 3402823669<br/>20938463463374607431768211454 | Exact | 164.5 ns | 189.0 ns | 0.8706× | 31 | 136 | direct |
| divexact | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 3402823669<br/>20938463463374607431768211454 | Exact | 188.7 ns | 218.9 ns | 0.8622× | 31 | 136 | direct |
| divmod | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 229.7 ns | 276.0 ns | 0.8323× | 31 | 136 | direct |
| divmod_round | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662, 0 | Exact | 243.8 ns | 269.4 ns | 0.9050× | 31 | 136 | direct |
| factorial | 5000 | Exact | 119.9 µs | 134.3 µs | 0.8926× | 31 | 136 | direct |
| fibonacci | 10000 | Exact | 4.3 µs | 5.8 µs | 0.7484× | 31 | 136 | direct |
| gcd | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 2.3 µs | 3.1 µs | 0.7305× | 31 | 136 | direct |
| gcdext | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 3.3 µs | 3.6 µs | 0.9128× | 31 | 136 | direct |
| is_prime | 68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151 | Exact | 62.4 µs | 534.0 µs | 0.1168× | 31 | 136 | direct |
| lcm | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 2.5 µs | 3.2 µs | 0.7744× | 31 | 136 | direct |
| mod | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 231.0 ns | 236.3 ns | 0.9773× | 31 | 136 | direct |
| mul | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 148.8 ns | 187.4 ns | 0.7937× | 31 | 136 | direct |
| neg | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776 | Exact | 16.7 ns | 51.5 ns | 0.3241× | 31 | 136 | direct |
| next_prime | 12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662 | Exact | 3.668 ms | 4.076 ms | 0.8999× | 31 | 136 | direct |
| pow | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 5 | Exact | 1.9 µs | 2.6 µs | 0.7137× | 31 | 136 | direct |
| pow_int | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 5 | Exact | 1.9 µs | 2.6 µs | 0.7096× | 31 | 136 | direct |
| powmod | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662, 6864797660130<br/>60971498190079908139321726943530014330540939446345918554318339765605212255964066<br/>1454554977296311391480858037121987999716643812574028291115057151 | Exact | 63.8 µs | 114.8 µs | 0.5563× | 31 | 136 | direct |
| shl | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 257 | Exact | 27.3 ns | 54.1 ns | 0.5036× | 31 | 136 | direct |
| shr | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 257 | Exact | 33.0 ns | 40.2 ns | 0.8201× | 31 | 136 | direct |
| sqr | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776 | Exact | 190.4 ns | 245.1 ns | 0.7769× | 63 | 137 | direct |
| sub | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662 | Exact | 26.8 ns | 56.9 ns | 0.4706× | 31 | 136 | direct |
| submul | 97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, 1249884604<br/>83670459263707166026099828397216414292229591253764625826748694034439969726486286<br/>99047686839582654905384579341977328653591547736951147466435189662, 5 | Exact | 63.3 ns | 74.0 ns | 0.8556× | 31 | 136 | composition |

#### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Samples | Local run | Reference method |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | ⁻⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵<br/>⁹⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶<br/>¹⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹<br/>¹⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀<br/>₁₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄<br/>₀₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁ | Exact | 22.1 ns | 105.5 ns | 0.2090× | 31 | 136 | direct |
| add | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁, ¹²⁴⁹⁸⁸⁴⁶⁰⁴⁸³<br/>⁶⁷⁰⁴⁵⁹²⁶³⁷⁰⁷¹⁶⁶⁰²⁶⁰⁹⁹⁸²⁸³⁹⁷²¹⁶⁴¹⁴²⁹²²²⁹⁵⁹¹²⁵³⁷⁶⁴⁶²⁵⁸²⁶⁷⁴⁸⁶⁹⁴⁰³⁴⁴³⁹⁹⁶⁹⁷²⁶⁴⁸⁶²⁸⁶⁹⁹<br/>⁰⁴⁷⁶⁸⁶⁸³⁹⁵⁸²⁶⁵⁴⁹⁰⁵³⁸⁴⁵⁷⁹³⁴¹⁹⁷⁷³²⁸⁶⁵³⁵⁹¹⁵⁴⁷⁷³⁶⁹⁵¹¹⁴⁷⁴⁶⁶⁴³⁵¹⁸⁹⁶⁶²⁄₉₇₁₂₈₅₃₄₀₉₁₅₂₀₃₁<br/>₁₄₁₂₀₇₈₁₁₅₈₅₇₂₇₇₈₀₄₆₉₄₈₄₇₀₅₁₂₁₂₀₆₂₃₂₅₇₉₆₀₇₄₃₄₂₃₆₉₆₉₀₀₉₅₃₃₆₁₈₈₂₅₉₇₂₀₁₉₁₈₉₇₁₄₉₉₁₅₇<br/>₀₅₆₆₄₀₆₀₅₄₃₂₂₆₉₆₉₁₄₂₇₈₀₇₂₅₈₂₂₃₃₇₄₉₆₇₂₇₈₈₄₆₅₉₆₁₉₄₈₃₄₅₂₄₀₀₅₁₁₆₃₃₆₁₇₅₁₄₈₈₂₂₉₃₆₂₃₂₇₂<br/>₂₇₆₇₆₄₈₅₇₄₇₄₈₃₀₄₀₁₆₂₆₄₁₅₈₄₁₀₃₅₉₇₁₄₅₈₆₅₇₄₄₂₁₃₃₃₇₀₇₇₇₆₀₇₈₀₃₄₆₄₀₇₁₁₀₁₁₅₈₃₈₅₁₂₄₁₈₆₂₂<br/>₉₉₉₅₀₇₃₀₄₅₄₂₇₄₄₈₉₁₈₂₂₇₉₅₉₈₉₃₀₈₂₂₈₂₉₁₉₈₆₃₉₈₂₃₀₇₆₅₇₇₇₆ | Exact | 2.8 µs | 4.8 µs | 0.5848× | 63 | 137 | direct |
| addmul | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁, ¹²⁴⁹⁸⁸⁴⁶⁰⁴⁸³<br/>⁶⁷⁰⁴⁵⁹²⁶³⁷⁰⁷¹⁶⁶⁰²⁶⁰⁹⁹⁸²⁸³⁹⁷²¹⁶⁴¹⁴²⁹²²²⁹⁵⁹¹²⁵³⁷⁶⁴⁶²⁵⁸²⁶⁷⁴⁸⁶⁹⁴⁰³⁴⁴³⁹⁹⁶⁹⁷²⁶⁴⁸⁶²⁸⁶⁹⁹<br/>⁰⁴⁷⁶⁸⁶⁸³⁹⁵⁸²⁶⁵⁴⁹⁰⁵³⁸⁴⁵⁷⁹³⁴¹⁹⁷⁷³²⁸⁶⁵³⁵⁹¹⁵⁴⁷⁷³⁶⁹⁵¹¹⁴⁷⁴⁶⁶⁴³⁵¹⁸⁹⁶⁶²⁄₉₇₁₂₈₅₃₄₀₉₁₅₂₀₃₁<br/>₁₄₁₂₀₇₈₁₁₅₈₅₇₂₇₇₈₀₄₆₉₄₈₄₇₀₅₁₂₁₂₀₆₂₃₂₅₇₉₆₀₇₄₃₄₂₃₆₉₆₉₀₀₉₅₃₃₆₁₈₈₂₅₉₇₂₀₁₉₁₈₉₇₁₄₉₉₁₅₇<br/>₀₅₆₆₄₀₆₀₅₄₃₂₂₆₉₆₉₁₄₂₇₈₀₇₂₅₈₂₂₃₃₇₄₉₆₇₂₇₈₈₄₆₅₉₆₁₉₄₈₃₄₅₂₄₀₀₅₁₁₆₃₃₆₁₇₅₁₄₈₈₂₂₉₃₆₂₃₂₇₂<br/>₂₇₆₇₆₄₈₅₇₄₇₄₈₃₀₄₀₁₆₂₆₄₁₅₈₄₁₀₃₅₉₇₁₄₅₈₆₅₇₄₄₂₁₃₃₃₇₀₇₇₇₆₀₇₈₀₃₄₆₄₀₇₁₁₀₁₁₅₈₃₈₅₁₂₄₁₈₆₂₂<br/>₉₉₉₅₀₇₃₀₄₅₄₂₇₄₄₈₉₁₈₂₂₇₉₅₉₈₉₃₀₈₂₂₈₂₉₁₉₈₆₃₉₈₂₃₀₇₆₅₇₇₇₆, 5 | Exact | 3.4 µs | 4.9 µs | 0.7063× | 31 | 136 | composition |
| div | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁, ¹²⁴⁹⁸⁸⁴⁶⁰⁴⁸³<br/>⁶⁷⁰⁴⁵⁹²⁶³⁷⁰⁷¹⁶⁶⁰²⁶⁰⁹⁹⁸²⁸³⁹⁷²¹⁶⁴¹⁴²⁹²²²⁹⁵⁹¹²⁵³⁷⁶⁴⁶²⁵⁸²⁶⁷⁴⁸⁶⁹⁴⁰³⁴⁴³⁹⁹⁶⁹⁷²⁶⁴⁸⁶²⁸⁶⁹⁹<br/>⁰⁴⁷⁶⁸⁶⁸³⁹⁵⁸²⁶⁵⁴⁹⁰⁵³⁸⁴⁵⁷⁹³⁴¹⁹⁷⁷³²⁸⁶⁵³⁵⁹¹⁵⁴⁷⁷³⁶⁹⁵¹¹⁴⁷⁴⁶⁶⁴³⁵¹⁸⁹⁶⁶²⁄₉₇₁₂₈₅₃₄₀₉₁₅₂₀₃₁<br/>₁₄₁₂₀₇₈₁₁₅₈₅₇₂₇₇₈₀₄₆₉₄₈₄₇₀₅₁₂₁₂₀₆₂₃₂₅₇₉₆₀₇₄₃₄₂₃₆₉₆₉₀₀₉₅₃₃₆₁₈₈₂₅₉₇₂₀₁₉₁₈₉₇₁₄₉₉₁₅₇<br/>₀₅₆₆₄₀₆₀₅₄₃₂₂₆₉₆₉₁₄₂₇₈₀₇₂₅₈₂₂₃₃₇₄₉₆₇₂₇₈₈₄₆₅₉₆₁₉₄₈₃₄₅₂₄₀₀₅₁₁₆₃₃₆₁₇₅₁₄₈₈₂₂₉₃₆₂₃₂₇₂<br/>₂₇₆₇₆₄₈₅₇₄₇₄₈₃₀₄₀₁₆₂₆₄₁₅₈₄₁₀₃₅₉₇₁₄₅₈₆₅₇₄₄₂₁₃₃₃₇₀₇₇₇₆₀₇₈₀₃₄₆₄₀₇₁₁₀₁₁₅₈₃₈₅₁₂₄₁₈₆₂₂<br/>₉₉₉₅₀₇₃₀₄₅₄₂₇₄₄₈₉₁₈₂₂₇₉₅₉₈₉₃₀₈₂₂₈₂₉₁₉₈₆₃₉₈₂₃₀₇₆₅₇₇₇₆ | Exact | 4.9 µs | 7.0 µs | 0.7043× | 31 | 136 | direct |
| inv | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁ | Exact | 33.2 ns | 108.5 ns | 0.3056× | 63 | 137 | direct |
| mul | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁, ¹²⁴⁹⁸⁸⁴⁶⁰⁴⁸³<br/>⁶⁷⁰⁴⁵⁹²⁶³⁷⁰⁷¹⁶⁶⁰²⁶⁰⁹⁹⁸²⁸³⁹⁷²¹⁶⁴¹⁴²⁹²²²⁹⁵⁹¹²⁵³⁷⁶⁴⁶²⁵⁸²⁶⁷⁴⁸⁶⁹⁴⁰³⁴⁴³⁹⁹⁶⁹⁷²⁶⁴⁸⁶²⁸⁶⁹⁹<br/>⁰⁴⁷⁶⁸⁶⁸³⁹⁵⁸²⁶⁵⁴⁹⁰⁵³⁸⁴⁵⁷⁹³⁴¹⁹⁷⁷³²⁸⁶⁵³⁵⁹¹⁵⁴⁷⁷³⁶⁹⁵¹¹⁴⁷⁴⁶⁶⁴³⁵¹⁸⁹⁶⁶²⁄₉₇₁₂₈₅₃₄₀₉₁₅₂₀₃₁<br/>₁₄₁₂₀₇₈₁₁₅₈₅₇₂₇₇₈₀₄₆₉₄₈₄₇₀₅₁₂₁₂₀₆₂₃₂₅₇₉₆₀₇₄₃₄₂₃₆₉₆₉₀₀₉₅₃₃₆₁₈₈₂₅₉₇₂₀₁₉₁₈₉₇₁₄₉₉₁₅₇<br/>₀₅₆₆₄₀₆₀₅₄₃₂₂₆₉₆₉₁₄₂₇₈₀₇₂₅₈₂₂₃₃₇₄₉₆₇₂₇₈₈₄₆₅₉₆₁₉₄₈₃₄₅₂₄₀₀₅₁₁₆₃₃₆₁₇₅₁₄₈₈₂₂₉₃₆₂₃₂₇₂<br/>₂₇₆₇₆₄₈₅₇₄₇₄₈₃₀₄₀₁₆₂₆₄₁₅₈₄₁₀₃₅₉₇₁₄₅₈₆₅₇₄₄₂₁₃₃₃₇₀₇₇₇₆₀₇₈₀₃₄₆₄₀₇₁₁₀₁₁₅₈₃₈₅₁₂₄₁₈₆₂₂<br/>₉₉₉₅₀₇₃₀₄₅₄₂₇₄₄₈₉₁₈₂₂₇₉₅₉₈₉₃₀₈₂₂₈₂₉₁₉₈₆₃₉₈₂₃₀₇₆₅₇₇₇₆ | Exact | 2.4 µs | 2.8 µs | 0.8577× | 31 | 136 | direct |
| neg | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁ | Exact | 24.7 ns | 102.4 ns | 0.2409× | 31 | 136 | direct |
| pow | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁, 5 | Exact | 2.8 µs | 3.5 µs | 0.7912× | 31 | 136 | direct |
| pow_int | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁, 5 | Exact | 2.8 µs | 3.6 µs | 0.7736× | 31 | 136 | direct |
| sqr | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁ | Exact | 292.7 ns | 441.7 ns | 0.6626× | 63 | 137 | direct |
| sub | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁, ¹²⁴⁹⁸⁸⁴⁶⁰⁴⁸³<br/>⁶⁷⁰⁴⁵⁹²⁶³⁷⁰⁷¹⁶⁶⁰²⁶⁰⁹⁹⁸²⁸³⁹⁷²¹⁶⁴¹⁴²⁹²²²⁹⁵⁹¹²⁵³⁷⁶⁴⁶²⁵⁸²⁶⁷⁴⁸⁶⁹⁴⁰³⁴⁴³⁹⁹⁶⁹⁷²⁶⁴⁸⁶²⁸⁶⁹⁹<br/>⁰⁴⁷⁶⁸⁶⁸³⁹⁵⁸²⁶⁵⁴⁹⁰⁵³⁸⁴⁵⁷⁹³⁴¹⁹⁷⁷³²⁸⁶⁵³⁵⁹¹⁵⁴⁷⁷³⁶⁹⁵¹¹⁴⁷⁴⁶⁶⁴³⁵¹⁸⁹⁶⁶²⁄₉₇₁₂₈₅₃₄₀₉₁₅₂₀₃₁<br/>₁₄₁₂₀₇₈₁₁₅₈₅₇₂₇₇₈₀₄₆₉₄₈₄₇₀₅₁₂₁₂₀₆₂₃₂₅₇₉₆₀₇₄₃₄₂₃₆₉₆₉₀₀₉₅₃₃₆₁₈₈₂₅₉₇₂₀₁₉₁₈₉₇₁₄₉₉₁₅₇<br/>₀₅₆₆₄₀₆₀₅₄₃₂₂₆₉₆₉₁₄₂₇₈₀₇₂₅₈₂₂₃₃₇₄₉₆₇₂₇₈₈₄₆₅₉₆₁₉₄₈₃₄₅₂₄₀₀₅₁₁₆₃₃₆₁₇₅₁₄₈₈₂₂₉₃₆₂₃₂₇₂<br/>₂₇₆₇₆₄₈₅₇₄₇₄₈₃₀₄₀₁₆₂₆₄₁₅₈₄₁₀₃₅₉₇₁₄₅₈₆₅₇₄₄₂₁₃₃₃₇₀₇₇₇₆₀₇₈₀₃₄₆₄₀₇₁₁₀₁₁₅₈₃₈₅₁₂₄₁₈₆₂₂<br/>₉₉₉₅₀₇₃₀₄₅₄₂₇₄₄₈₉₁₈₂₂₇₉₅₉₈₉₃₀₈₂₂₈₂₉₁₉₈₆₃₉₈₂₃₀₇₆₅₇₇₇₆ | Exact | 3.2 µs | 4.5 µs | 0.7100× | 31 | 136 | direct |
| submul | ⁹⁷¹²⁸⁵³⁴⁰⁹¹⁵²⁰³¹¹⁴¹²⁰⁷⁸¹¹⁵⁸⁵⁷²⁷⁷⁸⁰⁴⁶⁹⁴⁸⁴⁷⁰⁵¹²¹²⁰⁶²³²⁵⁷⁹⁶⁰⁷⁴³⁴²³⁶⁹⁶⁹⁰⁰⁹⁵³³⁶¹⁸⁸²⁵⁹<br/>⁷²⁰¹⁹¹⁸⁹⁷¹⁴⁹⁹¹⁵⁷⁰⁵⁶⁶⁴⁰⁶⁰⁵⁴³²²⁶⁹⁶⁹¹⁴²⁷⁸⁰⁷²⁵⁸²²³³⁷⁴⁹⁶⁷²⁷⁸⁸⁴⁶⁵⁹⁶¹⁹⁴⁸³⁴⁵²⁴⁰⁰⁵¹¹⁶³³⁶¹<br/>⁷⁵¹⁴⁸⁸²²⁹³⁶²³²⁷²²⁷⁶⁷⁶⁴⁸⁵⁷⁴⁷⁴⁸³⁰⁴⁰¹⁶²⁶⁴¹⁵⁸⁴¹⁰³⁵⁹⁷¹⁴⁵⁸⁶⁵⁷⁴⁴²¹³³³⁷⁰⁷⁷⁷⁶⁰⁷⁸⁰³⁴⁶⁴⁰⁷¹¹<br/>⁰¹¹⁵⁸³⁸⁵¹²⁴¹⁸⁶²²⁹⁹⁹⁵⁰⁷³⁰⁴⁵⁴²⁷⁴⁴⁸⁹¹⁸²²⁷⁹⁵⁹⁸⁹³⁰⁸²²⁸²⁹¹⁹⁸⁶³⁹⁸²³⁰⁷⁶⁵⁷⁷⁷⁶⁄₆₈₆₄₇₉₇₆₆₀₁<br/>₃₀₆₀₉₇₁₄₉₈₁₉₀₀₇₉₉₀₈₁₃₉₃₂₁₇₂₆₉₄₃₅₃₀₀₁₄₃₃₀₅₄₀₉₃₉₄₄₆₃₄₅₉₁₈₅₅₄₃₁₈₃₃₉₇₆₅₆₀₅₂₁₂₂₅₅₉₆₄₀<br/>₆₆₁₄₅₄₅₅₄₉₇₇₂₉₆₃₁₁₃₉₁₄₈₀₈₅₈₀₃₇₁₂₁₉₈₇₉₉₉₇₁₆₆₄₃₈₁₂₅₇₄₀₂₈₂₉₁₁₁₅₀₅₇₁₅₁, ¹²⁴⁹⁸⁸⁴⁶⁰⁴⁸³<br/>⁶⁷⁰⁴⁵⁹²⁶³⁷⁰⁷¹⁶⁶⁰²⁶⁰⁹⁹⁸²⁸³⁹⁷²¹⁶⁴¹⁴²⁹²²²⁹⁵⁹¹²⁵³⁷⁶⁴⁶²⁵⁸²⁶⁷⁴⁸⁶⁹⁴⁰³⁴⁴³⁹⁹⁶⁹⁷²⁶⁴⁸⁶²⁸⁶⁹⁹<br/>⁰⁴⁷⁶⁸⁶⁸³⁹⁵⁸²⁶⁵⁴⁹⁰⁵³⁸⁴⁵⁷⁹³⁴¹⁹⁷⁷³²⁸⁶⁵³⁵⁹¹⁵⁴⁷⁷³⁶⁹⁵¹¹⁴⁷⁴⁶⁶⁴³⁵¹⁸⁹⁶⁶²⁄₉₇₁₂₈₅₃₄₀₉₁₅₂₀₃₁<br/>₁₄₁₂₀₇₈₁₁₅₈₅₇₂₇₇₈₀₄₆₉₄₈₄₇₀₅₁₂₁₂₀₆₂₃₂₅₇₉₆₀₇₄₃₄₂₃₆₉₆₉₀₀₉₅₃₃₆₁₈₈₂₅₉₇₂₀₁₉₁₈₉₇₁₄₉₉₁₅₇<br/>₀₅₆₆₄₀₆₀₅₄₃₂₂₆₉₆₉₁₄₂₇₈₀₇₂₅₈₂₂₃₃₇₄₉₆₇₂₇₈₈₄₆₅₉₆₁₉₄₈₃₄₅₂₄₀₀₅₁₁₆₃₃₆₁₇₅₁₄₈₈₂₂₉₃₆₂₃₂₇₂<br/>₂₇₆₇₆₄₈₅₇₄₇₄₈₃₀₄₀₁₆₂₆₄₁₅₈₄₁₀₃₅₉₇₁₄₅₈₆₅₇₄₄₂₁₃₃₃₇₀₇₇₇₆₀₇₈₀₃₄₆₄₀₇₁₁₀₁₁₅₈₃₈₅₁₂₄₁₈₆₂₂<br/>₉₉₉₅₀₇₃₀₄₅₄₂₇₄₄₈₉₁₈₂₂₇₉₅₉₈₉₃₀₈₂₂₈₂₉₁₉₈₆₃₉₈₂₃₀₇₆₅₇₇₇₆, 5 | Exact | 3.4 µs | 4.8 µs | 0.7026× | 31 | 136 | composition |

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

These generated tables predate the later optimisation work. See the
[latest native comparisons](#further-native-arithmetic-comparisons-26-december-2026)
for the subsequent broad sweep and its confirmations.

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
Benchmark run **389**, 2026-12-26T00:21:44.391Z (UTC).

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
| E1 | 2.345678 | 2.6 µs |
| Ei | 2.345678 | 8.8 µs † |
| Li | 2.345 | 2.9 µs |
| abs | 0.7 | 15.1 ns |
| acos | 0.7 | 6.3 µs † |
| acosec | 2.345 | 2.8 µs † |
| acosech | 0.7 | 5.8 µs † |
| acosh | 2.345 | 2.2 µs † |
| acot | 0.7 | 1.8 µs † |
| acoth | 2.345 | 1.7 µs † |
| add | 0.7, 0.7 | 63.3 ns |
| add_long | 17, 3 | 410.6 ns |
| addmul | 0.7, 0.7, 0.7 | 243.7 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 34.6 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 531.5 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 887.9 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 428.7 µs † |
| arccovercos | 0.5 | 3.7 µs † |
| arccoversin | 0.5 | 3.4 µs † |
| archacovercos | 0.5 | 1.5 µs † |
| archacoversin | 0.5 | 1.7 µs † |
| archavercos | 0.5 | 2.5 µs † |
| archaversin | 0.5 | 2.7 µs † |
| arcvercos | 0.5 | 6.1 µs † |
| arcversin | 0.5 | 6.1 µs † |
| arg | 0.7 | 1.2 µs † |
| asec | 2.345 | 4.0 µs † |
| asech | 0.7 | 2.2 µs † |
| asin | 0.7 | 2.5 µs † |
| asinh | 0.7 | 2.3 µs † |
| atan | 0.7 | 2.6 µs † |
| atan2 | 0.5, -0.75 | 17.5 µs † |
| atanh | 0.7 | 6.7 µs † |
| bessel_I | 2, 0.7 | 2.7 µs |
| bessel_J | 2, 0.7 | 3.0 µs † |
| bessel_K | 2, 0.7 | 20.8 µs † |
| bessel_Y | 2, 0.7 | 15.4 µs |
| beta | 2.3, 4.5 | 44.8 µs † |
| beta_pdf | 0.5, 2.5, 3.5 | 14.1 µs † |
| binomial | 5, 2 | 12.0 µs † |
| ceil | 0.7 | 58.1 ns |
| chebyshev_Tn | 2, 0.7 | 1.1 µs |
| chebyshev_Un | 2, 0.7 | 1.2 µs |
| circ | 0.7 | 29.0 ns |
| clausen | 3, 0.7 | 10.7 µs |
| clausen2 | 0.7 | 6.5 µs † |
| clausen2inv | 0.5 | 63.5 µs |
| conj | 0.7 | 8.5 ns |
| cos | 0.7 | 621.1 ns |
| cosec | 0.7 | 1.3 µs † |
| cosech | 0.7 | 865.4 ns |
| cosh | 0.7 | 781.9 ns |
| cot | 0.7 | 1.4 µs † |
| coth | 0.7 | 2.6 µs † |
| covercos | 0.7 | 2.7 µs † |
| coversin | 0.7 | 2.4 µs † |
| cubrt | 0.7 | 379.5 ns |
| digamma | 2.345 | 3.3 µs |
| digammainv | 1 | 144.6 µs |
| dilog | 0.7 | 6.3 µs † |
| diloginv | 0.5 | 23.7 µs |
| div | 0.7, 0.7 | 71.6 ns |
| erf | 0.7 | 6.7 µs † |
| erfc | 0.7 | 6.8 µs † |
| erfcinv | 0.5 | 347.5 ns |
| erfinv | 0.5 | 345.3 ns |
| exp | 1.23456789 | 1.2 µs † |
| exp10 | 0.7 | 1.3 µs |
| exp2 | 0.7 | 1.2 µs |
| expm1 | 0.7 | 1.4 µs † |
| factorialinv | 2 | 29.2 µs |
| floor | 0.7 | 54.3 ns |
| gamma | 2.345 | 4.9 µs † |
| gammainc_P | 2.3, 1.4 | 9.8 µs † |
| gammainc_Q | 2.3, 1.4 | 9.4 µs † |
| gammainc_lower | 2.3, 1.4 | 6.3 µs † |
| gammainc_upper | 2.3, 1.4 | 9.9 µs |
| gammainv | 9.5 | 35.1 µs |
| gammainv_m1 | 2 | 48.7 µs † |
| hacovercos | 0.7 | 2.4 µs † |
| hacoversin | 0.7 | 2.2 µs † |
| harmonic_poly | 2, 0.7 | 3.6 µs † |
| havercos | 0.7 | 2.1 µs † |
| haversin | 0.7 | 1.8 µs † |
| hermite_Hn | 2, 0.7 | 1.1 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 7.3 µs † |
| hypot | 0.7, 1.2 | 253.7 ns |
| imag_part | 0.7 | 6.7 ns |
| inv | 0.7 | 335.0 ns |
| invE1 | 0.25 | 36.3 µs |
| invEi | 1 | 34.9 µs |
| invLi | 1 | 44.7 µs |
| invsinc | 0.5 | 14.6 µs |
| invzetah_a | 1, 2 | 234.9 µs |
| invzetah_s | 1, 1.5 | 2.673 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 10.0 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.9 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 100.3 µs |
| lambert_S (unit-circle base) | 0.001 | 4.728 ms |
| lambert_W0 | 0.7 | 6.5 µs |
| lambert_Wm1 | -0.2 | 6.6 µs |
| lambert_Wn | 1, 0.7 | 17.1 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 215.5 µs † |
| ldexp | 1.23456789, 3 | 186.6 ns |
| legendre_chi | 2, 0.7 | 110.4 µs † |
| lerch_phi | 0.3, 2, 1.4 | 120.7 µs † |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 32.7 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 32.2 µs |
| lg | 2.345678 | 1.8 µs † |
| lgamma | 2.345 | 2.5 µs † |
| lgammainv | 1 | 34.5 µs |
| lgammainv_m1 | 1 | 53.3 µs † |
| ln | 2.345678 | 1.9 µs † |
| log | 2.345678 | 1.4 µs † |
| log10 | 2.345678 | 2.2 µs † |
| log1p | 0.7 | 2.1 µs |
| log2 | 2.345678 | 2.1 µs |
| logbeta | 2.3, 4.5 | 35.2 µs † |
| logbeta_pdf | 0.5, 2.5, 3.5 | 19.0 µs † |
| lommel_S | 0.5, 0.7, 1.2 | 54.5 µs † |
| mul | 0.7, 0.7 | 305.3 ns |
| mul_long | 17, 3 | 405.9 ns |
| mul_pow10 | 1.23456789, 3 | 107.3 ns |
| neg | 0.7 | 37.7 ns |
| normal_cdf | 0.7 | 79.8 ns |
| normal_logpdf | 0.7 | 23.0 ns |
| normal_logpdfinv | -2 | 115.7 ns |
| normal_pdf | 0.7 | 37.0 ns |
| normal_pdfinv | 0.125 | 2.1 µs |
| polygamma | 3, 2.345 | 3.1 µs |
| polylog | 2, 0.7 | 5.6 µs |
| polylog1 | 0.7 | 1.6 µs † |
| polylog1inv | 0.5 | 1.4 µs |
| pow | 1.23456789, 3.5 | 4.2 µs † |
| pow10 | 3 | 144.6 ns |
| pow_int | 1.23456789, 3 | 1.8 µs † |
| pow_integer | 1.23456789, 3 | 2.7 µs |
| productlog | 0.7 | 7.1 µs |
| qdigamma | 0.5, 2.3 | 9.7 µs |
| real_part | 0.7 | 9.9 ns |
| rect | 0.7 | 32.6 ns |
| root | 1.2345, 3 | 496.8 ns |
| round | 0.7 | 51.6 ns |
| roundn | 1.23456789, 3 | 297.6 ns |
| rounds | 1.23456789, 3 | 590.7 ns |
| sec | 0.7 | 729.1 ns † |
| sech | 0.7 | 856.9 ns † |
| sgn | 0.7 | 27.6 ns |
| sin | 0.567 | 885.7 ns † |
| sinc | 0.7 | 4.3 µs |
| sincos | 0.7 | 832.5 ns |
| sinh | 0.7 | 1.1 µs † |
| sinhcosh | 0.7 | 2.3 µs † |
| sqr | 0.7 | 537.5 ns |
| sqrt | 1.23456789 | 36.7 ns |
| step | 0.7 | 19.6 ns |
| struve_H | 2, 0.7 | 3.7 µs |
| struve_L | 2, 0.7 | 3.4 µs |
| sub | 0.7, 0.7 | 54.9 ns |
| submul | 0.7, 0.7, 0.7 | 137.3 ns |
| tan | 0.7 | 1.3 µs |
| tanh | 0.7 | 1.3 µs † |
| tetragamma | 2.345 | 1.4 µs |
| tetragammainv | -1 | 103.1 µs |
| tri | 0.7 | 164.6 ns |
| trigamma | 2.345 | 1.3 µs |
| trigammainv | 1 | 111.1 µs |
| vercos | 0.7 | 1.4 µs † |
| versin | 0.7 | 1.3 µs † |
| zatahp | 2.3, 1.4 | 28.3 µs |
| zatahp (integer order) | -4, 0.75 | 28.3 µs |
| zeta | 2.345 | 56.9 µs |
| zeta_pair | 2.345 | 108.4 µs † |
| zetah | 2.3, 1.4 | 20.2 µs |
| zetainv | 2 | 1.350 ms |
| zetainvn | 0, 1 | 2.735 ms |
| zetap | 2.345 | 96.7 µs |
| zetapinv | -1 | 4.660 ms |

### number / multi-precision floating point

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 20.1 µs | 40.5 µs | 88.7 µs | 136.2 µs | 473.1 µs | 2.818 ms |
| Ei | 2.345678 | 16.2 µs | 44.1 µs | 94.0 µs | 131.9 µs | 470.2 µs | 2.054 ms |
| Li | 2.345 | 26.0 µs | 60.3 µs | 109.3 µs | 115.7 µs | 546.6 µs | 1.874 ms |
| abs | 0.7 | 62.5 ns | 110.4 ns | 66.1 ns | 60.8 ns | 81.0 ns | 171.7 ns |
| acos | 0.7 | 7.7 µs | 17.1 µs | 28.1 µs | 21.9 µs | 77.6 µs | 327.3 µs |
| acosec | 2.345 | 5.6 µs | 14.5 µs | 33.0 µs | 23.0 µs | 83.5 µs | 352.2 µs |
| acosech | 0.7 | 5.9 µs | 13.8 µs | 23.6 µs † | 21.7 µs | 50.5 µs | 130.0 µs |
| acosh | 2.345 | 4.7 µs | 9.4 µs | 18.1 µs | 17.0 µs | 66.4 µs | 126.4 µs |
| acot | 0.7 | 4.6 µs | 10.5 µs | 23.2 µs | 18.5 µs | 65.6 µs | 196.8 µs |
| acoth | 2.345 | 4.5 µs | 9.0 µs | 19.4 µs | 16.0 µs | 59.4 µs | 118.7 µs |
| add | 0.7, 0.7 | 137.8 ns | 141.2 ns | 149.0 ns | 119.9 ns | 149.4 ns | 283.6 ns |
| add_long | 17, 3 | 311.3 ns | 316.4 ns | 381.3 ns | 311.8 ns | 374.1 ns | 290.5 ns |
| addmul | 0.7, 0.7, 0.7 | 207.7 ns | 287.4 ns | 422.2 ns | 631.5 ns | 1.2 µs | 2.6 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 100.2 µs | 255.1 µs | 535.8 µs | 767.9 µs | 3.551 ms | 15.274 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.518 ms | 2.654 ms | 6.379 ms | 7.172 ms | 24.117 ms | 73.774 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 2.294 ms | 5.021 ms | 7.175 ms | 10.882 ms | 29.635 ms | 135.360 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 1.086 ms | 2.209 ms | 3.976 ms | 5.164 ms | 16.204 ms | 62.691 ms |
| arccovercos | 0.5 | 5.7 µs | 11.5 µs | 26.1 µs | 22.2 µs | 71.8 µs | 221.2 µs |
| arccoversin | 0.5 | 6.3 µs | 11.9 µs | 23.7 µs | 28.0 µs | 75.5 µs | 260.9 µs |
| archacovercos | 0.5 | 1.1 µs | 1.5 µs | 1.3 µs | 1.6 µs | 1.3 µs | 1.2 µs |
| archacoversin | 0.5 | 1.5 µs | 1.5 µs | 1.4 µs | 1.7 µs | 1.2 µs | 1.2 µs |
| archavercos | 0.5 | 2.2 µs | 2.4 µs | 2.0 µs | 2.3 µs | 2.1 µs | 2.2 µs |
| archaversin | 0.5 | 2.4 µs | 2.3 µs | 2.6 µs | 2.1 µs | 2.0 µs | 2.3 µs |
| arcvercos | 0.5 | 12.2 µs † | 15.6 µs | 24.3 µs | 23.7 µs | 82.4 µs | 226.8 µs |
| arcversin | 0.5 | 7.6 µs | 16.0 µs | 22.1 µs | 26.5 µs | 72.4 µs | 241.5 µs |
| arg | 0.7 | 781.3 ns | 1.0 µs | 859.8 ns | 763.4 ns | 1.0 µs | 1.0 µs |
| asec | 2.345 | 6.9 µs | 14.9 µs | 24.6 µs | 22.7 µs | 74.1 µs | 297.7 µs |
| asech | 0.7 | 4.5 µs | 12.7 µs | 20.3 µs | 14.5 µs | 52.1 µs | 137.6 µs |
| asin | 0.7 | 6.3 µs | 10.5 µs | 25.6 µs | 23.3 µs | 70.6 µs | 235.1 µs |
| asinh | 0.7 | 4.9 µs | 10.2 µs | 17.1 µs | 20.7 µs | 53.6 µs | 114.4 µs |
| atan | 0.7 | 4.1 µs | 10.2 µs | 17.0 µs | 15.4 µs | 69.2 µs | 207.4 µs |
| atan2 | 0.5, -0.75 | 5.6 µs | 15.5 µs | 23.1 µs | 25.3 µs | 64.8 µs | 212.6 µs |
| atanh | 0.7 | 5.5 µs | 9.7 µs | 19.3 µs | 12.9 µs | 47.0 µs | 152.7 µs |
| bessel_I | 2, 0.7 | 15.5 µs | 28.6 µs | 48.0 µs | 78.2 µs | 566.5 µs † | 1.405 ms |
| bessel_J | 2, 0.7 | 14.9 µs † | 27.6 µs † | 48.7 µs † | 67.2 µs † | 428.2 µs † | 1.395 ms † |
| bessel_K | 2, 0.7 | 43.5 µs | 77.9 µs | 158.1 µs | 197.0 µs | 890.6 µs | 4.588 ms |
| bessel_Y | 2, 0.7 | 37.3 µs | 107.2 µs | 179.6 µs | 205.0 µs | 861.7 µs | 3.256 ms |
| beta | 2.3, 4.5 | 118.1 µs | 235.6 µs | 432.0 µs | 581.7 µs | 2.710 ms | 10.998 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 122.8 µs | 251.7 µs | 386.8 µs | 1.493 ms † | 2.666 ms | 10.037 ms |
| binomial | 5, 2 | 3.6 µs | 3.5 µs | 3.2 µs | 3.8 µs | 2.6 µs | 2.9 µs |
| ceil | 0.7 | 52.3 ns | 47.3 ns | 51.2 ns | 40.6 ns | 41.9 ns | 41.0 ns |
| chebyshev_Tn | 2, 0.7 | 1.9 µs † | 1.3 µs | 1.5 µs | 1.4 µs | 2.9 µs | 4.7 µs |
| chebyshev_Un | 2, 0.7 | 1.2 µs | 1.2 µs | 1.2 µs | 1.4 µs | 2.2 µs | 4.7 µs |
| circ | 0.7 | 29.2 ns | 29.7 ns | 35.4 ns | 24.3 ns | 26.3 ns | 25.4 ns |
| clausen | 3, 0.7 | 21.3 µs | 46.2 µs | 68.2 µs | 97.3 µs | 388.6 µs | 1.919 ms |
| clausen2 | 0.7 | 26.6 µs | 52.8 µs | 96.1 µs | 139.4 µs | 503.0 µs | 2.290 ms |
| clausen2inv | 0.5 | 153.6 µs | 287.5 µs | 333.8 µs | 693.8 µs | 1.987 ms | 7.406 ms |
| conj | 0.7 | 54.1 ns | 70.1 ns | 72.6 ns | 53.7 ns | 91.8 ns | 168.4 ns |
| cos | 0.7 | 3.3 µs | 5.4 µs | 10.2 µs | 13.5 µs | 62.3 µs † | 161.4 µs |
| cosec | 0.7 | 2.7 µs | 6.3 µs | 13.6 µs | 15.0 µs | 69.1 µs | 154.6 µs |
| cosech | 0.7 | 2.9 µs | 6.3 µs | 12.2 µs | 18.2 µs | 64.3 µs | 212.2 µs |
| cosh | 0.7 | 3.7 µs | 6.6 µs | 10.2 µs | 17.9 µs | 71.0 µs | 165.5 µs |
| cot | 0.7 | 4.5 µs | 7.5 µs | 12.6 µs | 15.0 µs | 64.1 µs | 159.5 µs |
| coth | 0.7 | 5.6 µs | 6.8 µs | 24.3 µs † | 16.3 µs | 63.2 µs | 171.9 µs |
| covercos | 0.7 | 3.5 µs | 6.1 µs | 10.4 µs | 11.3 µs | 67.8 µs | 203.3 µs |
| coversin | 0.7 | 2.9 µs | 5.9 µs | 9.7 µs | 13.6 µs | 65.5 µs | 184.9 µs |
| cubrt | 0.7 | 1.0 µs | 1.1 µs | 2.0 µs | 1.6 µs | 3.5 µs | 9.4 µs |
| digamma | 2.345 | 31.2 µs | 99.2 µs | 173.6 µs | 244.2 µs | 666.2 µs | 2.837 ms |
| digammainv | 1 | 419.5 µs | 910.7 µs | 1.492 ms | 2.051 ms | 5.942 ms | 23.490 ms |
| dilog | 0.7 | 33.4 µs | 66.6 µs | 151.8 µs | 166.6 µs | 630.4 µs | 2.573 ms |
| diloginv | 0.5 | 127.9 µs | 226.9 µs | 448.4 µs | 479.5 µs | 1.793 ms | 6.208 ms |
| div | 0.7, 0.7 | 83.5 ns | 81.7 ns | 77.4 ns | 68.7 ns | 103.5 ns | 74.4 ns |
| erf | 0.7 | 12.0 µs | 29.4 µs | 45.5 µs | 77.4 µs | 502.0 µs | 1.950 ms |
| erfc | 0.7 | 12.9 µs | 25.8 µs | 53.3 µs | 80.9 µs | 549.7 µs | 1.918 ms |
| erfcinv | 0.5 | 51.5 µs | 108.5 µs | 167.3 µs | 251.5 µs | 990.6 µs | 5.617 ms |
| erfinv | 0.5 | 51.2 µs | 81.6 µs | 143.0 µs | 254.4 µs | 1.193 ms | 4.942 ms |
| exp | 1.23456789 | 2.9 µs | 7.6 µs | 9.0 µs | 16.8 µs | 47.2 µs | 103.2 µs |
| exp10 | 0.7 | 3.5 µs | 16.2 µs | 22.8 µs | 37.9 µs | 82.3 µs | 244.7 µs |
| exp2 | 0.7 | 3.7 µs | 12.0 µs | 27.6 µs | 41.4 µs | 83.3 µs | 245.5 µs |
| expm1 | 0.7 | 3.6 µs | 5.6 µs | 9.5 µs | 16.0 µs | 59.8 µs | 175.3 µs |
| factorialinv | 2 | 368.6 µs | 552.7 µs | 1.292 ms | 1.835 ms | 4.769 ms | 21.315 ms |
| floor | 0.7 | 45.3 ns | 41.7 ns | 102.2 ns | 43.6 ns | 39.5 ns | 55.0 ns |
| gamma | 2.345 | 37.5 µs | 76.2 µs | 163.1 µs | 269.8 µs | 931.3 µs | 3.736 ms |
| gammainc_P | 2.3, 1.4 | 119.5 µs | 196.8 µs | 491.3 µs | 541.5 µs | 2.562 ms | 8.489 ms |
| gammainc_Q | 2.3, 1.4 | 102.5 µs | 206.9 µs | 447.8 µs | 584.4 µs | 2.544 ms | 9.022 ms |
| gammainc_lower | 2.3, 1.4 | 62.4 µs | 144.1 µs | 263.0 µs | 394.8 µs | 1.148 ms | 5.132 ms |
| gammainc_upper | 2.3, 1.4 | 97.7 µs | 219.2 µs | 375.7 µs | 474.1 µs | 2.269 ms | 9.113 ms |
| gammainv | 9.5 | 282.1 µs | 563.2 µs | 1.120 ms | 1.187 ms | 5.603 ms | 21.376 ms |
| gammainv_m1 | 2 | 389.6 µs | 514.5 µs | 1.263 ms | 1.442 ms | 5.154 ms | 21.882 ms |
| hacovercos | 0.7 | 3.3 µs | 5.6 µs | 11.3 µs | 15.4 µs | 59.7 µs | 161.8 µs |
| hacoversin | 0.7 | 3.6 µs | 5.9 µs | 10.3 µs | 12.4 µs | 59.7 µs | 158.7 µs |
| harmonic_poly | 2, 0.7 | 3.9 µs | 2.8 µs | 4.7 µs | 3.6 µs | 14.7 µs † | 9.1 µs |
| havercos | 0.7 | 3.0 µs | 4.0 µs | 8.6 µs | 14.3 µs | 59.6 µs | 226.4 µs |
| haversin | 0.7 | 3.2 µs | 5.3 µs | 9.9 µs | 11.9 µs | 62.2 µs | 161.9 µs |
| hermite_Hn | 2, 0.7 | 1.2 µs | 1.4 µs | 1.5 µs | 1.5 µs | 2.5 µs | 5.4 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 28.0 µs | 58.7 µs | 102.3 µs | 146.5 µs | 583.0 µs | 2.636 ms |
| hypot | 0.7, 1.2 | 327.5 ns | 761.9 ns | 845.0 ns | 1.3 µs | 2.9 µs | 7.4 µs |
| imag_part | 0.7 | 8.8 ns | 7.4 ns | 6.7 ns | 7.7 ns | 7.5 ns | 7.4 ns |
| inv | 0.7 | 501.0 ns | 475.5 ns | 701.0 ns | 825.9 ns | 1.7 µs | 5.1 µs |
| invE1 | 0.25 | 110.2 µs | 160.5 µs | 436.3 µs | 425.8 µs | 1.257 ms | 4.990 ms |
| invEi | 1 | 79.4 µs | 151.6 µs | 396.2 µs | 353.7 µs | 1.325 ms | 5.091 ms |
| invLi | 1 | 146.3 µs | 261.9 µs | 520.8 µs † | 729.2 µs | 2.223 ms | 9.147 ms |
| invsinc | 0.5 | 39.1 µs | 53.6 µs | 103.9 µs | 94.8 µs | 394.7 µs | 938.5 µs |
| invzetah_a | 1, 2 | 455.6 µs | 1.206 ms | 2.265 ms † | 3.065 ms | 8.485 ms | 28.596 ms |
| invzetah_s | 1, 1.5 | 11.313 ms | 20.671 ms | 40.684 ms | 58.144 ms | 254.593 ms | 1.165 s |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 46.5 µs | 57.8 µs | 71.2 µs | 87.1 µs | 277.7 µs | 860.4 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 2.1 µs | 2.0 µs | 1.8 µs | 1.8 µs | 1.9 µs | 2.1 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 159.1 µs † | 342.9 µs † | 509.2 µs † | 724.6 µs † | 1.930 ms † | 7.002 ms † |
| lambert_S (unit-circle base) | 0.001 | 14.990 ms † | 31.355 ms † | 56.796 ms † | 83.619 ms † | 247.002 ms † | 723.863 ms † |
| lambert_W0 | 0.7 | 30.7 µs | 49.1 µs | 59.3 µs | 99.2 µs | 284.1 µs | 728.5 µs |
| lambert_Wm1 | -0.2 | 34.0 µs | 53.9 µs | 67.6 µs | 110.6 µs | 324.1 µs | 768.7 µs |
| lambert_Wn | 1, 0.7 | 61.5 µs | 130.6 µs | 143.6 µs | 302.5 µs | 627.9 µs | 3.217 ms † |
| lauricella_F | 0.5, 0.3, 2.5 | 842.9 µs | 1.949 ms | 2.676 ms | 4.434 ms | 15.212 ms | 50.411 ms |
| ldexp | 1.23456789, 3 | 71.7 ns | 240.7 ns | 73.6 ns | 107.9 ns | 122.5 ns | 244.3 ns |
| legendre_chi | 2, 0.7 | 184.5 µs † | 413.6 µs † | 531.6 µs † | 752.6 µs † | 2.598 ms † | 10.934 ms † |
| lerch_phi | 0.3, 2, 1.4 | 53.1 µs | 3.6 µs | 2.5 µs | 2.5 µs | 2.2 µs | 2.8 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 33.9 µs | 24.9 µs | 25.0 µs | 22.5 µs | 25.3 µs | 25.2 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 32.5 µs | 37.1 µs | 25.9 µs | 26.1 µs | 35.0 µs | 27.8 µs |
| lg | 2.345678 | 4.3 µs | 9.3 µs | 16.8 µs | 22.1 µs | 44.5 µs | 132.3 µs |
| lgamma | 2.345 | 44.5 µs † | 97.8 µs | 157.9 µs | 195.2 µs | 929.8 µs | 4.359 ms |
| lgammainv | 1 | 299.7 µs | 760.4 µs | 1.051 ms | 1.725 ms | 4.633 ms | 24.345 ms |
| lgammainv_m1 | 1 | 357.6 µs | 643.6 µs | 1.180 ms | 1.569 ms | 4.781 ms | 21.791 ms |
| ln | 2.345678 | 4.5 µs | 9.9 µs | 20.6 µs | 18.8 µs | 47.0 µs | 149.1 µs |
| log | 2.345678 | 3.6 µs | 8.6 µs | 19.6 µs † | 21.3 µs | 47.5 µs | 136.4 µs |
| log10 | 2.345678 | 4.1 µs | 10.3 µs | 22.0 µs | 19.9 µs | 54.7 µs | 147.5 µs |
| log1p | 0.7 | 3.9 µs | 10.5 µs | 18.0 µs | 16.2 µs | 53.7 µs | 132.6 µs |
| log2 | 2.345678 | 3.9 µs | 11.2 µs | 18.0 µs | 19.1 µs | 53.1 µs | 144.7 µs |
| logbeta | 2.3, 4.5 | 494.2 µs † | 269.7 µs | 411.7 µs | 725.4 µs | 2.279 ms | 12.793 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 124.7 µs | 245.3 µs | 332.7 µs | 1.196 ms † | 2.327 ms | 10.173 ms |
| lommel_S | 0.5, 0.7, 1.2 | 27.7 µs | 70.7 µs | 102.1 µs | 378.9 µs † | 1.690 ms † | 7.441 ms † |
| mul | 0.7, 0.7 | 114.6 ns | 155.7 ns | 247.4 ns | 334.1 ns | 1.1 µs | 2.7 µs |
| mul_long | 17, 3 | 380.1 ns | 277.0 ns | 290.9 ns | 360.4 ns | 318.1 ns | 370.1 ns |
| mul_pow10 | 1.23456789, 3 | 156.0 ns | 140.9 ns | 180.5 ns | 164.3 ns | 185.0 ns | 291.5 ns |
| neg | 0.7 | 69.1 ns | 69.2 ns | 74.8 ns | 79.2 ns | 95.1 ns | 181.1 ns |
| normal_cdf | 0.7 | 5.4 µs | 13.7 µs | 31.5 µs | 71.3 µs | 526.0 µs | 2.128 ms |
| normal_logpdf | 0.7 | 189.3 ns | 253.9 ns | 297.2 ns | 321.8 ns | 741.4 ns | 2.0 µs |
| normal_logpdfinv | -2 | 406.8 ns | 700.0 ns | 1.7 µs | 1.8 µs | 2.9 µs | 4.9 µs |
| normal_pdf | 0.7 | 4.3 µs | 7.4 µs | 10.2 µs | 15.6 µs | 46.5 µs | 117.7 µs |
| normal_pdfinv | 0.125 | 1.9 µs | 2.0 µs | 2.4 µs | 2.5 µs | 3.7 µs | 6.4 µs |
| polygamma | 3, 2.345 | 53.0 µs | 756.4 µs † | 351.6 µs | 538.8 µs | 1.399 ms | 6.374 ms |
| polylog | 2, 0.7 | 42.2 µs | 90.5 µs | 165.1 µs | 185.4 µs | 579.6 µs | 2.706 ms |
| polylog1 | 0.7 | 5.0 µs | 7.4 µs | 22.8 µs | 16.5 µs | 47.7 µs | 132.6 µs |
| polylog1inv | 0.5 | 3.5 µs | 4.3 µs | 8.1 µs | 8.9 µs | 23.3 µs | 48.3 µs |
| pow | 1.23456789, 3.5 | 6.7 µs | 8.1 µs | 10.1 µs | 8.9 µs | 13.4 µs | 34.4 µs |
| pow10 | 3 | 64.3 ns | 82.4 ns | 63.8 ns | 162.0 ns | 68.1 ns | 64.5 ns |
| pow_int | 1.23456789, 3 | 2.0 µs † | 1.9 µs † | 2.5 µs † | 4.3 µs † | 6.0 µs † | 12.8 µs † |
| pow_integer | 1.23456789, 3 | 3.3 µs | 4.7 µs | 4.8 µs | 4.5 µs | 8.3 µs | 14.8 µs |
| productlog | 0.7 | 24.1 µs | 44.3 µs | 57.5 µs | 134.1 µs | 247.4 µs | 541.5 µs |
| qdigamma | 0.5, 2.3 | 587.2 µs | 1.213 ms | 1.995 ms | 2.780 ms | 13.330 ms | 76.914 ms |
| real_part | 0.7 | 71.1 ns | 65.2 ns | 54.7 ns | 54.8 ns | 80.7 ns | 206.7 ns |
| rect | 0.7 | 28.2 ns | 49.7 ns | 31.4 ns | 33.4 ns | 28.8 ns | 26.8 ns |
| root | 1.2345, 3 | 1.7 µs | 1.9 µs | 1.8 µs | 2.2 µs | 7.8 µs † | 11.1 µs |
| round | 0.7 | 50.6 ns | 57.4 ns | 42.5 ns | 41.7 ns | 44.4 ns | 49.0 ns |
| roundn | 1.23456789, 3 | 388.8 ns | 504.3 ns | 588.3 ns | 559.1 ns | 676.1 ns | 1.1 µs |
| rounds | 1.23456789, 3 | 677.1 ns | 946.4 ns | 958.9 ns | 785.2 ns | 1.2 µs | 1.7 µs |
| sec | 0.7 | 3.9 µs | 5.5 µs | 10.1 µs | 13.4 µs | 67.2 µs † | 184.8 µs |
| sech | 0.7 | 4.0 µs | 6.8 µs | 8.0 µs | 13.7 µs | 71.1 µs | 176.0 µs |
| sgn | 0.7 | 30.3 ns | 24.4 ns | 21.5 ns | 27.6 ns | 20.8 ns | 22.0 ns |
| sin | 0.567 | 2.4 µs | 5.9 µs | 9.7 µs | 17.5 µs | 68.9 µs | 183.3 µs |
| sinc | 0.7 | 5.3 µs | 9.0 µs | 12.5 µs | 18.3 µs | 65.7 µs | 182.0 µs |
| sincos | 0.7 | 2.6 µs | 5.0 µs | 8.0 µs | 12.8 µs | 65.1 µs | 175.0 µs |
| sinh | 0.7 | 2.6 µs | 6.9 µs | 9.7 µs | 17.7 µs | 63.4 µs | 183.8 µs |
| sinhcosh | 0.7 | 2.9 µs | 5.8 µs | 8.7 µs | 12.8 µs | 67.3 µs | 152.2 µs |
| sqr | 0.7 | 113.8 ns | 153.5 ns | 212.5 ns | 322.9 ns | 725.9 ns | 1.7 µs |
| sqrt | 1.23456789 | 241.3 ns | 419.8 ns | 784.3 ns | 805.8 ns | 1.7 µs | 3.5 µs |
| step | 0.7 | 20.3 ns | 25.0 ns | 25.2 ns | 23.8 ns | 21.1 ns | 19.2 ns |
| struve_H | 2, 0.7 | 18.2 µs | 31.8 µs | 44.8 µs | 88.6 µs | 343.2 µs | 1.959 ms |
| struve_L | 2, 0.7 | 16.4 µs | 31.8 µs | 44.2 µs | 92.3 µs | 340.3 µs | 1.323 ms |
| sub | 0.7, 0.7 | 91.0 ns | 82.1 ns | 86.3 ns | 85.7 ns | 87.9 ns | 132.0 ns |
| submul | 0.7, 0.7, 0.7 | 202.2 ns | 314.7 ns | 354.2 ns | 416.9 ns | 1.4 µs | 2.5 µs |
| tan | 0.7 | 3.7 µs | 7.7 µs | 9.7 µs | 15.6 µs | 60.8 µs | 180.4 µs |
| tanh | 0.7 | 4.1 µs | 9.5 µs † | 9.0 µs | 17.1 µs | 65.8 µs | 169.3 µs |
| tetragamma | 2.345 | 84.1 µs † | 171.2 µs | 221.2 µs | 337.3 µs | 1.091 ms | 4.566 ms |
| tetragammainv | -1 | 407.3 µs | 887.9 µs | 1.295 ms | 3.037 ms | 6.426 ms | 21.614 ms |
| tri | 0.7 | 138.6 ns | 149.8 ns | 180.2 ns | 157.1 ns | 198.9 ns | 342.4 ns |
| trigamma | 2.345 | 36.1 µs | 114.7 µs | 206.9 µs | 321.2 µs | 891.4 µs | 3.556 ms |
| trigammainv | 1 | 586.5 µs | 919.2 µs | 1.799 ms | 2.330 ms | 7.366 ms | 28.455 ms |
| vercos | 0.7 | 2.9 µs | 5.0 µs | 8.4 µs | 12.6 µs | 64.8 µs | 152.4 µs |
| versin | 0.7 | 2.8 µs | 4.3 µs | 8.3 µs | 12.4 µs | 82.5 µs | 160.5 µs |
| zatahp | 2.3, 1.4 | 86.5 µs | 207.3 µs | 283.8 µs | 342.5 µs | 1.314 ms | 4.745 ms |
| zatahp (integer order) | -4, 0.75 | 81.1 µs | 159.8 µs | 182.6 µs | 223.5 µs | 914.4 µs | 3.629 ms |
| zeta | 2.345 | 208.5 µs | 248.5 µs | 502.2 µs | 928.3 µs | 4.445 ms | 18.815 ms |
| zeta_pair | 2.345 | 362.6 µs | 497.9 µs | 809.8 µs | 1.349 ms | 4.483 ms | 24.485 ms |
| zetah | 2.3, 1.4 | 46.2 µs | 92.4 µs | 116.2 µs | 165.4 µs | 733.2 µs | 2.772 ms |
| zetainv | 2 | 3.125 ms | 5.377 ms | 10.143 ms | 16.016 ms | 67.825 ms | 319.451 ms |
| zetainvn | 0, 1 | 6.379 ms | 23.420 ms | 44.475 ms | 65.791 ms | 288.542 ms | 1.470 s |
| zetap | 2.345 | 329.8 µs | 401.7 µs | 747.8 µs | 1.203 ms | 4.853 ms | 22.100 ms |
| zetapinv | -1 | 9.326 ms | 22.384 ms | 30.753 ms | 58.470 ms | 190.552 ms | 986.338 ms |

### number / multi-precision complex floating point

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 47.1 µs | 96.1 µs | 200.7 µs | 299.0 µs | 1.011 ms | 4.652 ms |
| Ei | 2.345678+0.125i | 47.2 µs | 98.6 µs | 202.8 µs | 306.2 µs | 1.037 ms | 5.052 ms |
| Li | 2.345+0.125i | 62.1 µs | 136.7 µs | 308.3 µs | 387.6 µs | 1.479 ms | 6.736 ms |
| abs | 0.7+0.125i | 379.8 ns | 1.1 µs | 1.3 µs | 1.7 µs | 2.4 µs | 4.9 µs |
| acos | 0.7+0.125i | 14.3 µs | 26.8 µs | 49.9 µs | 51.7 µs | 138.0 µs | 414.7 µs |
| acosec | 2.345+0.125i | 28.8 µs | 62.7 µs | 136.9 µs | 122.2 µs | 288.4 µs | 1.015 ms |
| acosech | 0.7+0.125i | 15.0 µs | 28.6 µs | 54.5 µs | 55.1 µs | 171.1 µs | 459.4 µs |
| acosh | 2.345+0.125i | 33.6 µs | 71.7 µs | 119.8 µs | 128.5 µs † | 330.5 µs | 1.076 ms † |
| acot | 0.7+0.125i | 13.8 µs | 23.4 µs | 46.5 µs | 245.2 µs † | 124.0 µs | 505.1 µs |
| acoth | 2.345+0.125i | 28.3 µs | 62.2 µs | 133.4 µs † | 127.9 µs | 350.5 µs | 1.021 ms |
| add | 0.7+0.125i, 0.7+0.125i | 564.6 ns | 553.7 ns | 511.2 ns | 503.8 ns | 569.8 ns | 866.0 ns |
| add_long | 17+0.125i, 3 | 493.8 ns | 439.4 ns | 465.0 ns | 430.9 ns | 422.1 ns | 370.6 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1.5 µs | 1.6 µs | 1.9 µs | 1.9 µs | 2.5 µs | 4.7 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 3.223 ms † | 7.152 ms † | 14.773 ms † | 27.746 ms † | 73.785 ms † | 334.921 ms † |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 5.617 ms | 10.107 ms | 17.621 ms | 34.090 ms | 78.709 ms | 345.943 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 6.419 ms | 10.566 ms | 19.711 ms | 27.749 ms | 87.687 ms | 392.727 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 4.572 ms | 10.043 ms | 18.758 ms | 27.819 ms | 113.317 ms | 506.560 ms |
| arccovercos | 0.5+0.125i | 13.9 µs | 24.1 µs | 44.3 µs | 43.8 µs | 149.9 µs | 413.9 µs |
| arccoversin | 0.5+0.125i | 12.8 µs | 26.9 µs | 55.3 µs | 44.7 µs | 133.5 µs | 414.2 µs |
| archacovercos | 0.5+0.125i | 26.4 µs † | 50.8 µs † | 94.6 µs † | 87.3 µs † | 189.6 µs † | 630.1 µs † |
| archacoversin | 0.5+0.125i | 34.7 µs † | 47.2 µs † | 67.6 µs † | 89.9 µs † | 210.4 µs † | 623.0 µs † |
| archavercos | 0.5+0.125i | 41.1 µs † | 59.9 µs † | 78.0 µs † | 99.2 µs † | 226.0 µs † | 654.6 µs † |
| archaversin | 0.5+0.125i | 32.7 µs † | 55.8 µs † | 88.2 µs † | 120.5 µs † | 222.9 µs † | 641.0 µs † |
| arcvercos | 0.5+0.125i | 15.8 µs | 22.9 µs | 38.7 µs | 58.0 µs | 139.4 µs | 394.0 µs |
| arcversin | 0.5+0.125i | 14.3 µs | 26.0 µs | 45.5 µs | 43.2 µs | 175.7 µs | 431.3 µs |
| arg | 0.7+0.125i | 4.2 µs | 9.8 µs | 21.2 µs | 18.7 µs | 89.3 µs | 243.1 µs |
| asec | 2.345+0.125i | 39.4 µs | 61.8 µs | 145.4 µs | 118.0 µs | 340.4 µs | 1.122 ms |
| asech | 0.7+0.125i | 13.3 µs | 21.6 µs | 37.0 µs | 45.8 µs | 145.1 µs | 420.7 µs |
| asin | 0.7+0.125i | 13.9 µs | 26.2 µs | 42.4 µs | 40.0 µs | 153.6 µs | 423.1 µs |
| asinh | 0.7+0.125i | 13.0 µs | 31.1 µs | 63.0 µs | 51.3 µs | 186.6 µs | 469.3 µs |
| atan | 0.7+0.125i | 11.5 µs | 27.5 µs | 52.5 µs | 42.9 µs | 127.1 µs | 474.6 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 33.9 µs | 66.4 µs | 103.6 µs | 121.6 µs | 272.2 µs | 858.5 µs |
| atanh | 0.7+0.125i | 11.4 µs | 27.7 µs | 41.0 µs | 41.3 µs | 155.6 µs | 415.3 µs |
| bessel_I | 2, 0.7+0.125i | 89.6 µs | 132.6 µs | 180.2 µs | 239.5 µs | 1.907 ms † | 4.150 ms |
| bessel_J | 2, 0.7+0.125i | 68.6 µs | 110.8 µs | 177.7 µs | 270.1 µs | 1.024 ms | 4.312 ms |
| bessel_K | 2, 0.7+0.125i | 176.9 µs | 297.1 µs | 578.4 µs | 1.146 ms | 2.758 ms | 13.721 ms |
| bessel_Y | 2, 0.7+0.125i | 174.8 µs | 380.8 µs | 581.0 µs | 912.0 µs | 2.817 ms | 11.711 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 348.9 µs | 781.2 µs | 1.246 ms | 1.658 ms | 7.329 ms | 25.990 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 445.3 µs | 950.2 µs | 1.303 ms | 1.993 ms | 6.854 ms | 23.116 ms |
| binomial | 5+0.125i, 2+0.125i | 91.3 µs | 84.8 µs | 91.2 µs | 110.5 µs | 152.7 µs | 171.6 µs |
| ceil | 0.7+0.125i | 98.0 ns | 87.6 ns | 102.6 ns | 85.5 ns | 97.6 ns | 71.6 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.5 µs | 2.7 µs | 2.7 µs | 3.1 µs | 4.4 µs | 6.5 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.8 µs | 2.8 µs | 2.8 µs | 3.3 µs | 5.7 µs | 6.8 µs |
| circ | 0.7 | 136.9 ns | 136.5 ns | 125.7 ns | 142.5 ns | 173.5 ns | 129.6 ns |
| clausen | 3, 0.7+0.125i | 73.2 µs | 160.4 µs | 325.4 µs | 543.2 µs | 2.757 ms | 9.604 ms |
| clausen2 | 0.7+0.125i | 55.6 µs | 128.8 µs | 267.3 µs | 344.5 µs | 1.552 ms | 6.374 ms |
| clausen2inv | 0.5+0.125i | 348.9 µs | 725.0 µs | 1.106 ms | 1.262 ms | 3.731 ms | 16.745 ms |
| conj | 0.7+0.125i | 218.1 ns | 178.8 ns | 248.5 ns | 219.0 ns | 356.5 ns | 341.0 ns |
| cos | 0.7+0.125i | 7.0 µs | 9.6 µs | 15.4 µs | 23.0 µs | 75.0 µs | 195.6 µs |
| cosec | 0.7+0.125i | 6.6 µs | 14.5 µs | 17.5 µs | 25.9 µs | 96.3 µs | 224.5 µs |
| cosech | 0.7+0.125i | 7.2 µs | 14.2 µs | 18.0 µs | 30.5 µs | 98.8 µs | 239.9 µs |
| cosh | 0.7+0.125i | 6.0 µs | 30.6 µs † | 15.2 µs | 23.9 µs | 100.3 µs | 209.1 µs |
| cot | 0.7+0.125i | 10.0 µs | 16.5 µs | 20.1 µs | 35.0 µs | 104.9 µs | 265.3 µs |
| coth | 0.7+0.125i | 9.0 µs | 16.6 µs | 19.5 µs | 124.4 µs † | 100.2 µs | 276.8 µs |
| covercos | 0.7+0.125i | 5.8 µs | 12.5 µs | 15.9 µs | 21.4 µs | 88.4 µs | 204.5 µs |
| coversin | 0.7+0.125i | 7.0 µs | 12.0 µs | 19.1 µs | 24.4 µs | 90.4 µs | 228.2 µs |
| cubrt | 0.7+0.125i | 35.1 µs | 84.2 µs | 120.6 µs | 182.3 µs | 632.9 µs | 1.516 ms |
| digamma | 2.345+0.125i | 182.0 µs | 361.4 µs | 629.2 µs | 615.0 µs | 2.387 ms | 8.063 ms |
| digammainv | 1+0.125i | 5.765 ms | 8.607 ms | 8.747 ms | 9.944 ms | 20.280 ms | 57.310 ms |
| dilog | 0.7+0.125i | 60.0 µs | 132.9 µs | 283.1 µs | 351.3 µs | 1.245 ms | 4.835 ms |
| diloginv | 0.5+0.125i | 4.296 ms | 5.967 ms | 6.271 ms | 7.157 ms | 16.082 ms | 42.639 ms |
| div | 0.7+0.125i, 0.7+0.125i | 1.6 µs | 1.8 µs | 1.7 µs | 2.1 µs | 3.3 µs | 5.7 µs |
| erf | 0.7+0.125i | 41.8 µs | 93.2 µs | 211.7 µs | 375.1 µs | 1.085 ms | 5.035 ms |
| erfc | 0.7+0.125i | 42.7 µs | 91.3 µs | 178.4 µs | 402.0 µs | 1.227 ms | 5.309 ms |
| erfcinv | 0.5+0.125i | 176.8 µs | 391.7 µs | 553.2 µs | 907.4 µs | 2.641 ms | 11.524 ms |
| erfinv | 0.5+0.125i | 179.5 µs | 378.4 µs | 562.3 µs | 758.0 µs | 2.648 ms | 12.372 ms |
| exp | 1.23456789+0.125i | 7.1 µs | 9.5 µs | 16.6 µs | 23.6 µs | 70.5 µs | 149.9 µs |
| exp10 | 0.7+0.125i | 18.1 µs | 25.7 µs | 51.1 µs | 72.1 µs | 204.2 µs | 535.1 µs |
| exp2 | 0.7+0.125i | 18.0 µs | 26.7 µs | 50.6 µs | 80.1 µs | 224.7 µs | 558.8 µs |
| expm1 | 0.7+0.125i | 17.6 µs † | 11.7 µs | 19.8 µs | 29.4 µs | 68.3 µs | 167.7 µs |
| factorialinv | 2+0.125i | 2.030 ms | 3.038 ms | 4.609 ms | 7.738 ms | 25.649 ms | 85.395 ms |
| floor | 0.7+0.125i | 95.7 ns | 79.5 ns | 95.6 ns | 73.1 ns | 100.6 ns | 92.5 ns |
| gamma | 2.345+0.125i | 165.4 µs | 260.6 µs | 579.2 µs | 693.9 µs | 2.310 ms | 9.729 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 380.6 µs | 676.6 µs | 1.269 ms | 1.835 ms | 6.340 ms | 24.843 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 335.4 µs | 751.7 µs | 1.072 ms | 1.566 ms | 5.743 ms | 25.386 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 192.3 µs | 407.4 µs | 682.3 µs | 863.6 µs | 4.155 ms | 33.826 ms † |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 416.1 µs | 873.7 µs | 1.167 ms | 1.736 ms | 7.208 ms | 27.375 ms |
| gammainv | 9.5+0.125i | 1.924 ms | 3.114 ms | 3.490 ms | 8.256 ms † | 17.076 ms | 93.276 ms † |
| gammainv_m1 | 2+0.125i | 2.364 ms | 3.587 ms | 3.633 ms | 6.501 ms | 20.771 ms | 97.325 ms |
| hacovercos | 0.7+0.125i | 7.4 µs | 11.3 µs | 17.5 µs | 28.9 µs | 81.2 µs | 221.0 µs |
| hacoversin | 0.7+0.125i | 6.2 µs | 13.8 µs | 17.7 µs | 26.7 µs | 82.2 µs | 233.3 µs |
| harmonic_poly | 2, 0.7+0.125i | 7.8 µs | 7.3 µs | 10.6 µs | 10.0 µs | 10.8 µs | 15.3 µs |
| havercos | 0.7+0.125i | 8.3 µs | 10.9 µs | 17.8 µs | 26.9 µs | 82.4 µs | 230.7 µs |
| haversin | 0.7+0.125i | 7.3 µs | 11.5 µs | 16.9 µs | 23.3 µs | 80.2 µs | 242.2 µs |
| hermite_Hn | 2, 0.7+0.125i | 2.9 µs | 2.4 µs | 2.6 µs | 3.7 µs | 4.2 µs | 7.4 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 59.1 µs | 90.8 µs | 174.4 µs | 237.9 µs | 873.8 µs | 4.231 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 2.1 µs | 2.4 µs | 2.4 µs | 2.8 µs | 4.3 µs | 8.8 µs |
| imag_part | 0.7+0.125i | 104.6 ns | 85.5 ns | 94.5 ns | 107.5 ns | 89.7 ns | 101.9 ns |
| inv | 0.7+0.125i | 2.4 µs † | 2.8 µs † | 2.5 µs | 3.7 µs † | 6.2 µs | 14.1 µs |
| invE1 | 0.25+0.125i | 572.4 µs | 1.235 ms | 2.478 ms | 4.313 ms | 17.214 ms | 89.078 ms |
| invEi | 1+0.125i | 442.7 µs | 1.063 ms | 1.997 ms | 3.437 ms | 13.506 ms | 66.974 ms |
| invLi | 1+0.125i | 510.2 µs | 889.9 µs | 1.900 ms | 3.666 ms | 14.404 ms | 79.548 ms |
| invsinc | 0.5+0.125i | 3.927 ms | 3.759 ms | 6.363 ms | 11.287 ms | 34.179 ms | 147.924 ms |
| invzetah_a | 1+0.125i, 2 | 22.326 ms | 29.295 ms | 41.829 ms | 45.002 ms | 91.230 ms | 251.663 ms |
| invzetah_s | 1+0.125i, 1.5 | 107.232 ms | 148.881 ms | 229.064 ms | 365.736 ms | 1.142 s | 5.097 s |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 224.3 µs | 312.3 µs | 497.6 µs | 949.7 µs | 2.535 ms | 7.778 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 11.9 µs | 12.6 µs | 10.8 µs | 14.9 µs | 12.6 µs | 12.6 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 438.8 µs | 946.8 µs † | 1.736 ms † | 2.834 ms | 9.794 ms † | 34.596 ms † |
| lambert_S (unit-circle base) | 0.001 | 13.815 ms † | 25.584 ms † | 66.380 ms † | 82.291 ms † | 223.523 ms † | 683.683 ms † |
| lambert_W0 | 0.7+0.125i | 46.7 µs | 92.2 µs | 105.8 µs | 216.1 µs | 499.2 µs | 1.632 ms |
| lambert_Wm1 | -0.2+0.125i | 53.2 µs | 98.2 µs | 112.6 µs | 268.1 µs | 532.1 µs | 2.196 ms † |
| lambert_Wn | 1, 0.7+0.125i | 52.9 µs | 105.3 µs | 122.3 µs | 278.0 µs | 554.5 µs | 2.739 ms † |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 2.702 ms | 7.979 ms | 10.210 ms | 16.422 ms | 59.687 ms | 293.655 ms |
| ldexp | 1.23456789+0.125i, 3 | 1.1 µs | 770.8 ns | 655.4 ns | 974.5 ns | 878.6 ns | 1.1 µs † |
| legendre_chi | 2, 0.7+0.125i | 327.9 µs † | 592.1 µs † | 1.098 ms † | 1.330 ms † | 5.280 ms † | 30.926 ms † |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 185.0 µs | 2.6 µs | 3.2 µs | 2.9 µs | 3.0 µs | 4.1 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 48.6 µs | 46.3 µs | 45.0 µs | 53.3 µs | 47.4 µs | 51.8 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 132.1 µs | 301.5 µs † | 353.5 µs † | 546.0 µs † | 4.284 ms † | 4.1 µs |
| lg | 2.345678+0.125i | 11.2 µs | 22.8 µs | 44.8 µs | 46.0 µs | 161.4 µs | 490.5 µs |
| lgamma | 2.345+0.125i | 153.3 µs | 225.3 µs | 399.4 µs | 640.9 µs | 2.204 ms | 8.358 ms |
| lgammainv | 1+0.125i | 2.231 ms | 3.080 ms | 4.128 ms | 6.365 ms | 20.839 ms | 86.195 ms |
| lgammainv_m1 | 1+0.125i | 2.048 ms | 2.868 ms | 4.842 ms | 6.048 ms | 23.259 ms | 89.589 ms |
| ln | 2.345678+0.125i | 11.5 µs | 27.6 µs | 45.4 µs | 42.4 µs | 131.9 µs | 476.8 µs |
| log | 2.345678+0.125i | 10.6 µs | 22.6 µs | 52.0 µs | 41.7 µs | 120.6 µs | 479.8 µs |
| log10 | 2.345678+0.125i | 11.9 µs | 23.0 µs | 53.7 µs | 45.3 µs | 125.0 µs | 448.7 µs |
| log1p | 0.7+0.125i | 24.9 µs † | 35.1 µs | 53.2 µs | 52.1 µs | 158.7 µs | 443.4 µs |
| log2 | 2.345678+0.125i | 12.2 µs | 29.9 µs | 45.1 µs | 48.5 µs | 122.6 µs | 458.7 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 399.0 µs | 706.7 µs | 1.206 ms | 1.590 ms | 5.968 ms | 24.995 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 1.301 ms † | 825.9 µs | 1.275 ms | 1.777 ms | 6.422 ms | 17.340 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 469.9 µs † | 804.7 µs † | 1.414 ms | 2.022 ms † | 7.515 ms † | 30.303 ms † |
| mul | 0.7+0.125i, 0.7+0.125i | 1.1 µs | 1.3 µs | 1.5 µs | 1.4 µs | 2.2 µs | 4.0 µs |
| mul_long | 17+0.125i, 3 | 544.5 ns | 607.8 ns | 553.7 ns | 554.4 ns | 729.7 ns | 1.0 µs † |
| mul_pow10 | 1.23456789+0.125i, 3 | 288.3 ns | 302.4 ns | 290.8 ns | 422.1 ns | 481.2 ns | 707.4 ns |
| neg | 0.7+0.125i | 229.6 ns | 216.2 ns | 221.8 ns | 234.7 ns | 350.3 ns | 479.2 ns |
| normal_cdf | 0.7+0.125i | 36.8 µs | 90.3 µs | 182.7 µs | 279.1 µs | 1.112 ms | 4.726 ms |
| normal_logpdf | 0.7+0.125i | 1.4 µs | 1.3 µs | 2.0 µs | 2.0 µs | 3.3 µs | 4.2 µs |
| normal_logpdfinv | -2+0.125i | 3.0 µs | 2.9 µs | 3.3 µs | 4.2 µs | 9.6 µs | 15.1 µs |
| normal_pdf | 0.7+0.125i | 12.7 µs | 13.4 µs | 24.6 µs | 36.8 µs | 110.0 µs | 289.9 µs |
| normal_pdfinv | 0.125+0.125i | 4.2 µs | 4.0 µs | 5.0 µs | 7.2 µs | 10.9 µs | 24.1 µs |
| polygamma | 3, 2.345+0.125i | 179.5 µs | 457.9 µs | 793.9 µs | 868.7 µs | 5.253 ms | 27.920 ms |
| polylog | 2, 0.7+0.125i | 73.4 µs | 138.0 µs | 260.0 µs | 384.3 µs | 1.275 ms | 5.544 ms |
| polylog1 | 0.7+0.125i | 10.4 µs | 24.1 µs | 40.8 µs | 47.8 µs | 137.7 µs | 501.2 µs |
| polylog1inv | 0.5+0.125i | 8.0 µs | 14.3 µs | 19.2 µs | 22.1 µs | 24.6 µs | 73.8 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 74.8 µs † | 142.2 µs † | 698.2 µs † | 216.2 µs † | 445.7 µs | 1.714 ms |
| pow10 | 3 | 101.7 ns | 96.9 ns | 78.0 ns | 89.9 ns | 113.7 ns | 97.1 ns |
| pow_int | 1.23456789+0.125i, 3 | 8.9 µs † | 9.3 µs | 10.7 µs | 10.6 µs | 18.0 µs | 32.6 µs |
| pow_integer | 1.23456789+0.125i, 3 | 12.2 µs | 11.1 µs | 10.9 µs | 13.0 µs | 21.1 µs | 33.9 µs |
| productlog | 0.7+0.125i | 42.4 µs | 92.9 µs | 110.3 µs | 211.2 µs | 3.270 ms † | 1.379 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 6.243 ms | 10.153 ms | 19.044 ms | 26.971 ms | 86.089 ms | 391.576 ms |
| real_part | 0.7+0.125i | 109.2 ns | 94.1 ns | 90.3 ns | 92.6 ns | 139.6 ns | 210.2 ns |
| rect | 0.7 | 110.0 ns | 145.5 ns | 124.6 ns | 131.5 ns | 170.4 ns | 141.1 ns |
| root | 1.2345+0.125i, 3 | 43.9 µs | 91.5 µs | 185.2 µs | 202.3 µs | 545.6 µs | 1.512 ms |
| round | 0.7+0.125i | 102.4 ns | 100.0 ns | 82.7 ns | 86.0 ns | 83.6 ns | 84.6 ns |
| roundn | 1.23456789+0.125i, 3 | 450.7 ns | 506.8 ns | 553.1 ns | 632.3 ns | 795.1 ns | 1.2 µs |
| rounds | 1.23456789+0.125i, 3 | 1.1 µs | 1.4 µs | 1.3 µs | 1.6 µs | 1.7 µs | 2.1 µs |
| sec | 0.7+0.125i | 7.0 µs | 11.5 µs | 18.2 µs | 25.8 µs | 90.5 µs | 247.9 µs |
| sech | 0.7+0.125i | 6.9 µs | 13.2 µs | 18.0 µs | 29.8 µs | 89.0 µs | 239.6 µs |
| sgn | 0.7 | 86.0 ns | 71.8 ns | 66.0 ns | 82.0 ns | 93.5 ns | 67.5 ns |
| sin | 0.567+0.125i | 7.2 µs | 16.4 µs | 16.0 µs | 25.9 µs | 85.9 µs | 210.3 µs |
| sinc | 0.7+0.125i | 25.2 µs † | 20.9 µs | 26.6 µs | 41.6 µs | 193.7 µs | 342.8 µs |
| sincos | 0.7+0.125i | 6.7 µs | 9.5 µs | 16.1 µs | 27.2 µs | 100.1 µs | 216.3 µs |
| sinh | 0.7+0.125i | 6.6 µs | 9.1 µs | 16.0 µs | 22.8 µs | 100.7 µs | 226.3 µs |
| sinhcosh | 0.7+0.125i | 7.3 µs | 10.9 µs | 16.5 µs | 24.1 µs | 85.1 µs | 211.3 µs |
| sqr | 0.7+0.125i | 993.3 ns | 1.5 µs | 1.3 µs | 1.3 µs | 2.2 µs | 7.9 µs † |
| sqrt | 1.23456789+0.125i | 1.4 µs | 1.9 µs | 3.2 µs | 3.1 µs | 6.9 µs | 13.8 µs |
| step | 0.7 | 105.5 ns | 113.5 ns | 119.5 ns | 109.4 ns | 122.5 ns | 154.8 ns |
| struve_H | 2, 0.7+0.125i | 105.4 µs † | 148.2 µs | 220.2 µs | 322.4 µs | 1.433 ms | 4.021 ms |
| struve_L | 2, 0.7+0.125i | 111.9 µs † | 167.9 µs | 231.7 µs | 337.5 µs | 1.292 ms | 4.046 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 457.9 ns | 491.3 ns | 462.5 ns | 466.8 ns | 479.2 ns | 514.1 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1.5 µs | 1.6 µs | 1.8 µs | 2.0 µs | 2.5 µs | 5.4 µs |
| tan | 0.7+0.125i | 7.2 µs | 12.0 µs | 21.2 µs | 24.7 µs | 95.6 µs | 235.3 µs |
| tanh | 0.7+0.125i | 7.4 µs | 11.7 µs | 20.5 µs | 31.3 µs | 113.7 µs | 248.1 µs |
| tetragamma | 2.345+0.125i | 184.5 µs | 401.3 µs | 806.7 µs | 1.098 ms | 5.174 ms | 16.087 ms |
| tetragammainv | -1+0.125i | 7.915 ms | 12.760 ms | 11.048 ms | 13.291 ms | 32.942 ms | 109.504 ms |
| tri | 0.7 | 226.8 ns | 419.1 ns | 229.2 ns | 234.0 ns | 391.3 ns | 494.0 ns |
| trigamma | 2.345+0.125i | 155.0 µs | 564.5 µs | 718.1 µs | 874.2 µs | 2.894 ms | 11.323 ms |
| trigammainv | 1+0.125i | 6.459 ms | 11.030 ms | 11.879 ms | 11.963 ms | 25.605 ms | 77.387 ms |
| vercos | 0.7+0.125i | 6.1 µs | 23.8 µs † | 19.1 µs | 26.7 µs | 87.9 µs | 311.4 µs |
| versin | 0.7+0.125i | 6.3 µs | 11.1 µs | 18.9 µs | 26.8 µs | 103.9 µs | 210.0 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 2.955 ms | 11.092 ms † | 22.533 ms † | 32.101 ms † | 198.948 ms † | 1.167 s † |
| zatahp (integer order) | -4, 0.75+0.125i | 5.236 ms † | 6.259 ms | 15.784 ms † | 19.130 ms † | 106.767 ms † | 525.925 ms † |
| zeta | 2.345+0.125i | 320.2 µs | 528.9 µs | 995.8 µs | 1.938 ms | 10.115 ms | 43.704 ms |
| zeta_pair | 2.345+0.125i | 561.3 µs | 768.6 µs | 1.469 ms | 2.459 ms | 13.512 ms | 57.732 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 2.620 ms | 7.904 ms † | 22.512 ms † | 32.396 ms † | 212.695 ms † | 1.034 s † |
| zetainv | 2+0.125i | 60.065 ms | 69.963 ms | 98.830 ms | 140.472 ms | 369.485 ms | 1.495 s |
| zetainvn | 0, 1 | 6.438 ms | 22.154 ms | 44.627 ms | 72.696 ms | 326.207 ms | 1.505 s |
| zetap | 2.345+0.125i | 656.2 µs | 832.8 µs | 1.751 ms | 2.640 ms | 11.290 ms | 58.329 ms |
| zetapinv | -1+0.125i | 120.493 ms | 161.514 ms | 194.665 ms | 281.611 ms | 798.488 ms | 3.214 s |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 36.0 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 41.2 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 113.5 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 42.3 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 12.7 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 70.0 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 66.2 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 46.6 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 40.2 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 672.7 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 162.6 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 381.3 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 319.3 ns |
| factorial | 5000 | 167.8 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 270.2 µs † |
| fibonacci | 10000 | 4.7 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.0 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.4 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 7.327 ms † |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 374.3 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.8 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 246.7 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 3.0 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 237.9 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 39.1 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 63.490 ms † |
| partition | 5000 | 21.866 ms † |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.1 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.2 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 190.5 µs † |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 43.470 ms † |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 43.8 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 86.5 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 59.3 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 367.7 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 42.1 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 135.7 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 28.6 ns |

### number / unrestricted fraction

`number_t` uses native exact rational arithmetic. The operands below have large integer
numerators and denominators; parsing and canonical reduction precede timing. Every result
is checked to remain an exact fraction. Arithmetic cost depends on operand sizes and
cancellation, rather than a floating-point precision. These workloads use a 16384-bit
rational size budget so intermediate results remain exact; general transcendental
functions usually require inexact real or complex results.

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 42.7 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.5 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 4.2 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 4.8 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 58.9 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 2.4 µs |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 42.7 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 3.6 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 3.2 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 7.2 µs † |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.3 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.5 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within this run. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

Reference worker SHA-256: `baec11c6f0e3178cb7744d1204c0dfee57655cfb2cae566cf8bb19870078af0e`.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Reference |
|---|---|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 8.8 µs † | 22.4 µs † | 0.391× † | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 15.1 ns | 48.9 ns | 0.308× | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 6.3 µs † | 5.5 µs | 1.132× † | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 2.2 µs † | 2.3 µs | 0.928× † | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 63.3 ns | 56.4 ns | 1.122× | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 243.7 ns | 119.9 ns | 2.032× | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 2.5 µs † | 4.9 µs | 0.511× † | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 2.3 µs † | 3.0 µs † | 0.765× † | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 2.6 µs † | 6.1 µs † | 0.427× † | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 17.5 µs † | 4.2 µs † | 4.181× † | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 6.7 µs † | 5.4 µs † | 1.244× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 3.0 µs † | 3.1 µs | 0.957× † | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 15.4 µs | 15.0 µs | 1.024× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 44.8 µs † | 129.8 µs | 0.345× † | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 58.1 ns | 154.7 ns | 0.375× | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 8.5 ns | 57.1 ns | 0.148× | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 621.1 ns | 1.5 µs † | 0.411× † | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 1.3 µs † | 1.8 µs | 0.724× † | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 865.4 ns | 2.1 µs † | 0.422× † | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 781.9 ns | 1.8 µs † | 0.437× † | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 1.4 µs † | 2.4 µs † | 0.583× † | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 2.6 µs † | 2.1 µs | 1.234× † | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 379.5 ns | 732.8 ns | 0.518× | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 3.3 µs | 27.4 µs | 0.120× | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 6.3 µs † | 19.6 µs | 0.324× † | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 71.6 ns | 55.7 ns | 1.285× | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 6.7 µs † | 6.0 µs † | 1.105× † | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 6.8 µs † | 7.8 µs † | 0.881× † | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 1.2 µs † | 2.0 µs † | 0.598× † | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 1.3 µs | 4.3 µs | 0.315× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 1.2 µs | 2.1 µs | 0.592× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 1.4 µs † | 1.7 µs | 0.844× † | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 54.3 ns | 48.6 ns | 1.119× | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 4.9 µs † | 11.2 µs | 0.434× † | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 253.7 ns | 454.8 ns | 0.558× | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 335.0 ns | 150.1 ns | 2.232× | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 1.8 µs † | 3.3 µs | 0.562× † | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 2.5 µs † | 14.4 µs † | 0.176× † | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 1.9 µs † | 1.8 µs | 1.049× † | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 1.4 µs † | 2.0 µs † | 0.722× † | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 2.2 µs † | 5.2 µs † | 0.412× † | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 2.1 µs | 2.1 µs | 0.990× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 2.1 µs | 2.3 µs | 0.912× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 305.3 ns | 66.9 ns | 4.562× | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 37.7 ns | 41.4 ns | 0.910× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 4.2 µs † | 6.8 µs † | 0.609× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 1.8 µs † | 256.1 ns | 7.202× † | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 2.7 µs | 322.3 ns | 8.245× | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 51.6 ns | 73.1 ns | 0.706× | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 729.1 ns † | 1.3 µs | 0.562× † | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 856.9 ns † | 1.9 µs | 0.454× † | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 885.7 ns † | 3.2 µs † | 0.278× † | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 1.1 µs † | 1.4 µs | 0.810× † | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 537.5 ns | 163.9 ns | 3.280× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 36.7 ns | 65.0 ns | 0.565× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 54.9 ns | 38.6 ns | 1.422× | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 137.3 ns | 113.7 ns | 1.208× | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 1.3 µs | 1.9 µs | 0.674× | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 1.3 µs † | 1.8 µs | 0.712× † | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 56.9 µs | 106.5 µs | 0.534× | MPFR 4.2.2; direct |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Reference |
|---|---|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 16.2 µs | 57.0 µs | 0.284× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 44.1 µs | 89.3 µs | 0.494× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 94.0 µs | 162.5 µs | 0.579× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 131.9 µs | 196.2 µs | 0.672× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 470.2 µs | 593.1 µs | 0.793× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.054 ms | 2.386 ms | 0.861× | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 62.5 ns | 43.9 ns | 1.424× | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 110.4 ns | 55.0 ns | 2.008× | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 66.1 ns | 47.6 ns | 1.391× | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 60.8 ns | 52.1 ns | 1.168× | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 81.0 ns | 51.8 ns | 1.564× | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 171.7 ns | 193.1 ns | 0.889× | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 7.7 µs | 22.5 µs | 0.341× | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 17.1 µs | 29.8 µs | 0.573× | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 28.1 µs | 43.8 µs | 0.641× | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 21.9 µs | 72.5 µs | 0.302× | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 77.6 µs | 129.2 µs | 0.601× | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 327.3 µs | 424.7 µs | 0.771× | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 4.7 µs | 7.7 µs | 0.612× | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 9.4 µs | 13.5 µs | 0.691× | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 18.1 µs | 15.8 µs | 1.147× | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 17.0 µs | 20.2 µs | 0.840× | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 66.4 µs | 48.6 µs | 1.365× | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 126.4 µs | 133.7 µs | 0.946× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 137.8 ns | 90.5 ns | 1.523× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 141.2 ns | 91.7 ns | 1.541× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 149.0 ns | 94.1 ns | 1.584× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 119.9 ns | 78.3 ns | 1.530× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 149.4 ns | 134.0 ns | 1.116× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 283.6 ns | 283.7 ns | 1.000× | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 207.7 ns | 154.7 ns | 1.343× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 287.4 ns | 282.1 ns | 1.019× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 422.2 ns | 355.5 ns | 1.188× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 631.5 ns | 598.4 ns | 1.055× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 1.2 µs | 1.4 µs | 0.862× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 2.6 µs | 3.4 µs | 0.755× | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 6.3 µs | 24.4 µs | 0.259× | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 10.5 µs | 29.6 µs | 0.354× | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 25.6 µs | 50.5 µs | 0.506× | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 23.3 µs | 67.5 µs | 0.346× | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 70.6 µs | 143.5 µs | 0.492× | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 235.1 µs | 339.6 µs | 0.692× | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 4.9 µs | 6.3 µs | 0.787× | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 10.2 µs | 13.8 µs | 0.740× | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 17.1 µs | 17.5 µs | 0.975× | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 20.7 µs | 23.8 µs | 0.868× | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 53.6 µs | 48.4 µs | 1.107× | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 114.4 µs | 116.7 µs | 0.981× | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 4.1 µs | 17.8 µs | 0.232× | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 10.2 µs | 30.3 µs | 0.336× | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 17.0 µs | 35.8 µs | 0.476× | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 15.4 µs | 55.7 µs | 0.276× | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 69.2 µs | 133.8 µs | 0.517× | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 207.4 µs | 400.5 µs | 0.518× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 5.6 µs | 18.1 µs | 0.308× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 15.5 µs | 32.9 µs | 0.472× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 23.1 µs | 46.9 µs | 0.493× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 25.3 µs | 59.9 µs | 0.422× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 64.8 µs | 123.3 µs | 0.526× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 212.6 µs | 373.0 µs | 0.570× | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 5.5 µs | 6.7 µs | 0.815× | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 9.7 µs | 13.2 µs | 0.735× | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 19.3 µs | 17.9 µs | 1.080× | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 12.9 µs | 20.4 µs | 0.631× | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 47.0 µs | 50.9 µs | 0.923× | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 152.7 µs | 134.7 µs | 1.134× | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 14.9 µs † | 8.8 µs | 1.686× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 27.6 µs † | 17.4 µs | 1.586× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 48.7 µs † | 30.7 µs | 1.583× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 67.2 µs † | 53.9 µs | 1.246× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 428.2 µs † | 201.0 µs | 2.130× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 1.395 ms † | 1.010 ms | 1.382× † | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 37.3 µs | 53.8 µs | 0.694× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 107.2 µs | 93.8 µs | 1.143× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 179.6 µs | 183.9 µs | 0.977× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 205.0 µs | 221.6 µs | 0.925× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 861.7 µs | 931.0 µs | 0.926× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 3.256 ms | 4.067 ms | 0.801× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 118.1 µs | 134.0 µs | 0.882× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 235.6 µs | 324.0 µs | 0.727× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 432.0 µs | 577.4 µs | 0.748× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 581.7 µs | 888.7 µs | 0.655× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 2.710 ms | 3.728 ms | 0.727× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 10.998 ms | 17.045 ms | 0.645× | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 52.3 ns | 60.7 ns | 0.861× | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 47.3 ns | 55.2 ns | 0.857× | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 51.2 ns | 53.2 ns | 0.962× | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 40.6 ns | 52.5 ns | 0.773× | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 41.9 ns | 60.1 ns | 0.697× | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 41.0 ns | 154.7 ns | 0.265× | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 54.1 ns | 42.8 ns | 1.265× | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 70.1 ns | 46.5 ns | 1.507× | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 72.6 ns | 50.6 ns | 1.434× | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 53.7 ns | 41.6 ns | 1.291× | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 91.8 ns | 50.8 ns | 1.809× | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 168.4 ns | 143.4 ns | 1.174× | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 3.3 µs | 3.6 µs | 0.923× | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 5.4 µs | 5.7 µs | 0.943× | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 10.2 µs | 12.2 µs | 0.837× | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 13.5 µs | 16.5 µs | 0.823× | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 62.3 µs † | 50.4 µs | 1.237× † | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 161.4 µs | 169.3 µs | 0.953× | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 2.7 µs | 4.5 µs | 0.612× | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 6.3 µs | 9.6 µs | 0.660× | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 13.6 µs | 14.7 µs | 0.922× | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 15.0 µs | 21.4 µs | 0.699× | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 69.1 µs | 47.8 µs | 1.445× | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 154.6 µs | 255.5 µs | 0.605× | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.9 µs | 4.7 µs | 0.614× | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 6.3 µs | 10.0 µs | 0.632× | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 12.2 µs | 14.9 µs | 0.817× | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 18.2 µs | 20.1 µs | 0.907× | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 64.3 µs | 57.2 µs | 1.124× | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 212.2 µs | 201.4 µs | 1.054× | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 3.7 µs | 3.6 µs | 1.024× | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 6.6 µs | 7.7 µs | 0.856× | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 10.2 µs | 12.4 µs | 0.827× | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 17.9 µs | 19.0 µs | 0.942× | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 71.0 µs | 54.6 µs | 1.302× | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 165.5 µs | 345.7 µs † | 0.479× † | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 4.5 µs | 5.4 µs | 0.845× | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 7.5 µs | 10.0 µs | 0.754× | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 12.6 µs | 15.7 µs | 0.800× | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 15.0 µs | 17.3 µs | 0.863× | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 64.1 µs | 74.5 µs † | 0.861× † | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 159.5 µs | 199.5 µs | 0.800× | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 5.6 µs | 5.2 µs | 1.091× | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 6.8 µs | 8.8 µs | 0.775× | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 24.3 µs † | 16.2 µs | 1.499× † | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 16.3 µs | 22.9 µs | 0.712× | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 63.2 µs | 57.9 µs | 1.091× | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 171.9 µs | 219.4 µs | 0.784× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 1.0 µs | 963.9 ns | 1.056× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 1.1 µs | 1.5 µs | 0.748× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 2.0 µs | 2.5 µs | 0.783× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.6 µs | 2.1 µs | 0.764× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 3.5 µs | 4.5 µs | 0.773× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 9.4 µs | 9.1 µs | 1.041× | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 31.2 µs | 120.5 µs | 0.258× | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 99.2 µs | 389.2 µs | 0.255× | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 173.6 µs | 824.4 µs | 0.211× | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 244.2 µs | 997.9 µs | 0.245× | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 666.2 µs | 5.106 ms | 0.130× | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 2.837 ms | 26.180 ms | 0.108× | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 33.4 µs | 227.9 µs † | 0.147× † | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 66.6 µs | 301.7 µs | 0.221× | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 151.8 µs | 608.3 µs | 0.250× | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 166.6 µs | 1.065 ms | 0.156× | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 630.4 µs | 3.821 ms | 0.165× | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 2.573 ms | 22.152 ms | 0.116× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 83.5 ns | 354.9 ns | 0.235× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 81.7 ns | 688.2 ns | 0.119× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 77.4 ns | 1.0 µs | 0.074× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 68.7 ns | 1.3 µs | 0.051× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 103.5 ns | 4.7 µs | 0.022× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 74.4 ns | 12.8 µs | 0.006× | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 12.0 µs | 22.5 µs | 0.533× | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 29.4 µs | 69.6 µs | 0.422× | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 45.5 µs | 83.4 µs | 0.545× | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 77.4 µs | 116.9 µs | 0.662× | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 502.0 µs | 637.2 µs | 0.788× | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 1.950 ms | 2.338 ms | 0.834× | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 12.9 µs | 20.7 µs | 0.626× | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 25.8 µs | 46.7 µs | 0.552× | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 53.3 µs | 94.3 µs | 0.566× | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 80.9 µs | 148.6 µs | 0.544× | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 549.7 µs | 465.5 µs | 1.181× | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.918 ms | 3.012 ms | 0.637× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.9 µs | 3.6 µs | 0.810× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 7.6 µs | 8.1 µs | 0.934× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 9.0 µs | 11.5 µs | 0.782× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 16.8 µs | 16.9 µs | 0.995× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 47.2 µs | 49.5 µs | 0.952× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 103.2 µs | 211.6 µs | 0.488× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 3.5 µs | 13.1 µs | 0.265× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 16.2 µs | 22.6 µs | 0.714× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 22.8 µs | 30.9 µs | 0.739× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 37.9 µs | 38.9 µs | 0.974× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 82.3 µs | 93.6 µs | 0.879× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 244.7 µs | 344.6 µs | 0.710× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 3.7 µs | 12.4 µs † | 0.298× † | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 12.0 µs | 7.8 µs | 1.543× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 27.6 µs | 17.2 µs | 1.607× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 41.4 µs | 19.4 µs | 2.137× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 83.3 µs | 58.8 µs | 1.417× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 245.5 µs | 208.6 µs | 1.177× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 3.6 µs | 3.7 µs | 0.979× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 5.6 µs | 7.5 µs | 0.752× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 9.5 µs | 13.5 µs | 0.703× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 16.0 µs | 15.6 µs | 1.025× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 59.8 µs | 65.9 µs | 0.908× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 175.3 µs | 184.6 µs | 0.950× | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 45.3 ns | 42.8 ns | 1.060× | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 41.7 ns | 49.6 ns | 0.840× | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 102.2 ns | 45.8 ns | 2.234× | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 43.6 ns | 45.1 ns | 0.966× | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 39.5 ns | 60.7 ns | 0.651× | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 55.0 ns | 182.6 ns | 0.301× | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 37.5 µs | 53.1 µs | 0.706× | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 76.2 µs | 111.0 µs | 0.687× | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 163.1 µs | 187.8 µs | 0.869× | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 269.8 µs | 324.2 µs | 0.832× | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 931.3 µs | 1.241 ms | 0.751× | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.736 ms | 5.265 ms | 0.710× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 327.5 ns | 753.0 ns | 0.435× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 761.9 ns | 1.8 µs † | 0.413× † | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 845.0 ns | 1.2 µs | 0.696× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.3 µs | 1.4 µs | 0.897× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.9 µs | 3.6 µs | 0.822× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 7.4 µs | 10.5 µs | 0.708× | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 501.0 ns | 218.9 ns | 2.289× | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 475.5 ns | 290.8 ns | 1.635× | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 701.0 ns | 483.8 ns | 1.449× | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 825.9 ns | 600.2 ns | 1.376× | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 1.7 µs | 1.5 µs | 1.162× | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 5.1 µs | 4.8 µs | 1.061× | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 4.3 µs | 15.2 µs | 0.283× | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 9.3 µs | 20.1 µs | 0.461× | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 16.8 µs | 28.5 µs | 0.589× | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 22.1 µs | 34.1 µs | 0.649× | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 44.5 µs | 95.8 µs | 0.465× | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 132.3 µs | 283.7 µs | 0.467× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 44.5 µs † | 53.2 µs | 0.836× † | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 97.8 µs | 118.5 µs | 0.825× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 157.9 µs | 174.8 µs | 0.903× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 195.2 µs | 267.4 µs | 0.730× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 929.8 µs | 1.234 ms | 0.753× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 4.359 ms | 5.119 ms | 0.852× | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 4.5 µs | 5.5 µs | 0.818× | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 9.9 µs | 9.0 µs | 1.105× | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 20.6 µs | 16.1 µs | 1.280× | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 18.8 µs | 21.5 µs | 0.872× | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 47.0 µs | 49.2 µs | 0.955× | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 149.1 µs | 132.7 µs | 1.124× | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 3.6 µs | 7.7 µs | 0.467× | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 8.6 µs | 10.4 µs | 0.823× | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 19.6 µs † | 15.4 µs | 1.273× † | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 21.3 µs | 20.9 µs | 1.023× | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 47.5 µs | 50.8 µs | 0.934× | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 136.4 µs | 162.0 µs | 0.842× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 4.1 µs | 13.9 µs | 0.296× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 10.3 µs | 22.8 µs | 0.454× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 22.0 µs | 41.7 µs | 0.529× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 19.9 µs | 47.2 µs | 0.422× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 54.7 µs | 109.1 µs | 0.501× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 147.5 µs | 297.4 µs | 0.496× | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 3.9 µs | 5.9 µs | 0.661× | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 10.5 µs | 10.2 µs | 1.035× | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 18.0 µs | 12.1 µs | 1.490× | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 16.2 µs | 21.6 µs | 0.749× | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 53.7 µs | 46.9 µs | 1.144× | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 132.6 µs | 147.2 µs | 0.901× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 3.9 µs | 9.2 µs | 0.430× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 11.2 µs | 11.8 µs | 0.949× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 18.0 µs | 12.7 µs | 1.412× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 19.1 µs | 22.0 µs | 0.871× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 53.1 µs | 43.9 µs | 1.208× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 144.7 µs | 145.1 µs | 0.998× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 114.6 ns | 113.6 ns | 1.009× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 155.7 ns | 211.2 ns | 0.737× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 247.4 ns | 279.8 ns | 0.884× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 334.1 ns | 354.2 ns | 0.943× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 1.1 µs | 1.2 µs | 0.943× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 2.7 µs | 3.0 µs | 0.895× | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 69.1 ns | 93.2 ns | 0.742× | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 69.2 ns | 49.8 ns | 1.390× | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 74.8 ns | 44.0 ns | 1.699× | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 79.2 ns | 47.9 ns | 1.652× | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 95.1 ns | 54.9 ns | 1.733× | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 181.1 ns | 153.1 ns | 1.183× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 6.7 µs | 11.3 µs | 0.590× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 8.1 µs | 21.5 µs | 0.376× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 10.1 µs | 29.5 µs | 0.343× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 8.9 µs | 45.8 µs | 0.194× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 13.4 µs | 126.5 µs | 0.106× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 34.4 µs | 310.9 µs | 0.111× | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 2.0 µs † | 328.3 ns | 6.129× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 1.9 µs † | 575.3 ns | 3.282× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 2.5 µs † | 892.0 ns | 2.776× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 4.3 µs † | 1.1 µs | 3.813× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 6.0 µs † | 3.4 µs | 1.789× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 12.8 µs † | 8.8 µs | 1.458× † | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 3.3 µs | 365.4 ns | 9.087× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 4.7 µs | 441.5 ns | 10.647× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 4.8 µs | 673.0 ns | 7.156× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 4.5 µs | 885.1 ns | 5.072× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 8.3 µs | 3.2 µs | 2.581× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 14.8 µs | 8.5 µs | 1.735× | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 50.6 ns | 53.2 ns | 0.952× | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 57.4 ns | 52.5 ns | 1.093× | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 42.5 ns | 57.3 ns | 0.741× | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 41.7 ns | 56.2 ns | 0.742× | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 44.4 ns | 70.8 ns | 0.628× | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 49.0 ns | 176.2 ns | 0.278× | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 3.9 µs | 3.8 µs | 1.011× | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 5.5 µs | 5.6 µs | 0.970× | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 10.1 µs | 11.6 µs | 0.874× | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 13.4 µs | 15.2 µs | 0.883× | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 67.2 µs † | 53.0 µs | 1.267× † | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 184.8 µs | 216.0 µs | 0.856× | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 4.0 µs | 4.5 µs | 0.903× | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 6.8 µs | 7.3 µs | 0.931× | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 8.0 µs | 10.8 µs | 0.746× | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 13.7 µs | 18.2 µs | 0.750× | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 71.1 µs | 65.4 µs | 1.087× | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 176.0 µs | 230.1 µs | 0.765× | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 2.4 µs | 4.1 µs | 0.572× | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 5.9 µs | 6.4 µs | 0.917× | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 9.7 µs | 10.3 µs | 0.945× | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 17.5 µs | 19.0 µs | 0.924× | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 68.9 µs | 55.5 µs | 1.242× | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 183.3 µs | 208.4 µs | 0.879× | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 2.6 µs | 3.8 µs | 0.672× | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 6.9 µs | 7.4 µs | 0.943× | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 9.7 µs | 11.3 µs | 0.854× | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 17.7 µs | 16.5 µs | 1.077× | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 63.4 µs | 61.5 µs | 1.031× | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 183.8 µs | 213.0 µs | 0.863× | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 113.8 ns | 87.8 ns | 1.296× | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 153.5 ns | 137.3 ns | 1.118× | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 212.5 ns | 231.6 ns | 0.918× | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 322.9 ns | 373.3 ns | 0.865× | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 725.9 ns | 683.2 ns | 1.062× | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.7 µs | 2.7 µs | 0.629× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 241.3 ns | 368.2 ns | 0.655× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 419.8 ns | 467.0 ns | 0.899× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 784.3 ns | 572.2 ns | 1.371× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 805.8 ns | 2.6 µs † | 0.308× † | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 1.7 µs | 2.0 µs | 0.855× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 3.5 µs | 3.6 µs | 0.959× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 91.0 ns | 52.8 ns | 1.726× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 82.1 ns | 61.5 ns | 1.335× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 86.3 ns | 56.6 ns | 1.524× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 85.7 ns | 59.4 ns | 1.442× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 87.9 ns | 91.0 ns | 0.967× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 132.0 ns | 199.2 ns | 0.663× | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 202.2 ns | 193.7 ns | 1.044× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 314.7 ns | 306.2 ns | 1.028× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 354.2 ns | 377.5 ns | 0.938× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 416.9 ns | 423.6 ns | 0.984× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 1.4 µs | 1.0 µs | 1.350× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 2.5 µs | 3.3 µs | 0.747× | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 3.7 µs | 4.3 µs | 0.856× | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 7.7 µs | 9.1 µs | 0.848× | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 9.7 µs | 10.8 µs | 0.901× | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 15.6 µs | 16.4 µs | 0.950× | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 60.8 µs | 63.4 µs | 0.960× | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 180.4 µs | 197.4 µs | 0.914× | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 4.1 µs | 4.2 µs | 0.958× | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 9.5 µs † | 8.7 µs | 1.088× † | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 9.0 µs | 13.4 µs | 0.677× | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 17.1 µs | 15.2 µs | 1.122× | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 65.8 µs | 60.0 µs | 1.097× | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 169.3 µs | 216.5 µs | 0.782× | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 208.5 µs | 1.213 ms | 0.172× | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 248.5 µs | 4.209 ms | 0.059× | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 502.2 µs | 12.546 ms | 0.040× | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 928.3 µs | 24.307 ms | 0.038× | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 4.445 ms | 141.566 ms | 0.031× | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 18.815 ms | 948.465 ms | 0.020× | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Reference |
|---|---|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 14.3 µs | 66.8 µs | 0.214× | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 26.8 µs | 108.4 µs | 0.247× | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 49.9 µs | 150.0 µs | 0.333× | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 51.7 µs | 278.7 µs † | 0.185× † | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 138.0 µs | 212.1 µs | 0.651× | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 414.7 µs | 561.1 µs | 0.739× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 33.6 µs | 56.5 µs | 0.593× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 71.7 µs | 81.5 µs | 0.880× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 119.8 µs | 117.6 µs | 1.019× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 128.5 µs † | 78.5 µs | 1.637× † | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 330.5 µs | 340.3 µs | 0.971× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 1.076 ms † | 602.5 µs | 1.786× † | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 564.6 ns | 134.2 ns | 4.208× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 553.7 ns | 171.9 ns | 3.220× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 511.2 ns | 166.1 ns | 3.077× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 503.8 ns | 188.2 ns | 2.677× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 569.8 ns | 334.1 ns | 1.706× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 866.0 ns | 614.0 ns | 1.410× | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 1.5 µs | 601.5 ns | 2.528× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 1.6 µs | 894.0 ns | 1.785× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 1.9 µs | 1.7 µs | 1.165× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.9 µs | 2.5 µs | 0.754× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 2.5 µs | 3.0 µs | 0.829× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 4.7 µs | 7.6 µs | 0.615× | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 13.9 µs | 69.4 µs | 0.200× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 26.2 µs | 78.8 µs | 0.333× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 42.4 µs | 154.7 µs | 0.274× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 40.0 µs | 169.2 µs | 0.237× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 153.6 µs | 428.7 µs | 0.358× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 423.1 µs | 610.8 µs | 0.693× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 13.0 µs | 47.8 µs | 0.273× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 31.1 µs | 86.4 µs | 0.360× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 63.0 µs | 107.6 µs | 0.586× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 51.3 µs | 139.9 µs | 0.366× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 186.6 µs | 375.1 µs | 0.497× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 469.3 µs | 1.147 ms | 0.409× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 11.5 µs | 42.8 µs | 0.268× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 27.5 µs | 87.6 µs | 0.314× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 52.5 µs | 107.3 µs | 0.490× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 42.9 µs | 162.6 µs | 0.264× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 127.1 µs | 353.6 µs | 0.359× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 474.6 µs | 1.113 ms | 0.427× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 11.4 µs | 48.0 µs | 0.238× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 27.7 µs | 100.2 µs | 0.277× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 41.0 µs | 103.7 µs | 0.396× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 41.3 µs | 185.9 µs | 0.222× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 155.6 µs | 323.1 µs | 0.482× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 415.3 µs | 1.058 ms | 0.392× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 218.1 ns | 90.0 ns | 2.423× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 178.8 ns | 74.1 ns | 2.413× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 248.5 ns | 79.7 ns | 3.118× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 219.0 ns | 120.4 ns | 1.819× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 356.5 ns | 174.9 ns | 2.039× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 341.0 ns | 417.0 ns | 0.818× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 7.0 µs | 19.1 µs | 0.364× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 9.6 µs | 15.9 µs | 0.606× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 15.4 µs | 35.7 µs | 0.433× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 23.0 µs | 36.9 µs | 0.623× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 75.0 µs | 127.2 µs | 0.590× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 195.6 µs | 365.1 µs | 0.536× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 6.0 µs | 8.8 µs | 0.686× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 30.6 µs † | 65.1 µs † | 0.471× † | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 15.2 µs | 22.5 µs | 0.676× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 23.9 µs | 94.4 µs | 0.253× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 100.3 µs | 98.1 µs | 1.023× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 209.1 µs | 309.7 µs | 0.675× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 1.6 µs | 7.5 µs | 0.210× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 1.8 µs | 11.8 µs | 0.153× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 1.7 µs | 19.1 µs | 0.090× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 2.1 µs | 21.3 µs | 0.098× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 3.3 µs | 47.2 µs | 0.071× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 5.7 µs | 130.2 µs | 0.044× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 7.1 µs | 10.0 µs | 0.709× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 9.5 µs | 25.5 µs | 0.373× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 16.6 µs | 36.5 µs | 0.456× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 23.6 µs | 68.7 µs | 0.344× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 70.5 µs | 177.1 µs | 0.398× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 149.9 µs | 728.8 µs | 0.206× | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 2.4 µs † | 2.0 µs | 1.188× † | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 2.8 µs † | 2.6 µs | 1.082× † | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 2.5 µs | 2.3 µs | 1.072× | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 3.7 µs † | 3.7 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 2048 bits | 6.2 µs | 5.8 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 4096 bits | 14.1 µs | 13.5 µs | 1.046× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 11.2 µs | 29.2 µs | 0.383× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 22.8 µs | 45.4 µs | 0.502× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 44.8 µs | 57.9 µs | 0.773× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 46.0 µs | 112.2 µs | 0.410× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 161.4 µs | 205.3 µs | 0.786× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 490.5 µs | 576.9 µs | 0.850× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 11.5 µs | 20.1 µs | 0.569× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 27.6 µs | 29.8 µs | 0.927× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 45.4 µs | 41.0 µs | 1.108× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 42.4 µs | 63.1 µs | 0.671× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 131.9 µs | 162.9 µs | 0.810× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 476.8 µs | 502.4 µs | 0.949× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 10.6 µs | 21.5 µs | 0.492× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 22.6 µs | 31.7 µs | 0.713× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 52.0 µs | 40.3 µs | 1.289× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 41.7 µs | 63.0 µs | 0.662× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 120.6 µs | 154.5 µs | 0.780× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 479.8 µs | 498.8 µs | 0.962× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 11.9 µs | 42.9 µs | 0.278× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 23.0 µs | 45.9 µs | 0.501× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 53.7 µs | 57.1 µs | 0.941× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 45.3 µs | 85.2 µs | 0.532× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 125.0 µs | 304.3 µs | 0.411× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 448.7 µs | 595.8 µs | 0.753× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 1.1 µs | 463.9 ns | 2.450× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 1.3 µs | 647.9 ns | 2.057× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 1.5 µs | 1.1 µs | 1.335× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.4 µs | 2.2 µs | 0.615× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 2.2 µs | 2.9 µs | 0.764× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 4.0 µs | 8.2 µs | 0.492× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 229.6 ns | 78.8 ns | 2.913× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 216.2 ns | 82.0 ns | 2.637× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 221.8 ns | 82.0 ns | 2.707× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 234.7 ns | 92.2 ns | 2.545× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 350.3 ns | 187.2 ns | 1.872× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 479.2 ns | 366.5 ns | 1.308× | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 74.8 µs † | 36.5 µs | 2.052× † | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 142.2 µs † | 71.3 µs | 1.995× † | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 698.2 µs † | 92.9 µs | 7.516× † | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 216.2 µs † | 159.2 µs | 1.359× † | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 445.7 µs | 411.5 µs | 1.083× | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 1.714 ms | 1.593 ms | 1.076× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 8.9 µs † | 1.9 µs | 4.788× † | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 9.3 µs | 2.2 µs | 4.247× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 10.7 µs | 2.7 µs | 3.971× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 10.6 µs | 4.0 µs | 2.685× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 18.0 µs | 6.8 µs | 2.657× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 32.6 µs | 23.4 µs | 1.395× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 12.2 µs | 1.7 µs | 7.063× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 11.1 µs | 2.2 µs | 5.055× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 10.9 µs | 2.8 µs | 3.946× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 13.0 µs | 3.8 µs | 3.406× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 21.1 µs | 7.9 µs | 2.664× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 33.9 µs | 20.3 µs | 1.670× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 7.2 µs | 21.0 µs | 0.344× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 16.4 µs | 15.3 µs | 1.068× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 16.0 µs | 26.8 µs | 0.598× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 25.9 µs | 40.7 µs | 0.637× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 85.9 µs | 111.4 µs | 0.771× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 210.3 µs | 435.3 µs | 0.483× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 6.6 µs | 8.4 µs | 0.788× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 9.1 µs | 13.5 µs | 0.671× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 16.0 µs | 22.7 µs | 0.706× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 22.8 µs | 114.5 µs | 0.199× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 100.7 µs | 88.9 µs | 1.132× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 226.3 µs | 309.2 µs | 0.732× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 993.3 ns | 734.3 ns | 1.353× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 1.5 µs | 1.0 µs | 1.488× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 1.3 µs | 1.2 µs | 1.068× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 1.3 µs | 1.0 µs | 1.296× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 2.2 µs | 2.6 µs | 0.842× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 7.9 µs † | 4.1 µs | 1.908× † | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.4 µs | 1.6 µs | 0.882× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 1.9 µs | 1.8 µs | 1.054× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 3.2 µs | 3.1 µs | 1.013× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 3.1 µs | 3.6 µs | 0.844× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 6.9 µs | 8.0 µs | 0.863× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 13.8 µs | 14.8 µs | 0.934× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 457.9 ns | 118.2 ns | 3.874× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 491.3 ns | 108.5 ns | 4.527× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 462.5 ns | 110.1 ns | 4.201× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 466.8 ns | 168.7 ns | 2.768× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 479.2 ns | 273.9 ns | 1.750× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 514.1 ns | 606.2 ns | 0.848× | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 1.5 µs | 698.4 ns | 2.093× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 1.6 µs | 994.3 ns | 1.651× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 1.8 µs | 1.4 µs | 1.325× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 2.0 µs | 2.0 µs | 1.012× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 2.5 µs | 3.9 µs | 0.656× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 5.4 µs | 7.2 µs | 0.751× | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 7.2 µs | 14.4 µs | 0.498× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 12.0 µs | 21.3 µs | 0.566× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 21.2 µs | 36.7 µs | 0.578× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 24.7 µs | 44.1 µs | 0.559× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 95.6 µs | 155.1 µs | 0.616× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 235.3 µs | 521.8 µs | 0.451× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 7.4 µs | 29.3 µs | 0.253× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 11.7 µs | 22.5 µs | 0.522× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 20.5 µs | 66.5 µs | 0.308× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 31.3 µs | 51.0 µs | 0.613× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 113.7 µs | 100.3 µs | 1.134× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 248.1 µs | 310.8 µs | 0.798× | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Reference |
|---|---|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 36.0 ns | 40.4 ns | 0.891× | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 41.2 ns | 64.8 ns | 0.635× | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 113.5 ns | 81.7 ns | 1.390× | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 42.3 ns | 40.6 ns | 1.041× | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 70.0 ns | 77.9 ns | 0.898× | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 66.2 ns | 49.0 ns | 1.352× | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 46.6 ns | 44.7 ns | 1.042× | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 672.7 ns | 193.1 ns | 3.484× | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 162.6 ns | 201.9 ns | 0.806× | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 381.3 ns | 276.4 ns | 1.380× | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 319.3 ns | 314.4 ns | 1.015× | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 167.8 µs | 140.9 µs | 1.191× | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 4.7 µs | 5.5 µs | 0.862× | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.0 µs | 3.6 µs | 0.560× | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.4 µs | 3.2 µs | 1.050× | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 7.327 ms † | 514.8 µs | 14.232× † | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.8 µs | 3.4 µs | 0.831× | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 246.7 ns | 249.6 ns | 0.988× | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 237.9 ns | 204.1 ns | 1.165× | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 39.1 ns | 45.1 ns | 0.867× | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 63.490 ms † | 4.664 ms | 13.614× † | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.1 µs | 2.7 µs | 0.771× | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.2 µs | 3.0 µs | 0.745× | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 190.5 µs † | 118.0 µs | 1.615× † | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 86.5 ns | 47.1 ns | 1.839× | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 59.3 ns | 43.7 ns | 1.356× | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 367.7 ns | 318.0 ns | 1.156× | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 42.1 ns | 58.9 ns | 0.715× | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 135.7 ns | 85.4 ns | 1.590× | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Reference |
|---|---|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 42.7 ns | 122.5 ns | 0.348× | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.5 µs | 4.7 µs | 0.753× | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 4.2 µs | 5.7 µs | 0.738× | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 4.8 µs | 6.7 µs | 0.714× | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 58.9 ns | 109.1 ns | 0.540× | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.4 µs | 2.9 µs | 0.842× | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 42.7 ns | 136.5 ns | 0.313× | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 3.6 µs | 3.4 µs | 1.048× | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 3.2 µs | 3.5 µs | 0.923× | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 7.2 µs † | 641.4 ns | 11.249× † | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.3 µs | 4.5 µs | 0.732× | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.5 µs | 5.3 µs | 0.661× | GMP 6.3.0; composition |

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
