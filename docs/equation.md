# `equation_t`

`equation_t` is the public equation wrapper built on top of `expr_t`. It keeps
two expression handles, one for the left-hand side and one for the right-hand
side, and can also retain the bindings discovered while parsing equation text.

For direct numerical coefficient arithmetic, evaluation, differentiation and
interpolation, use [`polynomial_t`](polynomial.md). Equation solving accepts
the corresponding expression forms and supplies root finding; symbolic
coefficients remain expressions rather than being approximated numerically.

TeX output composes its sides through the RPN `TeX_eq` operation in the shared [TeX module](TeX.md).
Top-aligned wrapped output uses an internal layout adapter. Equation selects compact root families and
symmetric pairs; TeX composes their
notation through `TeX_root` and `TeX_symmetric_pair`. Equation metadata, root
selection and solving remain here. Private semantic callbacks carry mathematical
data without exposing native object layouts or reparsing TeX. The ordinary output
APIs manage this internally; application callers need no rendering context.

The `TeX_from_expression` convenience adapter uses this module's relation
separator and binding parser. A native operand-reader callback interprets each
side, including scalar–matrix products, and public TeX operations compose the result.
Undeclared calls on equation sides remain symbolic functions; explicit multiplication
distinguishes a product from a function call. Presentation input accepts `<`, `<=`,
`>=`, `>`, `!=`, `==`, `~~=` (approximately equal) and `~==` (congruent), together
with Unicode relation signs and ordered chains. See the complete
[RPN and text example](TeX.md#inequalities-and-approximate-relations).

Ordinary `equ_from_text` and `equ_from_string` also accept `==` as an alias for
the exact equality separator `=`. They require one exact equality: inequalities,
approximate relations, congruence and relation chains cannot be passed to the exact
equation solver. No tolerance or truth value is inferred by presentation input.

The intended public workflow is:

1. Parse or construct an equation.
2. Derive solutions through `equ_derive_solutions(...)`.
3. Inspect the resulting isolated equations with `equ_solutions_at(...)`.

## Context-aware results

`equ_simplify_with_context(equation, context)` returns an independently owned
equation whose sides use the shared [expression context](expr_context.md).
`equ_derive_solutions_with_context(equation, context)` solves normally, then applies
the same simplification to its solution formulae. Pass NULL to capture named
constant bindings automatically; numerical variable guesses never supply sign
proofs. Release these results with `equ_free()` and `equ_solutions_free()`.
Exact rational offsets move to the constant side of an equality. Shared coefficient
magnitudes and common integer factors are removed using exact arithmetic, giving
a reduced relation after fixed coordinates have been substituted. Unequal rational
coefficients retain their ordinary fractions; unknown symbolic denominators are
never cancelled. Two-term relations containing a factored product keep it on one
side of the equality. Rational denominators are cleared and the other side's
integer content is factored, preserving useful sums and differences inside products.
Otherwise shared numerical denominators are separated into individually
reduced fractions, retaining useful factored numerators. The two sides keep their
original orientation.
Rational offsets inside affine product factors are exposed so their constant
contributions can be collected. Principal terms appear before the remaining
factored dependent corrections, independently of the coordinate names.

The context does not filter roots, prove an equation true, change numerical seeds
or select solver branches. Unknown conditions remain, and search/completeness
metadata is preserved. Sides carrying specialised solver notation are left
unchanged. Recompute from the original problem whenever assumptions change.

This complete README example retains the parameter name while using its positive
binding to simplify the principal root:

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "equation-t.h"

int main(void)
{
    equation_t *source = equ_from_string("{x=sqrt(s^2) | x=?; s=15}");
    equation_t *display = equ_simplify_with_context(source, NULL);
    if (!display)
        return 1;
    fmt_print("{rhs:unbound}\n", FMT(rhs, equ_rhs(display)));
    equ_free(display);
    equ_free(source);
    return 0;
}
```

Output:

```text
s
```

## Ownership

- `equ_new(lhs, rhs)` returns an owning `equation_t *`.
- `equ_new_with_inferred_bindings(lhs, rhs)` also discovers the named variables
  and constants on both sides for `equ_derive_solutions`. It retains the existing
  nodes and their values without a text round-trip. All occurrences of one name
  must already share a node; the returned equation owns its binding table.
- `equ_free(...)` releases the equation and any bindings it owns.
- `equ_lhs(...)`, `equ_rhs(...)`, `equ_bindings(...)`, and
  `equ_binding(...)` return borrowed views.
- `equ_derive_solutions(...)` returns an owning
  `equation_solutions_t *`, released with `equ_solutions_free(...)`.
- Each solution borrowed from a solution set is itself an `equation_t` in
  isolated form, such as `x = 2` or `E = 2.2749...`.

The initial Ophelia runner can execute generated equation functions and their
`outputa(solve(equ(...)))` calls through this API. See
[Running Function cards](mars-lab.md#running-function-cards) for the supported
subset and its limitations.

## Parsing Model

Equation text accepts:

```text
lhs = rhs
{ lhs = rhs }
{ lhs = rhs | x = val, ...; [name] = val, ... }
```

The first form is shorthand handled directly by `equ_from_string(...)` and
`equ_from_text(...)`. For example:

```text
x + y = z
```

is equivalent to:

```text
{ x + y = z | x = ?, y = ?, z = ? }
```

MARS infers one shared binding table before parsing the two sides, so every
occurrence of a name resolves to the same expression leaf. Callers should pass
the bare equation unchanged; MARS Lab, scratch programs and other clients do not
need to add braces or binding declarations.

Calculus operators retain their expression-level scope within an equation.
Consequently, the `x` in `@S_0^1 f(x) dx` is local to the definite integral and
does not enter the equation's shared binding table. The completed indefinite
form `@S f(x) dx` remains a family in `x`, so `x` is included in that table.
An occurrence of `x` elsewhere on either side of the equation is free and is
therefore included normally.

The binding section is significant:

- variable bindings before `;` identify symbols that may be solved for
- constant bindings after `;` stay fixed during solving
- current variable values act as numeric starting points if symbolic isolation
  cannot finish cleanly

That means the equation text itself can express both intent and seed values.
Independent additive terms are moved across the equality before symbolic
isolation, including when a trigonometric function is written as part of a
residual equal to zero. Automatic numerical fallback for multiple variables
requires finite starting values for every variable. Without those seeds, an
unsolved implicit family remains undetermined rather than becoming one sampled
point; explicit numerical goal seeking remains available.

Additive ellipses use the same native series recogniser as `expr_t`; the
equation client does not expand them. MARS first tries exact geometric and
inverse-index-power models. For a general algebraic sequence it constructs the
Lagrange polynomial `P(k)` determined by the supplied coefficient terms,
checks the written final coefficient against `P(N)`, and replaces the sequence
with the exact sigma `Σ(k=1..N) P(k)` before solving. The derivation therefore
shows the inferred sigma step before its simplified finite sum. A series is
rejected when the visible terms and endpoint do not determine and verify one
model, rather than silently extrapolating an inconsistent pattern.

## Solving Model

Principal square roots can be isolated recursively. Squaring preserves nested
exponentials and polynomial subexpressions; a negative real target is proved
impossible instead of producing an extraneous root. An unknown target retains
the principal-root restriction as a native expression domain on the result.
Isolation also walks affine addition, subtraction, multiplication and division
around roots, exponentials, logarithms and `atanh`. It retains non-zero
denominators and principal-function ranges with the formula, so later parameter
bindings cannot silently introduce an invalid branch. A chain with more than one
dependent operand remains available to the other symbolic or numerical solvers.

Authored `where (...)` restrictions remain part of the equation during solving.
The solver substitutes each candidate into these restrictions, removes candidates
that violate them and retains conditions that depend on unset parameters.
For `gamma(f(x))` and `lgamma(f(x))`, an explicit condition proving `f(x) > 0`
selects the positive real domain. Both decreasing and increasing inverse branches
are then considered; additional bounds can exclude either branch. A target below
the positive minimum has no solutions in that domain. Unrestricted gamma equations
are not declared complete from these two branches: negative and complex branches
require further analysis.

This example needs no numerical starting value:

```c
#include "format-t.h"
#include "equation-t.h"

int main(void)
{
    num_set_default_prec_digits(64);
    equation_t *equation = equ_from_string("0.9 = gamma(x) where (x > 0)");
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    if (!solutions) {
        equ_free(equation);
        return 1;
    }
    for (size_t i = 0; i < equ_solutions_count(solutions); ++i) {
        const equation_t *solution = equ_solutions_at(solutions, i);
        number_t value = expr_eval(equ_rhs(solution));
        fmt_print("{solution:unbound}\nx = {value:0.0(15)}\n", FMT(solution), FMT(value));
        num_destroy(&value);
    }
    equ_solutions_free(solutions);
    equ_free(equation);
    return 0;
}
```

Output:

```text
x = Γ₋₁⁻¹(0.9)
x = 1.284206909411600
x = Γ₀⁻¹(0.9)
x = 1.649226502862134
```

Positive real constant bases other than one use the principal logarithmic inverse.
A proposed integer exponent is accepted only after exact exponentiation verifies
it; otherwise the logarithmic quotient is retained. Other complex logarithmic
branches are not enumerated by this principal inverse.

Negative and non-real constant bases use their principal complex logarithm while
retaining every exponential inverse branch. For `a^f(x) = b`, with finite non-zero
`a` and `b`, this gives `f(x) = (ln(b) + 2πin)/Log(a)`, where `n` is any integer.
The exponent is then isolated by the ordinary symbolic solver. Real and imaginary
unit-axis phases remain exact, so `i^x = 2` gives `x = 4n - 2i·ln(2)/π` instead of
one numerical root. A supplied starting value does not restrict this family.
The integer parameter is chosen to avoid the original binding names. A zero
target is proved impossible for these non-zero bases.

For example, this complete programme needs no starting value for `x`:

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "equation-t.h"

int main(void)
{
    equation_t *equation = equ_from_string("sqrt(7^x) = 49");
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    const equation_t *solution = equ_solutions_at(solutions, 0);
    int status = solution && fmt_print("{solution:unbound}\n", FMT(solution)) >= 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    equ_solutions_free(solutions);
    equ_free(equation);
    return status;
}
```

Output:

```text
x = 4
```

The same API returns a whole complex exponential family symbolically:

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "equation-t.h"

int main(void)
{
    equation_t *equation = equ_from_string("i^x = 2");
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    const equation_t *solution = equ_solutions_at(solutions, 0);
    int status = solution && fmt_print("{solution:unbound}\nn is any integer.\n", FMT(solution)) >= 0
                     ? EXIT_SUCCESS : EXIT_FAILURE;
    equ_solutions_free(solutions);
    equ_free(equation);
    return status;
}
```

Output:

```text
x = 4n - 2i·ln(2)/π
n is any integer.
```

Open consecutive power series with a symbolic exponent are recognised natively
and retained as sums with their convergence domain. Riemann or Hurwitz zeta
identities are used internally only where the real part of the zeta argument
exceeds one. Equating the full inverse-power series starting at one to zero
therefore has no solutions: zeta has no zeros in this convergence domain.
Neither its trivial nor its non-trivial continued zeros solve that series
equation. Analytic continuation requires an explicit zeta expression.

For an unseeded real affine equation in the Riemann zeta function, the numerical
fallback searches several starting points instead of returning the first root
it encounters. A zero target searches the critical strip up to imaginary
magnitude eighty, returning up to forty roots, and reports the negative even
integers as a separate trivial family. Zero searches first use the starting points


$\quad\begin{array}{l}\displaystyle s_n = \frac12 + i\,\frac{2\pi(n-11/8)}{W_0((n-11/8)/e)},\qquad n=1,2,\ldots,20.\end{array}$


Here `W0` is the principal Lambert W branch, including the negative argument for
the first estimate. These approximate heights come from inverting the smooth
zero-counting formula; they are starting values rather than solutions.
See [França and LeClair, section V](https://arxiv.org/html/1502.06003v1#S5).
Newton refinement remains complex and does not constrain the final real part to
one half. If fewer than forty roots are found, the bounded height grid remains
available as a fallback. A non-zero target searches real parts
between one and four, with imaginary magnitude at most fifty. Candidates are
refined at the requested precision,
checked against the original residual, deduplicated, and paired with verified
conjugates. The input bindings are restored afterwards. This bounded search
does not certify completeness or assume the Riemann hypothesis. Explicit
starting bindings retain the existing single-root behaviour. The Lambert W
estimates apply only when the affine equation has a zero zeta target; they are
not used for non-zero targets or for an uncontinued inverse-power series.

The complex zeta evaluator also extends its Euler–Maclaurin finite sum with
working precision, so the higher precision needed during Newton refinement
does not keep the former fixed summation length. Convergence checks and the
bounded correction count still apply; this is not an unlimited-precision guarantee.

`equ_search_zeta_zeros(equation, lower, upper, maximum, &limited)` searches a specified imaginary-height
window independently of the ordinary worksheet search. It returns an owned solution collection, released
with `equ_solutions_free`, using the current number precision and the native derivative. Bounds must be finite
real numbers within −10000 to 10000, with `lower < upper`; `maximum` is from one to 256. The optional `limited`
flag reports a root or candidate-budget limit. Unsupported equations return NULL with `ENOTSUP`; invalid
arguments use `EINVAL`, allocation failure `ENOMEM`, and cooperative cancellation `ECANCELED`.
Every returned root is checked against the original residual, without fixing its real part. Starting bindings
are restored. The search excludes the separate trivial real family and does not certify completeness.
It is useful for bounded interactive exploration at double or double-double-equivalent precision while
retaining a separately computed high-precision solution set.

`equ_search_zeta_trivial_zeros(equation, lower, upper, maximum, &limited)` enumerates the separate exact
negative-even real family within an inclusive real-coordinate window, using the same argument limits and
ownership rules. Results run from the greatest coordinate downwards. This uses direct integer enumeration,
with no Newton iteration or change to starting bindings. The optional flag reports additional trivial zeros
beyond the point budget. Unsupported equations, non-zero targets and uncontinued series return `ENOTSUP`;
an empty window does not imply the original equation has no other roots.

The Lab combines verified numerical conjugates into one `±` row in both the
Rendered TeX and Solutions cards. Inexact real and imaginary components round to the
selected significant-digit precision in both cards; extra solver working digits remain
internal. Exact fractions and symbolic constants retain their exact notation.
The native solution set still contains both
roots; pairing uses the numerical values, not their rounded display text.
Stored complex roots with exact rational real and imaginary components use `=`
in paired output and numerical evaluations; inexact components retain `≈`.
Exact algebraic conjugates are paired by their expression structure, retaining
surds and a shared denominator with an equality sign. Parameterised families
with structurally opposite terms also share a native `±` row: the common centre
appears first, cancelling terms are simplified, and any shared denominator and
integer branch condition are retained. The underlying branches remain separate;
numerical evaluations do not establish a symbolic pairing.
When all branches share an additive centre, native symmetry beautification puts
that centre first throughout the family, including a lone root beside a `±` pair.
This structural ordering applies to plain and TeX output without changing the roots.
Opposite branches with the same expression and exactly opposite real coefficients
also combine into one `±` row, including rational multiples of radicals. A zero
centre is omitted in both plain and TeX output; the solver still retains each
branch independently.
Exact decimal coefficients remain rational throughout symbolic solving. Paired roots share common scalar
denominators and retain useful factored centres. Plain paired output omits redundant
parentheses around a positive integer denominator, retaining them for compound denominators.
A quadratic with no linear term takes the square root of
the coefficient quotient directly, avoiding a redundant discriminant and preserving both complex branches.

The native search, family and interpretation notes are available through
`equ_solutions_search_note`, `equ_solutions_family_note` and
`equ_interpretation_note`; clients should display them alongside numerical
results. `equ_solutions_proven_empty` distinguishes a proved empty solution set
from a numerical search that did not find a root.
The Lab reports a proved empty solution set as **No solutions**. It does not
start a separate zeta solve or replace the authored equation.

There is one public solve entry point:

```c
equation_solutions_t *equ_derive_solutions(const equation_t *equation);
```

The solver works in two stages:

1. It tries symbolic isolation for each variable binding while treating the
   other variable bindings symbolically rather than as fixed numeric values.
2. If no concise symbolic solution can be derived, it falls back to numeric
   goal-seeking and uses the current variable binding values as the initial
   guess.

Expanded numeric-coefficient polynomials have no hard-coded maximum degree.
Above degree five, the solver repeatedly finds one real or complex root with
Newton iteration, removes its `(x - root)` factor by synthetic division, and
continues with the deflated polynomial until the quartic/cubic path can finish
the remaining roots. Odd-degree real-coefficient stages first use safeguarded
real Newton iteration for the real root guaranteed by odd degree.

Numerical iteration uses floating-point seeds at the greater of the working and
supplied seed precisions, avoiding unbounded rational intermediate values. The
original exact coefficients remain available for independent factor certification.

When the active polynomial has real coefficients, finding a non-real root
also supplies its complex conjugate. The solver returns both and divides by
their combined real factor
`x² - 2 Re(root)x + |root|²`. This reduces the degree by two after one Newton
search, preserves real coefficients for later stages, and avoids the numerical
drift caused by deflating the two roots independently.

For exact real-coefficient cubics with distinct roots, the solver attempts to
recover a rational root from its numerical candidates. Exact synthetic division
must leave a zero remainder before the factor is accepted. The remaining
quadratic is solved symbolically, preserving real or complex surds in the native
solution set, Lab cards and Ophelia RUN output. The bounded rational search may
miss large-denominator roots. When no rational factor is certified, exact real
coefficients use Cardano radicals instead. The cube-root branches are coupled
through their exact product, including when all three roots are real.
Authored real radical coefficients also retain their expression trees, including
supplied constant bindings. Their reduced cubic is constructed with exact algebra
before selecting and coupling the cube-root branches. Three-real-root solutions
use a real sine/cosine form when exact algebra certifies the reduced inverse-cosine angle
as a supported rational multiple of pi. The angle is divided by three symbolically;
unsupported angles retain conjugate cube roots. Symmetric roots remain paired during
compact presentation. Repeated roots are returned only once. Opaque floating-point coefficients
are never recognised as surds from their rounded digits; they and complex
coefficients retain the numerical fallback.

For example, entering:

~~~text
x^3 + x = 30
~~~

produces:

~~~text
x = 3
x = (-3 ± i·√(31))/2
~~~

For exact real-coefficient quartics, the solver also attempts to recover a
rational quadratic factor from a non-real root. A bounded continued-fraction
search proposes its coefficients; multiplying the proposed factors must reproduce
every original coefficient in exact arithmetic before they are accepted. The
quadratic solutions then retain their radicals in the native solution set,
including Ophelia RUN output. When no rational quadratic factor is certified,
non-degenerate exact real-coefficient quartics use Ferrari's formula with paired
cube-root branches. These solutions retain nested square and cube roots in the
native solution set, Lab cards and Ophelia RUN output; complex intermediate
radicals can occur even for real roots. Exact square denominators inside these
radicals are extracted before surrounding rational coefficients are combined,
so compact definitions do not retain cancellable factors inside their roots.
Where the cubic or quartic construction
proves that paired cube roots are complex conjugates, the native formula retains
that relationship explicitly. Their imaginary components then cancel during
numerical evaluation, rather than leaving round-off in real-root approximations.
No small-imaginary-component display cutoff is applied; genuinely complex roots
retain their imaginary parts. Degenerate cases keep the existing
biquadratic or repeated-root handling, and inexact or complex coefficients keep
the numerical fallback. Rounded root values are never promoted to exact surds.

For example, entering this equation in MARS Lab:

```text
x^4 + x^3 + 3x^2 + 4x + 6 = 0
```

produces these exact Solutions rows, with the same roots rendered in TeX:

```text
x = -1 ± i
x = (1 ± i·√(11))/2
```

The native solution set and RUN output contain the four individual roots.

For a quartic without those rational quadratic factors:

```text
6x^4 + x^3 + 3x^2 + 4x + 6 = 0
```

The output is four exact nested-radical roots. Equivalently, abbreviating repeated
radicals with `Q` and `u`, these roots are:

```text
Q = (-2538 + 3i·√(8056905))^(1/3)
u = √(8·(Q + 429/Q) - 47)
x = (-1 - u ± √(-u² - 141 + 2162/u))/24
x = (-1 + u ± √(-u² - 141 - 2162/u))/24
```

The cube root is the principal complex branch; native Expression output writes
it as `³√(...)`, omitting the parentheses for a single unadorned symbol. It does not denote
the full root family of an explicitly entered fractional power. The native solution trees retain
the full radicals. For lengthy finite solution sets, MARS Lab displays shared
exact definitions followed by paired root rows, instead of repeating the same
radicals. Its single-letter definition names are chosen automatically without
colliding with the solution coordinate or existing bindings. The `Q` and `u`
above are explanatory abbreviations, not fixed names required by the solver.
The Function card's algebraic Run Output uses the same compact native formatter,
placing the shared definitions after a binding bar in a single curly-braced
solution block. Ordinary numerical output and short exact solutions are unchanged.
The native formatter collects a shared reciprocal integer factor into a single
denominator for each root pair. When paired centres or square-root radicands
have a common additive part and opposite displacements, it presents the common
part first in both rows. Each row retains its own independent `±` choice.
TeX renders complex conjugation with an overbar; parseable text retains `conj`.
Equal-weight conjugate sums instead use a real-part projection, preserving
exact definitions without combining unequal coefficients.

Deflation is implemented as an iterative constant-stack loop, so increasing
the polynomial degree does not increase solver call-stack depth. Coefficient
storage is allocated from the detected degree rather than a fixed maximum.
Numerical roots are polished against the original polynomial, and repeated
roots are represented once. Complex starting seeds allow polynomials with no
real roots to return their complex solutions. As with any numerical root
finder, practical limits are available memory, requested precision, polynomial
conditioning, and Newton convergence rather than a fixed degree cutoff.

This lets equations stay symbolic when they can, while still supporting
seed-driven numeric cases.

## Example: Quadratic Solve

```c
#include <stdio.h>

#include "format-t.h"
#include "equation-t.h"
#include "number-t.h"

int main(void)
{
    size_t saved_digits = num_get_default_prec_digits();

    num_set_default_prec_digits(72u);

    equation_t *equation = equ_from_string("x^2 - x - 1 = 0");
    equation_solutions_t *solutions = equ_derive_solutions(equation);

    for (size_t i = 0; i < equ_solutions_count(solutions); ++i) {
        const equation_t *solution = equ_solutions_at(solutions, i);
        if (solution)
            fmt_print("solution[{i}] = {solution:unbound}\n", FMT(i), FMT(solution));
    }

    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_digits(saved_digits);
    return 0;
}
```

```text
solution[0] = x = (1 + √(5))/2
solution[1] = x = (1 - √(5))/2
```

## Example: Sextic Solve

The same API returns every real and complex root of a higher-degree
polynomial. Numerical roots are approximations: this example uses 72 working
digits and displays 50, leaving room for the solver's stopping and rounding effects.

```c
#include <stdio.h>

#include "format-t.h"
#include "equation-t.h"
#include "expression-t.h"
#include "number-t.h"

int main(void)
{
    size_t saved_digits = num_get_default_prec_digits();

    num_set_default_prec_digits(72u);

    equation_t *equation =
        equ_from_string("x^6 - 3x^5 + 2x^2 + x + 5 = 0");
    equation_solutions_t *solutions = equ_derive_solutions(equation);

    for (size_t i = 0; i < equ_solutions_count(solutions); ++i) {
        const equation_t *solution = equ_solutions_at(solutions, i);
        if (solution) {
            number_t root = expr_eval(equ_rhs(solution));
            fmt_print("solution[{i}] = x ≈ {root:.50n}\n", FMT(i), FMT(root));
            num_destroy(&root);
        }
    }

    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_digits(saved_digits);
    return 0;
}
```

```text
solution[0] = x ≈ 2.8758795928796525310433874450287532664314470090023
solution[1] = x ≈ 1.4830006030577365392586349995806631456920088239679
solution[2] = x ≈ 0.15252963061343576440287485153977672429251685791817 + 1.0197531742297246929794462458263028763323671163738i
solution[3] = x ≈ 0.15252963061343576440287485153977672429251685791817 - 1.0197531742297246929794462458263028763323671163738i
solution[4] = x ≈ -0.83196972858213029955388607384448493035424477440328 + 0.64072575400565770831228515420695900021422953245496i
solution[5] = x ≈ -0.83196972858213029955388607384448493035424477440328 - 0.64072575400565770831228515420695900021422953245496i
```

## Example: Kepler's Equation

Kepler's equation is a good example of why bindings belong in the equation
text:

```c
#include <stdio.h>

#include "format-t.h"
#include "equation-t.h"
#include "number-t.h"

int main(void)
{
    num_set_default_prec_digits(64);

    equation_t *kepler =
        equ_from_string("{ M = E - e*sin(E) | E = 1.5; M = 1.5, e = 0.0167 }");
    equation_solutions_t *solutions = equ_derive_solutions(kepler);
    const equation_t *first = equ_solutions_at(solutions, 0u);

    if (first)
        fmt_print("{first}\n", FMT(first));

    equ_solutions_free(solutions);
    equ_free(kepler);
    return 0;
}
```

```text
{ E = 1.5166755483294137023165701910365170583657197317537998778088997827671884494619019320765089129857646158810339559248499853988100044 | E = 1.5166755483294137023165701910365170583657197317537998778088997827671884494619019320765089129857646158810339559248499853988100044 }
```

Here:

- `E = 1.5` marks `E` as the variable to solve and supplies its initial guess
- `M = 1.5` and `e = 0.0167` are constant bindings

If a concise symbolic result is not available, those values are enough for the
numeric fallback to converge on the eccentric anomaly.

The call to `num_set_default_prec_digits(64)` sets the working precision to
about 64 significant decimal digits before the equation is parsed and solved.

## Output Forms

Summation and product indices are local to their terms, not equation unknowns.
This applies both to mathematical notation and to function-call notation,
including finite sums generated from ellipsis sequences. Bounds are parsed in
the surrounding scope, and a nested index may shadow an outer name without
replacing its binding.

- `equ_to_text(..., style_EXPRESSION)` produces a parseable wrapper form
- `equ_to_text(..., style_FUNCTION)` produces an equation-valued callable
  that preserves the left- and right-hand expressions, notes unbound variables
  with a Function-style line comment beginning with two backticks, then uses
  the compact `outputa(solve(equ(...))).` form to retain exact roots; `solve` is
  a function call, leaving the full stop for multiplication and statement
  termination. An explicit `output(...)` call instead evaluates roots numerically
  when possible.
- `equ_to_text(..., style_UNBOUND)` shows the plain equation body, using compact
  native notation when a solver supplies it (for example, defined spherical
  means instead of expanded angular integrals). This is display text, not a
  promise of parseable input; use `style_EXPRESSION` for that purpose.
- `equ_to_text(..., style_LATEX)` emits TeX-ready display text
- `equ_to_TeX_body_wrapped(...)` emits an owning aligned TeX body and honours
  native derivation metadata such as a finite sigma step retained while the
  solver uses its expanded value
- `equ_display_expanded(...)` builds a display equation whose polynomial sides
  are collected and written in descending powers of the selected variable.
  Coefficients retain exact symbolic constants, radicals and parameter bindings;
  display expansion does not replace them with numerical approximations.
- `equ_residual(...)` builds the simplified residual `lhs - rhs`
- `equ_print(...)` prints the `style_EXPRESSION` form to `stdout`

For display code, it is often useful to show the original input on one side and
derived solutions or residuals on the other.
Typed formatting supports whole-equation colours and independent constant/variable binding colours, for example
`{equation:[Gold][const Amber][var Cyan]expression}`. The same roles apply in Function and terminal TeX source
presentations. See the [colour conventions and runnable expression example](format.md#colours-on-native-presentations-and-bindings).

```c
#include "format-t.h"
#include "equation-t.h"

int main(void)
{
    equation_t *equation = equ_from_string("2*x + 3 = 7");
    if (equation)
        fmt_print("{equation:unbound}\n", FMT(equation));
    equ_free(equation);
    return 0;
}
```

```text
2x + 3 = 7
```

## API Reference

### `equ_deserialise()`

Creates or reconstructs the public value described by deserialise.

```c
equation_t *equ_deserialise(const void *data, size_t len, const string_t *type, const string_t *encoding);
```

### `equ_is_solved_for()`

Reports whether the condition described by is solved for holds.

```c
bool equ_is_solved_for(const equation_t *equation, const expr_t *wrt);
```

### `equ_printf()`

Deprecated: use `fmt_print()` with `FMT(equation)`. The retained compatibility
function still accepts its existing conversions; supported compilers emit a
migration warning. `equ_print()` forwards its default presentation to typed output.

Returns the public result described by printf.

```c
int equ_printf(const char *fmt, ...);
```

### `equ_serialize()`

Reports whether the condition described by serialize holds.

```c
bool equ_serialize(const equation_t *equation, string_t **out_type, string_t **out_encoding, void **out_data, size_t *out_len);
```

### `equ_sprintf()`

Returns the public result described by sprintf.

```c
int equ_sprintf(char *out, size_t out_size, const char *fmt, ...);
```

### `equ_sprintf_text()`

Returns the public result described by sprintf text.

```c
string_t *equ_sprintf_text(const char *fmt, ...);
```

### `equ_vsprintf_text()`

Returns the public result described by vsprintf text.

```c
string_t *equ_vsprintf_text(const char *fmt, va_list ap);
```

## Optional computation control

Equation solving inherits the optional scope established by `computation_run`.
Symbolic attempts, polynomial collection, root seeding, Newton refinement,
deflation and numerical goal seeking share the caller's allowance. A stopped
solve returns NULL, discards partial roots and restores binding values changed
by numerical solving. Context-aware solving shares the same scope.

Without a scope, the existing API and algorithm-specific limits are unchanged.
Stopping is cooperative, not a hard real-time guarantee. Work units mix nested
algorithm steps and are not a percentage or a count of input records; exact
counts may change with implementation. Progress observers run synchronously
and must not re-enter calculations. Check both the operation result and
`computation_status`; a false operation result with an active control is an
ordinary algorithm/input failure. See [computation_t](computation.md).

This deliberately small budget demonstrates stopping. Increase it, use a
timeout, or cancel the control from another thread for normal application use.

```c
#include <stdio.h>

#include "format-t.h"
#include "computation-t.h"
#include "equation-t.h"

typedef struct {
    equation_t *input;
    equation_solutions_t *result;
} job_t;

static bool calculate(void *argument)
{
    job_t *job = argument;
    job->result = equ_derive_solutions(job->input);
    return job->result != NULL;
}

int main(void)
{
    job_t job = {.input = equ_from_string("x^5 - x - 1 = 0")};
    if (!job.input)
        return 1;
    computation_options_t options = {.work_limit = 1};
    computation_t *control = computation_new(&options);
    bool ok = control && computation_run(control, calculate, &job);
    bool stopped = !ok && computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED;
    fmt_print("Stopped: {stopped:d}\n", FMT(stopped));
    equ_solutions_free(job.result);
    equ_free(job.input);
    computation_free(control);
    return stopped ? 0 : 1;
}
```

Output:

```text
Stopped: 1
```

## Example: explore further zeta zeros

This README example searches only heights 80 to 100, independently of any completed high-precision solve.
The returned collection owns its roots; no input binding is changed. The count is numerical evidence,
not a certificate of completeness. It then enumerates the exact trivial zeros between real coordinates
−10 and 0 directly, without a numerical search.

```c
#include <stdio.h>

#include "format-t.h"
#include "equation-t.h"

int main(void)
{
    num_set_default_prec_digits(31);
    equation_t *equation = equ_from_string("zeta(z)=0");
    number_t lower = num_create_from_long(80), upper = num_create_from_long(100);
    bool limited = false;
    equation_solutions_t *roots = equ_search_zeta_zeros(equation, lower, upper, 64, &limited);
    if (roots)
        fmt_print("Roots in [80, 100]: {solutions_count}; limited: {limited:d}\n",
            FMT(solutions_count, equ_solutions_count(roots)),
            FMT(limited));
    bool ok = roots && equ_solutions_count(roots) == 8 && !limited;
    equ_solutions_free(roots);
    num_destroy(&lower);
    num_destroy(&upper);
    lower = num_create_from_long(-10);
    upper = num_create_from_long(0);
    roots = equ_search_zeta_trivial_zeros(equation, lower, upper, 64, &limited);
    if (roots)
        fmt_print("Trivial zeros in [-10, 0]: {solutions_count}; limited: {limited:d}\n",
            FMT(solutions_count, equ_solutions_count(roots)),
            FMT(limited));
    ok = ok && roots && equ_solutions_count(roots) == 5 && !limited;
    equ_solutions_free(roots);
    num_destroy(&lower);
    num_destroy(&upper);
    equ_free(equation);
    return ok ? 0 : 1;
}
```

Output:

```text
Roots in [80, 100]: 8; limited: 0
Trivial zeros in [-10, 0]: 5; limited: 0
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

## Typed interpolation

Including `equation-t.h` enables `FMT(equation)` and `fmt_arg_equation()` for
mutable or const pointers. Bindings borrow the equation without evaluating it.
The default/`expression`, `function`, `unbound` and `latex` presentations delegate
to `equ_to_text()` with the corresponding native style. Precision and numeric
flags are rejected. Release the equation with `equ_free()` after formatting.
See the [runnable expression, equation and TeX example](format.md#expressions-equations-and-tex).
