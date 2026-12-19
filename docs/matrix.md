# `matrix_t`

With `matrix-t.h` included, the [format module](format.md) accepts `FMT(matrix_pointer)` with native
`expression`, `function`, `latex`, `pretty`, `scientific`, `layout`, `pretty_layout` and `scientific_layout` styles.
It borrows the matrix and delegates presentation without changing its entries
or bindings.
Use `fmt_arg_matrix()` for an explicit binding. No additional formatting
header or runtime registration is needed. Capturing allocates no memory;
the immutable module-owned adapter validates presentations and preserves native
rendering and borrowing rules.

In MARS Lab, matrix Expression cards use the selected theme's variable and constant binding colours,
including the shared binding footer in multiline matrix layouts. Native renderers supply these roles without
changing the matrix, its bindings or the plain source used for copying and execution. Function cards retain
their ordinary code syntax highlighting.

`mat_round(A)` applies nearest-integer rounding to supported matrix spectra,
using the same spectral engine as `mat_sgn`. Exact halfway eigenvalues round
away from zero; complex eigenvalues are rounded component-wise. This is not
entry-wise rounding. Unsupported matrix classes return `NULL`; at a rounding
discontinuity there is no analytic matrix derivative.

`mat_roundn(A, int n)` and `mat_rounds(A, unsigned int n)` use the same spectral
engine for decimal-place and significant-digit rounding respectively, including
symbolic entries. Negative decimal places are allowed; zero significant digits
returns `NULL`. Unsupported matrix classes retain the same limitations as
`mat_round`. These operations do not round individual matrix entries.

`matrix_t` is a generic high-precision matrix type with two public element
families: `number_t` for numeric work and `expr_t *` for symbolic work.
Numeric matrices can still hold exact rationals, floating-point values, and
complex values through the `number_t` layer. Storage remains pluggable
(`dense`, `sparse`, `identity`, `diagonal`, `upper triangular`, `lower triangular`).
All operations dispatch through internal vtables; no type switches or storage
switches appear in user code.

## Context-aware matrices

The `matrix_context.c` implementation supplies `mat_simplify_with_context(A,
context)`: an owning snapshot using the shared [expression context](expr_context.md)
for every symbolic entry. A NULL context captures named constants, not numerical
variable guesses. Numeric matrices are copied unchanged, storage is preserved,
and unknown restrictions remain. This API does not change pivot selection or
prove that an inverse exists. Recompute from the original matrix after changing
the context; free each result with `mat_free()`.

This complete README example supplies a positive assumption without a numerical
value. The principal-root ratio then simplifies to one:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    NUM_SCOPE(readme_numbers);

    expr_bindings_t *bindings = NULL;
    expr_t *entry = expr_from_string("sqrt(s^2)/s", &bindings);
    matrix_t *source = mat_create_expr(1, 1, &entry);
    expr_context_t *context = expr_context_new();
    if (!expr_context_set(context, expr_bindings_get(bindings, "s"),
                          EXPR_CONTEXT_FREE, EXPR_CONTEXT_POSITIVE, NUM_NAN))
        return 1;
    matrix_t *display = mat_simplify_with_context(source, context);
    if (!display)
        return 1;
    expr_t *result = NULL;
    mat_get(display, 0, 0, &result);
    number_t value = expr_eval(result);
    fmt_print("Unit entry: {unit_entry:d}\n", FMT(unit_entry, num_eq(value, NUM_ONE)));
    num_destroy(&value);
    mat_free(display);
    mat_free(source);
    expr_context_free(context);
    expr_free(entry);
    expr_bindings_free(bindings);
    return 0;
}
```

Output:

```text
Unit entry: 1
```

## Guarded solving and inversion

`mat_solve_with_context(A, B, context)` solves `A X = B`, and
`mat_inverse_with_context(A, context)` solves against the identity. These opt-in
APIs require an explicit context and return caller-owned symbolic matrices,
including for numeric inputs. Release results with `mat_free()`.

Unlike the ordinary matrix solver, this implementation introduces a division
only after `expr_context_proves()` establishes that its pivot is non-zero. It
tries subsequent rows when the current candidate lacks evidence. Variable samples
are not assumptions; parameter bindings may provide evidence. All right-hand-side
columns share one elimination pass. Inputs remain unchanged, and parameter names
remain symbolic. Recompute from the original matrices after a context change.

A NULL result reports the reason through `errno`:

- `EAGAIN`: no pivot was proved non-zero. This is not a singularity claim; more
  assumptions or stronger algebraic reasoning may establish invertibility.
- `EDOM`: a remaining elimination column was structurally zero.
- `EINVAL`: missing context, empty matrices or incompatible dimensions.
- `ENOMEM`: allocation failure or unrepresentable working-array size.

An explicitly zero parameter is never accepted as a pivot, but an unreduced
symbolic zero can still report `EAGAIN`. This solver does not enumerate parameter
cases, establish the validity of pre-existing input-domain restrictions, or supply
numerically stable floating-point pivoting. Use the ordinary numerical APIs for
numerical conditioning. Dense symbolic work uses cubic elimination with expression
costs on top, and storage proportional to the augmented matrix. Existing APIs and
the Lab's default solve/inverse operations retain their existing behaviour.

This complete README example refuses an unproved pivot, then solves after adding
the precise assumption required:

```c
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    expr_t *x = expr_new_named_var(NUM_NAN, "x");
    matrix_t *a = mat_create_expr(1, 1, &x);
    matrix_t *b = mat_create_identity(1);
    expr_context_t *context = expr_context_new();
    matrix_t *result = mat_solve_with_context(a, b, context);
    fmt_print("Needs non-zero assumption: {zero_assumption}\n", FMT(zero_assumption, result == NULL && errno == EAGAIN));
    mat_free(result);
    if (!expr_context_set(context, x, EXPR_CONTEXT_FREE, EXPR_CONTEXT_NONZERO, NUM_NAN))
        return 1;
    result = mat_solve_with_context(a, b, context);
    if (!result)
        return 1;
    expr_t *entry = NULL;
    mat_get(result, 0, 0, &entry);
    fmt_print("Solution: {entry:unbound}\n", FMT(entry));
    mat_free(result);
    expr_context_free(context);
    mat_free(b);
    mat_free(a);
    expr_free(x);
    return 0;
}
```

Output:

```text
Needs non-zero assumption: 1
Solution: 1/x
```

## Source organisation

`src/matrix/matrix_cylindrical.c` keeps the Bessel I/K/Y and Struve H/L
implementations with their shared numerical and symbolic machinery. Those
shared helpers are private to the file.

`src/matrix/matrix_special.c` groups the polynomial recurrences, harmonic
polynomials, Lerch and q-digamma series, and spectral signal functions.
`matrix_maths.c` owns the common functional-calculus engine and elementary
and special matrix functions, with inverse operations beside their forward
partners. Both use the normal numeric and symbolic element tables and the same
analytic evaluation path. Formatting, integration and beautification retain their
separate source files because they have distinct responsibilities.

## Appell functions of two matrices

`mat_appell_F1(a,b1,b2,c,X,Y)`, `mat_appell_F2(a,b1,b2,c1,c2,X,Y)`,
`mat_appell_F3(a1,a2,b1,b2,c,X,Y)` and `mat_appell_F4(a,b,c1,c2,X,Y)` take borrowed
`number_t` scalar parameters and two borrowed square matrices of matching size.
They return a new matrix, released with `mat_free()`, or NULL when unsupported.

Pairs of diagonal numerical matrices use the scalar functions on corresponding eigenvalues.
Symbolic diagonal pairs retain their expression bindings. General numerical pairs must commute
exactly in their stored arithmetic and have dimension at most 64. Their infinity norms must lie
within the scalar convergence region, unless the series terminates as a finite polynomial.
The evaluator uses guarded joint matrix series, limited to total degree 2048 and 100000 cells.
It stops immediately when an entire coefficient row is structurally zero, since both recurrence
directions then remain zero. This avoids computing a scalar convergence bound's remaining terms
for nilpotent matrix pairs.
Invalid lower parameters, non-commutation, incompatible shapes and exhausted work budgets return
NULL. General non-diagonal symbolic pairs and analytic continuation are not implemented.

See the [runnable cross-module Appell example](number.md#appell-functions-f₂-f₃-and-f₄), including
its output, for evaluation on a commuting nilpotent pair.

## Signal functions

`mat_sgn`, `mat_step`, `mat_rect`, `mat_tri`, `mat_circ` and `mat_sinc` apply their
[scalar signal functions](expression.md#signal-functions-and-distributions)
through spectral matrix functional calculus, not entry by entry. Real pulse
functions require an appropriate real spectrum and remain subject to the
existing spectral engine's supported matrix classes. They are not holomorphic
at their breakpoints. Normalised sinc is entire; repeated-eigenvalue triangular
numeric matrices use its Taylor derivatives, including at zero.

`mat_sgn(a)` maps negative, zero and positive real eigenvalues to -1, zero and
+1 respectively. It uses the same supported spectral matrix classes as
`mat_step`, including its symbolic callback path, and returns a newly allocated
matrix or `NULL` when unsupported. Finite complex eigenvalues map to `z/abs(z)`;
this spectral direction convention differs from the conventional analytic matrix
sign on complex spectra. NaN and non-real infinite spectral values produce NaN.
Signum is discontinuous at zero, and complex direction normalisation is not
holomorphic. General complex Jordan-block calculus is therefore unsupported.

README signum example:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t diagonal[] = {NUM_NEG_ONE, NUM_ZERO, NUM_ONE};
    matrix_t *a = mat_create_diagonal(3u, diagonal);
    matrix_t *b = mat_sgn(a);
    if (b) {
        fmt_print("sgn(diag(-1, 0, 1)) = diag({negative:.0f}, {zero:.0f}, {positive:.0f})\n",
            FMT(negative, num_to_double(mat_get_num(b, 0, 0))),
            FMT(zero, num_to_double(mat_get_num(b, 1, 1))),
            FMT(positive, num_to_double(mat_get_num(b, 2, 2))));
    }
    mat_free(b);
    mat_free(a);
    return 0;
}
```

Output:

```text
sgn(diag(-1, 0, 1)) = diag(-1, 0, 1)
```

README example:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    NUM_SCOPE(scope);
    number_t diagonal[] = {NUM_NEG_ONE, NUM_ZERO, NUM_ONE};
    matrix_t *a = mat_create_diagonal(3u, diagonal);
    matrix_t *b = mat_step(a);
    if (b) {
        fmt_print("step(diag(-1, 0, 1)) = diag({negative:.1f}, {zero:.1f}, {positive:.1f})\n",
            FMT(negative, num_to_double(mat_get_num(b, 0, 0))),
            FMT(zero, num_to_double(mat_get_num(b, 1, 1))),
            FMT(positive, num_to_double(mat_get_num(b, 2, 2))));
    }
    mat_free(b);
    mat_free(a);
    return 0;
}
```

Output:

```text
step(diag(-1, 0, 1)) = diag(0.0, 0.5, 1.0)
```

## Representation

`matrix_t` is an opaque struct. Clients hold a pointer and access it only through
the API. Internally each matrix carries:

- a pointer to an element vtable (arithmetic, conversion, formatting)
- a pointer to a storage vtable (construction, get/set, layout queries)
- a `rows × cols` size pair
- a storage payload whose layout depends on the chosen storage kind

## Capabilities

- element families:
  - `MAT_TYPE_NUMBER` backed by `number_t`, covering exact rational, floating, and complex numeric entries
  - `MAT_TYPE_EXPR` backed by retained `expr_t *` symbolic entries
- storage kinds:
  - dense (fully materialised)
  - sparse (stores only non-zero elements explicitly)
  - identity (zero storage, materialises on write)
  - diagonal (stores only the main diagonal)
  - upper triangular (stores entries on and above the diagonal)
  - lower triangular (stores entries on and below the diagonal)
- arithmetic: scalar multiply/divide, matrix add, subtract, multiply
- structural: transpose, conjugate, Hermitian (conjugate transpose)
- string I/O: parse matrices from strings, render them back to strings, and print them with matrix-aware format specifiers
- linear algebra: determinant, trace, characteristic polynomial, minimal polynomial, polynomial application, adjugate, inverse, block inverse, Schur complements, solve, block solve, eigenvalues, eigendecomposition, eigenvectors, eigenspaces, generalised eigenspaces, Jordan-chain helpers, rank, pseudoinverse, nullspace
- symbolic matrix calculus: entrywise derivatives and antiderivatives, ordered
  higher and mixed calculus, Jacobian helpers, constant-matrix power shortcuts,
  plus derivative helpers for trace, determinant, inverse, block inverse, solve,
  and block solve
- matrix norms: 1-norm, infinity-norm, Frobenius norm, 2-norm
- matrix factorisations: LU, QR, Cholesky, SVD, Schur
- condition number computation
- matrix functions: named APIs for every applicable single-variable analytic or
  meromorphic Number function, including the complete trigonometric and
  hyperbolic families, principal inverse functions, zeta, dilogarithm, gamma,
  error, normal-distribution, Lambert W, and exponential-integral functions;
  complete matrix-expression input uses the same function vocabulary
- power functions: integer power, principal numeric power, exact symbolic
  spectral powers for eligible `1×1` and `2×2` matrices, and retained symbolic
  exponents for supported diagonalizable numeric square matrices of any order
- numeric eigendecomposition and matrix functions are computed through the high-precision numeric `number_t` layer regardless of how the original numeric entries were written

## `expr_t *` Matrices

For numeric matrices, `int mat_trace(const matrix_t *A, number_t *trace)`
returns the trace through the required output pointer. It returns zero on
success and a non-zero status on failure. Initialise the output to
`NUM_ZERO` and release the resulting number with `num_destroy`.
For symbolic matrices, use `mat_trace_expr` and release the returned
`expr_t *` with `expr_free`.

`matrix_t` also supports symbolic `expr_t *` elements through `MAT_TYPE_EXPR`.
These matrices retain every stored `expr_t *` handle, so overwrites, copies,
materialisation, and destruction are reference-count safe.

What currently works for `expr` matrices:

- construction in dense, sparse, identity, diagonal, and compatible structured layouts
- string-based construction through `mat_from_string(...)` and `mat_from_string_expr(...)` for real, complex, and symbolic matrices
- element access, copy, transpose, conjugate
- add, subtract, multiply
- scalar multiply/divide through the normal promotion rules
- exact determinant, trace, characteristic polynomial, minimal polynomial, polynomial application, adjugate
- exact inverse and solve, including larger dense symbolic cases
- exact symbolic pseudoinverse, least-squares, rank, and nullspace, including rank-deficient rectangular cases
- exact Schur complements, block inverses, and block solves, including symbolic `expr` block expressions when the leading block is invertible
- eigenspaces, generalised eigenspaces, Jordan chains, and Jordan block-size profiles for disciplined symbolic cases
- entrywise symbolic matrix derivatives with respect to a chosen `expr` variable
- ordered higher and mixed derivatives through `mat_deriv_sequence(...)`
- entrywise symbolic antiderivatives and iterated integrals through
  `mat_integrate(...)`, `mat_integrate_sequence(...)` and
  `mat_integrate_family(...)`
- row-major Jacobian extraction for matrix-valued symbolic outputs
- symbolic derivative helpers for `trace(A)`, `det(A)`, and `A^{-1}`
- symbolic derivative helper for `solve(A, B)`
- symbolic matrix functions for exact structured square inputs
  - diagonal matrices
  - upper- and lower-triangular matrices
  - repeated-diagonal triangular cases such as Jordan blocks
- symbolic pretty-printing with one shared binding footer for the whole matrix
- `mat_to_text(...)`, `mat_printf(...)`, and `mat_sprintf_text(...)` for matrix-aware symbolic and numeric output

What is still intentionally unsupported for `expr` matrices:

- general numerical inverse / solve / least-squares
- LU / QR / Cholesky / SVD / Schur
- numerical eigensolvers
- general dense Schur-based matrix functions on arbitrary `expr` inputs
- full general symbolic Jordan normal form / arbitrary dense symbolic spectral decomposition

The current design is to use `matrix<expr_t *>` for symbolic construction,
differentiation, and exact structured operations, then evaluate to a numeric
matrix type when you want the full numerical linear-algebra toolbox.

## Native Matrix-expression Grammar

`mat_expression_from_string(...)` owns the complete matrix-expression grammar.
Clients should pass input through unchanged rather than recognising matrix
function names or rewriting syntax themselves.

Compact literals use spaces or commas between columns and semicolons between
rows. Parentheses may group complete expressions. `+` and `-` operate on
equally sized matrices, `.` is ordered matrix multiplication, and `^` accepts
integer, fractional or symbolic exponents. Matrix division has no parser
operator because `A/B` does not say whether `A inv(B)` or `inv(B) A` is meant.

The native collision-free matrix-function table recognises these names:

| Canonical operation | Aliases |
|---|---|
| `inverse` | `inv` |
| `det` | `determinant` |
| `trace` | `tr` |
| `transpose` | `trans` |
| `hermitian` | `adjoint`, `ctranspose`, `conjtrans`, `conjugate_transpose` |

The Hermitian operation is the conjugate transpose. Its postfix spellings are
`^dagger`, `^H`, `^*`, `^†` and `†`. Determinants additionally accept paired
`|A|`, `||A||` and `‖A‖` delimiters. Missing closing bars are rejected, and the
result of a determinant or trace is a scalar.

When a scalar identity multiple is unambiguous, `lambdaI`, `lambda.I` and
`lambda*I` are accepted. Greek ASCII names, `@` aliases and Unicode spellings
normalise to the same binding, so `lambda`, `@lambda` and `λ` all denote λ.

Matrix entries use the scalar expression parser. Consequently `conj(z)`,
`conjugate(z)` and `z^*` are equivalent, as are `abs(z)` and paired `|z|`.
For complex scalars the latter is the modulus `sqrt(z*z^*)`.

`Dx(A)` differentiates each entry with respect to `x`, while `Dxx(A)` repeats
the derivative and `Dxy(A)` differentiates in the stated order. `@S(A)dx`
produces an indefinite entrywise integral, whereas `@S^x(A)dx` produces the
corresponding antiderivative without additive constants. A displayed indefinite
matrix integral has one
independent constant per entry and is formatted as `A(x) + C`, with `C`
carrying indexed constants such as `C₁₁` and `C₁₂`.

Examples and their outputs are:

```text
Input:  Dxx(x^3 xy; y^2 x^2y)
Output: (6x, 0; 0, 2y)

Input:  Dxy(x^2y x*y^2; y^3 x^3y)
Output: (2x, 2y; 0, 3x²)
```

## Example

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"
#include "number-t.h"

int main(void) {
    /* Hermitian 2×2 matrix with eigenvalues 1 and 4:
     *   [ 2    1+i ]
     *   [ 1-i  3   ]
     */
    matrix_t *A = mat_from_string("(2, 1+i; 1-i, 3)");
    number_t eigenvalues[2] = {num_new(), num_new()};
    matrix_t *evecs = NULL;

    mat_eigendecompose(A, eigenvalues, &evecs);

    fmt_print("eigenvalue[0] = {value:.0n}\n", FMT(value, eigenvalues[0]));
    fmt_print("eigenvalue[1] = {value:.0n}\n", FMT(value, eigenvalues[1]));

    mat_free(A);
    mat_free(evecs);
    num_destroy(&eigenvalues[0]);
    num_destroy(&eigenvalues[1]);
    return 0;
}
```

Expected output:

```text
eigenvalue[0] = 1
eigenvalue[1] = 4
```

### String-based symbolic example

The string parser is especially handy when you want to build a symbolic matrix
directly from a compact mathematical expression. Here is a small spin-½
Hamiltonian with detuning `Δ` and coupling `Ω`. The input uses the ASCII alias
forms `@DELTA` and `@OMEGA`, so you do not need to type Greek letters at the
keyboard:

```c
#include "format-t.h"
#include "expression-t.h"
#include "matrix-t.h"

int main(void)
{
    mat_bindings_t *bindings = NULL;
    matrix_t *H = mat_from_string_expr(
        "{ (@DELTA, @OMEGA; @OMEGA, -@DELTA) | @DELTA = 1.5; @OMEGA = 0.25 }",
        &bindings);
    expr_t *delta = mat_bindings_get(bindings, "@DELTA");
    matrix_t *charpoly = mat_charpoly(H);
    expr_t *detH = NULL;
    expr_t *ddet_dDelta = mat_deriv_det(H, delta);
    mat_get(charpoly, 2, 0, &detH);
    fmt_print("{H:pretty_layout}\ncharacteristic polynomial coefficients = {charpoly:pretty}\ndet(H) = "
              "{detH}\nd/dΔ det(H) = {ddet_dDelta}\n",
        FMT(H),
        FMT(charpoly),
        FMT(detH),
        FMT(ddet_dDelta));
    mat_bindings_free(bindings);
    expr_free(ddet_dDelta);
    mat_free(charpoly);
    mat_free(H);
    return 0;
}
```

Illustrative output:

```text
{ (
  Δ  Ω
  Ω -Δ
) | Δ = 1.5; Ω = 0.25 }
characteristic polynomial coefficients = { (1; 0; -(Δ² + Ω²)) | Δ = 1.5; Ω = 0.25 }
det(H) = { -(Δ² + Ω²) | Δ = 1.5; Ω = 0.25 }
d/dΔ det(H) = { -2Δ | Δ = 1.5 }
```

### Symbolic quantum-mechanics example

Here is a symbolic two-level Hamiltonian for a driven spin-½ system,

`H = Δσ_z + Ωσ_x`,

written in matrix form as

`(Δ, Ω; Ω, -Δ)`.

In code below, the matrix is entered with the keyboard-friendly aliases
`@DELTA` and `@OMEGA`, while the formatter still prints the normalised Greek
symbols in the output.

This is a pleasing example because the algebra stays exact:

- `tr(H) = 0`
- `H² = (Δ² + Ω²) I`
- the characteristic polynomial is `λ² - (Δ² + Ω²)`
- the eigenvalues are `±sqrt(Δ² + Ω²)`

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "expression-t.h"
#include "matrix-t.h"

int main(void)
{
    mat_bindings_t *bindings = NULL;
    number_t delta = num_create_from_double(1.5);
    number_t omega = num_create_from_double(0.25);
    matrix_t *H = mat_from_string_expr(
        "(@DELTA, @OMEGA; @OMEGA, -@DELTA)",
        &bindings);
    matrix_t *H2 = mat_pow_int(H, 2);
    matrix_t *P = mat_charpoly(H);
    expr_t *evals[2] = {NULL, NULL};
    expr_t *trace = NULL;
    expr_t *c2 = NULL;

    expr_set_val(mat_bindings_get(bindings, "@DELTA"), delta);
    expr_set_val(mat_bindings_get(bindings, "@OMEGA"), omega);

    mat_eigenvalues_expr(H, evals);
    mat_trace_expr(H, &trace);
    mat_get(P, 2, 0, &c2);
    fmt_print("H = {H:pretty_layout}\nH² = {H2:pretty}\ntr(H) = {trace}\ncharpoly constant term = "
              "{c2}\neigenvalues = {first}, {second}\n",
        FMT(H),
        FMT(H2),
        FMT(trace),
        FMT(c2),
        FMT(first, evals[0]),
        FMT(second, evals[1]));
    num_destroy(&omega);
    num_destroy(&delta);
    mat_bindings_free(bindings);
    mat_free(P);
    mat_free(H2);
    mat_free(H);
    return 0;
}
```

Illustrative output:

```text
H = { (
  Δ  Ω
  Ω -Δ
) | Δ = 1.5, Ω = 0.25 }
H² = { (Δ² + Ω², 0; 0, Ω² + Δ²) | Δ = 1.5, Ω = 0.25 }
tr(H) = 0
charpoly constant term = { -(Δ² + Ω²) | Δ = 1.5, Ω = 0.25 }
eigenvalues = { √(Δ² + Ω²) | Δ = 1.5, Ω = 0.25 }, { -√(Δ² + Ω²) | Δ = 1.5, Ω = 0.25 }
```

---

## API Reference

All declarations are in `include/matrix-t.h`.

### Types

```c
typedef enum {
    MAT_NORM_1,      /* 1-norm (max column sum) */
    MAT_NORM_INF,    /* Infinity-norm (max row sum) */
    MAT_NORM_FRO,    /* Frobenius norm */
    MAT_NORM_2       /* 2-norm (largest singular value) */
} mat_norm_type_t;

typedef struct {
    matrix_t *P;  /* Permutation matrix */
    matrix_t *L;  /* Lower triangular */
    matrix_t *U;  /* Upper triangular */
} mat_lu_factor_t;

typedef struct {
    matrix_t *Q;  /* Unitary/orthogonal factor */
    matrix_t *R;  /* Upper triangular factor */
} mat_qr_factor_t;

typedef struct {
    matrix_t *L;  /* Lower triangular factor */
} mat_cholesky_t;

typedef struct {
    matrix_t *U;  /* Left singular vectors */
    matrix_t *S;  /* Diagonal singular values */
    matrix_t *V;  /* Right singular vectors */
} mat_svd_factor_t;

typedef struct {
    matrix_t *Q;  /* Unitary Schur vectors */
    matrix_t *T;  /* Upper-triangular Schur form */
} mat_schur_factor_t;

typedef struct _mat_bindings_t mat_bindings_t;

typedef enum {
    MAT_STRING_INLINE_SCIENTIFIC,
    MAT_STRING_INLINE_PRETTY,
    MAT_STRING_LAYOUT_SCIENTIFIC,
    MAT_STRING_LAYOUT_PRETTY
} mat_string_style_t;
```

### Construction

#### Allocate without filling

Use these when you need to fill elements sparsely (e.g. a single diagonal or one
off-diagonal element). For bulk initialisation prefer the `mat_create_*` forms below.

| Function | Element type | Description |
|---|---|---|
| `mat_new(rows, cols)` | `number_t` | Allocate an uninitialised `rows × cols` matrix of `number_t` values |
| `mat_new_expr(rows, cols)` | `expr_t *` | Allocate an uninitialised `rows × cols` matrix of retained `expr_t *` handles |
| `mat_new_sparse(rows, cols)` | `number_t` | Allocate an uninitialised sparse `rows × cols` matrix of `number_t` values |
| `mat_new_sparse_expr(rows, cols)` | `expr_t *` | Allocate an uninitialised sparse `rows × cols` matrix of retained `expr_t *` handles |
| `matsq_new(n)` | `number_t` | Allocate an uninitialised `n × n` matrix of `number_t` values |

#### Allocate and fill from a flat array

| Function | Element type | Description |
|---|---|---|
| `mat_create(rows, cols, data)` | `number_t` | Allocate and fill from a row-major `number_t[]`; each entry is cloned into matrix-owned storage |
| `mat_create_expr(rows, cols, data)` | `expr_t *` | Allocate and fill from a row-major `expr_t * []`; each handle is retained by the matrix |

#### Identity matrices

Identity matrices carry no element storage. The first write to any element
materialises the matrix as dense.

| Function | Element type | Description |
|---|---|---|
| `mat_create_identity(n)` | `number_t` | `n × n` identity matrix of exact numeric ones and zeros |
| `mat_create_identity_expr(n)` | `expr_t *` | `n × n` identity matrix of symbolic ones and zeros |

#### Diagonal matrices

Diagonal matrices store only their main diagonal explicitly. They are useful
when every off-diagonal entry is known to be zero and you want that structure
to survive through compatible operations.

| Function | Element type | Description |
|---|---|---|
| `mat_create_diagonal(n, diagonal)` | `number_t` | `n × n` diagonal matrix of cloned `number_t` values |
| `mat_create_diagonal_expr(n, diagonal)` | `expr_t *` | `n × n` diagonal matrix of retained `expr_t *` handles |

### Destruction

- `void mat_free(matrix_t *A)` — free all memory owned by `A`, including element storage.

Numeric entries belong to the matrix and survive any temporary `NUM_SCOPE`
used while constructing or updating it. This applies to dense, sparse,
diagonal and triangular storage, including matrix-function results.
Numeric reads made with `mat_get_num()` are independent copies but follow
the usual temporary-number scope rules: explicitly detach a read result if
it must outlive its active scope, and destroy detached results after use.

### Element Access

- `void mat_get(const matrix_t *A, size_t i, size_t j, void *out)` — low-level accessor that writes the entry at row `i`, column `j` into `out` using the matrix's native stored element representation. The caller must pass a pointer to the matching underlying type. For numeric matrices this means reading the concrete stored numeric element directly; for `MAT_TYPE_EXPR`, the written value is a borrowed `expr_t *`.
- `number_t mat_get_num(const matrix_t *A, size_t i, size_t j)` — high-level numeric accessor that always returns an owning `number_t`. Use this when you want a uniform numeric read regardless of the matrix's underlying storage type, or when reading a symbolic entry as its current evaluated numeric value.
- `void mat_set(matrix_t *A, size_t i, size_t j, const void *val)` — copy `val` into position `(i, j)`. For `MAT_TYPE_EXPR`, the matrix retains the incoming handle.
- `size_t mat_get_row_count(const matrix_t *A)` — number of rows.
- `size_t mat_get_col_count(const matrix_t *A)` — number of columns.

Sparse matrices are useful when most entries are zero and only a relatively
small number of values need to be stored explicitly. Typical examples include
diagonal matrices, banded matrices, graph adjacency matrices, and large linear
systems where each row contains only a few nonzero coefficients.

Use the sparse helpers when you want to inspect whether a matrix is currently
stored sparsely, count its nonzero entries, convert a dense matrix to sparse
form to save space, or materialise a sparse matrix as dense form for printing
or for algorithms that expect all entries to be stored explicitly.

- `bool mat_is_sparse(const matrix_t *A)` — returns true if matrix uses sparse storage.
- `size_t mat_nonzero_count(const matrix_t *A)` — number of non-zero elements.
- `matrix_t *mat_to_sparse(const matrix_t *A)` — convert to sparse storage.
- `matrix_t *mat_to_dense(const matrix_t *A)` — convert to dense storage.

Structural queries answer a mathematical question about the entries of a matrix
rather than merely describing its internal storage. They are useful when
checking factorisation results or deciding whether a specialised algorithm is
applicable.

- `bool mat_is_diagonal(const matrix_t *A)` — returns true when all off-diagonal entries are zero.
- `bool mat_is_upper_triangular(const matrix_t *A)` — returns true when all entries below the diagonal are zero.
- `bool mat_is_lower_triangular(const matrix_t *A)` — returns true when all entries above the diagonal are zero.

When an operation has an obviously structured result, the library tries to keep
that structure instead of immediately falling back to a fully materialised dense
matrix. In particular, factorisation outputs and compatible diagonal or
triangular matrix-function results preserve their natural layout. This also
applies to compatible `exp(ln(A))` round-trips, so diagonal or triangular
inputs are not flattened merely because an internal cache is involved.

### Bulk Element Access

- `void mat_set_data(matrix_t *A, const number_t *data)` — set every entry of a numeric matrix from a row-major `number_t` buffer.
- `void mat_set_data_expr(matrix_t *A, expr_t *const *data)` — set every entry of a symbolic matrix from a row-major `expr_t *` buffer. Each handle is retained by the matrix.
- `void mat_get_data(const matrix_t *A, number_t *data)` — read every entry of a numeric matrix into a row-major `number_t` buffer. Each returned `number_t` is owning and should later be destroyed with `num_destroy(...)`.
- `void mat_get_data_expr(const matrix_t *A, expr_t **data)` — read every entry of a symbolic matrix into a row-major `expr_t *` buffer. The returned handles are borrowed from the matrix.
- `void mat_set_data_raw(matrix_t *A, const void *data)` / `void mat_get_data_raw(const matrix_t *A, void *data)` — low-level generic bulk accessors that operate on the matrix's native public element family after you have already inspected `mat_typeof(A)`.

Rule of thumb:

- use `mat_set_data(...)` / `mat_get_data(...)` for ordinary numeric code
- use `mat_set_data_expr(...)` / `mat_get_data_expr(...)` for ordinary symbolic code
- use `*_raw` only in generic helper code that already knows, via `mat_typeof(...)`, whether it is handling a `number_t` matrix or a `expr_t *` matrix and wants one branch-local bulk access path

`*_raw` is not a more powerful numeric API. It is just the branch-after-type-check option for code that wants to stay generic over the two public matrix element families.

### Scalar Operations

Scalar functions return a new matrix. The scalar is broadcast to every element.
Mixed scalar/element types are supported; the result element type is the wider of
the two.

| Function | Scalar type | Description |
|---|---|---|
| `mat_scalar_mul(A, s)` | `number_t` | `s * A` |
| `mat_scalar_div(A, s)` | `number_t` | `A / s` |

### Matrix Operations

All binary operations require conforming dimensions (same shape for add/sub,
compatible shapes for mul). They return a newly allocated matrix.

| Function | Description |
|---|---|
| `mat_add(A, B)` | `A + B` — element-wise addition |
| `mat_sub(A, B)` | `A - B` — element-wise subtraction |
| `mat_mul(A, B)` | `A * B` — matrix multiplication |
| `mat_transpose(A)` | Transpose: `(A^T)_{ij} = A_{ji}` |
| `mat_conj(A)` | Element-wise complex conjugate |
| `mat_hermitian(A)` | Conjugate transpose: `A^† = conj(A)^T` |

#### Entrywise Matrix Calculus

```c
matrix_t *mat_deriv(const matrix_t *A, expr_t *wrt);
matrix_t *mat_deriv_sequence(const matrix_t *A, size_t count, expr_t *const *wrts);
matrix_t *mat_integrate(const matrix_t *A, expr_t *wrt);
matrix_t *mat_integrate_sequence(const matrix_t *A, size_t count, expr_t *const *wrts);
matrix_t *mat_integrate_family(const matrix_t *A, expr_t *wrt);
```

Returns the entrywise derivative of `A` with respect to `wrt`, so the output
has the same shape as `A` and each entry is

```text
∂A[i,j] / ∂wrt
```

For symbolic `MAT_TYPE_EXPR` matrices, the returned matrix is newly allocated
and continues to track later changes to any variables referenced by the
differentiated expressions.

For non-`expr` matrices, `A` is treated as a constant matrix and the result is a
newly allocated zero matrix with the same shape and element type as `A`.

`mat_deriv_sequence(...)` applies the variables in order. Repeated variables
give higher derivatives; distinct variables give mixed partial derivatives.
`mat_integrate_sequence(...)` uses the same ordered convention for iterated
antiderivatives. The basic integration functions omit arbitrary constants;
`mat_integrate_family(...)` appends one independent constant to every entry.

#### Matrix Calculus Helpers

```c
expr_t   *mat_deriv_trace_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
expr_t   *mat_deriv_det_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
matrix_t *mat_deriv_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
matrix_t *mat_integrate_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
expr_t   *mat_deriv_trace(const matrix_t *A, expr_t *wrt);
expr_t   *mat_deriv_det(const matrix_t *A, expr_t *wrt);
matrix_t *mat_deriv_inverse(const matrix_t *A, expr_t *wrt);
matrix_t *mat_deriv_inverse_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
matrix_t *mat_deriv_block_inverse(const matrix_t *A, size_t split, expr_t *wrt);
matrix_t *mat_deriv_block_inverse_by_name(const matrix_t *A, size_t split, mat_bindings_t *bindings, const char *name);
matrix_t *mat_deriv_solve(const matrix_t *A, const matrix_t *B, expr_t *wrt);
matrix_t *mat_deriv_solve_by_name(const matrix_t *A, const matrix_t *B, mat_bindings_t *bindings, const char *name);
matrix_t *mat_deriv_block_solve(const matrix_t *A, const matrix_t *B, size_t split, expr_t *wrt);
matrix_t *mat_deriv_block_solve_by_name(const matrix_t *A, const matrix_t *B, size_t split, mat_bindings_t *bindings, const char *name);
matrix_t *mat_jacobian_by_names(const matrix_t *A, mat_bindings_t *bindings, const char *const *names, size_t nnames);
matrix_t *mat_jacobian(const matrix_t *A, expr_t *const *vars, size_t nvars);
```

These helpers build on the symbolic `expr` matrix layer:

- `mat_deriv_by_name(A, bindings, n, "x")` looks up a parsed binding and differentiates entrywise with respect to it
- `mat_integrate_by_name(...)` performs the corresponding entrywise antiderivative
- `mat_deriv_trace_by_name(...)` and `mat_deriv_det_by_name(...)` do the same for `trace(A)` and `det(A)`
- `mat_deriv_trace(A, wrt)` returns the derivative of `trace(A)` as a symbolic scalar
- `mat_deriv_det(A, wrt)` returns the derivative of `det(A)` as a symbolic scalar
- `mat_deriv_inverse_by_name(...)` and `mat_deriv_block_inverse_by_name(...)` resolve a parsed binding name first, then differentiate the inverse helper
- `mat_deriv_inverse(A, wrt)` returns the derivative of `A^{-1}` as a symbolic matrix
- `mat_deriv_block_inverse(A, split, wrt)` returns the derivative of the symbolic block inverse of `A`
- `mat_deriv_solve_by_name(...)` and `mat_deriv_block_solve_by_name(...)` resolve a parsed binding name first, then differentiate the corresponding solve helper
- `mat_deriv_solve(A, B, wrt)` returns the derivative of the symbolic solution of `A X = B`
- `mat_deriv_block_solve(A, B, split, wrt)` returns the derivative of the symbolic block solution of `A X = B`
- `mat_jacobian_by_names(A, bindings, n, names, nnames)` resolves parsed binding names first, then builds the row-major Jacobian
- `mat_jacobian(A, vars, nvars)` returns a row-major Jacobian matrix with
  `rows(A) * cols(A)` rows and `nvars` columns

For symbolic `MAT_TYPE_EXPR` matrices, these helpers return newly allocated
symbolic results that continue to track later variable updates.

For non-`expr` matrices, they treat the matrix inputs as constants:

- `mat_deriv_trace(...)` and `mat_deriv_det(...)` return symbolic zero
- `mat_deriv_inverse(...)`, `mat_deriv_block_inverse(...)`, `mat_deriv_solve(...)`, and `mat_deriv_block_solve(...)`
  return zero matrices with the corresponding numeric shape and element type
- `mat_jacobian(...)` returns a zero symbolic Jacobian matrix of the same
  row-major shape it would use for a symbolic matrix

For `mat_jacobian(...)`, row `i * cols(A) + j` corresponds to the entry
`A[i,j]`, and column `k` corresponds to differentiation with respect to
`vars[k]`.

These APIs construct symbolic expression DAGs. A symbolic Jacobian is not a
numeric forward-mode JVP or reverse-mode VJP. The expression layer currently
provides numeric reverse-mode gradients for scalar outputs; a numeric
forward-mode tangent evaluator is a separate future facility.

### Linear Algebra

#### Determinant

```c
int mat_det(const matrix_t *A, number_t *determinant);
```

Computes the determinant of square matrix `A` and writes an owning numeric
result into `*determinant`.

Return values:

| Code | Meaning |
|---|---|
| `0` | Success |
| `-1` | `A` is NULL |
| `-2` | `A` is not square |
| `-3` | Allocation failure |

#### Inverse

```c
matrix_t *mat_inverse(const matrix_t *A);
```

Returns a newly allocated matrix containing the inverse of `A`, or NULL if `A`
is NULL, not square, or singular.

For `MAT_TYPE_EXPR`, inverse support now includes diagonal and triangular cases,
exact dense `2×2` / `3×3`, and the larger dense symbolic elimination path used
by the matrix tests.

#### Schur Complement

```c
matrix_t *mat_schur_complement(const matrix_t *A, size_t split);
```

Partitions a square matrix as

```text
A = [ A11  A12 ]
    [ A21  A22 ]
```

with `A11` of size `split × split`, and returns the Schur complement

```text
A22 - A21 A11^{-1} A12
```

as a newly allocated matrix. This is exact for supported symbolic `expr`
inputs as long as the leading block `A11` is invertible.

#### Block Inverse

```c
matrix_t *mat_block_inverse(const matrix_t *A, size_t split);
```

Uses the same top-left partition and Schur-complement algebra to build the full
inverse of `A` from block formulas. This is particularly useful for symbolic
workflows because it exposes block structure instead of forcing a single dense
elimination path from the outset.

#### Block Solve

```c
matrix_t *mat_block_solve(const matrix_t *A, const matrix_t *B, size_t split);
```

Solves `A X = B` using the same block partition and Schur-complement reduction.
It returns a newly allocated `X`, and is exact for supported symbolic `expr`
inputs when the leading block and the resulting Schur complement are invertible.

#### Solve

```c
matrix_t *mat_solve(const matrix_t *A, const matrix_t *B);
```

Solves the linear matrix equation `A X = B` for `X`. The coefficient matrix
`A` must be square and nonsingular, while `B` may contain one or more
right-hand sides.

When `A` is diagonal, upper triangular, or lower triangular, the library uses
direct substitution rather than first treating the problem as a dense general
system. General sparse systems go through LU factorisation followed by
triangular substitution on sparse-like working matrices. Diagonal solves also preserve compatible
right-hand-side layouts, so a sparse `B` stays sparse when the solution has
the same zero pattern.

#### Eigenvalues

```c
int mat_eigenvalues(const matrix_t *A, number_t *eigenvalues);
```

Computes all eigenvalues of square matrix `A` and writes them into the
caller-allocated `number_t[n]` buffer `eigenvalues`.

- **Hermitian matrices** — cyclic Jacobi sweep on the numeric `number_t` path;
  eigenvalues are real.
- **General matrices** — Hessenberg reduction followed by implicit QR. Eigenvalues
  may be complex even when `A` has real elements, and are returned through
  `number_t`.

Return values: `0` on success, negative on error.

#### Eigendecomposition

```c
int mat_eigendecompose(const matrix_t *A,
                       number_t *eigenvalues,
                       matrix_t **eigenvectors);
```

Computes eigenvalues and eigenvectors simultaneously. `eigenvalues` may be NULL
if only eigenvectors are needed. On success `*eigenvectors` is set to a newly
allocated `n × n` matrix whose columns are the eigenvectors.

- **Hermitian matrices** — Jacobi path; eigenvectors are orthonormal.
- **General matrices** — Schur decomposition path; eigenvectors are computed by
  back-substitution from the upper triangular Schur factor, then multiplied by
  the unitary Schur factor Q to transform back to the original basis.

Return values: `0` on success, negative on error.

#### Eigenvectors only

```c
matrix_t *mat_eigenvectors(const matrix_t *A);
```

Convenience wrapper around `mat_eigendecompose` that discards the eigenvalues.
Returns a newly allocated eigenvector matrix, or NULL on error.

#### Linear Systems

```c
matrix_t *mat_solve(const matrix_t *A, const matrix_t *B);
```

Solves `A * X = B` for `X` using Gaussian elimination with partial pivoting.
`A` must be square and `B` must have the same number of rows as `A`. Returns a
newly allocated matrix `X`, or NULL on error.

```c
matrix_t *mat_least_squares(const matrix_t *A, const matrix_t *B);
```

Computes a best-fit solution to `A * X = B`. When the system does not admit a
clean exact solve, this returns the `X` that minimises the residual norm
`||A*X - B||`.

- Numeric matrix types use a QR-based solve for full-column-rank overdetermined
  systems and fall back to the Moore-Penrose pseudoinverse for rank-deficient
  or underdetermined cases.
- `MAT_TYPE_EXPR` supports exact symbolic least-squares through exact symbolic
  pseudoinverses, including rank-deficient rectangular systems.

Example:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    number_t A_data[] = {
        num_create_from_double(0.0), num_create_from_double(1.0),
        num_create_from_double(1.0), num_create_from_double(1.0),
        num_create_from_double(2.0), num_create_from_double(1.0)
    };
    number_t B_data[] = {
        num_create_from_double(1.0),
        num_create_from_double(3.0),
        num_create_from_double(5.1)
    };

    matrix_t *A = mat_create(3, 2, A_data);
    matrix_t *B = mat_create(3, 1, B_data);
    matrix_t *X = mat_least_squares(A, B);

    fmt_print("{X:pretty_layout}\n", FMT(X));

    for (size_t i = 0; i < 6; ++i)
        num_destroy(&A_data[i]);
    for (size_t i = 0; i < 3; ++i)
        num_destroy(&B_data[i]);
    mat_free(X);
    mat_free(B);
    mat_free(A);
    return 0;
}
```

Output:

```text
(
              2.05
  0.98333333333333
)
```

Returns a newly allocated matrix, or NULL on error.

#### Rank and Pseudoinverse

```c
int mat_rank(const matrix_t *A);
```

Computes the rank of matrix `A`.

- For numeric element types, rank is computed via SVD. The cutoff between zero
  and nonzero singular values is chosen from the matrix size, the largest
  singular value, and the element type's numerical precision.
- For `MAT_TYPE_EXPR`, rank is computed exactly by symbolic elimination using
  exact-zero checks on the reduced expression entries.

Returns the rank (non-negative integer), or a negative value on error.

```c
matrix_t *mat_pseudoinverse(const matrix_t *A);
```

Computes the Moore-Penrose pseudoinverse `A⁺`. The pseudoinverse generalises
the ordinary matrix inverse to rectangular or singular matrices. It is useful
for least-squares problems, minimum-norm solutions, projection operators, and
for working with matrices that do not admit a true inverse.

In particular, the pseudoinverse is useful when solving systems that are
overdetermined, underdetermined, or rank-deficient. In those settings it
provides the standard inverse-like object used to compute best-fit or
minimum-norm solutions.

When `A` is square and nonsingular, the pseudoinverse coincides with the
ordinary inverse.

- Numeric matrix types compute the pseudoinverse via SVD.
- `MAT_TYPE_EXPR` supports exact symbolic pseudoinverses for rectangular and
  rank-deficient inputs through exact full-rank factorisation.

Returns a newly allocated matrix, or NULL on error.

```c
matrix_t *mat_nullspace(const matrix_t *A);
```

Computes a basis for the nullspace of `A` (all `x` such that `A*x = 0`).

- Numeric element types build the basis from the eigendecomposition of `Aᵀ*A`.
- `MAT_TYPE_EXPR` computes the nullspace basis exactly by symbolic reduction.

Returns a matrix whose columns span the nullspace, or NULL on error.

#### Matrix Norms

```c
int mat_norm(const matrix_t *A, mat_norm_type_t type, number_t *out);
```

Computes a matrix norm. The norm type is specified by `type`:

| Type | Norm |
|---|---|
| `MAT_NORM_1` | 1-norm (max column sum) |
| `MAT_NORM_INF` | Infinity-norm (max row sum) |
| `MAT_NORM_FRO` | Frobenius norm |
| `MAT_NORM_2` | 2-norm (largest singular value) |

Returns 0 on success, negative on error. The result is written to `*out` as an
owning `number_t`.
Initialise the output to `NUM_NAN`, and release a successful result with
`num_destroy()`. This also applies inside a numerical scope, since diagonal
norm results are detached from the scope.

```c
int mat_condition_number(const matrix_t *A, mat_norm_type_t type, number_t *out);
```

Computes the condition number of `A` in the specified norm and writes it to
`*out` as an owning `number_t`. The condition number measures how sensitive a
linear system involving `A` is to perturbations: small values indicate a
well-conditioned problem, while large values indicate numerical sensitivity.
For singular matrices the result is infinity. Returns 0 on success, negative
on error.

#### Matrix Factorisations

##### LU Factorisation

```c
int mat_lu_factor(const matrix_t *A, mat_lu_factor_t *out);
void mat_lu_factor_free(mat_lu_factor_t *out);
```

Computes `P * A = L * U` where `P` is a permutation matrix, `L` is lower triangular
with unit diagonal, and `U` is upper triangular. The result is stored in the
`mat_lu_factor_t` struct containing `P`, `L`, and `U`. For sparse-like inputs,
the permutation and triangular factors keep sparse storage where possible, and
the factorisation uses sparse row operations for elimination rather than first
materialising the working matrices densely.
Returns 0 on success, negative on error. Use
`mat_lu_factor_free` to release the factorisation.

##### QR Factorisation

```c
int mat_qr_factor(const matrix_t *A, mat_qr_factor_t *out);
void mat_qr_factor_free(mat_qr_factor_t *out);
```

Computes `A = Q * R` where `Q` is unitary (orthogonal for real matrices) and `R`
is upper triangular. The result is stored in the `mat_qr_factor_t` struct containing
`Q` and `R`. Returns 0 on success, negative on error. Use `mat_qr_factor_free` to
release the factorisation.

##### Cholesky Factorisation

```c
int mat_cholesky(const matrix_t *A, mat_cholesky_t *out);
void mat_cholesky_free(mat_cholesky_t *out);
```

Computes the Cholesky factorisation `A = L * L^H` for Hermitian positive-definite
matrices. The result is stored in the `mat_cholesky_t` struct containing `L`.
For sparse-like inputs, the returned factor keeps sparse storage. Returns 0 on
success, negative on error (including when `A` is not positive-definite). Use
`mat_cholesky_free` to release the factorisation.

##### Singular Value Factorisation

```c
int mat_svd_factor(const matrix_t *A, mat_svd_factor_t *out);
void mat_svd_factor_free(mat_svd_factor_t *out);
```

Computes the singular value factorisation

`A = U * S * V^H`

where `U` and `V` contain left and right singular vectors, and `S` contains the
singular values on its diagonal. The SVD is useful for rank analysis, numerical
conditioning, pseudoinverses, least-squares problems, and for working robustly
with rectangular or rank-deficient matrices.

The result is stored in the `mat_svd_factor_t` struct containing `U`, `S`, and
`V`. Returns 0 on success, negative on error. Use `mat_svd_factor_free` to
release the factorisation.

##### Schur Factorisation

```c
int mat_schur_factor(const matrix_t *A, mat_schur_factor_t *out);
void mat_schur_factor_free(mat_schur_factor_t *out);
```

Computes the Schur factorisation

`A = Q * T * Q^H`

where `Q` is unitary and `T` is upper triangular. This is the standard stable
representation used for non-Hermitian eigenvalue problems and for matrix
functions such as `exp(A)`, `ln(A)`, and `sqrt(A)`.

The result is stored in the `mat_schur_factor_t` struct containing `Q` and `T`.
These factors are returned as numeric `matrix_t` values (`MAT_TYPE_NUMBER`)
even when the Schur data is complex, since `number_t` already covers complex
entries. Returns 0 on success, negative on error. Use
`mat_schur_factor_free` to release the decomposition.

### Matrix Functions

All matrix functions accept a square matrix and return a newly allocated result,
or NULL on error (NULL input, non-square input, unsupported element type,
unsupported spectral domain, or internal allocation failure). MARS exposes the
single-variable analytic and meromorphic functions from the Number API as
matrix functions. Discrete operations, predicates, ordering operations and
multivariate scalar operations without a canonical definition for
non-commuting matrices are deliberately excluded.

Every matrix function uses the same algorithm: Schur decomposition followed by
the Parlett recurrence on the triangular Schur factor.

1. Compute `A = Q T Q*` (Schur decomposition; T is upper triangular, Q is unitary).
2. Apply the scalar function element-wise to the diagonal of T and propagate off-diagonal
   entries via the Parlett recurrence: `f(T)_{ij} = T_{ij}(f(T_{ii}) − f(T_{jj})) / (T_{ii} − T_{jj})`.
   When `T_{ii} = T_{jj}` the recurrence uses a numerical derivative of the scalar function.
3. Reconstruct `f(A) = Q · f(T) · Q*`.

Numeric results are returned as `MAT_TYPE_NUMBER` matrices, so exact, floating,
and complex values all come back through the public `number_t` layer.

For `MAT_TYPE_EXPR`, the story is different:

- general dense Schur-based matrix functions remain unsupported
- exact symbolic matrix functions are implemented for structured inputs where the
  result can be expressed entrywise without numerical approximation
- when you want to continue numerically beyond that exact symbolic boundary,
  first evaluate the current symbolic matrix into a `number_t` snapshot with
  `mat_evaluate(...)`, then apply the usual numeric matrix function.
- that exact path also includes:
  - dense symbolic matrices with one common diagonal value and one common
    off-diagonal value, handled exactly for any matrix size through the
    rank-one projector formula
  - dense symbolic matrices of the form `A = αI + uvᵀ`, handled exactly for
    `n×n` inputs with `n ≥ 3` through the rank-one update formula
  - diagonalizable dense `2×2` symbolic matrices, evaluated via symbolic
    eigendecomposition rather than numerical Schur reduction
  - denser symbolic families satisfying an exact quadratic relation
    `A² = pA + qI`, which covers some dense `3×3` cases without falling back to
    numerical evaluation
  - denser symbolic families satisfying an exact cubic-linear relation
    `A³ = sA`, which covers another disciplined subset of dense `3×3` cases
    through an exact quadratic polynomial in `A`
  - the dense symbolic `4×4` path-style family with zero diagonal and one
    common nearest-neighbour coupling, recognised as an exact biquadratic
    quartic case `A⁴ = sA² + tI` without attempting a full general quartic
    solver
  - block-diagonal symbolic matrices whose diagonal blocks already belong to an
    exact symbolic family, which gives a disciplined exact route for useful
    `4×4` cases without attempting a full general quartic solver
  - permutation-similar block-diagonal symbolic matrices, where an exact
    principal reordering exposes independent symbolic blocks before the matrix
    function is applied blockwise and permuted back

| Function | Description |
|---|---|
| `mat_exp(A)` | Matrix exponential `eˢ` |
| `mat_log(A)` | Matrix (principal) logarithm |
| `mat_ln(A)` | Shorthand for `mat_log(A)` |
| `mat_log10(A)` | Matrix common logarithm, computed as `mat_log(A) / ln(10)` |
| `mat_lg(A)` | Shorthand for `mat_log10(A)` |
| `mat_sqrt(A)` | Matrix (principal) square root |
| `mat_cubrt(A)` | Matrix principal cube root |
| `mat_sin(A)` | Matrix sine |
| `mat_cos(A)` | Matrix cosine |
| `mat_tan(A)` | Matrix tangent |
| `mat_sec(A)` | Matrix secant |
| `mat_cosec(A)` | Matrix cosecant |
| `mat_cot(A)` | Matrix cotangent |
| `mat_versin(A)` | Matrix versed sine |
| `mat_vercos(A)` | Matrix versed cosine |
| `mat_coversin(A)` | Matrix coversed sine |
| `mat_covercos(A)` | Matrix coversed cosine |
| `mat_haversin(A)` | Matrix haversine |
| `mat_havercos(A)` | Matrix havercosine |
| `mat_hacoversin(A)` | Matrix hacoversine |
| `mat_hacovercos(A)` | Matrix hacovercosine |
| `mat_sinh(A)` | Matrix hyperbolic sine |
| `mat_cosh(A)` | Matrix hyperbolic cosine |
| `mat_tanh(A)` | Matrix hyperbolic tangent |
| `mat_sech(A)` | Matrix hyperbolic secant |
| `mat_cosech(A)` | Matrix hyperbolic cosecant |
| `mat_coth(A)` | Matrix hyperbolic cotangent |
| `mat_asin(A)` | Matrix arc sine |
| `mat_acos(A)` | Matrix arc cosine |
| `mat_atan(A)` | Matrix arc tangent |
| `mat_asec(A)` | Principal matrix arcsecant |
| `mat_acosec(A)` | Principal matrix arccosecant |
| `mat_acot(A)` | Principal matrix arccotangent |
| `mat_arcversin(A)` | Principal inverse matrix versed sine |
| `mat_arcvercos(A)` | Principal inverse matrix versed cosine |
| `mat_arccoversin(A)` | Principal inverse matrix coversed sine |
| `mat_arccovercos(A)` | Principal inverse matrix coversed cosine |
| `mat_archaversin(A)` | Principal inverse matrix haversine |
| `mat_archavercos(A)` | Principal inverse matrix havercosine |
| `mat_archacoversin(A)` | Principal inverse matrix hacoversine |
| `mat_archacovercos(A)` | Principal inverse matrix hacovercosine |
| `mat_asinh(A)` | Matrix inverse hyperbolic sine |
| `mat_acosh(A)` | Matrix inverse hyperbolic cosine |
| `mat_atanh(A)` | Matrix inverse hyperbolic tangent |
| `mat_asech(A)` | Principal inverse matrix hyperbolic secant |
| `mat_acosech(A)` | Principal inverse matrix hyperbolic cosecant |
| `mat_acoth(A)` | Principal inverse matrix hyperbolic cotangent |
| `mat_erf(A)` | Matrix error function |
| `mat_erfc(A)` | Matrix complementary error function |
| `mat_erfinv(A)` | Matrix inverse error function |
| `mat_erfcinv(A)` | Matrix inverse complementary error function |
| `mat_gamma(A)` | Matrix gamma function |
| `mat_bessel_I(A, order)` | Principal modified Bessel matrix function I_order(A), including I₀ and Jordan blocks |
| `mat_bessel_K(A, order)` | Principal modified Bessel matrix function K_order(A), using spectral functional calculus |
| `mat_bessel_Y(A, order)` | Principal ordinary Bessel matrix function Y_order(A), including Y₀ and analytic Jordan terms |
| `mat_struve_H(A, order)` | Principal ordinary Struve matrix function H_order(A), using its alternating matrix series |
| `mat_struve_L(A, order)` | Principal modified Struve matrix function L_order(A), including Jordan blocks |
| `mat_lgamma(A)` | Matrix log gamma function. Positive-branch inverses: `mat_lgammainv(y)` and `mat_lgammainv_m1(y)`. |
| `mat_digamma(A)` | Matrix digamma function (psi). Selected inverse: `mat_digammainv(y)`. |
| `mat_qdigamma(A, q)` | Matrix q-digamma function ψ_q(A), using the convergent Lambert matrix series and reciprocal-q continuation |
| `mat_lambert_S(Z, a, q, r, s, N)` | MARS-defined Lambert function of square matrix `Z`, with five scalar `number_t` parameters. Uses Taylor or spectral functional calculus, including supported non-diagonal matrices, rather than entrywise evaluation. See [the scalar definition and limits](expression.md#mars-defined-lambert-sum). The result is owned; release it with `mat_free()`. |
| `mat_trigamma(A)` | Matrix trigamma function. Selected inverse: `mat_trigammainv(y)`. |
| `mat_tetragamma(A)` | Matrix tetragamma function. Selected inverse: `mat_tetragammainv(y)`. |
| `mat_zeta(A)` | Analytically continued Riemann zeta matrix function. Selected inverse: `mat_zetainv(y)`. |
| `mat_zetap(A)` | Derivative of the Riemann zeta matrix function. Selected inverse: `mat_zetapinv(y)`. |
| `mat_dilog(A)` | Principal matrix dilogarithm. Selected inverse: `mat_diloginv(y)`. |
| `mat_clausen2(A)` | Analytic matrix Clausen function Cl₂(A). Selected inverse: `mat_clausen2inv(y)`. |
| `mat_clausen(order, A)` | Positive integer-order Clausen matrix function, including symbolic entries and repeated eigenvalues |
| `mat_polylog1(A)` | Principal order-one matrix polylogarithm Li₁(A). Selected inverse: `mat_polylog1inv(y)`. |
| `mat_harmonic_poly(A, degree)` | Finite harmonic matrix polynomial Hₙ(A) = Σₖ₌₁ⁿ Aᵏ/k |
| `mat_lerch_phi(A, s, a)` | Lerch matrix function Φ(A,s,a), evaluated by its convergent matrix power series |
| `mat_gammainv(A)` | Analytic inverse gamma matrix function on the increasing positive branch Γ₀⁻¹. |
| `mat_gammainv_m1(A)` | Analytic inverse gamma matrix function on the decreasing positive branch Γ₋₁⁻¹. |
| `mat_lgammainv_m1(A)` | Analytic inverse log-gamma matrix function on the decreasing positive branch. |
| `mat_normal_pdf(A)` | Matrix normal probability density function. Selected inverse: `mat_normal_pdfinv(y)`. |
| `mat_normal_cdf(A)` | Matrix normal cumulative distribution function |
| `mat_normal_logpdf(A)` | Matrix normal log probability density function. Selected inverse: `mat_normal_logpdfinv(y)`. |
| `mat_lambert_W0(A)` | Matrix Lambert W function (principal branch) |
| `mat_lambert_Wm1(A)` | Matrix Lambert W function (-1 branch) |
| `mat_productlog(A)` | Matrix product logarithm (Lambert W) |
| `mat_Ei(A)` | Matrix exponential integral Ei. Selected inverse: `mat_invEi(y)`. |
| `mat_Li(A)` | Principal matrix logarithmic integral Li(A) = Ei(log(A)). Selected inverse: `mat_invLi(y)`. |
| `mat_E1(A)` | Matrix exponential integral E1. Selected inverse: `mat_invE1(y)`. |

#### Selected special-function inverses

Forward and inverse functions share the ordinary numeric and symbolic element
tables, Taylor evaluation at repeated eigenvalues and spectral functional calculus.
Symbolic results retain live bindings after their input matrices are released,
including the tetragamma family. The ordinary matrix-function tests cover scalar
parity, supported Jordan blocks and changes to these retained bindings.

The following APIs share the [number module's selected inverse branches](number.md#selected-special-function-inverses):

| Family | APIs |
| --- | --- |
| Zeta | `mat_zetainv`, `mat_zetapinv`, `mat_invzetah_s`, `mat_invzetah_a` |
| Indexed zeta | `mat_zetainvn(y, n)` holds the scalar integer height index fixed over the spectrum. |
| Gamma | `mat_digammainv`, `mat_trigammainv`, `mat_tetragammainv`, `mat_gammainv`, `mat_gammainv_m1`, `mat_lgammainv`, `mat_lgammainv_m1`, `mat_factorialinv` |
| Exponential integrals | `mat_invE1`, `mat_invEi`, `mat_invLi` |
| Polylogarithms | `mat_diloginv`, `mat_polylog1inv`, `mat_clausen2inv` |
| Density and signal | `mat_normal_pdfinv`, `mat_normal_logpdfinv`, `mat_invsinc` |

Indexed inverse zeta uses the [Number definition and limits](number.md#selected-special-function-inverses).
It applies functional calculus to numerical and symbolic matrices; the spectrum must remain on a simple
local inverse sheet without a height-order change.

Each unary function accepts a borrowed square matrix and returns an owned matrix,
released with `mat_free()`. `mat_invzetah_s(y, a)` and
`mat_invzetah_a(y, s)` take a matrix target and a fixed scalar `number_t` parameter.
Matrix evaluation retains each scalar function's branch rules and the Hurwitz parameter restrictions.
Missing or non-square inputs, allocation failures and unsupported matrix cases
return NULL. Invalid scalar branches can produce NaN entries.

These are analytic matrix functions: diagonal spectra use scalar values,
non-diagonal matrices use functional calculus, and supported repeated-eigenvalue
blocks use symbolic Taylor derivatives. They do not apply the inverse to each
entry. Branch singularities and unresolved formal higher derivatives may prevent
a repeated-eigenvalue calculation.
For example, applying `mat_factorialinv()` to diag(120, 720) yields diag(5, 6).

#### Ordinary Bessel Y

`matrix_t *mat_bessel_Y(const matrix_t *A, const number_t *order)` evaluates
the Bessel function of the second kind by analytic matrix functional calculus.
Use `&NUM_ZERO` for `Y₀(A)`. Real or complex orders and numeric or supported
symbolic square matrices are accepted. Numeric entries and the order must
be finite. The spectrum must avoid zero and lie in an analytic domain of
the principal scalar branch; this restriction also applies to subsequent
symbolic bindings.

Diagonal numeric matrices call `num_bessel_Y(order, argument)` on their
diagonal entries. Other numeric matrices use a Hermite interpolation
polynomial, with Schur eigenvalues where needed. Repeated eigenvalues use
analytic derivatives from the scalar Bessel order recurrence, including
every required Jordan term and separated repeated eigenvalues. Symbolic
results retain bindings through the shared symbolic matrix machinery.
Neither path applies the function entrywise.

The function returns an owning matrix, released with `mat_free`, or NULL
for invalid numeric inputs, failed decomposition, non-finite scalar values
or unsupported symbolic structures. As with other spectral methods,
closely clustered numerical eigenvalues can reduce interpolation accuracy.
Complex coverage and working precision depend on the scalar Number backend.

For `A = I + N`, where `N² = 0`, `Y₀(A) = Y₀(1)I − Y₁(1)N`:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    number_t values[] = {NUM_ONE, NUM_ONE, NUM_ZERO, NUM_ONE};
    matrix_t *A = mat_create(2, 2, values);
    matrix_t *y0 = mat_bessel_Y(A, &NUM_ZERO);

    if (y0) {
        number_t entry = mat_get_num(y0, 0, 1);
        fmt_print("Y_0(A)[0,1] = {value:.6f}\n", FMT(value, num_to_double(entry)));
        num_destroy(&entry);
    }
    mat_free(y0);
    mat_free(A);
    return 0;
}
```

Output:

```text
Y_0(A)[0,1] = 0.781213
```

#### Ordinary Struve H

`matrix_t *mat_struve_H(const matrix_t *A, const number_t *order)` evaluates
the ordinary Struve function using the shared cylindrical matrix machinery.
It accepts finite real or complex orders and numeric or supported symbolic
square matrices. Numeric entries must be finite. Results retain symbolic
bindings, and Jordan blocks retain all required derivative terms.

The defining matrix series alternates in powers of `A²/4`, unlike the
modified Struve L series. Initial reciprocal-gamma zeros at exceptional
negative half-orders are skipped with the correct sign. Integer orders at
least −1 permit zero eigenvalues; other orders require a nonsingular matrix
whose spectrum lies in an analytic domain of the principal scalar branch.
Diagonal matrices use `num_struve_H(order, argument)` on their diagonal entries.

The result is an owning matrix, released with `mat_free`, or NULL for invalid
inputs, unavailable matrix powers, failed convergence or unsupported symbolic
structures. The numeric series shares the 4096-term limit and
precision-dependent norm bound with `mat_struve_L`.

For a nilpotent matrix with `A⁴ = 0`, `H₀(A) = (2/π)(A − A³/9)`:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    number_t values[] = {NUM_ZERO, NUM_ONE, NUM_ZERO, NUM_ZERO,
                         NUM_ZERO, NUM_ZERO, NUM_ONE, NUM_ZERO,
                         NUM_ZERO, NUM_ZERO, NUM_ZERO, NUM_ONE,
                         NUM_ZERO, NUM_ZERO, NUM_ZERO, NUM_ZERO};
    matrix_t *A = mat_create(4, 4, values);
    matrix_t *h0 = mat_struve_H(A, &NUM_ZERO);

    if (h0) {
        number_t entry = mat_get_num(h0, 0, 3);
        fmt_print("H_0(A)[0,3] = {value:.6f}\n", FMT(value, num_to_double(entry)));
        num_destroy(&entry);
    }
    mat_free(h0);
    mat_free(A);
    return 0;
}
```

Output:

```text
H_0(A)[0,3] = -0.070736
```

#### Modified Bessel K

`mat_bessel_K(A, order)` takes a square matrix and a pointer to a finite scalar
order, in that order, and returns a newly allocated matrix. Release it with
`mat_free`. The operation reconstructs the matrix function from scalar spectral
values; it is not elementwise application. A missing or non-finite order, or a
matrix unsupported by the shared spectral mapper, returns `NULL`.

The supported numerical path requires a diagonalisable square matrix. Unlike
the Bessel I and Struve series paths, this constructor does not add a separate
Jordan-block expansion. Each scalar spectral value obeys the principal branch
and numerical limits of [Bessel K](number.md#modified-bessel-k), including the
singularity at zero. Symbolic input matrices are not accepted by this mapper.

#### Modified Bessel I

`matrix_t *mat_bessel_I(const matrix_t *A, const number_t *order)` evaluates
the modified Bessel function of the first kind. The finite real or complex
scalar order is the second API argument; use `&NUM_ZERO` for `I₀(A)`.
Numeric and supported symbolic square matrices use analytic functional
calculus, with the same shared matrix series and symbolic reconstruction as
`mat_struve_L`. Symbolic results retain their bindings, including the
derivative terms required by Jordan blocks.

All integer orders permit zero eigenvalues. Negative integer orders are
normalised by `I₋ₙ(A) = Iₙ(A)`, so they remain regular on singular matrices.
For other orders the matrix must be nonsingular and its spectrum must lie in
an analytic domain of the principal branch. Diagonal numeric matrices call
`num_bessel_I(order, argument)` on their diagonal entries; other entries
remain zero.

The function returns an owning matrix, released with `mat_free`, or NULL
for invalid inputs, unavailable matrix powers, unsupported symbolic
structures or failed convergence. The shared numeric series has a limit of
4096 terms and a precision-dependent norm bound.

For a nilpotent matrix with `A³ = 0`, `I₀(A) = I + A²/4`:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    number_t values[] = {NUM_ZERO, NUM_ONE, NUM_ZERO,
                         NUM_ZERO, NUM_ZERO, NUM_ONE,
                         NUM_ZERO, NUM_ZERO, NUM_ZERO};
    matrix_t *A = mat_create(3, 3, values);
    matrix_t *I0 = mat_bessel_I(A, &NUM_ZERO);

    if (I0) {
        number_t entry = mat_get_num(I0, 0, 2);
        fmt_print("I_0(A)[0,2] = {value:.6f}\n", FMT(value, num_to_double(entry)));
        num_destroy(&entry);
    }
    mat_free(I0);
    mat_free(A);
    return 0;
}
```

Output:

```text
I_0(A)[0,2] = 0.250000
```

#### Modified Struve L

`matrix_t *mat_struve_L(const matrix_t *A, const number_t *order)` evaluates
the modified Struve function with a finite real or complex scalar order.
The input must be a square matrix; numeric entries must be finite. The result
is an owning matrix, released with `mat_free`. Supported symbolic matrices
retain their bindings through the shared symbolic functional calculus,
including Jordan blocks; unsupported symbolic structures return NULL.

This is analytic matrix functional calculus. Diagonal entries use
`num_struve_L(order, argument)`, and diagonalisable matrices can use the
same spectral reconstruction as `mat_bessel_K`. The defining
[modified Struve series](https://dlmf.nist.gov/11.2#E2) is evaluated with
matrix powers, so repeated eigenvalues and Jordan blocks retain all the
required derivative terms. Integer orders at least −1 admit zero eigenvalues.
Other orders require a nonsingular matrix, and fractional powers use the
principal branch; the spectrum must lie in a domain where that branch is analytic.

The series uses a precision-dependent norm bound and a limit of 4096 terms.
Unavailable matrix powers, non-finite scalar results, failed convergence and
invalid inputs return NULL. Spectral reconstruction may produce constant
expression entries, which can be read with `mat_get_num`.

For a nilpotent matrix with `A² = 0`, the order-zero result is `L₀(A) = 2A/π`:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    number_t values[] = {NUM_ZERO, NUM_ONE, NUM_ZERO, NUM_ZERO};
    matrix_t *A = mat_create(2, 2, values);
    matrix_t *L = mat_struve_L(A, &NUM_ZERO);

    if (L) {
        number_t entry = mat_get_num(L, 0, 1);
        fmt_print("L_0(A)[0,1] = {value:.6f}\n", FMT(value, num_to_double(entry)));
        num_destroy(&entry);
    }
    mat_free(L);
    mat_free(A);
    return 0;
}
```

Output:

```text
L_0(A)[0,1] = 0.636620
```

#### Clausen functions

`mat_clausen2(A)` and `mat_clausen(order, A)` use analytic matrix functional
calculus, not entrywise evaluation. The order must be a positive integer;
the matrix must be square. Numerical and symbolic entries are supported,
including derivatives for repeated eigenvalues and higher Taylor terms for
Jordan blocks. Symbolic results retain their bindings.

Scalar arguments are angles in radians. The spectrum must lie in a domain
where the [chosen scalar Clausen branch](qcomplex.md#clausen-functions) is
analytic. The functions return an owning matrix, or NULL for invalid inputs
or an unsupported matrix evaluation.

### Power Functions

#### Integer power

```c
matrix_t *mat_pow_int(const matrix_t *A, int n);
```

Computes `Aⁿ` via binary exponentiation. `n` may be zero (returns the
identity), positive, or negative (uses `mat_inverse` internally). Returns NULL
if `A` is NULL, not square, or inversion fails when `n < 0`.

#### Number power

```c
matrix_t *mat_pow(const matrix_t *A, const number_t *s);
```

For exact `1×1` and `2×2` inputs raised to one half, MARS retains an exact
symbolic principal square root. Other diagonalizable matrices apply the scalar
principal power to their eigenvalues. Defective inputs fall back to
`exp(s ln(A))` and therefore require a well-defined principal logarithm.

#### Symbolic power and constant-matrix calculus

```c
matrix_t *mat_pow_expr(const matrix_t *A, const expr_t *exponent);
matrix_t *mat_deriv_pow_expr(const matrix_t *A, const expr_t *exponent, expr_t *wrt);
matrix_t *mat_deriv_pow_expr_sequence(const matrix_t *A, const expr_t *exponent,
                                      size_t count, expr_t *const *wrts);
matrix_t *mat_integrate_pow_expr(const matrix_t *A, const expr_t *exponent, expr_t *wrt);
matrix_t *mat_integrate_pow_expr_sequence(const matrix_t *A, const expr_t *exponent,
                                          size_t count, expr_t *const *wrts);
```

For a constant square matrix `A`, these helpers transform each scalar spectral
power before reconstructing the matrix. In particular,

```text
d(A^x)/dx = A^x ln(A)
∫ A^x dx = A^x inverse(ln(A)) + C
```

The second compact form assumes that `ln(A)` is invertible. The spectral
implementation also handles an eigenvalue equal to one correctly by integrating
its projector as a linear term. Exact projectors are retained where available;
otherwise supported diagonalizable numeric square matrices use a numeric
eigendecomposition while retaining the symbolic exponent. The ordered sequence
forms support repeated and mixed calculus without restricting the matrix to
`2×2`.

The derivative shortcut is symbolic and independent of numeric AD mode. It
does not turn symbolic differentiation into forward mode, nor does it invoke
the scalar reverse-mode gradient evaluator.

### Symbolic Simplification and Beautification

```c
matrix_t *mat_simplify_symbolic(const matrix_t *A);
matrix_t *mat_beautify_symbolic(const matrix_t *A);
```

Simplification and presentation are deliberately staged. Scalar expression
simplification first reduces every entry and factors entry-local content.
Matrix simplification can then identify a factor common to every entry. Only
after those algebraic transformations does matrix beautification recognise
symmetry across entries, arrange surds and separate an antiderivative matrix
from its constant matrix.

Shared symbolic powers of positive constant bases are extracted even when they
occur inside fractional coefficients. Bindings that occur only in the common
factor remain in the matrix's binding footer; factoring does not change the
stored entries or their live bindings.

The resulting expression structure is shared by every output style. TeX does
not select a different simplified expression: its only style-specific change
is replacing implied-multiplication dots with narrow mathematical spacing.

### Debugging / I/O

- `void mat_print(const matrix_t *A)` — print the matrix to standard output.

For `MAT_TYPE_EXPR`, `mat_print` renders symbolic entries and prints one shared
binding footer for the whole matrix rather than repeating a binding block for
every cell.

### String Construction and Output

Authored binding values retain their exact symbolic form through matrix parsing
and result formatting. Function initialisers use canonical named-constant
aliases, fractions and surds, while a later numerical `expr_set_val` update
replaces the old symbolic value rather than leaving stale binding text.

```c
typedef struct _mat_bindings_t mat_bindings_t;

matrix_t *mat_from_string(const char *s);
matrix_t *mat_from_string_expr(const char *s, mat_bindings_t **bnd_out);
matrix_t *mat_from_function_body_with_symbols(const char *source, const char *const *names,
                                             expr_t *const *symbols, size_t nsymbols);
matrix_t *mat_expression_from_string(const char *text, mat_bindings_t **bnd_out, const char **operation_out);
expr_t *mat_bindings_get(mat_bindings_t *bnd, const char *name);
void mat_bindings_free(mat_bindings_t *bnd);
matrix_t *mat_deriv_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
matrix_t *mat_integrate_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
expr_t *mat_deriv_trace_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
expr_t *mat_deriv_det_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
matrix_t *mat_deriv_inverse_by_name(const matrix_t *A, mat_bindings_t *bindings, const char *name);
matrix_t *mat_deriv_block_inverse_by_name(const matrix_t *A, size_t split, mat_bindings_t *bindings, const char *name);
matrix_t *mat_deriv_solve_by_name(const matrix_t *A, const matrix_t *B, mat_bindings_t *bindings, const char *name);
matrix_t *mat_deriv_block_solve_by_name(const matrix_t *A, const matrix_t *B, size_t split, mat_bindings_t *bindings, const char *name);
matrix_t *mat_jacobian_by_names(const matrix_t *A, mat_bindings_t *bindings, const char *const *names, size_t nnames);
string_t *mat_to_text(const matrix_t *A, mat_string_style_t style);
char *mat_to_string(const matrix_t *A, mat_string_style_t style);
string_t *mat_vsprintf_text(const char *fmt, va_list ap);
string_t *mat_sprintf_text(const char *fmt, ...);
int mat_sprintf(char *out, size_t out_size, const char *fmt, ...);
int mat_printf(const char *fmt, ...);
```

`mat_from_function_body_with_symbols(...)` parses the return body emitted by
`MAT_STRING_FUNCTION` using supplied scalar expressions. It accepts matrix
literals, scalar prefactors, matrix sums, differences and compatible products.
Entries and factors use Function syntax, so multi-character identifiers and
generated temporaries are not split into products of letters. Scalar dependencies
and exact expressions remain in the returned symbolic matrix, even when their
bindings currently have numerical values. Supply unique canonical binding names
from `expr_bindings_name_at()`, including canonical subscripts, for every referenced
variable. The input arrays are borrowed;
release the returned matrix with `mat_free`. Invalid or unsupported bodies
return `NULL`. This is not a parser for complete programmes or matrix-valued
variable declarations; Ophelia handles the programme scope and scalar bindings.
See [Running Function cards](mars-lab.md#running-function-cards) for a tested
matrix programme and its output.

`mat_from_string(...)` and `mat_from_string_expr(...)` accept three main forms:

- purely numeric matrices such as `(1, 2; 3, 4)`
- wrapped symbolic matrices such as `{ (x, 1; 1, c1) | x = 2; c1 = 3 }`
- bare symbolic matrices such as `(c1, c2*y; x, y)`

Numeric input produces a `MAT_TYPE_NUMBER` matrix. Complex syntax such as
`1+i` or exact rational syntax such as `2/3` is preserved through the
underlying `number_t` values. Symbolic input produces a `MAT_TYPE_EXPR`
matrix.

`mat_from_string(...)` always returns a numeric matrix (`MAT_TYPE_NUMBER`) or
`NULL`:

- purely numeric input returns a numeric matrix
- symbolic input is accepted and evaluated to numeric only if every referenced
  symbol resolves to a concrete numeric value
- if any required symbol remains unbound (for example bare variables or
  partially bound wrapped input), it returns `NULL`

`mat_from_string_expr(...)` is the symbolic-capable entry point. It returns a
`MAT_TYPE_EXPR` matrix for symbolic input and optionally returns bindings
through `bnd_out`.

`mat_expression_from_string(...)` is the complete matrix-expression entry
point. It recognises matrix literals, grouped unary signs, matrix products,
`inverse(...)`, registered unary expression functions such as `exp(...)` and
`sin(...)`, and entrywise calculus forms such as `Dx(...)`, `@S(...)dx`, and
`@S^x(...)dx`.
This parsing and evaluation belongs to MARSlib; clients pass the input string
through unchanged. When requested, `operation_out` identifies the explicit
operation that was recognised.

Function names and aliases are resolved by the expression module's perfect
hash registry. Matrix parsing therefore has no separate linear name scan and
no duplicate list of accepted spellings: `ln(...)`, `log(...)`, `lg(...)`,
`log10(...)`, `gamma(...)`, `Γ(...)`, and every other registered spelling are
resolved consistently in expression and matrix input. `log(...)`, `log10(...)`,
and `lg(...)` select the common logarithm and report the canonical operation
name `lg`; `ln(...)` selects and reports the natural logarithm. Expression
constructs the scalar function on each
numeric or symbolic diagonal value and evaluates it when the value is numeric;
Matrix is responsible for the matrix decomposition and reconstruction. Symbolic diagonal values retain
the same variable and constant nodes as the original matrix, and
`mat_expression_from_string(...)` returns those live bindings to its caller.

Rows are separated by semicolons. Columns may be separated by commas or by
unambiguous top-level whitespace, so `(1 2; 4 5)` and `(1, 2; 4, 5)` both
produce `(1, 2; 4, 5)`. Whitespace around a scalar operator remains within the
entry. The outer `{ ... | ... }` wrapper, when present, still carries one
binding section for the entire matrix. Bindings are not attached per element.

For symbolic entries, the matrix parser delegates each cell expression to
`expr_from_expression_string(...)` after a small amount of matrix-specific
normalisation. In practice this means each entry accepts the same expression
operators as `expr`, including:

- implicit multiplication such as `xy` and explicit `*`
- Unicode or ASCII subscripts such as `x₀` and `x_0`
- powers such as `x²`, `x^2`, `x^1.5`, and `sin^2(x)`
- the usual unary and binary `expr` functions supported by `expr_from_string(...)`

For bare symbolic input, `mat_from_string_expr(...)` treats the whole matrix as
if it had an implicit
matrix-wide binding block with no assigned values yet. In other words, a bare
symbolic matrix behaves like the wrapped form with every discovered symbol
initialised to `NaN`, ready to be filled in later through the returned
bindings.

In that bare form, the unbound-symbol inference rule matches `expr` parsing:

- built-in valued constants: `e`, `pi`, `π`, `@pi`, `@phi`, and `@gamma`
- constant placeholders: `a`, `b`, `c`, `d`
- indexed constant placeholders such as `a1`, `b2`, `c_7`, and `d₃`
- variables: everything else, including `x`, `y`, `radius`, `Δ`, `Ω`, `τ`,
  `@tau`, and bracketed identifiers like `[radius]`

The built-in-value inference is exact-name only. For example, `@pi` becomes
the built-in constant `π`, but `@pi1`, `@pi2`, and `@pi_3` normalise to
`π₁`, `π₂`, and `π₃` and remain ordinary symbolic variables.

Repeated occurrences of the same normalised symbol name anywhere in one parsed
matrix resolve to the same underlying symbolic leaf. Reusing the same name as
both a variable and a constant in one parse is rejected.

Symbolic names may be written either directly, such as `Δ` and `Ω`, or through
the `@name` aliases already used by `expr`, such as `@DELTA`, `@OMEGA`, `@pi`,
and `@tau`.

Bracketed `expr` identifiers such as `[radius]` are available inside matrix
entries and in the matrix-wide binding section, for example
`{ ([radius], [scale]*x; y, [offset]) | x = 2; [radius] = 3, [scale] = 4, [offset] = 7 }`.
Returned binding names are normalised to the bracket contents, so
`mat_bindings_get(bindings, "[radius]")` and `mat_bindings_get(bindings, "radius")`
both resolve the same symbol.

For compatibility, the older bracket-row forms such as `[[1 2][3 4]]` are still
accepted on input, but the separator-based parenthesised form above is now the
canonical matrix syntax and the format emitted by `mat_to_text(...)`.

If `bnd_out` is non-NULL, `mat_from_string_expr(...)` returns an opaque bindings
object for the names actually referenced by the matrix entries. Use
`mat_bindings_get(...)` to retrieve the borrowed underlying `expr_t *` leaf,
and release the bindings object itself with `mat_bindings_free(...)` when it
is no longer needed. The borrowed `expr_t *` handles remain valid only while
the matrix returned by `mat_from_string_expr(...)` remains alive.

To assign a value, look up the binding and update the returned `expr_t *`
through the ordinary `expr` API:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    NUM_SCOPE(readme_numbers);

    mat_bindings_t *bindings = NULL;
    number_t x = num_create_from_double(2.0);
    matrix_t *A = mat_from_string_expr("(x, c1; x*y, [radius])", &bindings);

    expr_set_val(mat_bindings_get(bindings, "x"), x);

    fmt_print("bound x: {bound_x:.0f}\n", FMT(bound_x, num_to_double(expr_eval(mat_bindings_get(bindings, "x")))));
    num_destroy(&x);
    mat_bindings_free(bindings);
    mat_free(A);
    return 0;
}
```

Output:

```text
bound x: 2
```

If you want to stay at the matrix layer, `mat_deriv_by_name(...)`,
`mat_deriv_trace_by_name(...)`, `mat_deriv_det_by_name(...)`,
`mat_deriv_inverse_by_name(...)`, `mat_deriv_block_inverse_by_name(...)`,
`mat_deriv_solve_by_name(...)`, `mat_deriv_block_solve_by_name(...)`, and
`mat_jacobian_by_names(...)` let you differentiate directly against those
returned binding names without manually extracting the underlying `expr_t *`
symbol first.

`mat_to_text(...)` allocates a freshly formatted `string_t` which the caller
owns and must release with `string_free(...)`.

`mat_to_string(...)` is retained as a compatibility wrapper for C APIs that
still require an owned `char *`; callers must release that buffer with
`free(...)`.

For symbolic matrices, `mat_to_text(...)` omits the outer `{ ... | ... }`
wrapper when every discovered binding is still `NaN`. Once any binding has a
concrete value, the shared matrix-wide binding footer is printed again.

`mat_sprintf_text(...)`, `mat_sprintf(...)`, and `mat_printf(...)` understand
matrix-specific format specifiers:

- `%M`  — inline scientific matrix
- `%m`  — inline pretty matrix
- `%ML` — layout scientific matrix
- `%ml` — layout pretty matrix

Typed `fmt_print()` uses `{:scientific}`, `{:pretty}`, `{:scientific_layout}`
and `{:pretty_layout}` for these same four presentations. The README examples
use these typed fields with `FMT(matrix)`; the output layout is unchanged.

Numeric scientific styles use each entry's own precision, including complex values whose components have
exact storage. Exact real integers and fractions retain their integer or fraction notation.

`mat_printf()` is deprecated and emits a compiler migration warning where
supported. Use `fmt_print()` with `FMT(matrix)` for new output. The compatibility
function remains functional; `mat_print()` now forwards its pretty layout to
typed output, including its existing null fallback.

---

### `mat_adjugate()`

Returns the public result described by adjugate.

```c
matrix_t *mat_adjugate(const matrix_t *A);
```

### `mat_apply_poly()`

Returns the public result described by apply poly.

```c
matrix_t *mat_apply_poly(const matrix_t *A, const matrix_t *coeffs);
```

### `mat_bindings_count()`

Returns the public result described by bindings count.

```c
size_t mat_bindings_count(const mat_bindings_t *bnd);
```

### `mat_bindings_expr_at()`

Returns the public result described by bindings expr at.

```c
expr_t *mat_bindings_expr_at(mat_bindings_t *bnd, size_t index);
```

### `mat_bindings_from_matrix()`

Creates or reconstructs the public value described by bindings from matrix.

```c
mat_bindings_t *mat_bindings_from_matrix(const matrix_t *A);
```

### `mat_bindings_get_text()`

Returns the public result described by bindings get text.

```c
expr_t *mat_bindings_get_text(mat_bindings_t *bnd, const string_t *name);
```

### `mat_bindings_is_constant_at()`

Reports whether the condition described by bindings is constant at holds.

```c
bool mat_bindings_is_constant_at(const mat_bindings_t *bnd, size_t index);
```

### `mat_bindings_name_at()`

Returns the public result described by bindings name at.

```c
const char *mat_bindings_name_at(const mat_bindings_t *bnd, size_t index);
```

### `mat_bindings_name_text_at()`

Returns the public result described by bindings name text at.

```c
const string_t *mat_bindings_name_text_at(const mat_bindings_t *bnd, size_t index);
```

### `mat_body_to_string()`

Returns the public result described by body to string.

```c
char *mat_body_to_string(const matrix_t *A, mat_string_style_t style);
```

### `mat_body_to_text()`

Returns the public result described by body to text.

```c
string_t *mat_body_to_text(const matrix_t *A, mat_string_style_t style);
```

### `mat_deserialise()`

Creates or reconstructs the public value described by deserialise.

```c
matrix_t *mat_deserialise(const void *data, size_t len, const string_t *type, const string_t *encoding);
```

### `mat_det_expr()`

Returns the public result described by det expr.

```c
int mat_det_expr(const matrix_t *A, expr_t **determinant);
```

### `mat_eigendecompose_expr()`

Returns the public result described by eigendecompose expr.

```c
int mat_eigendecompose_expr(const matrix_t *A, expr_t **eigenvalues, matrix_t **eigenvectors);
```

### `mat_eigenspace()`

Returns the public result described by eigenspace.

```c
matrix_t *mat_eigenspace(const matrix_t *A, const number_t *eigenvalue);
```

### `mat_eigenspace_expr()`

Returns the public result described by eigenspace expr.

```c
matrix_t *mat_eigenspace_expr(const matrix_t *A, const expr_t *eigenvalue);
```

### `mat_eigenvalues_expr()`

Returns the public result described by eigenvalues expr.

```c
int mat_eigenvalues_expr(const matrix_t *A, expr_t **eigenvalues);
```

### `mat_expression_evaluate()`

Returns the public result described by expression evaluate.

```c
int mat_expression_evaluate(const char *text, mat_bindings_t **bnd_out, const char **operation_out, matrix_t **matrix_out, expr_t **scalar_out);
```

### `mat_from_text()`

Creates or reconstructs the public value described by from text.

```c
matrix_t *mat_from_text(const string_t *text);
```

### `mat_from_text_expr()`

Creates or reconstructs the public value described by from text expr.

```c
matrix_t *mat_from_text_expr(const string_t *text, mat_bindings_t **bnd_out);
```

### `mat_generalized_eigenspace()`

Returns the public result described by generalized eigenspace.

```c
matrix_t *mat_generalized_eigenspace(const matrix_t *A, const number_t *eigenvalue, size_t order);
```

### `mat_generalized_eigenspace_expr()`

Returns the public result described by generalized eigenspace expr.

```c
matrix_t *mat_generalized_eigenspace_expr(const matrix_t *A, const expr_t *eigenvalue, size_t order);
```

### `mat_jordan_chain()`

Returns the public result described by jordan chain.

```c
matrix_t *mat_jordan_chain(const matrix_t *A, const number_t *eigenvalue, size_t order);
```

### `mat_jordan_chain_expr()`

Returns the public result described by jordan chain expr.

```c
matrix_t *mat_jordan_chain_expr(const matrix_t *A, const expr_t *eigenvalue, size_t order);
```

### `mat_jordan_profile()`

Returns the public result described by jordan profile.

```c
matrix_t *mat_jordan_profile(const matrix_t *A, const number_t *eigenvalue);
```

### `mat_jordan_profile_expr()`

Returns the public result described by jordan profile expr.

```c
matrix_t *mat_jordan_profile_expr(const matrix_t *A, const expr_t *eigenvalue);
```

### `mat_minpoly()`

Returns the public result described by minpoly.

```c
matrix_t *mat_minpoly(const matrix_t *A);
```

### `mat_neg()`

Returns the public result described by neg.

```c
matrix_t *mat_neg(const matrix_t *A);
```

### `mat_serialize()`

Reports whether the condition described by serialize holds.

```c
bool mat_serialize(const matrix_t *A, string_t **out_type, string_t **out_encoding, void **out_data, size_t *out_len);
```

### `mat_trace_expr()`

Returns the public result described by trace expr.

```c
int mat_trace_expr(const matrix_t *A, expr_t **trace);
```

## Design Notes

### Symbolic Calculus Pipeline

Matrix symbolic calculus is split by responsibility:

- `src/matrix/matrix_deriv.c` owns entrywise derivatives, ordered derivative
  sequences, spectral power derivatives and the matrix-calculus derivative
  identities.
- `src/matrix/matrix_integrate.c` owns entrywise antiderivatives, ordered
  integration sequences, spectral power integration and independent constant
  matrices.
- `src/matrix/matrix_simplify.c` performs algebraic entry and matrix-wide
  reductions, including common-factor extraction.
- `src/matrix/matrix_beautify.c` runs after simplification and arranges the
  already simplified matrix for consistent human-readable output.

The parser selects these general operations; it does not contain a display-only
special case for the documented `(1 2; 3 4)^x` example.

### Vtable Dispatch

Every `matrix_t` carries two vtable pointers:

- **element vtable** — arithmetic (`add`, `sub`, `mul`, `div`, `conj`, …),
  conversion helpers, and formatting. One instance per internal element backend.
- **storage vtable** — `get`/`set` and any type-specific fast paths. One instance
  per storage kind.

This means all code paths (arithmetic, eigendecomposition, printing) are generic:
they call through function pointers and never inspect the element type or storage
kind directly.

### Precision of Linear Algebra

**Eigendecomposition, Hermitian path** — cyclic Jacobi sweep. Rotation parameters
(τ, t, c, s) are always real, eigenvalues are real, and eigenvectors are
orthonormal.

**Eigendecomposition, general path** — Hessenberg reduction (Householder
reflectors) followed by implicit single-shift QR (Francis/Wilkinson). The
algorithm works through the numeric `number_t` layer and handles all numeric
matrices uniformly. Hermitian detection compares `A[i,j]` against `conj(A[j,i])`
within a tolerance relative to the Frobenius norm; matrices that pass this test
take the faster Jacobi path automatically.

**Matrix functions** — all use the Schur + Parlett path regardless of whether
the matrix is Hermitian. Numeric results are returned through `MAT_TYPE_NUMBER`.

### Identity Storage

Identity matrices store no element data. Reading `(i, i)` returns one; reading
`(i, j)` for `i ≠ j` returns zero. The first write to any element transparently
materialises the matrix as dense.

### Sparse Storage

Sparse matrices use a hash-based storage scheme that stores only non-zero elements.
Reading a non-existent element returns zero; setting an element to zero removes it
from storage. The `mat_nonzero_count` function returns the number of stored non-zero elements.

Sparse matrices support efficient arithmetic operations:
- Addition and subtraction of two sparse matrices produce sparse results
- Multiplication of two sparse matrices uses the sparse-sparse algorithm
- Mixed operations (sparse × dense, dense × sparse) automatically convert as needed

Use `mat_to_sparse` to convert a dense matrix to sparse form, and `mat_to_dense`
to convert a sparse matrix to dense form. The `mat_is_sparse` function queries
whether a matrix uses sparse storage.


## Chebyshev and Hermite polynomials

| API | Family |
| :--- | :--- |
| `mat_chebyshev_Tn` | First-kind Chebyshev, $T_0=1$, $T_1=x$ |
| `mat_chebyshev_Un` | Second-kind Chebyshev, $U_0=1$, $U_1=2x$ |
| `mat_hermite_Hn` | Physicists' Hermite, $H_0=1$, $H_1=2x$ |

These APIs take a square matrix followed by an unsigned integral degree and
return a newly allocated matrix polynomial, not entrywise values. Non-square
matrices return NULL. Matrix multiplication makes the recurrence valid for
non-diagonalisable and symbolic matrices too.
The existing harmonic-polynomial API is unchanged. See the
[expression naming table](expression.md#chebyshev-and-hermite-polynomials)
for `Tn`, `Un` and the distinct script-H Hermite notation.

README example:

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void)
{
    number_t values[] = {NUM_ZERO, NUM_ONE, NUM_ZERO, NUM_ZERO};
    matrix_t *a = mat_create(2, 2, values);
    matrix_t *t = mat_chebyshev_Tn(a, 3);
    fmt_print("T3((0, 1; 0, 0)) = {t:pretty}\n", FMT(t));
    mat_free(t);
    mat_free(a);
    return 0;
}
```

Output:

```text
T3((0, 1; 0, 0)) = (0, -3; 0, 0)
```

## Optional computation control

Multiplication, linear solving, LU, QR, Cholesky, SVD, Schur and numerical
eigensystems inherit `computation_run`. Checkpoints cover rows, pivots,
columns and iterative refinement. Stopped operations return their failure
sentinel (NULL or a negative status); incomplete factors and eigenpairs are
not published. Initialise result structures to zero and use their normal
cleanup functions. Existing populated result structures must be released
before reuse, as for uncontrolled calls.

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
#include "matrix-t.h"

typedef struct {
    matrix_t *input;
    mat_qr_factor_t result;
} job_t;

static bool calculate(void *argument)
{
    job_t *job = argument;
    return mat_qr_factor(job->input, &job->result) == 0;
}

int main(void)
{
    job_t job = {.input = mat_new(3, 3)};
    if (!job.input)
        return 1;
    for (size_t i = 0; i < 3; ++i)
        mat_set(job.input, i, i, &NUM_ONE);
    computation_options_t options = {.work_limit = 1};
    computation_t *control = computation_new(&options);
    bool ok = control && computation_run(control, calculate, &job);
    bool stopped = !ok && computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED;
    fmt_print("Stopped: {stopped:d}\n", FMT(stopped));
    mat_qr_factor_free(&job.result);
    mat_free(job.input);
    computation_free(control);
    return stopped ? 0 : 1;
}
```

Output:

```text
Stopped: 1
```

### TeX notation ownership

All matrix TeX composition uses the reusable [TeX module](TeX.md): matrix delimiters,
real/imaginary alignment, scalar-factor spacing and binding envelopes. Matrix
supplies real and imaginary values through native numeric APIs. TeX
measures rendered entries and chooses whether to split a wide complex display;
it never recovers components by parsing rendered text. Symbolic entries and exact
binding values likewise arrive as semantic nodes, with no TeX syntax in matrix.
`MAT_STRING_LATEX` retains its existing output and ownership contract; matrix
semantics, bindings and common-factor selection remain in the matrix module.

The [matrix-literal TeX example](TeX.md#matrix-literals-and-symbolic-powers)
uses `TeX_from_expression` to display a literal with an optional scalar exponent.
It delegates literal parsing here and leaves the matrix power unevaluated.
Explicit scalar products on either side of a literal are also accepted by the
notation adapter. It displays the scalar alongside the matrix without distributing
it into the entries. Matrix sums and matrix–matrix products remain outside that
convenience input grammar.
Outer scalar bindings are accepted and shared with exponent parsing; the display
retains symbolic entries and exponents rather than substituting their values.
Use `mat_expression_from_string` when the matrix operation should actually be evaluated.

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


## Padé approximation with exact complex coefficients

A [Padé approximant](https://dlmf.nist.gov/3.11.iv) matches a Taylor series with a rational function.
Here $f(z)=\exp((1+i)z)$, $c_n=(1+i)^n/n!$, and the $[10/10]$ approximant is
$P(z)/Q(z)$ with $Q(0)=1$. Solve

$\quad\begin{array}{l}\displaystyle \sum_{j=1}^{10}q_jc_{k-j}=-c_k\quad(11\le k\le20),\qquad p_k=\sum_{j=0}^{k}q_jc_{k-j}\quad(0\le k\le10).\end{array}$

The programme constructs the Taylor coefficients with exact number operations, solves the complex
system once with `mat_solve()`, and checks that every Taylor-matching residual is exactly zero.
It also checks that every numerator and denominator component remains an exact rational.
Thus the printed fractions are calculated coefficients, rather than a table copied into the example.
`mat_create()` copies its entries; `mat_get_num()` returns an owned value that must be destroyed.

The coefficients are then converted once for double-double Horner evaluation. The programme checks
192 sampled points with $|z|\le1/2$ against the direct complex exponential and fails above $10^{-25}$.
The sampled error is not a rigorous bound over the whole disc. A rational approximation can have
poles: always check its denominator before using it outside its tested domain. In this programme
a non-finite sampled error also fails the check. Both local polynomial evaluators require at least
one coefficient.

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"
#include "number-t.h"
#include "qcomplex-t.h"

static bool capture(number_t value, qcomplex_t *out)
{
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool exact = num_is_exact(real) && num_is_exact(imaginary);
    *out = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
    num_destroy(&real);
    num_destroy(&imaginary);
    return exact;
}

static qcomplex_t polynomial(const qcomplex_t *c, size_t count, qcomplex_t z)
{
    qcomplex_t value = c[count - 1];
    for (size_t k = count - 1; k > 0; --k)
        value = qc_add(qc_mul(value, z), c[k - 1]);
    return value;
}

int main(void)
{
    enum { ORDER = 10 };
    number_t c[2 * ORDER + 1], p[ORDER + 1], q[ORDER + 1], rhs[ORDER];
    for (size_t k = 0; k <= 2 * ORDER; ++k)
        c[k] = NUM_ZERO;
    for (size_t k = 0; k <= ORDER; ++k)
        p[k] = q[k] = NUM_ZERO;
    for (size_t k = 0; k < ORDER; ++k)
        rhs[k] = NUM_ZERO;
    matrix_t *a = NULL, *b = NULL, *solution = NULL;
    qcomplex_t numerator[ORDER + 1], denominator[ORDER + 1];
    number_t direction = num_add(NUM_ONE, NUM_I);
    int status = 1;
    c[0] = q[0] = NUM_ONE;
    for (size_t k = 1; k <= 2 * ORDER; ++k) {
        number_t product = num_mul(c[k - 1], direction);
        number_t divisor = num_create_from_long((long)k);
        c[k] = num_div(product, divisor);
        num_destroy(&divisor);
        num_destroy(&product);
    }
    number_t entries[ORDER * ORDER];
    for (size_t row = 0; row < ORDER; ++row) {
        rhs[row] = num_neg(c[ORDER + 1 + row]);
        for (size_t col = 0; col < ORDER; ++col)
            entries[row * ORDER + col] = c[ORDER + row - col];
    }
    a = mat_create(ORDER, ORDER, entries);
    b = mat_create(ORDER, 1, rhs);
    solution = a && b ? mat_solve(a, b) : NULL;
    if (!solution)
        goto done;
    for (size_t k = 1; k <= ORDER; ++k)
        q[k] = mat_get_num(solution, k - 1, 0);
    for (size_t k = 0; k <= ORDER; ++k) {
        for (size_t j = 0; j <= k; ++j) {
            number_t term = num_mul(q[j], c[k - j]);
            number_t next = num_add(p[k], term);
            num_destroy(&term);
            num_destroy(&p[k]);
            p[k] = next;
        }
        if (!capture(p[k], &numerator[k]) || !capture(q[k], &denominator[k]))
            goto done;
    }
    for (size_t k = ORDER + 1; k <= 2 * ORDER; ++k) {
        number_t residual = num_clone(c[k]);
        for (size_t j = 1; j <= ORDER; ++j) {
            number_t term = num_mul(q[j], c[k - j]);
            number_t next = num_add(residual, term);
            num_destroy(&term);
            num_destroy(&residual);
            residual = next;
        }
        bool zero = num_is_zero(residual);
        num_destroy(&residual);
        if (!zero)
            goto done;
    }
    if (fmt_print("Exact Pade [10/10] coefficients for exp((1+i)z)\n") < 0)
        goto done;
    for (size_t k = 0; k <= ORDER; ++k) {
        if (fmt_print("p[{k}]={p}; q[{k}]={q}\n", FMT(k), FMT(p, p[k]), FMT(q, q[k])) < 0)
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t radius = 0; radius <= 2; ++radius) {
        for (size_t j = 0; j < 64; ++j) {
            qfloat_t angle = qf_mul_double(QF_2PI, (double)j / 64.0);
            qcomplex_t z = qc_from_polar(qf_from_double((double)radius / 4.0), angle);
            qcomplex_t value = qc_div(polynomial(numerator, ORDER + 1, z), polynomial(denominator, ORDER + 1, z));
            qcomplex_t actual = qc_exp(qc_mul(qc_make(QF_ONE, QF_ONE), z));
            qfloat_t error = qc_abs(qc_sub(value, actual));
            if (qf_isnan(error) || qf_isinf(error))
                goto done;
            if (qf_gt(error, maximum_error))
                maximum_error = error;
        }
    }
    qcomplex_t z = qc_make(QF_QUARTER, QF_QUARTER);
    qcomplex_t value = qc_div(polynomial(numerator, ORDER + 1, z), polynomial(denominator, ORDER + 1, z));
    status = qf_gt(maximum_error, qf_from_double(1e-25)) ||
             fmt_print("p(z)/q(z) at (1+i)/4: {value:.20f}\n"
                       "Largest error on 192 points, |z|<=1/2: {maximum_error:.3e}\n"
                       "Accuracy target: 1e-25\n", FMT(value), FMT(maximum_error)) < 0;
done:
    mat_free(solution);
    mat_free(b);
    mat_free(a);
    num_destroy(&direction);
    for (size_t k = 0; k <= 2 * ORDER; ++k)
        num_destroy(&c[k]);
    for (size_t k = 0; k <= ORDER; ++k) {
        num_destroy(&p[k]);
        num_destroy(&q[k]);
    }
    for (size_t k = 0; k < ORDER; ++k)
        num_destroy(&rhs[k]);
    return status;
}
```

Output:

```text
Exact Pade [10/10] coefficients for exp((1+i)z)
p[0]=1; q[0]=1
p[1]=½ + ½i; q[1]=-½ - ½i
p[2]=⁹⁄₃₈i; q[2]=⁹⁄₃₈i
p[3]=-²⁄₅₇ + ²⁄₅₇i; q[3]=²⁄₅₇ - ²⁄₅₇i
p[4]=-⁷⁄₉₆₉; q[4]=-⁷⁄₉₆₉
p[5]=-⁷⁄₁₂₉₂₀ - ⁷⁄₁₂₉₂₀i; q[5]=⁷⁄₁₂₉₂₀ + ⁷⁄₁₂₉₂₀i
p[6]=-⁷⁄₁₁₆₂₈₀i; q[6]=-⁷⁄₁₁₆₂₈₀i
p[7]=¹⁄₄₀₆₉₈₀ - ¹⁄₄₀₆₉₈₀i; q[7]=-¹⁄₄₀₆₉₈₀ + ¹⁄₄₀₆₉₈₀i
p[8]=¹⁄₇₀₅₄₃₂₀; q[8]=¹⁄₇₀₅₄₃₂₀
p[9]=¹⁄₃₈₀₉₃₃₂₈₀ + ¹⁄₃₈₀₉₃₃₂₈₀i; q[9]=-¹⁄₃₈₀₉₃₃₂₈₀ - ¹⁄₃₈₀₉₃₃₂₈₀i
p[10]=¹⁄₂₀₉₅₁₃₃₀₄₀₀i; q[10]=¹⁄₂₀₉₅₁₃₃₀₄₀₀i
p(z)/q(z) at (1+i)/4: 0.87758256189037271612 + 0.47942553860420300027i
Largest error on 192 points, |z|<=1/2: 1.493e-28
Accuracy target: 1e-25
```

## Minimax polynomial approximation with Remez iteration

This programme computes a degree-16 polynomial approximating $e^x$ on $[-1,1]$ with
[Remez iteration](https://dlmf.nist.gov/3.11.i). A minimax polynomial has alternating extrema of equal
absolute error at 18 points. Each iteration solves the 18-by-18 system

$\quad\begin{array}{l}\displaystyle \sum_{k=0}^{16}c_kT_k(x_j)+(-1)^j E=e^{x_j}\quad(0\le j\le17),\end{array}$

then updates the interior points using zeros of the error derivative. The first nodes are Chebyshev
extrema. The basis is $T_k$, with **no factor of one half on $c_0$** in this example.
A Chebyshev basis keeps the linear solve better conditioned than raw monomials. For evaluation,
Clenshaw's recurrence takes $O(N)$ work and constant extra storage; its derivative uses
$T_k'=kU_{k-1}$ and a single forward recurrence.

The root search brackets derivative sign changes on 512 subintervals and bisects each bracket
40 times. This bounded scan is specific to this smooth function and low degree: it must find exactly
16 interior extrema, otherwise it fails. Eight Remez iterations are followed by independent checks
that all 18 errors alternate and their relative amplitude spread is below $10^{-6}$.
The programme also checks 4097 points against a maximum absolute error of $10^{-18}$.
All coefficient generation and validation use native number, matrix and double-double operations.

These checks support a numerical minimax approximation; they are not an interval-arithmetic proof
of the global optimum or a generic root finder for arbitrary functions. The finite grid maximum
is an observed error. Retain the full calculated coefficients for evaluation: the displayed
12-decimal scientific coefficients alone are insufficient to reproduce the checked error.
The local helpers are specialised to the fixed degree below and require at least two coefficients.

```c
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"
#include "number-t.h"
#include "qfloat-t.h"

static qfloat_t minimax_value(const qfloat_t *c, size_t count, qfloat_t x)
{
    qfloat_t next = QF_ZERO, after = QF_ZERO;
    for (size_t k = count; k-- > 1;) {
        qfloat_t current = qf_add(c[k], qf_sub(qf_mul_double(qf_mul(x, next), 2.0), after));
        after = next;
        next = current;
    }
    return qf_add(c[0], qf_sub(qf_mul(x, next), after));
}

static qfloat_t error_derivative(const qfloat_t *c, size_t count, qfloat_t x)
{
    qfloat_t previous = QF_ONE, current = qf_mul_double(x, 2.0);
    qfloat_t derivative = c[1];
    for (size_t k = 2; k < count; ++k) {
        derivative = qf_add(derivative, qf_mul_double(qf_mul(c[k], current), (double)k));
        qfloat_t next = qf_sub(qf_mul_double(qf_mul(x, current), 2.0), previous);
        previous = current;
        current = next;
    }
    return qf_sub(qf_exp(x), derivative);
}

static bool remez_solve(qfloat_t *c, size_t count, const qfloat_t *nodes)
{
    enum { CAPACITY = 18 };
    size_t rows = count + 1;
    if (rows > CAPACITY)
        return false;
    number_t entries[CAPACITY * CAPACITY], rhs[CAPACITY];
    for (size_t row = 0; row < rows; ++row) {
        qfloat_t x = nodes[row], previous = QF_ONE, current = x;
        entries[row * rows] = NUM_ONE;
        entries[row * rows + 1] = num_create_from_qfloat(x);
        for (size_t k = 2; k < count; ++k) {
            qfloat_t next = qf_sub(qf_mul_double(qf_mul(x, current), 2.0), previous);
            entries[row * rows + k] = num_create_from_qfloat(next);
            previous = current;
            current = next;
        }
        entries[row * rows + count] = row % 2 ? NUM_NEG_ONE : NUM_ONE;
        rhs[row] = num_create_from_qfloat(qf_exp(x));
    }
    matrix_t *a = mat_create(rows, rows, entries), *b = mat_create(rows, 1, rhs);
    matrix_t *solution = a && b ? mat_solve(a, b) : NULL;
    bool ok = solution != NULL;
    if (solution) {
        for (size_t k = 0; k < count; ++k) {
            number_t value = mat_get_num(solution, k, 0);
            c[k] = num_to_qfloat(value);
            ok = ok && num_is_finite(value);
            num_destroy(&value);
        }
    }
    mat_free(solution);
    mat_free(b);
    mat_free(a);
    for (size_t k = 0; k < rows * rows; ++k)
        num_destroy(&entries[k]);
    for (size_t k = 0; k < rows; ++k)
        num_destroy(&rhs[k]);
    return ok;
}

static bool remez_extrema(const qfloat_t *c, size_t count, qfloat_t *nodes)
{
    size_t found = 1;
    nodes[0] = QF_NEG_ONE;
    qfloat_t left = QF_NEG_ONE, left_value = error_derivative(c, count, left);
    for (size_t j = 1; j <= 512; ++j) {
        qfloat_t right = qf_from_double(-1.0 + (double)j / 256.0);
        qfloat_t right_value = error_derivative(c, count, right);
        if (qf_isnan(right_value) || qf_isinf(right_value))
            return false;
        if (qf_lt(left_value, QF_ZERO) != qf_lt(right_value, QF_ZERO)) {
            if (found >= count)
                return false;
            qfloat_t lo = left, hi = right, low_value = left_value;
            for (size_t step = 0; step < 40; ++step) {
                qfloat_t middle = qf_mul_double(qf_add(lo, hi), 0.5);
                qfloat_t value = error_derivative(c, count, middle);
                if (qf_lt(value, QF_ZERO) == qf_lt(low_value, QF_ZERO)) {
                    lo = middle;
                    low_value = value;
                } else {
                    hi = middle;
                }
            }
            nodes[found++] = qf_mul_double(qf_add(lo, hi), 0.5);
        }
        left = right;
        left_value = right_value;
    }
    nodes[found] = QF_ONE;
    return found == count;
}

int main(void)
{
    enum { COUNT = 17, ITERATIONS = 8 };
    qfloat_t coefficients[COUNT], nodes[COUNT + 1];
    for (size_t j = 0; j <= COUNT; ++j)
        nodes[j] = qf_neg(qf_cos(qf_mul_double(QF_PI, (double)j / COUNT)));
    for (size_t iteration = 0; iteration < ITERATIONS; ++iteration) {
        if (!remez_solve(coefficients, COUNT, nodes) || !remez_extrema(coefficients, COUNT, nodes))
            return 1;
    }
    qfloat_t smallest = QF_ONE, largest = QF_ZERO, previous = QF_ZERO;
    if (fmt_print("Degree-16 Remez approximation of exp(x) on [-1, 1]\n") < 0)
        return 1;
    for (size_t j = 0; j <= COUNT; ++j) {
        qfloat_t error = qf_sub(qf_exp(nodes[j]), minimax_value(coefficients, COUNT, nodes[j]));
        qfloat_t magnitude = qf_abs(error);
        if (qf_isnan(error) || qf_isinf(error) || (j && qf_lt(error, QF_ZERO) == qf_lt(previous, QF_ZERO)))
            return 1;
        if (qf_lt(magnitude, smallest))
            smallest = magnitude;
        if (qf_gt(magnitude, largest))
            largest = magnitude;
        previous = error;
    }
    qfloat_t spread = qf_div(qf_sub(largest, smallest), largest);
    if (qf_isnan(spread) || qf_isinf(spread) || qf_gt(spread, qf_from_double(1e-6)))
        return 1;
    for (size_t k = 0; k < COUNT; ++k) {
        if (fmt_print("c[{k:02}] = {coefficient:.12e}\n", FMT(k), FMT(coefficient, coefficients[k])) < 0)
            return 1;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 4096; ++j) {
        qfloat_t x = qf_from_double(-1.0 + (double)j / 2048.0);
        qfloat_t value = minimax_value(coefficients, COUNT, x);
        qfloat_t error = qf_abs(qf_sub(qf_exp(x), value));
        if (qf_isnan(error) || qf_isinf(error))
            return 1;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
        if (j % 1024 == 0 && fmt_print("x={x:+.1f}: {value:.16f}\n", FMT(x), FMT(value)) < 0)
            return 1;
    }
    return qf_gt(maximum_error, qf_from_double(1e-18)) ||
           fmt_print("Alternating extrema: 18; relative ripple spread below 1e-6\n"
                     "Largest error on 4097 points: {maximum_error:.3e}\nAccuracy target: 1e-18\n",
                     FMT(maximum_error)) < 0;
}
```

Output:

```text
Degree-16 Remez approximation of exp(x) on [-1, 1]
c[00] = 1.266065877752e+00
c[01] = 1.130318207985e+00
c[02] = 2.714953395341e-01
c[03] = 4.433684984866e-02
c[04] = 5.474240442094e-03
c[05] = 5.429263119139e-04
c[06] = 4.497732295430e-05
c[07] = 3.198436462402e-06
c[08] = 1.992124806673e-07
c[09] = 1.103677172552e-08
c[10] = 5.505896079674e-10
c[11] = 2.497956616985e-11
c[12] = 1.039152230679e-12
c[13] = 3.991263356414e-14
c[14] = 1.423758010786e-15
c[15] = 4.740925926180e-17
c[16] = 1.481388319123e-18
x=-1.0: 0.3678794411714423
x=-0.5: 0.6065306597126334
x=+0.0: 1.0000000000000000
x=+0.5: 1.6487212707001281
x=+1.0: 2.7182818284590452
Alternating extrema: 18; relative ripple spread below 1e-6
Largest error on 4097 points: 4.353e-20
Accuracy target: 1e-18
```
