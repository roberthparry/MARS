# Typed formatting

The `format` module provides typed brace formatting and named interpolation.
It creates strings, appends to strings or builders, and writes to `FILE` streams.

`fmt_print()` and `fmt_fprint()` reuse up to eight small compiled templates per
thread. Cache entries contain owned template text and binding layouts, never
bound values. Templates and names are compared by content, so changing a buffer
or reusing its address remains safe. Only templates of at most 512 bytes, with
at most 16 arguments and 512 binding-name bytes, enter this bounded cache;
larger calls use a temporary plan. Worker-thread exit releases its entries.
Common scalar fields and up to 1024 output bytes use stack storage. Larger
results grow temporary storage, and Unicode precision, calendar masks and
module-owned renderers retain their normal formatting rules. Every call stages
its complete result before writing, including calls that reuse a template.

Use `FMT(value)` to bind a variable by its own name, or `FMT(name, expression)`
to give a computed value an explicit label. Named fields make argument order
irrelevant. Each value is evaluated once; labels are captured at compilation
without runtime string parsing. Use `fmt_named()` when the name itself comes
from a runtime C string.

Include `format-t.h` explicitly for formatting, together with the owning header
of each native type being formatted. No additional integration header is required.
`datetime-t.h` registers its adapter without importing the formatting API;
including `format-t.h` enables it in either header order.

## Scanning structured text

`fmt_scan()` reads complete structured text using the same named, indexed or
automatic brace fields. `SCAN(value)` captures a writable destination's type,
name and array capacity; `SCAN(name, value)` gives a destination an explicit
field name. Named destinations may be supplied in any order.
The input may be a `string_t *` directly or a C string literal. Native strings
use their stored length, so callers do not need `string_c_str()`.

```c
#include "format-t.h"

int main(void)
{
    char unit[16] = "unchanged";
    unsigned places = 0;
    string_t *input = string_new_with("degrees:6");
    bool ok = input && fmt_scan(input, "{unit}:{places}", SCAN(unit), SCAN(places));
    string_free(input);
    if (!ok)
        return 1;
    fmt_print("Unit: {unit}; places: {places}\n", FMT(unit), FMT(places));
    if (fmt_scan("radians:-1", "{unit}:{places}", SCAN(unit), SCAN(places)))
        return 1;
    fmt_print("After rejected input: {unit}; places: {places}\n", FMT(unit), FMT(places));
    return 0;
}
```

Output:

```text
Unit: degrees; places: 6
After rejected input: degrees; places: 6
```

Scanning checks the complete input, native integer bounds and text capacity
before changing any destination. A failure preserves all preceding values and
their ownership. Full-input matching makes a separate consumed-character check
unnecessary. Literal separators, including spaces, match exactly; no whitespace
is skipped and matching does not backtrack. Text uses the first complete following
literal as its delimiter, or the remaining input for a final field. Empty text
is accepted. Variable-length fields need literal separators.

Input types include native signed and unsigned integers, booleans, one
ASCII `char`, bounded character arrays, owned `string_t *` destinations and
module-registered numerical objects.
Integer fields default to decimal; `:d`, `:b`, `:o`, `:x` and `:X` select their
base. Explicit `0b`, `0o` and `0x` prefixes are accepted with the corresponding
base. Negative unsigned values and overflows fail. Booleans accept `true`,
`false`, `0` and `1`. Text fields preserve exact valid UTF-8 bytes.

`SCAN(buffer)` requires an actual character array so its full capacity,
including the terminating NUL, is known. A dynamic buffer uses
`fmt_scan_target(name, buffer, FMT_SCAN_TEXT, capacity)` with its actual capacity.
An owned string destination must initially be NULL or uniquely owned; success
frees its previous value and installs the newly allocated string, which the
caller subsequently releases with `string_free()`. Inputs may alias output
storage because commits are staged. Output destinations themselves must not
overlap; overlaps are rejected.

`fmt_scan_arg_t` descriptors are opaque by-value objects that borrow names and
destinations for the call. `fmt_scan_target()` constructs an explicit descriptor;
`fmt_scan_args(input, pattern, arguments, count, error)` accepts a descriptor
array and optional `fmt_error_t`. `fmt_last_error()` also reports scanning
failures, using a template byte offset and argument index. Every destination
must be referenced exactly once.
`fmt_scan_args()` accepts a native string; `fmt_scan_cstr_args()` provides the
same explicit-array interface for C strings. Embedded NUL bytes in native input
are rejected, preserving complete-input matching.

Including `number-t.h` enables `SCAN()` for finite `number_t` values. Fractions
can be entered as `2/3`, a single glyph such as `⅔`, or superscript numerator
and subscript denominator, such as `¹⁷/₆` or `¹⁷⁄₆`. Numerical fields use their native
literal syntax with the default presentation or `:n`/`:N`; exact fractions stay
exact. Numerical destinations must initially be zero-initialised or uniquely
owned live values. A successful scan releases each preceding value; a failed
scan preserves all numerical values, strings and ordinary scalars together.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    number_t first = {0}, second = {0};
    bool ok = fmt_scan("⅔ + ¹⁷⁄₆", "{first} + {second}", SCAN(first), SCAN(second));
    number_t sum = ok ? num_add(first, second) : NUM_NAN;
    int bytes = ok ? fmt_print("{first} + {second} = {sum}\n", FMT(first), FMT(second), FMT(sum)) : -1;
    num_destroy(&first);
    num_destroy(&second);
    num_destroy(&sum);
    return bytes < 0;
}
```

Output:

```text
⅔ + ¹⁷⁄₆ = ⁷⁄₂
```

Other modules can register immutable `fmt_scan_adapter_t` callbacks and use
`fmt_scan_adapted_target()` for explicit capture. The scanner owns each adapter's
prepared state until the entire input matches; commit callbacks cannot allocate
or fail, and release callbacks clean up both failed and successful stages.
This keeps the format engine independent of the objects it reads. Output
padding, colours, masks and scanf percent conversions are not input
presentations; unregistered C floating-point destinations are rejected.

## Migrating stdout formatting

The module-specific stdout functions `qf_printf()`, `qc_printf()`, `num_printf()`,
`mat_printf()`, `expr_printf()`, `equ_printf()`, `ts_printf()` and `string_printf()`
are deprecated. They remain functional for compatibility, and supported compilers
warn at call sites with a recommendation to use `fmt_print()` and `FMT()`.
Ordinary library, application and example output uses the typed route; dedicated
compatibility tests still exercise the retained functions. The `*_sprintf*()`
and `*_vsprintf*()` interfaces remain available, including for legacy runtime
precision controls. Include `format-t.h` explicitly when migrating stdout calls.
`attributes-t.h` supplies the shared `MARS_DEPRECATED(message)` annotation;
compilers without deprecation attributes retain the documented interfaces.

## Named bindings

```c
#include "format-t.h"
#include "qfloat-t.h"

int main(void)
{
    const char *name = "Ada";
    qfloat_t x = qf_from_double(1.25);
    int bytes = fmt_print("{name}: x={x:.3f}\n", FMT(name), FMT(x));
    return bytes < 0;
}
```

Output:

```text
Ada: x=1.250
```

`FMT(x)` captures the spelling `x`, selects a typed constructor with C17
`_Generic`, and evaluates the value once. Use `FMT(result, a + b)`
to give an expression an explicit name. Arguments are stored in a typed array,
including calls with no bindings. C variables must be supplied explicitly:
names inside a template do not access C scope or evaluate C expressions.
Inserted text is data, never another template. Percent signs need no escaping.

`fmt_arg_t` is an opaque value with fixed-size storage. Copy it, return it or
keep it in an argument array; create bindings with `FMT()` or `fmt_arg_*()` and
rename them with `fmt_named()`. Its tag, name and payload are private. Capturing
or copying a binding allocates no memory and requires no release. A
zero-initialised binding is invalid and is rejected when compiling a template.

## Fields and options

| Syntax | Meaning |
|---|---|
| `{}` | Next automatic positional argument |
| `{2}` | Argument at zero-based index two |
| `{name}` | Binding with that exact UTF-8 name |
| `{{` and `}}` | Literal opening and closing braces |
| `{name:>12}` | Right-aligned field of at least 12 visible characters |
| `{name:*^12}` | Centred field padded with ASCII `*` |
| `{value:+08d}` | Signed decimal integer with sign-aware zero padding |
| `{value:#x}` | Hexadecimal integer with a base prefix |
| `{value:.3f}` | Three digits after the decimal point |
| `{text:.4s}` | At most four user-visible text characters |

Options follow `[fill][alignment][sign][#][0][width][.precision][presentation]`.
Alignment is `<`, `>`, `^`, or `=` for padding after a numeric sign/base prefix.
Default alignment is right for numerical values and left for text and objects.
Fill is one printable ASCII character other than a brace. Text width and text
precision count the string module's user-visible characters, including combined
accents and emoji sequences. Returned output counts measure encoded bytes.

Automatic fields and explicit numeric indices cannot mix. Named fields may
accompany either positional mode. Duplicate names are allowed positionally, but
referencing a duplicate name is an ambiguity error. Names match exact UTF-8
spelling without Unicode normalisation. A binding can be referenced repeatedly.

Width is a literal integer up to `INT_MAX`. Precision is a literal integer from
zero through 10000. Nested replacement fields and dynamic width/precision fields
are not supported. Incompatible presentations and unsupported options produce
checked errors rather than guessing a conversion.
Standard presentation names contain ASCII letters and underscores. Module-owned
syntax may also accept UTF-8 unit spellings and complete numeric masks with unit suffixes.

## Supported values

| C or MARS value | Default and presentations |
|---|---|
| Signed/unsigned integers, including `size_t` | Decimal; `d`, `b`, `o`, `x`, `X`; `c` for a Unicode scalar |
| `bool` | `true`/`false`; `s`, or integer `d`, `b`, `o`, `x`, `X` |
| `float`, `double`, `long double` | General notation retaining source precision; `f`, `F`, `e`, `E`, `g`, `G` |
| C text, `string_t *`, `string_view_t`, `rune_t` | UTF-8; optional `s`; precision truncates by visible characters |
| Ordinary object pointers | Hexadecimal address; optional `p`; never dereferenced |
| `qfloat_t` | Native `q`; `q`, `Q`, `f`, `F`, `e`, `E`, `g`, `G` |
| `qcomplex_t` | Native complex notation; component-wise `q`, `Q`, `f`, `F`, `e`, `E`, `g`, `G` |
| `number_t` | Native `n`; `n`, `N`, and `dms` for radian angles |
| `quantity_t *` | Scalar with attached unit; numeric masks followed by target units, `dms`, `si`, `function`, `expression`, `TeX` |
| `matrix_t *` | Native `expression`; `expression`, `function`, `latex`, `pretty`, `scientific`, `layout`, `pretty_layout`, `scientific_layout` |
| `expr_t *` | Native `expression`; `expression`, `function`, `latex`, `unbound` |
| `equation_t *` | Native `expression`; `expression`, `function`, `latex`, `unbound` |
| `datetime_t *` | Configured Lingua date; locale codes, `iso`, `date`, `time`, native calendar names, or custom date/time codes |
| `TeX_t *` | Native TeX source; optional `latex` |
| `timeseries_t *` | Native `inline`; `inline`, `pretty`, `csv` |

Ordinary floats use their respective decimal precision by default. An explicit
floating presentation defaults to six digits; general precision zero means one
significant digit. Alternate integer forms use `0b`, `0o`, `0x` or `0X`. Decimal
integers do not accept alternate form or floating-style precision.

Mathematical types enable their own `FMT()` selection when their public header
is included, in either order relative to `format-t.h`. Each module owns its
adapter, supported presentations and validation; the core has no mathematical
type list or dependency on those modules. No runtime registration is required.

Explicit qfloat/qcomplex `f`/`e`/`g` modes round the **exact sum of the stored
binary components**, to nearest with ties to even. Native bounded integer
conversion performs this without narrowing to `double` or invoking a configurable
numerical backend. Extra decimal places expose the stored approximation rather
than increasing mathematical accuracy. Established `q`/`Q`, zero and compact
complex unit conventions remain available.

Generic `number_t` values use their existing `n`/`N` presentations. Precision
applies to inexact backends; exact values retain their native form, including
Unicode fractions. Matrix and expression fields delegate to native rendering
without evaluating, substituting or rewriting mathematics. See the
[number](number.md), [qfloat](qfloat.md), [qcomplex](qcomplex.md),
[matrix](matrix.md) and [expression](expression.md) guides.

Named multiprecision mathematical constants retain their identities during
`n` / `N` and numeric-mask rendering. The number module uses outward-rounded
bounds to certify the final decimal result, avoiding an extra rounding error
from its binary snapshot. Native named constants and derived constants share
this path. Ordinary computed values continue to display their stored
approximations. Explicit field precisions and masks retain their existing
10,000-place limits; default native number output uses the number's digit budget.

For angles, `number_t` supports `{angle:dms}` and `{angle:.3dms}`. Bare numeric
angles are radians; output uses degrees, minutes and seconds. A `quantity_t`
uses its attached angular unit automatically. Quantity fields accept a numeric
mask immediately followed by a target unit, such as `{speed:#,##0.00km/h}` or
`{temperature:0.0°F}`. They retain dimensional and temperature-point checks.
See [number angle presentation](number.md#angle-presentation) and
[quantity formatting](quantity.md#formatting) for runnable examples and output.
Currency formatting continues to apply to dimensionless numerical amounts;
currency identifiers and exchange rates are not quantity units.

## Compiled templates

```c
#include "format-t.h"

int main(void)
{
    int count = 7;
    fmt_arg_t arguments[] = {FMT(count)};
    fmt_t *format = fmt_compile("count={count:04d}", arguments, 1u, NULL);
    count = 12;
    arguments[0] = FMT(count);
    string_t *text = fmt_render(format, arguments, 1u, NULL);
    if (text)
        fmt_print("{text}\n", FMT(text));
    int status = !format || !text;
    string_free(text);
    fmt_free(format);
    return status;
}
```

Output:

```text
count=0012
```

Compilation owns the template and binding names/categories and borrows immutable
adapter identities; it retains no bound values or custom callbacks. Hashed named
lookup occurs once. Rendering uses direct argument indices and checks referenced
names/types against the compiled layout.
Supply the same argument count and ordering, updating descriptor values as needed.

`fmt_t` is immutable and shareable between threads with independent outputs.
Borrowed objects and callbacks must independently support any concurrent use.
Stream convenience calls use the bounded per-thread cache described above.
Release explicitly compiled templates with `fmt_free()`.

## Explicit names and expressions

Label a calculated value with `FMT(name, expression)`. Fields can repeat a
binding, and descriptors can be supplied in either order. Automatic `{}` and
indexed `{0}` fields remain available when positional formatting is intentional.

```c
#include "format-t.h"

int main(void)
{
    int quantity = 3;
    const char *item = "bolts";
    int first = fmt_print("{quantity} {item}\n", FMT(item), FMT(quantity));
    if (first < 0)
        return 1;
    int bytes = fmt_print("{item}: {quantity}/{quantity}; total={total}; {{ready}}\n",
        FMT(total, quantity * 7),
        FMT(item),
        FMT(quantity));
    return bytes < 0;
}
```

Output:

```text
3 bolts
bolts: 3/3; total=21; {ready}
```

## Creating strings and padding fields

`fmt_string()` returns an owned string. Text precision and width count grapheme
clusters: the accent stays attached to `e`, and `.1s` removes the following
emoji. The width adds three spaces; the hexadecimal field keeps its base prefix
before zero padding.

```c
#include "format-t.h"

int main(void)
{
    const char *word = "é🙂";
    unsigned code = 42u;
    string_t *text = fmt_string("|{word:>4.1s}| {code:#06x}", FMT(word), FMT(code));
    if (!text)
        return 1;
    int bytes = fmt_print("{text}\n", FMT(text));
    string_free(text);
    return bytes < 0;
}
```

Output:

```text
|   é| 0x002a
```

For an example that keeps an emoji in the output, see [Printing emoji](#printing-emoji).

## Appending and writing to streams

Build a message incrementally with `fmt_append()`, then choose a `FILE` stream
with `fmt_fprint()`. A builder uses the same string argument handling as `string_t`.

```c
#include "format-t.h"

int main(void)
{
    string_builder_t *out = string_builder_new();
    if (!out)
        return 1;
    int quantity = 3;
    int status = fmt_append(out, "items={quantity}", FMT(quantity)) < 0 ||
                 fmt_append(out, ", total={total}", FMT(total, quantity * 7)) < 0;
    if (!status)
        status = fmt_fprint(stdout, "{out}\n", FMT(out)) < 0;
    string_builder_free(out);
    return status;
}
```

Output:

```text
items=3, total=21
```

## Complex and exact values

Include the headers of the types being formatted. Fixed decimal precision
applies to both complex components; an exact fraction retains its native form.
Keep owning number handles alive for the call and release them afterwards.

```c
#include "format-t.h"
#include "qcomplex-t.h"
#include "number-t.h"

int main(void)
{
    qcomplex_t z = qc_make(qf_from_double(1.25), qf_from_double(-2.5));
    number_t ratio = num_create_from_string("5/6");
    int bytes = fmt_print("z={z:.2f}; ratio={ratio}\n", FMT(z), FMT(ratio));
    num_destroy(&ratio);
    return bytes < 0;
}
```

Output:

```text
z=1.25 - 2.50i; ratio=⅚
```

## API and ownership

| API | Result and ownership |
|---|---|
| `FMT(value)` | Capture a typed value and its source name once |
| `FMT(name, value)` | Capture a typed value once with an explicit label |
| `fmt_named(name, argument)` | Assign an explicit borrowed name |
| `fmt_string(pattern, ...)` | Owned string; release with `string_free()` |
| `fmt_append(out, pattern, ...)` | Append to a string or `string_builder_t`; bytes or `-1` |
| `fmt_print(pattern, ...)` | Write to stdout; bytes or `-1` |
| `fmt_fprint(stream, pattern, ...)` | Write to a borrowed stream; bytes or `-1` |
| `fmt_compile(pattern, arguments, count, error)` | Owned template; release with `fmt_free()` |
| `fmt_render(format, arguments, count, error)` | Owned rendered string |
| `fmt_free(format)` | Release a template; accepts NULL |
| `fmt_cache_clear()` | Discard this thread's idle stream plans after a jurisdiction change |
| `fmt_last_error()` | Borrow the current thread's latest diagnostic |

The output macros assemble an argument array and count without evaluating values
twice. Explicit-array equivalents are `fmt_string_args()`, `fmt_append_args()`
and `fmt_fprint_args()`. Each accepts an optional caller-owned `fmt_error_t`.

Explicit unnamed constructors are `fmt_arg_signed()`, `fmt_arg_unsigned()`,
`fmt_arg_bool()`, `fmt_arg_float()`, `fmt_arg_double()`, `fmt_arg_long_double()`,
`fmt_arg_cstring()`, `fmt_arg_string()`, `fmt_arg_view()`, `fmt_arg_rune()`,
`fmt_arg_pointer()`. The owning mathematical modules provide `fmt_arg_qfloat()`,
`fmt_arg_qcomplex()`, `fmt_arg_number()`, `fmt_arg_matrix()` and
`fmt_arg_expression()`. Datetimes, equations and notation provide
`fmt_arg_datetime()`, `fmt_arg_equation()`, `fmt_arg_TeX()` and `fmt_arg_timeseries()`. Including a type's header lets `FMT()` select its
constructor automatically. Unsupported value types require an explicit custom adapter.
Values are evaluated once; their evaluation order follows ordinary C rules.

Primitive scalars and qfloat/qcomplex components are copied. Strings, views,
runes, objects, binding names and payloads behind shallow `number_t` handles stay
**borrowed**. Keep them alive and unchanged throughout the call. Formatting
never releases those resources. An owning numerical constructor used as an
expression still needs normal lifetime management; a named variable makes that
ownership explicit. NULL strings render as `(null)`; NULL matrix/expression
pointers, datetime pointers, equation pointers and notation pointers produce an argument error.

Use `fmt_arg_custom(name, value, render)` for application objects. Its
`fmt_custom_fn` receives parsed `fmt_options_t` and returns an owned, unpadded
core string. It handles its presentation, precision and numeric flags; the engine
handles width, alignment and padding. Failure returns NULL and can supply a
static diagnostic message. Custom objects and callbacks remain borrowed.

### Custom object example

This callback borrows a point and returns its owned core text. It accepts the
default presentation and ordinary text alignment, rejecting precision and
numeric flags. The engine applies the requested field width and releases the
returned string; the caller retains the point.

```c
#include "format-t.h"

typedef struct {
    int x;
    int y;
} point_t;

static string_t *point_format(const void *value, const fmt_options_t *options, fmt_error_t *error)
{
    if (*options->presentation || options->precision >= 0 || options->sign != '-' ||
        options->alternate || options->zero || options->alignment == '=') {
        if (error)
            *error = (fmt_error_t){FMT_ERROR_TYPE, SIZE_MAX, SIZE_MAX, "unsupported point options"};
        return NULL;
    }
    const point_t *point = value;
    return fmt_string("({x}, {y})", FMT(x, point->x), FMT(y, point->y));
}

int main(void)
{
    const point_t point = {2, 3};
    fmt_arg_t position = fmt_arg_custom("position", &point, point_format);
    int bytes = fmt_print("point={position:>10}\n", position);
    return bytes < 0;
}
```

Output:

```text
point=    (2, 3)
```

For reusable type adapters, define a distinct immutable `fmt_adapter_t` per
type and capture with `fmt_arg_adapter(adapter, &value, sizeof(value))`. The
core copies up to `FMT_ADAPTER_CAPACITY` bytes into each descriptor without
allocation. Decode them with `memcpy` into a typed local value; do not cast or
retain the payload address. Pointer and shallow-handle payloads still borrow
their referenced resources. Oversized payloads, missing source bytes or a missing
adapter/renderer return an invalid descriptor without changing diagnostics.

An adapter supplies a renderer, an optional validation callback and a `numeric`
flag controlling sign insertion and default padding. Validation receives parsed
options at compilation; a NULL validator accepts all presentations after the
core checks numeric options. Rendering returns owned unpadded text or NULL with
an optional static diagnostic, using the same callback contract as custom
bindings. The immutable adapter must outlive its descriptors and compiled
templates. Compiled templates compare adapter identities before rendering and
reject a replacement value of another adapted type. Concurrent callbacks must
be reentrant; no mutable global registry is involved.

Adapters may also select native option syntax or a raw presentation through
`native_syntax`, and prepare immutable field metadata with `prepare`/`release`.
`options->prepared` borrows that metadata during rendering. The template owns
and releases successful or partial preparations, including on compilation failure.
The stream cache compares these callbacks as part of the adapter identity.
Quantity uses this facility to resolve unit targets once and compile its scalar
mask; the format engine has no unit registry or dependency on quantity.

## Errors and atomic output

`fmt_error_t` contains a `fmt_code_t`, template byte offset, argument index and
static message. `SIZE_MAX` denotes an unavailable offset/index. The latest record
is available through `fmt_last_error()` until another compile, render or output
call on that thread. Constructors and `fmt_free()` do not replace it; copy the
record if it must survive later formatting.

Errors distinguish arguments, memory, syntax, missing/ambiguous bindings, types,
ranges and I/O. Output is limited to `INT_MAX` encoded bytes. Appends stage the
complete result, preserving the destination on formatting failure. Streams are
written only after rendering succeeds, but I/O failures can leave partial output.

A failed append preserves its destination. Copy the diagnostic before making
another formatting call, because that call replaces the thread-local record.

```c
#include "format-t.h"

int main(void)
{
    string_t *out = string_new_with("unchanged");
    if (!out)
        return 1;
    int appended = fmt_append(out, " {missing}", FMT(7));
    fmt_error_t failure = *fmt_last_error();
    int bytes = fmt_print("{message}; destination={out}\n", FMT(message, failure.message), FMT(out));
    int status = appended != -1 || failure.code != FMT_ERROR_MISSING || bytes < 0;
    string_free(out);
    return status;
}
```

Output:

```text
unknown named binding; destination=unchanged
```

## Printing emoji

Print an emoji directly as UTF-8 text, or use the `c` presentation to encode its
Unicode scalar value. Both forms below print the same emoji without truncation.

```c
#include "format-t.h"

int main(void)
{
    const char *emoji = "🙂";
    unsigned code_point = 0x1F642u;
    int bytes = fmt_print("Text: {emoji}\nCharacter: {code_point:c}\n", FMT(emoji), FMT(code_point));
    return bytes < 0;
}
```

Output:

```text
Text: 🙂
Character: 🙂
```

The [string module](string.md) supplies UTF-8 storage and builders. Existing
printf-style APIs continue to be available alongside typed formatting.

## Native strings

`string_t` has a built-in typed binding, including const pointers; no adapter or
conversion to a C string is needed. The descriptor borrows the string. Keep it
alive until printing finishes, then release it normally.

```c
#include "format-t.h"
#include "string-t.h"

int main(void)
{
    string_t *greeting = string_new_with("Hello, Ada 🙂");
    if (!greeting)
        return 1;
    int bytes = fmt_print("{greeting}\n", FMT(greeting));
    string_free(greeting);
    return bytes < 0;
}
```

Output:

```text
Hello, Ada 🙂
```

## Datetimes

Include both `format-t.h` and `datetime-t.h` to use `FMT()` with `datetime_t *`
and const pointers. The datetime header alone keeps the formatting API out of
datetime-only programmes. Both include orders work.
The default `{dt}` and `{dt:lingua}` use the installed Jurisdiction Lingua date
presentation. An exact catalogue locale such as `{dt:fr_FR}` overrides that
choice for one field, including its wording and date order. `iso` produces an
ISO civil datetime; `date` and `time` select its individual parts.
Spreadsheet cell format masks support names, month/minute
context, fractional seconds and twelve-hour time. Native date codes use `MM` for
months and `mm` for minutes, independently of context. Prefix a code with
`mask:` to request contextual month/minute rules. Native civil components keep
their fractional seconds without first being rounded to a serial-day double.

```c
#include "format-t.h"
#include "datetime-t.h"

int main(void)
{
    datetime_t *when = datetime_init_ymdt(datetime_alloc(), 2026, DT_June, 10, 13, 5, 6.125);
    if (!when)
        return 1;
    int bytes = fmt_print("{when:dddd, do^ MMMM yyyy}\n{when:yyyy-MM-dd hh:mm:ss.000}\n{when:h:mm:ss "
                          "AM/PM}\n{when:h:mm:ssam/pm}\n",
        FMT(when));
    datetime_dealloc(when);
    return bytes < 0;
}
```

Output:

```text
Wednesday, 10ᵗʰ June 2026
2026-06-10 13:05:06.125
1:05:06 PM
1:05:06pm
```

Native date masks support `[lower]`, `[upper]` and `[title]` for subsequent
English weekday/month names and ordinary ordinal suffixes. The default uses
title-case names and lower-case suffixes. Quoted literals and superscript
suffixes retain their spelling. These directives belong to native masks;
`mask:` selects case-insensitive date codes with contextual month/minute rules.

```c
#include "format-t.h"
#include "datetime-t.h"

int main(void)
{
    datetime_t *dt = datetime_init_ymd(datetime_alloc(), 2026, DT_June, 10);
    if (!dt)
        return 1;
    int bytes = fmt_print("{dt:[upper]dddd do MMMM yyyy}\n{dt:[lower]ddd MMM yyyy}\n"
                          "{dt:[upper]ddd [title]do MMMM yyyy}\n", FMT(dt));
    datetime_dealloc(dt);
    return bytes < 0;
}
```

Output:

```text
WEDNESDAY 10TH JUNE 2026
wed jun 2026
WED 10th June 2026
```

When a mask omits seconds, hidden fractional seconds do not round the displayed
date, hour or minute. When seconds are displayed, rounding follows their selected
precision, including any necessary carry into the next minute or date.
The `iso`, `datetime` and `time` keyword presentations retain whole seconds
without rounding; custom masks can request fractional seconds explicitly.

Locale codes select a Lingua date, rather than translating the month in an
otherwise English mask. This example includes Greek, Cyrillic and Japanese
writing as well as French, Spanish and Welsh. The jurisdiction database must
contain the requested locale data; including `jurisdiction-t.h` is unnecessary
for these ordinary datetime bindings.

```c
#include "format-t.h"
#include "datetime-t.h"

int main(void)
{
    datetime_t *dt = datetime_init_ymd(datetime_alloc(), 2026, DT_June, 10);
    if (!dt)
        return 1;
    int bytes = fmt_print("France: {dt:fr_FR}\nSpain: {dt:es_ES}\nWales: {dt:cy_GB}\n"
                          "Greece: {dt:el_GR}\nRussia: {dt:ru_RU}\nJapan: {dt:ja_JP}\n", FMT(dt));
    datetime_dealloc(dt);
    return bytes < 0;
}
```

Output:

```text
France: 10 juin 2026
Spain: 10 de junio de 2026
Wales: 10 Mehefin 2026
Greece: 10 Ιουνίου 2026
Russia: 10 июня 2026 г.
Japan: 2026年6月10日
```

The catalogue preserves grammatical month forms, such as Greek `Ιουνίου` and
Russian `июня`. French uses `1ᵉʳ` for the first day. Arabic Lingua locales use
the civil Islamic calendar and Arabic-Indic digits; Hebrew Lingua locales use
the fixed Hebrew calendar. These follow Jurisdiction's existing **Date Lingua**
conventions. Time of day is omitted from a Lingua date; request `time`, `iso`
or an explicit date/time mask when needed.

The first use loads an immutable presentation snapshot; repeated rendering
performs no SQL or locale parsing. The per-thread cache holds at most eight
presentations, independently of the number of dates or print calls. It retains
the configuration observed when loaded; applications that change configuration
can call `jurisdict_date_locale_cache_clear()` on each affected thread.
If no usable installed Lingua catalogue exists, the default falls back to ISO
civil datetime. An unavailable explicit locale reports a checked formatting
error. No database is created or updated by printing, and no ICU is required.

## Expressions, equations and TeX

Include each object's owning header. Expression and equation bindings accept
`expression`, `function`, `unbound` and `latex`; they use the native renderers
without evaluating or substituting bindings. The `latex` presentation includes
bindings according to the owning module's style rules. `TeX_t` prints its TeX
source directly, with no added mathematical delimiters.

```c
#include "format-t.h"
#include "expression-t.h"
#include "equation-t.h"
#include "TeX-t.h"

int main(void)
{
    expr_t *expression = expr_from_string("x^2 + 1", NULL);
    equation_t *equation = equ_from_string("x^2 = 4");
    TeX_builder_t *builder = TeX_builder_new();
    TeX_symbol(builder, "alpha");
    TeX_integer(builder, 2);
    TeX_frac(builder);
    TeX_t *notation = TeX_builder_finish(builder);
    int bytes = -1;
    if (expression && equation && notation)
        bytes = fmt_print("Expression: {expression:unbound}\nEquation: {equation:unbound}\nExpression TeX: "
                          "{expression:latex}\nEquation TeX: {equation:latex}\nTeX: {notation}\n",
            FMT(expression),
            FMT(equation),
            FMT(notation));
    TeX_free(notation);
    TeX_builder_free(builder);
    equ_free(equation);
    expr_free(expression);
    return bytes < 0;
}
```

Output:

```text
Expression: x² + 1
Equation: x² = 4
Expression TeX: \left\{ x^{2} + 1 \;\middle|\; x = ? \right\}
Equation TeX: \left\{ x^{2} \;\middle|\; x = ? \right\} = 4
TeX: \frac{\alpha}{2}
```

## Spreadsheet cell format masks

### Percentage and jurisdiction currency presentations

The numerical `libmarsnum` distribution supports percentages and number masks,
including literal currency symbols. Jurisdiction-aware `currency` and `currency_*`
presentations require full `libmars`; a numerical-only process returns
`FMT_ERROR_TYPE` for them and has no jurisdiction or database dependency. Loading full `libmars.so`
attaches currency support to the same shared formatter used by numerical clients. The formatting API,
percentage behaviour and compiled currency snapshots remain unchanged.

`percent` and `currency` are distinct numeric presentations. `percent` multiplies by 100, appends `%` and shows
two decimal places by default; `.1percent` requests one. The existing `0.0%` mask remains available.

`currency` uses the configured jurisdiction's currency, symbol, placement, separators and standard decimal places.
The calendar origin supplies the jurisdiction independently of its Lingua date language. `currency_GB`,
`currency_FR` and other uppercase country codes select an explicit jurisdiction; use underscores for subdivisions,
such as `currency_CA_QC`. Ordinary subdivisions inherit their country's layout. `.4currency_GB` overrides the
decimal places without changing the currency. Values are never converted between currencies.

```c
#include "format-t.h"

int main(void)
{
    double rate = 0.125;
    double amount = 1234.5;
    int bytes = fmt_print("Rate: {rate:percent}; rounded: {rate:.1percent}\n"
        "UK: {amount:currency_GB}\nFrance: {amount:currency_FR}\n"
        "Greece: {amount:currency_GR}\nJapan: {amount:currency_JP}\nIndia: {amount:currency_IN}\n",
        FMT(rate), FMT(amount));
    return bytes < 0;
}
```

Output:

```text
Rate: 12.50%; rounded: 12.5%
UK: £1,234.50
France: 1 234,50 €
Greece: 1.234,50 €
Japan: ￥1,235
India: ₹1,234.50
```

The French grouping space is U+202F; the space before the euro sign is U+00A0. Indian grouping becomes
`₹12,34,567.50` for 1234567.5. Both presentations preserve native `number_t`, `qfloat_t` and real `qcomplex_t`
precision, including signed zero. They accept ordinary width/alignment, sign flags, colour/style prefixes and
up to 10000 requested decimal places. Numeric zero-fill, `=` alignment, alternate-base flags, text, dates and
non-real complex values are rejected. Use an explicit mask for custom positive/negative/zero sections.

Currency profiles cover 248 countries and territories plus Québec's French layout, using pinned Unicode CLDR 49
data as at 29 November 2026. MARS uses ASCII digits, the first listed active tender where several coexist and
standard decimal rounding rather than cash-rounding increments. CW, DJ, MV, PG and PY use English monetary layout
where their configured calendar language has no CLDR monetary data. An unknown jurisdiction fails rather than
guessing a currency. Explicit-country formatting works without a database; bare `currency` requires an available
configured jurisdiction engine. There is no ICU or host-locale dependency.

Compiled templates capture their monetary policy. After changing the configured jurisdiction, recompile explicit
templates and call `fmt_cache_clear()` in each printing thread to refresh cached `fmt_print()`/`fmt_fprint()` plans.
`fmt_string()` compiles afresh. Warm stream calls perform neither SQL nor currency-name lookup.

### Custom masks

Use numeric spreadsheet cell format masks directly after a field's colon. Native date
codes distinguish `M` (month) from `m` (minute) by case. `mask:` explicitly
selects spreadsheet cell conventions, including case-insensitive date codes and
contextual interpretation of `m`/`mm`, for example `mask:yyyy-mm-dd hh:mm:ss`.
It also disambiguates codes that resemble an ordinary native presentation.
Prefix an aligned custom field with a width and another colon,
for example `{amount:>12:#,##0.00}`. Compilation resolves the custom code once;
rendering uses its immutable tokens and directly indexed sections.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    double positive = 1234.5;
    double negative = -1234.5;
    double zero = 0.0;
    double negative_zero = -0.0;
    double fraction = 1.25;
    number_t exact = num_create_from_string("123456789012345678901234567890");
    int bytes = fmt_print("{positive:[Green]+#,##0.00;[Red](#,##0.00);[Amber]\"zero\"}\n"
                          "{negative:[Green]+#,##0.00;[Red](#,##0.00);[Amber]\"zero\"}\n"
                          "{zero:[Green]+#,##0.00;[Red](#,##0.00);[Amber]\"zero\"}\n"
                          "Signed zero: {negative_zero:0.00}\nFraction: "
                          "{fraction:# ?/?}\nExact: {exact:#,##0}\n",
        FMT(positive),
        FMT(negative),
        FMT(zero),
        FMT(negative_zero),
        FMT(fraction),
        FMT(exact));
    num_destroy(&exact);
    return bytes < 0;
}
```

Output:

![Terminal output with green positive values, red negative values and amber zero text](images/format/mask-colours.svg)

<!-- Expected visible text for the runnable README test; the SVG above is the displayed output box.
```text
+1,234.50
(1,234.50)
zero
Signed zero: -0.00
Fraction: 1 1/4
Exact: 123,456,789,012,345,678,901,234,567,890
```
-->

The first three lines appear green (positive), red (negative) and amber (zero) in an ANSI terminal.
The output box uses an illustrative terminal palette for Green and Red; Amber uses fixed RGB `#FF7E00`.
The code orders sections as positive, negative, zero. An explicit zero section also selects negative zero;
the separate single-section `negative_zero` field above preserves its minus sign. Each coloured field ends
with an ANSI reset. The output box includes the colours; `make -j1 test_format` displays the actual terminal output
and checks their exact bytes, for both string and stream formatting.

| Code family | Behaviour under MARS conventions |
|---|---|
| `positive;negative;zero;text` | Up to four sections; two sections use the first for positive and zero values. Empty sections hide their values. A negative section formats the magnitude. |
| `0`, `#`, `?` | Mandatory digit, optional digit and optional digit reserving a space. |
| `.`, `,`, `%` | Decimal point, grouping/scaling and percentage multiplication; each trailing comma divides by 1000, each percent multiplies by 100. |
| `0(N)`, `#(N)`, `?(N)` | Compact decimal/scientific placeholder runs; `N` is a literal count or named integral binding. |
| `#(*)` | Final optional fractional run consuming the remaining global significant-digit budget. |
| `# ##0` | Repeating space grouping; quoted and escaped spaces stay literal. |
| `0.00E+00`, `##0.0E-0` | Scientific or engineering notation; `E-` omits the positive exponent sign. |
| `# ?/?`, `??/??`, `# ?/8` | Mixed, improper or fixed-denominator fractions. |
| `General`, `@` | General numerical presentation and text insertion. |
| `"literal"`, `\x` | Literal text and escaped characters, including braces and semicolons. |
| `_x`, `*x` | Reserve one visible character, or repeat a character to the supplied field width; repeat adds nothing without a width. |
| `[<100]`, `[>=100]` | Conditions in the first two sections; comparisons also accept `<=`, `>`, `=`, `<>` and signed/scientific thresholds. |
| `[Red]`, `[Amber]`, `[Grey]`, `[Peach]`, `[Color3]` | ANSI colours, followed by a reset. All 148 CSS opaque names, MARS Amber and Peach, and palette indices 1–56 are supported; see [named colours](#named-colours). |
| `[Bold Yellow]`, `[Italic Gold]`, `[Subscript Gold]` | Combine text effects and a foreground colour; see [text styles](#text-styles). |
| `[$£-809]` | Preserve the explicit currency symbol; locale selectors do not load external locale data. |
| `d`, `dd`, `ddd`, `dddd` | Day number or English weekday name. |
| `d$`, `dd$`, `ddd$`, `dddd$` | English weekday initial, two-letter abbreviation, three-letter abbreviation or full name. |
| `do`, `do^` | MARS ordinal-day extensions: `10th` and `10ᵗʰ`; suffixes handle 1st/2nd/3rd and 11th/12th/13th correctly. |
| `M`, `MM`, `MMM`, `MMMM`, `MMMMM` | Month number, padded number, abbreviated name, full name or initial. |
| `m`, `mm` | Minute, unpadded or padded to two digits; always distinct from the month. |
| `yy`, `yyyy` | Two-digit or four-digit Gregorian year. |
| `h`, `hh`, `s`, `ss` | Hours and seconds. |
| `AM/PM`, `A/P` | Twelve-hour time; lower-case codes produce lower-case periods. |
| `ss.000`, `[s].000` | Fractional seconds, with rounding and carry into the next minute or day. |
| `[h]`, `[m]`, `[s]` | Elapsed hours, minutes or seconds, without wrapping at a day. |
| `[$-F800]`, `[$-F400]` | MARS long date and long time: English weekday/month names and 24-hour time. |

For example, `[Red]0.00` produces the bytes `\x1b[31m1.25\x1b[0m` for 1.25.
Colour directives also apply to `fmt_string()`; alignment counts the visible
text, excluding ANSI SGR sequences. Colours are explicitly requested and are
not automatically disabled when a stream is redirected.

Integer coefficients remain exact. Decimal and scientific modes retain the
stored precision of C reals, qfloat and real `number_t` values, including their
low components or arbitrary-precision backends. Decimal, scientific and fixed-denominator
fraction masks round to nearest with halves away from zero; ordinary `f`/`e`/`g` modes retain their
existing rounding. A single numeric section preserves IEEE negative zero.
An explicit zero section selects both signed zeros. Numeric spreadsheet cell format masks reject
non-real complex values; use the ordinary complex presentations for those.

MARS owns these conventions: English calendar names, the Gregorian calendar,
`.` for the decimal point, `,` for grouping, and the traditional 56-colour
palette. Locale tags preserve explicit currency text; they do not change the
calendar, language, numeral system or separators. Alternative-calendar and
numeral-conversion directives are rejected. No external locale library is
required. Currency placement, parentheses, signs and other text come from the
code itself. Numeric dates use the 1900 serial system, including the historical
fictitious 1900-02-29 at serial 60; actual `datetime_t` values remain Gregorian.
Serial zero displays 1900-01-00. Negative and out-of-range calendar serials
produce `########`. The format code has no workbook setting for a 1904 epoch.

Decimal precision is bounded at 10000 places; civil years are 1–9999 and
fractional seconds support up to nine places. Fraction masks use exact native
continued fractions, with up to 10000 denominator placeholders or fixed-denominator
digits. Numerators expand beyond their placeholder width when necessary.
Decimal coefficients are bounded at 100,000 digits and
a decimal point position of ±100,000. These are checked limits, rather than
silent conversion to a lower-precision numerical backend. This is a text
formatter: it supplies no spreadsheet cell layout, font metrics or workbook
palette overrides. Native non-finite reals display `#NUM!`, `∞` or `-∞`.

The code vocabulary follows common [spreadsheet cell format codes](https://help.libreoffice.org/latest/en-GB/text/shared/01/05020301.html),
with the MARS conventions and limits above.

Fraction masks choose the closest rational within their denominator bound, even
for a non-rational input. They do not fall back to decimal when the approximation
is poor. `0/0` permits denominators up to 9; `000/000` permits up to 999 and adds
leading zeroes. An integer placeholder before the numerator selects a mixed
number. Fixed denominators retain their specified size and round halfway cases
away from zero. The stored value is unchanged.

The search compares continued-fraction convergents and the boundary semiconvergent
using exact integer arithmetic, without narrowing to `double` or `long double`.
Existing exact rationals are passed directly; floating-point inputs use their
stored value and named constants use certified bounds. On an equal-error tie,
the convergent is retained. For π, `000/000` produces `355/113`, `0000/0000`
produces `0355/0113`, and `00000/00000` produces `312689/99532`.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    number_t value = num_create_from_string("17/6");
    string_t *text = fmt_string("Improper: {value:0/0}\nMixed: {value:# 0/0}\n", FMT(value));
    int bytes = text ? fmt_print("{text}", FMT(text)) : -1;
    string_free(text);
    num_destroy(&value);
    return bytes < 0;
}
```

Output:

```text
Improper: 17/6
Mixed: 2 5/6
```

Adapter authors can use `fmt_mask_decimal()` with unsigned coefficient digits,
a decimal point position and a sign bit; this never parses a numeric value.
`fmt_mask_ratio_words()` accepts an exact numerator and denominator as borrowed,
least-significant-first 64-bit word spans. It preserves the ratio through decimal
rounding, section selection and mixed or improper fraction masks, without an
intermediate floating-point conversion. The denominator must be non-zero; the
spans need not already be reduced.
`fmt_fraction_text()` produces native Unicode fraction typography from unsigned
decimal numerator and denominator text, preferring a single fraction glyph where
one exists. It performs presentation only, without reducing or parsing a value.
`fmt_mask_real()` decomposes a C real directly, while `fmt_mask_datetime()`
accepts civil components. `fmt_mask_precision()` supplies a conversion budget
for non-terminating rational coefficients. All helpers borrow the compiled plan
in `fmt_options_t.mask`. Interval-based adapters can call
`fmt_mask_interval_stable()` to check every section threshold, calendar conversion
and exact fraction choice before accepting equal endpoint output.
The text-producing helpers return owned text released with `string_free()`
and leave plan ownership with the template. Ordinary custom callbacks may reject
spreadsheet cell format mask options explicitly.

## Literal words in date formats

Quote literal words so they are copied as text. `MM` always denotes the month
and `mm` always denotes minutes, regardless of neighbouring fields. For
10 February, ordinary and superscript ordinal forms are:

```c
#include "format-t.h"
#include "datetime-t.h"

int main(void)
{
    datetime_t *when = datetime_init_ymd(datetime_alloc(), 2026, DT_February, 10);
    if (!when)
        return 1;
    int bytes = fmt_print("{when:do \"day of month\" MM}\n{when:do^ \"day of month\" MM}\n", FMT(when));
    datetime_dealloc(when);
    return bytes < 0;
}
```

Output:

```text
10th day of month 02
10ᵗʰ day of month 02
```

## Named colours

All 148 opaque names from the [CSS named-colour catalogue](https://www.w3.org/TR/css-color-4/#named-colors)
are accepted, plus MARS `Amber` and the `Peach` alias for `[Color40]`. Names are ASCII case-insensitive: `[Grey]`,
`[grey]` and `[GREY]` select the same colour. Both `Grey` and `Gray` spellings are supported, including
their compound names. Use joined spellings such as `[LightGrey]` and `[RebeccaPurple]`.
Add space-separated effects before the colour, for example `[Bold Yellow]` or `[Italic Underlined Gold]`;
see [text styles](#text-styles) for the complete list.

The original eight names (`Black`, `Red`, `Green`, `Yellow`, `Blue`, `Magenta`, `Cyan`, `White`)
retain their terminal-theme ANSI selections. Other names emit fixed 24-bit RGB selections and an ANSI
reset after each field. In particular, `Grey` is `#808080`, `Peach` is `#FFCC99`, `Gold` is `#FFD700`
and `Orange` is `#FFA500`. Numbered palette codes remain available for their existing shades.

`[Amber]` uses fixed RGB `#FF7E00` (255, 126, 0), MARS's screen approximation of the amber used in UK traffic
signals. Signal-head specifications define chromaticity regions rather than one screen RGB value
([EN 12368](https://www.standards.iteh.ai/catalog/standards/cen/8fbbb247-67cc-4f6c-a3d8-8a1d0538ea0c/en-12368-2024)).
It accepts the same style modifiers as other colours, including `[Bold Amber]` and `[Underlined Amber]`.

```c
#include "format-t.h"

int main(void)
{
    double value = 12.5;
    int bytes = fmt_print("Grey: {value:[Grey]0.00}\nPeach: {value:[Peach]0.00}\n"
                          "Gold: {value:[Gold]0.00}\nOrange: {value:[Orange]0.00}\n"
                          "Amber: {value:[Amber]0.00}\n"
                          "LightGrey: {value:[LightGrey]0.00}\nRebeccaPurple: {value:[RebeccaPurple]0.00}\n", FMT(value));
    return bytes < 0;
}
```

Output:

![Captured terminal output with Grey, Peach, Gold, Orange, Amber, LightGrey and RebeccaPurple numeric values](images/format/named-colours.svg)

<!-- Expected visible text for the runnable README test; the SVG above is the displayed output box.
```text
Grey: 12.50
Peach: 12.50
Gold: 12.50
Orange: 12.50
Amber: 12.50
LightGrey: 12.50
RebeccaPurple: 12.50
```
-->

The output box renders the programme's captured ANSI output. Only the numeric values are coloured, because the
directives are inside their fields; the labels use the terminal's normal text colour.
Run the programme or `make -j1 test_format` in a true-colour ANSI terminal to see the live colours.

Colour names work in numeric, date and text sections. For example, `[Gold]+0.00;[Orange](0.00);[Grey]"zero"`
selects gold for positive values, orange for negative values and grey for both signed zeroes.

Name resolution uses a minimal perfect hash: O(1) table access after O(k) hashing and comparison for a
k-byte name, with no dictionary scan, runtime probing or empty name slots. Compilation stores the resolved
colour prefix; rendering does not look up the name again. The name hash maps to private `FMT_CLR_*`
identifiers; a separate enum-indexed table holds the
RGB/ANSI values. Both tables and the enums live in `src/format/format_colour_table.c`; the internal header
declares the colour lookup functions. The native generator reads
`src/format/format_colour_names.csv`; run `make -j1 regenerate-format-colours` after editing that catalogue,
then rebuild normally. Its output reports the name count, occupied buckets and zero empty slots.

The complete name catalogue follows. Entries marked † use the terminal's configured theme; their RGB values
are the catalogue references, so their displayed shades can differ. All other entries emit the exact RGB value shown.

| Name | Reference RGB |
|---|---|
| `aliceblue` | `#F0F8FF` |
| `amber` | `#FF7E00` |
| `antiquewhite` | `#FAEBD7` |
| `aqua` | `#00FFFF` |
| `aquamarine` | `#7FFFD4` |
| `azure` | `#F0FFFF` |
| `beige` | `#F5F5DC` |
| `bisque` | `#FFE4C4` |
| `black` | `#000000` † |
| `blanchedalmond` | `#FFEBCD` |
| `blue` | `#0000FF` † |
| `blueviolet` | `#8A2BE2` |
| `brown` | `#A52A2A` |
| `burlywood` | `#DEB887` |
| `cadetblue` | `#5F9EA0` |
| `chartreuse` | `#7FFF00` |
| `chocolate` | `#D2691E` |
| `coral` | `#FF7F50` |
| `cornflowerblue` | `#6495ED` |
| `cornsilk` | `#FFF8DC` |
| `crimson` | `#DC143C` |
| `cyan` | `#00FFFF` † |
| `darkblue` | `#00008B` |
| `darkcyan` | `#008B8B` |
| `darkgoldenrod` | `#B8860B` |
| `darkgray` | `#A9A9A9` |
| `darkgreen` | `#006400` |
| `darkgrey` | `#A9A9A9` |
| `darkkhaki` | `#BDB76B` |
| `darkmagenta` | `#8B008B` |
| `darkolivegreen` | `#556B2F` |
| `darkorange` | `#FF8C00` |
| `darkorchid` | `#9932CC` |
| `darkred` | `#8B0000` |
| `darksalmon` | `#E9967A` |
| `darkseagreen` | `#8FBC8F` |
| `darkslateblue` | `#483D8B` |
| `darkslategray` | `#2F4F4F` |
| `darkslategrey` | `#2F4F4F` |
| `darkturquoise` | `#00CED1` |
| `darkviolet` | `#9400D3` |
| `deeppink` | `#FF1493` |
| `deepskyblue` | `#00BFFF` |
| `dimgray` | `#696969` |
| `dimgrey` | `#696969` |
| `dodgerblue` | `#1E90FF` |
| `firebrick` | `#B22222` |
| `floralwhite` | `#FFFAF0` |
| `forestgreen` | `#228B22` |
| `fuchsia` | `#FF00FF` |
| `gainsboro` | `#DCDCDC` |
| `ghostwhite` | `#F8F8FF` |
| `gold` | `#FFD700` |
| `goldenrod` | `#DAA520` |
| `gray` | `#808080` |
| `green` | `#008000` † |
| `greenyellow` | `#ADFF2F` |
| `grey` | `#808080` |
| `honeydew` | `#F0FFF0` |
| `hotpink` | `#FF69B4` |
| `indianred` | `#CD5C5C` |
| `indigo` | `#4B0082` |
| `ivory` | `#FFFFF0` |
| `khaki` | `#F0E68C` |
| `lavender` | `#E6E6FA` |
| `lavenderblush` | `#FFF0F5` |
| `lawngreen` | `#7CFC00` |
| `lemonchiffon` | `#FFFACD` |
| `lightblue` | `#ADD8E6` |
| `lightcoral` | `#F08080` |
| `lightcyan` | `#E0FFFF` |
| `lightgoldenrodyellow` | `#FAFAD2` |
| `lightgray` | `#D3D3D3` |
| `lightgreen` | `#90EE90` |
| `lightgrey` | `#D3D3D3` |
| `lightpink` | `#FFB6C1` |
| `lightsalmon` | `#FFA07A` |
| `lightseagreen` | `#20B2AA` |
| `lightskyblue` | `#87CEFA` |
| `lightslategray` | `#778899` |
| `lightslategrey` | `#778899` |
| `lightsteelblue` | `#B0C4DE` |
| `lightyellow` | `#FFFFE0` |
| `lime` | `#00FF00` |
| `limegreen` | `#32CD32` |
| `linen` | `#FAF0E6` |
| `magenta` | `#FF00FF` † |
| `maroon` | `#800000` |
| `mediumaquamarine` | `#66CDAA` |
| `mediumblue` | `#0000CD` |
| `mediumorchid` | `#BA55D3` |
| `mediumpurple` | `#9370DB` |
| `mediumseagreen` | `#3CB371` |
| `mediumslateblue` | `#7B68EE` |
| `mediumspringgreen` | `#00FA9A` |
| `mediumturquoise` | `#48D1CC` |
| `mediumvioletred` | `#C71585` |
| `midnightblue` | `#191970` |
| `mintcream` | `#F5FFFA` |
| `mistyrose` | `#FFE4E1` |
| `moccasin` | `#FFE4B5` |
| `navajowhite` | `#FFDEAD` |
| `navy` | `#000080` |
| `oldlace` | `#FDF5E6` |
| `olive` | `#808000` |
| `olivedrab` | `#6B8E23` |
| `orange` | `#FFA500` |
| `orangered` | `#FF4500` |
| `orchid` | `#DA70D6` |
| `palegoldenrod` | `#EEE8AA` |
| `palegreen` | `#98FB98` |
| `paleturquoise` | `#AFEEEE` |
| `palevioletred` | `#DB7093` |
| `papayawhip` | `#FFEFD5` |
| `peach` | `#FFCC99` |
| `peachpuff` | `#FFDAB9` |
| `peru` | `#CD853F` |
| `pink` | `#FFC0CB` |
| `plum` | `#DDA0DD` |
| `powderblue` | `#B0E0E6` |
| `purple` | `#800080` |
| `rebeccapurple` | `#663399` |
| `red` | `#FF0000` † |
| `rosybrown` | `#BC8F8F` |
| `royalblue` | `#4169E1` |
| `saddlebrown` | `#8B4513` |
| `salmon` | `#FA8072` |
| `sandybrown` | `#F4A460` |
| `seagreen` | `#2E8B57` |
| `seashell` | `#FFF5EE` |
| `sienna` | `#A0522D` |
| `silver` | `#C0C0C0` |
| `skyblue` | `#87CEEB` |
| `slateblue` | `#6A5ACD` |
| `slategray` | `#708090` |
| `slategrey` | `#708090` |
| `snow` | `#FFFAFA` |
| `springgreen` | `#00FF7F` |
| `steelblue` | `#4682B4` |
| `tan` | `#D2B48C` |
| `teal` | `#008080` |
| `thistle` | `#D8BFD8` |
| `tomato` | `#FF6347` |
| `turquoise` | `#40E0D0` |
| `violet` | `#EE82EE` |
| `wheat` | `#F5DEB3` |
| `white` | `#FFFFFF` † |
| `whitesmoke` | `#F5F5F5` |
| `yellow` | `#FFFF00` † |
| `yellowgreen` | `#9ACD32` |

## Counted placeholders and global precision

Write a repetition count immediately after a numeric placeholder. It is the total count for that placeholder:
`0.0(128)#(32)` requires 128 fractional places and allows another 32 optional places.
`0.00#(49)` requires two places and allows another 49, for a maximum of 51. Counts may be zero.
The same notation applies to integer padding and scientific exponent widths; `?` runs reserve spaces as usual.
Runs stay compact in the compiled plan and are not expanded into placeholder arrays.

A count may be a named signed or unsigned C integer binding, such as `#(extra)` with `FMT(extra)`.
Names are resolved once, and the current count is read on each render, including cached `fmt_print()` calls.
Named counts do not depend on argument order. Missing, ambiguous and non-integral count bindings are checked errors;
negative counts, counts above 10000 and run totals above 10000 positions are rejected.

The final optional fractional run may use `#(*)`. It consumes the remaining **global significant-digit budget**
set through `num_set_default_prec_digits()` or `num_set_default_prec_bits()`. Integer digits consume this budget;
leading fractional zeros do not. Scientific and engineering masks apply it to their mantissa.
Explicit mandatory places remain honoured when they exceed the budget. Rounding carry is accounted for before
trailing optional zeros are removed. A wildcard caps optional positions across its section, including earlier
finite optional runs; mandatory positions still determine the minimum. The 10000-place limit applies, including
leading fractional zeros.
This controls presentation of the stored value and does not increase its numerical accuracy.

An unquoted ASCII space between integer placeholders acts as a repeating grouping separator, so `# ##0` groups
every three digits. Quote or escape the space to print it once. Fraction spacing such as `# ?/?` is unchanged.
Do not mix comma and space grouping in one section. Counted runs apply to decimal and scientific numeric sections;
date/time, fraction and text sections retain their existing grammars. Quote literal parentheses following a digit
when they should be printed rather than interpreted as a repetition count.

```c
#include "format-t.h"
#include "number-t.h"

int main(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(80);
    number_t amount = num_create_from_string("1234567.891234567890123456789");
    int extra = 5;
    num_set_default_prec_digits(18);
    int bytes = fmt_print("Counted: {amount:#,##0.00#(extra)}\n"
                          "Global: {amount:# ##0.00#(*)}\n"
                          "Padded: {amount:# ##0.0(4)#(2)}\n", FMT(amount), FMT(extra));
    num_destroy(&amount);
    num_set_default_prec_bits(saved);
    return bytes < 0;
}
```

Output:

```text
Counted: 1,234,567.8912346
Global: 1 234 567.89123456789
Padded: 1 234 567.891235
```

## Weekday name fields

The `$` suffix selects a textual weekday: `d$` gives an initial, `dd$` gives two letters,
`ddd$` gives the three-letter abbreviation and `dddd$` gives the full English name.
For Wednesday, the four forms are `W`, `We`, `Wed` and `Wednesday`.
Existing `d`, `dd`, `ddd` and `dddd` keep their meanings. Case directives such as `[upper]` apply as usual,
and the suffix also works under `mask:`. Quote or escape a dollar sign immediately following a day code
when it should be printed literally, for example `dd"$"`.

This programme reuses one datetime and one cached template to print the week:

```c
#include "format-t.h"
#include "datetime-t.h"

int main(void)
{
    datetime_t *dt = datetime_init_ymd(datetime_alloc(), 2026, DT_June, 8);
    if (!dt)
        return 1;
    int bytes = 0;
    for (unsigned day = 0; day < 7; ++day) {
        const char *separator = day == 6 ? "\n" : ", ";
        int written = fmt_print("{dt:dd$}{separator}", FMT(dt), FMT(separator));
        if (written < 0) {
            bytes = -1;
            break;
        }
        bytes += written;
        if (day < 6)
            datetime_add_days(dt, 1);
    }
    datetime_dealloc(dt);
    return bytes < 0;
}
```

Output:

```text
Mo, Tu, We, Th, Fr, Sa, Su
```

## Text styles

Colour brackets accept space-separated text effects before the optional foreground colour. Names are ASCII
case-insensitive, so `[Bold Yellow]` and `[bold yellow]` agree. Any named colour or numbered palette entry works,
including `[Strikethrough Gold]`, `[Italic RebeccaPurple]` and `[Bold Color40]`.

| Effect | Accepted names | Representation |
|---|---|---|
| Bold | `Bold` | `1` |
| Dim | `Dim` | `2` |
| Italic | `Italic` | `3` |
| Underline | `Underline`, `Underlined` | `4` |
| Strikethrough | `Strike`, `Strikethrough` | `9` |
| Superscript | `Superscript` | Unicode glyphs, for example `²` and `⁺` |
| Subscript | `Subscript` | Unicode glyphs, for example `₂` and `₊` |

Combine effects as `[Bold Italic Underlined Gold]`, or use separate brackets such as `[Bold][Italic Gold]`.
Effects accumulate within the selected section; repeating an effect is harmless. A later colour replaces
the earlier colour. Superscript and subscript are mutually exclusive, with the last one taking effect.
An effect can also stand alone: `[Bold]0.00` retains the terminal's current foreground colour.
Every field carrying ANSI effects or colours ends with a reset, so subsequent ordinary text uses the terminal's
default presentation. Unicode-only script fields need no terminal reset.
Effects work in number, text and date masks and in each positive, negative, zero or text section independently.

Subscript and superscript use Unicode characters, suitable for UTF-8 terminals on Ubuntu Linux and retained
when text is copied or written to a file. Digits, `+`, `-`, `=`, parentheses and supported ASCII Latin letters
are substituted using explicit mappings checked against
[UnicodeData 17.0.0](https://www.unicode.org/Public/17.0.0/ucd/UnicodeData.txt).
Characters without a mapped equivalent stay unchanged, preserving case, punctuation, other scripts, emoji and
combining marks. For example, decimal points and grouping separators remain on the baseline.
Existing terminal control sequences are preserved. Font coverage still determines which Unicode glyphs can be drawn.
The other five effects use ordinary ANSI SGR controls. No terminal detection or external runtime data is required.

Styles are resolved once when the template compiles. Nine supported spellings occupy nine checked perfect-hash
slots with no empty entries or probing. Colours retain their separate minimal perfect hash. Both tables live in
C files. Rendering reuses one combined SGR prefix and one reset when ANSI styling is selected, without looking up
style names. Unicode script fields use direct character indexing; unstyled fields bypass that transformation.

```c
#include "format-t.h"

int main(void)
{
    double value = 12.5;
    unsigned index = 2u;
    int bytes = fmt_print("Bold: {value:[Bold Yellow]0.00}\n"
                          "Italic: {value:[Italic Yellow]0.00}\n"
                          "Underlined: {value:[Underlined Yellow]0.00}\n"
                          "Strikethrough: {value:[Strikethrough Gold]0.00}\n"
                          "Subscript: H{index:[Subscript Gold]0}O\n"
                          "Superscript: x{index:[Superscript Gold]0}\n"
                          "Combined: {value:[Bold Italic Underlined Gold]0.00}\n"
                          "Plain: {value:0.00}\n", FMT(value), FMT(index));
    return bytes < 0;
}
```

Output (with an illustrative Yellow terminal palette):

![Output box showing bold, italic, underline, strikethrough, subscript, superscript and combined gold effects](images/format/text-styles.svg)

<!-- Expected visible text for the runnable README test; the SVG above is the displayed output box.
```text
Bold: 12.50
Italic: 12.50
Underlined: 12.50
Strikethrough: 12.50
Subscript: H₂O
Superscript: x²
Combined: 12.50
Plain: 12.50
```
-->

## Colours on native presentations and bindings

A leading colour bracket also works with native presentation names: `{dt:[Amber]iso}`, `{dt:[Gold]fr_FR}`,
`{dt:[Gold]el_GR}` and `{e:[Gold]latex}`. A colour-only specifier, such as `{dt:[Amber]}` or `{e:[Gold]}`,
retains the type's default presentation. Date masks still accept colours directly, for example
`{dt:[Green]dddd, do MMMM yyyy}`. Alignment keeps its existing form, such as `{dt:>24:[Amber]iso}`.

For expressions and equations, use `[const <colour>]` and `[var <colour>]` to override binding colours:
`{e:[Gold][const Amber][var Cyan]expression}`. Gold supplies the default presentation colour, Amber colours
constant bindings and Cyan colours variable bindings. Each override covers the complete binding, including
its name, assignment and value; the surrounding punctuation retains the default colour. Symbols in the
expression body retain the default colour. Omitting an override leaves that class in the default colour.
Qualifiers and colour names are ASCII case-insensitive; a later qualifier for the same role takes effect.

Binding overrides accept a colour with optional ANSI effects, such as `[const Bold Amber]` or `[var Italic Cyan]`.
Unicode subscript and superscript remain whole-field effects. Native expression and equation renderers identify
bindings structurally, preserving exact values, arrays, unknown values, conditions and the underlying algebra.
No rendered mathematical text is parsed to decide its colours. The same overrides work in `function` and
`latex`; `unbound` has no bindings to colour. Coloured TeX is terminal source text: remove ANSI sequences before
passing that source to a TeX processor. Other types accept the default colour, but reject binding-role overrides.

For a custom binding-aware adapter, set `fmt_adapter_t.binding_colours` and use
`fmt_colours_begin(options, FMT_COLOUR_CONST)` or `fmt_colours_begin(options, FMT_COLOUR_VAR)` around each native
binding. A non-NULL result is an already compiled opening prefix; emit `fmt_colours_restore(options)` afterwards.
These functions borrow template-owned strings only during rendering, allocate nothing and perform no name lookups.
The formatter core knows no expression or equation types. Stream caching includes the adapter's binding-colour
capability, and compiled templates retain colours independently of the source template's lifetime.

```c
#include "format-t.h"
#include "datetime-t.h"
#include "expression-t.h"

int main(void)
{
    datetime_t *when = datetime_init_ymdt(datetime_alloc(), 2026, DT_June, 10, 13, 5, 6.125);
    expr_t *e = expr_from_string("{ x^2 + c | x = [1, 2, 3]; c = 4 }", NULL);
    if (!when || !e) {
        datetime_dealloc(when);
        expr_free(e);
        return 1;
    }
    int bytes = fmt_print("Date: {when:[Amber]iso}\n"
                          "Calendar: {when:[Green]dddd, do MMMM yyyy}\n"
                          "Expression: {e:[Gold][const Amber][var Cyan]expression}\n", FMT(when), FMT(e));
    expr_free(e);
    datetime_dealloc(when);
    return bytes < 0;
}
```

Output (Green and Cyan use an illustrative terminal palette):

![Output box with amber and green dates, a gold expression, cyan variable bindings and amber constant bindings](images/format/binding-colours.svg)

<!-- Expected visible text for the runnable README test; the SVG above is the displayed output box.
```text
Date: 2026-06-10T13:05:06
Calendar: Wednesday, 10th June 2026
Expression: { x² + c | x = [1, 2, 3]; c = 4 }
```
-->
