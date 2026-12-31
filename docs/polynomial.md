# `polynomial_t`

Include `polynomial-t.h` for univariate polynomials with `number_t`
coefficients. Integers and rational numbers retain exact arithmetic;
finite real and complex coefficients are also accepted. Numerical root
finding is provided by the [equation module](equation.md).

## Ownership and coefficients

`poly_new(coefficients, count)` copies the input handles in ascending power
order: constant, linear, quadratic and so on. Release the input numbers
independently with `num_destroy()`. Release the polynomial with `poly_free()`.
`poly_clone()` creates an independent owning copy.

Leading zero coefficients are discarded without a tolerance. The zero
polynomial is a valid object with `poly_size() == 0` and `poly_degree() == -1`.
`poly_new(NULL, 0)` constructs zero; NULL itself is invalid.
`poly_is_zero()` and `poly_is_exact()` inspect these properties.

`poly_coefficient(polynomial, power)` returns an owned number, including zero
for a power beyond the degree. Destroy that number with `num_destroy()`.
`poly_coefficients(polynomial, &count)` instead borrows a read-only span that
expires when the polynomial is freed. Never destroy or modify its handles.
An empty span is NULL with count zero.

## Arithmetic and calculus

`poly_add()`, `poly_sub()`, `poly_mul()` and `poly_scale()` return new
polynomials and leave their inputs unchanged. `poly_pow()` accepts a
non-negative integer exponent; exponent zero returns one, including for a
zero base.

`poly_divmod(dividend, divisor, &quotient, &remainder)` returns two owned
objects. The remainder degree is below the divisor degree. Division by zero
fails with `EDOM`. Both output slots remain unchanged on failure; on success,
the function replaces the slots without freeing any objects previously
pointed to by them. Use distinct slots and release both results with
`poly_free()`.

`poly_derivative()` differentiates once. `poly_integral(polynomial, constant)`
integrates once using the supplied numerical integration constant. Integer
coefficients can become exact rational coefficients. With inexact
coefficients, arithmetic follows the rounding and precision rules of
[`number_t`](number.md); operations do not change the default precision.
Inexact division eliminates each leading term once, so its reconstruction
identity is subject to rounding.

## Evaluation

`poly_eval()` returns an owned number. `poly_eval_derivative()` evaluates
the value and first derivative together, replacing two distinct initialised
number handles only on success. Arguments may be finite real or complex
numbers. All coefficients and arguments are borrowed.

```c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "polynomial-t.h"

int main(void)
{
    number_t coefficients[] = {num_create_from_long(1), num_create_from_long(2), num_create_from_long(3)};
    polynomial_t *polynomial = poly_new(coefficients, 3);
    for (size_t i = 0; i < 3; ++i)
        num_destroy(&coefficients[i]);
    number_t argument = num_create_from_long(2), value = num_new(), derivative = num_new();
    bool ok = polynomial && poly_eval_derivative(polynomial, argument, &value, &derivative);
    char *v = ok ? num_to_c_string(value) : NULL, *d = ok ? num_to_c_string(derivative) : NULL;
    if (v && d)
        printf("p(2) = %s\np'(2) = %s\n", v, d);
    ok = v && d;
    free(v); free(d);
    num_destroy(&argument); num_destroy(&value); num_destroy(&derivative);
    poly_free(polynomial);
    return ok ? 0 : 1;
}
```

Output:

```text
p(2) = 17
p'(2) = 14
```

## Interpolation and expressions

`poly_interpolate(arguments, values, count)` returns the polynomial of degree
below count through the supplied pairs. Exact inputs use exact arithmetic.
Abscissae must be finite and distinct; duplicates fail with `EDOM`. Empty
input returns zero. Closely spaced inexact samples can amplify numerical
error; interpolation makes no conditioning guarantee.

`poly_from_expression(expression, variable, maximum_degree)` recognises
constants, sums, products and non-negative integral powers. The variable is
an `expr_t` variable node matched by identity, even when it currently has a
numerical value. Other finite numerical bindings are captured at the time
of conversion. Unresolved parameters, variable denominators and
non-polynomial functions fail with `ENOTSUP`. A degree exceeding the bound
fails with `EOVERFLOW`; `SIZE_MAX`, declared in `<stdint.h>`, permits any
representable polynomial size.

`poly_to_expression(polynomial, argument)` returns an owned expression
representing the polynomial at the supplied expression argument. Release it
with `expr_free()`. Inputs need not outlive the returned expression.

## Failure, threading and cancellation

Polynomial objects are immutable; operations return new objects, making
read-only sharing possible while their lifetimes are protected. Do not
mutate borrowed expression graphs concurrently with conversion. Conversion
can update expression evaluation caches.

Constructors and arithmetic return NULL on failure; `poly_eval()` returns
NaN; Boolean operations return false. Invalid arguments set `EINVAL`,
non-finite coefficients or arithmetic set `EDOM`, excessive sizes set
`EOVERFLOW`, and allocation failure sets `ENOMEM`. Partial results are
released. Long operations honour an active
[`computation_run()`](computation.md) scope and propagate its stopping error.

The module is univariate and numerical: it does not supply symbolic
coefficient rings, multivariate polynomials or a separate root solver.
