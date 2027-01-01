# MARS

![CI](https://github.com/rparry/MARS/actions/workflows/ci.yml/badge.svg)
[![Licence: MIT](https://img.shields.io/badge/Licence-MIT-yellow.svg)](LICENSE)
![C17/GNU C](https://img.shields.io/badge/C-C17%20%2B%20GNU%20extensions-blue.svg)

MARS is a Linux-focused C17/GNU C library for high-precision numerics,
symbolic differentiation, reverse-mode automatic differentiation, symbolic
mathematics, datetime utilities, UTF-8 strings and generic containers. It also
includes **MARS Lab**, a local browser-based workspace for using those
facilities interactively.

**Supported build target:** Linux with GCC or Clang. The code intentionally uses
some GNU C extensions, so MSVC/Windows builds are not currently guaranteed.

## Highlights

- **`number_t`** — generic numeric value cluster spanning exact integer/rational,
  fixed-precision, and multiprecision real/complex backends behind one by-value
  public handle
- **`qfloat_t`** — independent double-double arithmetic, circular function
  families and special functions, including Bessel, Lommel, generalised
  hypergeometric, Lauricella, Riemann zeta, Hurwitz zeta, Li₁ and Lerch
  transcendent families
  (~31–32 decimal digits of precision)
- **`qcomplex_t`** — double-double complex arithmetic and complex
  special-function families; Bessel Y/I/K and Struve H/L use guarded
  multiprecision kernels through the number layer
- **`matrix_t`** — generic high-precision matrix over numeric `number_t` values
  or symbolic `expr_t *` entries, with native matrix-expression parsing,
  symbolic powers, ordered higher and mixed derivatives and antiderivatives,
  constant-square-matrix spectral calculus, matrix-wide simplification and
  presentation beautification, symbolic linear algebra, and high-precision
  eigendecomposition and matrix functions through the numeric `number_t` layer
- **`diffequ_t`** — ODE and PDE parsing with rule-based symbolic solving,
  optional derivations, linearisations and symmetry metadata
- **`expr_t`** — differentiable expression DAGs with arbitrary-order symbolic
  derivatives and numeric reverse-mode gradients, Cartesian presentation of
  complex elementary functions, symbolic antiderivatives for conservative rule
  families, native algebraic-series ellipsis expansion, harmonic polynomials,
  exact elementary and inverse-function progression sums, Riemann and Hurwitz
  zeta calculus, finite sum and product notation, Li₁ and Lerch-transcendent
  calculus, symbolic matrix integration and structural matcher helpers for
  higher-level symbolic code
- **`expr_context_t`** — owned symbol roles, assumptions and numerical binding snapshots for symbolic display
- **`quantity_t`** — immutable physical quantities, dimension-checked arithmetic and exact unit conversion factors
- **`sampler_t`** — bounded uniform/adaptive curve sampling with precision-preserving coordinates
- **`plot_t`** — native in-memory SVG plots from sampled curves or measured points
- **`datetime_t`** — civil and astronomical date/time helpers
- **`timeseries_t`** — datetime-indexed forecasting and time-series analysis for regression and ARIMA-family models
- **`json_t`** — opaque JSON value tree with string-backed parsing, serialisation, file round-tripping, and `number_t` extension support
- **`xml_t`** — native streaming XML with dictionary-backed attributes, ordered mixed content and no external XML dependency
- **`http_client_t`** — verified HTTP/HTTPS, SOAP, forms/uploads, OAuth helpers, event streams, WebSocket and unary gRPC
- **`protobuf_t`** — bounded native Protocol Buffers wire messages, without an external parser or schema compiler
- **`websrv_t`** — bounded Linux web services with exact routing and JSON/XML responses
- **`sqlite_t`** — opaque SQLCipher-backed SQLite storage for encrypted MARS object persistence
- **`file_t`** — opaque Linux file streams, UTF-8 helpers, metadata, compression, authenticated encryption and SQLCipher transfers
- **`dictionary_t` / `set_t` / `array_t`** — generic containers with user-defined ownership
- **`string_t`** — UTF-8-aware dynamic strings and grapheme operations
- **`bitset_t`** — dynamic thread-safe bitset with bitwise operations
- **`lock_t`** — opaque mutex, recursive lock, reader/writer lock, semaphore and completion-event handles, with optional scope cleanup
- **`thread_t`** — native callback threads with completion checks, timed waits, joining and detachment
- **`executor_t`** — bounded native worker pools with cancellable task handles and owned results
- **`diagnostic_t`** — immutable structured diagnostics with source locations and cause chains
- **`computation_t`** — shared calculation cancellation, monotonic deadlines, work budgets and progress callbacks
- **`integrator_t`** — adaptive tanh–sinh / Gauss–Kronrod integration with symbolic fast paths and shared calculation control

## MARS Lab

MARS Lab provides an approachable graphical front end to MARSlib. Its seven
workspaces cover expressions, equations, ordinary and partial differential
equations, matrices, symbolic and numerical integration, civil date
calculations and the astronomical almanac. The browser handles presentation;
the mathematical work remains in MARSlib, called by the server's built-in
calculation modes running locally. Expression mode presents supported functions
of `x + iy`, their derivatives and their antiderivatives in Cartesian `p + qi` form. Explicit
fractional powers retain every root branch, while named root functions remain
single-valued. Native algebraic-series recognition supplies the sigma step and
domain-appropriate closed form, and a Value card appears whenever a numerical
value exists, including when simplification makes unset bindings irrelevant.
Finite progressions recognise exact geometric,
log-gamma, q-digamma, power-sum and small-rational residue identities, including
composite symbolic steps such as `kax`. Inverse tangent families use compact
log-gamma forms where available, while unsupported functions visibly remain
formal sums. Native `@Z` and `@P` notation supplies formal sums and products.
Weighted hyperbolic sums use a bounded Li₁/Lerch representation, stable direct
values and an inverse calculus simplification that recovers their finite-sum
derivative.

After building MARS and installing the Lab's runtime dependencies, start it
from the repository root:

```sh
make mars-lab
```

```text
MARS Lab (native C) running at http://127.0.0.1:<port>/
```

[![MARS Lab evaluating a symbolic matrix power](docs/images/mars-lab/matrix.png)](docs/images/mars-lab/matrix.png)

Use `make mars-lab-stop` to stop a background Lab process and
`make mars-lab-restart` to rebuild and relaunch it.

See the [MARS Lab guide](docs/mars-lab.md) for installation details, notation,
worked examples, all seven modes and private mobile access through Tailscale.

## Requirements

- GCC or Clang on Linux, compiling C17 with GNU extensions (`-std=gnu17`)
- Standard C library plus `libm` and pthreads
- SQLCipher 4.1.0 or newer development libraries, with embedded SQLite >= 3.27.0, FTS5 and window functions
  (SQLCipher 4.13.0 is verified; see the [database build requirements](docs/building.md#sqlcipher-version-and-database-features))
- Zstandard and libsodium development libraries (streaming file compression and authenticated encryption)
- zlib development library (native lossless PNG encoding)
- libcurl 7.86.0 or newer development library (HTTP/HTTPS transport)
- `pkg-config` for discovery of library compiler and linker flags
- Clang and LLD for the Lab's WebAssembly assets, included in the default build
- The standalone native TypeScript 7 compiler (`tsc`) for browser assets; Node.js and npm are not required
- OpenSSL development files for the native HTTPS protocol test fixtures
- Optional `libunistring` support for the UTF-8/string layer (`ENABLE_UNISTRING=1` by default in the Makefile)

On Debian/Ubuntu, install the packaged build requirements with:

```sh
sudo apt install build-essential pkg-config clang lld libsqlcipher-dev libunistring-dev libzstd-dev libsodium-dev zlib1g-dev libcurl4-openssl-dev libssl-dev
```

GMP, MPFR and MPC development packages (`libgmp-dev`, `libmpfr-dev` and `libmpc-dev`)
are required only for explicitly requested reference benchmarks. Ordinary MARS builds and
`make test` use native numerical arithmetic and self-contained regression fixtures.
Run `make -j1 bench-reference-tests` to include the retained live-oracle comparisons;
`make check-reference-deps` checks their development packages separately.

Run `make typescript-install-help` for the [native TypeScript installation commands](docs/building.md#native-typescript-compiler).
Put `tsc` on PATH, or set the Make variable `TSC` to its absolute path. Use `make check-deps`
to check development headers, link libraries and the configured TypeScript
compilers; it reports compiler versions and confirms that all dependency checks
passed on success. `make check-native-deps`
checks only the C development libraries and reports the linked SQLCipher and SQLite
versions. `make release` checks them before building or updating databases. If the
SQLCipher version or required SQL features are insufficient, it stops and prints
the [Debian/Ubuntu upgrade commands](docs/building.md#updating-sqlcipher-on-debian-or-ubuntu).

MARS Lab runs as a native C server with calculation modes linked into the same
`mars_lab` executable. It launches isolated child instances with `--worker MODE`,
not separate scratch binaries, and renders TeX through `latex` and `dvisvgm`.
Its browser interface uses HTML, CSS, JavaScript DOM adapters and a freestanding
C/WebAssembly module for Protobuf transport, worksheet state, validation,
request workflows, result-card control and 3-D camera/volume interaction.
Persistent WebGL rendering keeps surfaces interactive; JavaScript supplies browser
API access and asynchronous coordination. C/WebAssembly uses display-precision
geometry, while native MARS evaluates exact zoom-bound recipes and samples at the
required numerical precision. Mathematical evaluation and formatting remain native.
Native `mars_config` handles installation and links SQLCipher directly;
neither Python nor the `sqlcipher` CLI is required for installing or
running the Lab. Lab builds also check Clang's WebAssembly target and LLVM's
`wasm-ld` linker for the C browser module. Install and check
its rendering and WebAssembly tools with:

```sh
sudo apt install texlive-latex-base dvisvgm clang lld
make check-lab-deps
```

The WebAssembly check compiles and links a small freestanding C function and
reports `MARS Lab WebAssembly compile/link probe passed.` on success. Run it
alone with `make check-lab-wasm-deps`, or `make check-wasm-deps` from
`tools/mars_lab`. Override `LAB_WASM_CC` and `LAB_WASM_LD` with executable names
or paths when using a versioned toolchain. Lab artefacts have order-only
dependencies on this check, so it also runs for direct build targets without
forcing otherwise current artefacts to rebuild. Native library-only builds do
not require these tools.

The Lab build produces `lab_browser.wasm` and the isolated worker's
`lab_codec.wasm` under `tools/mars_lab/build/release/wasm/`
(or the corresponding debug path), served locally as `application/wasm`.
No Emscripten, Python, external JavaScript codec or Protobuf compiler is needed.
Browser API calls now send typed Protobuf envelopes and request Protobuf replies;
the native adapter uses MARS's existing Protobuf module. See the
[Lab wire contract](docs/protobuf.md#mars-lab-browser-wire-contract).

Result cards use consistent decimal or `×10`/superscript notation across the
mathematical modes, including Function execution output. Native display markup
preserves the original executable source for copying, running and reuse; the
browser does not reinterpret the mathematics. See the
[Lab result-card conventions](docs/mars-lab.md#result-card-conventions).

The C browser modules own Protobuf traversal, schema validation, worksheet state,
undo/redo history, precision and integration-budget limits, request routing and
stale-response rejection, and calendar arithmetic. JavaScript provides browser
DOM, network, storage and rendering adapters. Mathematical evaluation and
expression-presentation metadata remain native, not browser-side mathematics.
Large Protobuf responses are decoded in a dedicated browser Worker with its own
WASM memory. A bounded C-owned queue handles admission and completion tokens;
DOM updates remain on the browser thread. See
[background codec jobs](docs/mars-lab.md#background-codec-jobs) for limits,
cancellation and failure behaviour. Native applications instead use
[`thread_t`](docs/thread.md) and [`lock_t`](docs/lock.md); those pthread-backed
APIs do not make arbitrary mathematical state safe for concurrent access.
Startup configuration and API error replies also use Protobuf. JSON HTTP request
bodies are rejected with HTTP 415; there is no legacy JSON transport fallback.
Calendar snapshots in browser local storage use base64-encoded Protobuf, while
scalar browser settings remain strings. The native saved-state file still uses
JSON. Browser startup reports an error if WebAssembly is unavailable rather
than silently using another codec. Restart the Lab after rebuilding to serve the matching
browser module and routes.

## Benchmark Highlights

The [recorded benchmark tables](./docs/benchmarks.md#persistent-mathematical-benchmarks)
publish current operands, precisions and timings, with run and machine provenance:

- [Number comparisons](./docs/number.md#independent-library-comparisons) measure exact integers and
  fractions against GMP, real functions against MPFR, and complex functions against MPC, through **8192 bits**.
- [qfloat](./docs/qfloat.md#benchmark-coverage) and [qcomplex](./docs/qcomplex.md#benchmark-coverage)
  have separate approximately **106-bit** profiles. Strict-rounding mismatches remain visible rather than
  receiving a speed ratio.
- [Integrator](./docs/benchmarks.md#integrator-benchmark) and
  [symbolic matrix](./docs/benchmarks.md#symbolic-matrix-benchmark) benchmarks exercise complete symbolic
  workloads under their own timing protocols.

Run `make -j1 bench-db ARGS='update-docs'` after measuring to refresh the numerical tables. Historical
before/after investigations retain their original dates and must not be read as current timings.

## Quick Examples

**High-precision arithmetic with `qfloat_t`:**

```c
#include <stdio.h>

#include "format-t.h"
#include "qfloat-t.h"

int main(void) {
    qfloat_t w = qf_lambert_W0(QF_ONE);

    fmt_print("W0(1) = {w:.32q}\n", FMT(w));
    return 0;
}
```

```text
W0(1) = 0.56714329040978387299996866221035
```

**Multiprecision arithmetic with `number_t`:**

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"

int main(void) {
    number_t x;
    number_t gamma_x;
    number_t lgamma_x;

    num_set_default_prec_bits(256);
    x = num_create_from_string("2.345");
    gamma_x = num_gamma(x);
    lgamma_x = num_lgamma(x);

    fmt_print("gamma(2.345)  = {gamma_x:.77n}\nlgamma(2.345) = {lgamma_x:.77n}\n", FMT(gamma_x), FMT(lgamma_x));

    num_destroy(&lgamma_x);
    num_destroy(&gamma_x);
    num_destroy(&x);
    return 0;
}
```

```text
gamma(2.345)  = 1.1992978294153192855268153358879569120923525584905703781289979370034378685904
lgamma(2.345) = 0.18173624337757203797862933229995978550118791690492470651875093221924437275614
```

**Generic numeric arithmetic with `number_t`:**

```c
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"
#include "string-t.h"

int main(void) {
    number_t a = num_create_from_string("2");
    number_t b = num_create_from_string("5/6");
    number_t c = num_add(a, b);
    int bytes = fmt_print("2 + 5/6 = {c}\n", FMT(c));
    num_destroy(&a);
    num_destroy(&b);
    num_destroy(&c);
    return bytes < 0;
}
```

```text
2 + 5/6 = ¹⁷⁄₆
```

For temporary-heavy internal code, `number_t` also supports optional lifetime
scopes. The intended fast pattern is to keep short-lived intermediates inside
the active scope while keeping rolling or returned values as ordinary owned
`number_t` results. See [`docs/number.md`](./docs/number.md) for the scope
and ownership rules.

**Automatic differentiation with `expr_t`:**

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

**Symbolic matrix from a string:**

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "matrix-t.h"

int main(void) {
    mat_bindings_t *bindings = NULL;
    matrix_t *H = mat_from_string_expr(
        "{ (Δ, Ω; Ω, -Δ) | Δ = 1.5; Ω = 0.25 }",
        &bindings);

    fmt_print("{H:pretty_layout}\n", FMT(H));
    mat_bindings_free(bindings);
    mat_free(H);
    return 0;
}
```

```text
{ (
  Δ  Ω
  Ω -Δ
) | Δ = 1.5; Ω = 0.25 }
```

## Modules

| Module | Description | Docs |
|---|---|---|
| `expr_context_t` | Owned assumptions, symbol roles and binding-aware expression snapshots | [`docs/expr_context.md`](./docs/expr_context.md) |
| `datetime_t` | Civil and astronomical date/time utilities | [`docs/datetime.md`](./docs/datetime.md) |
| `timeseries_t` | Datetime-indexed forecasting and time-series analysis | [`docs/timeseries.md`](./docs/timeseries.md) |
| `json_t` | Opaque JSON value tree with string-backed parsing and serialisation | [`docs/json.md`](./docs/json.md) |
| `xml_t` | Native XML trees and streaming input/output with dictionary-backed attributes | [`docs/xml.md`](./docs/xml.md) |
| `http_client_t` | Verified HTTP/HTTPS, bounded streaming, JSON/XML and file transfers | [`docs/http.md`](./docs/http.md) |
| `protobuf_t` | Bounded native Protocol Buffers wire encoding and decoding | [`docs/protobuf.md`](./docs/protobuf.md) |
| `websrv_t` | Synchronous Linux web server, exact routes and JSON/XML responses | [`docs/webserver.md`](./docs/webserver.md) |
| `string_t` | UTF-8-aware dynamic strings | [`docs/string.md`](./docs/string.md) |
| `fmt_t` | Typed brace formatting, spreadsheet cell format masks, native datetimes and mathematical output | [`docs/format.md`](./docs/format.md) |
| `TeX_t` | RPN construction of mathematical notation, matrices and tensors | [`docs/TeX.md`](./docs/TeX.md#rpn-quick-start), [Maxwell example](./docs/TeX.md#maxwells-equations-in-tensor-form) |
| `dictionary_t` | Generic key/value storage with copy/cleanup callbacks | [`docs/dictionary.md`](./docs/dictionary.md) |
| `set_t` | Generic set storage with copy/cleanup callbacks | [`docs/set.md`](./docs/set.md) |
| `array_t` | Generic array storage with copy/cleanup callbacks | [`docs/array.md`](./docs/array.md) |
| `bitset_t` | Dynamic thread-safe bitset | [`docs/bitset.md`](./docs/bitset.md) |
| `lock_t` | Opaque mutex, reader/writer, semaphore and completion-event class cluster | [`docs/lock.md`](./docs/lock.md) |
| `thread_t` | Owned native callback threads with lock-backed completion waits | [`docs/thread.md`](./docs/thread.md) |
| `executor_t` | Bounded native execution, cooperative task control and owned results | [`docs/executor.md`](./docs/executor.md) |
| `diagnostic_t` | Immutable error records, source locations and retained causes | [`docs/diagnostic.md`](./docs/diagnostic.md) |
| `computation_t` | Shared cooperative calculation control and progress reporting | [`docs/computation.md`](./docs/computation.md) |
| `number_t` | Generic numeric value cluster over exact, fixed-precision, and multiprecision backends | [`docs/number.md`](./docs/number.md) |
| `qfloat_t` | Double-double arithmetic, circular function families, and special functions | [`docs/qfloat.md`](./docs/qfloat.md) |
| `quantity_t` | Dimension-checked physical quantities, exact conversion factors and affine temperatures | [`docs/quantity.md`](./docs/quantity.md) |
| `sampler_t` | Bounded curve sampling and independent expression bindings | [`docs/sampler.md`](./docs/sampler.md) |
| `plot_t` | In-memory SVG axes, curves, markers and labels | [`docs/plot.md`](./docs/plot.md) |
| `qcomplex_t` | Double-double complex arithmetic, circular function families, and special functions | [`docs/qcomplex.md`](./docs/qcomplex.md) |
| `matrix_t` | Generic high-precision matrix with numeric and symbolic element types | [`docs/matrix.md`](./docs/matrix.md) |
| `equation_t` | Parsed equations with symbolic isolation and numeric fallback | [`docs/equation.md`](./docs/equation.md) |
| `diffequ_t` | ODE and PDE parsing with rule-based symbolic solving, optional derivations, linearisations and symmetry metadata | [`docs/diffequation.md`](./docs/diffequation.md) |
| `expr_t` | Differentiable expression DAGs with symbolic differentiation and conservative symbolic antiderivatives | [`docs/expression.md`](./docs/expression.md) |
| `almanac_t` | Ephemeris-backed SHA and declination lookups and snapshot queries | [`docs/almanac.md`](./docs/almanac.md) |
| `shoreline_t` | Opaque reader for compressed, spatially indexed land/sea hit-tests | [Shoreline queries](./docs/almanac.md#shoreline-data-and-queries) |
| `jurisdiction_t` | Jurisdiction-aware holiday and working-day queries | [`docs/jurisdiction.md`](./docs/jurisdiction.md) |
| `sqlite_t` | Opaque SQLCipher-backed SQLite storage for encrypted object persistence | [`docs/sqlite.md`](./docs/sqlite.md) |
| `file_t`, `file_info_t`, `file_key_t` | Linux file I/O, metadata, compression, authenticated encryption and SQLCipher transfers | [`docs/file.md`](./docs/file.md) |
| `integrator_t` | Adaptive tanh–sinh / Gauss–Kronrod integration | [`docs/integrator.md`](./docs/integrator.md) |

## Build

```sh
make
```

This produces the full `libmars.a` and `libmars.so` libraries and the numerical runtime
`libmarsnum.a` and `libmarsnum.so.0` libraries in `build/release`, with `libmarsnum.so` as the linker symlink.
Full `libmars.so` reuses that numerical runtime, as does the local Marscalc executable. Use `make marsnum-libs` to build
only the numerical pair, or add `DEBUG=1` for `build/debug` outputs. See
[`docs/building.md`](./docs/building.md#numerical-runtime-libraries) for their scope,
linking requirements and other configuration options.

The optional native GTK 4 calculator, **marscalc**, lives in `tools/mars_calc/`.
Use `make marscalc` to build it and `make calculator-run` to launch
**Mars Desktop Calculator**. See the
[Marscalc guide](docs/marscalc.md) for setup, Infix/RPN entry, precision controls,
skins, persistent Undo/Redo and screenshots. The [design notes](docs/design-notes/desktop-calculator.md)
describe the native implementation.

## Install

Install MARS headers and libraries after building:

```sh
sudo make install
```

To check required development libraries before building or installing:

```sh
make check-deps
```

By default this installs to `/usr/local`, with headers under
`/usr/local/include/mars` and libraries under `/usr/local/lib`. Override
`PREFIX`, `LIBDIR`, `INCLUDEDIR`, or `DESTDIR` for packaged or custom installs.

`make install` installs MARS itself only. It does not install system libraries;
install the requirements above with your system package manager first.

To install the desktop MARS Lab launcher, run:

```sh
make install-mars-lab
```

That setup uses plaintext SQLite when no database key is configured, stores
the resulting configuration in encrypted `mars.db`, located by `mars.json`, and builds the
jurisdiction database at `~/.mars/jurisdiction/mars_jurisdiction_rules.db`.
A non-empty configured key retains encryption without a password prompt.
Removing a key does not convert an existing encrypted file.
MARS supplies no shared WeatherAPI account or key. If you choose to enable
weather lookups, create your own WeatherAPI account; its key is stored in
encrypted `mars.db`. Reinstalling replaces the selected jurisdiction
database and its configuration, preserving unrelated files and saved Lab state.
A lookup sends that key, the selected date and the
observer latitude and longitude from the local server to WeatherAPI.com over
HTTPS; the key is not sent to the browser. MARS does not cache or persist the
weather response, although the date and coordinates remain in private local Lab
state so that its inputs can be restored. Weather information is general and
probabilistic and must not be the sole basis for safety-critical decisions;
consult official meteorological services and authorities. See the
[MARS privacy notice](docs/privacy.md), [WeatherAPI privacy policy](https://www.weatherapi.com/privacy.aspx)
and [WeatherAPI terms](https://www.weatherapi.com/terms.aspx).

## Run Tests

Git LFS is required to retrieve the shared test database and its recorded history.

```sh
make test
```

See [`docs/testing.md`](./docs/testing.md) for details on individual test suites.

## Run Benchmarks

```sh
make -j1 bench-db ARGS='run'
make -j1 bench-db ARGS='update-docs'
make -j1 bench_integrator
make -j1 bench_matrix_expr
make -j1 bench_qfloat_gamma_maths
make -j1 bench_qcomplex_maths
```

See [`docs/building.md`](./docs/building.md) for benchmark and build details.

## Documentation

- [Documentation index](./docs/README.md)
- [MARS Lab](./docs/mars-lab.md)
- [Marscalc](./docs/marscalc.md)
- [Building](./docs/building.md)
- [Testing](./docs/testing.md)
- [Benchmarks](./docs/benchmarks.md)

## Directory Layout

```text
include/     public headers
src/         implementations
tests/       unit tests
docs/        detailed module documentation
README.md    repository landing page
Makefile     build and test entry points
```

Public consumers should include headers from `include/`. Shared implementation
headers under `src/internal/` support communication between MARS subsystems and
tests, and are not intended as stable external API.

## Author

MARS was created and is maintained solely by Rob Parry. His early
interests in mathematics, celestial navigation and programmable calculators
developed into a career spanning applied mathematics, scientific computing,
software engineering, reporting and data analysis.

MARS brings together Rob's long-standing interests in mathematics, navigation,
astronomy and computer programming. See [About the author](docs/about-the-author.md)
for further background.

## Acknowledgements

MARS retains the GNU multiprecision ecosystem for independent numerical reference
tests, comparative benchmarks and the archived numerical implementation:

- [GMP](https://gmplib.org/) provides arbitrary-precision integer and rational
  arithmetic.
- [MPFR](https://www.mpfr.org/) provides correctly rounded multiprecision
  floating-point arithmetic.
- [MPC](https://www.multiprecision.org/mpc/) provides multiprecision complex
  arithmetic.

These projects supplied the numerical foundations of the earlier implementation
and remain valuable accuracy and performance references. The current `number_t`
implementation does not require their development headers or link their runtime
libraries for production arithmetic. System libraries can have their own indirect
dependencies: on the development machine, libcurl's RTMP support pulls in GMP.

The [third-party notices](THIRD_PARTY_NOTICES.md) also acknowledge the storage,
compression, encryption, networking and Unicode libraries, generated-data sources
and separately installed tools. These include the LLVM, Clang and LLD contributors
whose toolchain builds the Lab's C/WebAssembly browser module.

## Licence

MARS is distributed under the [MIT Licence](LICENSE). Required attribution and
licence information for the system libraries, tools and generated data used by
MARS is in [Third-party notices](THIRD_PARTY_NOTICES.md). A machine-readable
SPDX 2.3 dependency inventory is also provided in
[`DEPENDENCIES.spdx`](DEPENDENCIES.spdx). The
[licensing and dependency continuity policy](docs/licensing.md) records the
response to an upstream acquisition, licence change or loss of maintenance.
The [almanac data provenance](docs/almanac-data-provenance.md) identifies the
astronomical sources, transformations, checksums and AstroNav workbook
ownership.
The [compliance status](docs/compliance-status.md) separates automated
repository safeguards from matters that still require a manual legal or release
decision.
