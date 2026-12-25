/**
 * @file legacy_number-t.h
 * @brief Generic numeric value cluster with by-value public handles.
 *
 * Use legacy_number_t as the common scalar type when arithmetic must combine exact values,
 * high-precision real or complex numbers and mathematical or exact physical constants. The API
 * supplies construction, conversion, comparison, arithmetic, mathematical functions
 * and textual presentation across its supported numeric representations. Special-function inverses use explicit
 * monotone real branches and checked complex continuation. Uniform random real construction fills every bit of
 * the current default precision directly, without passing through a fixed-precision representation.
 * Gamma and log gamma include indexed increasing and decreasing positive inverse branches.
 * Selected inverse functions support up to 32768 requested bits; non-real targets follow a checked straight
 * continuation from their real inverse germ. Invalid real domains and unresolved continuation produce NaN.
 * Sexagesimal angle output preserves multiprecision values and rounds carries before displaying degrees,
 * minutes and seconds; the dms brace presentation interprets bare numerical angles as radians.
 * Rational multiples of named π constants retain intrinsic identity through eligible arithmetic, cloning,
 * precision changes and session storage. Trigonometric special cases return existing constants directly;
 * decimal approximations are never inferred to be π, and non-zero offsets use ordinary finite-precision arithmetic.
 * Named MPFR mathematical constants use correctly rounded direct operations or certified outward-rounded
 * composite formulas. Their decimal presentations certify the final rounding from the retained identity,
 * including Catalan's constant G and Apéry's constant ζ(3); ordinary computed values retain their stored precision.
 *
 * Choose this layer for general MARS numerical work and configurable multiprecision.
 * Use qfloat_t or qcomplex_t directly only when their fixed double-double precision
 * is specifically required. Precision and exactness depend on the input
 * representation and the operation, rather than on the public handle's size.
 *
 * `legacy_number_t` is a fixed-size public value type that can represent several
 * numeric backends behind one uniform interface. The current implementation
 * may store exact, fixed-precision, or multiprecision numeric representations
 * internally while keeping one stable public API.
 *
 * Construction is explicit for typed inputs. `legacy_num_create_from_double()` and
 * `legacy_num_create_from_cdouble()` keep double precision; `legacy_num_create_from_qfloat()`
 * and `legacy_num_create_from_qcomplex()` keep double-double precision. String
 * parsing chooses the most suitable representation by syntax:
 *
 * - integer text -> an internal MPZ-backed exact integer
 * - `a/b` fraction text -> an internal MPQ-backed exact rational
 * - decimal / scientific real text -> an internal MPFR-backed real
 * - complex text -> an internal exact or multiprecision complex representation
 *
 * Unless a precision is specified explicitly, multiprecision construction uses
 * the current default precision (`1024` bits initially). Setter functions for
 * inexact values preserve the destination precision policy, while exact
 * setters such as `legacy_num_set_long()` and `legacy_num_set_frac()` replace the destination
 * with exact storage.
 *
 * Ownership model:
 *
 * - functions returning `legacy_number_t` return a live value
 * - callers should call `legacy_num_destroy(&value)` when finished with any such value
 * - passing `legacy_number_t` by value performs a shallow copy only
 * - shallow copies may alias the same heap-backed payload internally
 * - use `legacy_num_clone()` when an independent live copy is required
 * - `string_t *` strings returned by `legacy_num_to_string()` must be released with
 *   `string_free()`
 *
 * For immortal-backed values such as `LEGACY_NUM_PI`, `LEGACY_NUM_E`, and `LEGACY_NUM_HALF`,
 * `legacy_num_destroy(&value)` is safe and may be a no-op.
 *
 * Pure arithmetic helpers never mutate their by-value inputs. Functions that
 * write to an existing `legacy_number_t` take a `legacy_number_t *` destination.
 * Native result-display policies are separate from storage: legacy_num_display_kind() and legacy_num_component_display()
 * expose exact, floating and mixed presentation categories without changing values or allocating copies.
 *
 * Including this header also enables FMT() selection through the module-owned fmt_arg_legacy_number() adapter.
 */

#ifndef MARS_LEGACY_NUMBER_H
#define MARS_LEGACY_NUMBER_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "attributes-t.h"
#include "format-t.h"
#include "qfloat-t.h"
#include "qcomplex-t.h"

typedef struct _string_t string_t;

/**
 * @brief Fixed-size public storage for a generic numeric value.
 *
 * Callers may copy, return, and pass `legacy_number_t` by value. The storage words
 * are public only so the type has a known size; callers must treat them as
 * opaque and must not inspect or modify them directly.
 *
 * Some `legacy_number_t` values may own heap-backed payload internally, so
 * `legacy_num_destroy()` must be used to release resources when a live value is no
 * longer needed.
 */
#define LEGACY_NUMBER_STORAGE_WORDS 5u

typedef struct _legacy_number_t {
    uint64_t storage[LEGACY_NUMBER_STORAGE_WORDS];
} legacy_number_t;

/** @brief Result presentation policy, independent of exactness, storage backend and mathematical value. */
typedef enum _legacy_num_display_t {
    LEGACY_NUM_DISPLAY_INHERIT = 0, /**< Retain the existing policy, or infer it from the native representation. */
    LEGACY_NUM_DISPLAY_EXACT = 1, /**< Preserve integer/fraction presentation; integral results need no decimal point. */
    LEGACY_NUM_DISPLAY_FLOATING = 2, /**< Present a real integral result with a decimal point, such as 1.0. */
    LEGACY_NUM_DISPLAY_DEPENDENT = 3, /**< An operation selects its category from its operands, as with factorial. */
    LEGACY_NUM_DISPLAY_MIXED = 4 /**< Query result for differing complex component display categories. */
} legacy_num_display_t;

/**
 * @brief Inspect a result's native display category without changing its value or storage.
 * @param number Borrowed numeric handle; no allocation or ownership transfer occurs.
 * @return Exact or floating for a scalar or uniform complex value, mixed for differing complex component
 * categories, or LEGACY_NUM_DISPLAY_INHERIT for invalid input. No mathematical value or exactness property changes.
 * A floating mathematical result may retain exact integer or rational storage. This is advisory presentation
 * metadata; comparisons and exactness queries ignore it. Immortal constants are never modified.
 */
legacy_num_display_t legacy_num_display_kind(legacy_number_t number);

/**
 * @brief Inspect one component's advertised presentation category without allocating a numeric copy.
 * @param number Borrowed real or complex value. @param imaginary False for the real component; true for the imaginary.
 * @return LEGACY_NUM_DISPLAY_EXACT or LEGACY_NUM_DISPLAY_FLOATING, or LEGACY_NUM_DISPLAY_INHERIT for invalid input.
 * A real scalar's absent imaginary component is exact zero. Mixed complex values retain independent component
 * categories; a fixed floating mathematical result may advertise floating presentation for both components.
 */
legacy_num_display_t legacy_num_component_display(legacy_number_t number, bool imaginary);

typedef enum legacy_number_primality_t {
    LEGACY_NUMBER_PRIMALITY_UNKNOWN = -1,
    LEGACY_NUMBER_PRIMALITY_COMPOSITE = 0,
    LEGACY_NUMBER_PRIMALITY_PRIME = 1
} legacy_number_primality_t;

typedef struct {
    legacy_number_t prime;
    unsigned long exponent;
} legacy_number_factor_t;

typedef struct {
    size_t count;
    legacy_number_factor_t *items;
} legacy_number_factors_t;

typedef union {
    qfloat_t value;
    uint64_t words[2];
} legacy_number_inline_qfloat_bits_t;

typedef union {
    qcomplex_t value;
    uint64_t words[4];
} legacy_number_inline_qcomplex_bits_t;

/** @brief Return the storage kind tag without validating the numeric value. */
static inline uint32_t legacy_number_inline_kind(legacy_number_t number) { return (uint32_t)number.storage[0]; }

/** @brief Extract the stored double-double value; @p number must use the qfloat backend. */
qfloat_t legacy_number_inline_qfloat(legacy_number_t number);

/** @brief Extract the stored complex value; @p number must use the qcomplex backend. */
qcomplex_t legacy_number_inline_qcomplex(legacy_number_t number);

/** @brief Extract the real component; @p number must use the qcomplex backend. */
qfloat_t legacy_number_inline_qcomplex_real(legacy_number_t number);

/** @brief Extract the imaginary component; @p number must use the qcomplex backend. */
qfloat_t legacy_number_inline_qcomplex_imag(legacy_number_t number);

/** @brief Construct a fixed-precision qfloat value without changing its components. */
legacy_number_t legacy_number_inline_make_qfloat(qfloat_t value);

/** @brief Construct a fixed-precision qcomplex value from its real and imaginary components. */
legacy_number_t legacy_number_inline_make_qcomplex_parts(qfloat_t real, qfloat_t imag);

/** @brief Construct a fixed-precision qcomplex value without changing its components. */
static inline legacy_number_t legacy_number_inline_make_qcomplex(qcomplex_t value) {
    return legacy_number_inline_make_qcomplex_parts(value.re, value.im);
}

/**
 * @brief Opaque temporary lifetime scope for heap-backed `legacy_number_t` results.
 *
 * While a scope is active, newly created heap-backed temporary results are
 * reclaimed automatically by `legacy_num_scope_leave()`, unless they are explicitly
 * detached first. This is meant for temporary-heavy internal code paths that
 * would otherwise create and destroy many short-lived `legacy_number_t` values.
 *
 * The best-performing pattern is usually:
 * - keep short-lived intermediates inside the active scope
 * - keep any rolling or returned value as an ordinary owned `legacy_number_t`
 * - detach only when a scoped result truly needs to survive the scope
 *
 * The type is intentionally opaque; callers should only use the
 * `legacy_num_scope_*` APIs or the `LEGACY_NUM_SCOPE(name)` helper macro.
 */
typedef struct _legacy_num_scope_t legacy_num_scope_t;

/** @name Lifecycle
 * Constructors and pure transforms in this section return a live `legacy_number_t`
 * by value. Call `legacy_num_destroy(&value)` when the returned value is no longer
 * needed.
 *
 * Constructors taking `const ... *` inputs clone or otherwise capture the
 * referenced value into the returned `legacy_number_t`. They do not make the caller
 * responsible for extending the source object's lifetime.
 *
 * Returned values are owning values. Even though `legacy_number_t` itself is passed
 * by value, the returned object may still manage heap-backed internal state.
 * @{
 */
legacy_number_t legacy_num_new(void);
legacy_number_t legacy_num_new_with_prec_bits(size_t precision_bits);

/**
 * @brief Draw a uniformly distributed real number in [0, 1) at the current default precision.
 * @return An owned multiprecision real, selected uniformly from k/2^p for integers 0 <= k < 2^p,
 * where p is legacy_num_get_default_prec_bits(). Zero is included and one is excluded. Returns an invalid value
 * if p is outside MPFR's supported range, the random source cannot be initialised, or payload allocation fails.
 * @note Uses the automatically seeded libsodium random source and fills all p bits directly, without
 * conversion through double or qfloat_t. Release with legacy_num_destroy(), or the active numeric scope.
 * Independent calls follow legacy_number_t's ordinary ownership and default-precision threading rules; do not
 * change the process-wide default precision concurrently with construction. No manual seed is required.
 */
legacy_number_t legacy_num_rand(void);

legacy_number_t legacy_num_create_from_long(long value);
legacy_number_t legacy_num_create_from_frac(long numerator, long denominator);
legacy_number_t legacy_num_create_from_double(double value);
legacy_number_t legacy_num_create_from_cdouble(double _Complex value);
legacy_number_t legacy_num_create_from_qfloat(qfloat_t value);
legacy_number_t legacy_num_create_from_qcomplex(qcomplex_t value);

/**
 * @brief Parses text into the most suitable numeric representation.
 *
 * Accepted forms include:
 *
 * - integers such as `42` or `-7`
 * - rationals of the form `a/b`, such as `5/6`
 * - decimal or scientific real values such as `32.123` or `1e-23`
 * - complex values of the forms `a + bi`, `a - bi`, or `bi`
 *
 * Examples accepted by the current parser:
 *
 * - `1 + i`
 * - `1 - i`
 * - `1e-23 + 2.3e12i`
 * - `1e-23 + (2.3e12)i`
 * - `3i`
 * - `1/2 - 3/2i`
 *
 * Examples not accepted by the current parser:
 *
 * - `1/i`
 *
 * Returns a live `legacy_number_t` by value. On parse failure, returns an invalid
 * `legacy_number_t`.
 */
legacy_number_t legacy_num_create_from_string(const char *text);

/**
 * @brief Parse a number from a string object.
 *
 * This is the string_t-based counterpart to legacy_num_create_from_string(). It
 * accepts the same literal forms while avoiding C-string parsing once callers
 * already hold text as a string_t. The input is borrowed and is not modified.
 *
 * @param text  Number literal to parse. Must not be @c NULL.
 * @return      Live parsed value, or an invalid number on parse failure.
 */
legacy_number_t legacy_num_create_from_text(const string_t *text);

/**
 * @brief Return the canonical text spelling for a recognised shared constant.
 *
 * The returned pointer is process-lifetime static storage owned by the
 * library. It is intended for serialisation layers that need a compact,
 * stable spelling for named constants. Mathematical spellings such as `π`
 * are preferred.
 *
 * @param value  Number to inspect.
 * @return       Canonical spelling, or @c NULL if @p value is not a
 *               recognised shared constant.
 */
const char *legacy_num_constant_name(legacy_number_t value);

/**
 * @brief Parse a recognised shared constant spelling from a string object.
 *
 * Accepts canonical mathematical spellings such as `π`, `γ`, `√2`, and
 * typeable Greek aliases such as `@pi`, `@gamma`, and `@phi`. The `@` prefix
 * is reserved for Greek aliases; non-Greek constants use ordinary names such
 * as `e`, `i`, `inf`, `ln2`, and `sqrt2`.
 * One optional leading `+` is accepted; repeated or combined leading signs are rejected.
 *
 * @param text  Constant spelling to parse.
 * @param out   Receives a live `legacy_number_t` on success. Must not be @c NULL.
 * @return      @c true on success, @c false when @p text is not a recognised
 *              constant spelling.
 * @note The successful output is an owned handle released with legacy_num_destroy(). Failure leaves @p out unchanged.
 */
bool legacy_num_constant_value_text(const string_t *text, legacy_number_t *out);

/**
 * @brief Convenience wrapper for parsing a recognised shared constant.
 *
 * This accepts a C string for user convenience, then delegates to the
 * string_t-based parser.
 *
 * @param text  Constant spelling to parse.
 * @param out   Receives a live `legacy_number_t` on success. Must not be @c NULL.
 * @return      @c true on success, @c false when @p text is not a recognised
 *              constant spelling.
 * @note Accepts the same optional leading `+` as legacy_num_constant_value_text(). The successful output is an owned
 * handle released with legacy_num_destroy(); failure leaves @p out unchanged.
 */
bool legacy_num_constant_value(const char *text, legacy_number_t *out);

/** @name Shared constants
 * Process-lifetime immutable `legacy_number_t` values.
 *
 * These constants may be copied by value:
 *
 * ```c
 * legacy_number_t x = LEGACY_NUM_PI;
 * ```
 *
 * Calling `legacy_num_destroy()` on a local copy is always safe. Callers must not
 * pass the global constant objects themselves by address to mutating APIs.
 * @{
 */

extern const legacy_number_t LEGACY_NUM_ZERO;         /**< exact 0 */
extern const legacy_number_t LEGACY_NUM_ONE;          /**< exact 1 */
extern const legacy_number_t LEGACY_NUM_NEG_ONE;      /**< exact -1 */
extern const legacy_number_t LEGACY_NUM_HALF;         /**< exact ½ */
extern const legacy_number_t LEGACY_NUM_ONE_AND_HALF; /**< exact ³/₂ */
extern const legacy_number_t LEGACY_NUM_ONE_THIRD;    /**< exact ⅓ */
extern const legacy_number_t LEGACY_NUM_QUARTER;      /**< exact ¼ */
extern const legacy_number_t LEGACY_NUM_ONE_SIXTH;    /**< exact ⅙ */
extern const legacy_number_t LEGACY_NUM_ONE_EIGHTH;   /**< exact ⅛ */
extern const legacy_number_t LEGACY_NUM_ONE_TENTH;    /**< exact ¹/₁₀ */
extern const legacy_number_t LEGACY_NUM_TWO;          /**< exact 2 */
extern const legacy_number_t LEGACY_NUM_TEN;          /**< exact 10 */
extern const legacy_number_t LEGACY_NUM_NAN;          /**< NaN */
extern const legacy_number_t LEGACY_NUM_INF;          /**< +∞ */
extern const legacy_number_t LEGACY_NUM_NINF;         /**< -∞ */

/** @name Circular constants
 * Constants built from `pi`.
 * @{
 */
extern const legacy_number_t LEGACY_NUM_PI;       /**< π */
extern const legacy_number_t LEGACY_NUM_2PI;      /**< 2π */
extern const legacy_number_t LEGACY_NUM_PI_2;     /**< π/2 */
extern const legacy_number_t LEGACY_NUM_NEG_PI_2; /**< -π/2 */
extern const legacy_number_t LEGACY_NUM_PI_4;     /**< π/4 */
extern const legacy_number_t LEGACY_NUM_3PI_4;    /**< 3π/4 */
extern const legacy_number_t LEGACY_NUM_PI_6;     /**< π/6 */
extern const legacy_number_t LEGACY_NUM_PI_3;     /**< π/3 */
extern const legacy_number_t LEGACY_NUM_2_PI;     /**< 2/π */
/** @} */

/** @name Exponential and logarithmic constants
 * Constants built from `e` and natural logarithms.
 * @{
 */
extern const legacy_number_t LEGACY_NUM_E;                /**< e */
extern const legacy_number_t LEGACY_NUM_INV_E;            /**< 1/e */
extern const legacy_number_t LEGACY_NUM_NEG_INV_E;        /**< -1/e */
extern const legacy_number_t LEGACY_NUM_LN2;              /**< ln(2) */
extern const legacy_number_t LEGACY_NUM_LN10;             /**< ln(10) */
extern const legacy_number_t LEGACY_NUM_INVLN2;           /**< 1/ln(2) */
extern const legacy_number_t LEGACY_NUM_EULER_MASCHERONI; /**< Euler-Mascheroni γ */
extern const legacy_number_t LEGACY_NUM_PHI;              /**< golden ratio φ */
/** @} */

/**
 * @brief Immortal Catalan constant G, with correctly rounded MPFR materialisation.
 * @details Lazily evaluated at the selected precision; clones share the immortal handle. Use legacy_num_const_prec()
 * for an owned precision snapshot. Releasing a borrowed handle with legacy_num_destroy() is harmless.
 */
extern const legacy_number_t LEGACY_NUM_CATALAN;

/**
 * @brief Immortal Apéry constant ζ(3), with correctly rounded MPFR materialisation.
 * @details Lazily evaluated at the selected precision; clones share the immortal handle. Use legacy_num_const_prec()
 * for an owned precision snapshot. Releasing a borrowed handle with legacy_num_destroy() is harmless.
 */
extern const legacy_number_t LEGACY_NUM_APERY;

/** @name Root and Gaussian-normalisation constants
 * Algebraic roots and common constants from Gaussian / gamma-function formulae.
 * @{
 */
extern const legacy_number_t LEGACY_NUM_SQRT_HALF;            /**< √(1/2) */
extern const legacy_number_t LEGACY_NUM_SQRT2;                /**< √2 */
extern const legacy_number_t LEGACY_NUM_SQRT3;                /**< √3 */
extern const legacy_number_t LEGACY_NUM_SQRT2_OVER_TWO;       /**< √2/2 */
extern const legacy_number_t LEGACY_NUM_SQRT3_OVER_TWO;       /**< √3/2 */
extern const legacy_number_t LEGACY_NUM_SQRT_2PI;             /**< √(2π) */
extern const legacy_number_t LEGACY_NUM_SQRT_PI;              /**< √π */
extern const legacy_number_t LEGACY_NUM_SQRT_PI_OVER_TWO;     /**< √(π/2) */
extern const legacy_number_t LEGACY_NUM_SQRT1ONPI;            /**< 1/√π */
extern const legacy_number_t LEGACY_NUM_2_SQRTPI;             /**< 2/√π */
extern const legacy_number_t LEGACY_NUM_NEG_TWO_OVER_SQRT_PI; /**< -2/√π */
extern const legacy_number_t LEGACY_NUM_INV_SQRT_2PI;         /**< 1/√(2π) */
extern const legacy_number_t LEGACY_NUM_LOG_SQRT_2PI;         /**< log(√(2π)) */
extern const legacy_number_t LEGACY_NUM_LN_2PI;               /**< ln(2π) */
extern const legacy_number_t LEGACY_NUM_PI_SQUARED;           /**< π² */
extern const legacy_number_t LEGACY_NUM_2PI_CUBED;            /**< (2π)³ */
/** @} */

extern const legacy_number_t LEGACY_NUM_I;     /**< i */
extern const legacy_number_t LEGACY_NUM_NEG_I; /**< -i */
/** @} */

/**
 * @brief Returns an owning `legacy_number_t` representing `10^exponent10`.
 *
 * Call `legacy_num_destroy(&value)` when finished with the returned value.
 */
legacy_number_t legacy_num_pow10(int exponent10);

/** @name Exact physical and conventional constants (SI-valued, immortal scalars)
 * These carry no dimensions; use quantity_new() to attach the documented units.
 * legacy_num_destroy() is harmless on copies. legacy_num_const() materialises at the selected
 * precision and rational-size budget without changing these exact definitions.
 * @{
 */
/** @brief Exact speed of light in vacuum, 299792458 m/s. */
extern const legacy_number_t LEGACY_NUM_SPEED_OF_LIGHT;

/** @brief Exact positive elementary charge, 1.602176634 × 10⁻¹⁹ C. */
extern const legacy_number_t LEGACY_NUM_ELEMENTARY_CHARGE;

/** @brief Exact Planck constant, 6.62607015 × 10⁻³⁴ J s. */
extern const legacy_number_t LEGACY_NUM_PLANCK;

/** @brief Exact Boltzmann constant, 1.380649 × 10⁻²³ J/K. */
extern const legacy_number_t LEGACY_NUM_BOLTZMANN;

/** @brief Exact Avogadro constant, 6.02214076 × 10²³ mol⁻¹. */
extern const legacy_number_t LEGACY_NUM_AVOGADRO;

/** @brief Exact conventional standard gravity, 9.80665 m/s²; not local gravity. */
extern const legacy_number_t LEGACY_NUM_STANDARD_GRAVITY;

/** @brief Exact astronomical unit in metres. */
extern const legacy_number_t LEGACY_NUM_ASTRONOMICAL_UNIT;

/** @brief Exact Julian year in seconds (365.25 days). */
extern const legacy_number_t LEGACY_NUM_JULIAN_YEAR;
/** @} */

/**
 * @brief Extract independently owned exact integer numerator and positive denominator.
 *
 * Accepts exact integers and rationals, including immortal constants, without
 * applying the floating-point precision budget. Outputs must be distinct,
 * initialised legacy_number_t objects and are replaced only on success. Inexact,
 * complex or invalid input returns false and leaves both outputs unchanged.
 */
bool legacy_num_get_fraction_parts(legacy_number_t value, legacy_number_t *numerator, legacy_number_t *denominator);

/**
 * @brief Returns an independent live copy of a `legacy_number_t`.
 *
 * Use this when a duplicated value must later be destroyed independently from
 * the original.
 */
legacy_number_t legacy_num_clone(const legacy_number_t number);

/**
 * @brief Materialises a named constant using the current default precision policy.
 *
 * Integers and rationals within the selected rational-size budget remain exact.
 * Larger rational constants are rounded without modifying their immortal definitions.
 * Inexact multiprecision constants such as `LEGACY_NUM_PI` or `LEGACY_NUM_E` are realised at
 * the library's current default working precision.
 */
legacy_number_t legacy_num_const(legacy_number_t constant);

/**
 * @brief Materialises a named constant at an explicit binary precision.
 *
 * This is the direct way to request a multiprecision constant such as `LEGACY_NUM_PI`
 * or `LEGACY_NUM_I` at a specific number of bits. Integers remain exact; rational
 * materialisation uses the requested precision's size budget, not the global one.
 * Inexact multiprecision constants are rebuilt or copied at `precision_bits`.
 * Passing `0` uses the current default working precision instead.
 */
legacy_number_t legacy_num_const_prec(legacy_number_t constant, size_t precision_bits);

/**
 * @brief Materialises a named constant at an explicit decimal-significance target.
 *
 * This behaves like `legacy_num_const_prec()`, but the requested precision is given in
 * significant decimal digits instead of bits. Exact constants remain exact;
 * inexact multiprecision constants are realised at a binary precision large
 * enough to represent at least `significant_digits` decimal digits.
 */
legacy_number_t legacy_num_const_prec_digits(legacy_number_t constant, size_t significant_digits);

/**
 * @brief Releases any owned payload and resets a number to the invalid state.
 *
 * Call this exactly once for each live owning `legacy_number_t` value when it is no
 * longer needed. It is safe to call on an already-cleared value.
 *
 * Because `legacy_number_t` uses shallow by-value copies, callers must avoid destroying
 * multiple aliases of the same underlying payload unless they first made an
 * independent copy with `legacy_num_clone()`.
 */
void legacy_num_destroy(legacy_number_t *number);

/** @brief Release a numeric payload through the generic lifetime dispatcher, as for legacy_num_destroy(). */
void legacy_num_destroy_slow(legacy_number_t *number);
/** @} */

/** @name Temporary scopes
 * Implicit scopes for temporary heap-backed numeric results.
 *
 * Outside any active scope, constructors and arithmetic helpers behave as
 * usual and callers should release returned live values with `legacy_num_destroy()`.
 *
 * Inside an active scope, newly created heap-backed results are reclaimed
 * automatically when the scope is left. Such temporaries must not outlive the
 * scope unless they are detached from it first with `legacy_num_scope_detach()`.
 * Detaching a plain heap-backed scoped value transfers that existing value out
 * of the scope. Detaching an arena-backed scoped value materialises an
 * ordinary owning copy so it can survive scope teardown safely.
 *
 * In hot paths, scopes work best for short-lived intermediates. Rolling state
 * that is updated repeatedly should usually remain an ordinary owned value and
 * be destroyed explicitly when replaced, rather than being repeatedly detached.
 *
 * On compilers that support `__attribute__((cleanup(...)))`, `LEGACY_NUM_SCOPE(name)`
 * declares a local scope handle, enters it immediately, and leaves it
 * automatically on block exit.
 *
 * Scopes are nestable and must be left in last-in, first-out order.
 * @{
 */
legacy_num_scope_t *legacy_num_scope_enter(void);
void legacy_num_scope_leave(legacy_num_scope_t **scope);
bool legacy_num_scope_is_active(void);
legacy_number_t legacy_num_scope_detach(legacy_number_t value);

#define LEGACY_NUM_SCOPE(name) __attribute__((cleanup(legacy_num_scope_leave))) legacy_num_scope_t *name = legacy_num_scope_enter()
/** @} */

/** @name Precision, setup, and conversion
 * Setter functions mutate an existing destination in place.
 *
 * Precision setters affect only backends where precision is meaningful.
 * Exact integer and rational representations may treat such requests as
 * metadata no-ops.
 *
 * All setters in this section return:
 * - `0` on success
 * - `-1` on invalid input or unsupported conversion
 *
 * Getter functions in this section return the requested value directly.
 * For precision getters, a result of `0` means that precision is not
 * meaningful for the current backend.
 * @{
 */

/**
 * @brief Set the global multiprecision working precision and wildcard format-mask display budget.
 * @param precision_bits Non-zero binary significand precision for subsequent numerical work.
 * @return Zero on success, or -1 for zero; failure leaves both defaults unchanged. Acquires no resources.
 * @note Existing values retain their precision. #(*) mask runs read the updated digit budget per render.
 * Coordinate changes with concurrent numerical users; this process-wide setting is not thread-local.
 */
int legacy_num_set_default_prec_bits(size_t precision_bits);

/**
 * @brief Read the global multiprecision working precision in binary significand bits.
 * @return Current non-zero precision; no failure or ownership transfer occurs.
 * @note Coordinate access with concurrent changes to the process-wide numerical default.
 */
size_t legacy_num_get_default_prec_bits(void);

/**
 * @brief Set global working precision and the wildcard mask budget using decimal significant digits.
 * @param significant_digits Non-zero requested decimal precision, converted to sufficient binary precision.
 * @return Zero on success, or -1 for invalid precision; failure leaves defaults unchanged. Acquires no resources.
 * @note Existing values retain their precision. Global #(*) mask counts are read when rendering.
 * Coordinate changes with concurrent numerical users; this process-wide setting is not thread-local.
 */
int legacy_num_set_default_prec_digits(size_t significant_digits);

/**
 * @brief Read the decimal significant-digit budget corresponding to global working precision.
 * @return Binary precision converted to decimal digits using the numerical precision convention.
 * @note Allocates nothing and transfers no ownership; coordinate with concurrent changes to the global default.
 */
size_t legacy_num_get_default_prec_digits(void);

/** Per-value working precision, expressed in bits or decimal digits. */
int legacy_num_set_prec_bits(legacy_number_t *number, size_t precision_bits);
size_t legacy_num_get_prec_bits(const legacy_number_t number);

/**
 * @brief Returns the effective working precision in bits.
 *
 * Unlike `legacy_num_get_prec_bits()`, exact backends return the precision they should
 * participate with when mixed into inexact numeric work.
 */
size_t legacy_num_get_effective_prec_bits(const legacy_number_t number);
int legacy_num_set_prec_digits(legacy_number_t *number, size_t significant_digits);
size_t legacy_num_get_prec_digits(const legacy_number_t number);

/** In-place value replacement helpers. */
int legacy_num_set_long(legacy_number_t *number, long value);
int legacy_num_set_frac(legacy_number_t *number, long numerator, long denominator);
int legacy_num_set_double(legacy_number_t *number, double value);
int legacy_num_set_cdouble(legacy_number_t *number, double _Complex value);
int legacy_num_set_qfloat(legacy_number_t *number, qfloat_t value);
int legacy_num_set_qcomplex(legacy_number_t *number, qcomplex_t value);

/**
 * @brief Replaces a number by parsing the same literal forms as `legacy_num_create_from_string()`.
 *
 * Returns `0` on success and `-1` on invalid input or parse failure.
 */
int legacy_num_set_from_string(legacy_number_t *number, const char *text);

/**
 * @brief Replaces a number by parsing text from a string object.
 *
 * This is the string_t-based counterpart to legacy_num_set_from_string().
 *
 * Returns `0` on success and `-1` on invalid input or parse failure.
 */
int legacy_num_set_from_text(legacy_number_t *number, const string_t *text);

/**
 * @brief Formats a numeric value as a newly allocated string object.
 *
 * Returns a newly allocated string that must be released with `string_free()`.
 */
string_t *legacy_num_to_string(const legacy_number_t number);

/**
 * @brief Format a finite real angle as degrees, minutes and seconds without changing its stored value.
 * @param angle Borrowed real angle; complex values with zero imaginary part are accepted.
 * @param radians True for radian input, false for degree input; output always uses degree symbols.
 * @param decimal_places Maximum fractional second places from 0 to 100000, or -1 for a precision-derived default.
 * @return Owned UTF-8 text released with string_free(), or NULL with errno set for invalid arguments, excessive
 * precision/range or allocation failure. The sign applies to the whole angle; signed zero is retained.
 * @note Rounds total arcseconds before decomposition, carrying into minutes/degrees. Trailing fractional zeros
 * are omitted. Angles are not reduced modulo a turn. Numeric context is restored; use the normal legacy_number_t
 * threading rules. The dms presentation in fmt_print() interprets unqualified numerical input as radians.
 */
string_t *legacy_num_to_dms(legacy_number_t angle, bool radians, int decimal_places);

/**
 * @brief Convert a real numeric value to a machine double.
 * @param number Borrowed value, including complex storage with an exactly zero imaginary component; not modified.
 * @return Rounded double, or NAN for an invalid or non-real input. Values outside the double range may overflow.
 * @note No ownership transfers. The caller retains its input; conversion does not change the default precision.
 */
double legacy_num_to_double(const legacy_number_t number);

/**
 * @brief Convert a real numeric value to a double-double scalar.
 * @param number Borrowed value, including complex storage with an exactly zero imaginary component; not modified.
 * @return Rounded qfloat_t, or QF_NAN for an invalid or non-real input. Values outside its range may overflow.
 * @note No ownership transfers. The caller retains its input; conversion does not change the default precision.
 */
qfloat_t legacy_num_to_qfloat(const legacy_number_t number);
/** @} */

/** @name Formatted output
 * `legacy_number_t` values participate in the library's formatted output helpers.
 *
 * The `%n` conversion prints a pretty human-readable representation.
 * The `%N` conversion prefers scientific notation for floating-point and
 * complex backends and otherwise falls back to the ordinary exact form.
 *
 * Width and precision follow the library's floating formatting rules when the
 * active backend is floating-point or complex. For exact integer and rational
 * backends, floating-style precision specifiers are ignored.
 *
 * Return values follow the corresponding `printf` / `snprintf` conventions.
 * @{
 */

/** @brief `%n` / `%N` formatting helper returning a newly allocated string. */
string_t *legacy_num_vsprintf_text(const char *fmt, va_list ap);

/** @brief `%n` / `%N` formatting helper returning a newly allocated string. */
string_t *legacy_num_sprintf_text(const char *fmt, ...);

/** @brief `%n` / `%N` formatting helpers. `legacy_number_t` arguments are passed by value. */
int legacy_num_vsprintf(char *out, size_t out_size, const char *fmt,
                 va_list ap);                                      /**< caller-provided buffer, `va_list` form */
int legacy_num_sprintf(char *out, size_t out_size, const char *fmt, ...); /**< caller-provided buffer, variadic form */

/**
 * @brief Print native number conversions to standard output using the retained printf-style interface.
 * @param fmt Borrowed format string; number conversions consume borrowed legacy_number_t values.
 * @param ... Arguments matching the format, evaluated once and retained only for this call.
 * @return Written byte count, or -1 on formatting or output failure; no ownership is transferred.
 * @deprecated Use fmt_print() with FMT() bindings; this interface remains available for compatibility.
 */
int legacy_num_printf(const char *fmt, ...) MARS_DEPRECATED("Use fmt_print() with FMT() bindings instead.");
/** @} */

/** @name Queries and comparisons
 * Query helpers inspect the current stored value.
 *
 * Equality is supported across mixed backends through the generic promotion
 * rules. Ordering (`legacy_num_lt`, `legacy_num_le`, `legacy_num_gt`, `legacy_num_ge`, `legacy_num_cmp`) is only
 * meaningful for real values; if either operand is non-real, the relational
 * predicates return `false` and `legacy_num_cmp` returns `0`.
 *
 * These functions do not take ownership of their inputs and never mutate the
 * passed values.
 *
 * Predicate functions return `true` or `false`. Scalar getters return the
 * requested property directly. Comparison functions return either a boolean
 * relation result or, for `legacy_num_cmp(...)`, an integer ordering result.
 * @{
 */
/**
 * @brief Test whether storage retains an exact integer or rational mathematical value.
 * @param number Borrowed numeric value; never changed or retained.
 * @return True for exact integer/fraction storage, including a complex value with two exact components;
 * false for invalid values and any value containing a floating-point component. Display metadata is independent:
 * a floating function may return an exact stored constant with a floating display category.
 */
bool legacy_num_is_exact(const legacy_number_t number);
bool legacy_num_is_real(const legacy_number_t number);
bool legacy_num_is_integer(const legacy_number_t number);
bool legacy_num_is_finite(const legacy_number_t number);
bool legacy_num_is_nan(const legacy_number_t number);
bool legacy_num_is_inf(const legacy_number_t number);
bool legacy_num_is_zero(const legacy_number_t number);
bool legacy_num_is_one(const legacy_number_t number);

short legacy_num_get_sign(const legacy_number_t number);
long legacy_num_get_exponent2(const legacy_number_t number);
size_t legacy_num_get_mantissa_bits(const legacy_number_t number);
bool legacy_num_get_mantissa_u64(const legacy_number_t number, uint64_t *out);
int legacy_num_sign(const legacy_number_t number);

bool legacy_num_eq(const legacy_number_t a, const legacy_number_t b);
bool legacy_num_lt(const legacy_number_t a, const legacy_number_t b);
bool legacy_num_le(const legacy_number_t a, const legacy_number_t b);
bool legacy_num_gt(const legacy_number_t a, const legacy_number_t b);
bool legacy_num_ge(const legacy_number_t a, const legacy_number_t b);
int legacy_num_cmp(const legacy_number_t a, const legacy_number_t b);
/** @} */

/** @name Core arithmetic
 * Every function in this section returns an owning `legacy_number_t` by value. Call
 * `legacy_num_destroy(&result)` when finished with it.
 *
 * Binary operations may promote operands internally to a common backend before
 * evaluating the operation.
 *
 * Input values are passed by value but are treated as borrowed read-only
 * handles. Implementations must not clear or otherwise destroy them.
 * @{
 */
legacy_number_t legacy_num_neg(const legacy_number_t number);
legacy_number_t legacy_num_abs(const legacy_number_t number);
legacy_number_t legacy_num_inv(const legacy_number_t number);
legacy_number_t legacy_num_conj(const legacy_number_t number);
legacy_number_t legacy_num_real_part(const legacy_number_t number);
legacy_number_t legacy_num_imag_part(const legacy_number_t number);
legacy_number_t legacy_num_arg(const legacy_number_t number);

/** @brief Add two values using their existing backend and precision rules. */
legacy_number_t legacy_num_add(const legacy_number_t a, const legacy_number_t b);

/** @brief Subtract two values using their existing backend and precision rules. */
legacy_number_t legacy_num_sub(const legacy_number_t a, const legacy_number_t b);

/** @brief Multiply two values using their existing backend and precision rules. */
legacy_number_t legacy_num_mul(const legacy_number_t a, const legacy_number_t b);

/** @brief Divide two values using their existing backend and precision rules. */
legacy_number_t legacy_num_div(const legacy_number_t a, const legacy_number_t b);

/** @brief Add two values through the generic dispatcher, as for legacy_num_add(). */
legacy_number_t legacy_num_add_slow(const legacy_number_t a, const legacy_number_t b);

/** @brief Subtract two values through the generic dispatcher, as for legacy_num_sub(). */
legacy_number_t legacy_num_sub_slow(const legacy_number_t a, const legacy_number_t b);

/** @brief Multiply two values through the generic dispatcher, as for legacy_num_mul(). */
legacy_number_t legacy_num_mul_slow(const legacy_number_t a, const legacy_number_t b);

/** @brief Divide two values through the generic dispatcher, as for legacy_num_div(). */
legacy_number_t legacy_num_div_slow(const legacy_number_t a, const legacy_number_t b);
legacy_number_t legacy_num_add_long(const legacy_number_t number, long value);
legacy_number_t legacy_num_mul_long(const legacy_number_t number, long value);
legacy_number_t legacy_num_pow(const legacy_number_t base, const legacy_number_t exponent);
legacy_number_t legacy_num_pow_int(const legacy_number_t base, int exponent);
legacy_number_t legacy_num_ldexp(const legacy_number_t number, int exponent2);
/** @} */

/** @name Exact integer and number-theory helpers
 * These helpers accept exact integer `legacy_number_t` inputs. Value-returning
 * helpers return `LEGACY_NUM_NAN` when given unsupported inputs such as fractions,
 * inexact values, negative factorial arguments, or zero moduli.
 * @{
 */
legacy_number_t legacy_num_factorial(unsigned long n);

/**
 * @brief Evaluate the selected inverse of factorial: y >= Gamma(x_min); returns x >= x_min - 1.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_factorialinv(legacy_number_t y);
legacy_number_t legacy_num_fibonacci(unsigned long n);

/**
 * @brief Returns the integer partition count `p(n)` exactly.
 *
 * `p(n)` counts the ways to write non-negative integer `n` as a sum of
 * positive integers, ignoring order. Negative exact integers return `0`;
 * unsupported inputs, including fractions and inexact values, return
 * `LEGACY_NUM_NAN`.
 * @param number Borrowed exact integral argument; never modified or consumed.
 * @return Independently owned exact integer, or NaN for unsupported input, allocation failure,
 * cancellation, deadline/work exhaustion or failure to certify an integer. Release with legacy_num_destroy(&result).
 * Small arguments use Euler's recurrence; larger single values use a Rademacher series with outward-rounded
 * arithmetic and a proved tail bound. Precision is chosen for certification, independently of display precision.
 * Both algorithms cooperate with the current computation_t; cancellation never publishes a partial count.
 * Independent calls retain no shared table and do not change the caller's numerical precision.
 */
legacy_number_t legacy_num_partition(const legacy_number_t number);
legacy_number_t legacy_num_isqrt(const legacy_number_t number);

legacy_number_t legacy_num_gcd(const legacy_number_t a, const legacy_number_t b);
legacy_number_t legacy_num_lcm(const legacy_number_t a, const legacy_number_t b);
legacy_number_t legacy_num_mod(const legacy_number_t number, const legacy_number_t modulus);
int legacy_num_divmod(const legacy_number_t number, const legacy_number_t divisor, legacy_number_t *quotient, legacy_number_t *remainder);
int legacy_num_gcdext(const legacy_number_t a, const legacy_number_t b, legacy_number_t *gcd_out, legacy_number_t *x_out, legacy_number_t *y_out);

/**
 * @brief Compute exact modular exponentiation without constructing the unreduced power.
 * @param[in] base Borrowed exact integer base; not changed or consumed.
 * @param[in] exponent Borrowed non-negative exact integer exponent; not changed or consumed.
 * @param[in] modulus Borrowed positive exact integer modulus; not changed or consumed.
 * @return Owned exact integer residue, released with legacy_num_destroy(), or LEGACY_NUM_NAN for invalid inputs or allocation
 * failure. Arbitrary-width integers are retained without conversion to floating point; modulus one returns zero.
 * Evaluation uses the calling thread's number scope and does not modify global precision.
 */
legacy_number_t legacy_num_powmod(const legacy_number_t base, const legacy_number_t exponent, const legacy_number_t modulus);
legacy_number_t legacy_num_modinv(const legacy_number_t number, const legacy_number_t modulus);

bool legacy_num_is_prime(const legacy_number_t number);
legacy_number_primality_t legacy_num_prove_prime(const legacy_number_t number);
legacy_number_t legacy_num_next_prime(const legacy_number_t number);
legacy_number_t legacy_num_prev_prime(const legacy_number_t number);

/**
 * @brief Factorise a positive exact integer, honouring the current computation control.
 * @param[in] number Borrowed exact integer; its value is not changed or consumed.
 * @return Owned complete factorisation, released with legacy_num_factors_free(), or NULL for invalid input,
 * allocation failure, cancellation, an exhausted work budget or a deadline. One returns an empty factor list.
 * No partial factorisation is returned. Uncontrolled calls have no fixed work or operand bit-length limit;
 * runtime depends on the prime factors. A scoped computation_run() can bound trial division and factor removal.
 */
legacy_number_factors_t *legacy_num_factors(const legacy_number_t number);

/**
 * @brief Release a factorisation and every independently owned prime value it contains.
 * @param[in] factors Owned factorisation to consume; NULL is accepted. Do not use its items afterwards.
 */
void legacy_num_factors_free(legacy_number_factors_t *factors);

size_t legacy_num_bit_length(const legacy_number_t number);
bool legacy_num_test_bit(const legacy_number_t number, size_t bit_index);
legacy_number_t legacy_num_set_bit(const legacy_number_t number, size_t bit_index);
legacy_number_t legacy_num_clear_bit(const legacy_number_t number, size_t bit_index);
legacy_number_t legacy_num_bit_not(const legacy_number_t number);
legacy_number_t legacy_num_bit_and(const legacy_number_t a, const legacy_number_t b);
legacy_number_t legacy_num_bit_or(const legacy_number_t a, const legacy_number_t b);
legacy_number_t legacy_num_bit_xor(const legacy_number_t a, const legacy_number_t b);
legacy_number_t legacy_num_shl(const legacy_number_t number, long bits);
legacy_number_t legacy_num_shr(const legacy_number_t number, long bits);
/** @} */

/** @name Elementary functions
 * Functions returning `legacy_number_t` in this section return an owning value by
 * value. Call `legacy_num_destroy(&result)` when finished with it.
 *
 * If a backend does not support an operation natively, the implementation may
 * promote to a richer floating or complex backend first.
 * @{
 */
legacy_number_t legacy_num_exp(const legacy_number_t number);
legacy_number_t legacy_num_log(const legacy_number_t number);

/**
 * @brief Return the principal natural logarithm of @p number.
 *
 * This is a shorthand for legacy_num_log().
 *
 * @param number Input value.
 * @return The same owning value as legacy_num_log(number).
 */
legacy_number_t legacy_num_ln(const legacy_number_t number);
legacy_number_t legacy_num_log10(const legacy_number_t number);

/**
 * @brief Return the principal common logarithm of @p number.
 *
 * This is a shorthand for legacy_num_log10().
 *
 * @param number Input value.
 * @return The same owning value as legacy_num_log10(number).
 */
legacy_number_t legacy_num_lg(const legacy_number_t number);
legacy_number_t legacy_num_sqrt(const legacy_number_t number);

/**
 * @brief Return the single principal cube root of @p number.
 *
 * Negative real inputs are promoted to the complex domain.
 */
legacy_number_t legacy_num_cubrt(const legacy_number_t number);

/**
 * @brief Return the single principal root of @p number with integer order @p order.
 *
 * The order must be a real integer greater than one. Negative real radicands
 * are promoted to the complex domain.
 */
legacy_number_t legacy_num_root(const legacy_number_t number, const legacy_number_t order);

/** @brief Return the square, preserving exact integer and rational arithmetic within the precision budget. */
legacy_number_t legacy_num_sqr(const legacy_number_t number);
legacy_number_t legacy_num_floor(const legacy_number_t number);

/** @brief Round to the nearest integer, with exact halves away from zero; round complex components separately. */
legacy_number_t legacy_num_round(const legacy_number_t number);

/** Round to n decimal places (negative n rounds to powers of ten), with halves away from zero. */
legacy_number_t legacy_num_roundn(const legacy_number_t number, int n);

/** Round each real or complex component to n significant decimal digits; zero digits returns NaN. */
legacy_number_t legacy_num_rounds(const legacy_number_t number, unsigned int n);

legacy_number_t legacy_num_ceil(const legacy_number_t number);

/**
 * @brief Return the real sign or finite complex direction without reducing the input's numeric precision.
 * @param argument Borrowed real or complex input, left unchanged.
 * @return An owning argument/abs(argument) for finite nonzero complex inputs, or an exact -1, zero or +1
 * for real inputs, including signed infinities. Either signed zero gives exact zero. NaN inputs and
 * non-real infinities return NaN. Release the result with legacy_num_destroy(). Intermediate scaling avoids overflow.
 */
legacy_number_t legacy_num_sgn(legacy_number_t argument);

/** @brief Unit step, with value one half at zero; non-real inputs are undefined. */
legacy_number_t legacy_num_step(legacy_number_t argument);

/** @brief Unit-width rectangular pulse, with half-height endpoints. */
legacy_number_t legacy_num_rect(legacy_number_t argument);

/** @brief Unit-height triangular pulse supported on the interval [-1, 1]. */
legacy_number_t legacy_num_tri(legacy_number_t argument);

/** @brief Even unit-radius aperture profile, with half-height endpoints. */
legacy_number_t legacy_num_circ(legacy_number_t argument);

/** @brief Normalised sinc sin(pi*x)/(pi*x), continued by one at zero. */
legacy_number_t legacy_num_sinc(legacy_number_t argument);

/**
 * @brief Evaluate the selected inverse of sinc: 0 <= y <= 1; returns x in [0, 1] for sin(pi*x)/(pi*x).
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_invsinc(legacy_number_t y);
legacy_number_t legacy_num_mul_pow10(const legacy_number_t number, int exponent10);
legacy_number_t legacy_num_hypot(const legacy_number_t a, const legacy_number_t b);

/**
 * @brief Computes `sin(x)` and `cos(x)` into caller-provided outputs.
 *
 * `sin_out` and `cos_out` must point to fresh or already-cleared `legacy_number_t`
 * objects, such as values returned by `legacy_num_new()`. This function does not
 * release any existing live contents in those outputs; callers remain
 * responsible for clearing them first if needed.
 */
int legacy_num_sincos(const legacy_number_t x, legacy_number_t *sin_out, legacy_number_t *cos_out);
legacy_number_t legacy_num_sin(const legacy_number_t number);
legacy_number_t legacy_num_cos(const legacy_number_t number);
legacy_number_t legacy_num_tan(const legacy_number_t number);
legacy_number_t legacy_num_sec(const legacy_number_t number);
legacy_number_t legacy_num_cosec(const legacy_number_t number);
legacy_number_t legacy_num_cot(const legacy_number_t number);
legacy_number_t legacy_num_versin(const legacy_number_t number);
legacy_number_t legacy_num_vercos(const legacy_number_t number);
legacy_number_t legacy_num_coversin(const legacy_number_t number);
legacy_number_t legacy_num_covercos(const legacy_number_t number);
legacy_number_t legacy_num_haversin(const legacy_number_t number);
legacy_number_t legacy_num_havercos(const legacy_number_t number);
legacy_number_t legacy_num_hacoversin(const legacy_number_t number);
legacy_number_t legacy_num_hacovercos(const legacy_number_t number);
legacy_number_t legacy_num_atan(const legacy_number_t number);
legacy_number_t legacy_num_atan2(const legacy_number_t y, const legacy_number_t x);
legacy_number_t legacy_num_asin(const legacy_number_t number);
legacy_number_t legacy_num_acos(const legacy_number_t number);
legacy_number_t legacy_num_asec(const legacy_number_t number);
legacy_number_t legacy_num_acosec(const legacy_number_t number);
legacy_number_t legacy_num_acot(const legacy_number_t number);
legacy_number_t legacy_num_arcversin(const legacy_number_t number);
legacy_number_t legacy_num_arcvercos(const legacy_number_t number);
legacy_number_t legacy_num_arccoversin(const legacy_number_t number);
legacy_number_t legacy_num_arccovercos(const legacy_number_t number);
legacy_number_t legacy_num_archaversin(const legacy_number_t number);
legacy_number_t legacy_num_archavercos(const legacy_number_t number);
legacy_number_t legacy_num_archacoversin(const legacy_number_t number);
legacy_number_t legacy_num_archacovercos(const legacy_number_t number);
legacy_number_t legacy_num_sinh(const legacy_number_t number);
legacy_number_t legacy_num_cosh(const legacy_number_t number);

/**
 * @brief Computes `sinh(x)` and `cosh(x)` into caller-provided outputs.
 *
 * `sinh_out` and `cosh_out` must point to fresh or already-cleared `legacy_number_t`
 * objects, such as values returned by `legacy_num_new()`. This function does not
 * release any existing live contents in those outputs; callers remain
 * responsible for destroying them first if needed.
 */
int legacy_num_sinhcosh(const legacy_number_t x, legacy_number_t *sinh_out, legacy_number_t *cosh_out);
legacy_number_t legacy_num_tanh(const legacy_number_t number);
legacy_number_t legacy_num_sech(const legacy_number_t number);
legacy_number_t legacy_num_cosech(const legacy_number_t number);
legacy_number_t legacy_num_coth(const legacy_number_t number);
legacy_number_t legacy_num_asinh(const legacy_number_t number);
legacy_number_t legacy_num_acosh(const legacy_number_t number);
legacy_number_t legacy_num_atanh(const legacy_number_t number);
legacy_number_t legacy_num_asech(const legacy_number_t number);
legacy_number_t legacy_num_acosech(const legacy_number_t number);
legacy_number_t legacy_num_acoth(const legacy_number_t number);
/** @} */

/** @name Special functions
 * Every function in this section returns an owning `legacy_number_t` by value. Call
 * `legacy_num_destroy(&result)` when finished with it.
 *
 * Special functions typically promote to the richest available backend needed
 * to evaluate the requested function.
 * @{
 */
legacy_number_t legacy_num_gamma(const legacy_number_t number);
legacy_number_t legacy_num_lgamma(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of lgamma: y >= log Gamma(x_min); returns x >= x_min, where digamma(x_min) = 0.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_lgammainv(legacy_number_t y);

/**
 * @brief Invert log gamma on its decreasing positive branch, returning 0 < x <= x_min.
 * @param y Borrowed target value; real y must be at least log Gamma(x_min).
 * @return Owned result; release with legacy_num_destroy(). NaN denotes a domain, convergence, work-limit or cancellation failure.
 * The selected real branch defines the complex continuation; the input and global precision are unchanged.
 */
legacy_number_t legacy_num_lgammainv_m1(legacy_number_t y);

legacy_number_t legacy_num_digamma(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of digamma: all finite real y; returns x > 0.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_digammainv(legacy_number_t y);

/**
 * @brief Evaluate the q-digamma function using the widest participating backend.
 *
 * @param q Scalar base.
 * @param z Scalar argument.
 * @return An owning number containing @f$\psi_q(z)@f$, or NaN outside the implemented domain.
 */
legacy_number_t legacy_number_qdigamma(const legacy_number_t q, const legacy_number_t z);

/**
 * @brief Evaluate the q-digamma function.
 *
 * This is the conventional @c legacy_num_ alias of legacy_number_qdigamma().
 *
 * @param q Scalar base.
 * @param z Scalar argument.
 * @return An owning number containing @f$\psi_q(z)@f$, or NaN outside the implemented domain.
 */
legacy_number_t legacy_num_qdigamma(const legacy_number_t q, const legacy_number_t z);

/**
 * @brief Evaluate MARS's explicitly defined generalised Lambert sum, lambert_S.
 * @param a Borrowed polylogarithm multiplier.
 * @param q Borrowed non-zero base; powers use its principal logarithm.
 * @param z Borrowed initial coordinate.
 * @param weight Borrowed integer polynomial weight in [0,64].
 * @param order Borrowed integer polylogarithm order in [-32,32].
 * @param count Borrowed integer term count in [0,100000], or positive infinity.
 * @return Owned sum of (n+z)^weight Li_order(a q^(n+z)), starting at n=0. Infinite sections require
 * |q|<1. Invalid inputs, poles, exhausted work or non-convergence return NaN. Release with legacy_num_destroy(),
 * or use an enclosing LEGACY_NUM_SCOPE. The parameter convention is a MARS definition, not a standard named
 * special function. Inputs are unchanged; scratch storage and temporary precision are thread-local.
 */
legacy_number_t legacy_num_lambert_S(legacy_number_t a, legacy_number_t q, legacy_number_t z, legacy_number_t weight, legacy_number_t order, legacy_number_t count);

/**
 * @brief Evaluate trigamma with guarded multiprecision real and complex asymptotics.
 * @param number Argument, retained by the caller; non-positive integers are poles.
 * @return Owning first polygamma, or NaN at a pole or on exhausted convergence guards.
 * Release with legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE. The input is not consumed or modified.
 */
legacy_number_t legacy_num_trigamma(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of trigamma: y > 0; returns x > 0.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_trigammainv(legacy_number_t y);
/**
 * @brief Evaluate the second polygamma with guarded multiprecision real and complex asymptotics.
 * @param number Argument, retained by the caller; non-positive integers are poles.
 * @return Owning second polygamma, or NaN at a pole or on exhausted convergence guards.
 * Release with legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE. The input is not consumed or modified.
 */
legacy_number_t legacy_num_tetragamma(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of tetragamma: y < 0; returns x > 0.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_tetragammainv(legacy_number_t y);
/**
 * @brief Evaluate an integral-order derivative of digamma without narrowing multiprecision operands.
 * @param order Derivative order, with zero denoting digamma.
 * @param number Argument, retained by the caller; non-positive integers are poles.
 * @return Owning polygamma value, or NaN at a pole or on exhausted convergence guards.
 * Release with legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE. The input is not consumed or modified.
 */
legacy_number_t legacy_num_polygamma(unsigned int order, const legacy_number_t number);

/**
 * @brief Evaluate the analytically continued Riemann zeta function.
 *
 * @param number Real or complex argument; 1 is the simple pole.
 * @return An owning number containing ζ(number).
 */
legacy_number_t legacy_num_zeta(const legacy_number_t number);

/**
 * @brief Evaluate the real inverse of zeta, falling back to the first upper non-real preimage.
 * @param y Borrowed target. Real y > 1 selects the real exponent > 1; finite real y <= 1 selects
 * legacy_num_zetainvn(y, 1). Non-real targets retain the continuation of the existing real inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_zetainv(legacy_number_t y);

/**
 * @brief Select a non-real Riemann-zeta preimage by its imaginary height at the supplied target.
 * @param y Borrowed finite real or complex target, unchanged and not consumed.
 * @param n Borrowed non-zero real integer. Positive indices count upper-half-plane solutions in
 * increasing imaginary part; negative indices count lower solutions in increasing absolute height.
 * @return Owned complex s with Re(s) > 0 and zeta(s) = y, at y's effective precision; release with
 * legacy_num_destroy() or LEGACY_NUM_SCOPE. The index does not raise the target precision. Real solutions and
 * trivial preimages with Re(s) <= 0 are excluded. Indices exceeding 512, heights exceeding 512,
 * unresolved boundary roots or height ties, failed convergence and cancellation return NaN rather
 * than a guessed ordinal. Scratch storage is call-local; shared mathematical coefficients are thread-safe.
 */
legacy_number_t legacy_num_zetainvn(legacy_number_t y, legacy_number_t n);

/**
 * @brief Evaluate Riemann zeta and its first derivative together.
 * @param number Borrowed real or complex exponent; its backend and precision are preserved.
 * @param[out] derivative Pointer receiving an independently owning derivative; its previous contents
 * are not released. Must not point to the caller's input handle.
 * @return Owning zeta value. Both outputs become NaN for invalid input or exhausted convergence guards.
 * A NULL derivative pointer requests only the value. MPFR and MPC evaluations share their finite sum and
 * Euler–Maclaurin recurrence; other backends retain their ordinary kernels. Release both outputs with
 * legacy_num_destroy(), or use LEGACY_NUM_SCOPE. Shared bounded coefficient caches are thread-safe.
 */
legacy_number_t legacy_num_zeta_pair(const legacy_number_t number, legacy_number_t *derivative);

/**
 * @brief Evaluate the analytically continued Hurwitz zeta function.
 *
 * @param s Real or complex exponent argument; 1 is the simple pole.
 * @param a Real or complex shift argument on the principal branch.
 * @return An owning number containing ζ(s, a).
 */
legacy_number_t legacy_num_zetah(const legacy_number_t s, const legacy_number_t a);

/**
 * @brief Recover the positive shift a in Hurwitz zeta on its positive real monotone branch.
 * @param[in] y Positive target value, borrowed and unchanged.
 * @param s Fixed real exponent greater than 1; borrowed and unchanged.
 * @return Owned scalar; release with legacy_num_destroy(). NaN denotes invalid arguments, stopped work or failed convergence.
 */
legacy_number_t legacy_num_invzetah_a(legacy_number_t y, legacy_number_t s);

/**
 * @brief Recover the exponent s > 1 in Hurwitz zeta on its positive real monotone branch.
 * @param[in] y Target value; positive, and greater than 1 when the fixed shift is 1.
 * @param a Fixed real shift at least 1; borrowed and unchanged.
 * @return Owned scalar; release with legacy_num_destroy(). NaN denotes invalid arguments, stopped work or failed convergence.
 */
legacy_number_t legacy_num_invzetah_s(legacy_number_t y, legacy_number_t a);

/** Compute the Lerch transcendent Phi(z,s,a), preserving the numeric backend. */
legacy_number_t legacy_number_lerch_phi(const legacy_number_t z, const legacy_number_t s, const legacy_number_t a);

/** Compatibility spelling following the existing legacy_num_* arithmetic API. */
legacy_number_t legacy_num_lerch_phi(const legacy_number_t z, const legacy_number_t s, const legacy_number_t a);

/**
 * @brief Evaluate the first Hurwitz zeta derivative with respect to its exponent.
 *
 * @param s Real or complex exponent argument; 1 is the double pole of the derivative.
 * @param a Real or complex shift argument on the principal branch.
 * @return An owning number containing ∂ζ(s, a)/∂s.
 */
legacy_number_t legacy_num_zatahp(const legacy_number_t s, const legacy_number_t a);

/**
 * @brief Evaluate the first derivative of the Riemann zeta function.
 *
 * @param number Real or complex argument; 1 is the double pole of the derivative.
 * @return An owning number containing ζ′(number).
 */
legacy_number_t legacy_num_zetap(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of zetap: y < 0; returns x > 1.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_zetapinv(legacy_number_t y);
legacy_number_t legacy_num_dilog(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of dilog: y <= pi^2/6; returns x <= 1.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_diloginv(legacy_number_t y);

/**
 * @brief Evaluate the integer-order Clausen function at the number's native precision.
 *
 * For real angles, even orders use the sine Fourier series and odd orders the cosine series,
 * with Cl₁(theta) = -log(2 |sin(theta/2)|); evaluation remains entirely real.
 * For nonreal angles the principal polylogarithm difference (even order) or sum (odd order)
 * defines the holomorphic branch described by qc_clausen(). Nonreal points on Re z = 2kπ
 * are excluded. For order >= 2 the derivative is (-1)^order Cl_(order-1).
 * The C API requires an explicit order; legacy_num_clausen2(theta) selects order two.
 * In expression input, clausen(theta) aliases clausen2(theta); use Cl(n,theta) for an explicit order.
 *
 * @param order Positive integer order.
 * @param theta Real or complex angle in radians.
 * @return An owning number containing Cl_order(theta), or NaN outside the domain; release with legacy_num_destroy().
 */
legacy_number_t legacy_num_clausen(unsigned long order, const legacy_number_t theta);

/**
 * @brief Evaluate Cl₂ with the real or holomorphic semantics of legacy_num_clausen().
 *
 * Equivalent to legacy_num_clausen(2, theta). Both clausen(theta) and clausen2(theta)
 * select this order in expression input; the general family is written Cl(n,theta).
 * @param theta Real or complex angle in radians.
 * @return An owning number containing Cl₂(theta), or NaN outside the domain; release with legacy_num_destroy().
 */
legacy_number_t legacy_num_clausen2(const legacy_number_t theta);

/**
 * @brief Evaluate the selected inverse of clausen2: 0 <= y <= Cl2(pi/3); returns x in [0, pi/3].
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_clausen2inv(legacy_number_t y);

/**
 * @brief Evaluate the order-one polylogarithm Li₁(z).
 *
 * @param number Real or complex argument on the principal branch.
 * @return An owning number containing Li₁(number).
 */
legacy_number_t legacy_num_polylog1(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of polylog1: all finite real y; returns x < 1.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_polylog1inv(legacy_number_t y);
legacy_number_t legacy_num_polylog(const legacy_number_t order, const legacy_number_t number);

/**
 * @brief Evaluate the harmonic polynomial @f$H_n(z)=\sum_{k=1}^{n}z^k/k@f$.
 *
 * @param degree Non-negative integer degree.
 * @param argument Real or complex argument.
 * @return An owning number containing the finite logarithmic sum, or NaN for an invalid degree.
 */
legacy_number_t legacy_num_harmonic_poly(const legacy_number_t degree, const legacy_number_t argument);

/**
 * @brief Evaluate the first-kind Chebyshev polynomial @f$T_n(z)@f$ by its three-term recurrence.
 * @param[in] degree Borrowed real integer degree between zero and INT_MAX; never consumed.
 * @param[in] argument Borrowed real or complex argument; never consumed.
 * @return Owned polynomial value, or NaN for an invalid degree. Release with legacy_num_destroy() or a numeric scope.
 * Arithmetic follows the active numeric precision and preserves exact values where the number backend permits.
 */
legacy_number_t legacy_num_chebyshev_Tn(legacy_number_t degree, legacy_number_t argument);

/**
 * @brief Evaluate the second-kind Chebyshev polynomial @f$U_n(z)@f$ by its three-term recurrence.
 * @param[in] degree Borrowed real integer degree between zero and INT_MAX; never consumed.
 * @param[in] argument Borrowed real or complex argument; never consumed.
 * @return Owned polynomial value, or NaN for an invalid degree. Release with legacy_num_destroy() or a numeric scope.
 * Arithmetic follows the active numeric precision and preserves exact values where the number backend permits.
 */
legacy_number_t legacy_num_chebyshev_Un(legacy_number_t degree, legacy_number_t argument);

/**
 * @brief Evaluate the physicists' Hermite polynomial @f$H_n(z)@f$, with @f$H_1(z)=2z@f$.
 * @param[in] degree Borrowed real integer degree between zero and INT_MAX; never consumed.
 * @param[in] argument Borrowed real or complex argument; never consumed.
 * @return Owned polynomial value, or NaN for an invalid degree. Release with legacy_num_destroy() or a numeric scope.
 * Arithmetic follows the active numeric precision and preserves exact values where the number backend permits.
 */
legacy_number_t legacy_num_hermite_Hn(legacy_number_t degree, legacy_number_t argument);

/**
 * @brief Evaluate Appell F1 using a total-degree recurrence for multiprecision real and complex operands.
 * @param a First upper parameter, retained by the caller.
 * @param b1 Upper parameter paired with x, retained by the caller.
 * @param b2 Upper parameter paired with y, retained by the caller.
 * @param c Lower parameter, retained by the caller; denominator poles are unsupported.
 * @param x First argument, retained by the caller; the convergent series requires |x| < 0.95.
 * @param y Second argument, retained by the caller; the convergent series requires |y| < 0.95.
 * @return Owning result at the participating precision; NaN on a pole, unsupported range or exhausted guard.
 * Release with legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE. No input is consumed or modified.
 */
legacy_number_t legacy_num_appell_F1(const legacy_number_t a, const legacy_number_t b1, const legacy_number_t b2, const legacy_number_t c, const legacy_number_t x,
                       const legacy_number_t y);

/**
 * @brief Evaluate Appell F₂(a; b1, b2; c1, c2; x, y).
 * @details Uses the defining series for |x| + |y| < 1; finite terminating numerator polynomials
 * are also supported outside that region. Denominator poles, exhausted numerical budgets and unsupported
 * analytic continuation return NaN. Independent calls are thread-safe.
 * @param[in] a Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] b1 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] b2 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] c1 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] c2 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] x Borrowed series variable, passed by value and never modified.
 * @param[in] y Borrowed series variable, passed by value and never modified.
 * @return Owned numerical result; release with legacy_num_destroy(), or use a LEGACY_NUM_SCOPE.
 */
legacy_number_t legacy_num_appell_F2(legacy_number_t a, legacy_number_t b1, legacy_number_t b2, legacy_number_t c1, legacy_number_t c2, legacy_number_t x, legacy_number_t y);

/**
 * @brief Evaluate Appell F₃(a1, a2; b1, b2; c; x, y).
 * @details Uses the defining series for max(|x|, |y|) < 1; finite terminating numerator polynomials
 * are also supported outside that region. Denominator poles, exhausted numerical budgets and unsupported
 * analytic continuation return NaN. Independent calls are thread-safe.
 * @param[in] a1 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] a2 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] b1 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] b2 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] c Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] x Borrowed series variable, passed by value and never modified.
 * @param[in] y Borrowed series variable, passed by value and never modified.
 * @return Owned numerical result; release with legacy_num_destroy(), or use a LEGACY_NUM_SCOPE.
 */
legacy_number_t legacy_num_appell_F3(legacy_number_t a1, legacy_number_t a2, legacy_number_t b1, legacy_number_t b2, legacy_number_t c, legacy_number_t x, legacy_number_t y);

/**
 * @brief Evaluate Appell F₄(a, b; c1, c2; x, y).
 * @details Uses the defining series for sqrt(|x|) + sqrt(|y|) < 1; finite terminating numerator polynomials
 * are also supported outside that region. Denominator poles, exhausted numerical budgets and unsupported
 * analytic continuation return NaN. Independent calls are thread-safe.
 * @param[in] a Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] b Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] c1 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] c2 Borrowed hypergeometric parameter, passed by value and never modified.
 * @param[in] x Borrowed series variable, passed by value and never modified.
 * @param[in] y Borrowed series variable, passed by value and never modified.
 * @return Owned numerical result; release with legacy_num_destroy(), or use a LEGACY_NUM_SCOPE.
 */
legacy_number_t legacy_num_appell_F4(legacy_number_t a, legacy_number_t b, legacy_number_t c1, legacy_number_t c2, legacy_number_t x, legacy_number_t y);

/**
 * @brief Evaluate the Lauricella F_D series at the participating numeric precision.
 * @param[in] a Borrowed common upper parameter; not consumed.
 * @param[in] b Borrowed array of variable_count upper parameters; valid during the call.
 * @param[in] c Borrowed lower parameter; denominator poles are unsupported.
 * @param[in] x Borrowed array of variable_count arguments in the supported convergence region.
 * @param[in] variable_count Number of entries in each array.
 * @return Owned result, or NaN for invalid parameters or failed convergence; release with legacy_num_destroy().
 * Inputs are neither retained nor modified; callers must observe the number module's threading rules.
 */
legacy_number_t legacy_num_lauricella_F(const legacy_number_t a, const legacy_number_t *b, const legacy_number_t c, const legacy_number_t *x,
                          size_t variable_count);
legacy_number_t legacy_num_hypergeometric_pFq(const legacy_number_t *upper, size_t upper_count, const legacy_number_t *lower, size_t lower_count,
                                const legacy_number_t argument);
legacy_number_t legacy_num_legendre_chi(const legacy_number_t order, const legacy_number_t number);
/**
 * @brief Evaluate principal Bessel J for real or complex orders and arguments.
 * @param order Cylinder order, retained by the caller.
 * @param argument Cylinder argument, retained by the caller; the negative real axis uses the upper-bank value.
 * @return Owning result at the participating precision; NaN for undefined limits or exhausted numerical guards.
 * Complex series inputs above magnitude 1000 and work above 65536 bits are unsupported. Release with
 * legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE. Inputs are not consumed or modified.
 */
legacy_number_t legacy_num_bessel_J(const legacy_number_t order, const legacy_number_t argument);

/**
 * @brief Evaluate principal modified Bessel K for real or complex orders and arguments.
 * @param order Borrowed cylinder order; not modified or retained after the call.
 * @param argument Borrowed cylinder argument; not modified or retained after the call.
 * @return Owning result at the widest input precision, or NaN for zero arguments, non-finite inputs or
 * unsupported numerical ranges. Release with legacy_num_destroy(); an enclosing LEGACY_NUM_SCOPE reclaims ordinary
 * temporary results automatically. Use legacy_num_scope_detach() to retain a result beyond that scope.
 */
legacy_number_t legacy_num_bessel_K(const legacy_number_t order, const legacy_number_t argument);

/**
 * @brief Evaluate principal modified Bessel I, returning an owning number at the widest input precision.
 *
 * Supports real and complex orders and arguments, including I_0 and I_-n = I_n for integral n.
 * The negative real axis takes the upper-bank value. Input magnitudes above 1000, undefined zero limits,
 * work precision above 65536 bits and exhausted numerical guards return NaN. See docs/number.md.
 */
legacy_number_t legacy_num_bessel_I(const legacy_number_t order, const legacy_number_t argument);

/**
 * @brief Evaluate the principal modified Struve function L_order(argument), returning an owning number.
 *
 * Real and complex inputs use guarded multiprecision series, including negative half-integer orders.
 * The negative real axis takes the upper-bank value. Input magnitudes above 1000, undefined zero limits,
 * work precision above 65536 bits and exhausted numerical guards return NaN. See docs/number.md for details.
 */
legacy_number_t legacy_num_struve_L(const legacy_number_t order, const legacy_number_t argument);

/**
 * @brief Evaluate principal ordinary Struve H, returning an owning number at the widest input precision.
 *
 * Supports complex orders and arguments, including vanishing reciprocal-gamma coefficients at negative
 * half-integer orders. The negative real axis takes the upper-bank value. Input magnitudes above 1000,
 * undefined zero limits or exhausted numerical guards return NaN. See docs/number.md for numerical limits.
 */
legacy_number_t legacy_num_struve_H(const legacy_number_t order, const legacy_number_t argument);

/**
 * @brief Evaluate principal Bessel Y, returning an owning number at the widest input precision.
 *
 * Supports real and complex inputs, including Y_0 and negative integer orders. At zero argument, negative
 * half-integer orders return zero; other orders return NaN. Exact negative real arguments take the upper-bank
 * value. Non-finite inputs, unsupported ranges and exhausted guards return NaN. See docs/number.md.
 * @param order Borrowed cylinder order; not modified or retained after the call.
 * @param argument Borrowed cylinder argument; not modified or retained after the call.
 * @return Owning result or NaN as described above. Release with legacy_num_destroy(); an enclosing LEGACY_NUM_SCOPE
 * reclaims temporary results automatically. Use legacy_num_scope_detach() to retain a result beyond that scope.
 */
legacy_number_t legacy_num_bessel_Y(const legacy_number_t order, const legacy_number_t argument);
/**
 * @brief Evaluate the principal Lommel s function for real or complex parameters.
 * @param mu First parameter, retained by the caller.
 * @param nu Second parameter, retained by the caller.
 * @param argument Function argument, retained by the caller; principal powers use the upper bank of the cut.
 * @return Owning result; NaN for singular parameters, undefined limits or exhausted numerical guards.
 * The complex series supports |argument| <= 1000 and work up to 65536 bits. Release with legacy_num_destroy(), or
 * use an enclosing LEGACY_NUM_SCOPE. Inputs are not consumed or modified.
 */
legacy_number_t legacy_num_lommel_S(const legacy_number_t mu, const legacy_number_t nu, const legacy_number_t argument);
/**
 * @brief Invert gamma on its increasing positive branch, Γ₀⁻¹.
 * @param number Borrowed target y, retained unchanged; real targets must be at least gamma's positive minimum.
 * @return Owned root x at or above the positive digamma zero; legacy_num_gammainv(1) is 2. Release with legacy_num_destroy().
 * Non-real targets follow the checked complex continuation. Invalid domains or failed convergence return NaN.
 * Use legacy_num_gammainv_m1() for the smaller positive root.
 */
legacy_number_t legacy_num_gammainv(const legacy_number_t number);

/**
 * @brief Invert gamma on its decreasing positive branch, returning 0 < x <= x_min.
 * @param y Borrowed target value; real y must be at least Gamma(x_min).
 * @return Owned result; release with legacy_num_destroy(). NaN denotes a domain, convergence, work-limit or cancellation failure.
 * The selected real branch defines the complex continuation; the input and global precision are unchanged.
 */
legacy_number_t legacy_num_gammainv_m1(legacy_number_t y);
/**
 * @brief Evaluate the Gaussian error function without reducing multiprecision inputs to double.
 * @param number Real or complex argument, retained by the caller.
 * @return Owning result, or NaN for non-finite complex inputs or exhausted numerical guards.
 * The complex series supports |number| <= 140, subject to a 65536-bit work limit. Release with legacy_num_destroy(),
 * or use an enclosing LEGACY_NUM_SCOPE. The input is not consumed or modified.
 */
legacy_number_t legacy_num_erf(const legacy_number_t number);
/**
 * @brief Evaluate complementary erf, retaining small real complementary values with MPFR.
 * @param number Real or complex argument, retained by the caller.
 * @return Owning result, or NaN outside the complex-series guards documented for legacy_num_erf().
 * Release with legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE. The input is not consumed or modified.
 */
legacy_number_t legacy_num_erfc(const legacy_number_t number);
/**
 * @brief Evaluate inverse erf using checked multiprecision Halley refinement.
 * @param number Real argument in [-1, 1], or a complex argument on the supported principal branch.
 * @return Owning inverse, signed infinity at real endpoints, or NaN outside the supported range or on
 * non-convergence. Complex iterates obey the guards of legacy_num_erf(). Release with legacy_num_destroy(), or use an
 * enclosing LEGACY_NUM_SCOPE. The input is retained by the caller and is not modified.
 */
legacy_number_t legacy_num_erfinv(const legacy_number_t number);
/**
 * @brief Evaluate inverse erfc directly, preserving small positive real probabilities.
 * @param number Real argument in [0, 2], or a complex argument on the supported principal branch.
 * @return Owning inverse, signed infinity at real endpoints, or NaN outside the supported range or on
 * non-convergence. Complex iterates obey the guards of legacy_num_erf(). Release with legacy_num_destroy(), or use an
 * enclosing LEGACY_NUM_SCOPE. The input is retained by the caller and is not modified.
 */
legacy_number_t legacy_num_erfcinv(const legacy_number_t number);
/**
 * @brief Evaluate an integer branch of Lambert W.
 * @param[in] branch Borrowed integer branch selector; not consumed.
 * @param[in] number Borrowed real or complex argument; not consumed or modified.
 * @return Owned value, or NaN for an invalid branch, unsupported domain or failed convergence.
 * Release with legacy_num_destroy(); numeric precision follows the participating argument. MPFR/MPC branches use
 * guarded refinement without a double-double intermediate. The branch selector must fit a signed int.
 */
legacy_number_t legacy_num_lambert_Wn(const legacy_number_t branch, const legacy_number_t number);

/**
 * @brief Evaluate the principal branch W_0 of Lambert W.
 * @param[in] number Borrowed real or complex argument; not consumed or modified.
 * @return Owned value at the participating precision, or NaN on failure; release with legacy_num_destroy().
 * Complex MPFR/MPC arguments retain their arbitrary precision through guarded refinement.
 */
legacy_number_t legacy_num_lambert_W0(const legacy_number_t number);

/**
 * @brief Evaluate the minus-one branch W_-1 of Lambert W.
 * @param[in] number Borrowed real or complex argument; not consumed or modified.
 * @return Owned value at the participating precision, or NaN on failure; release with legacy_num_destroy().
 * Real arguments outside [-1/e, 0) use the complex branch at the participating precision.
 */
legacy_number_t legacy_num_lambert_Wm1(const legacy_number_t number);

/**
 * @brief Evaluate Euler's beta function, preserving exact positive-integer results.
 * @param[in] a First borrowed real or complex argument; not consumed or modified.
 * @param[in] b Second borrowed real or complex argument; not consumed or modified.
 * @return Owned result; release with legacy_num_destroy(). Exact positive integers give an exact rational within
 * the working precision's rational-size budget when the smaller argument fits unsigned long.
 * Other inputs use the participating numerical precision and backend domain conventions;
 * allocation or evaluation failure returns NaN.
 */
legacy_number_t legacy_num_beta(const legacy_number_t a, const legacy_number_t b);
legacy_number_t legacy_num_logbeta(const legacy_number_t a, const legacy_number_t b);
/**
 * @brief Evaluate the generalised binomial coefficient, preserving exact rational coefficients where possible.
 * @param n Borrowed upper argument, which may be fractional, negative or complex.
 * @param k Borrowed lower argument. Non-negative integer orders use the falling product for bounded orders;
 * negative integer orders return zero for finite n. Other orders use the supported gamma continuation.
 * @return Owning coefficient; release with legacy_num_destroy() or an enclosing LEGACY_NUM_SCOPE. Invalid or unsupported
 * gamma continuations return NaN. Floating results retain the participating operands' precision rules.
 * Neither input is consumed or modified; independent calls are reentrant.
 */
legacy_number_t legacy_num_binomial(const legacy_number_t n, const legacy_number_t k);
legacy_number_t legacy_num_beta_pdf(const legacy_number_t x, const legacy_number_t a, const legacy_number_t b);
legacy_number_t legacy_num_logbeta_pdf(const legacy_number_t x, const legacy_number_t a, const legacy_number_t b);
/**
 * @brief Evaluate the standard Gaussian density at real or complex working precision.
 * @param number Argument retained by the caller.
 * @return Owning density; non-finite inputs follow the selected backend's NaN/infinity conventions.
 * Release with legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE. The input is not consumed or modified.
 */
legacy_number_t legacy_num_normal_pdf(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of normal_pdf: 0 < y <= 1/sqrt(2*pi); returns the non-negative x.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_normal_pdfinv(legacy_number_t y);
/**
 * @brief Evaluate the standard Gaussian cumulative distribution without cancelling its negative tail.
 * @param number Real or complex argument retained by the caller.
 * @return Owning cumulative value, or NaN on an exhausted complex error-function guard.
 * MPC operands retain their working precision. Release with legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE.
 * The input is not consumed or modified.
 */
legacy_number_t legacy_num_normal_cdf(const legacy_number_t number);
/**
 * @brief Evaluate the analytic standard Gaussian log density at the participating precision.
 * @param number Real or complex argument retained by the caller.
 * @return Owning analytic log density; non-finite inputs follow the backend's NaN/infinity conventions.
 * Release with legacy_num_destroy(), or use an enclosing LEGACY_NUM_SCOPE. The input is not consumed or modified.
 */
legacy_number_t legacy_num_normal_logpdf(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of normal_logpdf: y <= -log(2*pi)/2; returns the non-negative x.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_normal_logpdfinv(legacy_number_t y);
legacy_number_t legacy_num_productlog(const legacy_number_t number);
legacy_number_t legacy_num_gammainc_lower(const legacy_number_t s, const legacy_number_t x);
legacy_number_t legacy_num_gammainc_upper(const legacy_number_t s, const legacy_number_t x);
legacy_number_t legacy_num_gammainc_P(const legacy_number_t s, const legacy_number_t x);
legacy_number_t legacy_num_gammainc_Q(const legacy_number_t s, const legacy_number_t x);
legacy_number_t legacy_num_Ei(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of Ei: all finite real y; returns x > 0.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_invEi(legacy_number_t y);

/** @brief Evaluate the logarithmic integral Li(x) = Ei(ln(x)). */
legacy_number_t legacy_num_Li(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of Li: all finite real y; returns x > 1.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_invLi(legacy_number_t y);
legacy_number_t legacy_num_E1(const legacy_number_t number);

/**
 * @brief Evaluate the selected inverse of E1: y > 0; returns x > 0.
 * @param y Borrowed scalar argument; the documented real branch defines the initial inverse germ.
 * @return Owned result at the operand's effective precision; release with legacy_num_destroy().
 * NaN denotes a domain, convergence, work-limit or cancellation failure; inputs and global precision are unchanged.
 */
legacy_number_t legacy_num_invE1(legacy_number_t y);
/** @} */

/**
 * @brief Borrow a native numerical handle for typed formatting.
 * @param value Borrowed shallow handle; never modified or destroyed by formatting.
 * @return Allocation-free descriptor, valid until the caller destroys or changes the borrowed payload.
 * @note Including this header enables FMT() selection. Capturing cannot fail
 * or change formatting diagnostics. Native presentations and their validation are owned by this module.
 */
fmt_arg_t fmt_arg_legacy_number(legacy_number_t value);

/**
 * @brief Obtain this module's immutable finite-number input adapter.
 * @return Borrowed process-lifetime adapter; never free it. SCAN() selects it automatically for legacy_number_t.
 * Accepts finite native numerical literals, including ASCII and Unicode fractions. Failed scans leave
 * the destination unchanged; successful scans replace its unique ownership. Initialise destinations to zero
 * or live values. Obtaining the adapter allocates nothing and changes no diagnostics; calls are reentrant.
 */
const fmt_scan_adapter_t *fmt_scan_adapter_legacy_number(void);

#undef MARS_SCAN_SELECT_REFERENCE_
/** @brief Select native numerical input conversion without evaluating the destination. */
#define MARS_SCAN_SELECT_REFERENCE_(value, next) \
    _Generic(&(value), legacy_number_t *: fmt_scan_adapter_legacy_number(), default: next)

#undef MARS_FMT_SELECT_REFERENCE_
/** @brief Enable this module's constructor in FMT() without changing other type associations. */
#define MARS_FMT_SELECT_REFERENCE_(value, next) _Generic((value), legacy_number_t: fmt_arg_legacy_number, default: next)

#endif
