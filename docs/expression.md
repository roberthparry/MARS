# `expr_t`

`expr_t` is a reference-counted expression DAG for differentiable values.

Use [`polynomial_t`](polynomial.md) when working directly with numerical
coefficients. `poly_from_expression()` captures a polynomial in a chosen
variable, and `poly_to_expression()` substitutes an expression for that
variable. Exact polynomial series recognition uses the same interpolation
and evaluation facilities. Symbolic coefficients continue to belong to
the expression module.

With `expression-t.h` included, the [format module](format.md) accepts `FMT(expression_pointer)` and selects the
native `expression`, `function`, `latex` or `unbound` renderer. It borrows the
expression and preserves its algebra and bindings without evaluating it.
Use `fmt_arg_expression()` for an explicit binding. No additional formatting
header or runtime registration is needed. Capturing allocates no memory;
the immutable module-owned adapter validates presentations and preserves native
rendering and borrowing rules.

## Result-display policy

Native operator descriptors advertise a result-display category independently of numeric storage.
Cosine and gamma advertise floating display; Fibonacci and partition advertise exact display.
Factorial is operand-dependent: its integer operation keeps whole-number output, while its gamma
extension uses floating display. Arithmetic and powers point to an explicit exact/floating operand
policy matrix. An integer-backed special value can therefore remain exact and immortal while
advertising floating display, as with `cos(0)`.

Evaluation and constant folding preserve these categories on returned `number_t` values. Inspect them
with `num_display_kind()` and `num_component_display()` as described in the
[number guide](number.md#result-display-categories). Mixed complex results retain independent component
categories; a floating imaginary component does not force an exact real fraction into floating storage.
These policies describe numerical result presentation and leave the underlying symbolic algebra unchanged.

An owning value returned by `expr_eval()` keeps the precision of that evaluation
when the default precision later changes. Re-evaluating the expression can produce
a new value at the new precision. Named constants in the expression itself retain
their identities. Symbolic rational integration preserves radical factors and live
parameters rather than replacing them with rounded decimal coefficients or copies
of their current bindings.
Expressions containing undefined numerical literals can reach a stable simplified
form while retaining the Number module's NaN comparison rules.

## Nearest-integer rounding

`round(x)` and the public constructor `expr_round(x)` round to the nearest
integer, with exact halves away from zero. Complex values are rounded in each
component. Expression, Function and TeX output retain the function name.

```text
round(2.49)
round(2.5)
round(-2.5)
```

Output, respectively:

```text
2
3
-3
```

As with `floor` and `ceil`, symbolic differentiation gives zero almost
everywhere; the derivative does not exist at half-integer jumps. For real
affine arguments, integration uses the continuous primitive
`u*round(u) - round(u)^2/2`, divided by the affine slope. Finite sums support
direct evaluation and symbolic upper bounds for small rational progressions;
unsupported symbolic cases retain the formal operation.

`roundn(x, n)` rounds to n decimal places; negative n rounds to tens, hundreds,
and so on. `rounds(x, n)` rounds to n significant decimal digits. Both use halves
away from zero and round complex components independently. Zero remains zero.
The constructors are `expr_roundn(x, n)` and `expr_rounds(x, n)`. All three output
styles retain these names. Decimal places must fit a signed C `int`; significant
digits must be a positive integer fitting `unsigned int`. Invalid counts evaluate
to NaN. Significant digits do not imply padded trailing zeroes in displayed values.

```text
roundn(1234.567,2)
roundn(1234,-2)
rounds(1234.567,2)
rounds(0.001234,2)
```

Output, respectively:

```text
1234.57
1200
1200
0.0012
```

For fixed valid counts, both functions have derivative zero almost everywhere;
they are not differentiable at their jumps. Differentiation with respect to a
varying digit count is undefined. Decimal-place rounding of an affine real
argument has a scaled nearest-integer primitive. Significant-digit rounding
retains a formal integral when no supported primitive exists. Finite sums can
evaluate either function directly; unsupported symbolic sums remain formal.

Native constant folding shares the number module's exact special-angle rules.
Built-in constants retain their original native immortal values through parsing
and evaluation; decimal conversion is reserved for numerical presentation.
For example, `sin(pi)` and `cos(pi/2)` simplify to `0`, while `sin(pi/2)` and
`tan(pi/4)` simplify to `1`. MARS Lab uses that same simplified expression for
Rendered TeX, Expression and Function, with the matching numerical Value.
A supplied variable binding remains a binding: `{sin(x)|x=pi}` retains `sin(x)`
in symbolic output and evaluates to `0` in its numerical value.

## Cooperative calculation control

For numerical curves, [`sampler_expression()`](sampler.md) evaluates private
graph and binding snapshots over a real interval; it never overwrites the source
variable's binding. [`plot_t`](plot.md) can render these samples directly as SVG.

Native plotting workers can additionally use the controlled internal
`expr_has_plot_form()` check before requesting a curve or surface. It distinguishes
supported numerical evaluation from plotting semantics without sampling or changing
bindings. Live ranked selections such as `zetainvn` remain numerically evaluable
but are not treated as continued curves, including when nested inside other
operations. Numerically bound variables remain variable; genuinely fixed ranked
values may be coefficients. Complex curves, piecewise functions and supported
numerical integrals retain their existing plotting support.

The controlled internal
`expr_real_sample_new()`, `expr_real_sample_eval()` and `expr_real_sample_free()`
interface. This bounded plan snapshots finite real constants and accepts up to
three double-precision coordinates. Addition, subtraction, multiplication,
division, negation, absolute value, squares, sine, cosine, tangent, cotangent,
secant, cosecant, exponential, natural
and common logarithms, and inverse cosine have guarded fast implementations.
General powers use the positive real branch; square, cube and general
real-order roots are also supported for positive radicands and non-zero orders.
Non-positive bases or radicands, non-real root orders,
unsupported operations, non-finite intermediates, large trig
arguments and excessive propagated round-off request ordinary native evaluation.
Coordinate conversion and operation round-off are included in the guards. These
are numerical heuristics, not certified interval arithmetic.
The controlled `expr_real_sample_estimate()` companion returns the propagated
absolute error so drawing callers can apply an explicit visual tolerance; the
strict guard in `expr_real_sample_eval()` is unchanged. Native Lab plotting uses
a relative guard of `1e-7`, substantially below its adaptive drawing tolerance,
and retains independent higher-precision validation probes.
Fixed finite sums compile their body once, with an additional private index
coordinate. Non-nested sums of up to 4096 terms are supported when their integer
bounds do not depend on the plotting coordinates and its indices lie between
−1048576 and 1048576. Each body has at most 256
instructions, and the whole plan has a 65536-operation work ceiling per point.
Pole guards and accumulated round-off still request ordinary evaluation when
the approximation is uncertain. Computation controls are checked between terms.
Plans are limited to 256 instructions and depth 64; they neither modify source
bindings nor change `expr_eval()` or worksheet precision. Rebuild a plan when
non-coordinate bindings change. This interface is not an installed public API.

The controlled `expr_finite_progression_sample_form()` interface supplies a linked
closed-form graph for finite sine, cosine, hyperbolic sine/cosine and exponential
progressions whose non-negative integer upper bound is independent of the plotted
coordinates. Native workers differentiate the authored sum and reduce each
derivative separately, retaining the authored sum as a fallback at removable
singularities. Polynomial weights through degree six are supported for these five
functions, including weights introduced by repeated differentiation. Their compact identities use a bounded
geometric-moment recurrence rather than expanding the individual terms. A linked
`expr_finite_progression_sample_guard()` detects cancellation near denominator
zeros so workers increase their working precision before accepting a value from
an ill-conditioned quotient. Actual denominator zeros still use the finite sum.
Coordinate-dependent or non-integer bounds retain ordinary summation semantics. This numerical sampling
choice does not change the authored expression or its worksheet bindings.

The same sampling interface recognises complete digamma integer-shift identities
for derivatives of finite arctangent progressions. It checks the whole expression,
then samples the equivalent rational summands. This preserves the finite value at
zero step and proves real output for a real affine step, without suppressing
imaginary components of other expressions. The controlled
`expr_finite_atan_derivative_sample_bounds()` interface centres an automatic
window at the zero of `a*x+b`, with radius `10/(n*abs(a))`, so a narrow central
peak is resolved. Explicit plotting limits remain unchanged. Recognition also
accepts reordered digamma terms and renamed coordinates.

Generated closed forms receive a final native simplification pass before they
are returned. It removes unit multipliers and folds exact arithmetic throughout
the formula. Weighted progression moments absorb an overall minus into their
numerator terms, preserving signs and linked parameter bindings. Expression,
Function and TeX output therefore describe the same simplified algebra.
Exact zero-argument identities are shared by regular circular, hyperbolic and
exponential functions, including removal of constant hyperbolic terms from these
generated numerators. Non-zero arguments stay symbolic, and bound parameter
values are preserved rather than substituted into the result.

Finite tangent, cotangent, secant and cosecant sums require different sampling
windows because their poles become denser as the upper bound grows. The controlled
`expr_finite_circular_progression_sample_bounds()` interface recognises a fixed
positive integer count and a real affine step `a*x+b`, returning a window centred
at `-b/a` with radius `pi/(4*n*abs(a))`. The companion
`expr_finite_circular_progression_sample_regular()` conservatively checks whether
an interval stays within the first pole-free phase neighbourhood. Native workers
can then use adaptive value sampling without repeatedly differentiating the sum.
Cotangent and cosecant intervals crossing zero phase keep their domain-gap and
derivative checks. Explicit plotting bounds are preserved. These interfaces read
parameter values without changing worksheet bindings and never evaluate the
individual unit-circle q-digamma terms. Recognition also accepts exact numerical
arguments such as `1001` in place of `1000 + 1` and equivalent Gaussian coefficients.
For wider intervals, `expr_finite_sum_sample_derivative()` differentiates each
summand while retaining the finite loop for guarded numerical tangent and
curvature evaluation. It does not replace the symbolic closed form displayed
in result cards.

The controlled `expr_finite_qdigamma_progression_derivative_form()` interface
differentiates all eight circular and hyperbolic quotient progressions into
evaluable `lambert_S` expressions. It does not leave unevaluated q-digamma base
partials. The upper bound must be independent of the differentiation coordinate;
other bounds retain ordinary differentiation rules. Individual q-digamma
partials use analytic Lambert series for `abs(q)<1`, reciprocal continuation for
`abs(q)>1`, and real-extension jets at `q=1`; they are not assigned arbitrary
values elsewhere on the unit circle.

### MARS-defined Lambert sum

For finite negative-integer-order sums with integer coordinate offsets, real phases
and amplitude `1`, `-1`, `i` or `-i`, odd negative orders are real and even negative
orders are purely imaginary. Native evaluation preserves this exact parity, so
the chain-rule factors yield real repeated trigonometric derivatives. These
derivatives retain the original progression's pole-aware plotting windows.
The same recognition applies when a derivative is entered as an expanded finite
sum, for example `sum(k,1,N,k*(tan(k*x)^2+1))`. It also recognises cotangent and the
hyperbolic counterparts, expanded derivative polynomials through order 32, and
polynomial index weights through degree 64. Coefficients are checked symbolically;
similar-looking polynomials with different constants or phases are not replaced.
The displayed identity for the first tangent derivative is

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{N}k\bigl(1+\tan^2(kx)\bigr)=-4\Lambda_{1,-1}^{[N]}\!\left(-1,e^{2ix},1\right).\end{array}$

General complex inputs retain both components; numerical closeness to the unit
circle alone does not justify projecting a value onto either axis.

`expr_lambert_S(a,q,z,r,s,N)` and the parser spellings `lambert_S`, `lambertS`,
`LambertS` and `Λ` construct the following explicitly defined function:

$\quad\begin{array}{l}\displaystyle \Lambda_{r,s}^{[N]}(a,q,z):=\sum_{n=0}^{N-1}(n+z)^r\operatorname{Li}_s\!\left(aq^{n+z}\right).\end{array}$

This is MARS's convention for a generalised Lambert sum, rather than a claim
that `lambert_S` is a standard special-function name. The six-argument form
uses a term count; omitting `N` selects infinity. The existing one-argument
`Λ(x)` triangle-wave alias remains available. Native TeX always uses capital
`Λ` and includes the defining equation once beneath the result, including in
MARS Lab. Expression and Function styles retain the parseable `lambert_S` name.
The complete formula, including its sign and any integration constant, appears
above the defining equation; the definition is never inserted between additive terms.

The numerical domains are integer `0 <= r <= 64`, integer `-32 <= s <= 32`,
and integer `0 <= N <= 100000` or positive infinity. Principal powers are used
with `q != 0`. Infinite sums require `abs(q)<1`; finite sections also support
the unit circle away from poles. Non-positive polylogarithm orders use rational
Eulerian polynomials. An absolute tail bound controls convergence, independently
of cancellation. Invalid parameters, poles or exhausted convergence limits
return NaN. This definition supplies no additional analytic continuation in `q`.

Non-positive orders use reusable native real and complex working values, with a direct real
double-double path for positive real bases. For weights zero and one and
orders from -4 through zero, sufficiently small decaying tails can be
interchanged with a power series whose finite or infinite geometric moments
are evaluated explicitly. An absolute remainder bound checks that shortcut;
other parameters retain direct summation. Finite sections with `q=1` and weight
zero or one reduce to one polylogarithm multiplied by `N` or `N*z+N*(N-1)/2`,
respectively. This also applies to positive polylogarithm orders and complex
coordinates, while retaining the original pole checks.

Finite complex-base sections of order -1 near the unit circle can instead
advance the reciprocal denominator by a second-order recurrence. It restarts
from the geometric argument every 32 terms and falls back to the direct
quotient near poles. It retains both complex components and the existing
working precision; proximity to the unit circle never implies a real-valued
projection. Working precision is local and never widens a borrowed input
between calls.

With fixed discrete parameters, analytic partials and the full chain rule give

$\quad\begin{array}{l}\displaystyle \partial_a\Lambda_{r,s}=a^{-1}\Lambda_{r,s-1},\qquad\partial_q\Lambda_{r,s}=q^{-1}\Lambda_{r+1,s-1},\qquad\partial_z\Lambda_{r,s}=r\Lambda_{r-1,s}+(\log q)\Lambda_{r,s-1}.\end{array}$

The first rule is written for `a != 0`; its removable limit must be taken at
zero. The term with `r-1` is omitted when `r=0`. Repeated derivatives use the
same index shifts, subject to the numerical parameter limits. Discrete indices
are not differentiation coordinates. For affine `z` with other arguments fixed,
the integration rule, divided by the affine slope, is

$\quad\begin{array}{l}\displaystyle \int\Lambda_{r,s}\,dz=\sum_{j=0}^{r}\frac{(-1)^j r!}{(r-j)!(\log q)^{j+1}}\Lambda_{r-j,s+j+1}.\end{array}$

At `q=1` this becomes `Λ(r+1,s)/(r+1)`. Ordinary outer sums retain their index
bindings and numerical evaluation. The [complete example](#lambert-sum-example)
evaluates a four-term finite section.

An exponential amplitude or base with a fixed non-zero slope `c` also has a
direct primitive, with every other argument independent of `x`:

$\quad\begin{array}{l}\displaystyle \int\Lambda_{r,s}^{[N]}(e^{cx+d},q,z)\,dx=c^{-1}\Lambda_{r,s+1}^{[N]}(e^{cx+d},q,z)+C.\end{array}$

$\quad\begin{array}{l}\displaystyle \int\Lambda_{r,s}^{[N]}(a,e^{cx+d},z)\,dx=c^{-1}\Lambda_{r-1,s+1}^{[N]}(a,e^{cx+d},z)+C\qquad(r\geq1).\end{array}$

The slope must currently simplify to a finite non-zero numerical constant.
These local rules respect the original principal-power branches and poles;
they do not replace `log(exp(u))` by `u` across a branch cut. Numerical
evaluation remains subject to the weight and order limits above. Supplying a
value for the variable, such as `x=1`, does not turn the symbolic integration
into an evaluation at that point.

### Growth windows and weighted progressions

Finite `sinh`, `cosh` and exponential progressions use the controlled
`expr_finite_growth_progression_sample_bounds()` interface. For a fixed positive
integer count `n` and real affine step `a*x+b`, it returns a window centred at
`-b/a` with radius `2/(n*abs(a))`. Each summand's real exponent then stays within
`[-2,2]`, avoiding automatic views dominated by exponential tails. The native
closed form still supplies the sampled values, with ordinary summation at
removable points. Explicit bounds and worksheet bindings remain unchanged.

An explicit common minus sign is displayed outside a summation in Expression,
Function and TeX output; indexed products retain signs inside their factors.
For example, the second derivative of a finite sine progression is
$-\sum_{k=1}^{n}k^2\sin(kx)$. Its native closed form is available to Lab
presentation and plotting. The public calculus API preserves the same finite-sum
semantics and live bindings:

```c
#include "format-t.h"
#include "expression-t.h"
#include "string-t.h"

int main(void)
{
    NUM_SCOPE(readme_numbers);

    expr_bindings_t *bindings = NULL;
    expr_t *sum = expr_from_string("{@Z_(k=1)^4 sin(kx) | x=pi/2}", &bindings);
    expr_t *x = expr_bindings_get(bindings, "x");
    expr_t *second = expr_create_2nd_deriv(sum, x, x);
    number_t value = expr_eval(second);
    fmt_print("Second derivative at x=pi/2: {value:g}\n", FMT(value, num_to_double(value)));
    num_destroy(&value);
    expr_free(second);
    expr_free(sum);
    expr_bindings_free(bindings);
    return 0;
}
```

Output:

```text
Second derivative at x=pi/2: 8
```

Use [`computation_run()`](computation.md#scoped-native-calculations) to place native
work under a shared cancellation flag, deadline and work allowance without changing
expression ownership. Evaluation, differentiation (including reverse derivatives),
simplification, beautification, integration dispatch and bounded sum/product loops
have checkpoints. Each node visit or iteration charges algorithm-specific work;
cached visits can still be charged. Progress stages use the `expression.*` prefix,
with unknown totals and periodic synchronous reports.

Always check the scope's return value and discard its outputs on false. Some legacy
symbolic calls return an unchanged or partial expression while unwinding; that is
not a successful mathematical result. Interrupted values and derivatives are not
published into their caches, so graphs remain reusable after the scope ends.
This does not make graphs thread-safe or make parsing, rendering, every symbolic
search loop or individual numerical primitives interruptible. Retain hard process
supervision where needed. The computation guide includes a tested recovery example.

Reciprocal circular and hyperbolic products with the same argument simplify in
either factor order, including signed factors. Simplification retains explicit
non-zero conditions for poles removed by cancellation; different arguments are
not cancelled. These native reductions also apply before symbolic integration
and differential-equation solving.

## Imaginary-axis presentation

For authored quantum notation, use the TeX module's [operator and Dirac input](TeX.md#quantum-operators-states-and-adjoints).
Its presentation reader accepts hats, the `_op` suffix, state products and adjoints while retaining operator order.
These are notation-only forms; the ordinary expression evaluator does not implement quantum operator algebra.

Native presentation reduces trigonometric and hyperbolic functions on the imaginary
axis using exact identities, removing zero real or imaginary terms before rendering.
Cartesian separation preserves this reduction for symbolic arguments as well as
constants, without reintroducing a zero summand. Unset scalar bindings display
as `?`, not `NAN`; an actual undefined numerical expression still displays as such.
For example, `sinh(ix)` produces `{ sin(x)·i | x = ? }` in Expression output;
the TeX body is the same formula without the binding section.

Compact algebraic quotients retain the entire numerator, including factored
products, before the division sign in native output and above a single TeX
fraction bar. Derivatives and integrals remain outside enclosing algebraic
fractions; lengthy sums may be separated for readability.
Proven rational powers simplify exactly when their integer roots are perfect:
`4^(3/2)` becomes `8`, `9^(3/2)` becomes `27`, and `(9/4)^(3/2)` becomes `27/8`.
Irrational roots retain their symbolic form, and a supplied variable binding does
not turn a symbolic power into a constant.
Multiplication places an algebraic coefficient before its coordinate, including sums of constant parameters:
the exponent of a linear ODE solution displays its characteristic rate before the time variable.
Constant radicals and quotients also stay beside the expressions they scale;
the sum-before-power preference does not move a constant sum ahead of its constant radical coefficient.
Native and TeX output share this factor order; no algebraic substitution is performed by this rule.

Numeric atoms share a lossless fraction-versus-decimal rule across Expression, Function and TeX output,
including both components of a complex number. Repeating rational values and compact familiar fractions
retain fractional notation. A terminating rational uses a decimal only when that spelling saves at least
two characters over its ordinary numerator/slash/denominator representation. The comparison considers the
complete reduced fraction and both fixed and scientific decimal spellings before allocating decimal padding.
Scientific notation is selected only when it also saves at least two characters over fixed notation; TeX
typesets it as a product with a power of ten and preserves the grouping of any enclosing power.
Every decimal digit is exact: display selection neither rounds the rational nor changes the stored value,
and a long numerical coefficient is never approximated by a nearby simple fraction. Rational exponents
still retain their mathematical role when root notation is appropriate.

Native applications can opt into bounded rendering of exceptionally large integer
atoms, as [MARS Lab](mars-lab.md#result-card-conventions) does. All output styles
then share the selected significant precision for those atoms, while the expression
graph, arithmetic and original input remain exact. Ordinary expression rendering
keeps its complete integer spelling unless that presentation scope is enabled.

Editable binding output retains authored decimal literals and symbolic arithmetic rather than replacing
them with an evaluated fraction or decimal approximation. Native applications can display these values
independently of numerical evaluation; this does not change their exact stored algebra.
Reusing an operand's decimal spelling requires exact real equality with the computed result. A nearby
complex value keeps its non-zero imaginary component, including components below binary64's exponent range.
Finite real decimal literals use the same exact reader as binding values, including scientific notation,
so symbolic coefficient arithmetic does not introduce repeating floating-point approximations. Extremely
large decimal exponents retain the number module's range handling instead of allocating unbounded integer padding.
Rational scales on algebraic quotients share one fraction bar; derivatives and integrals retain their separate notation.
Native polynomial solvers can recover authored radical coefficients from their preserved
binding expressions without converting rounded numerical values into exact constants.
Taylor equations retain exact fractional coefficients throughout their presentation,
so that `17/10` stays fractional in that series context even though an ordinary expression may display `1.7`.

Exact function endpoint identities also simplify composite constant arguments
that evaluate to real infinity. This includes scaled infinite arguments of
the error function and its complement. Variable bindings are not frozen to
infer the sign of a symbolic endpoint.

The same symbolic result supplies Expression, Function and TeX output; its numerical
evaluation retains the selected precision. Inverse identities preserve principal
branches and are not inferred from a variable's current numerical binding.
In particular, an unbound coefficient of `i` must not be assumed real when
expanding inverse functions: the formula must remain valid after a complex
binding is supplied. Where branch safety is unproved, the inverse call is retained.

The inverse tangent has poles at `i` and `-i`. These remain symbolic in the formula
rather than expanding into undefined Cartesian subexpressions. Numerical evaluation
retains the backend's signed imaginary-infinity convention at these poles; it is
not a finite principal value.

## Laplace transforms

Expression mode accepts the forward unilateral Laplace operator `@L`, its
canonical spelling `ℒ`, and the function spelling `laplace` (also `Laplace`). The source variable
defaults to the free variable `t` when present, otherwise it is inferred when
exactly one free variable is present. Other symbols remain parameters for the
transform without changing their binding kinds. An explicit source overrides
inference, and a distinct target can also be supplied. Multiple free variables
without `t` require an explicit source.

The Rendered TeX card presents evaluated transforms as identities, with the
calligraphic Laplace operator and source expression on the left and the
algebraic result with its convergence conditions on the right. The Expression
card retains that algebraic result; the Function card keeps executable calls
for the original transform and any nested calculus operations. Supplied constant
parameters are specialised consistently on both sides; unresolved transforms
remain a single unevaluated operator.

| Input | Algebraic result |
|---|---|
| `@L(t)` | $1/s^2,\quad \mathfrak{Re}(s)>0$ |
| `@L(J_0(t))` | $1/\sqrt{s^2+1},\quad \mathfrak{Re}(s)>0$ |
| `@L(sqrt(t))` | $\sqrt{\pi}/(2s^{3/2}),\quad \mathfrak{Re}(s)>0$ |
| `@L(cubrt(t))` | $\Gamma(4/3)/s^{4/3},\quad \mathfrak{Re}(s)>0$ |
| `@L(exp(-t))` | $1/(s+1),\quad \mathfrak{Re}(s)>-1$ |
| `@L(e^(a*t))` | $1/(s-a),\quad \mathfrak{Re}(s)>\mathfrak{Re}(a)$ |
| `@L(exp(a*t+b),t)` | $e^b/(s-a),\quad \mathfrak{Re}(s)>\mathfrak{Re}(a)$ |
| `@L(sin(t))` | $1/(s^2+1),\quad \mathfrak{Re}(s)>0$ |
| `@L(erf(t))` | $e^{s^2/4}\operatorname{erfc}(s/2)/s,\quad \mathfrak{Re}(s)>0$ |
| `@L(erf(t/(2a)))` | $a e^{a^2s^2}\operatorname{erfc}(s\sqrt{a^2})/(s\sqrt{a^2}),\quad \mathfrak{Re}(s)>0,\quad \mathfrak{Re}(a^2)>0$ |
| `@L(erfc(t))` | $(1-e^{s^2/4}\operatorname{erfc}(s/2))/s,\quad \mathfrak{Re}(s)>0$ |
| `@L(tsin(at))` | $2as/(s^2+a^2)^2,\quad \mathfrak{Re}(s)>\mathfrak{Re}(ai),\quad \mathfrak{Re}(s)>\mathfrak{Re}(-ai)$ |
| `@L(sinh(at))` | $a/(s^2-a^2),\quad \mathfrak{Re}(s)>\mathfrak{Re}(a),\quad \mathfrak{Re}(s)>\mathfrak{Re}(-a)$ |
| `@L(sinh(@omega*t))` | $\omega/(s^2-\omega^2),\quad \mathfrak{Re}(s)>\mathfrak{Re}(\omega),\quad \mathfrak{Re}(s)>\mathfrak{Re}(-\omega)$ |
| `@L(cosh(at))` | $s/(s^2-a^2),\quad \mathfrak{Re}(s)>\mathfrak{Re}(a),\quad \mathfrak{Re}(s)>\mathfrak{Re}(-a)$ |
| `@L(t,t,p)` | $1/p^2,\quad \mathfrak{Re}(p)>0$ |
| `@L(f(t))` | $\mathcal{L}_{t\to s}\{f(t)\}$ |
| `@L(t^n,t)` | $\Gamma(n+1)/s^{n+1},\quad \mathfrak{Re}(s)>0,\quad \mathfrak{Re}(n)>-1$ |
| `{@L(t^n) \| s=?; n=5}` | $120/s^6,\quad \mathfrak{Re}(s)>0$ |
| `{@L(sin^n(t)) \| s=1; n=5}` | $120/((s^2+25)(s^4+10s^2+9)),\quad \mathfrak{Re}(s)>0$; value $3/13$ |

The initial rule set covers constants, source powers with exponent real part greater than −1,
including square roots, cube roots, integer-order roots and their reciprocals.
Root notation uses the same rule as fractional powers. Half-integer gamma factors
remain exact multiples of $\sqrt{\pi}$; other non-integer gamma factors stay
symbolic. Fractional powers remain explicit when rewriting them as roots could
change the principal complex branch. The transform rules for integer-order roots
require a known integer greater than one; supplied constant order bindings are accepted.
The rules also cover
linear combinations and source-independent factors, symbolic affine
exponentials, sine and cosine with symbolic affine arguments, including complex
rates and offsets. Both `exp(...)` and powers of Euler's constant
are recognised. Exponential convergence uses the real part of the rate; negative
rates do not acquire an unnecessary restriction to positive target real parts.
For sine and cosine, both exponential components must converge:
$\mathfrak{Re}(s)>|\mathfrak{Im}(a)|$. This reduces to
$\mathfrak{Re}(s)>0$ for real frequencies.
Multiplication by a known positive integer power of the source variable uses
$\mathcal L\{t^m f(t)\}=(-1)^m F^{(m)}(s)$, retaining the original convergence
conditions. Orders up to 64 are expanded by repeated differentiation; unsupported
orders remain symbolic. Supplied constant integer orders are accepted.
Error functions and their complements accept affine arguments. With
$q=\sqrt{a^2}$ on the principal branch, the error-function transform is

$\quad\begin{array}{l}\displaystyle \mathcal L\{\operatorname{erf}(at+b)\} =\frac{\operatorname{erf}(b)+(a/q)e^{s^2/(4a^2)+sb/a} \operatorname{erfc}(s/(2q)+bq/a)}{s}.\end{array}$

The sufficient conditions are $\mathfrak{Re}(s)>0$ and
$\mathfrak{Re}(a^2)>0$; both signs of non-zero real rates are covered.
The complementary transform is one over the target variable minus this result.
A supplied zero rate is handled separately. The unshifted positive-rate formula
is [DLMF 7.14.2](https://dlmf.nist.gov/7.14.E2); the affine extension follows by
integration by parts and the Gaussian integral.
Reciprocal argument scales are cancelled before introducing square roots, so
divided arguments do not retain nested reciprocal powers. Principal square roots
remain explicit unless the parameter values justify further simplification;
$\sqrt{a^2}$ must not be replaced by $a$ for an unspecified parameter.
**Known numerical limitation:** the existing complex error-function evaluator
can return incorrect values. The symbolic transform is valid under its stated
conditions, but numerical validation currently covers real rates, offsets and
positive real target values only.
Hyperbolic sine and cosine also accept symbolic affine arguments, including complex
rates and offsets. Their two displayed half-plane conditions are equivalent to
$\mathfrak{Re}(s)>|\mathfrak{Re}(a)|$, so both exponential components
converge. These are sufficient conditions, retained even for degenerate zero rates.
Non-negative integer powers of sine/cosine with real numerical frequency and zero phase use an exact recurrence
through order 16 and a finite sum for larger or symbolic orders. There is no
order-16 support limit. Supplied constant exponents are resolved before choosing
the rule. A symbolic exponent retains the explicit condition that it is a
non-negative integer; negative, fractional and non-real values fail that condition.

For example, `@L(cos(t)^n,t)` gives the finite-sum result

$\quad\begin{array}{l}\displaystyle \frac{1}{2^n}\sum_{k=0}^{n}\binom{n}{k} \frac{s}{s^2+(n-2k)^2},\qquad \mathfrak{Re}(s)>0,\quad n\in\mathbb{Z}_{\ge0}.\end{array}$

Similarly, `@L(sin(t)^n,t)` gives

$\quad\begin{array}{l}\displaystyle \frac{1}{(2i)^n}\sum_{k=0}^{n}\frac{(-1)^k\binom{n}{k}}{s-i(n-2k)}, \qquad \mathfrak{Re}(s)>0,\quad n\in\mathbb{Z}_{\ge0}.\end{array}$

The renderer currently expresses the binomial coefficients using gamma functions.
Both sums are exact; their integer-order restrictions survive copying through the
parseable `n ∈ ℤ≥0` condition. The Function card checks reality,
non-negativity and integrality before evaluating the sum. Summation-index expressions
remain inside the sum rather than becoming outer function temporaries.
Unsupported expressions retain a symbolic transform. Unknown function calls
inside the operator are preserved as functions, not implicit multiplication.

Recognised transforms simplify to a native formula with convergence restrictions.
Both Laplace directions accept braces as well as parentheses. For example,
`@L{ln(t)}` gives

$\quad\begin{array}{l}\displaystyle \mathcal L_{t\to s}\{\ln(t)\}=-\frac{\gamma+\ln(s)}{s},\qquad \mathfrak{Re}(s)>0,\end{array}$

where $\gamma$ is the Euler–Mascheroni constant. At `s=1`, the value is
approximately `-0.5772156649015329`.
The inverse pair is also recognised: `@Linv{-(ln(s)+γ)/s}` returns `ln(t)`
for positive time. The Lab Function card retains the calculation as
`return inverselaplace(-(ln(s) + @eulermascheroni)/s, s, t).`;
direct Function-style rendering of the evaluated expression instead returns
`ln(t)`. More generally,
linear combinations of a logarithm and a constant divided by the source
variable are inverted algebraically.

Inverse Laplace transforms use `@Linv`, `ℒ⁻¹`, or `InverseLaplace`, with the
conventional source `s` and target `t`. An explicit source and target are accepted
in the same positions as for the forward operator. The inverse rules cover
linearity and partial fractions over products of linear and quadratic factors,
including repeated factors. Nested rational sums, products, quotients and integer
powers are first combined into a common fraction. Denominators retain their
authored factors; powers of the source variable can also be extracted from an
expanded polynomial. This is not a general high-degree polynomial factoriser.
These rules use the
causal unilateral convention: ordinary formulas describe the result for
positive time, not an arbitrary two-sided inverse.
Rational polynomial degree is limited to 16. Unproved symbolic pole separations,
quadratic frequencies that cannot be established as zero or non-zero, and
distributional inverses remain symbolic.

Copied forward formulas are also recognised for fractional powers, real causal
delays, Gaussian and error functions, normal densities and cumulative
distributions, exponential integrals, incomplete gamma functions, Bessel
functions of the first kind and order-zero second kind, the supported
hyperbolic and inverse-function pairs, staircases and Clausen functions.
The Gaussian recogniser also handles frequency shifts and polynomial factors
through degree two when their initial-value terms cancel. Special-function
recognition checks the complete spectral expression rather than identifying
a pair from a single function name. Parameter restrictions and principal-root
or logarithmic branch choices remain attached to the recovered formula.
This coverage does not imply that every algebraically equivalent rearrangement
or every product of supported functions can be recognised.

For example, a rational result copied from Equation mode can be inverted directly:

```text
@Linv{-5*(-s-10/s^2-3)/(s*(s+4)+5)}
```

Unbound expression output retains a named scalar variable even when it is the entire expression;
its supplied or unset binding is not substituted into the formula.

Unbound expression output:

```text
10t + exp(-2t)·(13·cos(t) + 11·sin(t)) - 8
```

For example, `@Linv((s-a)/((s-a)^2+1))` produces

$\quad\begin{array}{l}\displaystyle \mathcal{L}^{-1}_{s\to t}\left\{\frac{s-a}{(s-a)^2+1}\right\} = e^{at}\cos(t).\end{array}$

The Lab Function card retains
`return inverselaplace((s - a)/((s - a)^2 + 1), s, t).`,
and numerical bindings `a=2`, `t=0.5` give approximately `2.385516730959136`.
An unknown input such as `@Linv(F(s),s,x)` remains `ℒ⁻¹(F(s), s, x)`;
its Function representation is `inverselaplace(F(s), s, x)`.
Unsupported inverse transforms remain symbolic; this is not a numerical
Bromwich-integral implementation.

The exponential-shift rule also applies when the base transform is unknown.
For `@L(e^(at)f(t))`, Rendered TeX displays
$\mathcal L\{e^{at}f(t)\}(s)=F(s-a)$, with the local definition
$F(s):=\mathcal L\{f(t)\}(s)$ and the restriction
$s-a\in\operatorname{ROC}(F)$. Here ROC denotes the region of convergence;
no numerical bound is assumed for an unspecified function.
The corresponding unbound Expression output is `ℒ(f(t), t, s - a)`.
Direct Function-style rendering of that result uses `laplace(f(t), t, s - a)`;
the Lab Function card retains the authored calculation as
`return laplace(f(t).e^(a.t), t, s).`. Neither relies on an undefined global
function named `F`. These evaluated transform arguments are
accepted as input. Known base transforms are evaluated and their convergence
restrictions shifted with the formula.

TeX and Expression output display the evaluated formula. The Lab Function card
retains the requested calculus operations, including nested calls, to calculate
that same result when run. Direct `style_FUNCTION` rendering of an evaluated
expression instead represents its formula. Supplied constant parameters are
specialised consistently across these cards; free variables remain
symbolic even when they have numerical bindings. Conditions proved by the supplied
constants are removed. Expression and Function show readable, parseable conditions,
so restrictions survive copying a result back as input.
For example, `@L(t)` produces `1/s² where (Re(s) > 0)` in unbound Expression output.
The bound Expression card places conditions after the binding bar instead:
`{ 1/s² | s = ?; Re(s) > 0 }`. This form is also accepted as input.
Several conditions are separated by semicolons inside the `where` parentheses.
Real ordering conditions also accept `<`, `<=`, `>`, `>=`, `≤` and `≥` without
an explicit real-part projection. Both operands must be finite and real;
inclusive comparisons permit equality. Native expression, Function and TeX
output preserve these restrictions, including coefficient assumptions returned
by the [differential-equation parser](diffequation.md).
The Function card checks the restrictions before executing the calculation and
returns `@nan` otherwise. For `@L(t)`, its function body is:

```text
    if (realpart(s) > 0) {
        return laplace(t, t, s).
    } else {
        return @nan.
    }
```

With several conditions, all must hold; any formula temporaries are evaluated
only inside the successful branch. Non-finite input handling remains in the
native evaluator, rather than appearing as a displayed mathematical condition.
Unsupported transforms retain their original symbolic operation.
The [function-by-function coverage inventory](#laplace-function-coverage) distinguishes
implemented formulas, proven obstructions and well-defined cases still left symbolic.
Hyperbolic tangent, unlike tangent, has a supported digamma transform. For real
$c>0$ and $\mathfrak{Re}(s)>0$,

$\quad\begin{array}{l}\displaystyle \mathcal L\{\tanh(ct)\} =\frac1s-\frac{\psi(1+s/(4c))-\psi(1/2+s/(4c))}{2c}.\end{array}$

The native result uses the equivalent symmetric form
$[2\psi(z+1/2)-\psi(z)-\psi(z+1)]/(4c)$, where $z=s/(4c)$.
Applying the digamma recurrence before differentiation removes cancelling terms:

$\quad\begin{array}{l}\displaystyle \frac{d}{ds}\mathcal L\{\tanh(ct)\} =\frac{2\psi^{(1)}(z+1/2)-\psi^{(1)}(z)-\psi^{(1)}(z+1)}{16c^2}.\end{array}$

Negative real coefficients follow by oddness, and a zero coefficient gives
zero without a condition on `s`. With an unspecified coefficient the formula
uses $q=\sqrt{c^2}$ on the principal branch and retains
$\mathfrak{Re}(q)>0$; this also covers complex coefficients off the
imaginary axis without assuming $\sqrt{c^2}=c$. For example,
`{@L{tanh(c*t)} | s=2; c=1}` gives $\ln(2)-1/2$, approximately
`0.1931471805599453`. Non-zero imaginary coefficients are excluded by the
convergence guard, since the integrand then has real-axis poles.

Tangent transforms report convergence separately from the numeric Value card.
For example, `@L{tan(t)}` remains symbolic with an evaluation note explaining
that the ordinary Laplace transform does not exist because of poles on the
positive integration axis. With an unspecified coefficient, `@L{tan(c*t)}`
retains the operator and gives a conditional explanation; complex coefficients
are not classified as divergent by this test. `{@L{tan(c*t)} | c=0}` returns
`0`, even without a value for `s`.
Numerical evaluation requires a supplied target strictly inside that half-plane.
Symbolic powers retain the condition on the exponent, including in linear combinations;
numerical evaluation also checks this condition. For non-negative integer exponents,
the gamma factor equals the factorial. An explicit source, as in the power example,
avoids treating a free exponent as another transform variable.
This initial implementation requires one source variable; inferred
multidimensional transforms remain planned. Fourier operators are described below.
Targets that would capture an existing input parameter are rejected.

### Differentiating transform results

Differentiation of a Laplace, inverse Laplace, Fourier or inverse Fourier
transform first resolves any supported transform formula, then differentiates
that formula while retaining its domain conditions. Repeated and mixed
derivatives follow the same rule. Unresolved transforms retain formal
derivatives; an unavailable formula is not replaced by zero.

For example, at 32-digit precision, `{ Ds(@L{t}) | s=2 }` produces
`{ -2/s³ | s = 2; Re(s) > 0 }` in Expression and `-0.25` in Value and RUN.
The Function representation retains `derivative(laplace(t, t, s), s, 1)`
inside its convergence guard, so RUN still performs the requested operations.
The same behaviour applies when the transform contains a nested integral.

### Derivatives of unspecified functions

Prime notation and parenthesised derivative orders are accepted for unary
symbolic functions. In this notation, `f^(n)(t)` means the derivative of order
`n`, not the power `f(t)^n`. The derivative order must be a non-negative integer.
Small literal orders expand the initial-value terms; symbolic and larger orders
retain a finite sum. Supplied bindings do not replace the order in the symbolic cards.

Inside a forward transform, bare primes also establish a function of the source
variable: the default is `t`, or the explicitly supplied source when present.
All bare occurrences of that function name in the same operand are interpreted
consistently, even those preceding its first derivative. Scalar coefficients and
bare occurrences outside the transform retain their ordinary meanings. A bare name
without any derivative notation remains a scalar; it is not implicitly a function.

With $F(s)=\mathcal L\{f(t)\}(s)$, the rule is

$\quad\begin{array}{l}\displaystyle \mathcal L\{f^{(n)}(t)\}(s) =s^n F(s)-\sum_{k=0}^{n-1}s^{n-1-k}f^{(k)}(0^+).\end{array}$

This assumes the required derivatives, finite right-hand initial limits and
vanishing exponentially weighted boundary terms at infinity. No numerical
convergence half-plane is invented for an unspecified function. Initial values
written `f(0)`, `f'(0)`, and so on in the output denote those right-hand limits.
Order zero is the original transform, with no initial-value sum. Fractional
derivatives and derivatives evaluated at a nontrivial composed argument are not
covered by this rule.

Expanded initial-value terms are displayed in ascending powers of the transform
variable, after the leading transform term, including in multiline TeX output.

| Input | Unbound expression output |
| --- | --- |
| `@L{f'(t)}` | `s·ℒ(f(t), t, s) - f(0)` |
| `@L{f'}` | `s·ℒ(f(t), t, s) - f(0)` |
| `@L{f''(t)}` | `s²·ℒ(f(t), t, s) - f'(0) - f(0)·s` |
| `@L{f^(n)(t)}` | `s^n·ℒ(f(t), t, s) - Σ_(k=0)^(n - 1) f^(k)(0)·s^(n - 1 - k) where (n ∈ ℤ≥0)` |

### Laplace transforms of integrals

Inside a transform, an unspecified call such as `f(x)` remains a function in the
integrand; it is not interpreted as multiplication by a scalar `f`.
With $\widehat f(s)=\mathcal L\{f(t)\}(s)$, the zero-based integral transforms to $\widehat f(s)/s$.
An upper-only integral denotes a chosen primitive $G(t)$ and transforms to
$(\widehat f(s)+G(0^+))/s$, retaining its initial value as an upper-only integral at zero.
For a fixed non-zero lower bound $a$, the initial value is $\int_a^0 f(x)\,dx$.
In rendered TeX, a single upper-only initial-value integral is abbreviated as
$F(0)$, with $F'(x)=f(x)$ and a label defining $F$ as the chosen antiderivative.
In that display, $F$ does not denote the Laplace transform. The explicit integral
is retained in Expression and Function output. The abbreviation is not used when
the name $F$ is already present or when multiple initial-value integrals would
make its meaning ambiguous.
These identities apply where the transforms converge and the initial value is
finite; they do not assert a convergence half-plane for an unspecified function.
Integrating an evaluated transform with respect to its target variable retains
the transform's convergence restrictions on the antiderivative.

| Input | Unbound expression output |
| --- | --- |
| `@L{@S_0^t f(x) dx}` | `ℒ(f(t), t, s)/s` |
| `@L{@S^t f(x) dx}` | `1/s·(ℒ(f(t), t, s) + ∫^0 f(x)·dx)` |

An upper-only primitive retains the logarithm branch selected by native
integration. For `@L{@S^t 1/(1-x^2) dx}`, the chosen primitive is
`½·(ln(t+1)-ln(t-1))`, not a real-logarithm absolute-value replacement.
Its transform is

$\quad\begin{array}{l}\displaystyle \frac{e^s E_1(s)+e^{-s}\operatorname{Ei}(s)-i\pi(1-e^{-s})}{2s},\qquad \mathfrak{Re}(s)>0.\end{array}$

The logarithmic singularity at `t=1` is locally integrable. The imaginary term
retains the principal-logarithm value on `0<t<1`; this does not assert that a
definite integral through the original pole exists. At `s=1`, the value is
approximately `0.6467611227791301 - 0.9929326518994358i`.

The chosen primitive of `tan(t)` is `-ln(cos(t))`. Its Laplace transform is
supported for `Re(s)>0` using digamma functions, with the principal-logarithm
contribution from intervals where the cosine is negative. This is distinct
from transforming `-ln(abs(cos(t)))`, which omits that contribution. For example,
`{ @L{@S^t tan(x) dx} | s=pi }` produces approximately
`0.0390230861269195 - 0.00719151138794376i` in Value and RUN. The Function card
retains `laplace(integral(tan(x), x, t), t, s)` and its convergence guard.

### Laplace transforms of translated arbitrary functions

An unspecified function name, including `u`, remains arbitrary: it is not an
alias for the Heaviside unit step. For a real shift $a$, write
$U(s)=\mathcal L\{u(t)\}(s)$. The unilateral translation rule is

$\quad\begin{array}{l}\displaystyle \mathcal L\{u(t-a)\}(s) =e^{-as}\left[U(s)+\int_{-a}^{0}e^{-sx}u(x)\,dx\right].\end{array}$

The finite integral must exist, and the identity applies where the transforms
converge. Negative $a$ gives a time advance, with the same oriented-integral
formula. Symbolic shifts retain a real-parameter condition; literal complex
shifts are left unevaluated. No numerical convergence half-plane is inferred
for an unspecified function.

Multiplication by $t^n$, for integer $1\le n\le64$, applies
$(-1)^n d^n/ds^n$ to the transform. Derivatives involving unspecified transforms
are retained in compact form. The function being transformed must not itself
depend on the transform variable for this differentiation rule to apply.

| Input | Unbound expression output |
| --- | --- |
| `@L{u(t-1/4)}` | `exp(-¼s)·(ℒ(u(t), t, s) + ∫^0_-¼ u(t)·exp(-st)·dt)` |
| `@L{16t^2u(t-1/4)}` | `16·Dss(exp(-¼s)·(ℒ(u(t), t, s) + ∫^0_-¼ u(t)·exp(-st)·dt))` |

Here `Dss` means the second derivative with respect to $s$. Rendered TeX uses a
differential operator with its operand outside the fraction, keeping it full-sized.
Only an additional causal assumption, $u(x)=0$ for $x<0$, removes the history
integral for a non-negative delay. Such an assumption is not inferred from the
function's name. Without it, the second example is not the elementary
unit-step transform.

### Laplace function coverage

The [forward transform tables](design-notes/integral-transforms.md#implemented-forward-laplace-transforms)
give the corresponding formulas and convergence conditions.

Round-trip regression tests invert copied spectral formulas rather than relying
on cancellation of nested transform operators. They also reparse the recovered
Expression output, so a formatting error cannot silently change its meaning.
Recovery is on positive time for unilateral Laplace transforms and almost
everywhere for ordinary Fourier transforms; singular results are compared as
distributions. See [round-trip verification](design-notes/integral-transforms.md#round-trip-verification)
for the scope and limitations of these checks.

This inventory concerns the ordinary unilateral integral over real `t >= 0`.
A singularity is not automatically an obstruction: logarithmic singularities
are locally integrable, whereas a simple pole is not. Exponential damping
cannot repair a non-integrable finite singularity or super-exponential growth.
Distributional and principal-value transforms are separate operations and are
not silently substituted for the ordinary transform.

The inventory covers the mathematical constructors in `include/expression-t.h`.
Parser aliases share their underlying operation; they do not need separate
transform formulas. Structural operations such as differentiation, integration,
binding, serialisation and parsing are not scalar function families.

#### Supported families

Native domain simplification removes duplicate or weaker strict half-plane
conditions when finite numerical translations and the bound ordering prove the
implication. It retains the strongest condition regardless of input order;
unknown symbolic shifts and incomparable bounds retain their separate conditions.
Numerical bindings of free variables are not assumptions used for this proof.

Restrictions below are sufficient domains used by the implementation, not
claims that every listed domain is maximal. A scale described as *known* must
be a supplied constant, not a free variable which happens to have a value.
All three symbolic cards use the same native expression and conditions.

| Functions | Recognised forms and restrictions |
| --- | --- |
| `exp`, powers of `e` | Affine exponents with the shifted convergence half-plane; quadratic exponents `-a*t^2+b*t+d` when `Re(a)>0`, for every finite `s`. |
| `pow`, `pow_xp`, `sqrt`, `cubrt`, `root` | Source powers `t^v`, with `Re(v)>-1` and `Re(s)>0`; root spellings use the same rule. |
| `sin`, `cos`, `sinh`, `cosh` | Affine arguments; both component exponentials must converge. Small integer powers of hyperbolic functions are finite exponential sums. Integer circular powers use recurrences or finite sums. |
| `versin`, `vercos`, `coversin`, `covercos`, `haversin`, `havercos`, `hacoversin`, `hacovercos` | Reductions to sine, cosine and constants, with their convergence conditions. |
| `tanh`, `sech` | Digamma formulas for scaled arguments; branch-safe square-root scales retain sufficient conditions. |
| `log`, `ln`, `log10`, `lg` | Known real affine arguments with non-negative slope use exponential integrals, including negative offsets. A positive-slope zero crossing retains the principal logarithm's `+iπ` value on the negative-argument interval; its logarithmic singularity is integrable. Identically zero arguments remain unsupported. The sufficient convergence condition is `Re(s)>0`. |
| `abs`, `conj` | Homogeneous linear arguments; absolute values additionally cover known real affine arguments, including a zero crossing. |
| Logarithms of sine and cosine | Natural and common logarithms of homogeneous sine/cosine arguments, optionally inside `abs`, with known real non-zero rates. Digamma formulas retain the principal-logarithm contribution on negative lobes unless `abs` is present. The domain is `Re(s)>0`; shifted arguments and unknown or non-real rates remain symbolic. |
| `floor`, `ceil` | Homogeneous arguments with known real rates, including negative and zero rates. |
| `atan`, `acot` | Homogeneous arguments with known real rates, using exponential integrals and the native inverse-cotangent branch. |
| `asinh` | Homogeneous arguments with known real rates, using native order-zero Struve H and Bessel Y. |
| `acosh` | Homogeneous arguments with known real rates, including negative and zero rates; native Bessel K, Bessel I and Struve L retain the principal complex branch. |
| `asin`, `acos` | Homogeneous arguments with known real rates, including negative and zero rates; native Bessel I, Struve L and Bessel K retain MARS's complex real-cut values. Unspecified rates, non-real rates and shifted source arguments remain symbolic. |
| `atanh` | Homogeneous arguments with real rates, including symbolic rates guarded as real and non-zero; exponential integrals retain the native complex boundary value beyond the branch points. Zero rates give zero. |
| `erf`, `erfc` | Affine arguments; Gaussian decay conditions are retained for complex scales. |
| `normal_pdf`, `pdf` | Affine Gaussian density; quadratic decay gives an entire transform in `s`. |
| `normal_cdf`, `cdf` | Affine arguments via the complementary-error-function rule. |
| `normal_logpdf`, `logpdf` | Affine arguments reduce to a quadratic polynomial. |
| `Ei`, `E1` | Homogeneous arguments with supported rates; conservative right half-planes avoid removable quotient singularities at `s=0`. |
| `gammainc_lower`, `gammainc_upper`, `gammainc_P`, `gammainc_Q` | Source in the second argument, with `Re(shape)>0` and a supported positive scale. |
| `bessel_J` | Positive real scales and orders with `Re(order)>-1`; known negative integers use the exact order-reflection identity. The existing zero-order rule also supports complex scales with appropriate bounds. |
| `bessel_Y` | Order zero with positive real scale; its logarithmic origin is integrable. Higher orders are not inferred from this rule. |
| `clausen2`, `clausen` | Known integer orders 1–32 and non-zero known real scales; digamma and zeta formulas derived from the periodic Fourier series, with `Re(s)>0`. |

Linearity, source-independent factors, exponential frequency shifts and finite
integer powers of `t` multiplying a supported function reuse these formulas.
Constants, including zero, retain their existing transforms. This does not
mean that arbitrary compositions of supported functions are supported.

The `asinh` formula uses the native ordinary Struve and Bessel functions:

$\quad\begin{array}{l}\displaystyle \mathcal L\{\operatorname{asinh}(t)\}(s) =\frac{\pi}{2s}\left[\mathbf H_0(s)-Y_0(s)\right], \qquad \mathfrak{Re}(s)>0.\end{array}$

Both functions support complex numerical arguments, so targets in the right
half-plane can be evaluated within their documented numerical limits.
Function output uses `struveh(0,s)` and `bessely(0,s)`; Expression output
uses `𝐇₀(s)` and `Y₀(s)`. Independently copied spectra, including the older
expanded hypergeometric form, retain their inverse transform.

For the principal branch, the unilateral Laplace transform includes
`acosh(t)=i*acos(t)` on $0\le t<1$, not just the real tail above $t=1$:

$\quad\begin{array}{l}\displaystyle \mathcal L\{\operatorname{acosh}(t)\}(s) =\frac{K_0(s)}{s}+\frac{i\pi}{2s}\left[1-I_0(s)+\mathbf L_0(s)\right], \qquad \mathfrak{Re}(s)>0.\end{array}$

Here $\mathbf L_0$ is the native modified Struve function, written
`struvel(0,z)` in Function output. The native modified Bessel function
$I_0(z)$ is written `besseli(0,z)` in Function output.
Both representations preserve the same algebra and copied-expression inverses.
For example, `@L{acosh(t)}` has the following unbound Expression output:

```text
(K₀(s) + ½iπ·(1 - I₀(s) + 𝐋₀(s)))/s where (Re(s) > 0)
```

Real and complex targets in the stated half-plane are supported
by the numerical functions, subject to their existing precision and range limits.

For a known non-zero real rate $a$, put $q=|a|$ and $z=s/q$. The formula is

$\quad\begin{array}{l}\displaystyle \mathcal L\{\operatorname{acosh}(at)\}(s) =\frac{K_0(z)}{s} +\frac{i\pi}{2s}\left[1-\operatorname{sign}(a) \left(I_0(z)-\mathbf L_0(z)\right)\right], \qquad \mathfrak{Re}(s)>0.\end{array}$

A zero rate gives $i\pi/(2s)$ on the same half-plane. Unspecified rates,
non-real rates and shifted source arguments remain symbolic. Supplied constant
rates are specialised; numerical bindings on free variables are not.
The inverse recognises freshly parsed complete spectra, including scalar
multiples, constant offsets and exponential frequency shifts. Both
inverse-hyperbolic pairs verify their full forward formula before accepting a
match; a Bessel term without its companion is not sufficient.

The inverse-circular functions use the same native special functions:

$\quad\begin{array}{l}\displaystyle \mathcal L\{\operatorname{asin}(t)\}(s) =\frac{\pi}{2s}\left[I_0(s)-\mathbf L_0(s)\right]+\frac{iK_0(s)}{s}, \qquad \mathfrak{Re}(s)>0,\end{array}$

$\quad\begin{array}{l}\displaystyle \mathcal L\{\operatorname{acos}(t)\}(s) =\frac{\pi}{2s}\left[1-I_0(s)+\mathbf L_0(s)\right]-\frac{iK_0(s)}{s}, \qquad \mathfrak{Re}(s)>0.\end{array}$

These formulas retain MARS's real-cut values: for $t>1$,
$\operatorname{asin}(t)=\pi/2+i\operatorname{acosh}(t)$ and
$\operatorname{acos}(t)=-i\operatorname{acosh}(t)$.
For a known non-zero real rate $a$, replace each special-function argument by
$s/|a|$ and multiply $I_0-\mathbf L_0$ by $\operatorname{sign}(a)$;
the $K_0$ term keeps its sign. At zero rate, the sine pair is zero and the
cosine pair is $\pi/(2s)$. The same restrictions on unspecified rates,
non-real rates and shifted source arguments apply as for `acosh`.
Freshly parsed complete spectra invert to the corresponding circular function;
scalar multiples, constant offsets and exponential frequency shifts are supported.

Compositions `asin(sin(a*t+b))`, `acos(sin(a*t+b))`, `asin(cos(a*t+b))`
and `acos(cos(a*t+b))` also have ordinary unilateral transforms when `a` and `b`
are supplied finite real constants. Their periodic triangular folds are handled
by summing the alternating slope changes, with exact symbolic phases retained.
Negative rates, phase shifts across multiple periods and zero rates are supported.
Unspecified free parameters, complex coefficients and non-affine arguments retain
the formal transform; this rule does not introduce a general periodic-function solver.

For example, `@L{acos(sin(2-x))}` produces the closed form

$\quad\begin{array}{l}\displaystyle F(s)=\frac{d}{s}-\frac{1}{s^2}+\frac{2e^{-ds}}{s^2(1+e^{-\pi s})},\qquad d=2-\frac{\pi}{2},\qquad \operatorname{Re}(s)>0.\end{array}$

MARS may combine these terms into a single fraction. The formula can be plotted
for real `s > 0`; the defining transform diverges on the boundary and to its left.

`log` and `lg` are common-logarithm parser aliases; `ln` is the natural-logarithm
spelling. The C constructor `expr_log` denotes the natural logarithm.

#### Ordinary transforms that fail in the direct source argument

| Functions | Obstruction |
| --- | --- |
| `tan`, `sec`, `cosec`, `cot` | Real non-zero-rate arguments encounter poles on the integration axis. |
| `cosech`, `coth` | The unshifted function has a non-integrable origin; shifted cases require separate analysis. |
| `gamma` | Super-exponential growth and a pole at zero. |
| `digamma`, `trigamma`, `tetragamma`, `polygamma` | Non-integrable origin for the direct argument and admissible fixed derivative order. Translated functions can be integrable. |
| `zeta`, `zetap` | Pole at `t=1`. Source-independent parameters or other argument choices can change this conclusion. |

The native evaluation note diagnoses the direct cases it can prove. A
rejected parameter guard returns `@nan`; this is distinct from proving that
every possible parameter choice is divergent.

#### Well-defined or parameter-dependent cases still left symbolic

The following are audited gaps, not declarations of non-existence. Many have
ordinary transforms on suitable branches, but a correct closed form can need
additional special functions, parameter conditions or continuation machinery.

| Functions | Remaining issue |
| --- | --- |
| `round` | Nearest-integer staircases have ordinary transforms for real linear arguments, but no dedicated Laplace rule is implemented. |
| `roundn`, `rounds` | Decimal-place and significant-digit rounding have no dedicated Laplace rules; source-dependent transforms remain symbolic. |
| `asec`, `acosec`, `atan2` | Branch boundaries, multi-argument choices and integrable endpoint singularities need explicit treatment. The supported `asin` and `acos` pairs and their remaining argument restrictions are described above. |
| `asech`, `acosech`, `acoth` | Further inverse-hyperbolic transforms require special-function/branch formulas; real-domain and complex-domain interpretations differ. |
| `arcversin`, `arcvercos`, `arccoversin`, `arccovercos`, `archaversin`, `archavercos`, `archacoversin`, `archacovercos` | Reduce to inverse circular functions, so their branch restrictions carry over. |
| `hypot` | Polynomial reductions can work; the general transform needs further radical-function rules. |
| `lgamma` | Logarithmic origin and `t*log(t)` growth allow a transform, but no general closed form is implemented. |
| `lgammainv`, `lgammainv_m1`, `gammainv_m1`, `factorialinv`, `digammainv`, `trigammainv`, `tetragammainv` | No dedicated Laplace rules for the selected inverse branches. Their domains, endpoint behaviour and growth must be checked over the integration axis. |
| `Li` | Its logarithmic singularity at `t=1` is integrable; a closed-form rule is not implemented. |
| `invEi`, `invE1`, `invLi` | No dedicated Laplace rules for the selected exponential- and logarithmic-integral inverse branches. |
| `erfinv`, `erfcinv`, `gammainv` | The full positive axis can leave a real inverse's domain; complex branches need separate definitions and growth checks. |
| `normal_pdfinv`, `normal_logpdfinv`, `invsinc` | The selected real inverse domains do not cover the whole positive integration axis; unsupported transforms remain symbolic. |
| `lambert_w`, `lambert_Wn`, `lambert_W0`, `lambert_Wm1` | Branch-specific transforms are not currently represented in closed form. |
| `dilog`, `polylog1`, `polylog`, `legendre_chi` | Source on a branch cut needs explicit boundary-value conventions. Exponentially composed arguments are a separate potentially convergent family. |
| `diloginv`, `polylog1inv`, `clausen2inv` | No dedicated Laplace rules for the selected branches; inverse domains and any complex continuation require explicit treatment. |
| `qdigamma` | Depends on the base, poles and the source's position; a direct zero argument can be singular. |
| `lambert_S` | No dedicated Laplace transform rule. Growth, cuts and poles depend on the parameters and argument placement; unsupported cases retain their symbolic transform. |
| `zetah`, `zatahp` | Varying the order or the offset gives different convergence and pole conditions. |
| `zetainv`, `zetainvn`, `zetapinv`, `invzetah_s`, `invzetah_a` | No dedicated inverse-zeta Laplace rules. The selected argument and branch determine domains and endpoint behaviour. |
| `lerch_phi`, `lommel_S`, `appell_F1`, `appell_F2`, `appell_F3`, `appell_F4`, `lauricella_F`, `hypergeometric_pFq` | Parameter-dependent growth, cuts and singularities prevent a universal formula for arbitrary argument placement. |
| `beta`, `logbeta`, `beta_pdf`, `logbeta_pdf`, `binomial`, `harmonic_poly` | Parameter positions matter. Polynomial specialisations may reduce to existing rules. The current beta-density constructor is an analytic expression, not an automatically compactly supported density. |
| `chebyshev_Tn`, `chebyshev_Un`, `hermite_Hn` | Fixed non-negative integral degrees give polynomials with ordinary Laplace transforms. Direct named-polynomial Laplace rules are not yet implemented; their Fourier pairs are documented separately. |

The `causal_convolve` constructor implements the unilateral convolution theorem:
its transform is the product of the operands' transforms, combining known
convergence half-planes. The whole-line `convolve` constructor is distinct and
is not automatically treated as causal. See [Convolutions](#convolutions) for
the Fourier rules and the precise integration bounds.

#### Discrete operations

`factorial`, `fibonacci`, `partition`, `isqrt`, `gcd`, `lcm`, `mod`, `modinv`, `is_prime`,
`next_prime`, `prev_prime`, `bit_and`, `bit_or`, `bit_xor`, `bit_not`, `shl`,
`shr`, `factors`, `powmod`, `bit_length`, `set_bit`, `clear_bit`, `test_bit`,
`prove_prime`, `divmod` and `gcdext` do not acquire a continuous-time definition merely by
putting `t` in their argument. A specified step interpolation, analytic
continuation or impulse train would define a different transform problem.
Finite `new_finite_summation_range` and `new_finite_product_range` operations
can reduce algebraically, but no general infinite-transform interchange is
assumed.

#### Checked examples

These inputs have the following numerical Value-card outputs (rounded here).
They are exercised after the ordinary regression tests as README examples.

| Input | Output |
| --- | --- |
| `{@L(exp(-t^2)) \| s=0}` | `0.886226925452758` |
| `{@L(normal_pdf(t)) \| s=0}` | `0.5` |
| `{@L(floor(t)) \| s=1}` | `0.581976706869326` |
| `{@L(sech(t)) \| s=1}` | `0.693147180559945` |
| `{@L(E1(t)) \| s=1}` | `0.693147180559945` |
| `{@L(bessel_J(1,t)) \| s=1}` | `0.292893218813452` |
| `{@L(atanh(t)) \| s=1}` | `0.646761122779130 + 0.577863674895461i` |
| `{@L{acosh(t)} \| s=1}` | `0.421024438240708 + 0.697712084144029i` |
| `{@L{asin(t)} \| s=1}` | `0.873084242650868 + 0.421024438240708i` |
| `{@L{acos(t)} \| s=1}` | `0.697712084144029 - 0.421024438240708i` |

#### Formula references

Definitions and transform conventions follow [DLMF §1.14](https://dlmf.nist.gov/1.14).
Exponential-integral formulas can be checked against
[DLMF §6.14](https://dlmf.nist.gov/6.14); Bessel integral identities are collected
in [DLMF §10.22](https://dlmf.nist.gov/10.22). Incomplete-gamma formulas follow
by interchanging their defining integral with the Laplace integral on the
stated absolute-convergence domain. Gaussian formulas follow by completing
the square and analytic continuation within the stated decay domain.
The principal `acosh` formula follows by integration by parts, using the
modified-Bessel integrals in [DLMF §10.32](https://dlmf.nist.gov/10.32)
and modified-Struve integrals in [DLMF §11.5](https://dlmf.nist.gov/11.5).

## Fourier transforms

Expression mode supports native one-dimensional `@F` and `@Finv` operators,
also named `ℱ`/`Fourier` and `ℱ⁻¹`/`InverseFourier`. Parentheses and braces are
accepted. The non-unitary angular-frequency convention is

$\quad\begin{array}{l}\displaystyle \mathcal F\{f\}(\omega)=\int_{-\infty}^{\infty}f(t)e^{-i\omega t}\,dt, \qquad \mathcal F^{-1}\{G\}(t)=\frac{1}{2\pi}\int_{-\infty}^{\infty}G(\omega)e^{i\omega t}\,d\omega.\end{array}$

Both coordinates are real. Default coordinate pairs are `t`/`ω`, `x`/`k`,
`y`/`m` and `z`/`n`; inverse transforms reverse the pair. The three-argument
form takes the operand, bound source variable and free target expression.
Other source names, including bracketed multi-character variables, default to
`ω` for a forward transform and `t` for an inverse transform. An explicit target
overrides these defaults. Source coordinates are not exposed as Lab bindings;
the target must be distinct from the source and must not capture a parameter
already present in the operand. Ambiguous sources still require an explicit
source coordinate.

For example, `[time]` is one variable in:

```text
@F{gamma(a+i[time])}
```

Unbound expression output:

```text
2π·exp(aω - exp(ω)) where (ω ∈ ℝ; Re(a) > 0)
```

The current rules cover Gaussian, rectangular, triangular, normalised sinc,
two-sided exponential, fractional absolute-power, quadratic-reciprocal and hyperbolic-secant pairs, plus
one-sided exponentials with explicit step factors. Distributional rules cover
constants, impulses, harmonics, the unit step with its principal value,
derivatives and polynomial weighting. Linearity, real affine changes of a
unary function, exponential modulation, conjugation and duality also apply
to supported or unspecified functions. Known non-negative integral time powers
up to 32 generate frequency derivatives. Bare monomials also support symbolic
orders: $\mathcal F\{t^n\}=2\pi i^n\delta^{(n)}(\omega)$ for
$n\in\mathbb Z_{\ge0}$. Symbolic derivative orders retain their
non-negative-integer condition. `Derivative` (also `ordered_derivative`)
preserves an unspecified unary function or Dirac delta and its derivative order
separately; the derivative is taken with respect to that function's argument.
Other built-in functions continue to use ordinary derivative notation. Delta derivatives are
rendered as $\delta^{(n)}$ in TeX and remain distributional expressions. Their regular
restrictions evaluate to zero off the impulse support; no finite value is assigned on it.
These identities assume the relevant
ordinary transform or tempered-distribution interpretation exists; they are
not convergence proofs for arbitrary functions.

Affine periodic folds `acos(cos(a*x+b))`, `acos(sin(a*x+b))`,
`asin(cos(a*x+b))` and `asin(sin(a*x+b))` have exact forward impulse-series
spectra for known non-zero real rates and real phases. Their transforms are
tempered distributions, not ordinary convergent Fourier integrals.

For example, `@F{acos(sin(pi-x))}` gives the equivalent closed series

$\quad\begin{array}{l}\displaystyle \pi^2\delta(k)+4i\sum_{n=0}^{\infty}\frac{(-1)^n}{(2n+1)^2}\bigl[\delta(k-(2n+1))-\delta(k+(2n+1))\bigr],\qquad k\in\mathbb R.\end{array}$

Native output simplifies exact quarter-turn phases to real or imaginary
alternating coefficients; other phases retain equivalent complex exponentials.
MARS Lab plots real and imaginary impulse weights separately from the regular
part. Mixed spectra use thin dotted-tip stem lengths for weights, never finite delta values;
pure impulse spectra use equal-height thin stems with dotted tips and weight tooltips. Infinite series
plots currently show the first 100 terms of each sum as a finite
preview; the symbolic result retains the complete series. Delta derivatives,
non-affine supports and nonlinear products of distributions are not plotted by
this decomposition. They are rejected rather than passed to an ordinary
pointwise complex sampler. In particular, the amplitude view is unavailable
for distributions: impulse weights must not be confused with finite values.

Unsupported transforms remain symbolic with a native evaluation note.
This is **partial coverage**, not the entire reference table: multidimensional
transforms, circular-aperture disk transforms, chirps, impulse trains,
non-integral-order or second-kind Bessel transforms, general regularised powers
and complex-branch logarithmic families remain unsupported. See the
[coverage inventory](design-notes/integral-transforms.md#fourier-acceptance-criteria).

The native rules are grouped by shared implementation: `expr_fourier_hyperbolic.c`
contains hyperbolic powers, analytic-functional spectra, odd hyperbolic pairs and
beta-spectrum inverses; `expr_fourier_pairs.c` contains fractional absolute-power,
sign, arctangent, inverse hyperbolic sine, gamma and periodic principal-value pairs,
with shared exponential and reciprocal kernel matching. Branch-sensitive families
remain in `expr_fourier_branch.c`. The main
`expr_fourier.c` retains dispatch, general transform properties and normalisation.
Shared ownership, structural matching and domain-condition helpers live in
`expr_fourier_support.c`; the internal header keeps only declarations and trivial
inline construction wrappers.

### Fractional absolute powers

The native forward and inverse rules recognise absolute powers, including reciprocal
square roots written with `sqrt`, powers or modulus bars. The cosine Mellin integral gives

$\quad\begin{array}{l}\displaystyle \mathcal F_{t\to\omega}\{|t|^p\}=2\Gamma(p+1)\cos\!\left(\frac{\pi(p+1)}2\right)|\omega|^{-p-1},\qquad -1<\mathfrak{Re}(p)<0,\quad\omega\in\mathbb R\setminus\{0\}.\end{array}$

This is an oscillatory improper integral, not an absolutely convergent integral over
the whole line. Both the input and spectrum are locally integrable at zero in this
strip, so no principal-value or finite-part prescription is needed. The spectrum
has no finite pointwise value at zero. See [DLMF 5.9.6](https://dlmf.nist.gov/5.9.E6).

Scalar multiples and real-affine arguments `abs(a*t+b)^p` are supported with
real `a ≠ 0` and real `b`. Symbolic parameters retain these conditions and the
strip restrictions. Inverse transforms use the angular-frequency normalisation
`1/(2π)`. A copied spectrum's exclusion of its own integrable singularity does
not prevent inversion; unrelated source-domain restrictions remain in force.
This rule does not extend powers outside the strip by analytic continuation.

README examples (unbound Expression output):

| Input | Output |
| --- | --- |
| `@F{1/sqrt(\|t\|)}` | `√(2π/\|ω\|) where (ω ∈ ℝ; ω ≠ 0)` |
| `@Finv{sqrt(2*pi)/sqrt(\|ω\|)}` | `1/√(\|t\|) where (t ∈ ℝ; t ≠ 0)` |

### Sign function

`sgn(x)`, `sign(x)` and `signum(x)` name the sign function, with values
`-1`, `0` and `1` for negative, zero and positive arguments respectively.
Finite non-real arguments return `x/abs(x)`, a complex value of unit magnitude
with the same direction. Zero still gives zero. NaN and non-real infinities
give NaN. The native constructor is `expr_sgn(x)`;
Expression, Function and TeX output use the canonical name `sgn`.

On real arguments its symbolic derivative is the distribution `2δ(x)`, with the usual chain rule.
The complex direction function is not holomorphic and has no ordinary complex derivative.
Forward and reverse numerical differentiation give zero at finite real nonzero
arguments and `NAN` at the jump. Real-affine primitives use the absolute value,
retaining the real-variable domain. Finite sums with fixed integer bounds and
fixed real-affine arguments are counted directly, without visiting every term.
Unbounded sums retain the existing formal-sum behaviour rather than receiving
an assumed convergent value. General indefinite discrete antidifferences remain
formal; the closed-form counting rule requires finite integer bounds.

The angular-frequency Fourier pair has the numerical representative

$\quad\begin{array}{l}\displaystyle \mathcal F_{t\to\omega}\{\operatorname{sgn}(t)\}=-\frac{2i}{\omega},\qquad \omega\in\mathbb R,\quad\omega\ne0.\end{array}$

The full pair is distributional: reciprocal spectra use symmetric cancellation
at zero. The numerical domain condition alone is not a definition of that
extension; the native transform rule and evaluation note specify it. The inverse
recognises an independently entered or copied spectrum and returns `sgn(t)`,
including its zero value at the jump. Real nonzero affine scales and real shifts
are supported, with conditions retained for symbolic parameters. Ordinary Laplace
transforms also support fixed real-affine arguments on `Re(s)>0`.

README examples (numeric Value output where available; otherwise unbound Expression output):

| Input | Output |
| --- | --- |
| `sgn(-2)` | `-1` |
| `sgn(0)` | `0` |
| `@F{sgn(t)}` | `-2i/ω where (ω ∈ ℝ; ω ≠ 0)` |
| `InverseFourier(-2i/ω,ω,t)` | `sgn(t) where (t ∈ ℝ)` |
| `sum(k,-2,3,sgn(k))` | `1` |

### Logarithmic distributions

The absolute-value logarithm is supported in both Fourier directions, including
real non-zero affine scales and real translations. The shorthand `ln|x|` has the
same meaning as `ln(abs(x))`; absolute-value arguments without parentheses are
also accepted for other registered unary functions in expression syntax.

| Input | Output (real target coordinate) |
| --- | --- |
| `@F{ln\|x\|}` | $-\pi\bigl(1/\lvert k\rvert+2\gamma\delta(k)\bigr)\quad(1/\lvert k\rvert:\text{ finite part})$ |
| `@F{ln(\|x\|)}` | $-\pi\bigl(1/\lvert k\rvert+2\gamma\delta(k)\bigr)\quad(1/\lvert k\rvert:\text{ finite part})$ |
| `@F{ln(abs(x))}` | $-\pi\bigl(1/\lvert k\rvert+2\gamma\delta(k)\bigr)\quad(1/\lvert k\rvert:\text{ finite part})$ |
| `@Finv{-@pi*finite_part(1/abs(ω))-2*@pi*@eulermascheroni*delta(ω)}` | $\ln\lvert t\rvert$ |

`finite_part`, with alias `Fp` and public constructor `expr_finite_part`, denotes
a Hadamard finite-part distribution. For the reciprocal absolute value, MARS
uses a **unit cutoff**: for a Schwartz test function $\varphi$,

$\quad\begin{array}{l}\displaystyle \left\langle\operatorname{Fp}\!\left(\frac1{|k|}\right),\varphi\right\rangle =\int_{|k|<1}\frac{\varphi(k)-\varphi(0)}{|k|}\,dk +\int_{|k|\ge1}\frac{\varphi(k)}{|k|}\,dk.\end{array}$

This fixes the delta coefficient; changing the cutoff changes that coefficient.
The reciprocal-absolute-value pair is implemented in both directions. Other
finite-part operands are retained formally, without claiming transform support.
Derivatives and unresolved integrals retain their distributional form, and finite
sums retain the distribution terms. Numerical evaluation uses the ordinary
restriction away from singularities: an impulse contributes zero off its support,
and a principal-value or finite-part term evaluates its finite regular part.
At a singularity, or with required bindings unset, the Value card remains absent.
Distributional derivatives likewise evaluate their regular derivatives where these
can be established. Scalar and matrix distribution APIs are not provided.
The Expression, Function and TeX cards retain the distributional result, including
its impulse and regularisation terms, so numerical evaluation does not change its inverse.
An unqualified complex `ln(x)` is different and remains unsupported here.

### Hyperbolic powers and convergence

For real $a\ne0$ and $b$, let $q=\omega/a$ and $A_\pm=(-n\pm iq)/2$.
The principal-power convention gives

$\quad\begin{array}{l}\displaystyle \mathcal F\{\sinh^n(at+b)\}(\omega) =\frac{2^{-(n+1)}e^{ibq}}{|a|} \left[\mathrm B(A_+,n+1)+e^{i\pi n}\mathrm B(A_-,n+1)\right], \qquad -1<\mathfrak{Re}(n)<0.\end{array}$

The factor $e^{i\pi n}$ is the negative-half-line branch value; it must not be
discarded for fractional or complex powers. Replacing the input by
$|\sinh(at+b)|^n$ replaces this factor by one. For $\cosh^n(at+b)$, the bracket
becomes $\mathrm B(A_+,A_-)$ and the convergence condition is $\mathfrak{Re}(n)<0$.
These formulas follow from [Euler's beta integral](https://dlmf.nist.gov/5.12.E1);
the cosh pair also follows from [DLMF 5.12.7](https://dlmf.nist.gov/5.12.E7).
Inverse transforms reverse the sign of $q$ and include $1/(2\pi)$, without
conjugating the principal-power branch factor.

The reverse beta-spectrum pairs are recognised as well: copying either complete
spectrum above into `@Finv{...}` recovers its hyperbolic power, including the
real scale, translation and principal branch. This works with serialised algebra,
not just nested transform operators. The convergence conditions are retained;
changing a beta argument or relative coefficient does not trigger the pair.

Reciprocal forms and powers of `sech` and `cosech` are recognised too.
For $\operatorname{cosech}^p(u)$ the effective sinh exponent is $n=-p$, but
the branch factor is $e^{i\pi p}$, not $e^{-i\pi p}$.
Supplied constant parameters are substituted before selecting a formula:
zero exponent gives $2\pi\delta(\omega)$, and zero scale gives the transform
of a constant whenever the constant itself is defined.

Positive real part of the effective sinh/cosh exponent causes exponential
growth, so neither an ordinary nor a tempered-distribution Fourier transform
exists for real non-zero scale. Finite exponential sums have the separate
analytic-functional extension described below. Other proven growing cases return
`NAN` with an explicit non-existence diagnostic, rather than an unevaluated transform.
For sinh powers, $\mathfrak{Re}(n)\le-1$ instead gives a
non-integrable singularity. The exponent $-1$ has the separate symmetric
`csch` rule below; other principal-value or finite-part prescriptions are not
inferred by continuing the beta formula.
Unimplemented boundary cases with $\mathfrak{Re}(n)=0$ remain symbolic. Unknown parameters
retain the convergence conditions rather than being declared divergent.

| Input | Output |
| --- | --- |
| `{@F{sinh(t)^(-1/2)} \| ω=0}` | Approximately $3.708149354602744-3.708149354602744i$ |
| `@F{sinh(t)^2}` | $\frac{\pi}{2}[\delta(\omega+2i)+\delta(\omega-2i)-2\delta(\omega)]$, an analytic-functional spectrum with no pointwise value. |
| `@F{sinh(t)^(-1)}` | $-i\pi\tanh(\pi\omega/2)$, $\omega\in\mathbb R$. |
| `@Finv{(B(1/4+i*ω/2,1/2)-i*B(1/4-i*ω/2,1/2))/sqrt(2)}` | $\sinh(t)^{-1/2}$ on the principal branch, for real $t\ne0$. |

### Analytic-functional Fourier extension

Finite sums of affine exponentials can be transformed beyond the ordinary and
tempered-distribution Fourier domains. MARS represents evaluation at a complex
frequency with a separate expression node, `analytic_delta`, rendered with the
usual $\delta$ symbol. In this extended interpretation its definition is

$\quad\begin{array}{l}\displaystyle \langle\delta(\omega-z),\phi(\omega)\rangle=\phi(z), \qquad z\in\mathbb C,\quad\phi\in\mathcal H(\mathbb C),\end{array}$

where $\mathcal H(\mathbb C)$ is the space of entire functions. This is not a
Dirac delta evaluated at a complex number, nor a convergent integral over the
real line. The evaluation note explicitly identifies the extended interpretation.
The public constructor `expr_analytic_delta(argument)` retains its argument and
returns an owning expression, or `NULL` for a missing argument. Release the
result with `expr_free`. Function output uses the parser-supported
`analytic_delta` spelling.

| Input | Output |
| --- | --- |
| `@F{sinh(t)}` | $\pi[\delta(\omega+i)-\delta(\omega-i)]$, $\omega\in\mathbb R$. |
| `@Finv{@pi*(analytic_delta(ω+i)-analytic_delta(ω-i))}` | $\sinh(t)$, $t\in\mathbb R$. |

Inversion applies the functional to $e^{i\omega t}/(2\pi)$, giving
$(e^t-e^{-t})/2$. Both transform directions support affine `sinh` and `cosh`,
their non-negative integer powers through order 32, and equivalent negative
integer powers of the reciprocal functions. Non-real frequency shifts of affine
exponentials use the same representation. This does not analytically continue
the beta-function rules for fractional hyperbolic powers.

The implemented evaluation arguments must be monic affine expressions in the
transform variable; nonlinear arguments and implicit scaling of a complex
evaluation functional are not inferred. Symbolic differentiation and finite
sums preserve these nodes. No ordinary step-function primitive is assigned.
There is no corresponding numerical scalar or matrix function: an analytic
functional has no pointwise value, including away from its evaluation point.
The Value card therefore remains absent for its spectrum; the recovered input
function can be evaluated normally. Ordinary `delta` retains its existing real
distribution semantics.

### Odd hyperbolic Fourier pairs

The angular-frequency Fourier rules include the `tanh`–`csch` pair and the
`coth`–`coth` pair in both directions, including real translations and real
non-zero scales. `cosech`, reciprocal `sinh` and `tanh`, and equivalent
`sinh`/`cosh` quotients are accepted too. These are distributional transform
pairs: the transform operation uses symmetric cancellation at a `csch` or `coth` pole.
The displayed numerical representatives have mathematical domain conditions;
generated functions enforce those conditions with ordinary conditionals. No
finite numerical value is assigned to the singular frequency of the `tanh`
transform. Its inverse is `tanh(x)` on the whole real axis, including zero.
The `coth` spectrum and its inverse instead exclude zero on their respective
real axes; affine translations move the inverse's pole exclusion accordingly.

| Input | Output |
| --- | --- |
| `@F{tanh(x)}` | $-i\pi\operatorname{csch}(\pi k/2)$, $k\in\mathbb R$, $k\ne0$. |
| `@Finv{-i*@pi*csch(@pi*k/2)}` | $\tanh x$, $x\in\mathbb R$. |
| `@Finv{-i*@pi/sinh(@pi*k/2)}` | $\tanh x$, $x\in\mathbb R$. |
| `@F{coth(x)}` | $-i\pi\coth(\pi k/2)$, $k\in\mathbb R$, $k\ne0$. |
| `@Finv{-i*@pi*coth(@pi*k/2)}` | $\coth x$, $x\in\mathbb R$, $x\ne0$. |

The inverse recognises a newly parsed spectrum, including a copied full
Expression card with its bindings and conditions. It does not depend on a
nested forward-transform operator or retained transform history.

### Arctangent Fourier pair

The `atan` transform and its inverse use the same angular-frequency convention.
The spectrum is distributional, with symmetric cancellation at zero; its
numerical expression excludes zero. The inverse is defined for every real
argument, including zero. Domain conditions remain mathematical predicates and
are enforced by conditionals in Function output.

| Input | Output |
| --- | --- |
| `@F{atan(x)}` | $-i\pi e^{-|k|}/k$, $k\in\mathbb R$, $k\ne0$. |
| `@Finv{-i*@pi*exp(-abs(k))/k}` | $\arctan x$, $x\in\mathbb R$. |

Real non-zero affine scales and real translations are supported. The inverse
recognises independently entered spectra, including copied Expression cards
with their bindings and conditions, split exponential factors, and reciprocal
exponential notation. Exponentially damped reciprocal spectra may also carry
a real modulation. Increasing exponentials and unrelated pole exclusions are
not treated as this pair.

### Special-function spellings

The underscore spellings follow their mathematical letter case: `appell_F1`,
`bessel_I`, `bessel_J`, `bessel_K`, `bessel_Y`, `lambert_W0`, `lambert_Wm1`,
`lambert_Wn`, `lauricella_F`, `struve_H`, `struve_L` and `lommel_S`.
These work both in expressions and in binding values. Corresponding C APIs use
the same spelling after their module prefix. Established compact aliases such
as `besselj` and indexed mathematical output remain available.

`lommel_S` retains the existing small Lommel function $s_{\mu,\nu}(z)$;
the API spelling does not change it to the distinct capital Lommel function.

### Bessel Y function

`expr_bessel_Y(order, argument)` constructs the principal Bessel function
of the second kind. Besides `bessely`, `bessel_Y` and `BesselY`,
the parser accepts indexed `Y_n(z)` and the order-zero aliases `Y0(z)`,
`Y_0(z)` and `Y₀(z)`. Expression output uses `Y₀(z)` for order zero,
TeX uses $Y_0(z)$, and Function output calls `bessely(0,z)`.

Numerical real and complex orders and non-zero arguments use the principal
branch; order zero is singular at the origin. See the number and qcomplex guides for
precision, branch-cut and range limits. Fixed-order argument derivatives,
supported primitives and finite sums retain native function nodes.

README examples (Value-card outputs, rounded):

| Input | Output |
| --- | --- |
| `Y0(1)` | `0.088256964215677` |
| `{Dx(Y0(x)) \| x=1}` | `0.781212821300289` |

### Ordinary Struve function

`expr_struve_H(order, argument)` constructs the principal ordinary Struve
function $\mathbf H_\nu(z)$. The parser accepts `struve_H`, `struveh`,
`StruveH` and `𝐇` with two arguments, indexed `H_n(z)` and `𝐇_n(z)`,
and the order-zero aliases `H0(z)`, `H_0(z)`, `H₀(z)` and `𝐇₀(z)`.
The Hermite polynomial retains its distinct `ℋ` symbol.
Expression output uses `𝐇₀(z)` or a braced symbolic index; Function output
uses `struveh(n,z)`; TeX uses $\mathbf H_n(z)$.

The defining alternating reciprocal-gamma series preserves the principal
power branch, including exceptional negative half-integer orders.
Fixed-order derivatives, numerical-order affine primitives and finite sums
are supported. Varying-order derivatives and primitive parameter poles
retain their formal representation. See the numerical and matrix guides
for the corresponding APIs, branch conventions and numerical limits.
The definitions follow [DLMF §11.2](https://dlmf.nist.gov/11.2).

README examples (Value-card outputs, rounded):

| Input | Output |
| --- | --- |
| `H0(1)` | `0.568656627048288` |
| `{Dx(H0(x)) \| x=0}` | `0.636619772367581` |

### Modified Struve function

`expr_struve_L(order, argument)` constructs the principal modified Struve
function $\mathbf L_\nu(z)$. The parser accepts `struve_L`, `struvel`,
`StruveL` and `𝐋` with two arguments, indexed `L_n(z)` and `𝐋_n(z)`,
and the order-zero aliases `L0(z)`, `L_0(z)`, `L₀(z)` and `𝐋₀(z)`.
Expression output uses indexed Unicode notation such as `𝐋₀(z)` (or `𝐋_{n}(z)`
for a symbolic order), Function output uses
`struvel(n,z)`, and TeX uses $\mathbf L_n(z)$.

The numerical layers evaluate the defining reciprocal-gamma series on the
principal branch, including its exceptional negative half-integer orders.
Fixed-order argument derivatives use the Struve recurrences, including
$\mathbf L_0'(0)=2/\pi$. Order-dependent differentiation remains a formal
derivative. Affine primitives are available for numerical orders and non-zero
numerical slopes when the hypergeometric primitive has no parameter pole;
negative half-integers use a shifted series, while negative even integer
orders retain a formal integral. Finite sums use the usual native summation
machinery. See the numerical and matrix module guides for their API and limits.

README examples (Value-card outputs, rounded):

| Input | Output |
| --- | --- |
| `struve_L(0,1)` | `0.710243185937891` |
| `{Dx(L0(x)) \| x=0}` | `0.636619772367581` |

Definitions and recurrences follow [DLMF §11.2](https://dlmf.nist.gov/11.2)
and [DLMF §11.4](https://dlmf.nist.gov/11.4).

### Modified Bessel I function

`expr_bessel_I(order, argument)` constructs the principal modified Bessel
function $I_\nu(z)$. The parser accepts `bessel_I`, `besseli` and `BesselI`
with two arguments, indexed `I_n(z)`, and the order-zero aliases `I0(z)`,
`I_0(z)` and `I₀(z)`. Expression output uses `I₀(z)` for order zero and
`I_{n}(z)` for a symbolic order, Function
output uses `besseli(n,z)`, and TeX uses $I_n(z)$. The underscored spelling
`bessel_I` remains an accepted input alias.

Negative integer orders use $I_{-n}(z)=I_n(z)$. Fixed-order argument
derivatives and numerical-order affine primitives are supported, with formal
fallback for varying orders or singular primitive parameters. Finite sums
use the native summation machinery. Numerical branches, precision limits
and matrix functional calculus are described in the corresponding module guides.

README examples (Value-card outputs, rounded):

| Input | Output |
| --- | --- |
| `I0(1)` | `1.266065877752008` |
| `{Dx(I0(x)) \| x=0}` | `0` |

### Inverse hyperbolic sine Fourier pair

The `asinh` spectrum uses the modified Bessel function $K_0$. With the same
angular-frequency convention, the supported pair is:

| Input | Output |
| --- | --- |
| `@F{asinh(x)}` | $-2iK_0(|k|)/k$, $k\in\mathbb R$, $k\ne0$. |
| `@Finv{-2i*K0(abs(k))/k}` | $\operatorname{asinh}(x)$, $x\in\mathbb R$. |

Real non-zero affine scales and real translations work in both directions,
including independently copied spectra and their mathematical conditions.
The zero-frequency singularity is interpreted by symmetric cancellation;
the inverse is defined at zero, where it returns zero. The numerical spectrum
uses a non-zero frequency condition, emitted as a conditional in Function style.
This follows by differentiating `asinh` and applying the
[DLMF cosine-transform identity for K₀](https://dlmf.nist.gov/10.32.E6).

The public constructor `expr_bessel_K(order, argument)` retains both operands
and returns an owning expression, or `NULL` if either operand is missing.
Release the result with `expr_free`. Modified Bessel K accepts `besselk`,
`bessel_K` and `BesselK` with order and
argument; indexed `K_n` and `Kₙ` calls are also supported. `K0`, `K_0` and `K₀`
denote order zero. Expression output uses Unicode integer subscripts, such as
`K₀(z)`, consistently with `J₀(z)`, `Y₀(z)`, `I₀(z)` and `𝐋₀(z)`.
Other orders use parseable braced indices, for example `K_{n}(z)`.
Function output uses the registered `besselk` function,
and TeX uses the conventional indexed K. Numeric evaluation supports real and
complex orders and non-zero arguments on the principal branch, with guarded
series for magnitudes up to 1000. Outside this implemented numerical range it
returns `NAN`, rather than an unverified approximation. The qfloat interface
requires a positive argument. Argument derivatives, finite sums and
integer-order affine primitives for $|n|\le64$ are supported. Derivatives that
involve the order retain a formal derivative. Matrix evaluation uses spectral
functional calculus on diagonalisable numeric square matrices. See the
[number-layer API](number.md#modified-bessel-k),
[qfloat wrapper](qfloat.md#modified-bessel-k),
[qcomplex wrapper](qcomplex.md#modified-bessel-k) and
[matrix API](matrix.md#modified-bessel-k) for their numerical contracts.

### Inverse-function and gamma Fourier pairs

`atanh`, `asin`, `acos` and `acosh` support both Fourier directions, real non-zero affine
scales and real translations. Their whole-line transforms use MARS's complex
boundary values: `atanh` and `asin` have positive imaginary parts on both real
tails, `acos` equals π/2 minus `asin`, and `acosh(x)` equals `i*acos(x)` for real x.
The latter agrees with the upper-bank real-axis values of the
[principal inverse hyperbolic cosine](https://dlmf.nist.gov/4.37).
These are tempered-distribution pairs,
not absolutely convergent Fourier integrals.

For the following table, let

$\quad\begin{array}{l}\displaystyle G(k)=2\pi i\left[(\ln 2-\gamma)\delta(k) -J_0(k)\frac{\operatorname{step}(k)}{k}\right].\end{array}$

The displayed half-line quotient uses a unit-cutoff finite part at zero: when
integrating against a smooth test function, subtract its value at zero on the
interval (0, 1). The native engine retains this convention internally, and the
inverse recognises independently copied quotients with the same convention.
Thus the derivative is evaluated without discarding its zero-frequency
information. For a real affine scale a, the impulse correction becomes
ln(2|a|) − γ when the cutoff is expressed in k. The evaluation note explains
the convention; no English qualifications or `PV()` wrappers appear in the
mathematical cards. Merely imposing k ≠ 0 on the full spectrum would incorrectly
discard its impulse.

| Input | Output, for real k |
| --- | --- |
| `@F{atanh(x)}` | $i\pi^2\delta(k)-2\pi i\operatorname{step}(k)\operatorname{sinc}(k/\pi)$ |
| `@F{asin(x)}` | $G(k)$ |
| `@F{acos(x)}` | $\pi^2\delta(k)-G(k)$ |
| `@F{acosh(x)}` | $i\pi^2\delta(k)-iG(k)$ |

Copy each resulting Expression card into `InverseFourier(result,k,x)` to
recover, respectively, `atanh(x)` with x ∈ ℝ and 1 − x² ≠ 0, `asin(x)` with
x ∈ ℝ, `acos(x)` with x ∈ ℝ, and `acosh(x)` with x ∈ ℝ (including x = ±1).
The last pair uses the complex branch on x < 1, not a zero extension of the real-valued restriction.
The inverse recognises the actual formula,
including its delta coefficient, rather than requiring nested transform calls.
Adding a delta to the spectrum correctly adds 1/(2π) to the inverse.

The gamma function on a vertical line has an ordinary Fourier pair:

$\quad\begin{array}{l}\displaystyle \mathcal F\{\Gamma(a+ibx)\}(k) =\frac{2\pi}{|b|}\exp\bigl(ak/b-e^{k/b}\bigr), \qquad \mathfrak{Re}(a)>0,\quad b\in\mathbb R,\quad b\ne0.\end{array}$

| Input | Output |
| --- | --- |
| `@F{gamma(1+i*x)}` | $2\pi\exp(k-e^k)$, k ∈ ℝ |
| `@Finv{2*@pi*exp(k-exp(k))}` | $\Gamma(1+ix)$, x ∈ ℝ |

The shorthand `@F{gamma(x)}` selects the vertical-line interpretation explicitly
in its displayed operator: $\mathcal F_{\mathfrak{Im}(x)\to k}$.
The real coordinate is held fixed, with Re(x) > 0. This is the same family as
Γ(a + iy), with a = Re(x) and y = Im(x); it is not integration along the real axis.

| Input | Output |
| --- | --- |
| `@F{gamma(x)}` | $2\pi\exp(k\mathfrak{Re}(x)-e^k)$, k ∈ ℝ, Re(x) > 0 |
| `@Finv{2*@pi*exp(k*Re(x)-exp(k))}` | $\Gamma(x)$, Re(x) > 0 |

The explicit coordinate spelling `Fourier(gamma(x),Im(x),k)` gives the same
formula and conditions. Inversion of the copied spectrum infers Im(x) as its
target coordinate, so the retained real-coordinate parameter reconstructs the
original complex argument. Real affine gamma arguments also support explicit
vertical-line coordinates. `Re`/`Im`, `realpart`/`imagpart`, `real_part`/`imag_part`
and ℜ/ℑ are accepted coordinate spellings; Function style uses `realpart` and
`imagpart`. Bare `xi` remains the Greek letter ξ: write `x*i` for multiplication
by the imaginary unit.

In contrast, the explicit real-axis request `Fourier(gamma(x),x,k)` returns `NAN` with a non-existence diagnostic:
super-exponential growth on the positive real axis prevents an ordinary or
tempered-distribution Fourier transform. Excluding the gamma poles cannot cure
that growth. This diagnostic also covers real non-zero affine gamma arguments
when the integration coordinate is on the real axis.
No analytic continuation into a different transform framework is implied.

For the real-axis Fourier transform of the Riemann zeta function, the native
evaluation note identifies both the pole at argument one and factorial-scale
growth towards negative real arguments. A principal value at the pole does not
resolve the growing tail. The result remains symbolic, without silently choosing
a regularisation or replacing the request with a vertical-line transform.
This diagnostic also covers finite, real, non-zero affine argument rates with
finite real offsets. It is not applied to complex arguments, nonlinear arguments,
constant arguments. Existing scaling rules may first reduce a symbolic affine
argument to the direct case while retaining their real, non-zero parameter conditions.

### Vertical-line zeta Fourier spectrum

The absolutely convergent Dirichlet series gives the native distributional pair

| Input | Output |
| --- | --- |
| `@F{zeta(sigma+it)}` | $2\pi\displaystyle\sum_{n=1}^{\infty} n^{-\sigma}\delta(\omega+\ln n)$, $\omega\in\mathbb R$, $\operatorname{Re}(\sigma)>1$ |

For real sigma the condition is simply sigma greater than one. MARS retains the
condition for symbolic parameters, and supports finite complex offsets in this
half-plane and non-zero real scaling of the imaginary coordinate. The inverse
recognises the copied spectrum, including its normalisation and convergence
condition. Finite sums and sums with different starting indices are not replaced
by the full zeta function. This rule makes no claim about other convergence strips.
The Lab can show a 100-term impulse preview when the weights are numerically
specified; it does not assign finite point values to Dirac impulses.
Unset parameters produce a request for numerical values satisfying the displayed
conditions, rather than an automatic-range error. An impulse preview offers only
horizontal-range controls, not surface or camera controls. Pure impulse spectra
use equal-height thin stems with dotted tips and no explanatory caption; hover
titles retain the numerical coordinates and weights. No vertical scale is shown.
Automatic bounds fit the preview and include zero, so a wholly non-positive
spectrum places zero at the right edge. Horizontal range zoom remains available.

Symbolic complex shifts, including imaginary quotients, are displayed centre-first,
with the imaginary unit before the displacement, consistently in Expression,
Function and TeX output. Native result beautification prefers a non-negated leading
addend where possible; a recognised shared centre takes precedence, including a
negative centre. These are general presentation rules, not changes to the algebra
or special cases for a particular function.

### Periodic functions with real poles

The Fourier transforms of `tan` and `cot` use symmetric Cauchy principal values
at their periodic poles. These are tempered-distribution identities, not
ordinary Fourier integrals. With the negative-exponential Fourier kernel,

$\quad\begin{array}{l}\displaystyle \mathcal F\{\tan x\}(k) =2\pi i\sum_{n=1}^{\infty}(-1)^n [\delta(k-2n)-\delta(k+2n)],\end{array}$

$\quad\begin{array}{l}\displaystyle \mathcal F\{\cot x\}(k) =-2\pi i\sum_{n=1}^{\infty} [\delta(k-2n)-\delta(k+2n)].\end{array}$

Both directions recognise the actual impulse series, including a renamed bound
index, real non-zero scaling and real translation. Inversion returns the original
trigonometric function on its ordinary real domain: $\cos x\ne0$ for
$\tan x$, and $\sin x\ne0$ for $\cot x$. These are mathematical predicates,
not prose qualifications. Generated functions enforce the same conditions and
can be evaluated away from the poles. The transform's singular-integral
interpretation belongs to the transform operation, not the returned numerical
value. Finite truncations or altered
relative impulse weights are not mistaken for the infinite-series pair.

| Input | Output |
| --- | --- |
| `@F{tan(x)}` | $2\pi i\sum_{n=1}^{\infty}(-1)^n[\delta(k-2n)-\delta(k+2n)]$, with real $k$ and a principal-value evaluation note. |
| Copy that spectrum into `InverseFourier(spectrum,k,x)` | $\tan x$, with $x\in\mathbb R$ and $\cos x\ne0$. |

### Indexed Bessel transforms

`J_n(x)` denotes `BesselJ(n,x)`, and `Y_n(x)` denotes `BesselY(n,x)`.
Numeric ASCII and Unicode subscripts and braced order expressions are accepted.
The Fourier rule currently covers **integer-order first-kind** Bessel functions,
including negative orders and real non-zero affine scales and translations.
The indexed notation does not imply Fourier support for second-kind Bessel functions.

For $n\in\mathbb Z$, the angular-frequency transform is

$\quad\begin{array}{l}\displaystyle \mathcal F_{x\to k}\{J_n(x)\}= \begin{cases} 2(-i)^n T_{|n|}(k)/\sqrt{1-k^2},&|k|<1,\\ 0,&|k|>1. \end{cases}\end{array}$

The inverse transform of $J_n(\omega)$ has the same compact support in $t$,
with coefficient $i^n/\pi$ instead of $2(-i)^n$. These rules follow from
[Bessel's integral representation](https://dlmf.nist.gov/10.9.E2).
The independently entered compact spectrum also has a Bessel transform;
its inverse is recognised without requiring a nested transform expression.
Native output represents the support with `rect` and excludes the singular
edges: no finite pointwise value is assigned at $k=\pm1$. Symbolic orders retain
the equivalent conditions $n\in\mathbb R$ and $|n|\in\mathbb Z_{\ge0}$.
The default pair is `x` to `k`; supply the third transform argument to use `ω` instead.

README examples (Value-card output):

| Input | Output |
| --- | --- |
| `{@F{J_n(x)} \| k=0; n=0}` | `2` |
| `{@F{J_n(x)} \| k=2; n=3}` | `0` |
| `{@F(J_n(x),x,ω) \| ω=0; n=0}` | `2` |

### Chebyshev and Hermite polynomials

The names distinguish the existing harmonic polynomial from Hermite:

| Input name | Mathematical notation | Convention | Other spellings |
| :--- | :---: | :--- | :--- |
| `chebyshev_Tn(n,x)` | $T_n(x)$ | Chebyshev, first kind; $T_0=1$, $T_1=x$ | `Tn`, `ChebyshevT`, indexed `T_n(x)` |
| `chebyshev_Un(n,x)` | $U_n(x)$ | Chebyshev, second kind; $U_0=1$, $U_1=2x$ | `Un`, `ChebyshevU`, indexed `U_n(x)` |
| `hermite_Hn(n,x)` | $\mathcal H_n(x)$ | Physicists' Hermite; $\mathcal H_0=1$, $\mathcal H_1=2x$ | `ℋ`, `HermiteH`, indexed `ℋ_n(x)` |
| `Hn(n,x)` | $H_n(x)$ | Existing harmonic polynomial; unchanged | `harmonic_poly`, `harmonicpoly` |

The three orthogonal-polynomial families use non-negative integral degrees.
Real and complex arguments are evaluated by polynomial recurrence, without
inverse-trigonometric branch choices. The number backend retains its working
precision and exact arithmetic; matrix APIs evaluate matrix polynomials, not
entrywise values. C constructors use the names `expr_chebyshev_Tn`,
`expr_chebyshev_Un` and `expr_hermite_Hn`.

Differentiation uses $T_n'=nU_{n-1}$ and
$\mathcal H_n'=2n\mathcal H_{n-1}$. Second-kind derivatives use polynomial
expansion or a finite sum, retaining regular values at both endpoints.
Hermite and second-kind Chebyshev primitives support symbolic degree and
affine arguments. First-kind primitives currently expand literal degrees
through 64; larger or symbolic degrees may remain formal. Finite sums support
all three families through the ordinary bounded-sum evaluator.
The recurrences and calculus conventions follow
[DLMF §18.9](https://dlmf.nist.gov/18.9).

README examples (Value-card output):

| Input | Output |
| :--- | ---: |
| `chebyshev_Tn(3,2)` | `26` |
| `chebyshev_Un(3,2)` | `56` |
| `hermite_Hn(3,2)` | `40` |
| `sum(k,0,3,Tn(k,2))` | `36` |
| `sum(k,0,3,ℋ(k,2))` | `59` |

The Hermite–Gaussian Fourier rule and its inverse apply to symbolic
non-negative integral degree and real non-zero affine scales. Hermite uses
script $\mathcal H$ in MARS to distinguish it from the harmonic $H$;
it is the physicists' $H_n$ in the reference transform table.

### Convolutions

`convolve(f(t),g(t),t)` denotes whole-line convolution:

$\quad\begin{array}{l}\displaystyle (f*g)(t)=\int_{-\infty}^{\infty}f(\tau)g(t-\tau)\,d\tau.\end{array}$

`causal_convolve(f(t),g(t),t)` denotes the zero-based convolution used by
unilateral Laplace transforms:

$\quad\begin{array}{l}\displaystyle (f*_+g)(t)=\int_0^t f(\tau)g(t-\tau)\,d\tau.\end{array}$

The aliases are `convolution` and `causal_convolution`; C constructors are
`expr_convolve` and `expr_causal_convolve`. The third argument is an explicit
output coordinate. A separate integration variable is introduced without
capturing parameters, even when the input already contains a parameter named
$\tau$. Ordinary multiplication is never reinterpreted as convolution.

| Operation | Transform identity | Interpretation |
| :--- | :--- | :--- |
| Whole-line convolution | $\mathcal F(f*g)=\mathcal F(f)\mathcal F(g)$ | Ordinary convergence or a valid distributional convolution is required. |
| Ordinary product | $\mathcal F(fg)=(\mathcal F(f)*\mathcal F(g))/(2\pi)$ | Used as a symbolic fallback after more specific rules. |
| Inverse Fourier convolution | $\mathcal F^{-1}(F*G)=2\pi\mathcal F^{-1}(F)\mathcal F^{-1}(G)$ | Same angular-frequency normalisation. |
| Inverse Fourier product | $\mathcal F^{-1}(FG)=\mathcal F^{-1}(F)*\mathcal F^{-1}(G)$ | No extra factor. |
| Causal convolution | $\mathcal L(f*_+g)=\mathcal L(f)\mathcal L(g)$ | Known half-plane conditions are combined. |
| Inverse Laplace product | $\mathcal L^{-1}(FG)=\mathcal L^{-1}(F)*_+\mathcal L^{-1}(G)$ | Used after direct rational rules. |

Arbitrary operands retain formal transforms; these identities do not assert
convergence for arbitrary functions or define products of arbitrary distributions.
Recognised convolution values include rectangular pulses, impulses with
numerical real affine arguments, centred Gaussians, and causal operands whose
finite integral the native integrator can evaluate. Unsupported convolutions
remain symbolic, without inventing numerical values.

README examples (Value-card output):

| Input | Output |
| :--- | ---: |
| `{convolve(rect(t),rect(t),t) \| t=1/4}` | `0.75` |
| `{causal_convolve(t,t,t) \| t=2}` | `1.333333333333…` |
| `{@L{causal_convolve(t,t,t)} \| s=2}` | `0.0625` |

### Signal functions and distributions

The new expression functions are `step`, `rect`, `tri`, `circ`, `sinc`,
`delta` and `principal_value` (`PV`). The ordinary functions also have
`qf_`, `qc_`, `num_` and `mat_` APIs. Their C expression constructors are
`expr_step`, `expr_rect`, `expr_tri`, `expr_circ`, `expr_sinc`, `expr_delta` and
`expr_principal_value`; each retains its argument and returns an owning node.
Their definitions are:

| Function | Definition and endpoint convention |
| --- | --- |
| `step(x)` | Zero for negative real arguments, one for positive arguments and one half at zero. Aliases: `heaviside`, `Heaviside`, `θ`. |
| `rect(x)` | One for $\lvert x\rvert<1/2$, zero outside, one half at either endpoint. Alias: `Π`. |
| `tri(x)` | $\max(1-\lvert x\rvert,0)$ for real arguments. Alias: `Λ`. |
| `circ(x)` | The even, unit-radius profile: one for $\lvert x\rvert<1$, zero outside, one half at either endpoint. Applied to a single real coordinate this is an interval, **not a two-dimensional disk transform**. |
| `sinc(x)` | $\sin(\pi x)/(\pi x)$ with the removable value one at zero; entire for complex arguments. |
| `delta(x)` | The Dirac distribution: numerical evaluation gives zero for finite non-zero real arguments, and no finite pointwise value at zero. Aliases: `δ`, `@delta`, `DiracDelta`. Expression output uses `δ(x)`; Function output uses `delta(x)`. |
| `principal_value(x)` | An explicit principal-value interpretation, not a pointwise numerical regularisation. Alias: `PV`. |

The real piecewise functions reject non-real scalar arguments. Distributional
functions have no standalone scalar or matrix API; expression evaluation can
evaluate their ordinary restrictions away from singularities. In particular,
`u(t)` remains an arbitrary function and is never silently interpreted as a step.
Differentiation, affine-argument primitives and finite numerical sums are
available for the ordinary signal functions; step/pulse derivatives retain
their boundary impulses. Normalised sinc derivatives with affine arguments use
elementary sine and cosine expressions, with the chain rule. Removable
zero-over-zero values are continued at zero, including when an affine argument
such as `x-y` vanishes. Higher derivatives and matrix evaluation retain these
regular values. Nonlinear arguments and sinc primitives retain entire
hypergeometric representations.
General principal-value integration remains symbolic.

Native transform presentation keeps the complete distribution in one identity,
including Dirac impulses and principal-value or finite-part qualifications.
In TeX, the upright operator `Fp` denotes the Hadamard finite part. The half-line finite part uses a unit cutoff.
Pointwise exclusions used when sampling curves do not restrict the identity or
remove impulse supports. The copyable representation also retains the complete distribution.

Numerical evaluation affects only the Value card. These examples leave the full
symbolic spectrum intact, including the impulse at zero needed by the inverse:

| Input | Value-card output |
| --- | --- |
| `{@F{acosh(x)} \| k=1}` | `-4.8078788612688259965…` |
| `{@F{acosh(x)} \| k=-1}` | `0` |
| `{@F{ln(abs(x))} \| k=2}` | `-1.5707963267948966192…` |

At k = 0 these spectra have no finite pointwise value. No impulse or finite-part
term is removed from the mathematical cards to obtain the values above.

Principal-value and finite-part operators remain exact nodes internally. Expression
and TeX output show their operands with term-specific interpretation qualifications,
without function-call wrappers. For a single unambiguous occurrence, Expression
output groups the operand and places its qualification after the binding bar,
alongside domain conditions. Copy the complete Expression output: discarding the
binding section also discards that qualification. The parser restores the operator
on exactly one complete grouped occurrence before simplifying any surrounding
algebra; missing or ambiguous targets are rejected.

Multiple, nested or ambiguous occurrences retain local parenthesised qualifications
in Expression output and scoped underbraces in TeX. Unbound output always keeps
qualifications local, so it remains suitable for embedding in another expression.
Function output also uses scoped parenthesised qualifications. The Function-body
parser restores the same operators, including their nesting and occurrence scope;
the original callable spellings remain accepted as input aliases.
These are distribution interpretations, not evaluations as ordinary functions.

| Input | Unbound output |
| --- | --- |
| `PV(1/x)` | `(1/x : principal value)` |
| `Fp(1/abs(x))` | `(1/\|x\| : finite part)` |

### Checked Fourier examples

These are exact native unbound outputs, exercised as README examples after the
ordinary tests. Conditions are retained in Expression and Function renderings;
TeX uses the corresponding mathematical notation.

| Input | Output |
| --- | --- |
| `@F{exp(-t^2)}` | `√π·exp(-¼ω²) where (ω ∈ ℝ)` |
| `@Finv{exp(-ω^2)}` | `½·exp(-¼t²)/√(π) where (t ∈ ℝ)` |
| `@F{rect(t)}` | `sinc(ω/(2π)) where (ω ∈ ℝ)` |
| `@F{delta(t)}` | `1` |
| `@F{step(t)}` | `(1/(iω) : principal value) + π·δ(ω) where (ω ∈ ℝ)` |
| `@F{1+t^n+delta(t)}` | `2π·(δ(ω) + i^n·Derivative(δ(ω), n)) + 1 where (ω ∈ ℝ; n ∈ ℤ≥0)` |
| `@F{f(t)}` | `ℱ(f(t))` |

## Numeric representation

The internal numeric core is now `number_t`-native:

- constant and variable leaves store `number_t`
- cached primal values are `number_t`
- expression evaluation is `number_t`-native
- `expr_eval_derivatives(...)` returns owning `number_t` values

That internal migration does not change the public ownership rules:

- `expr_*` builders still return owning `expr_t *` handles that must be released
  with `expr_free()`
- `expr_get_val(...)`, `expr_eval(...)`, and `expr_eval_derivatives(...)` still
  return owning `number_t` values that must be released with `num_destroy()`
- `expr_get_deriv(...)` still returns a borrowed cached derivative node

Expressions are built from constants, variables, and operator nodes; each node
carries a vtable that knows how to evaluate itself and construct its derivative.

## Threading

`expr_t` is currently a single-threaded type. The expression DAG, cached primal
values, derivative cache, and variable updates are not synchronised internally.
If you need to use an `expr_t` graph from multiple threads, protect it with
external locking and treat concurrent evaluation or mutation as unsupported for
now. That caveat also applies to the symbolic integrator fast path built on top
of these graphs.

## Capabilities

- expression construction from constants, variables, and operators
- native recognition of additive ellipsis series, with exact polynomial
  interpolation, geometric and inverse-index-power models
- lazy evaluation with result caching
- symbolic differentiation to arbitrary order
- Cartesian presentation of supported elementary functions with symbolic
  complex arguments
- symbolic antiderivatives for conservative, reliable expression families,
  including unevaluated integral fallback nodes for partially supported sums
- evaluation of derivatives for scalar outputs
- elementary and special functions exposed through the `expr` builder API and
  evaluated through `number_t`
- value-only integer helpers such as `factorial`, `partition`, primality,
  factorisation, and bit operations
- expression parsing from and formatting to strings
- integration as a symbolic matrix element type through `matrix_t`
- shared structural helper layers for sibling modules, declared through
  `src/internal/expr_internal.h`

## Matrix Integration

`expr_t *` can be used as a `matrix_t` element type via `MAT_TYPE_EXPR`. This
lets you build symbolic matrices whose entries remain differentiable expression
DAGs.

Current matrix integration is strongest for:

- symbolic matrix construction and pretty-printing
- entrywise symbolic algebra through matrix add, subtract, and multiply
- ordered higher and mixed matrix derivatives and iterated antiderivatives
- exact spectral differentiation and integration of constant square-matrix
  powers, with a numeric diagonalisation fallback for supported larger matrices
- exact structured matrix functions
- exact symbolic inverse and solve families
- style-independent expression simplification followed by matrix-wide
  presentation beautification

After a matrix operation, each output entry is still an `expr_t` expression, so
you can differentiate individual matrix entries with the normal `expr` API.

The full numerical matrix toolbox is still separate. General factorisations
and Schur-based matrix functions remain numeric-only unless the `expr` input
first falls into a supported exact structured case.

## Symbolic Integrator Helpers

The `expr` subsystem also exposes a small public helper surface for
higher-level symbolic code:

- `src/internal/expr_internal.h` contains lightweight DAG utilities such as
  exact-zero checks, named-constant checks, and substitution.
- `src/internal/expr_internal.h` also contains the lower-level structural
  recognisers such as constant/variable detection, scaled-expression matching,
  product and sum decomposition, and variable-usage collection.
- `src/internal/expr_internal.h` contains the heavier affine-family
  recognisers used by the integrator, including:
  - unary-affine matching like `exp(a)` and `sin(a)`
  - degree-4 affine polynomial matching `P(a)`
  - degree-4 affine-polynomial times unary-affine matching `P(a) * special(a)`
  - rational affine-factor matching used by the partial-fraction layer

These APIs are intended for sibling library modules rather than ordinary
end-user arithmetic code.

## Symbolic Integration

`expr_integrate(expr, wrt)` tries to build an owning antiderivative expression
with respect to the explicit variable node `wrt`. It returns NULL when no safe
symbolic rule is known for a fully non-additive expression, which lets callers
fall back to the numerical `integrator_t` path without guessing.

The current rule set is intentionally conservative. It covers constants,
sums/differences, constant multiples, powers of the integration variable,
`1/x`, `ln(x)`, affine elementary and inverse-family primitives, selected
u-substitutions, integration-by-parts families such as `x * sin(x)`,
`x * exp(x)`, `x * ln(x)`, and `x * atan(x)`, plus a focused partial-fraction
layer for rational functions whose denominator factors into supported affine
linear terms. Affine `exp`, `sin`, `cos`, `tan`, `sinh`, `cosh`, and `tanh`
terms such as `sin(3*x - 1)` are part of that fast path. The special-function
rules also cover supported power-composed Bessel J, Bessel Y and lower-case
Lommel functions, together with monomial compositions of the generalised
hypergeometric pFq family. These are structural rules rather than matches for
one memorised input. Primitive dispatch preserves a symbolic affine complex
argument long enough to integrate it before presentation expansion; in
particular, both the `x` and `y` antiderivatives of `tanh(x + iy)` are returned
as native Cartesian expressions rather than unevaluated integral nodes.

In error-function primitives, the Gaussian correction retains its explicit square
root of pi rather than an opaque numerical coefficient. This permits exact
radical cancellation when scaling `erf`/`erfc` primitives, including their linear
integration-by-parts forms and repeated integration of a Gaussian.
Independent factors are extracted from nested products before numerical
polynomial matching, preserving both their exact form and live parameter bindings.
The symbolic derivatives of `erf`, `erfc`, `erfinv` and `erfcinv` likewise retain
exact square-root-of-pi factors. Differentiating the repeated Gaussian primitive
therefore cancels its opposite exponential terms rather than displaying numerical
coefficients disguised as radicals. Standalone parameter addends follow the
formula in beautified output, including a surviving integration constant.
Beautification also absorbs rational numerators into positive rational square-root
denominators when this reduces the radical's rational scale. The coefficient's sign
is retained; symbolic or non-positive radicands are not subject to this rule.

Gaussian cumulative integrals also have a direct outer-integration rule. For an
integrand `exp(a*t^2+b*t+c)`, it completes the square and uses `erf` or `erfc`,
then applies integration by parts to a non-constant affine upper endpoint. This avoids
general substitution search and nested numerical quadrature. The lower endpoint
may be finite or either infinity; the coefficients and lower endpoint must be
independent of the outer integration variable. Parameters remain symbolic and
the result retains the decay condition `Re(-a) > 0`, rather than assuming a
width is positive or replacing it with its current binding. The affine slope
must remain non-zero; that condition is retained too. Non-affine endpoints,
higher-degree exponents and parameter-dependent outer integrands are not covered
by this shortcut. Complex values remain subject to the existing numerical
limitations of the error-function backend.

Arithmetic lifts operand conditions to the whole result before cancelling factors,
so convergence restrictions do not appear inside a numerator or denominator.
These predicates retain their live bindings, including after arithmetic cancels
the dependent body to zero. The Gaussian scale uses a principal square root rather than a square root of a
reciprocal. Positive constant radical factors cancel, but a symbolic width's
square root is not replaced by the width or its current numerical value: doing
so would change negative-width or complex branches. Named parameters remain live
when simplifying exact unary functions too.

The native calculus display path can separately use supplied parameter signs in a
disposable rendering snapshot. With a positive real binding it reduces the
principal root of a parameter square to that parameter, retaining its name; with
a negative binding it uses the negative of the parameter. It also omits parameter
conditions already proved by the supplied values. Unknown or complex signs are
not guessed, the active calculus variable is never treated as fixed, and the
generic symbolic result remains unchanged. This binding-specific display is
rebuilt whenever the user changes a binding; it must not be reused as an
unconditional identity.

Quadratic-logarithm and affine-over-quadratic integrals share a discriminant
rule. For `a*x*x+b*x+c`, a known negative `4*a*c-b*b` selects an inverse
hyperbolic tangent; a zero discriminant uses a rational primitive. This avoids
introducing complex inverse tangents for real primitives between the roots.
Logarithms of negated differences are normalised algebraically without
splitting logarithms or changing their branches. These rules also supply the
elementary [inverse-hyperbolic-tangent PDE solution](diffequation.md).

Real affine absolute values and their linear multiples are integrated directly.
For a real affine argument $u=ax+b$, with $a\ne0$, the primitives are
$u|u|/(2a)$ for $|u|$ and $u^2|u|/(3a)$ for $u|u|$.
An arbitrary affine multiplier is first expressed as a constant plus a multiple
of $u$. Negative slopes and crossings of $u=0$ are supported; these are real
calculus rules, not holomorphic identities for complex moduli. The same rules
produce the [absolute-value-forced PDE example](diffequation.md).

Repeated integration of affine inverse sine and inverse cosine remains in
elementary form. Radical arguments are normalised without changing their
branches. Cancellation of opposite additive factors moves a sign only through
an integer power, retaining the base of any fractional power; this also allows
the symbolic verifier to recognise the resulting antiderivatives. See the
[inverse-cosine-forced PDE example](diffequation.md).

Riemann and Hurwitz zeta nodes participate in the same symbolic calculus.
Differentiating `zeta(s)` produces `ζ'(s)` in Expression style and `zetap(s)`
in Function style. For Hurwitz zeta,
`∂ζ(s,a)/∂s = ζ'(s,a)` (`zatahp(s,a)` in Function style) and
`∂ζ(s,a)/∂a = -s·ζ(s+1,a)`, with the chain
rule applied when either argument is itself an expression. Integrating
`zetap(s)` with respect to `s` returns `zeta(s)`, while integrating
`zetah(s,a)` with respect to `a` returns `zetah(s-1,a)/(1-s)` wherever that
identity is valid. Unsupported directions remain explicit integral nodes.

For additive expressions, supported terms may still be integrated even when
other terms are not. In that case the unsupported additive pieces are left as
unevaluated `expr_integral(...)` nodes inside the returned antiderivative. An
unevaluated integral node represents `∫^x f(t)·dt`: it is symbolically
differentiable with respect to its upper variable by the fundamental theorem
of calculus. Numerical evaluation uses zero as the lower endpoint when none is
specified, and computes the definite integral to the bound upper coordinate.
This requires real numerical endpoints and a supported, convergent calculation;
missing bindings or an unsuccessful numerical calculation give `NaN`.
The arbitrary constant added by `expr_integrate_family()` must also be bound
before the complete family has a numerical value.

When `expr_eval()` evaluates a retained integral, supplied parameter values are
substituted into a private numerical copy before seeking an antiderivative.
The integration variable remains local, the original symbolic expression is
unchanged, and later binding edits are honoured. Infinite endpoints are supported
when the antiderivative evaluation yields a convergent result; the general
quadrature fallback still requires finite endpoints.

Reciprocal square roots of affine exponentials, `k/sqrt(a*exp(b*x+d)+c)`, have a
direct elementary numerical path. It handles positive, zero and negative real
`c`, reversed finite endpoints and live parameter changes, provided the radicand
is positive throughout the interval. Positive constant-base powers are recognised
as exponentials too. The closed forms avoid repeatedly seeking an antiderivative
or performing quadrature at every plot sample; the authored expression remains
unchanged. For `1/sqrt(2*exp(y)+C)`, put `u = sqrt(2*exp(y)+C)`. Local primitives are

$\quad\begin{array}{l}\displaystyle F(y)=\begin{cases}\displaystyle \frac{1}{\sqrt C}\ln\!\left|\frac{u-\sqrt C}{u+\sqrt C}\right|,& C>0,\\\displaystyle -\sqrt{2}\,e^{-y/2},& C=0,\\\displaystyle \frac{2}{\sqrt{-C}}\arctan\!\frac{u}{\sqrt{-C}},& C<0.\end{cases}\end{array}$

Numerical retained-integral values use `F(upper) - F(lower)` with the same
zero anchor described above. Each primitive also permits an arbitrary additive
constant when used as an indefinite integral.
An integrable zero of the radicand at an endpoint is accepted for non-zero offsets.
Symbolic integration recognises fixed literal radicand coefficients too, using
the logarithmic positive-offset form above with explicit domain conditions.
Zero and negative offsets use separate elementary forms. Symbolic coefficients
retain the integral, so replacing it with a formula requiring non-zero parameters
does not silently exclude valid zero-offset, amplitude or rate members;
numerical plotting still uses the closed forms for every supported real offset.

For example, evaluating this input in MARS Lab at 40 digits:

```text
{@S_{-inf}^inf e^(-1/2(t-@mu)^2/@sigma^2) dt | @mu=0; @sigma=1}
```

produces the Value output:

```text
2.506628274631000502415765284811045253007
```

This is $\sqrt{2\pi}$. More generally, real $\mu$ and nonzero real $\sigma$
give $|\sigma|\sqrt{2\pi}$. The non-Value cards retain the symbolic parameters;
this numerical evaluation does not assert convergence for arbitrary unbound
or complex parameters.

The implementation is split into logical integration modules:

- `expr_integrate.c` owns the public orchestration and dispatch.
- `expr_integrate_arithmetic.c` handles additive decomposition, constant
  factors, and shared arithmetic flow.
- `expr_integrate_primitives.c`, `expr_integrate_power.c`,
  `expr_integrate_logarithmic.c`, and `expr_integrate_inverse.c` hold local
  primitive antiderivatives.
- `expr_integrate_trigonometric.c`, `expr_integrate_hyperbolic.c`,
  `expr_integrate_exponential.c`, and `expr_integrate_special.c` cover
  function-family rules.
- `expr_integrate_affine.c`, `expr_integrate_substitution.c`,
  `expr_integrate_by_parts.c`, and the quadratic/general-quadratic helpers
  handle structured transformations.
- `expr_integrate_partialfrac.c` holds rational factoring and partial
  fractions.
- `expr_integrate_support.c` holds shared structural helpers and owning
  arithmetic operations for integration rules.

Rules are dispatched through tables where that keeps the code readable; more
specialised pattern code remains local to the module that owns the rule family.

```c
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"

int main(void)
{
    number_t x0 = num_create_from_double(0.0);
    number_t two = num_create_from_long(2);
    expr_t *x = expr_new_named_var(x0, "x");
    expr_t *two_x = expr_mul_num(x, &two);
    expr_t *f = expr_exp(two_x);
    expr_t *F = expr_integrate(f, x);  /* exp(2*x) / 2, or NULL if unsupported */

    fmt_print("antiderivative available: {antiderivative_available}\n", FMT(antiderivative_available, F ? "yes" : "no"));
    expr_free(F);
    expr_free(f);
    expr_free(two_x);
    expr_free(x);
    num_destroy(&two);
    num_destroy(&x0);
    return 0;
}
```

Output:

```text
antiderivative available: yes
```

For production code, verify a returned antiderivative the same way the tests
do: differentiate it with `expr_create_deriv(F, wrt)` and compare it with the
original expression at representative points.

The integration tests include round-trip checks of the form
`expr -> antiderivative -> derivative -> expr` at representative numeric
points. Unsupported expressions deliberately return `NULL` rather than an
unsafe symbolic guess, unless they appear as additive subterms inside a larger
expression that can safely return a partial antiderivative with unevaluated
integral nodes.

For example, the parser input and the corresponding symbolic output remain
together here:

```text
Input:  pFq(0, 0, x)
Output: x*pFq(1, 1, 1, 2, x)
```

Differentiating the output reconstructs `pFq(0, 0, x)`. The same round trip is
tested for non-linear monomial arguments, Bessel J, Bessel Y and Lommel s.

## Example: Constructing an Expression

```c
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"
#include "number-t.h"

/* f(x) = exp(sin(x)) + 3*x^2 - 7 */
static expr_t *make_f(expr_t *x) {
    number_t two = num_create_from_long(2);
    number_t three = num_create_from_long(3);
    number_t seven = num_create_from_long(7);
    expr_t *sinx   = expr_sin(x);
    expr_t *exp_sx = expr_exp(sinx);
    expr_t *x2     = expr_pow(x, &two);
    expr_t *term2  = expr_mul_num(x2, &three);
    expr_t *f0     = expr_add(exp_sx, term2);
    expr_t *f      = expr_sub_num(f0, &seven);

    expr_free(sinx);
    expr_free(exp_sx);
    expr_free(x2);
    expr_free(term2);
    expr_free(f0);
    num_destroy(&two);
    num_destroy(&seven);
    num_destroy(&three);

    return f;
}

int main(void) {
    NUM_SCOPE(readme_numbers);

    num_set_default_prec_bits(384);
    number_t x0 = num_create_from_string("1.25");
    expr_t *x;
    expr_t *f;
    expr_t *df_dx;
    const expr_t *d2f_dx;
    number_t f_val;
    number_t d1_val;
    number_t d2_val;

    x = expr_new_named_var(x0, "x");
    num_destroy(&x0);
    f = make_f(x);
    df_dx = expr_create_deriv(f, x);
    d2f_dx = expr_get_deriv(df_dx, x);

    fmt_print("f(x)    = {f}\n", FMT(f));
    fmt_print("f'(x)   = {df_dx}\n", FMT(df_dx));
    fmt_print("f''(x)  = {d2f_dx}\n", FMT(d2f_dx));

    f_val = expr_eval(f);
    d1_val = expr_eval(df_dx);
    d2_val = expr_eval(d2f_dx);

    fmt_print("\nAt x = 1.25 (384 bits, {digits} significant digits):\n", FMT(digits, num_get_prec_digits(f_val)));
    fmt_print("f(x)     = {f_val:.114N}\n", FMT(f_val));
    fmt_print("f'(x)    = {d1_val:.114N}\n", FMT(d1_val));
    fmt_print("f''(x)   = {d2_val:.114N}\n", FMT(d2_val));

    num_destroy(&d2_val);
    num_destroy(&d1_val);
    num_destroy(&f_val);
    expr_free(df_dx);
    expr_free(f);
    expr_free(x);

    return 0;
}
```

```text
f(x)    = { exp(sin(x)) + 3x² - 7 | x = 1.25 }
f'(x)   = { 6x + cos(x)·exp(sin(x)) | x = 1.25 }
f''(x)  = { 0x + 6·1 + (1·cos(x)·cos(x)·exp(sin(x)) - 1·sin(x)·exp(sin(x))) | x = 1.25 }

At x = 1.25 (384 bits, 115 significant digits):
f(x)     = 2.705855122552273437029639300167354701622137229515609890757472472673785676415953638138922546147659851426132733903704E-01
f'(x)    = 8.314504625993310996029399615209018784051045276485022598390329993996280767846549723245286494696735200429525881424219E+00
f''(x)   = 3.805523101239629225822177640424432554942960462475668946332693568943904891124835742842098701664525997316324105458890E+00
```

## Example: Parsing from a String

`expr_from_string` parses an expression and its variable bindings from a single
string. It preserves the expression shape while canonicalising notation, so
`pi` is displayed as `π` and `e` remains symbolic rather than forcing
`e^x` into `exp(x)`. Use `expr_simplify()` explicitly when you want the
simplified equivalent. For differentiation, hold an explicit variable pointer
so you can pass it to the derivative API.

Simplification recognises structurally unchanged rebuilt trees as fixed points
before revisiting their children. This avoids redundant rewrite passes through
long sums without changing the algebra, output styles or mutation-aware cache
invalidation. Computation work limits still apply to simplification.

The outer braces and binding footer are optional. A bare expression is
shorthand for a wrapped expression with bindings inferred by MARS:

```text
x + y
```

is equivalent to:

```text
{ x + y | x = ?, y = ? }
```

The parser stores unassigned values as `NaN`; `?` is the input spelling for the
same unassigned state. The caller does not need to add braces or discover
bindings before calling `expr_from_string(...)`.

Variable and constant binding values accept Unicode nonnegative integer
superscripts as well as caret powers, so displayed powers can be copied back
into a binding. Power chains retain the parser's left-associative convention;
superscripts outside the supported integer range are rejected.

Native mathematical output uses superscripts for literal integer powers in both
power representations, including powers constructed with `expr_pow_xp()`.
Negative integer powers use reciprocals with superscript denominator powers.
Named exponents remain symbolic, and Function output retains executable caret syntax.

An unset named constant remains a symbolic quantity: copies with the same name
and binding combine during simplification. Different named constants remain
independent, and an unnamed numerical `NaN` is not treated as such a symbol.

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "expression-t.h"
#include "number-t.h"

int main(void) {
    NUM_SCOPE(readme_numbers);

    expr_bindings_t *bindings = NULL;
    expr_t *f = expr_from_string(
        "{ exp(sin(x)) + 3*x^2 - 7 | x = 1.25 }",
        &bindings
    );
    expr_t *x;
    expr_t *df_dx;
    const expr_t *d2f_dx;
    number_t f_val;
    number_t d1_val;
    number_t d2_val;

    if (!f)
        return 1;

    x = expr_bindings_get(bindings, "x");
    if (!x) {
        expr_free(f);
        expr_bindings_free(bindings);
        return 1;
    }

    num_set_default_prec_bits(384);

    df_dx = expr_create_deriv(f, x);
    d2f_dx = expr_get_deriv(df_dx, x);

    fmt_print("f(x)    = {f}\n", FMT(f));
    fmt_print("f'(x)   = {df_dx}\n", FMT(df_dx));
    fmt_print("f''(x)  = {d2f_dx}\n", FMT(d2f_dx));

    f_val = expr_eval(f);
    d1_val = expr_eval(df_dx);
    d2_val = expr_eval(d2f_dx);

    fmt_print("\nAt x = 1.25 (384 bits, {digits} significant digits):\n", FMT(digits, num_get_prec_digits(f_val)));
    fmt_print("f(x)     = {f_val:.114N}\n", FMT(f_val));
    fmt_print("f'(x)    = {d1_val:.114N}\n", FMT(d1_val));
    fmt_print("f''(x)   = {d2_val:.114N}\n", FMT(d2_val));

    num_destroy(&d2_val);
    num_destroy(&d1_val);
    num_destroy(&f_val);
    expr_free(df_dx);
    expr_free(f);
    expr_bindings_free(bindings);

    return 0;
}
```

```text
f(x)    = { exp(sin(x)) + 3x² - 7 | x = 1.25 }
f'(x)   = { 6x + cos(x)·exp(sin(x)) | x = 1.25 }
f''(x)  = { 0x + 6·1 + (1·cos(x)·cos(x)·exp(sin(x)) - 1·sin(x)·exp(sin(x))) | x = 1.25 }

At x = 1.25 (384 bits, 115 significant digits):
f(x)     = 2.705855122552273437029639300167354701622137229515609890757472472673785676415953638138922546147659851426132733903704E-01
f'(x)    = 8.314504625993310996029399615209018784051045276485022598390329993996280767846549723245286494696735200429525881424219E+00
f''(x)   = 3.805523101239629225822177640424432554942960462475668946332693568943904891124835742842098701664525997316324105458890E+00
```

## Example: Derivatives

The derivative API always requires an explicit `wrt` variable so the library
knows which variable to differentiate with respect to. Pass the same node
pointer that was used to build the expression.

If `wrt` is a named constant leaf instead, the derivative is treated as
undefined and the derivative routines return a symbolic `NaN` node.

```c
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"
#include "number-t.h"

/* f(x, y) = x² + x·y + y² */
int main(void) {
    NUM_SCOPE(readme_numbers);

    number_t two = num_create_from_long(2);
    number_t x0 = num_create_from_string("1");
    number_t y0 = num_create_from_string("2");
    expr_t *x  = expr_new_named_var(x0, "x");
    expr_t *y  = expr_new_named_var(y0, "y");

    expr_t *x2 = expr_pow(x, &two);
    expr_t *xy = expr_mul(x, y);
    expr_t *y2 = expr_pow(y, &two);
    expr_t *t0 = expr_add(x2, xy);
    expr_t *f  = expr_add(t0, y2);

    /* First derivatives (owning) */
    expr_t *df_dx = expr_create_deriv(f, x);   /* 2x + y */
    expr_t *df_dy = expr_create_deriv(f, y);   /* x + 2y */

    /* Mixed second derivative ∂²f/∂x∂y (owning) */
    expr_t *d2f_dxdy = expr_create_2nd_deriv(f, x, y);   /* 1 */

    num_set_default_prec_bits(384);
    num_destroy(&two);
    num_destroy(&y0);
    num_destroy(&x0);
    fmt_print("At x=1, y=2 (384 bits):\nf          = {value:.101N}\n", FMT(value, expr_eval(f)));          /* 7 */
    fmt_print("∂f/∂x      = {dx:.101N}\n", FMT(dx, expr_eval(df_dx)));     /* 4 */
    fmt_print("∂f/∂y      = {dy:.101N}\n", FMT(dy, expr_eval(df_dy)));     /* 5 */
    fmt_print("∂²f/∂x∂y   = {dxy:.101N}\n", FMT(dxy, expr_eval(d2f_dxdy))); /* 1 */

    /* Update x=3 — cached partials recompute automatically */
    x0 = num_create_from_string("3");
    expr_set_val(x, x0);
    num_destroy(&x0);
    fmt_print("\nAfter x=3:\n∂f/∂x      = {dx:.101N}\n", FMT(dx, expr_eval(df_dx)));     /* 8 */
    fmt_print("∂f/∂y      = {dy:.101N}\n", FMT(dy, expr_eval(df_dy)));     /* 7 */

    expr_free(d2f_dxdy);
    expr_free(df_dy);
    expr_free(df_dx);
    expr_free(f);
    expr_free(t0);
    expr_free(y2);
    expr_free(xy);
    expr_free(x2);
    expr_free(y);
    expr_free(x);

    return 0;
}
```

```text
At x=1, y=2 (384 bits):
f          = 7
∂f/∂x      = 4
∂f/∂y      = 5
∂²f/∂x∂y   = 1

After x=3:
∂f/∂x      = 8
∂f/∂y      = 7
```

`expr_get_deriv` returns a *borrowed* pointer to the cached derivative — useful when
you only need to evaluate it and don't want to manage another owning handle:

```c
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t value = num_create_from_long(3);
    expr_t *x = expr_new_named_var(value, "x");
    expr_t *f = expr_mul(x, x);
    const expr_t *p = expr_get_deriv(f, x);   /* borrowed — do NOT free */
    fmt_print("∂f/∂x = {dx:.0n}\n", FMT(dx, expr_eval(p)));
    expr_free(f);
    expr_free(x);
    return 0;
}
```

Output:

```text
∂f/∂x = 6
```

The result is cached: repeated calls to `expr_get_deriv` with the same `wrt` variable
return the same node without rebuilding the expression graph.

## Example: Evaluating Derivatives

When one scalar output depends on many input variables, it is often more
efficient to evaluate the expression once and compute all requested derivatives
in a single pass than to build one symbolic derivative expression per variable.

```c
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"
#include "number-t.h"

int main(void) {
    number_t x0 = num_create_from_string("1");
    number_t y0 = num_create_from_string("2");
    expr_t *x = expr_new_named_var(x0, "x");
    expr_t *y = expr_new_named_var(y0, "y");
    expr_t *xy = expr_mul(x, y);
    expr_t *sin_xy = expr_sin(xy);
    expr_t *exp_xy = expr_exp(sin_xy);
    expr_t *log_y = expr_log(y);
    expr_t *x_log_y = expr_mul(x, log_y);
    expr_t *f = expr_add(exp_xy, x_log_y);

    const expr_t *vars[2] = { x, y };
    number_t value;
    number_t grads[2];

    num_destroy(&y0);
    num_destroy(&x0);
    num_set_default_prec_bits(384);

    if (expr_eval_derivatives(f, 2, vars, &value, grads) != 0)
        return 1;

    fmt_print("f      = {value:.101N}\n", FMT(value));
    fmt_print("∂f/∂x  = {dx:.101N}\n", FMT(dx, grads[0]));
    fmt_print("∂f/∂y  = {dy:.101N}\n", FMT(dy, grads[1]));

    num_destroy(&grads[1]);
    num_destroy(&grads[0]);
    num_destroy(&value);
    expr_free(f);
    expr_free(x_log_y);
    expr_free(log_y);
    expr_free(exp_xy);
    expr_free(sin_xy);
    expr_free(xy);
    expr_free(y);
    expr_free(x);
    return 0;
}
```

```text
f      = 3.17572490857494583191714946342010489347885017530344399275430484016384303799593927455055387164885251524E+00
∂f/∂x  = -1.37308655543172375456239689959139699266174359429207904919920294595312549821251744710794369179165417751E+00
∂f/∂y  = -5.33116867995834531989814510524786780368621864326167151659941477723259560091106081356903509394036432524E-01
```

## Design Notes

### Implementation organisation

Related implementations share a source file without changing their public APIs:

- `expr_bessel.c` contains the Bessel I, K and Y expression nodes and their
  evaluation, differentiation, integration and simplification rules.
- `expr_struve.c` contains both ordinary Struve H and modified Struve L nodes,
  their shared parameter checks, and their derivative, reverse-mode, integral and simplification rules.
- `expr_special.c` contains Clausen functions and their summation recognition,
  alongside orthogonal-polynomial nodes and calculus.
- `expr_deriv_reverse.c` contains reverse-mode traversal, adjoint accumulation
  and elementary arithmetic pullbacks. Mathematical-function pullbacks remain
  in `expr_deriv_reverse_maths.c`.
- `expr_signal.c` contains signal and distribution nodes together with
  whole-line and causal convolution operations.
- `expr_fourier_pairs.c` groups related Fourier pairs, including periodic
  principal-value spectra and their impulse-series inverses.
- `expr_integrate_support.c` contains shared integration helpers, including
  operations that consume their expression and numeric operands.
- `expr_laplace_special.c` contains special-function transform rules, including
  inverse circular and inverse hyperbolic functions.
- `expr_distribution_notation.c` keeps distribution-qualification parsing and
  rendering together; `expr_stringout_support.c` includes Cartesian composition
  presentations alongside other shared output helpers.

Operation identifiers remain alphabetically ordered. Consecutive families such as
Appell F₁–F₄ use checked offsets; trigonometric classification uses small enum ranges
and a dense six-byte map. Integration feature selection uses those ranges and direct
operation comparisons. Compile-time checks protect the required adjacency without
assigning explicit enum values or maintaining numeric hash seeds.

### Node Model

Expressions are stored as a directed acyclic graph. Each node is one of:

- **constant** — a fixed `number_t` value, optionally named
- **variable** — a mutable `number_t` value, optionally named; changing it via
  `expr_set_val()` invalidates the cached primal and derivative values in all
  ancestor nodes
- **unary operator** — wraps one child (e.g. `sin`, `exp`, `sqrt`)
- **binary operator** — wraps two children (e.g. `+`, `*`, `pow`)

Shared subexpressions are represented once and referenced from multiple places
in the graph without duplication.

### Differentiation

Each node's vtable provides:

- a `deriv` hook that returns a new symbolic derivative subgraph
- a `reverse` hook that contributes adjoints for reverse-mode evaluation

Calling `expr_create_deriv(f, x)` recursively applies the chain rule across the
graph to produce `df/dx` as a new owning expression. Higher-order derivatives
are obtained by differentiating derivative expressions again with
`expr_create_nth_deriv()`. All derivative functions require an explicit `wrt`
variable pointer so the library knows which variable to differentiate with
respect to; all other variable nodes in the graph are treated as constants.

Unknown functions with several arguments retain formal coordinate derivatives;
MARS does not attempt to differentiate the argument list as a scalar. Repeated
and mixed derivatives preserve their coordinate order. A derivative with
respect to a coordinate absent from the explicit arguments is zero, including
when differentiating an already formal derivative. These operations support
the differential-equation module's general Lie determining equations.

This is symbolic differentiation, not forward-mode automatic differentiation:
it constructs another expression DAG. MARS does not currently expose a numeric
forward-mode Jacobian-vector-product (JVP) API. Such an API would propagate one
or more tangents through each node and is most useful when there are few input
directions and many outputs.

`expr_eval_derivatives(...)` does not build one symbolic derivative graph per
requested variable. It evaluates the primal once, then performs a reverse-mode
adjoint sweep over the existing DAG and returns owning `number_t` results for
the primal and requested first derivatives.

Reverse mode naturally computes a vector-Jacobian product (VJP). It is the
appropriate existing numeric path for a scalar output with many inputs. The
symbolic Jacobians built by `matrix_t` are neither JVPs nor VJPs; numeric
forward- or reverse-mode evaluation may consume their scalar expressions, but
does not change the symbolic calculus or simplification rules.

That reverse-mode path is numeric rather than purely symbolic. Unevaluated
integral nodes therefore remain symbolically differentiable through
`expr_create_deriv(...)`, but they are not expected to participate in
reverse-mode evaluation of a numeric primal.

The special-function reverse hooks include Bessel J, Bessel Y, Lommel s,
generalised hypergeometric pFq, Appell F₁ and Lauricella F_D. For the
multivariate families, adjoints are accumulated for every variable argument;
the parameter arguments are treated as constants by the current rules.

### Ownership and Reference Counting

Every owning handle has reference count ≥ 1. Arithmetic and function builders
retain their children (increment their refcounts) but do not steal ownership.
`expr_free()` decrements the refcount and recursively frees when it reaches zero.
`expr_get_deriv(expr, wrt)` returns a *borrowed* pointer — do not free it.

Formal derivatives retain a cache-free copy of their dependent operation's
root, while sharing its operand DAG and binding nodes. This prevents an owning
cycle between an expression's derivative cache and a formal derivative that
refers back to that expression. Cached derivatives remain reusable, and an
owning derivative can outlive the original expression without losing binding
updates.

### Evaluation

`expr_eval()` walks the DAG bottom-up, caching the `number_t` result in each
node. Subsequent calls without any `expr_set_val()` mutation return the cached
result immediately. Setting a variable's value with `expr_set_val()` marks
the cache invalid in the variable node; ancestor caches are invalidated lazily
on the next evaluation pass.

### Simplification

The library applies algebraic simplification rules during derivative
construction. This keeps derivative expressions compact and fast to evaluate.
`expr_simplify()` is the public algebraic pass. `expr_beautify()` first
simplifies and then arranges an equivalent expression for readable
presentation, including symmetric surds and Cartesian complex products. The
beautifier does not select a different expression for TeX output; rendering
style is applied afterwards.

The beautifier cancels exact rational factors around square roots when this
does not enlarge the rational scale inside the root. Reciprocal positive
integer roots can be written as division by a root. These rules retain an
exterior negative sign and do not assume that symbolic variables are positive.
An exact rational square root with a perfect-square denominator is simplified
by extracting its positive integer square root. Surrounding rational factors
then cancel normally. The square test uses integer arithmetic, including at
double precision and for integers larger than a machine word; approximate
radicands are not promoted to exact fractions. Principal branches are preserved
for both positive and negative numerators. Reciprocal coefficients multiplying
sums are displayed as a single TeX fraction, except where that would put a
derivative or integral inside an enclosing algebraic fraction.
For example, this Gaussian primitive in MARS Lab:

```text
@S^x e^(-1/2t^2) dt
```

has unbound output:

```text
√(π/2)·erf(x/√(2))
```

The same simplified algebra supplies the Expression, Function and Rendered
TeX representations.

An exterior minus on a quotient is absorbed by reversing a
subtraction factor in its numerator where possible. This retains the other
factors and the denominator without expanding them. Domain conditions are
preserved, and the same sign normalisation applies to mathematical output
and algebraic RUN results.
An ordinary additive numerator remains grouped before the division sign in
Expression and RUN output, rather than being written after a reciprocal factor.

Integrals and formal derivatives rendered as ordinary or partial derivative
fractions are kept outside enclosing algebraic fractions. Fractional
coefficients appear alongside them; reciprocal exponential coefficients use
negative exponents. Grouped inverse powers are used when a denominator itself
contains an integral or derivative. This preserves the expression tree and the
expression, unbound and function output styles.

In TeX products, scalar coefficients precede integrals and ordinary or partial
derivatives, including higher and mixed orders. Parenthesised coefficient
sums stay together before the calculus factor. The ordering is stable within
the coefficient and calculus groups and also applies to negative products;
it changes presentation only. See the triangular-transport example in
[the differential-equation guide](diffequation.md) for a tested PDE display.
Adjacent calculus factors receive an explicit multiplication dot rather than
running derivative fractions or integrals together. The gradient-envelope
example in that guide tests this product display.
Authored differential equations use a scoped native TeX mode that preserves
nested additive order, including coefficient sums, without changing the
normal polynomial ordering of simplified expression results. The coupled-flow
example in the same guide tests this distinction.

Paired symmetric function arguments and definite-integral bounds retain their
common centre first in TeX: $a+b$ together with $a-b$. The formatter recognises
the common term and opposite shifts structurally, independently of function
or variable names. Unpaired sums retain their ordinary ordering, and the
underlying expressions are unchanged.
For small solution families, the native beautifier also recognises signed additive
terms shared by every branch and places that common centre first in each member.
It preserves the remaining term order and matches structure and signs exactly,
including repeated terms; numerical resemblance does not establish a shared centre.
Explicit rational coefficients stay at the start of an algebraic quotient's
product in TeX, for both positive and negative terms. A shared factor such as
½ therefore occupies the same position in paired exponents, rather than being
absorbed into only one denominator. Purely numerical numerators retain a single
fraction. This changes presentation only.

When an elementary function has a supported symbolic Cartesian identity, the
native display pass separates an explicit `x + iy` argument into real and
imaginary parts. For example, `exp(x + iy)` becomes
`exp(x)·cos(y) + exp(x)·sin(y)·i`. The pass covers `exp`, `ln`, `lg`, all six
circular functions, all six hyperbolic functions, and all twelve inverse
circular and inverse hyperbolic functions. It applies equally to pure-imaginary
arguments. The accepted common-logarithm aliases `log` and `log10` use the same
base-10 operation and are rendered canonically as `lg`.

Differentiation and integration with respect to either Cartesian component
preserve the separated `p + qi` structure. The imaginary unit remains the
final factor of the imaginary term, and an indefinite integration constant is
always the final addend.

Compositions involving complex `Li` or `Ei` use explicit real series when
separating the enclosing algebra. TeX defines the shared real and imaginary
components once beneath the result, rather than inserting a complete identity
inside an exponent or function argument. Expression output expands those same
definitions, while Function output shares repeated subexpressions through
temporary variables and returns the separated real and imaginary coefficients.
Numerical evaluation continues to use the native functions at the selected
precision, rather than a fixed truncation of the displayed series.

TeX uses postfix factorial notation only for arguments known to be non-negative
integers; otherwise it uses gamma notation. Summation and product indices obtain
this guarantee from their bounds, not from their names or supplied binding values.

---

## API Reference

All public declarations are in `include/expression-t.h`.

### Constructors — Constants

- `EXPR_ZERO`, `EXPR_ONE`, `EXPR_LN10` — process-lifetime singleton constant nodes for common differentiable constants
- `expr_t *expr_new_const(number_t x)` — constant node from a `number_t`
- `expr_t *expr_new_named_const(number_t x, const char *name)` — named constant from a `number_t`

### Constructors — Variables

- `expr_t *expr_new_var(number_t x)` — variable node from a `number_t`
- `expr_t *expr_new_named_var(number_t x, const char *name)` — named variable from a `number_t`

### Mutators

- `void expr_set_val(expr_t *expr, number_t value)` — set the primal value from a `number_t`
- `void expr_set_name(expr_t *expr, const char *name)` — set or replace the symbolic name

### Accessors

- `number_t expr_get_val(const expr_t *expr)` — return the current primal value as an owning `number_t`
- `const expr_t *expr_get_deriv(const expr_t *expr, const expr_t *wrt)` — return the
  cached ∂expr/∂wrt node as a **borrowed** pointer; do **not** free it. Built
  lazily on first call; subsequent calls with the same `wrt` return the cached node.

### Evaluation

- `number_t expr_eval(const expr_t *expr)` — evaluate and return an owning `number_t`
- `int expr_eval_derivatives(const expr_t *expr, size_t nvars, const expr_t *const *vars, number_t *value_out, number_t *derivs_out)` — reverse-mode derivative evaluation returning owning `number_t` primal and derivative results

There is deliberately no forward-mode entry in this list yet. Repeated
symbolic differentiation is not described as forward mode.

### Simplification and presentation

- `expr_t *expr_simplify(const expr_t *expr)` — return an algebraically simplified owning expression
- `expr_t *expr_beautify(const expr_t *expr)` — simplify and arrange an equivalent owning expression for readable presentation

### Derivative Construction (owning)

All returned handles must be freed by the caller. `wrt` must be a variable node
(created with `expr_new_var()` or `expr_new_named_var()`) that appears in the expression
DAG. All other variable nodes in the graph are treated as constants. If `wrt`
is a named constant node, the result is symbolic `NaN`.

- `expr_t *expr_create_deriv(const expr_t *expr, const expr_t *wrt)` — build ∂expr/∂wrt
- `expr_t *expr_create_2nd_deriv(const expr_t *expr, const expr_t *wrt1, const expr_t *wrt2)` — build ∂²expr/(∂wrt1 ∂wrt2)
- `expr_t *expr_create_3rd_deriv(const expr_t *expr, const expr_t *wrt1, const expr_t *wrt2, const expr_t *wrt3)` — build the mixed third derivative
- `expr_t *expr_create_nth_deriv(unsigned int n, const expr_t *expr, const expr_t *wrt)` — apply d/d(wrt) n times

### Arithmetic (graph-building, owning)

All functions return owning handles.

- `expr_t *expr_neg(const expr_t *expr)` — `-expr`
- `expr_t *expr_add(const expr_t *left, const expr_t *right)` — `left + right`
- `expr_t *expr_sub(const expr_t *left, const expr_t *right)` — `left - right`
- `expr_t *expr_mul(const expr_t *left, const expr_t *right)` — `left * right`
- `expr_t *expr_div(const expr_t *left, const expr_t *right)` — `left / right`
- `expr_t *expr_add_num(const expr_t *expr, const number_t *value)` — `expr + value`
- `expr_t *expr_sub_num(const expr_t *expr, const number_t *value)` — `expr - value`
- `expr_t *expr_num_sub(const number_t *value, const expr_t *expr)` — `value - expr`
- `expr_t *expr_mul_num(const expr_t *expr, const number_t *value)` — `expr * value`
- `expr_t *expr_div_num(const expr_t *expr, const number_t *value)` — `expr / value`
- `expr_t *expr_num_div(const number_t *value, const expr_t *expr)` — `value / expr`

### Comparison

- `int expr_cmp(const expr_t *left, const expr_t *right)` — compare by primal numeric value using lexicographic order (real part first, then imaginary part); returns -1, 0, or 1

### Elementary Functions (owning)

- `expr_t *expr_apply_unary_function(const char *name, const expr_t *argument, const char **canonical_name_out)` —
  resolve any registered unary name or alias through the parser's perfect hash and construct the corresponding expression
- `expr_t *expr_sin(const expr_t *expr)` — sin
- `expr_t *expr_cos(const expr_t *expr)` — cos
- `expr_t *expr_tan(const expr_t *expr)` — tan
- `expr_t *expr_sec(const expr_t *expr)` — sec
- `expr_t *expr_cosec(const expr_t *expr)` — cosec
- `expr_t *expr_cot(const expr_t *expr)` — cot
- `expr_t *expr_versin(const expr_t *expr)` — versed sine `1 - cos(x)`
- `expr_t *expr_vercos(const expr_t *expr)` — versed cosine `1 + cos(x)`
- `expr_t *expr_coversin(const expr_t *expr)` — coversed sine `1 - sin(x)`
- `expr_t *expr_covercos(const expr_t *expr)` — coversed cosine `1 + sin(x)`
- `expr_t *expr_haversin(const expr_t *expr)` — haversine `(1 - cos(x)) / 2`
- `expr_t *expr_havercos(const expr_t *expr)` — havercosine `(1 + cos(x)) / 2`
- `expr_t *expr_hacoversin(const expr_t *expr)` — hacoversine `(1 - sin(x)) / 2`
- `expr_t *expr_hacovercos(const expr_t *expr)` — hacovercosine `(1 + sin(x)) / 2`
- `expr_t *expr_sinh(const expr_t *expr)` — sinh
- `expr_t *expr_cosh(const expr_t *expr)` — cosh
- `expr_t *expr_tanh(const expr_t *expr)` — tanh
- `expr_t *expr_sech(const expr_t *expr)` — sech
- `expr_t *expr_cosech(const expr_t *expr)` — cosech
- `expr_t *expr_coth(const expr_t *expr)` — coth
- `expr_t *expr_asin(const expr_t *expr)` — arcsin
- `expr_t *expr_acos(const expr_t *expr)` — arccos
- `expr_t *expr_atan(const expr_t *expr)` — arctan
- `expr_t *expr_asec(const expr_t *expr)` — arcsec
- `expr_t *expr_acosec(const expr_t *expr)` — arccosec
- `expr_t *expr_acot(const expr_t *expr)` — arccot
- `expr_t *expr_arcversin(const expr_t *expr)` — inverse versed sine `acos(1 - x)`
- `expr_t *expr_arcvercos(const expr_t *expr)` — inverse versed cosine `acos(x - 1)`
- `expr_t *expr_arccoversin(const expr_t *expr)` — inverse coversed sine `asin(1 - x)`
- `expr_t *expr_arccovercos(const expr_t *expr)` — inverse coversed cosine `asin(x - 1)`
- `expr_t *expr_archaversin(const expr_t *expr)` — inverse haversine `acos(1 - 2x)`
- `expr_t *expr_archavercos(const expr_t *expr)` — inverse havercosine `acos(2x - 1)`
- `expr_t *expr_archacoversin(const expr_t *expr)` — inverse hacoversine `asin(1 - 2x)`
- `expr_t *expr_archacovercos(const expr_t *expr)` — inverse hacovercosine `asin(2x - 1)`
- `expr_t *expr_atan2(const expr_t *y, const expr_t *x)` — four-quadrant arctan2(y, x)
- `expr_t *expr_asinh(const expr_t *expr)` — inverse hyperbolic sine
- `expr_t *expr_acosh(const expr_t *expr)` — inverse hyperbolic cosine
- `expr_t *expr_atanh(const expr_t *expr)` — inverse hyperbolic tangent
- `expr_t *expr_asech(const expr_t *expr)` — inverse hyperbolic secant
- `expr_t *expr_acosech(const expr_t *expr)` — inverse hyperbolic cosecant
- `expr_t *expr_acoth(const expr_t *expr)` — inverse hyperbolic cotangent
- `expr_t *expr_exp(const expr_t *expr)` — natural exponential
- `expr_t *expr_log(const expr_t *expr)` — natural logarithm
- `expr_t *expr_ln(const expr_t *expr)` — shorthand for `expr_log(expr)`; it constructs the same natural-logarithm
  operation
- `expr_t *expr_log10(const expr_t *expr)` — common logarithm
- `expr_t *expr_lg(const expr_t *expr)` — shorthand for `expr_log10(expr)`; it constructs the same common-logarithm
  operation
- `expr_t *expr_sqrt(const expr_t *expr)` — the single-valued principal square root. For complex `z`, MARS defines
  it as `exp(ln(z)/2)`, with the principal argument in `(-pi, pi]`. Thus the real part is non-negative and a value
  on the negative real axis has a positive imaginary square root.
- `expr_t *expr_cubrt(const expr_t *expr)` — the single-valued principal cube root.
- `expr_t *expr_root(const expr_t *expr, const expr_t *order)` — the single-valued principal root;
  `order` can evaluate to any finite, non-zero real or complex value. Its value for a non-zero radicand is
  `exp(ln(expr)/order)` with the principal natural logarithm; zero and non-finite orders are domain errors.
- Symbolic differentiation supports both functions. For constant non-zero `n`, the coefficient
  `root(u,n)/(n*u)` multiplies the derivative of `u`; `cubrt(u)` uses the corresponding `n = 3` rule. Reverse-mode
  differentiation uses the same local derivatives.
- Symbolic integration recognises affine radicands `u=a*x+b` with constant non-zero `a`.
  For constant finite `n` other than zero and minus one, the primitive is
  `(n/(a*(n+1)))*u*root(u,n)` on a continuous principal branch.
  `cubrt(u)` is the `n = 3` case. Order minus one uses `ln(u)/a`.
- Explicit `z^(1/n)` syntax denotes the complete family of `n` roots. MARS Lab displays every member of the family;
  for example, `(3+4i)^(1/2)` displays `{ 2+i, -2-i }`, while `sqrt(3+4i)` displays only `2+i`. Numeric evaluation
  of the underlying power node uses the principal member when a scalar value is required. MARS Lab also retains the
  complete branch family when differentiating explicit fractional powers and labels the numeric result card
  **Values** when it contains more than one branch.
- Exact complex principal roots are beautified into Cartesian surds when MARS
  can prove such a representation. For example, `root(117+44i,6)` becomes
  `½(2√3+1) + i(1-√3/2)`, whose numerical value is approximately
  `2.232050807568877 + 0.133974596215561i`. In contrast,
  `(117+44i)^(1/6)` retains the complete six-member root family.
- `expr_t *expr_floor(const expr_t *expr)` — floor
- `expr_t *expr_ceil(const expr_t *expr)` — ceiling
- `expr_t *expr_pow(const expr_t *expr, const number_t *exponent)` — `expr ^ exponent` (borrowed scalar numeric exponent)
- `expr_t *expr_pow_xp(const expr_t *base, const expr_t *exponent)` — `base ^ exponent`
- `expr_t *expr_new_finite_summation_range(const expr_t *term, const expr_t *index, const expr_t *lower, const expr_t *upper)` — construct an unevaluated finite sigma with inclusive bounds
- `expr_t *expr_new_finite_product_range(const expr_t *term, const expr_t *index, const expr_t *lower, const expr_t *upper)` — construct an unevaluated finite product with inclusive bounds

Principal roots use indexed radicals in Expression and Unbound output: `³√x`,
`⁴√x` and `¹²√x` represent `cubrt(x)`, `root(x,4)` and `root(x,12)`.
The square-root index is omitted. A single unadorned symbol needs no parentheses,
including Greek letters: `√x` and `³√α`. Compound radicands, subscripted or
multi-character names, and powered roots retain grouping where needed. The parser
accepts both bare and parenthesised forms, including in bindings. A bare radical
consumes the next atom only; use parentheses to include a sum, product or power
inside the radical. A multiplication
dot separates a preceding factor from an indexed radical so that its index cannot
be mistaken for that factor's exponent. Literal indices from 2 to `INT_MAX` use
this notation; symbolic or larger indices retain `root(value, order)`. Numeric
root evaluation accepts any finite, non-zero real or complex order, independently
of the notation used to display it.
These are principal **complex** roots, not the real-only odd-root convention.
Explicit fractional powers retain their complete-root-family meaning and are
not rewritten as principal radicals. Function output retains `cubrt`/`root`,
and TeX continues to use its existing indexed radicals.

This complete example prints three principal roots without evaluating `x`,
then simplifies three exact rational powers:

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "expression-t.h"

int main(void)
{
    const char *sources[] = {"cubrt(x)", "root(x,4)", "root(x,12)", "4^(3/2)", "9^(3/2)", "(9/4)^(3/2)"};
    for (size_t i = 0; i < sizeof(sources) / sizeof(*sources); ++i) {
        expr_t *expr = expr_from_string(sources[i], NULL);
        expr_t *simplified = expr_simplify(expr);
        if (!simplified) {
            expr_free(expr);
            return EXIT_FAILURE;
        }
        int bytes = fmt_print("{simplified:unbound}\n", FMT(simplified));
        expr_free(simplified);
        expr_free(expr);
        if (bytes < 0)
            return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
```

Output:

```text
³√x
⁴√x
¹²√x
8
27
²⁷⁄₈
```

The string grammar accepts `conj(z)` and `conjugate(z)` for complex
conjugation. TeX places an overbar over the complete conjugated argument,
including compound arguments and powered conjugates; Expression and Function
output retain the parseable function notation. Real and imaginary projections
use the two-letter Fraktur forms $\mathfrak{Re}$ and $\mathfrak{Im}$ in TeX across
all Lab modes, including transform conditions. A thin space separates these
projections from adjacent factors, including coefficients and powered projections.
The argument's opening brace sits immediately after the projection name or its
power, without TeX's automatic inner-delimiter gap.
Parseable text retains `Re`/`Im`
and Function output uses `realpart`/`imagpart`.
Exact rational constants retain stacked fractions in TeX, including beneath
radicals; long terminating decimals are not substituted into exact surd formulae.
Equal total coefficients of an expression and its conjugate are presented using
twice its real part, with any common numeric coefficient outside the projection.
Unequal coefficients retain conjugation; the formatter does not split off a
partial real-part term. This native structural rule preserves exact radicals
and applies consistently to TeX, Expression and Function output.
TeX omits unit scalar coefficients on conjugates and projections; a coefficient
of negative one is displayed as a minus sign, while standalone ones and other coefficients remain explicit.
Postfix `z^*` is equivalent. `abs(z)` and paired bars `|z|` are
also equivalent for every scalar type; for complex values and expressions
they denote the modulus `sqrt(z*z^*)`. An unmatched bar is a syntax error.
In Expression syntax, an opening modulus may follow another factor without a
multiplication sign, including inside function arguments. A bar following a
complete term inside a modulus closes that modulus; use explicit multiplication
or parentheses when an inner modulus would otherwise be ambiguous. Function
syntax continues to require explicit multiplication.

README examples (Value output):

| Input | Output |
| --- | --- |
| `{2\|t\| \| t=-3}` | `6` |
| `{\|t\|\|t+1\| \| t=-3}` | `6` |
| `{@F{exp(a\|t\|)} \| ω=1; a=-2}` | `0.8` |

The last transform requires `Re(-a)>0`, equivalently `Re(a)<0`.

These function names are resolved by the native expression parser's
collision-free lookup tables rather than by a client-side rewrite.

The function registry remains an inline, one-entry-per-line table in
`src/expression/expr_stringin.c`. Its 359 registered spellings occupy 359
distinct slots. Lookup samples seven fixed byte positions, reads one
displacement and probes one entry; it does not scan the registry, follow
collision chains or retry neighbouring slots. The final exact spelling
comparison rejects unregistered names even when their sampled characters
match a registered keyword. Keywords are bounded to 18 encoded bytes.
Unicode samples use the native string-view API rather than exposing storage.

The parser recognises call delimiters and power notation separately from
keyword lookup. It does not hash every ordinary prefix, and atom parsing
reuses the resolved function entry. The four call-only spellings retain their
existing visibility and use a separate direct dispatch rather than a scan.
The native parser tests verify every registered slot and guard unknown,
overlong and malformed names. Adding an alias requires updating the hash
placement and displacement data together, while retaining the aligned layout.

### Special Functions (owning)

- `expr_t *expr_abs(const expr_t *expr)` — absolute value
- `expr_t *expr_conj(const expr_t *expr)` — complex conjugate
- `expr_t *expr_hypot(const expr_t *left, const expr_t *right)` — sqrt(left² + right²)
- `expr_t *expr_erf(const expr_t *expr)` — error function
- `expr_t *expr_erfc(const expr_t *expr)` — complementary error function
- `expr_t *expr_erfinv(const expr_t *expr)` — inverse error function
- `expr_t *expr_erfcinv(const expr_t *expr)` — inverse complementary error function
- `expr_t *expr_gamma(const expr_t *expr)` — Γ(x)
- `expr_t *expr_lgamma(const expr_t *expr)` — ln|Γ(x)|. Positive-branch inverses: `expr_lgammainv(y)` and `expr_lgammainv_m1(y)`.
- `expr_t *expr_digamma(const expr_t *expr)` — ψ(x) = d/dx ln Γ(x). Selected inverse: `expr_digammainv(y)`.
- `expr_t *expr_qdigamma(const expr_t *q, const expr_t *expr)` — q-digamma ψ_q(x), with formal
  partial derivatives in both arguments and a formal primitive when no elementary antiderivative is available
- `expr_t *expr_trigamma(const expr_t *expr)` — ψ'(x). Selected inverse: `expr_trigammainv(y)`.
- `expr_t *expr_tetragamma(const expr_t *expr)` — ψ⁽²⁾(x), paired with `expr_tetragammainv(y)`
- `expr_t *expr_polygamma(unsigned int order, const expr_t *expr)` — ψ⁽ⁿ⁾(x)
- `expr_t *expr_zeta(const expr_t *s)` — Riemann zeta ζ(s). Selected inverse: `expr_zetainv(y)`.
- `expr_t *expr_zetap(const expr_t *s)` — derivative ζ′(s). Selected inverse: `expr_zetapinv(y)`.
- `expr_t *expr_zetah(const expr_t *s, const expr_t *a)` — Hurwitz zeta ζ(s, a)
- `expr_t *expr_zatahp(const expr_t *s, const expr_t *a)` — partial derivative ∂ζ(s, a)/∂s
- `expr_t *expr_gammainv(const expr_t *expr)` — Γ₀⁻¹(x), the increasing positive gamma inverse; `gammainv(1)` is 2
- `expr_t *expr_gammainv_m1(const expr_t *expr)` — Γ₋₁⁻¹(x), the decreasing positive gamma inverse; `gammainv_m1(1)` is 1
- `expr_t *expr_lgammainv_m1(const expr_t *expr)` — inverse lnΓ(x) on the decreasing positive branch
- `expr_t *expr_gammainc_lower(const expr_t *s, const expr_t *x)` — lower incomplete gamma γ(s, x)
- `expr_t *expr_gammainc_upper(const expr_t *s, const expr_t *x)` — upper incomplete gamma Γ(s, x)
- `expr_t *expr_gammainc_P(const expr_t *s, const expr_t *x)` — regularised lower incomplete gamma P(s, x)
- `expr_t *expr_gammainc_Q(const expr_t *s, const expr_t *x)` — regularised upper incomplete gamma Q(s, x)
- `expr_t *expr_lambert_w(const expr_t *expr)` — branch-choosing Lambert W/ProductLog helper
- `expr_t *expr_lambert_W0(const expr_t *expr)` — Lambert W principal branch W₀(x)
- `expr_t *expr_lambert_Wm1(const expr_t *expr)` — Lambert W branch W₋₁(x)
- `expr_t *expr_beta(const expr_t *left, const expr_t *right)` — $\mathrm B(a,b)$;
  Expression style uses `B`, TeX uses $\mathrm B$, and Function style uses `beta`.
  The parser accepts `beta`, `B`, and Greek capital beta `Β`.
- `expr_t *expr_logbeta(const expr_t *left, const expr_t *right)` — ln B(a, b); Expression style writes
  `lnB(a, b)`, Function style writes `logbeta(a, b)`, and `logbeta(a, b)` is also accepted as expression input
- `expr_t *expr_beta_pdf(const expr_t *x, const expr_t *a, const expr_t *b)` — beta distribution PDF
- `expr_t *expr_logbeta_pdf(const expr_t *x, const expr_t *a, const expr_t *b)` — log beta distribution PDF
- `expr_t *expr_binomial(const expr_t *n, const expr_t *k)` — binomial coefficient
- `expr_t *expr_normal_pdf(const expr_t *expr)` — standard normal PDF φ(x). Selected inverse: `expr_normal_pdfinv(y)`.
- `expr_t *expr_normal_cdf(const expr_t *expr)` — standard normal CDF Φ(x)
- `expr_t *expr_normal_logpdf(const expr_t *expr)` — ln φ(x). Selected inverse: `expr_normal_logpdfinv(y)`.
- `expr_t *expr_Ei(const expr_t *expr)` — Ei(x), exponential integral. Selected inverse: `expr_invEi(y)`.
- `expr_t *expr_Li(const expr_t *expr)` — Li(x), logarithmic integral on the principal branch. Selected inverse: `expr_invLi(y)`.
- `expr_t *expr_E1(const expr_t *expr)` — E₁(x), exponential integral. Selected inverse: `expr_invE1(y)`.
- `expr_t *expr_dilog(const expr_t *expr)` — principal dilogarithm Li₂(x). Selected inverse: `expr_diloginv(y)`.
- `expr_t *expr_clausen2(const expr_t *argument)` — order-two Clausen function, with native differentiation, integration and summation support. Selected inverse: `expr_clausen2inv(y)`.
- `expr_t *expr_clausen(unsigned long order, const expr_t *argument)` — positive integer-order Clausen family
- `expr_t *expr_polylog1(const expr_t *expr)` — order-one polylogarithm Li₁(x) = −Log(1−x), with dedicated derivative, reverse-mode and antiderivative operations. Selected inverse: `expr_polylog1inv(y)`.
- `expr_t *expr_polylog(unsigned int order, const expr_t *expr)` — polylogarithm Liₙ(x) for non-negative integer orders currently supported by the implementation
- `expr_t *expr_harmonic_poly(const expr_t *degree, const expr_t *argument)` — native harmonic polynomial Hₙ(x) = Σₖ₌₁ⁿ xᵏ/k with a symbolic degree expression
- `expr_t *expr_lerch_phi(const expr_t *z, const expr_t *s, const expr_t *a)` — Lerch transcendent Φ(z,s,a), with derivatives in all three arguments
- `expr_t *expr_legendre_chi(unsigned int order, const expr_t *expr)` — Legendre chi χₙ(x) for non-negative integer orders currently supported by the implementation
- `expr_t *expr_bessel_J(const expr_t *order, const expr_t *argument)` — Bessel function of the first kind J_order(argument), with a symbolic real order
- `expr_t *expr_bessel_Y(const expr_t *order, const expr_t *argument)` — Bessel function of the second kind Y_order(argument), with a symbolic real order
- `expr_t *expr_lommel_S(const expr_t *mu, const expr_t *nu, const expr_t *argument)` — lower-case Lommel function s_mu,nu(argument); differentiation with respect to the argument is supported
- `expr_t *expr_appell_F1(const expr_t *a, const expr_t *b1, const expr_t *b2, const expr_t *c, const expr_t *x, const expr_t *y)` — Appell hypergeometric function F₁(a; b₁, b₂; c; x, y)
- `expr_appell_F2(a, b1, b2, c1, c2, x, y)` — F₂(a; b₁, b₂; c₁, c₂; x, y).
- `expr_appell_F3(a1, a2, b1, b2, c, x, y)` — F₃(a₁, a₂; b₁, b₂; c; x, y).
- `expr_appell_F4(a, b, c1, c2, x, y)` — F₄(a, b; c₁, c₂; x, y).

These constructors retain borrowed `const expr_t *` arguments and return an owned expression,
released with `expr_free()`, or NULL for invalid arguments. All four Appell functions use shared
argument-list nodes internally. Argument differentiation uses contiguous parameter shifts and
the chain rule; parameter derivatives remain formal. Integration supports a single affine variable
argument when the decremented parameters and inverse coefficient are provably valid; otherwise
the ordinary formal integral is retained. Finite sums use normal native summation and bindings.

F₂–F₄ accept the aliases `appell_Fn`, `appellfn`, `Fn`, `fn`, `F_n` and the subscripted `F₂`,
`F₃`, `F₄`, with `n` replaced by 2, 3 or 4. Native mathematical output groups parameter lists
with semicolons, Function output uses the canonical `appellfn(...)` spelling, and TeX renders
the corresponding subscripted F. Numerical evaluation follows the scalar convergence regions
and failure guards in [number](number.md#appell-functions-f₂-f₃-and-f₄), which also supplies a
runnable example and its output.
- `expr_t *expr_lauricella_F(const expr_t *a, size_t variable_count, const expr_t *const *b, const expr_t *c, const expr_t *const *x)` — Lauricella F_D in `variable_count` variables; Appell F₁ is the two-variable member of this family
- `expr_t *expr_hypergeometric_pFq(size_t upper_count, const expr_t *const *upper, size_t lower_count, const expr_t *const *lower, const expr_t *argument)` — generalised hypergeometric pFq with explicit upper and lower parameter arrays

The parser accepts `Li1(x)` and `Li₁(x)` for the dedicated order-one
polylogarithm node. Mathematical styles render Li₁(x), while
`style_FUNCTION` emits `li1(x)`. Its derivative is `x'/(1-x)`, and direct
integration of `Li1(x)` gives `(1-x)ln(1-x)-(1-x)`. The general
`polylog(1,x)` evaluator uses the same numerical identity without replacing
the dedicated node or its calculus operations.

The parser accepts `lerch_phi(z,s,a)`, `LerchPhi(z,s,a)` and `Φ(z,s,a)`.
`style_EXPRESSION` uses the capital-phi form `Φ(z,s,a)`, `style_FUNCTION` uses
`lerchphi(z,s,a)`, and TeX uses $\Phi$. Numerical evaluation is limited to the
implemented defining-series domain and exact reductions; unsupported analytic
continuations remain unavailable instead of silently selecting a branch.

The parser accepts `Hn(n, x)`, `harmonic_poly(n, x)`, and `harmonicpoly(n, x)`. Mathematical
styles render the former as Hₙ(x); `style_FUNCTION` emits the typeable
`harmonicpoly(n, x)` spelling. For a degree independent of `x`, symbolic
differentiation uses `(1 - x^n)/(1 - x)`, and direct integration uses
`x*Hn(n, x) - Hn(n + 1, x) + x`. These rules remain available under repeated
differentiation.

#### Selected special-function inverses

The following APIs share the [number module's selected inverse branches](number.md#selected-special-function-inverses):

| Family | APIs |
| --- | --- |
| Zeta | `expr_zetainv`, `expr_zetapinv`, `expr_invzetah_s`, `expr_invzetah_a` |
| Indexed zeta | `expr_zetainvn(y, n)`; parser aliases `zetainvn`, `zetainv_n` and `ζₙ⁻¹`. |
| Gamma | `expr_digammainv`, `expr_trigammainv`, `expr_tetragammainv`, `expr_gammainv`, `expr_gammainv_m1`, `expr_lgammainv`, `expr_lgammainv_m1`, `expr_factorialinv` |
| Exponential integrals | `expr_invE1`, `expr_invEi`, `expr_invLi` |
| Polylogarithms | `expr_diloginv`, `expr_polylog1inv`, `expr_clausen2inv` |
| Density and signal | `expr_normal_pdfinv`, `expr_normal_logpdfinv`, `expr_invsinc` |

The indexed inverse follows [Number's height ordering and limits](number.md#selected-special-function-inverses).
Its two arguments are target first, non-zero integral index second. TeX puts the actual index beneath ζ⁻¹;
Expression output uses the symbolic alias and Function output uses `zetainvn`.
With a fixed index and a simple root on a region without an ordering change, its target derivative is
the reciprocal of ζ′ at that root. The derivative excludes target 1: its pointwise height ordering is
discontinuous there because other preimages escape to arbitrarily large positive real parts.
Inverse integration by parts retains the same index; finite sums use
the ordinary native term evaluator. Differentiating a variable-dependent discrete index is undefined.

Unary constructors accept a borrowed `const expr_t *` target. The two Hurwitz
constructors accept target and fixed-parameter expressions. They retain their
operands and return owned expressions, released with `expr_free()`; a missing
operand or allocation failure returns NULL. Scalar domain failures evaluate to NaN.

The parser recognises the canonical names above without their `expr_` prefix,
along with `Γ₀⁻¹`, `Γ₋₁⁻¹`, `lnΓ₀⁻¹`, `lnΓ₋₁⁻¹`, `ζ⁻¹`, `ψ⁻¹`, `ψ⁽¹⁾⁻¹`, `ψ⁽²⁾⁻¹`, `Li₂⁻¹` and `Cl₂⁻¹`. Expression output uses these mathematical
spellings where available; Function output uses the canonical callable names. TeX preserves the corresponding
function symbols and inverse notation. The generated
perfect hash has no empty function slots. Run
`make regenerate-expression-functions` after editing the shared function registry.

`Γ⁻¹` also names the principal `gammainv` branch. The indexed gamma aliases
render as $\Gamma_0^{-1}$ and $\Gamma_{-1}^{-1}$; the log-gamma aliases render
as $(\ln\Gamma)_0^{-1}$ and $(\ln\Gamma)_{-1}^{-1}$, expressing the inverse of
log gamma. They do not mean the logarithm of an inverse gamma value.
The [gamma branch example](number.md#selected-special-function-inverses) shows
both positive roots and their log-gamma counterparts. Derivatives preserve the
selected branch: `gammainv_m1'(y) = 1/(y*digamma(gammainv_m1(y)))` and
`lgammainv_m1'(y) = 1/digamma(lgammainv_m1(y))`. These derivatives are singular
at the shared positive minimum.

Forward and inverse operations share the same operator properties as the trigonometric family.
Each operation has its own numerical evaluation callback; shared inverse calculus
uses its recorded forward relationship and branch anchor. These relationships
also supply inverse notation and domain-aware composition rules, so calculus and
rendering use the same operation definitions.
For example, `zeta^-1(y)` constructs `zetainv(y)`. Two-argument inverse notation
requires an explicit recovered coordinate, using `invzetah_s` or `invzetah_a`.

Derivatives follow the implicit function theorem: for the selected branch g = f⁻¹,
g′(y) = 1/f′(g(y)) wherever f′ is non-zero. Thus `zetainv'(x)` is
`1/zetap(zetainv(x))`, using the existing zeta derivative. The same rule handles
a varying Hurwitz parameter through implicit partial derivatives. The inverse nodes support reverse differentiation
and finite numerical sums. An affine inverse argument has an integration-by-parts
primitive; a forward integral remains explicit when no supported closed form
exists. Higher derivatives of zeta can remain formal. These operations do not
cancel restricted forward/inverse compositions unconditionally.
For example, `zetainv(zeta(2))` evaluates to 2;
`zetainv(zeta(-2))` selects the first upper nontrivial zero rather than −2. Likewise,
`normal_pdfinv(normal_pdf(-2))` returns the selected root +2.

#### Clausen functions

`expr_clausen2(argument)` constructs the order-two Clausen function;
`expr_clausen(order, argument)` constructs a fixed positive integer order.
In MARS Lab input, **`clausen(x)` and `clausen2(x)` are aliases for
the same order-two function, Cl₂(x)**. Use `Cl(n,x)` or `cl(n,x)` to
choose another order: `Cl(2,x)` is equivalent to those aliases, whereas
`Cl(3,x)` is the distinct order-three function. The C API always requires
an explicit order for `expr_clausen`; its name alone does not select order two.

Arguments are angles in radians. Even orders use the real sine Fourier
series and odd orders the cosine Fourier series; numerical evaluation uses
the real or holomorphic semantics of [the number API](number.md#clausen-functions).

The parser accepts `Cl2`, `cl2`, `Cl₂`, `cl₂`, `clausen`, `Clausen`,
`clausen2`, `Clausen2` and `clausen_2` for order two, and `Cl(n,x)` or
`cl(n,x)` for the general family. Expression text displays `Cl₂`; function
notation uses `clausen2`; TeX uses $\operatorname{Cl}_{2}$. General orders
display the corresponding subscript in TeX. The standard abbreviation is
Latin, so there is no Greek alias.

For `n >= 2`, the derivative is `(-1)^n*Cl(n-1,x)`; the derivative of order
one is `-cot(x/2)/2`. An antiderivative of `Cl(n,x)` is
`(-1)^(n+1)*Cl(n+1,x)`. Affine arguments include their chain-rule factors,
and symbolic and reverse-mode differentiation are supported.

The integrator reduces logarithms of affine sine and cosine to order-two
Clausen functions. Plain real logarithms require positive arguments;
logarithms of absolute values are valid between consecutive zeros.
Differential-equation solvers use this same native integration API; see
the tested [tangent-forced PDE example](diffequation.md) for its real closed
form and domain.

The summation engine recognises the defining infinite Fourier series where
the angle is provably real and the series converges. It also recognises a
complete finite period of equally spaced Clausen arguments. It does not
apply real Fourier identities to unproved complex bindings.

### Value-Only Functions (owning)

These functions evaluate through `number_t` and can be parsed by MARS Lab, but
they are not differentiable. Front-ends can call `expr_is_differentiable(...)` to
decide whether derivative controls should be shown. This check follows the actual
arguments of supported multi-argument functions, including `lambert_S`, Lerch Φ
and Appell F₁–F₄. Internal argument storage does not disable calculus controls;
a value-only operation nested in an argument disables them only when it depends
on a variable. Fixed coefficients such as `factorial(1000)` in
`x*factorial(1000)` retain calculus support. Supplying a numerical value for a
variable does not make a discrete operation differentiable.

- `expr_t *expr_factorial(const expr_t *n)` — exact factorial; parser shorthand `n!` lowers to `gamma(n + 1)` for differentiable symbolic inputs
- `expr_t *expr_fibonacci(const expr_t *n)` — exact Fibonacci number
- `expr_t *expr_partition(const expr_t *n)` — exact integer partition count p(n)
- `expr_t *expr_isqrt(const expr_t *n)` — exact integer square root
- `expr_t *expr_gcd(const expr_t *a, const expr_t *b)` — greatest common divisor
- `expr_t *expr_lcm(const expr_t *a, const expr_t *b)` — least common multiple
- `expr_t *expr_mod(const expr_t *a, const expr_t *b)` — exact integer remainder
- `expr_t *expr_modinv(const expr_t *a, const expr_t *b)` — modular inverse
- `expr_t *expr_powmod(const expr_t *base, const expr_t *exponent, const expr_t *modulus)` — exact modular exponentiation
- `expr_t *expr_bit_length(const expr_t *value)` — bit length of the absolute integer magnitude
- `expr_t *expr_set_bit(const expr_t *value, const expr_t *index)` — set a zero-based bit
- `expr_t *expr_clear_bit(const expr_t *value, const expr_t *index)` — clear a zero-based bit
- `expr_t *expr_test_bit(const expr_t *value, const expr_t *index)` — test a bit, returning zero or one
- `expr_t *expr_prove_prime(const expr_t *value)` — proven prime (one), composite (zero), or unproved (minus one)
- `expr_t *expr_divmod(const expr_t *value, const expr_t *divisor, const expr_t *component)` — quotient (zero) or remainder (one)
- `expr_t *expr_gcdext(const expr_t *a, const expr_t *b, const expr_t *component)` — GCD (zero) or Bézout coefficients (one and two)
- `expr_t *expr_is_prime(const expr_t *n)` — primality predicate as a numeric value
- `expr_t *expr_next_prime(const expr_t *n)` — next prime
- `expr_t *expr_prev_prime(const expr_t *n)` — previous prime
- `expr_t *expr_bit_and(const expr_t *a, const expr_t *b)` — bitwise AND
- `expr_t *expr_bit_or(const expr_t *a, const expr_t *b)` — bitwise OR
- `expr_t *expr_bit_xor(const expr_t *a, const expr_t *b)` — bitwise XOR
- `expr_t *expr_bit_not(const expr_t *a)` — bitwise NOT over the active bit width
- `expr_t *expr_shl(const expr_t *a, const expr_t *bits)` — left shift
- `expr_t *expr_shr(const expr_t *a, const expr_t *bits)` — right shift
- `expr_t *expr_factors(const expr_t *n)` — factorise an exact integer and return
  an expression DAG whose constant bindings hold the prime factors

These functions are available directly in MARS Lab Expression mode.
`powmod(base,exponent,modulus)` keeps arbitrary-width exact integers throughout,
without constructing the unreduced power. Its exponent must be non-negative and
its modulus positive. Bit indices must be non-negative exact integers
representable by `size_t`. Invalid numerical arguments produce `NAN`. These
discrete operations have no continuous derivative with respect to their operands.
A call independent of the differentiation variable is treated as a constant;
variable-dependent discrete differentiation returns `NAN`. Finite sums evaluate
their integer arguments at each index, and constant calls can be integrated.

Multi-result C routines use an explicit scalar component selector in expressions.
`divmod(a,b,0)` selects the truncated quotient and `divmod(a,b,1)` its remainder.
The components of `gcdext(a,b,k)` are `g`, `s` and `t` for `k=0,1,2`, satisfying
`a*s+b*t=g`. Likewise, `sincos(x,0)` and `sincos(x,1)` select sine and cosine;
`sinhcosh(x,0)` and `sinhcosh(x,1)` select their hyperbolic counterparts. The
paired trigonometric selectors must be literal zero or one.

Numerical API spellings also include `add`, `sub`, `mul`, `div`, `neg`, `inv`,
`sqr`, `add_long`, `mul_long`, `pow_int`, `pow10`, `ldexp`, `mul_pow10`, `arg`,
`bit_and`, `bit_or`, `bit_xor`, `bit_not`, `polylog1` and `tetragamma`.
Convenience spellings lower to ordinary symbolic operations; for instance,
`tetragamma(x)` uses `polygamma(2,x)`, and `ldexp(x,n)` uses `x*2^n`.
`clausen(angle)` retains its order-two meaning, whilst `clausen(order,angle)`
selects the general integral order. Numerical calls also work inside bindings,
retaining their source for recomputation when precision increases.

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "expression-t.h"

int main(void)
{
    NUM_SCOPE(readme_numbers);

    const char *sources[] = {"powmod(4,13,497)", "bit_length(2^1024)", "test_bit(set_bit(0,701),701)",
                             "divmod(17,5,0)", "divmod(17,5,1)", "gcdext(30,21,0)"};
    for (size_t i = 0; i < sizeof sources / sizeof *sources; ++i) {
        expr_t *expression = expr_from_string(sources[i], NULL);
        number_t value = expression ? expr_eval(expression) : NUM_NAN;
        int printed = fmt_print("{source} = {value}\n", FMT(source, sources[i]), FMT(value));
        bool ok = expression && !num_is_nan(value) && printed >= 0;
        num_destroy(&value);
        expr_free(expression);
        if (!ok)
            return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
```

Output:

```text
powmod(4,13,497) = 445
bit_length(2^1024) = 1025
test_bit(set_bit(0,701),701) = 1
divmod(17,5,0) = 3
divmod(17,5,1) = 2
gcdext(30,21,0) = 3
```

Factorisation has no fixed operand bit-length cutoff. The prime factors remain
named constant bindings so later simplification preserves their product rather
than multiplying it back into the original integer. Runtime depends on the
factor structure. For example, this 1,215-bit integer factors as
$2^{512}3^{256}5^{128}$:

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "expression-t.h"

int main(void)
{
    expr_t *expression = expr_from_string("factors(2^512*3^256*5^128)", NULL);
    int status = expression && fmt_print("{expression}\n", FMT(expression)) >= 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    expr_free(expression);
    return status;
}
```

Output:

```text
{ a₀⁵¹²·a₁²⁵⁶·a₂¹²⁸ | ; a₀ = 2, a₁ = 3, a₂ = 5 }
```

### Lifetime Management

- `void expr_free(expr_t *expr)` — decrement refcount; free the node and recursively its children when it reaches zero. Must be called exactly once per owning handle.

### Assumptions and binding snapshots

Use the separate [`expr_context_t` module](expr_context.md) to distinguish explicit
assumptions from current numerical bindings and to mark symbols as free or as
parameters for display purposes. It owns independent snapshots and delegates
symbolic simplification to this module without substituting parameter values into
the displayed formula. Recompute from the original expression after changing a
context; previously simplified snapshots are not generic identities.

Numerical reverse-mode derivatives of `erf`, `erfc` and their inverses realise
their Gaussian coefficients at the current operand/adjoint precision. Warming
constant caches during an earlier double-precision calculation must not reduce
the accuracy of a later higher-precision derivative.

### String Conversion

The native formatter keeps its public conversion, printing and serialisation
entry points in `expr_stringout.c`. Recursive native and Function body
emitters remain in expression. The TeX backend, including calculus, binding values,
operation symbols and special-function notation, lives in `src/TeX/`. Controlled
rendering interfaces share native structure without duplicating parsing or solving.
TeX binding envelopes and derivation layouts are owned by that backend; rendering
scopes remain thread-local.

Explicit univariate power series with an `O(...)` remainder are rendered in
ascending powers of the expansion variable (or its shift), with the remainder
last. This ordering is shared by expression, unbound, TeX, and function styles;
ordinary polynomial expressions retain their usual degree ordering.

- `string_t *expr_to_text(const expr_t *expr, style_t style)` — serialise the expression; `style` is `style_FUNCTION`, `style_EXPRESSION`, `style_LATEX`, or `style_UNBOUND`. In expression style, `sqrt(...)` is printed as `√(...)` and `abs(...)` as `|...|`. `style_UNBOUND` returns the expression body before the `{ body | bindings }` wrapper is added. Returns a newly allocated string; the caller must release it with `string_free(...)`.
- `void expr_print(const expr_t *expr)` — print the expression to stdout in `style_EXPRESSION` format

`style_FUNCTION` prints a small MARS evaluable sketch. Untyped parameters are
treated as differentiable variables, while `const` parameters and declarations
are non-differentiable constants. Scalar and array bindings use the same
structure: array parameters are introduced with `array`, array constants with
`array const`, and both known and unknown bindings are declared before the final
`output(expr(...))` call. A compact `.` denotes multiplication within a line,
and `/` is likewise written without surrounding spaces. A `.` followed by
whitespace or end of input terminates a statement. Consequently, several
statements may share a line when whitespace separates them. Unknown scalars use
`?`; `[]` and `[?]` both denote an
unspecified array and are serialised canonically as `[?]`. Symbolic assignment
values use input aliases such as `@pi`. Positive and negative infinity use
`@inf` and `-@inf` throughout Function output, including integral bounds and
binding declarations; mathematical output retains the infinity symbol.

Formal derivatives in Function style use the registered lowercase `derivative` callable,
with explicit coordinate and non-negative integer order. Repeated coordinates
share an order; mixed derivatives nest calls in differentiation order. The
three-argument form preserves an unevaluated derivative, including its coordinate
metadata, rather than treating a dependent symbol as an unrelated constant.
The existing two-argument form retains its symbolic-order meaning. The input
aliases `Derivative` and `ordered_derivative` remain accepted.

| Expression input | Function-style body |
| --- | --- |
| `Dk(step(k)*ln(abs(k)))` | `derivative(step(k).ln(abs(k)), k, 1)` |
| `{Dkk(delta(k)) \| k=?}` | `derivative(delta(k), k, 2)` |

Expression and TeX styles retain their mathematical derivative notation;
Function style does not generate variable-specific callable names such as `Dk`.

Integral transforms likewise use lowercase Function-style callables. The
capitalised spellings remain input aliases. Each call takes the operand, source
coordinate and target coordinate in that order, with the source locally bound.
Resolved transforms render their resulting algebra; unresolved transforms retain
these calls without changing their mathematical conditions or normalisation.

| Input | Function-style body |
| --- | --- |
| `Fourier(f(t), t, @omega)` | `fourier(f(t), t, @omega)` |
| `InverseFourier(F(@omega), @omega, t)` | `inversefourier(F(@omega), @omega, t)` |
| `Laplace(f(t), t, s)` | `laplace(f(t), t, s)` |
| `InverseLaplace(F(s), s, t)` | `inverselaplace(F(s), s, t)` |

Function style writes exact fractions in typeable ASCII `numerator/denominator`
form. For example, a mathematical card may display `³⁄₁₁`, while the corresponding
generated function writes `3/11`.

Before emitting the return statement, Function style traverses the expression
DAG and gives shared non-trivial nodes intermediate names in dependency order.
Constant intermediates use `c1`, `c2`, and so on, while intermediates that
depend on variables use `v1`, `v2`, and so on. Constant intermediates are
grouped before variable-dependent intermediates wherever their dependencies
allow it. This keeps repeated work visible and makes the generated function
suitable for later differentiation. Descriptive identifiers such as
`$[sqrt(2)]` remain valid input aliases for bracketed names and are
canonicalised to `[sqrt(2)]`, but Function-style output does not generate the
`$[...]` form.

Multi-character symbols use ordinary bare identifiers in Function output when
they can be read back unchanged. Brackets remain in Expression output and remain
available in Function input. Function output retains brackets for names containing
spaces or punctuation, language keywords, and spellings that would otherwise be
read as built-in constants or Greek aliases.

LaTeX output displays multi-character symbols as single italic identifiers,
without the square brackets required by Expression syntax. This applies equally
to their occurrences in powers, calculus notation and binding annotations;
single-letter symbols, Greek letters and subscripts retain their usual notation.
A small centred multiplication dot separates a multi-character identifier,
including its powers, from adjacent factors so that their names do not run together.
Products of single-letter symbols retain their existing notation.

Built-in function names in `style_FUNCTION` use canonical concatenated lowercase
spellings, such as `normalpdf`, `gammainclower`, `besselj`, `lerchphi`,
`besseli`, `besselk`, `struveh`, `struvel`, `hypergeometricpfq`, and the bit operations `and`, `or`, `xor`, `not`, `shl`,
and `shr`. Existing mixed-case and underscore spellings remain accepted as
Expression input aliases and retain their mathematical rendering in other
styles.

MARS Lab applies presentation-only syntax colouring to this text: function
names are bold turquoise and their matching call brackets are non-bold gold.
Grouping brackets retain the ordinary text colour, and copied Function text is
unchanged.

Function-style ordinary comments use backticks. One backtick opens a delimited
comment and the next unescaped backtick closes it; the comment may span lines.
Two consecutive opening backticks introduce a line comment that ends at a
newline or end of input. The lexer applies longest-match, so two backticks always
open a line comment rather than representing an empty delimited comment. A
backslash escapes a literal backtick within a delimited comment. Comments behave
as whitespace before full-stop statement termination is interpreted.

The differential-equation module uses a private parser variant that accepts
undeclared symbolic calls while retaining implicit multiplication for scalar
bindings. This leaves ordinary Expression and Function input unchanged; see
[symbolic wave data](diffequation.md#forced-one-dimensional-wave-initial-value-problems).

Unevaluated integral nodes are
printed in function form as `@S^upper integrand d<dummy>` and in
expression form as `∫^upper integrand d<dummy>`; for example,
`∫^x exp(cosh(t))·dt`:

```text
expression expr(x, y, const c₀) {
    return tan(c₀.x.y / 2).
}

x = 3.29929295579108949982756921421358070866178174810740656177232818327906094186165.
y = 3.29929295579108949982756921421358070866178174810740656177232818327906094186165.
const c₀ = @eulermascheroni.
output(expr(x, y, c₀)).
```

### Additive Ellipsis Series

The native parser recognises an ellipsis only when the surrounding additive
terms establish a single exact model. Geometric and inverse-index-power forms
use their corresponding identities. Otherwise, MARS constructs the unique
Lagrange polynomial `P(k)` through the supplied coefficient terms, verifies
that the written terminal term agrees with `P(N)`, and lowers the series to
`Σ(k=1..N) P(k)`. The TeX derivation joins that sigma form and its simplified
result in a single-line identity; conditional alternatives retain their case layout.
If an endpoint is already named `n`, the dummy
index changes to `k`, `j`, `m`, or `l` so that the two bindings cannot collide.

Function progressions accept both named and literal positive-integer endpoints.
Circular and hyperbolic sine/cosine series use the same closed-form identities in
either case, including their removable zero-angle limits. Reciprocal-index-weighted
series and other supported unary functions retain their finite sigma forms where
no closed form applies. Every supplied prefix term must have the expected
consecutive argument; a literal endpoint must follow that prefix, and fractional,
negative or mismatched terminal indices are rejected.

[MARS Lab plot titles](mars-lab.md#native-function-plots) retain this source sigma
notation without appending the derivation or replacing it with a closed-form
function name. Recognition remains in the native expression module; TeX generation is delegated
to the native TeX backend; the browser does not interpret the series.

For the inverse-power family `Σ(k=1..n) 1/k^p`, the generic finite expression
is `ζ(p) - ζ(p, n + 1)` away from `p = 1`. At `p = 1`, both zeta terms have a
pole and only their combined removable-singularity limit is finite; that limit
is `digamma(n + 1) + gamma`. With `p` unset, the TeX derivation therefore
displays separate `p = 1` and `p != 1` branches while the generic expression
and function use `zeta(p) - zetah(p, n + 1)`. When the input supplies `p = 1`,
native MARS marks that domain-required specialisation and all three algebraic
cards use `digamma(n + 1) + gamma`; its sigma derivation likewise specialises
the summand to `1/k` rather than retaining `1/k^p`. MARS also selects
domain-safe alternatives when applicable: the Faulhaber polynomial at a
non-positive integer `p`, and
the familiar `pi^2/6 - trigamma(n + 1)` at `p = 2`. With `n = inf`, the
inverse-square series simplifies exactly to `pi^2/6`, while another real
exponent `p > 1` evaluates to `zeta(p)`; a non-convergent infinite series has
no finite value. The endpoint may be supplied through a binding such as
`n = inf`, or directly in the terminal term, as in
`1 + 1/2^2 + 1/3^2 + ... + 1/inf^2`.
The direct-power family `Σ(k=1..n) k^p` similarly becomes
`ζ(-p) - ζ(-p, n + 1)`; non-negative integer exponents evaluate through the
corresponding Faulhaber polynomial.
Symbolic exponents accept either a named endpoint or a literal positive-integer
endpoint. The first unit term may retain its explicit power, including reciprocal
and negative-exponent spellings. A literal endpoint must follow the supplied
consecutive prefix; inconsistent exponents, skipped indices and fractional
endpoints are rejected rather than guessed.
An open-ended consecutive prefix also accepts an unset symbolic exponent.
Every supplied term must agree with the inferred consecutive indices. The
result retains a native sum node and its convergence domain. Evaluation uses
Riemann zeta for starts at one or two, or Hurwitz zeta for later starts, only
when the real part of the zeta argument exceeds one. Outside that domain no
convergent numerical value is supplied, including after bindings change.
Explicit `sum` and `@Z` forms follow the same rule. Analytic continuation is
available through an explicit zeta expression, not an implicit reinterpretation
of the sum.
In Expression mode, the Lab's Rendered TeX card also displays the corresponding
Riemann or Hurwitz zeta identity with its real-part convergence restriction.
The Expression card retains the sum. For a recognised infinite power sum at the
function's root, Function output emits an explicit real-part convergence check:
the convergent branch returns the zeta closed form, while the other branch returns
`@nan` with a comment explaining that the series has no convergent value there.
The check uses the symbolic order, not its supplied binding. This guarded
representation does not extend the domain used by the Value card. Finite sums
and unrecognised infinite sums keep their existing Function representations,
except that a finite Riemann/Hurwitz zeta difference emits its removable-pole
case explicitly: at order one it returns the endpoint's digamma plus Euler's
constant, and otherwise returns the zeta difference. This is not an infinite-sum
convergence restriction; finite power sums do not require real part greater than
one. The guard remains symbolic even when an order binding is supplied.
For these finite zeta differences, the Lab's Expression card displays two
conditioned expressions on separate lines. Each uses the differential-equation
layout: body, a vertical bar, variable bindings, constant bindings and conditions,
with semicolons separating the three latter sections. Both lines repeat the
bindings; the first carries order equal to one and the second order unequal to
one. The native renderer supplies the entire display. This is currently a
display-only case listing, not new expression input syntax: the editor and
Use as input retain the original parseable expression.
The editable input bindings remain separate from the result-card bindings:
selecting a special-case result must not remove a parameter from the original
input's binding boxes.
Known limitation: a supplied order of one can still select the harmonic-number
formula before rendering, removing the generic case split from the result cards.
The TeX identity then omits its required order-one condition. The numerical value
is unaffected, but preserving the symbolic conditions across this path remains
outstanding.
Finite prime-power prefixes beginning with the primes two, three and five are
also recognised, provided every written prime is consecutive and the terminal
prime lies beyond the prefix. They become native finite sums filtered by the
existing primality predicate, not ordinary zeta differences. Direct powers,
reciprocal powers and negative symbolic exponents share this recognition;
supplied exponent bindings affect only the numerical Value card.
The endpoint may also be a named prime bound. It remains symbolic in all
algebraic cards, appears as an input binding, and enables numerical evaluation
once its value and the exponent are supplied. The dummy summation index is
chosen independently so it cannot capture the endpoint or exponent binding.
Writing the inverse-power family with negative exponents, as in `1 + 2^-p +
3^-p + ... + n^-p`, produces the same sigma form, closed form and calculus
operations as `1 + 1/2^p + 1/3^p + ... + 1/n^p`.
Symbolic geometric endpoints are also recognised directly: `1 + 3 + 9 + 27 +
... + 3^(n - 1)` becomes `Σ(k=0..n-1) 3^k = (3^n - 1)/2`, and therefore
evaluates to `29524` when `n = 10`.
The Rendered TeX, Expression and Function cards all come from this same native
simplified expression, while only the Value card substitutes supplied
bindings.

### Parsing

- `expr_t *expr_from_string(const char *s, expr_bindings_t **bnd_out)` — construct an `expr_t` from either bare shorthand or the wrapped format produced by `expr_to_text(..., style_EXPRESSION)`. The parser preserves the written expression shape while canonicalising notation; call `expr_simplify(...)` explicitly for algebraic simplification. When `bnd_out` is non-NULL and the parse is symbolic, the parser also returns an opaque bindings object.
- `expr_t *expr_from_string_with_derivation_TeX(const char *s, expr_bindings_t **bnd_out, string_t **derivation_TeX_out)` — parse the same grammar and additionally return the owning native sigma derivation when the input contains a recognised finite ellipsis series; otherwise the derivation output is `NULL`
- `expr_t *expr_bindings_get(expr_bindings_t *bnd, const char *name)` — find a returned symbolic binding by name; lookup accepts the same normalisation rules as parsing, so aliases like `@pi`/`π`, `@phi`/`φ`, `@gamma`/`γ`, and `@tau`/`τ` all resolve to the same binding
- `void expr_bindings_free(expr_bindings_t *bnd)` — destroy a bindings object returned by `expr_from_string(...)`

  ```
  expr
  { expr }
  { expr | x₀ = val, ...; [name] = val, ... }
  ```

  Bare `expr` is equivalent to `{ expr }`. MARS itself infers the binding
  names and classifications; callers should pass the original text unchanged.
  Variables appear before the `;`; named constants appear after it.
  If there is no `;`, all bindings are treated as variables.
  If the binding section begins with `;`, all bindings are treated as named constants.
  If there is no binding section and the expression still contains symbolic
  names, `expr_from_string(...)` infers them from mathematical conventions and
  initialises every discovered symbol to `NaN`.
  Returns an owning handle on success, or NULL on error (details written to stderr).

  Accepted shorthand in the string:
  - `x_0` for subscript x₀
  - trailing ASCII digits are canonicalised to Unicode subscripts, so
    `a1`, `a12`, and `@pi2` normalise to `a₁`, `a₁₂`, and `π₂`
  - `*` for explicit multiplication
  - `.` as an ASCII multiplication stand-in when it appears between factors,
    so `x.y` parses like `x·y` while decimal numerals such as `1.5` remain
    decimal numbers
  - `^N` or `^1.5` for ASCII exponents after a variable, constant, or parenthesised sub-expression
  - `sin^2(x)` style ASCII exponents on function names
  - postfix factorial `x!`, which lowers to `gamma(x + 1)` when it remains
    symbolic and differentiable
  - additive ellipsis series such as `a₁ + a₂ + a₃ + ... + aₙ`; the native
    parser selects an exact geometric, inverse-index-power, or Lagrange-
    interpolated polynomial term model from the supplied terms and endpoint
  - literal unevaluated integral forms `integral(f_expr, t, x)`,
    `∫^x f(t)dt`, `∫^x f(t)*dt`, and `∫^x f(t)·dt`; the spaced form
    `∫^x f(t) dt` is also accepted on input, but the canonical pretty-printed
    form uses `·dt`
  - symbolic integral requests `@S f(x) dx`, `@S^u f(x) dx`,
    `@S^b_a f(x) dx`, and `@S_a^b f(x) dx`; `*`, `.`, or `·` may appear
    before the terminal differential
  - summations `@Z_(k=1)^n f(k)` and products `@P_(k=1)^n f(k)`, whose
    lower-bound parentheses may be omitted and whose Expression output is respectively
    `Σ_(k=1)^n f(k)` and `@P_k=1^n f(k)`; `@Z` is an ASCII replacement for `Σ`,
    while the index is local and is not returned as a binding
  - infinite summations and products omit the upper bound: `@Z_k=1 f(k)` and
    `@P_k=1 f(k)` produce `Σ_(k=1)^∞ f(k)` and `@P_k=1 f(k)` respectively
  - unary operations can opt into finite-progression reduction through their
    expression operation table, rather than through a central list of function
    names. Exact reducers cover `exp`, the circular and hyperbolic sine/cosine
    families, the q-digamma quotient families, all eight versed/haversed
    functions, `abs`, `conj`, `sqrt`, `cubrt`, `normal_logpdf`, and `logpdf`.
    Functions without a genuine general identity remain formal sums
  - the local index may occur anywhere as one factor of the function argument.
    Thus `fn(kax)`, `fn(akx)`, and `fn(axk)` all pass the complete symbolic step
    `ax` to the reducer. The recogniser removes exactly one `k` factor and
    rejects a quotient that still contains the local index, so nonlinear input
    such as `fn(k²ax)` remains formal
  - finite `exp(kx)`, `sin(kx)`, `cos(kx)`, `sinh(kx)` and `cosh(kx)` sums from
    1 to `n` expose their geometric-series closed forms; supplied bindings
    therefore evaluate large upper bounds without term-by-term iteration. The
    exponential form is `exp(x)·(exp(nx) - 1)/(exp(x) - 1)`, with the removable
    `x = 0` value evaluated as `n`
  - the finite logarithmic progression `@Z_(k=1)^n ln(kx)` reduces to
    `n·ln(x) + lnΓ(n + 1)`, so large supplied upper bounds use log-gamma
    rather than term-by-term iteration
  - common-log input remains base ten: `@Z_(k=1)^n log(kx)` reduces to
    `n·lg(x) + lnΓ(n + 1)/ln(10)` rather than using the natural-log formula
  - homogeneous progressions use power-sum identities: `abs(kx)` and
    `conj(kx)` use the triangular number, while `sqrt(kx)` and `cubrt(kx)` use
    the corresponding Riemann-zeta minus Hurwitz-zeta power sum
  - `floor(kx)` and `ceil(kx)` reduce to `x·n·(n + 1)/2` when the supplied
    binding proves that `x` is integral. A proved small reduced rational step
    `x = p/q` instead uses complete periods of length `q` and expands at most
    `q - 1` residue terms; decimal `0.6` is therefore recognised as `3/5`.
    Non-integral rationals currently require `q <= 32` and `|p| <= 1000000`.
    Unary bitwise `not(kx)` similarly uses `-x·n·(n + 1)/2 - n` for an integral
    step. The native result marks these as domain-required specialisations so
    every result card retains the condition; an unset, irrational, or larger
    rational step remains a formal sum
  - `atan(kx)`, `acot(kx)`, `atanh(kx)`, and `acoth(kx)` use finite log-gamma
    identities. For real non-zero `x`, arctangent uses
    `n*pi*sgn(x)/2 + Im(lgamma(1+i/x)-lgamma(n+1+i/x))`, retaining the real,
    non-zero conditions. Analytic log-gamma preserves complete phase turns;
    explicitly complex inputs keep the original finite sum. Its derivative reduces to a conjugate pair of digamma
    differences. Native TeX keeps the differentiated sum beside that closed form,
    joined by an equality. Other inverse-function progressions remain formal; supplied
    bounds of at most one million terms may still be evaluated directly
  - exact `atanh` and `acoth` progression poles return signed infinity. A
    supplied zero step gives the removable `atan(kx)` value zero, and complex
    digamma evaluation retains the active arbitrary precision
  - `sqrt(x)` or `√(x)` for a single principal square root; `cubrt(x)` and `root(x, n)` for single principal cube
    and integer-order roots
  - `conj(x)` and `conjugate(x)` for complex conjugation, with postfix `x^*` as the equivalent shorthand
  - `ln(x)` for natural logarithm; `log(x)`, `lg(x)`, and `log10(x)` for common logarithm. Result renderings
    use the unambiguous canonical names `ln(x)` and `lg(x)`.
  - `versin(x)`, `vercos(x)`, `coversin(x)`, `covercos(x)`,
    `haversin(x)`, `havercos(x)`, `hacoversin(x)`, and `hacovercos(x)`
    for the versine/haversine family
  - `arcversin(x)`, `arcvercos(x)`, `arccoversin(x)`, `arccovercos(x)`,
    `archaversin(x)`, `archavercos(x)`, `archacoversin(x)`, and
    `archacovercos(x)` for the corresponding inverse functions
  - `gamma(x)` and `Γ(x)` for the gamma function
  - `digamma(x)`, `trigamma(x)`, `polygamma(n, x)`, and `ψ(n, x)` for ψ⁽⁰⁾, ψ⁽¹⁾, and ψ⁽ⁿ⁾
  - `ψq(q, x)` for the q-digamma ψ_q(x), with `qdigamma(q, x)` retained as a word alias; TeX renders the
    base as a subscript
  - `zeta(s)` and `ζ(s)` for Riemann zeta; `zetap(s)` and `ζ'(s)` for its derivative
  - `zeta(s, a)`, `ζ(s, a)`, `zetah(s, a)`, and `zeta2(s, a)` for Hurwitz
    zeta; `zetap(s, a)`, `zatahp(s, a)`, `zeta2p(s, a)`, and `ζ'(s, a)` for its partial
    derivative with respect to `s`
  - `Li1(x)` and `Li₁(x)` for the dedicated order-one polylogarithm;
    `dilog(x)`, `Li2(x)`, and `Li₂(x)` for Li₂(x); and `polylog(n, x)` for Liₙ(x)
  - `lerch_phi(z, s, a)`, `LerchPhi(z, s, a)`, and `Φ(z, s, a)` for the Lerch transcendent
  - `Hn(n, x)` and `harmonic_poly(n, x)` for the finite harmonic polynomial
    Hₙ(x) = Σₖ₌₁ⁿ xᵏ/k
  - `chi(n, x)` and `legendre_chi(n, x)` for the Legendre chi function χₙ(x)
  - `BesselJ(order, x)` or `bessel_J(order, x)` for J_order(x)
  - `BesselY(order, x)` or `bessel_Y(order, x)` for Y_order(x)
  - `LommelS(mu, nu, x)` or `lommel_S(mu, nu, x)` for s_mu,nu(x)
  - `pFq(p, q, a1, ..., ap, b1, ..., bq, x)`,
    `HypergeometricpFq(...)`, or `hypergeometric_pFq(...)` for the generalised
    hypergeometric function with `p` upper and `q` lower parameters
  - `LauricellaF(n, a, b1, ..., bn, c, x1, ..., xn)` or
    `lauricella_F(...)` for Lauricella F_D in `n` variables
  - `appell_F1(a, b1, b2, c, x, y)`, `F1(a, b1, b2, c, x, y)`,
    `F_1(a, b1, b2, c, x, y)`, and `F₁(a, b1, b2, c, x, y)` for
    Appell's hypergeometric function F₁(a; b₁, b₂; c; x, y)
  - `W(x)` and `productlog(x)` for branch-choosing Lambert W/ProductLog
  - `W0(x)`, `W_0(x)`, `W₀(x)`, and `lambert_W0(x)` for W₀
  - `W-1(x)`, `W_-1(x)`, `W₋₁(x)`, and `lambert_Wm1(x)` for W₋₁
  - exact value-only helpers such as `factorial(n)`, `fibonacci(n)`,
    `partition(n)`, `factors(n)`, `next_prime(n)`, `prev_prime(n)`,
    `AND(a, b)`, `OR(a, b)`, `XOR(a, b)`, `NOT(a)`, `SHL(a, n)`, and
    `SHR(a, n)`
  - `[bracket names]` for identifiers that are not single-letter-plus-subscript

  In the no-binding form, the default inference rule is:
  - constants with built-in values: `e`, `i`, `pi`, `π`, `@pi`, `phi`, `@phi`, `gamma`, `@gamma`, and `@eulermascheroni`.
    Function output uses `@eulermascheroni` for the immortal Euler–Mascheroni constant; the older gamma aliases remain accepted.
  - constant placeholders: `a`, `b`, `c`, `d`, `j`, `k`, `l`, `m`, `n`, `C`, `D`, and their indexed forms such as `a₀`, `C₁`, and `D_2`
  - variables: other valid symbolic `expr` names, including `x`, `y`, `z`, and bracketed names like `[radius]`

  Explicit variable and constant declarations override this inference. In particular,
  `C` and `D` remain constant parameters when an unwrapped equation is pasted into the Lab.
  Real and imaginary coordinate projections retain live bindings when used in native domain restrictions.
  `expr_domain_body()` borrows the algebra beneath outer domain wrappers for
  presentation. Keep the source alive, communicate its restrictions separately,
  and evaluate the guarded source rather than the borrowed body.

  The built-in-value inference is exact-name only. For example, `@pi` becomes
  the built-in constant `π`, but `@pi1`, `@pi2`, and `@pi_3` normalise to
  `π₁`, `π₂`, and `π₃` and remain ordinary symbolic variables.

  `@S` changes the interpretation from a stored integral node to a symbolic
  integration request:

  ```text
  @S f(x) dx       -> F(x) + C₀
  @S^u f(x) dx     -> F(u)
  @S^5 f(x) dx     -> F(5)
  @S^5_0 f(x) dx   -> F(5) - F(0)
  @S_0^5 f(x) dx   -> F(5) - F(0)
  ```

  The upper-only form evaluates one chosen antiderivative at the supplied
  argument; it does not imply a lower bound of zero. Both two-bound spellings
  denote the same definite integral. The terminal `d<name>` identifies the
  integration variable, except that `di` and `Di` are currently multiplication
  by the built-in imaginary constant `i`, not differentials. Consequently an
  `@S` request cannot use `di` as its terminal differential.

  The terminal differential also establishes the scope of its integration
  variable. In `@S_0^1 f(x) dx`, `x` is bound throughout the integrand and is
  not returned as an input binding. In `@S f(x) dx`, the completed indefinite
  family contains `x`, so `x` is returned as a binding alongside the arbitrary
  constant. A free occurrence outside the integral remains a binding: for
  example, the outer `x` in `exp(x) * @S_0^1 f(x) dx` is not hidden by the
  integral's local `x`.

  Repeated occurrences of the same normalised symbol name within one parsed
  expression resolve to the same underlying leaf node. Reusing the same name as
  both a variable and a constant in one parse is rejected.

  When `bnd_out` is non-NULL, `expr_from_string(...)` returns an opaque
  bindings object. Use `expr_bindings_get(...)` to recover the borrowed `expr_t *`
  leaf for a parsed symbol, then pass that handle to `expr_create_deriv(...)`
  if you want to differentiate with respect to it. Release the bindings
  object later with `expr_bindings_free(...)`. The lookup path uses the same
  name normalisation as parsing, so Greek-style aliases may be queried in
  either form, such as `@pi` or `π`, `@phi` or `φ`, `@gamma` or `γ`, and
  `@tau` or `τ`.

### `expr_bindings_count()`

Returns the public result described by bindings count.

```c
size_t expr_bindings_count(const expr_bindings_t *bnd);
```

### `expr_bindings_expr_at()`

Returns the public result described by bindings expr at.

```c
expr_t *expr_bindings_expr_at(expr_bindings_t *bnd, size_t index);
```

### `expr_bindings_get_text()`

Returns the public result described by bindings get text.

```c
expr_t *expr_bindings_get_text(expr_bindings_t *bnd, const string_t *name);
```

### `expr_bindings_has_symbolic_derivative()`

Reports whether the condition described by bindings has symbolic derivative holds.

```c
bool expr_bindings_has_symbolic_derivative(const expr_bindings_t *bnd);
```

### `expr_bindings_has_symbolic_integral()`

Reports whether the condition described by bindings has symbolic integral holds.

```c
bool expr_bindings_has_symbolic_integral(const expr_bindings_t *bnd);
```

### `expr_bindings_is_constant_at()`

Reports whether the condition described by bindings is constant at holds.

```c
bool expr_bindings_is_constant_at(const expr_bindings_t *bnd, size_t index);
```

### `expr_bindings_name_at()`

Returns the public result described by bindings name at.

```c
const char *expr_bindings_name_at(const expr_bindings_t *bnd, size_t index);
```

### `expr_bindings_name_text_at()`

Returns the public result described by bindings name text at.

```c
const string_t *expr_bindings_name_text_at(const expr_bindings_t *bnd, size_t index);
```

### `expr_cdf()`

Returns the public result described by cdf.

```c
expr_t *expr_cdf(const expr_t *expr);
```

### `expr_clone()`

Creates or reconstructs the public value described by clone.

```c
expr_t *expr_clone(const expr_t *expr);
```

### `expr_contains_integral_operation()`

Reports whether the condition described by contains integral operation holds.

```c
bool expr_contains_integral_operation(const expr_t *expr);
```

### `expr_deserialise()`

Creates or reconstructs the public value described by deserialise.

```c
expr_t *expr_deserialise(const void *data, size_t len, const string_t *type, const string_t *encoding);
```

### `expr_display_expanded()`

Expands products for display while retaining symbolic coefficients. Preserved
constant expressions such as π²/3 must not become decimal scale factors when
distributing a product over a sum. Numerical evaluation remains separate.

```c
expr_t *expr_display_expanded(const expr_t *expr);
```

### `expr_display_simplified()`

Returns the public result described by display simplified.

```c
expr_t *expr_display_simplified(const expr_t *expr);
```

### `expr_edit_binding()`

Returns the public result described by edit binding.

```c
expr_t *expr_edit_binding(const expr_t *expr, const expr_bindings_t *bindings, const char *name, const char *value_text, expr_bindings_t **bindings_out);
```

### `expr_from_expression_string()`

Creates or reconstructs the public value described by from expression string.

```c
expr_t *expr_from_expression_string(const char *expr, const char *const *names, expr_t *const *symbols, size_t nsymbols);
```

### `expr_from_expression_text()`

Creates or reconstructs the public value described by from expression text.

```c
expr_t *expr_from_expression_text(const string_t *expr, const string_t *const *names, expr_t *const *symbols, size_t nsymbols);
```

### `expr_from_function_body()`

Creates or reconstructs the public value described by from function body.

```c
expr_t *expr_from_function_body(const char *source, expr_bindings_t **bnd_out);
```

### `expr_from_function_body_text()`

The related public entry points `expr_from_function_body_with_symbols` and
`expr_from_function_body_text_with_symbols` parse the same Function-style grammar
against caller-supplied name/symbol tables. They borrow the source and symbols
and return an owning expression, released with `expr_free`. Names must be unique;
the frontend supplies the lexical symbols before parsing. This lets intermediate
expressions retain their dependencies instead of substituting current numeric
values. These entry points preserve the parsed tree rather than running a final
simplification pass; use native simplification explicitly when producing output.
They do not parse declarations, execute statements or implement lexical scope.
The Ophelia prototype supplies that separate frontend.

Creates or reconstructs the public value described by from function body text.

```c
expr_t *expr_from_function_body_text(const string_t *text, expr_bindings_t **bnd_out);
```

### `expr_from_text()`

Creates or reconstructs the public value described by from text.

```c
expr_t *expr_from_text(const string_t *text, expr_bindings_t **bnd_out);
```

### `expr_goal_seek()`

Returns the public result described by goal seek.

```c
int expr_goal_seek(expr_t *expr, expr_bindings_t *bindings, number_t target, const expr_goal_seek_options_t *options, expr_goal_seek_result_t *result);
```

### `expr_goal_seek_result_clear()`

Releases or clears the resources associated with goal seek result clear.

```c
void expr_goal_seek_result_clear(expr_goal_seek_result_t *result);
```

### `expr_integral_value_note()`

Reports whether the condition described by integral value note holds.

```c
bool expr_integral_value_note(const expr_t *expr, char *out, size_t out_size);
```

### `expr_integrate_family()`

Returns an owning antiderivative family with a fresh arbitrary constant, starting
with `C` and choosing an indexed name when necessary to avoid an existing symbol.
The primitive's outer domain restrictions apply to the whole family, including
the constant. Bound Expression output places those restrictions after the bindings,
not in a `where` clause embedded in one summand. The Lab Function card retains the
domain guard around the integral call. When no supported primitive is found,
retains a formal integral plus the arbitrary constant. This family remains
symbolically differentiable; it does not claim a closed-form primitive.
Returns `NULL` for invalid inputs or allocation failure. The lower-level
`expr_integrate()` API retains its existing `NULL` result for fully unsupported inputs.

```c
expr_t *expr_integrate_family(const expr_t *expr, const expr_t *wrt);
```

### `expr_is_variable()`

Reports whether the condition described by is variable holds.

```c
bool expr_is_variable(const expr_t *expr);
```

### `expr_lambert_Wn()`

Returns the public result described by lambert wn.

```c
expr_t *expr_lambert_Wn(const expr_t *branch, const expr_t *expr);
```

### `expr_logpdf()`

Returns the public result described by logpdf.

```c
expr_t *expr_logpdf(const expr_t *expr);
```

### `expr_new_integration_constant()`

Creates or reconstructs the public value described by new integration constant.

```c
expr_t *expr_new_integration_constant(const expr_t *expr, const expr_t *wrt, const expr_t *antiderivative);
```

### `expr_new_named_const_text()`

Creates or reconstructs the public value described by new named const text.

```c
expr_t *expr_new_named_const_text(number_t x, const string_t *name);
```

### `expr_new_named_var_text()`

Creates or reconstructs the public value described by new named var text.

```c
expr_t *expr_new_named_var_text(number_t x, const string_t *name);
```

### `expr_pdf()`

Returns the public result described by pdf.

```c
expr_t *expr_pdf(const expr_t *expr);
```

### `expr_printf()`

Deprecated: use `fmt_print()` with `FMT(expression)`. The retained compatibility
function still accepts its existing conversions; supported compilers emit a
migration warning. `expr_print()` forwards its default presentation to typed output.

Returns the public result described by printf.

```c
int expr_printf(const char *fmt, ...);
```

### `expr_retain()`

Performs the public operation described by retain.

```c
void expr_retain(const expr_t *expr);
```

### `expr_serialize()`

Reports whether the condition described by serialize holds.

```c
bool expr_serialize(const expr_t *expr, string_t **out_type, string_t **out_encoding, void **out_data, size_t *out_len);
```

### `expr_set_name_text()`

Performs the public operation described by set name text.

```c
void expr_set_name_text(expr_t *expr, const string_t *name);
```

### `expr_sprintf()`

Returns the public result described by sprintf.

```c
int expr_sprintf(char *out, size_t out_size, const char *fmt, ...);
```

### `expr_sprintf_text()`

Returns newly allocated expression-aware formatted text, released with `string_free()`.
For inexact numeric atoms, a format precision specifies significant decimal digits in
native and TeX output alike. Values are rounded for display; their stored values are
preserved. Exact fractions and symbolic constants retain exact notation.

```c
string_t *expr_sprintf_text(const char *fmt, ...);
```

### `expr_with_domain_of()`

`expr_with_domain_of(expr, domain)` returns an owning expression restricted by
the outer `where` conditions of `domain`, including nested outer wrappers. The
algebraic body of `domain` is ignored; existing restrictions on `expr` remain in
force. Both inputs are borrowed. The result retains their binding nodes without
simplifying, so later binding changes remain visible. Missing inputs or a
`domain` without an outer `where` wrapper return `NULL`.

This is the native construction API used by Ophelia's
[symbolic scalar domain guards](mars-lab.md#running-function-cards). Domain
simplification and output remain native expression operations.

### `expr_substitute()`

Return an owning expression with the requested substitution. The source,
needle and replacement are borrowed. Formal derivative needles are matched
structurally, so a cloned derivative can be replaced without requiring the
same node address. Substituting the dependent variable instead differentiates
its replacement with respect to the derivative's recorded coordinates.

```c
expr_t *expr_substitute(const expr_t *expr, const expr_t *needle, const expr_t *replacement);
```

### `expr_symbol_name()`

Returns the public result described by symbol name.

```c
const char *expr_symbol_name(const expr_t *expr);
```

### `expr_to_TeX_body()`

Returns the native mathematical rendering. An algebraic product containing a
reciprocal power uses a single fraction, with the remaining factors in its
numerator. Unit fractional powers use root notation in the denominator.
This structural rule preserves signs, principal branches and domain restrictions;
derivatives and integrals stay outside enclosing algebraic fractions.

```c
char *expr_to_TeX_body(const expr_t *expr);
```

### `expr_to_TeX_body_wrapped()`

Returns a display-oriented TeX body. Long additive expressions may wrap at the soft
`line_limit`; zero selects the default. Outer domain and branch restrictions appear
on separate rows below their formula, introduced by “provided that”. Conditions on
nested operands keep their local scope. This changes layout only: no condition is
added, removed or applied to an enclosing expression. Ordinary `expr_to_TeX_body()`
output retains its compact inline spelling.

Native domain presentation reduces non-zero root and fixed-power tests to their
base and omits a non-zero check already required by a logarithm in the retained
formula. Its numerical guard remains active, rejecting the logarithmic singularity.
Formatting combines lower and upper bounds with their own open or closed
endpoints. Principal-square-root range tests include zero explicitly and otherwise
use the corresponding argument interval, replacing sign-function indicator sums.
These rules retain complex-valued parameters and the original branch boundaries.
Long coordinates repeated in a small set of domain restrictions can use up to two
short local definitions. They appear between the formula and its conditions, with
names chosen to avoid existing bindings and the companion equation's coordinate.
The ordinary Expression and Function representations remain expanded, and no
numerical guard or source binding changes.

```c
char *expr_to_TeX_body_wrapped(const expr_t *expr, size_t line_limit);
```

### `expr_to_function_body()`

Returns the public result described by to function body.

```c
char *expr_to_function_body(const expr_t *expr);
```

### `expr_to_function_body_text()`

Returns the public result described by to function body text.

```c
string_t *expr_to_function_body_text(const expr_t *expr);
```

### `expr_to_transform_function_text()`

Renders a top-level Laplace, Fourier or inverse-transform request as an executable
Function programme, preserving the transform call and nested operations rather
than their computed results. Its source coordinate is local to the transform; free variables and
constants appear in the function parameters and binding declarations. The caller
owns the returned `string_t` and releases it with `string_free`. Non-transform
inputs and allocation failures return `NULL`. The input is unchanged.

MARS Lab uses this native programme for transform Function cards. Ordinary
`expr_to_text(..., style_FUNCTION)` still renders the result representation.

The Lab input pane retains the user's notation during evaluation, binding updates
and goal seeking. Goal seeking changes the binding values, not the authored
expression body; the saved input retains the same notation. Mathematical result
cards continue to use native symbol formatting. **Use as input** explicitly
replaces the input with the selected result. For a finite-sum identity it selects
the sum, including a differentiated summand, while the result cards retain the
simplified closed form and Rendered TeX shows the equality. Long additive closed
forms use separate aligned rows for their signed terms; a common outer minus is
absorbed into their numerators, reversing additive signs in the native result. Compact identities remain
on one line. Directly entered
rational arctangent derivative sums recover the same digamma identity; this does
not depend on the worksheet's previous calculus action.
Repeated rational derivatives also retain their identities after reuse. Native
recognition reduces proper fractions with denominator `(1+k^2*step^2)^m` to
digamma and polygamma differences using exact partial fractions. Integer powers
from one to eight and polynomial numerators of degree below `2*m` are supported,
including symbolic coefficients and general complex phases. The finite sum
remains available for numerical evaluation at removable zero-step points and
for stable plotting. High-precision plot probes use the closed form with
order-aware cancellation guards; ordinary drawing samples can use the faster
compiled finite sum. Real polynomial weights and an affine real phase provide a
real regular sampling proof and a frequency-scaled automatic window, including
for higher derivatives. Complex phases, non-integer bounds and weights with
unproved real domains do not receive that real-window shortcut.
Before attaching the special functions, the reducer collects exact pole
coefficients and cancels common powers of the phase. Equal or opposite
coefficients share a paired sum or difference of polygamma values. Each pole
order remains a separate simplified term, rather than accumulating redundant
powers or a fraction around several other fractions. The same algebra supplies
Expression, Function and TeX output, and the identity's summand is simplified too.

### `expr_to_calculus_function_text()`

Renders a derivative, integral or integral-transform request as an executable Function programme,
using the request's original operands and the result's bindings. The native Lab
uses this for authored calculus requests and its derivative/integral buttons.
It returns `NULL` for a request without a calculus operation. Both input
expressions are borrowed; release the returned text with `string_free`.
The Lab reparses the authored source with calculus operations retained, so a
transform of an integral remains a transform call containing an integral call.
Transform identities likewise retain those operations on the left-hand side;
only the right-hand side shows the evaluated result. Source and target
coordinates are displayed as symbols even when their bindings are unset.
The operation programme retains the result's outer domain restrictions as
executable `if` guards with `@nan` fallbacks, without replacing the guarded
operation by its evaluated formula. These guards remain visible with supplied
bindings; unresolved guards remain conditions on the symbolic RUN result.

In Function syntax, `integral(expression, variable)` performs indefinite
integration and generates an arbitrary constant. The integrand is always first
and the integration variable second. The three-argument upper-only form
`integral(expression, variable, upper)` evaluates a chosen primitive at an endpoint
without adding an arbitrary constant, matching `@S^upper`;
`integral(expression, variable, lower, upper)` is a definite integral and
generates no arbitrary constant. With real bounds, a finite result obtained
from a symbolic primitive may be complex, including integrals of complex
signum constants. Unsupported integrands
remain formal. `derivative(expression, variable, order)` performs the requested
differentiation before numerical binding evaluation.
Completing a symbolic integral preserves supplied values of its free coordinates
and generated integration constants, including exact symbolic binding expressions.
Locally bound integration variables remain independent of outer bindings.

### `expr_to_string()`

Returns the public result described by to string.

```c
char *expr_to_string(const expr_t *expr, style_t style);
```

### `expr_vsprintf_text()`

Returns the public result described by vsprintf text.

```c
string_t *expr_vsprintf_text(const char *fmt, va_list ap);
```

### TeX notation ownership

For authoring new formulas, prefer the [TeX RPN builder](TeX.md#rpn-quick-start).
For an existing expression, request `expr_to_text(expression, style_LATEX)`;
no builder or rendering context needs setting up in application code.

The [TeX module](TeX.md#ordinary-mathematical-text-without-tex-commands) offers
`TeX_from_expression(const string_t *)` for callers who want ordinary mathematical
text converted directly to owned notation. Source interpretation, algebra and domain
conventions remain with the mathematical modules; callers need no separate parser setup.

For whole relations, that adapter delegates separators to the equation module.
It accepts `<`, `<=`, `>=`, `>`, `!=`, `==`, `~~=` (approximately equal) and
`~==` (congruent), including ordered relation chains and corresponding Unicode
signs. This is notation construction; it does not add Boolean comparison values
to the differentiable expression DAG. See the runnable
[RPN and text relation example](TeX.md#inequalities-and-approximate-relations).

Ordinary differential-equation text authored with primes retains those primes
and function-style point conditions in this convenience path. Explicit coordinate
derivatives retain differential fractions. The [RPN prime example](TeX.md#prime-notation-with-rpn)
shows the equivalent construction with `TeX_prime` and `TeX_apply`.

Scalar symbolic indices accept `x_n` and `x_(n+1)` and round-trip in native
expression output. They use the existing indexed-symbol model; this does not
introduce tensor grammar. The [text alternatives example](TeX.md) uses these
indices alongside complete equations in one array of input strings.

TeX text conversion retains authored integrals, derivatives, transforms, sums
and products automatically. The ordinary expression parser still evaluates
explicit calculus requests as before. The complete runnable
[calculus example](TeX.md#native-calculus-shorthand) demonstrates this presentation
behaviour without any separate parser configuration.

`expr_to_TeX_operation_body(expr)` renders the authored operation tree without
evaluating nested Fourier or Laplace transforms. Its returned C string is owned
and must be released with `free`. It formats operation nodes already present
in the supplied tree; it cannot recover operations evaluated earlier. All
registered function names and aliases are shared with the native expression parser.

The [native-output conversion example](TeX.md#converting-native-expression-output)
passes `expr_to_text(expression, style_EXPRESSION)` directly to `TeX_from_expression`.
Bindings are accepted as input metadata; the TeX body remains symbolic and retains
domain conditions. Operations already evaluated by the producer remain evaluated.

Both parser entry points recognise `d/dx(...)`, `d^2/dx^2(...)` and
`d^2/dxy(...)` as aliases of `Dx(...)`, `Dxx(...)` and `Dxy(...)`.
The operands must be parenthesised and the positive integer orders must agree.

All TeX emission is owned by the reusable [TeX module](TeX.md), including operation
names, recursive calculus, binding values and series derivations. The public
`style_LATEX` and `expr_to_TeX_*` APIs retain their output and ownership contracts.
Expression prepares semantic snapshots internally, including binding values,
constant identities and recognised series identities. TeX requests additive terms
through a private callback only when wrapping is necessary. It has no access to
expression graphs or operation tables, and does not reparse rendered fragments.
Parsing, evaluation, simplification, naming scopes and mathematical display
selection remain expression responsibilities; callers need no rendering context.

## Lambert sum example

This example evaluates the MARS-defined Lambert sum introduced above.

```c
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"
#include "number-t.h"

int main(void)
{
    NUM_SCOPE(readme_numbers);

    expr_t *expression = expr_from_string("lambert_S(-1,1,1,1,-1,4)", NULL);
    number_t value = expr_eval(expression);
    fmt_print("{value:.1f}\n", FMT(value, num_to_double(value)));
    num_destroy(&value);
    expr_free(expression);
    return 0;
}
```

Output:

```text
-2.5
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

The format guide includes a [runnable example of expressions, equations and TeX](format.md#expressions-equations-and-tex).
Typed fields also support whole-presentation colours and independent binding colours, for example
`{e:[Gold][const Amber][var Cyan]expression}`. The native renderer identifies complete constant and variable
bindings structurally, including arrays and exact values; it does not colour them by parsing display text.
See the [runnable binding-colour example](format.md#colours-on-native-presentations-and-bindings).
Typed interpolation delegates its `expression`, `function`, `unbound` and
`latex` presentations to the native style renderer, retaining that style's
binding notation without evaluating or substituting the mathematics.



## Approximation examples

These runnable examples calculate their coefficients and fail if their stated accuracy checks do not pass.
Exact coefficients use fractions wherever available; numerical evaluators reuse coefficients with Horner,
Clenshaw or a single basis recurrence. The errors below are measured against direct function evaluations
at the documented point or finite sample set, rather than rigorous uniform bounds over whole domains.

| Approximation | Checked domain | Observed absolute error |
| :-- | :-- | --: |
| [Taylor](#taylor-coefficients-of-a-complex-function), degree 36 | $z=(1+i)/4$ | $1.26\times10^{-28}$ |
| [Chebyshev](qcomplex.md#chebyshev-approximation-of-a-complex-function), degree 31 | 257 points in $[-1,1]$ | $1.73\times10^{-20}$ |
| [Padé](matrix.md#padé-approximation-with-exact-complex-coefficients), $[10/10]$ | 192 points, $\lvert z\rvert\le1/2$ | $1.49\times10^{-28}$ |
| [Fourier](qcomplex.md#fourier-expansion-of-a-complex-periodic-function), 32 terms | 257 angles in $[-\pi,\pi]$ | $4.97\times10^{-32}$ |
| [Legendre](number.md#legendre-and-jacobi-approximations-with-complex-coefficients), 40 terms | 513 points in $[-1,1]$ | $1.14\times10^{-22}$ |
| [Jacobi](number.md#legendre-and-jacobi-approximations-with-complex-coefficients), 40 terms | 513 points in $[-1,1]$ | $1.13\times10^{-21}$ |
| [Hermite](qcomplex.md#hermite-expansion-of-an-oscillatory-complex-function), 40 terms | 257 points in $[-3,3]$ | $1.80\times10^{-29}$ |
| [Laguerre](qcomplex.md#laguerre-expansion-of-a-decaying-complex-function), 80 terms | 257 points in $[0,10]$ | $1.30\times10^{-27}$ |
| [Laurent](#laurent-expansion-around-a-complex-pole), 29 terms | 192 points, $1/4\le\lvert z\rvert\le1$ | $4.13\times10^{-31}$ |
| [Minimax](matrix.md#minimax-polynomial-approximation-with-remez-iteration), degree 16 | 4097 points in $[-1,1]$ | $4.35\times10^{-20}$ |

The methods use different functions and domains, so this table demonstrates their accuracy rather than
ranking the algorithms. Each linked example states its coefficient convention, truncation and limitations.
Keep the calculated coefficient arrays for evaluation; the printed decimal coefficients are rounded.

## Taylor coefficients of a complex function

For a function holomorphic near a centre $z_0$, the coefficient of $(z-z_0)^n$ is

$\quad\begin{array}{l}\displaystyle c_n=\frac{f^{(n)}(z_0)}{n!},\qquad p_N(z)=\sum_{n=0}^{N}c_n(z-z_0)^n.\end{array}$

This Maclaurin example uses $f(z)=e^{\sin z}/(1-iz/2)$ and $z_0=0$. It computes the first
seven coefficients by successive symbolic differentiation and exact division by $n!$.
There are no finite differences or attempts to recover fractions from decimal samples.
The expression is parsed once; later work uses expression and number operations directly.

For higher orders, repeatedly differentiating a growing expression is costly. Here an exact
coefficient recurrence extends the same expansion to degree 36. Write
$e^{\sin z}=\sum a_nz^n$ and $\cos z=\sum b_nz^n$. Since $(e^{\sin z})'=\cos z\,e^{\sin z}$,

$\quad\begin{array}{l}\displaystyle a_0=c_0=1,\qquad a_n=\frac1n\sum_{k=0}^{n-1}b_k a_{n-1-k},\qquad c_n=a_n+\frac{i}{2}c_{n-1}.\end{array}$

The cosine coefficients satisfy $b_0=1$, $b_{2j+1}=0$ and
$b_{2j}=-b_{2j-2}/((2j)(2j-1))$. The programme skips the zero terms and checks the first
seven recurrence coefficients against the independently differentiated expression. Every
coefficient has exact rational real and imaginary parts. Check both with `num_is_exact()`;
the complex backend itself is not an exact scalar backend. Native `FMT()` output preserves
the fractions.

The coefficient recurrence costs $O(N^2)$ exact operations once. Horner's method then evaluates
the polynomial in $O(N)$ operations at the exact complex point $(1+i)/4$. The polynomial remains
exact; only its displayed decimal value and the transcendental reference are numerical.
The programme fails if the absolute error exceeds $10^{-25}$.

```c
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"
#include "number-t.h"
#include "qcomplex-t.h"

static bool exact_complex(number_t value)
{
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool exact = num_is_exact(real) && num_is_exact(imaginary);
    num_destroy(&real);
    num_destroy(&imaginary);
    return exact;
}

static bool taylor_coefficients(number_t *c, size_t count)
{
    enum { CAPACITY = 37 };
    if (!count || count > CAPACITY)
        return false;
    number_t a[CAPACITY], cosine[CAPACITY];
    for (size_t n = 0; n < count; ++n)
        a[n] = cosine[n] = NUM_ZERO;
    a[0] = cosine[0] = c[0] = NUM_ONE;
    for (size_t n = 2; n < count; n += 2) {
        number_t divisor = num_create_from_long(-(long)(n * (n - 1)));
        cosine[n] = num_div(cosine[n - 2], divisor);
        num_destroy(&divisor);
    }
    number_t half_i = num_mul(NUM_I, NUM_HALF);
    bool exact = true;
    for (size_t n = 1; n < count; ++n) {
        number_t sum = NUM_ZERO;
        for (size_t k = 0; k < n; k += 2) {
            number_t term = num_mul(cosine[k], a[n - 1 - k]);
            number_t next = num_add(sum, term);
            num_destroy(&term);
            num_destroy(&sum);
            sum = next;
        }
        number_t divisor = num_create_from_long((long)n);
        a[n] = num_div(sum, divisor);
        num_destroy(&divisor);
        num_destroy(&sum);
        number_t previous = num_mul(half_i, c[n - 1]);
        c[n] = num_add(a[n], previous);
        num_destroy(&previous);
        exact = exact && exact_complex(c[n]);
    }
    num_destroy(&half_i);
    for (size_t n = 0; n < count; ++n) {
        num_destroy(&a[n]);
        num_destroy(&cosine[n]);
    }
    return exact;
}

int main(void)
{
    enum { SYMBOLIC_DEGREE = 6, DEGREE = 36 };
    expr_bindings_t *bindings = NULL;
    expr_t *function = expr_from_string("{exp(sin(z))/(1-i*z/2) | z=0}", &bindings);
    expr_t *z = bindings ? expr_bindings_get(bindings, "z") : NULL;
    expr_t *derivative = function ? expr_clone(function) : NULL;
    number_t factorial = NUM_ONE;
    number_t coefficients[DEGREE + 1];
    for (size_t n = 0; n <= DEGREE; ++n)
        coefficients[n] = NUM_ZERO;
    int status = 1;
    if (!z || !derivative || !taylor_coefficients(coefficients, DEGREE + 1))
        goto done;
    if (fmt_print("f(z) = exp(sin(z))/(1-i*z/2); centre = 0\nFirst 7 coefficients, checked by symbolic differentiation\n") < 0)
        goto done;
    for (size_t n = 0; n <= SYMBOLIC_DEGREE; ++n) {
        number_t value = expr_eval(derivative);
        number_t coefficient = num_div(value, factorial);
        bool agrees = exact_complex(coefficient) && num_eq(coefficient, coefficients[n]);
        num_destroy(&value);
        num_destroy(&coefficient);
        if (!agrees || fmt_print("c[{n}] = {coefficient}\n", FMT(n), FMT(coefficient, coefficients[n])) < 0)
            goto done;
        if (n < SYMBOLIC_DEGREE) {
            expr_t *next = expr_create_deriv(derivative, z);
            expr_free(derivative);
            derivative = next;
            number_t next_factorial = num_mul_long(factorial, (long)n + 1);
            num_destroy(&factorial);
            factorial = next_factorial;
            if (!derivative)
                goto done;
        }
    }
    number_t direction = num_add(NUM_ONE, NUM_I);
    number_t quarter = num_create_from_frac(1, 4);
    number_t point = num_mul(direction, quarter);
    num_destroy(&direction);
    num_destroy(&quarter);
    number_t polynomial = num_clone(coefficients[DEGREE]);
    for (size_t n = DEGREE; n > 0; --n) {
        number_t product = num_mul(polynomial, point);
        number_t next = num_add(product, coefficients[n - 1]);
        num_destroy(&product);
        num_destroy(&polynomial);
        polynomial = next;
    }
    expr_set_val(z, point);
    number_t actual = expr_eval(function);
    number_t difference = num_sub(polynomial, actual);
    number_t absolute_error = num_abs(difference);
    qfloat_t error = num_to_qfloat(absolute_error);
    number_t real = num_real_part(polynomial), imaginary = num_imag_part(polynomial);
    qcomplex_t value = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
    status = !num_is_finite(actual) || !num_is_finite(absolute_error) || qf_gt(error, qf_from_double(1e-25)) ||
             fmt_print("p36((1+i)/4) = {value:.20f}\nf((1+i)/4)   = {actual:.21n}\n"
                       "Absolute error = {error:.3e}\nAccuracy target: 1e-25\n", FMT(value), FMT(actual), FMT(error)) < 0;
    num_destroy(&imaginary);
    num_destroy(&real);
    num_destroy(&absolute_error);
    num_destroy(&difference);
    num_destroy(&actual);
    num_destroy(&polynomial);
    num_destroy(&point);
done:
    for (size_t n = 0; n <= DEGREE; ++n)
        num_destroy(&coefficients[n]);
    num_destroy(&factorial);
    expr_free(derivative);
    expr_free(function);
    expr_bindings_free(bindings);
    return status;
}
```

Output:

```text
f(z) = exp(sin(z))/(1-i*z/2); centre = 0
First 7 coefficients, checked by symbolic differentiation
c[0] = 1
c[1] = 1 + ½i
c[2] = ¼ + ½i
c[3] = -¼ + ⅛i
c[4] = -³⁄₁₆ - ⅛i
c[5] = -¹⁄₂₄₀ - ³⁄₃₂i
c[6] = ⁴¹⁄₉₆₀ - ¹⁄₄₈₀i
p36((1+i)/4) = 1.06899702767766855727 + 0.39678910335222120478i
f((1+i)/4)   = 1.06899702767766855727 + 0.396789103352221204775i
Absolute error = 1.262e-28
Accuracy target: 1e-25
```

The infinite Taylor series converges for $|z|<2$, with its nearest pole at $z=-2i$.
The degree-36 truncation has an $O(z^{37})$ remainder near zero. The displayed error
is checked at the stated point, rather than uniformly over the convergence disc.
For another centre, evaluate derivatives there and use $(z-z_0)$ in Horner's method.
The derivative nodes and numeric coefficients are owned; the binding variable is borrowed.
The programme releases all owned values and bindings.

## Laurent expansion around a complex pole

A [Laurent expansion](https://dlmf.nist.gov/1.10.iii) includes negative powers and describes a
function on an annulus. For $f(z)=e^z/z^2$ about zero,

$\quad\begin{array}{l}\displaystyle f(z)=\sum_{n=0}^{\infty}\frac{z^{n-2}}{n!} = z^{-2}+z^{-1}+\frac12+\frac z6+\cdots.\end{array}$

The pole has order two and residue one. The series converges for every $z\ne0$.
This programme calculates 29 exact factorial reciprocals, prints the first eight with their
Laurent powers, and converts the coefficients once. Horner evaluation of the regular exponential
polynomial followed by one division by $z^2$ avoids repeatedly computing negative powers.
`laurent_value()` requires a non-zero argument and at least one coefficient.

The numerical check samples 64 angles on each of three circles with radii $1/4$, $1/2$ and 1,
and fails above $10^{-26}$. This checks 192 points in the stated annulus, rather than every point.
Near the pole, division by $z^2$ magnifies absolute rounding errors, so the stated
accuracy must not be extrapolated to arbitrarily small $|z|$.

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"
#include "qcomplex-t.h"

static qcomplex_t laurent_value(const qfloat_t *c, size_t count, qcomplex_t z)
{
    qcomplex_t value = qc_make(c[count - 1], QF_ZERO);
    for (size_t k = count - 1; k > 0; --k)
        value = qc_add(qc_mul(value, z), qc_make(c[k - 1], QF_ZERO));
    return qc_div(value, qc_mul(z, z));
}

int main(void)
{
    enum { TERMS = 29 };
    qfloat_t coefficients[TERMS];
    number_t coefficient = NUM_ONE;
    int status = 1;
    if (fmt_print("Laurent: exp(z)/z^2; first 8 of 29 coefficients\n") < 0)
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
        if (k < 8 && fmt_print("a[{power}] = {coefficient}\n", FMT(power, (long)k - 2), FMT(coefficient)) < 0)
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    const double radii[] = {0.25, 0.5, 1.0};
    for (size_t r = 0; r < sizeof(radii) / sizeof(radii[0]); ++r) {
        for (size_t j = 0; j < 64; ++j) {
            qfloat_t angle = qf_mul_double(QF_2PI, (double)j / 64.0);
            qcomplex_t z = qc_from_polar(qf_from_double(radii[r]), angle);
            qcomplex_t actual = qc_div(qc_exp(z), qc_mul(z, z));
            qfloat_t error = qc_abs(qc_sub(laurent_value(coefficients, TERMS, z), actual));
            if (qf_isnan(error) || qf_isinf(error))
                goto done;
            if (qf_gt(error, maximum_error))
                maximum_error = error;
        }
    }
    qcomplex_t value = laurent_value(coefficients, TERMS, qc_make(QF_QUARTER, QF_QUARTER));
    status = qf_gt(maximum_error, qf_from_double(1e-26)) ||
             fmt_print("At (1+i)/4: {value:.16f}\n"
                       "Largest error on 192 points, 1/4<=|z|<=1: {maximum_error:.3e}\nAccuracy target: 1e-26\n",
                       FMT(value), FMT(maximum_error)) < 0;
done:
    num_destroy(&coefficient);
    return status;
}
```

Output:

```text
Laurent: exp(z)/z^2; first 8 of 29 coefficients
a[-2] = 1
a[-1] = 1
a[0] = ½
a[1] = ⅙
a[2] = ¹⁄₂₄
a[3] = ¹⁄₁₂₀
a[4] = ¹⁄₇₂₀
a[5] = ¹⁄₅₀₄₀
At (1+i)/4: 2.5413837749758866 - 9.9528654081675149i
Largest error on 192 points, 1/4<=|z|<=1: 4.066e-31
Accuracy target: 1e-26
```

## Random sampling

`rand()` and its alias `random()` draw a real value uniformly from `[0, 1)` using
`num_rand()` at the current default precision. They take no arguments. Each occurrence is sampled once while
constructing the expression. Evaluation, simplification, cloning, calculus, Expression output and TeX output
retain that value. Function output preserves the native calls: executing the generated function draws fresh
values rather than replaying a decimal snapshot. Rendering or copying a function does not itself draw a value.
Independent calls remain distinct even when their sampled values happen to be equal.

Bindings also retain their sampled values: `{x+x | x=rand()}` uses the same draw twice.
A random call inside a finite sum is a sampled constant, so `sum(k,1,5,rand())` is five times one draw.
Use separate calls when independent samples are required. A sampled constant has derivative zero and follows
the existing constant integral and sum rules. Native matrix entries can each contain independent calls too.

The programme below checks its sample and shows the executable Function body:

```c
#include "format-t.h"
#include "expression-t.h"
#include "string-t.h"

int main(void)
{
    num_set_default_prec_bits(256);
    expr_t *expression = expr_from_string("rand()", NULL);
    string_t *body = expr_to_function_body_text(expression);
    number_t value = expression ? expr_eval(expression) : NUM_NAN;
    bool valid = expression && body && num_is_finite(value) && num_get_prec_bits(value) == 256 &&
                 num_ge(value, NUM_ZERO) && num_lt(value, NUM_ONE);
    fmt_print("256-bit random expression in [0, 1): {status}\nFunction body: {body}\n",
              FMT(status, valid ? "yes" : "no"), FMT(body));
    num_destroy(&value);
    string_free(body);
    expr_free(expression);
    return !valid;
}
```

Output:

```text
256-bit random expression in [0, 1): yes
Function body: rand()
```
