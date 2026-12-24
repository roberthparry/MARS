/**
 * @file number2-t.h
 * @brief Independent numerical experiment with the owning, by-value conventions of number-t.h.
 *
 * The lifecycle follows number-t.h: constructors and cloning return owning handles by value;
 * num2_destroy() releases a handle's payload and resets it to an invalid state. Assignment
 * may alias heap storage; use num2_clone() for an independently owned copy. Shared immortal constants
 * are the exception: clones retain their permanent identity without allocating or counting references.
 * Construction supports exact signed integers, reduced fractions from native longs, decimal a/b text,
 * vulgar fraction glyphs or superscript/subscript notation, radix 2..62 integer text and portable integer magnitude
 * bytes. SCAN() supplies the same module-owned input conversion. Rational arithmetic stays exact;
 * denominator-one results compact to integer storage. Zero denominators are rejected with EDOM.
 * Integer operations cover exact arithmetic, comparisons, signed bit operations, powers,
 * integer roots and perfect powers, modular arithmetic, combinatorial sequences, quadratic residue symbols
 * and number-theory queries. Reproducible pseudo-random streams support integer generation and stress cases.
 * Concrete native integers stay inside the handle; checked overflow promotes to a wider
 * primitive or arbitrary-width storage. Primitive operations use one concrete type/operation table.
 * Exact decimal output is available as an owned C buffer or an optional MARS string_t bridge;
 * retained printf-style numerical output rounds finite decimal text natively with borrowed arguments.
 * including this header also enables FMT() selection through the module-owned fmt_arg_number2() adapter.
 * Arithmetic borrows its input handles by value and returns an independently owned result.
 * Setters and destruction take a destination pointer; divmod has two output pointers.
 * NUM2_SCOPE() optionally reclaims heap-backed temporaries at block exit; detach
 * a result with num2_scope_detach() before retaining it beyond that scope.
 * Real storage groups integers, fractions and floats, including quiet NaN and signed infinities;
 * complex storage embeds two independently classified real components.
 * Public decimal, binary64 and qfloat/qcomplex construction, mixed arithmetic and elementary functions use native
 * kernels. Decimal output round-trips the stored finite value. Exponential, logarithmic, circular and
 * hyperbolic families, their inverses, principal roots, real/complex Gamma/log-Gamma, their increasing
 * non-real inverse germs and positive real inverse branches, lower/upper incomplete Gamma and regularised
 * real/complex tails, general real polygamma,
 * defining generalised hypergeometric, Appell and Lauricella series and exact terminating polynomials,
 * generalised Lambert finite sections and contracting infinite sums,
 * Beta/log-Beta, real/complex exponential integrals and their real inverses,
 * entire real/complex error functions, bounded selected Lambert branches, principal dilogarithms
 * with finite non-real continuation, real/holomorphic order-two Clausen functions and waveform profiles
 * are available. Automatically
 * seeded per-thread floating random draws retain the selected precision without an external numerical backend.
 * Full-domain qualification of the wider special-function catalogue remains incomplete.
 * All finite Number constant identities are available.
 * Guarded refinement is experimental rather
 * than a universal correct-rounding certificate. Non-finite admissions depend on the mathematical family.
 * Precision controls already provide atomic binary/decimal defaults and representation-dispatched
 * per-value rounding; exact integers and fractions remain unchanged by those controls.
 * Presentation queries distinguish independent component policies from numerical exactness: an exact
 * mathematical result may request decimal display without changing its stored digits or ownership.
 * Primitive operations index private type rows and operation columns. The handle contains
 * three opaque machine words, enough for an inline 128-bit primitive and its dispatch tag;
 * it does not expose backend layouts or type-selection controls.
 *
 * Storage, allocation strategy and temporary workspace are private implementation details.
 * No GMP, MPFR or MPC interface is exposed or used by the numerical implementation. The optional
 * existing typed cell-mask formatter still retains its framework's numerical dependencies.
 * Independent values may be used concurrently; access to shared values requires synchronisation.
 * This local prototype remains excluded from production MARS builds.
 */
#ifndef MARS_NUMBER2_H
#define MARS_NUMBER2_H

#include <stdbool.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>

#include "format-t.h"
#include "qcomplex-t.h"

/**
 * @brief Fixed-size owning numerical handle, returned and passed by value.
 * @note Treat its storage as opaque. Assignment may make a heap-storage alias, which must not be
 * destroyed independently. Use num2_clone() to obtain independent ownership for every representation.
 */
typedef struct _number2_t {
    /** @brief Opaque implementation storage; callers must not inspect or modify it. */
    uintptr_t storage[3];
} number2_t;

/** @brief Presentation policy, independent of mathematical exactness and concrete numerical storage. */
typedef enum _num2_display_t {
    NUM2_DISPLAY_INHERIT = 0,   /**< No policy for an invalid value, or use the representation's native policy. */
    NUM2_DISPLAY_EXACT = 1,     /**< Prefer an exact integer or fraction presentation. */
    NUM2_DISPLAY_FLOATING = 2,  /**< Prefer a rounded decimal presentation, including for an exact stored value. */
    NUM2_DISPLAY_DEPENDENT = 3, /**< Reserved operation policy; never returned for a live scalar. */
    NUM2_DISPLAY_MIXED = 4      /**< Complex components have different presentation policies. */
} num2_display_t;

/**
 * @brief Inspect a value's presentation policy without converting its numerical storage.
 * @param number Borrowed live or invalid handle, unchanged and never retained.
 * @return Exact or floating for a scalar; the common component policy or mixed for a complex value;
 * inherit for invalid input. Explicit result policies take precedence over storage defaults.
 * No allocation, ownership transfer or precision/default/errno change occurs. Read-only calls are reentrant.
 */
num2_display_t num2_display_kind(number2_t number);

/**
 * @brief Inspect the independent presentation policy of a real or imaginary component.
 * @param number Borrowed live or invalid handle, unchanged and never retained.
 * @param imaginary True selects the imaginary component; false selects the real component.
 * @return Exact or floating, or inherit for invalid input. A scalar's absent imaginary component is
 * exact zero. An explicit whole-complex policy applies to both components. This query allocates nothing,
 * does not transfer ownership and preserves errno, precision defaults and host rounding; reentrant.
 */
num2_display_t num2_component_display(number2_t number, bool imaginary);

/** @brief Integer quotient rounding policy; remainder always satisfies dividend = quotient*divisor + remainder. */
typedef enum _number2_round_t {
    NUMBER2_TRUNCATE, /**< Round towards zero. */
    NUMBER2_FLOOR,    /**< Round towards negative infinity. */
    NUMBER2_CEILING   /**< Round towards positive infinity. */
} number2_round_t;

/** @brief Opaque reproducible generator; not a cryptographic random source. */
typedef struct _num2_random_t num2_random_t;

/** @brief Borrowed declaration of MARS text storage; owned results are released with string_free(). */
typedef struct _string_t string_t;

/**
 * @brief Opaque, thread-local lifetime scope for newly created heap-backed numerical values.
 * @note Enter with num2_scope_enter() and leave in reverse order on the same thread. Inline primitives
 * need no registration and remain independent values. Heap handles expire on leaving their owning scope
 * unless detached; their caller-side handle storage is not reset by automatic reclamation.
 */
typedef struct _num2_scope_t num2_scope_t;

/** @brief Evidence category for an integer primality decision. */
typedef enum _number2_primality_t {
    NUMBER2_PRIMALITY_UNKNOWN   = -1, /**< No proof, unsupported input or allocation failure. */
    NUMBER2_PRIMALITY_COMPOSITE = 0,  /**< A composite value, or an integer less than two. */
    NUMBER2_PRIMALITY_PRIME     = 1   /**< A proven prime, currently established deterministically through 64 bits. */
} number2_primality_t;

/** @brief One independently owned prime power in a complete integer factorisation. */
typedef struct _number2_factor_t {
    number2_t prime;        /**< Owned proven prime, released with its enclosing num2_factors_free(). */
    unsigned long exponent; /**< Positive multiplicity of this prime. */
} number2_factor_t;

/** @brief Complete ascending prime factorisation, owned until num2_factors_free(). */
typedef struct _number2_factors_t {
    size_t count;            /**< Number of distinct proven primes; zero for the factorisation of one. */
    number2_factor_t *items; /**< Owned array of count entries, never freed separately. */
} number2_factors_t;

/**
 * @brief Construct an exact zero.
 * @return Owned zero, or an invalid handle on allocation failure. Release with num2_destroy().
 */
number2_t num2_new(void);

/**
 * @brief Construct a positive floating zero at an explicit significant binary precision.
 * @param precision_bits Non-zero valid significant bits; the process-wide default is unchanged.
 * @return Independent floating owner released with num2_destroy(), or invalid with EINVAL for an
 * unsupported precision or ENOMEM on allocation failure. Subsequent arithmetic uses this stored
 * precision. The owner honours the calling thread's scope; separate calls are reentrant.
 */
number2_t num2_new_with_prec_bits(size_t precision_bits);

/**
 * @brief Draw a pseudo-random finite real in [0,1) using the default significant binary precision.
 * @return Independent floating owner released with num2_destroy(), or invalid on entropy-source,
 * allocation or precision failure, with errno preserved. All requested bits are drawn directly;
 * zero is included and one is excluded. The existing native integer generator supplies the stream,
 * automatically seeded per thread from operating-system entropy and reseeded after a process fork.
 * No seed argument or external numerical engine is required. This is not a cryptographic interface.
 * Failed allocation may advance the stream; defaults are unchanged and owners honour the calling
 * thread's scope. A single atomic default read fixes each draw's precision.
 */
number2_t num2_rand(void);

/**
 * @brief Draw a standard normally distributed real, with mean zero and standard deviation one.
 * @return Independent floating owner at one atomic snapshot of the default binary precision, released
 * with num2_destroy(), or invalid with the entropy, allocation or range error preserved in errno.
 * Karney's lazy integer-comparison sampler rounds a continuous normal deviate to nearest even without
 * truncating its tails at the selected precision. Rounding discretises the returned distribution;
 * its finite-precision variance need not be exactly one. The native automatic stream is shared with
 * num2_rand(), independently seeded per thread and reseeded after a process fork. No spare sample is
 * cached across calls. Defaults and host rounding modes are unchanged; ordinary temporary scopes apply.
 * A failed call may advance the stream. This numerical sampler is not a cryptographic interface.
 */
number2_t num2_rand_norm(void);

/**
 * @brief Set the process-wide significant binary precision for subsequent floating-point construction.
 * @param bits Non-zero requested precision; exponent and allocation arithmetic must remain representable.
 * @return Zero on success, or -1 with EINVAL for an invalid precision, leaving the previous default unchanged.
 * The initial default is 1024 bits. Existing values and exact arithmetic are unchanged. Atomic access
 * prevents torn concurrent reads; callers should coordinate policy changes within a calculation.
 */
int num2_set_default_prec_bits(size_t bits);

/**
 * @brief Read the current process-wide floating-point precision policy.
 * @return Significant binary bits, initially 1024; no allocation or ownership transfer occurs.
 * Atomic reads may be used concurrently with default updates.
 */
size_t num2_get_default_prec_bits(void);

/**
 * @brief Set the default using a significant decimal-digit budget.
 * @param digits Positive significant decimal digits, converted upwards to sufficient binary precision.
 * @return Zero on success, or -1 with EINVAL for an invalid budget; the previous policy survives failure.
 * Existing values retain their precision and exact values retain every digit; concurrent policy rules
 * match num2_set_default_prec_bits(). No numerical storage is allocated.
 */
int num2_set_default_prec_digits(size_t digits);

/**
 * @brief Read the decimal significant-digit budget guaranteed by the current binary precision.
 * @return floor(bits*log10(2)); very small binary budgets may report zero decimal digits.
 * Allocates nothing, transfers no ownership and uses one atomic default read.
 */
size_t num2_get_default_prec_digits(void);

/**
 * @brief Change a floating value's stored precision transactionally through its concrete representation.
 * @param number Required address of a live owning value; exact integers and fractions are preserved unchanged.
 * @param bits Non-zero requested significant binary precision.
 * @return Zero on success, or -1 with EINVAL/ENOTSUP/allocation failure, preserving the original value.
 * Lower precision rounds; greater precision preserves ordinary values without reconstructing discarded
 * information. Owned named-constant snapshots regenerate their mathematical value at the new budget.
 * The successful replacement retains ordinary num2_destroy() and scope ownership.
 * Shared mutation requires synchronisation; independent values may be changed concurrently.
 * Immortal aliases reject this mutation with EINVAL; use num2_const_prec() for a fresh owned snapshot.
 */
int num2_set_prec_bits(number2_t *number, size_t bits);

/**
 * @brief Query a live value's stored floating precision.
 * @param number Borrowed value, unchanged and never retained.
 * @return Significant bits, or zero for exact integers/fractions and invalid handles.
 * No allocation or ownership transfer occurs; concurrent immutable reads are safe.
 */
size_t num2_get_prec_bits(number2_t number);

/**
 * @brief Query the working precision an exact or inexact value contributes to floating work.
 * @param number Borrowed live value, unchanged and never retained.
 * @return Stored floating precision for inexact values, the current default for exact values, or zero for invalid input.
 * Exact storage is never rounded by this query. It allocates nothing and reads the default atomically.
 */
size_t num2_get_effective_prec_bits(number2_t number);

/**
 * @brief Change stored precision using a significant decimal-digit budget.
 * @param number Required address of a live owning value; exact values remain exact.
 * @param digits Positive decimal budget, converted upwards using the same rule as the default setter.
 * @return Zero on success, or -1 for invalid input or concrete rounding failure, preserving the original value.
 * Ownership and threading rules match num2_set_prec_bits(); no discarded information is reconstructed.
 */
int num2_set_prec_digits(number2_t *number, size_t digits);

/**
 * @brief Query the decimal significant-digit budget guaranteed by stored floating precision.
 * @param number Borrowed value, unchanged and never retained.
 * @return floor(bits*log10(2)), or zero for exact/invalid values; no allocation or ownership transfer occurs.
 * Concurrent immutable reads are safe; shared mutation requires synchronisation.
 */
size_t num2_get_prec_digits(number2_t number);

/**
 * @brief Construct an exact signed integer from a native long.
 * @param value Signed input, captured without retaining any caller storage.
 * @return Owned integer, or an invalid handle on allocation failure. Release with num2_destroy().
 */
number2_t num2_create_from_long(long value);

/** @brief Capture a binary64 value at the default binary precision.
 * @param value Native value, copied without a text conversion.
 * @return Independent owner released with num2_destroy(), or invalid on allocation/range failure.
 * Quiet NaN, signed infinities and signed zero survive; independent calls are reentrant.
 */
number2_t num2_create_from_double(double value);

/** @brief Capture two real-only components in independently typed complex storage.
 * @param real Borrowed real value, unchanged. @param imaginary Borrowed real value, unchanged.
 * @return Independent owner released with num2_destroy(), or invalid on complex input/allocation failure.
 * Components retain exact storage or their own floating precision; no input is retained.
 */
number2_t num2_create_from_parts(number2_t real, number2_t imaginary);

/** @brief Capture both binary64 Cartesian components at the default precision.
 * @param value Native complex value copied by value.
 * @return Independent owner released with num2_destroy(), or invalid on allocation/range failure.
 * Each component retains its finite, infinity or NaN classification and signed zero; calls are reentrant.
 */
number2_t num2_create_from_cdouble(double _Complex value);

/**
 * @brief Capture a qfloat pair at the default precision, rounding a finite exact sum only once.
 * @param value Borrowed native pair copied by value. NaN propagates; opposite infinities produce NaN.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/ENOMEM/EOVERFLOW.
 * Conversion uses integer significands without a decimal or binary64 round trip. Signed zero survives;
 * rounding occurs once to the selected precision, and independent immutable calls are reentrant.
 */
number2_t num2_create_from_qfloat(qfloat_t value);

/**
 * @brief Capture two independently classified qfloat Cartesian components at the default precision.
 * @param value Borrowed native complex pair copied by value, never retained.
 * @return Independent complex owner released with num2_destroy(), or invalid with EDOM/ENOMEM/EOVERFLOW.
 * Each component is captured without a text conversion and rounded once. Their signed zeros survive;
 * no numerical-library entry point is called. Independent immutable calls are reentrant.
 */
number2_t num2_create_from_qcomplex(qcomplex_t value);

/**
 * @name Shared immortal constants
 * These read-only handles retain identity and survive ordinary destruction. Cloning aliases the
 * shared object without allocation. Floating digits grow lazily with the default precision; exact
 * constants retain exact integers or fractions. Never pass the address of a global to a mutator.
 * Use num2_const_prec() for an ordinary owned precision snapshot. Quiet NaN and signed infinity
 * identities follow the same precision and ownership policy without a finite significand cache.
 * @{
 */
/** @brief Shared immortal exact zero; destruction of a local alias is harmless. */
extern const number2_t NUM2_ZERO;

/** @brief Shared quiet NaN identity; destroying local aliases never releases the constant. */
extern const number2_t NUM2_NAN;

/** @brief Shared positive infinity identity, following the current default precision policy. */
extern const number2_t NUM2_INF;

/** @brief Shared negative infinity identity, following the current default precision policy. */
extern const number2_t NUM2_NEG_INF;

/** @brief Shared immortal exact one; destruction of a local alias is harmless. */
extern const number2_t NUM2_ONE;

/** @brief Shared immortal exact minus one; destruction of a local alias is harmless. */
extern const number2_t NUM2_NEG_ONE;

/** @brief Shared immortal exact one half; destruction of a local alias is harmless. */
extern const number2_t NUM2_HALF;

/** @brief Shared immortal exact three halves; destruction of a local alias is harmless. */
extern const number2_t NUM2_ONE_AND_HALF;

/** @brief Shared immortal exact one third; destruction of a local alias is harmless. */
extern const number2_t NUM2_ONE_THIRD;

/** @brief Shared immortal exact one quarter; destruction of a local alias is harmless. */
extern const number2_t NUM2_QUARTER;

/** @brief Shared immortal exact one sixth; destruction of a local alias is harmless. */
extern const number2_t NUM2_ONE_SIXTH;

/** @brief Shared immortal exact one eighth; destruction of a local alias is harmless. */
extern const number2_t NUM2_ONE_EIGHTH;

/** @brief Shared immortal exact one tenth; destruction of a local alias is harmless. */
extern const number2_t NUM2_ONE_TENTH;

/** @brief Shared immortal exact two; destruction of a local alias is harmless. */
extern const number2_t NUM2_TWO;

/** @brief Shared immortal exact ten; destruction of a local alias is harmless. */
extern const number2_t NUM2_TEN;

/** @brief Shared immortal pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_PI;

/** @brief Shared immortal natural logarithm of two; destruction of a local alias is harmless. */
extern const number2_t NUM2_LN2;

/** @brief Shared immortal natural logarithm of ten; destruction of a local alias is harmless. */
extern const number2_t NUM2_LN10;

/** @brief Shared immortal natural exponential base; destruction of a local alias is harmless. */
extern const number2_t NUM2_E;

/** @brief Shared immortal twice pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_2PI;

/** @brief Shared immortal pi over two; destruction of a local alias is harmless. */
extern const number2_t NUM2_PI_2;

/** @brief Shared immortal minus pi over two; destruction of a local alias is harmless. */
extern const number2_t NUM2_NEG_PI_2;

/** @brief Shared immortal pi over four; destruction of a local alias is harmless. */
extern const number2_t NUM2_PI_4;

/** @brief Shared immortal three pi over four; destruction of a local alias is harmless. */
extern const number2_t NUM2_3PI_4;

/** @brief Shared immortal pi over six; destruction of a local alias is harmless. */
extern const number2_t NUM2_PI_6;

/** @brief Shared immortal pi over three; destruction of a local alias is harmless. */
extern const number2_t NUM2_PI_3;

/** @brief Shared immortal two over pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_2_PI;

/** @brief Shared immortal reciprocal exponential base; destruction of a local alias is harmless. */
extern const number2_t NUM2_INV_E;

/** @brief Shared immortal negative reciprocal exponential base; destruction of a local alias is harmless. */
extern const number2_t NUM2_NEG_INV_E;

/** @brief Shared immortal reciprocal natural logarithm of two; destruction of a local alias is harmless. */
extern const number2_t NUM2_INVLN2;

/** @brief Shared immortal Euler–Mascheroni constant; destruction of a local alias is harmless. */
extern const number2_t NUM2_EULER_MASCHERONI;

/** @brief Shared immortal golden ratio; destruction of a local alias is harmless. */
extern const number2_t NUM2_PHI;

/** @brief Shared immortal Catalan constant; destruction of a local alias is harmless. */
extern const number2_t NUM2_CATALAN;

/** @brief Shared immortal Apéry constant; destruction of a local alias is harmless. */
extern const number2_t NUM2_APERY;

/** @brief Shared immortal square root of one half; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT_HALF;

/** @brief Shared immortal square root of two; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT2;

/** @brief Shared immortal square root of three; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT3;

/** @brief Shared immortal square root of two divided by two; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT2_OVER_TWO;

/** @brief Shared immortal square root of three divided by two; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT3_OVER_TWO;

/** @brief Shared immortal square root of twice pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT_2PI;

/** @brief Shared immortal square root of pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT_PI;

/** @brief Shared immortal square root of pi/2; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT_PI_OVER_TWO;

/** @brief Shared immortal reciprocal square root of pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_SQRT1ONPI;

/** @brief Shared immortal two over the square root of pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_2_SQRTPI;

/** @brief Shared immortal minus two over the square root of pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_NEG_TWO_OVER_SQRT_PI;

/** @brief Shared immortal reciprocal square root of twice pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_INV_SQRT_2PI;

/** @brief Shared immortal natural logarithm of the square root of twice pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_LOG_SQRT_2PI;

/** @brief Shared immortal natural logarithm of twice pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_LN_2PI;

/** @brief Shared immortal pi squared; destruction of a local alias is harmless. */
extern const number2_t NUM2_PI_SQUARED;

/** @brief Shared immortal cube of twice pi; destruction of a local alias is harmless. */
extern const number2_t NUM2_2PI_CUBED;

/** @brief Shared immortal imaginary unit; destruction of a local alias is harmless. */
extern const number2_t NUM2_I;

/** @brief Shared immortal negative imaginary unit; destruction of a local alias is harmless. */
extern const number2_t NUM2_NEG_I;

/** @brief Shared immortal SI speed of light; destruction of a local alias is harmless. */
extern const number2_t NUM2_SPEED_OF_LIGHT;

/** @brief Shared immortal SI elementary charge; destruction of a local alias is harmless. */
extern const number2_t NUM2_ELEMENTARY_CHARGE;

/** @brief Shared immortal SI Planck constant; destruction of a local alias is harmless. */
extern const number2_t NUM2_PLANCK;

/** @brief Shared immortal SI Boltzmann constant; destruction of a local alias is harmless. */
extern const number2_t NUM2_BOLTZMANN;

/** @brief Shared immortal SI Avogadro constant; destruction of a local alias is harmless. */
extern const number2_t NUM2_AVOGADRO;

/** @brief Shared immortal standard gravitational acceleration; destruction of a local alias is harmless. */
extern const number2_t NUM2_STANDARD_GRAVITY;

/** @brief Shared immortal astronomical unit; destruction of a local alias is harmless. */
extern const number2_t NUM2_ASTRONOMICAL_UNIT;

/** @brief Shared immortal Julian year in seconds; destruction of a local alias is harmless. */
extern const number2_t NUM2_JULIAN_YEAR;
/** @} */

/** @brief Test whether a handle aliases a shared immortal constant.
 * @param number Borrowed live or invalid handle, unchanged and not retained.
 * @return True only for a named shared object; no allocation, counting or digit generation occurs.
 */
bool num2_is_immortal(number2_t number);

/** @brief Read the canonical name retained by a shared constant or an owned floating constant snapshot.
 * @param number Borrowed handle, unchanged. @return Static name, or NULL for an unnamed/invalid value.
 * Names and identities survive precision changes; the returned text must never be freed or modified.
 */
const char *num2_constant_name(number2_t number);

/** @brief Look up a shared constant by its canonical name.
 * @param name Borrowed NUL-terminated canonical name, without the NUM2_ prefix; unchanged and not retained.
 * @param out Required output handle, written on success; it must not contain a live owner.
 * @return True with a shared handle, or false with EINVAL preserving out for an unknown name/NULL.
 * A compact perfect hash selects the name in constant time. No numerical digits are generated or retained.
 */
bool num2_constant_value(const char *name, number2_t *out);

/** @brief Look up a canonical constant name held in a MARS string.
 * @param name Borrowed string, unchanged and not retained; embedded NULs are invalid.
 * @param out Required fresh output handle, written only on success.
 * @return True with a shared handle, or false with EINVAL on invalid/unknown text; no numerical allocation.
 */
bool num2_constant_value_text(const string_t *name, number2_t *out);

/** @brief Materialise a constant as an ordinary owned value at a specified precision.
 * @param constant Borrowed shared handle, unchanged and not retained; ordinary values are copied.
 * @param precision Binary precision, or zero for the current default. Exact constants remain exact and are not rounded.
 * @return Independent snapshot released with num2_destroy(), or invalid on EINVAL/ENOMEM/EOVERFLOW.
 * Increasing the requested precision regenerates named floating constants; it does not pad old rounded digits.
 * Snapshots retain their own precision after default changes. Concurrent calls are synchronised internally.
 */
number2_t num2_const_prec(number2_t constant, size_t precision);

/** @brief Materialise a constant using a decimal significant-digit budget.
 * @param constant Borrowed constant or ordinary value, unchanged and not retained.
 * @param digits Required significant digits, or zero for the current default.
 * @return Ordinary owned snapshot released with num2_destroy(), or invalid on input/allocation/range failure.
 * The binary budget is ceil(digits*log2(10)); exact values remain exact. Calls share constant-cache synchronisation.
 */
number2_t num2_const_prec_digits(number2_t constant, size_t digits);

/** @brief Materialise a constant using the current default precision.
 * @param constant Borrowed constant or ordinary value, unchanged and not retained.
 * @return Ordinary owned snapshot released with num2_destroy(), or invalid on input/allocation/range failure.
 * Exact values remain exact; this never changes a named shared object.
 */
number2_t num2_const(number2_t constant);

/** @brief Return the shared immortal pi handle without allocation.
 * @return NUM2_PI; destroying a local copy is harmless. Digits materialise lazily at effective precision.
 */
number2_t num2_pi(void);

/** @brief Return the shared immortal natural exponential base without allocation.
 * @return NUM2_E; destroying a local copy is harmless. Use num2_const_prec() for an owned snapshot.
 */
number2_t num2_e(void);

/** @brief Return the principal natural logarithm, synonymous with num2_log().
 * @param number Borrowed input, unchanged. @return Owner released with num2_destroy(), or invalid on
 * domain/range/allocation failure. Independent immutable calls are reentrant.
 */
number2_t num2_ln(const number2_t number);

/** @brief Return the principal common logarithm, synonymous with num2_log10().
 * @param number Borrowed input, unchanged. @return Owner released with num2_destroy(), or invalid on
 * domain/range/allocation failure. Independent immutable calls are reentrant.
 */
number2_t num2_lg(const number2_t number);

/**
 * @brief Construct the exact reduced fraction numerator/denominator.
 * @param numerator Signed native numerator, captured exactly and never retained by address.
 * @param denominator Non-zero signed native denominator; either sign is accepted.
 * @return Independent exact value released with num2_destroy(), or invalid with EDOM for zero denominator
 * or allocation failure. The denominator is positive; integral results use integer storage.
 */
number2_t num2_create_from_frac(long numerator, long denominator);

/**
 * @brief Construct a numerical literal, including exact fractions and Cartesian components.
 * @param text Borrowed NUL-terminated integer, finite decimal, a/b ratio, vulgar fraction glyph,
 * superscript/subscript ratio, nan, inf, infinity, signed infinity glyph or real +/- imaginary-i literal.
 * Special ASCII names are case-insensitive. Finite decimal points select floating storage; integer/fraction
 * parts remain exact. Unicode ratios accept / or ⁄. Cartesian components allow surrounding whitespace;
 * this is literal input, not a general mathematical expression parser.
 * @return Independent owner, or invalid with EINVAL for malformed input, EDOM for zero exact denominator,
 * or allocation failure. Denominator-one fractions compact to integer storage.
 * Release successful results with num2_destroy(); the input text is never retained.
 */
number2_t num2_create_from_string(const char *text);

/**
 * @brief Parse the same exact integer/fraction literals from a MARS string.
 * @param text Borrowed string, unchanged and never retained; NULL is rejected.
 * @return Independent value released with num2_destroy(), or invalid on syntax, domain or allocation failure.
 * Linking this optional bridge also uses the MARS string module.
 */
number2_t num2_create_from_text(const string_t *text);

/**
 * @brief Parse an exact integer in a selected radix.
 * @param text Borrowed NUL-terminated digits with an optional leading sign, without whitespace.
 * @param base Radix 2..62; up to 36 letters are case-insensitive, above 36 uppercase precedes lowercase.
 * @return Owned integer released with num2_destroy(), or invalid on syntax, radix, size or allocation failure; text is
 * not retained.
 */
number2_t num2_create_from_base(const char *text, unsigned base);

/**
 * @brief Import a portable big-endian unsigned magnitude with a separate sign.
 * @param bytes Borrowed bytes; NULL permitted only for zero count.
 * @param count Number of readable bytes; leading zeros are accepted.
 * @param negative Whether a non-zero magnitude is negative.
 * @return Owned integer released with num2_destroy(), or invalid on input, size or allocation failure. No input bytes
 * are retained.
 */
number2_t num2_create_from_bytes(const unsigned char *bytes, size_t count, bool negative);

/**
 * @brief Clone a numerical value into independent storage.
 * @param value Borrowed handle; its ownership is not consumed or transferred.
 * @return Independently owned copy, shared immortal alias, or an invalid handle for invalid input/allocation failure.
 * Release with num2_destroy(); destroying either copy does not affect the other. Immortal clones perform
 * no allocation, digit generation or reference counting and retain the same permanent identity.
 */
number2_t num2_clone(number2_t value);

/**
 * @brief Release a numerical payload and reset its handle to the invalid state.
 * @param[in,out] value Owning handle, or NULL. Calling again on a cleared handle is harmless.
 * @return Nothing. Ordinary shallow aliases of a released payload become invalid. For an immortal constant,
 * only the local handle is cleared: its permanent backing object and every other alias remain live.
 * @note Destroy each ordinary owning value exactly once; clone before requiring independent ownership.
 */
void num2_destroy(number2_t *value);

/**
 * @brief Release an owning value through the compatibility lifetime entry.
 * @param[in,out] value Owning handle to clear, or NULL; an already cleared handle is harmless.
 * @return Nothing. This uses num2_destroy()'s ordinary scope, alias and immortal-constant rules;
 * no allocation occurs and independent handles may be released concurrently. Do not release shallow aliases twice.
 */
static inline void num2_destroy_slow(number2_t *value) {
    num2_destroy(value);
}

/**
 * @brief Enter a nested temporary lifetime scope on the calling thread.
 * @return Owned scope token, or NULL on allocation failure with the preceding scope unchanged.
 * Newly created heap values are reclaimed by num2_scope_leave(); existing values and immortal constants are not adopted.
 * Release tokens in reverse order on their creating thread. Inline primitive operations allocate no scope records.
 */
num2_scope_t *num2_scope_enter(void);

/**
 * @brief Reclaim the innermost scope's remaining heap values and clear its token.
 * @param[in,out] scope Address of the innermost owned token; NULL and cleared tokens are harmless.
 * @return Nothing. An out-of-order or wrong-thread release sets errno to EINVAL and changes nothing.
 * Explicitly destroyed or detached values are not reclaimed again. Every shallow alias of a reclaimed
 * heap value expires; caller-side handles are not reset and must not subsequently be used or destroyed.
 * Normal block exit, return and goto invoke this through NUM2_SCOPE(); longjmp and process exit do not.
 */
void num2_scope_leave(num2_scope_t **scope);

/**
 * @brief Query whether the calling thread has an active numerical lifetime scope.
 * @return true inside an entered scope, false otherwise; no allocation or mutation occurs.
 */
bool num2_scope_is_active(void);

/**
 * @brief Remove a value from its temporary lifetime scope without changing its exact numerical value.
 * @param value Borrowed live handle, whose existing ownership is transferred out of its scope.
 * @return The same owning handle, which survives all active scope exits and must be released with num2_destroy().
 * Inline, invalid and already unscoped values pass through unchanged. No allocation occurs; detaching
 * a shallow heap alias detaches their shared payload once. Scoped values must remain on their owning thread.
 */
number2_t num2_scope_detach(number2_t value);

/**
 * @brief Enter a temporary lifetime scope and leave automatically when its enclosing C block exits.
 * @param name New local scope-token identifier, available to check allocation success or leave explicitly.
 * @note Requires the GCC/Clang cleanup attribute, as NUM_SCOPE() does for number_t. If entry returns NULL,
 * the preceding scope remains active; check name before relying on a new scope boundary.
 */
#define NUM2_SCOPE(name) __attribute__((cleanup(num2_scope_leave))) num2_scope_t *name = num2_scope_enter()

/**
 * @brief Check whether a handle denotes a live numerical value.
 * @param value Borrowed handle; zero-initialised and destroyed handles are invalid.
 * @return true for a live value, false for an invalid handle; no allocation or mutation occurs.
 */
static inline bool num2_is_valid(number2_t value) {
    return value.storage[2] != 0;
}

/**
 * @brief Replace a number with an exact signed integer.
 * @param[in,out] number Owning destination, which may be live or zero-initialised; must not be NULL.
 * @param value Signed input, captured without retaining caller storage.
 * @return 0 on success, -1 for NULL or allocation failure, leaving the numerical destination unchanged.
 */
int num2_set_long(number2_t *number, long value);

/**
 * @brief Replace a live or cleared number with a reduced native fraction transactionally.
 * @param[in,out] number Required owning destination; unchanged on failure.
 * @param numerator Signed numerator.
 * @param denominator Non-zero signed denominator.
 * @return Zero on success, minus one with EINVAL/EDOM/ENOMEM/EOVERFLOW on failure. Previous storage is
 * released only after the new value succeeds. Ordinary scope tracking applies to the new value.
 */
int num2_set_frac(number2_t *number, long numerator, long denominator);

/**
 * @brief Replace a mutable owning value with a finite binary64 input transactionally.
 * @param[in,out] number Required owning destination, live or cleared; unchanged on failure.
 * @param value Native finite input copied without parsing text.
 * @return Zero on success, minus one with EINVAL/EDOM/ENOMEM/EOVERFLOW on failure.
 * Existing floating precision and complex storage are preserved; exact/cleared destinations use the
 * default precision. Immortal aliases reject mutation. Shared mutation requires synchronisation.
 */
int num2_set_double(number2_t *number, double value);

/**
 * @brief Replace a mutable value with finite binary64 Cartesian components transactionally.
 * @param[in,out] number Required owning destination, live or cleared; unchanged on failure.
 * @param value Native finite complex input copied without parsing text.
 * @return Zero on success, minus one with EINVAL/EDOM/ENOMEM/EOVERFLOW on failure.
 * Existing floating precision is preserved, otherwise the default is used. Successful storage is complex;
 * immortal aliases reject mutation. Signed zeros survive and shared mutation requires synchronisation.
 */
int num2_set_cdouble(number2_t *number, double _Complex value);

/**
 * @brief Replace a mutable value with the exact sum of a finite qfloat pair, rounded once.
 * @param[in,out] number Required owning destination, live or cleared; unchanged on failure.
 * @param value Native finite pair copied without a decimal conversion or loss of its low component.
 * @return Zero on success, minus one with EINVAL/EDOM/ENOMEM/EOVERFLOW on failure.
 * Existing floating precision and complex storage are preserved; exact/cleared destinations use the
 * default precision. Immortal aliases reject mutation. Shared mutation requires synchronisation.
 */
int num2_set_qfloat(number2_t *number, qfloat_t value);

/**
 * @brief Replace a mutable value with finite qfloat Cartesian components transactionally.
 * @param[in,out] number Required owning destination, live or cleared; unchanged on failure.
 * @param value Native finite complex pair copied without retaining caller storage.
 * @return Zero on success, minus one with EINVAL/EDOM/ENOMEM/EOVERFLOW on failure.
 * Existing floating precision is preserved, otherwise the default is used. Successful storage is complex;
 * immortal aliases reject mutation. Signed zeros survive and shared mutation requires synchronisation.
 */
int num2_set_qcomplex(number2_t *number, qcomplex_t value);

/**
 * @brief Replace a live or cleared number by parsing an exact integer/fraction literal.
 * @param[in,out] number Required owning destination, unchanged on failure.
 * @param text Borrowed NUL-terminated literal, unchanged and never retained.
 * @return Zero on success, minus one on invalid arguments, syntax, domain or allocation failure.
 */
int num2_set_from_string(number2_t *number, const char *text);

/**
 * @brief Replace a number using the same exact literal syntax from a MARS string.
 * @param[in,out] number Required owning destination, unchanged on failure.
 * @param text Borrowed string, unchanged and never retained.
 * @return Zero on success, minus one on invalid arguments, syntax, domain or allocation failure.
 */
int num2_set_from_text(number2_t *number, const string_t *text);

/**
 * @brief Extract independent exact integer numerator and positive denominator.
 * @param value Borrowed live integer or rational, unchanged; may alias either output's value.
 * @param[in,out] numerator Required owning destination, live or cleared, distinct from denominator.
 * @param[in,out] denominator Required owning destination, live or cleared, distinct from numerator.
 * @return True on success, false for invalid input/output or allocation failure, preserving both outputs.
 * Successful outputs are released with num2_destroy() and follow ordinary temporary-scope rules.
 */
bool num2_get_fraction_parts(number2_t value, number2_t *numerator, number2_t *denominator);

/**
 * @brief Read a finite real value's numerical sign.
 * @param value Borrowed handle; its ownership is not consumed.
 * @return -1, 0 or 1; invalid handles and signed zeros give zero. A non-real value gives zero with EDOM.
 * Ordinary values allocate nothing; named constants may materialise their precision-growing snapshot,
 * returning zero with errno set on failure. No default, host-mode or ownership change occurs.
 */
int num2_sign(const number2_t value);

/**
 * @brief Read numerical sign using the short return type of the corresponding Number query.
 * @param number Borrowed valid real value or real-axis complex container, unchanged and never retained.
 * @return Minus one, zero or one; zero for an invalid handle, either signed zero or a non-real value.
 * Non-real input sets EDOM. Named constants retain their ordinary precision-growing materialisation policy;
 * allocation failure during that materialisation returns zero with errno set. Ordinary queries allocate
 * nothing, change neither precision nor host mode and are reentrant for independent immutable inputs.
 */
short num2_get_sign(const number2_t number);

/**
 * @brief Read floor(log2(abs(number))) from original numerical storage without floating conversion.
 * @param number Borrowed real value or real-axis complex container, unchanged and never retained.
 * @return Leading binary exponent; zero for zero, an invalid handle or a non-real value. EOVERFLOW
 * reports an exponent outside native long range; named materialisation failures retain errno and give zero.
 * Exact fractions are compared through aligned borrowed words without allocating shifted integers.
 * Floating values use their current stored or named snapshot. Defaults and host mode remain unchanged;
 * ordinary immutable calls allocate nothing and are reentrant.
 */
long num2_get_exponent2(const number2_t number);

/**
 * @brief Count the significant bits of a floating value's canonical odd unsigned significand.
 * @param number Borrowed live value, unchanged and never retained; complex inputs inspect their real component.
 * @return Actual significand length after removing binary trailing zeros, or zero for zero, invalid input
 * or exact integer/rational storage. This reports stored significant digits, rather than unused precision
 * capacity. EOVERFLOW reports a length outside size_t; named materialisation failures retain errno.
 * Named snapshots follow their ordinary precision policy. Other queries allocate nothing, preserve defaults
 * and host mode, and permit independent immutable calls.
 */
size_t num2_get_mantissa_bits(const number2_t number);

/**
 * @brief Read a floating value's canonical odd unsigned significand when it fits in uint64_t.
 * @param number Borrowed live value, unchanged and never retained; complex inputs inspect their real component.
 * @param[out] mantissa Required output, written only on success; the numerical sign is queried separately.
 * @return True for a non-zero floating significand of at most64 bits; false preserves mantissa for a wider
 * significand, zero, exact integer/rational storage, NULL output, invalid input or failed named materialisation.
 * Materialisation retains its errno on failure. Defaults and host mode remain unchanged; ordinary queries
 * allocate nothing and independent immutable calls are reentrant.
 */
bool num2_get_mantissa_u64(const number2_t number, uint64_t *mantissa);

/**
 * @brief Add two exact, floating or Cartesian values through concrete dispatch.
 * @param[in] left Borrowed left operand.
 * @param[in] right Borrowed right operand.
 * @return Independently owned sum, or an invalid handle for input, allocation or numerical-range failure.
 * Release with num2_destroy() or the calling thread's temporary scope. Exact inputs remain exact; other
 * inputs follow the established effective-precision rules. Neither input nor precision default is changed.
 */
number2_t num2_add(const number2_t left, const number2_t right);

/**
 * @brief Subtract two exact, floating or Cartesian values through concrete dispatch.
 * @param[in] left Borrowed minuend.
 * @param[in] right Borrowed subtrahend.
 * @return Independently owned difference, or invalid for input, allocation or numerical-range failure.
 * Release with num2_destroy() or the calling thread's temporary scope. Exact inputs remain exact; other
 * inputs follow the established effective-precision rules. Neither input nor precision default is changed.
 */
number2_t num2_sub(const number2_t left, const number2_t right);

/**
 * @brief Multiply two exact, floating or Cartesian values through concrete dispatch.
 * @param[in] left Borrowed left operand.
 * @param[in] right Borrowed right operand; may equal left for a square.
 * @return Independently owned product, or invalid for input, allocation or numerical-range failure.
 * Release with num2_destroy() or the calling thread's temporary scope. Exact inputs remain exact; other
 * inputs follow the established effective-precision rules. Neither input nor precision default is changed.
 */
number2_t num2_mul(const number2_t left, const number2_t right);

/**
 * @brief Divide exact, floating or Cartesian values without truncating exact fractions.
 * @param left Borrowed dividend, unchanged and never retained; may equal right.
 * @param right Borrowed non-zero divisor, unchanged and never retained.
 * @return Independent result released with num2_destroy() or the calling thread's temporary scope, or invalid
 * on input, zero-divisor, allocation or numerical-range failure with errno set. Exact results reduce and
 * compact; other inputs follow their effective-precision rules. Inputs and defaults remain unchanged.
 */
number2_t num2_div(const number2_t left, const number2_t right);

/**
 * @brief Add through the compatibility arithmetic entry, using the ordinary concrete dispatch.
 * @param left Borrowed left value, unchanged and never retained; may equal right.
 * @param right Borrowed right value, unchanged and never retained.
 * @return Independent result released with num2_destroy(), or invalid with the ordinary arithmetic errno
 * on input, allocation or numerical-range failure. Exact inputs stay exact; finite and Cartesian values
 * keep their existing precision rules. Calling-thread temporary scopes apply; defaults remain unchanged.
 */
static inline number2_t num2_add_slow(const number2_t left, const number2_t right) {
    return num2_add(left, right);
}

/**
 * @brief Subtract through the compatibility arithmetic entry, using the ordinary concrete dispatch.
 * @param left Borrowed minuend, unchanged and never retained; may equal right.
 * @param right Borrowed subtrahend, unchanged and never retained.
 * @return Independent result released with num2_destroy(), or invalid with the ordinary arithmetic errno
 * on input, allocation or numerical-range failure. Exact inputs stay exact; finite and Cartesian values
 * keep their existing precision rules. Calling-thread temporary scopes apply; defaults remain unchanged.
 */
static inline number2_t num2_sub_slow(const number2_t left, const number2_t right) {
    return num2_sub(left, right);
}

/**
 * @brief Multiply through the compatibility arithmetic entry, using the ordinary concrete dispatch.
 * @param left Borrowed left factor, unchanged and never retained; may equal right for a square.
 * @param right Borrowed right factor, unchanged and never retained.
 * @return Independent result released with num2_destroy(), or invalid with the ordinary arithmetic errno
 * on input, allocation or numerical-range failure. Exact inputs stay exact; finite and Cartesian values
 * keep their existing precision rules. Calling-thread temporary scopes apply; defaults remain unchanged.
 */
static inline number2_t num2_mul_slow(const number2_t left, const number2_t right) {
    return num2_mul(left, right);
}

/**
 * @brief Divide through the compatibility arithmetic entry, using the ordinary concrete dispatch.
 * @param left Borrowed dividend, unchanged and never retained; may equal right.
 * @param right Borrowed non-zero divisor, unchanged and never retained.
 * @return Independent result released with num2_destroy(), or invalid with EDOM for zero divisor or the
 * ordinary arithmetic errno on input, allocation or numerical-range failure. Exact inputs stay exact;
 * finite and Cartesian values keep their precision rules. Calling-thread scopes apply; defaults are unchanged.
 */
static inline number2_t num2_div_slow(const number2_t left, const number2_t right) {
    return num2_div(left, right);
}

/**
 * @brief Return a reciprocal using the original value's concrete arithmetic and precision policy.
 * @param number Borrowed live integer, rational, floating or Cartesian value, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Exact inputs retain exact results and exact zero fails with EDOM. Floating and Cartesian division
 * retains its classified-zero, infinity and NaN rules. Inexact results use the stored source budget;
 * changing only the calling default cannot widen or narrow them. No source or host-mode change occurs,
 * new owners follow the calling scope and independent immutable calls are reentrant.
 */
number2_t num2_inv(const number2_t number);

/**
 * @brief Square an integer or rational exactly.
 * @param number Borrowed exact value, unchanged.
 * @return Independent result released with num2_destroy(), or invalid on input or allocation failure.
 */
number2_t num2_sqr(const number2_t number);

/**
 * @brief Floor a real value, or each coordinate of a Cartesian value.
 * @param number Borrowed live value, unchanged and never retained. Exact inputs use exact integer division;
 * floating coordinates retain their stored precision, signed zero and non-finite classes.
 * @return Independent scoped num2_destroy() owner with integer presentation, or invalid with
 * EINVAL/ENOMEM/EOVERFLOW/ERANGE for invalid input, allocation or materialisation failure. Exact coordinates
 * remain exact. Calls are reentrant and preserve defaults and the host rounding mode.
 */
number2_t num2_floor(const number2_t number);

/**
 * @brief Ceil a real value, or each coordinate of a Cartesian value.
 * @param number Borrowed live value, unchanged and never retained. Exact inputs use exact integer division;
 * floating coordinates retain precision and non-finite classes, including negative zero when rounding to zero.
 * @return Independent scoped num2_destroy() owner with integer presentation, or invalid with
 * EINVAL/ENOMEM/EOVERFLOW/ERANGE. Exact coordinates remain exact; allocation and named materialisation
 * failures return no partial owner. Calls are reentrant and preserve defaults and host rounding.
 */
number2_t num2_ceil(const number2_t number);

/**
 * @brief Round each real or Cartesian coordinate to an integer, with exact halves away from zero.
 * @param number Borrowed live value, unchanged and never retained. Exact inputs remain exact; floating
 * coordinates retain their precision. Signed zero, infinities and NaNs preserve their classes and signs.
 * @return Independent scoped num2_destroy() owner with integer presentation, or invalid with
 * EINVAL/ENOMEM/EOVERFLOW/ERANGE for invalid input, allocation or materialisation failure. No input is
 * modified, including on failure. Calls are reentrant and preserve defaults and host rounding.
 */
number2_t num2_round(const number2_t number);

/**
 * @brief Round each real or Cartesian coordinate to decimal places, with halves away from zero.
 * @param number Borrowed live value, unchanged and never retained. Exact coordinates retain complete
 * rational results; floating coordinates use their complete stored dyadic value for the decimal decision.
 * @param places Decimal places; negative values round to powers of ten. Zero follows num2_round().
 * @return Independent scoped num2_destroy() owner, or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE.
 * Floating coordinates retain their individual source precision and undergo one final nearest-even
 * binary capture. Signed zeros, infinities and NaNs survive; named constants become ordinary snapshots
 * at their public precision. Exact coordinates request exact presentation; finite floating coordinates
 * request floating presentation for non-zero places, while non-finite coordinates request integer presentation
 * as for num2_round(). Proved zero/unchanged bounds avoid enormous powers for extreme requests,
 * including INT_MIN and INT_MAX. Separate floating exponents remain compact; exact output size may
 * still require substantial allocation. Defaults, sources and host rounding remain unchanged;
 * independently owned calls are reentrant and failure never modifies the source.
 */
number2_t num2_roundn(const number2_t number, int places);

/**
 * @brief Round each real or Cartesian coordinate to significant decimal digits, with halves away from zero.
 * @param number Borrowed live value, unchanged and never retained. Each coordinate selects its own
 * decimal order and keeps its exact or floating storage policy, as described for num2_roundn().
 * @param digits Positive significant-digit count; zero is rejected with EDOM.
 * @return Independent scoped num2_destroy() owner, or invalid with EDOM for zero digits, EINVAL for an
 * invalid input, or ENOMEM/EOVERFLOW/ERANGE. Floating results retain their separate source precisions,
 * zero signs and non-finite classes. Very large counts, including UINT_MAX, return the original
 * stored value when a source bound proves unchanged rounding. Each non-zero finite floating coordinate
 * requests integer presentation when its selected decimal places are zero, and floating presentation
 * otherwise. Floating zeros and non-finite coordinates retain their incoming presentation preference.
 * No source, default or host-mode
 * mutation occurs; ordinary immutable calls are reentrant and failure leaves the source intact.
 */
number2_t num2_rounds(const number2_t number, unsigned digits);

/**
 * @brief Compute accumulator + left*right exactly.
 * @param accumulator Borrowed initial integer or rational.
 * @param left Borrowed first factor.
 * @param right Borrowed second factor.
 * @return Owned result released with num2_destroy(), or invalid on invalid input or allocation failure; inputs remain
 * unchanged.
 */
number2_t num2_addmul(number2_t accumulator, number2_t left, number2_t right);

/**
 * @brief Compute accumulator - left*right exactly.
 * @param accumulator Borrowed initial integer or rational.
 * @param left Borrowed first factor.
 * @param right Borrowed second factor.
 * @return Owned result released with num2_destroy(), or invalid on invalid input or allocation failure; inputs remain
 * unchanged.
 */
number2_t num2_submul(number2_t accumulator, number2_t left, number2_t right);

/**
 * @brief Compute the non-negative greatest common divisor of two exact integers.
 * @param left Borrowed signed integer; ownership is not consumed.
 * @param right Borrowed signed integer; ownership is not consumed.
 * @return Independently owned exact GCD, or an invalid handle for invalid inputs or allocation failure.
 * gcd(0,0) is zero and gcd(a,0) is abs(a). Release with num2_destroy(); neither input is modified.
 */
number2_t num2_gcd(const number2_t left, const number2_t right);

/**
 * @brief Compute the generalised quadratic residue symbol.
 * @param numerator Borrowed signed integer.
 * @param denominator Borrowed signed integer, including zero and even values.
 * @return -1, zero or one; returns zero and sets errno on invalid input or allocation failure. Inputs remain unchanged.
 */
int num2_kronecker(number2_t numerator, number2_t denominator);

/**
 * @brief Compute the Jacobi quadratic residue symbol.
 * @param numerator Borrowed signed integer.
 * @param denominator Borrowed positive odd integer.
 * @return -1, zero or one; zero with errno on domain, input or allocation failure. Inputs remain unchanged.
 */
int num2_jacobi(number2_t numerator, number2_t denominator);

/**
 * @brief Compute the Legendre symbol for an odd prime modulus.
 * @param numerator Borrowed integer.
 * @param prime Borrowed positive odd prime; primality is a caller precondition.
 * @return -1, zero or one; zero with errno on input, domain or allocation failure. No primality proof is performed.
 */
int num2_legendre(number2_t numerator, number2_t prime);

/**
 * @brief Remove every occurrence of an integer factor.
 * @param number Borrowed non-zero signed integer.
 * @param factor Borrowed integer with magnitude greater than one; its magnitude is used.
 * @param reduced Owning output retaining the input sign.
 * @param multiplicity Output count written only on success.
 * @return Zero on success, -1 on input, domain, count overflow or allocation failure; outputs are preserved on failure.
 */
int num2_remove_factor(number2_t number, number2_t factor, number2_t *reduced, size_t *multiplicity);

/**
 * @brief Render an exact value as canonical integer or numerator/denominator C text.
 * @param number Borrowed live integer or rational, not consumed or modified.
 * @return Independently allocated NUL-terminated text, released with free(), or NULL on failure.
 * Zero is "0"; fractions use reduced signed numerator and positive denominator.
 * Negatives use one leading minus. No precision is lost or grouping added.
 * Invalid input sets errno to EINVAL; allocation/size failures set ENOMEM/EOVERFLOW.
 * Independent calls are reentrant; mutation of a shared input requires serialisation.
 */
char *num2_to_c_string(const number2_t number);

/**
 * @brief Render an exact integer in a selected radix.
 * @param number Borrowed integer.
 * @param base Radix 2..62; digits above nine use lowercase through radix 36, then uppercase followed by lowercase.
 * @return Owned NUL-terminated text released with free(), or NULL on invalid input, radix, size or allocation failure.
 */
char *num2_to_base(number2_t number, unsigned base);

/**
 * @brief Export a portable minimal big-endian magnitude; zero needs zero bytes.
 * @param number Borrowed signed integer; sign is queried separately with num2_sign().
 * @param bytes Writable output, or NULL to query the required length.
 * @param capacity Available bytes; ignored for a length-only query.
 * @param used Required output for the byte count.
 * @return Zero on success; -1 on invalid arguments or insufficient capacity. Buffer and used remain unchanged on
 * failure.
 */
int num2_to_bytes(number2_t number, unsigned char *bytes, size_t capacity, size_t *used);

/**
 * @brief Render a number as an owned MARS string, preserving exact fractions.
 * @param number Borrowed live number, not consumed or modified.
 * @return Independently owned exact string, released with string_free(), or NULL on invalid input or failure.
 * Integers use ordinary decimal digits; reduced fractions use vulgar glyphs where available and
 * superscript/subscript fraction notation otherwise. num2_to_c_string() instead retains parseable ASCII a/b.
 * Finite points use their round-trip decimal spelling; complex components retain independent types.
 * String construction may additionally fail to allocate.
 * This optional bridge requires the existing MARS string module, without changing the numerical implementation.
 * Independent calls are reentrant; mutation of a shared input requires serialisation.
 */
string_t *num2_to_string(const number2_t number);

/**
 * @brief Render a finite real angle as degrees, minutes and seconds without changing its stored value.
 * @param angle Borrowed live real angle; a complex container with zero imaginary component is accepted.
 * @param radians True interprets input as radians, false as degrees; output always uses degree symbols.
 * @param decimal_places Maximum fractional second places from zero through 100000, or -1 for a default
 * derived from the larger of the source's effective precision and the current construction precision.
 * @return Independent UTF-8 string_free() owner, or NULL with EINVAL for invalid arguments/non-real input,
 * ENOMEM for allocation failure or EOVERFLOW for excessive precision, exponent or unresolved bounds.
 * Total arcseconds round halfway away from zero before decomposition, so carries cross component boundaries.
 * The sign applies to the complete angle, including signed zero; turns are never reduced modulo 360.
 * Ordinary points retain their exact stored value. Named identities and radian conversion use native
 * outward endpoints until the final rounded decimal integer agrees. Work and source exponents are bounded
 * by 1048576 bits; exponent-sized exact integer workspace is required. Sources, precision defaults and host
 * rounding remain unchanged. Immutable independent values permit concurrent calls; the optional string module
 * is required. Typed dms presentation interprets an unqualified numerical value as radians.
 */
string_t *num2_to_dms(number2_t angle, bool radians, int decimal_places);

/**
 * @brief Format borrowed Number2 values with the string module's printf-style parser.
 * @param format Borrowed non-NULL format string. Percent-n consumes a Number2 value by value and produces
 * human numerical text; percent-N prefers scientific notation for floating and complex values. These
 * conversions never write through a pointer. Exact scalar integers and fractions ignore precision.
 * Floating percent-n precision counts significant decimal digits (zero means one); percent-N precision
 * counts digits after the decimal point. Omitted precision uses the source's decimal precision budget.
 * Width, left alignment, sign, space and zero padding are supported; width counts UTF-8 bytes.
 * Ordinary conversions follow string_sprintf(). Length modifiers on Number2 conversions are invalid.
 * @param arguments Live matching arguments, advanced by the parser; use va_copy() if retaining them.
 * @return Independently owned text released with string_free(), or NULL with EINVAL for invalid arguments,
 * ENOMEM for allocation failure or EOVERFLOW for an unsupported precision/size. Inputs and precision defaults
 * remain unchanged. Named constants refine decimal endpoints; finite points retain their stored value.
 * This optional string-only interface is reentrant for independent immutable sources.
 */
string_t *num2_vsprintf_text(const char *format, va_list arguments);

/**
 * @brief Return owned printf-style text with borrowed Number2 percent-n and percent-N arguments.
 * @param format Borrowed format string with the conversions and precision rules of num2_vsprintf_text().
 * @param ... Matching arguments; numerical values are passed by value and never consumed.
 * @return Independent string_free() owner, or NULL with the errors documented by num2_vsprintf_text().
 * Inputs and defaults remain unchanged; independent immutable inputs may be used concurrently.
 */
string_t *num2_sprintf_text(const char *format, ...);

/**
 * @brief Format Number2 and ordinary conversions into a bounded caller-owned buffer.
 * @param[out] output Destination buffer, or NULL only when capacity is zero. A successful non-zero-capacity
 * call always terminates the copied prefix with NUL, including when the full text does not fit.
 * @param capacity Buffer capacity in bytes including NUL; zero performs a required-length query.
 * @param format Borrowed format string with the rules of num2_vsprintf_text().
 * @param arguments Live matching arguments, advanced by the parser; values remain borrowed.
 * @return Full required UTF-8 byte count excluding NUL, or -1 on invalid arguments, allocation, range or
 * formatting failure. Failure leaves output unchanged. A count beyond INT_MAX reports EOVERFLOW.
 * The caller owns the buffer; sources/defaults are unchanged and independent calls are reentrant.
 */
int num2_vsprintf(char *output, size_t capacity, const char *format, va_list arguments);

/**
 * @brief Format borrowed Number2 arguments into a bounded NUL-terminated buffer.
 * @param[out] output Caller-owned buffer, or NULL for a zero-capacity required-length query.
 * @param capacity Destination capacity including NUL; truncation retains the full required return count.
 * @param format Borrowed format string with the rules of num2_vsprintf_text().
 * @param ... Matching arguments, including borrowed Number2 values passed by value.
 * @return Full required byte count, or -1 with the failure and unchanged-buffer guarantees of num2_vsprintf().
 * No source is consumed or modified; independent calls are reentrant.
 */
int num2_sprintf(char *output, size_t capacity, const char *format, ...);

/**
 * @brief Write printf-style Number2 output to standard output.
 * @param format Borrowed format string with the rules of num2_vsprintf_text().
 * @param ... Matching arguments; Number2 values are borrowed by value for this call.
 * @return Written UTF-8 byte count, or -1 on formatting, allocation, range or stream failure. A stream failure
 * can leave partial output; counts beyond INT_MAX report EOVERFLOW. The stream remains caller-owned and
 * open. Formatting never modifies sources/defaults; concurrent stream users follow the C stream rules.
 */
int num2_printf(const char *format, ...);

/**
 * @brief Divide signed integers, producing a quotient truncated towards zero and its remainder.
 * @param[in] dividend Borrowed signed integer, passed by value and not consumed.
 * @param[in] divisor Borrowed non-zero signed integer, passed by value and not consumed.
 * @param[out] quotient Owning destination, live or zero-initialised, for the quotient; must differ from remainder.
 * @param[out] remainder Owning destination for dividend - quotient*divisor, with the dividend's sign or zero.
 * @return 0 on success, -1 for NULL outputs, invalid inputs, aliased output payloads, a zero divisor or allocation failure.
 * Failure leaves both owning destinations unchanged. Successful output replaces and releases each preceding value.
 * @note Either output may be the original handle from which an input was passed. Both results are computed before
 * either destination is replaced. No input storage is retained; release both outputs with num2_destroy().
 */
int num2_divmod(const number2_t dividend, const number2_t divisor,
                  number2_t *quotient, number2_t *remainder);

/**
 * @brief Divide with an explicit integer rounding direction.
 * @param a Borrowed dividend.
 * @param b Borrowed non-zero divisor.
 * @param rounding Truncation, floor or ceiling.
 * @param quotient Owning output, distinct from remainder; may own an input.
 * @param remainder Owning output satisfying a = quotient*b + remainder.
 * @return Zero on success; -1 on invalid arguments, zero divisor or allocation failure; preserves outputs on failure.
 */
int num2_divmod_round(number2_t a, number2_t b, number2_round_t rounding, number2_t *quotient, number2_t *remainder);

/**
 * @brief Compute a checked exact integer quotient.
 * @param dividend Borrowed dividend.
 * @param divisor Borrowed non-zero divisor.
 * @return Owned quotient released with num2_destroy(), or invalid on inexact division (EDOM), invalid input or
 * allocation failure.
 */
number2_t num2_divexact(number2_t dividend, number2_t divisor);

/**
 * @brief Test exact divisibility.
 * @param number Borrowed integer.
 * @param divisor Borrowed divisor; zero divides only zero.
 * @return True for divisibility; false for invalid input or failure. No input is consumed.
 */
bool num2_is_divisible(number2_t number, number2_t divisor);

/**
 * @brief Test congruence modulo an integer.
 * @param left Borrowed first integer.
 * @param right Borrowed second integer.
 * @param modulus Borrowed modulus; zero requests equality.
 * @return True for congruence; false for invalid input or failure. Inputs remain unchanged.
 */
bool num2_is_congruent(number2_t left, number2_t right, number2_t modulus);

/**
 * @brief Negate an exact or finite real or complex value.
 * @param number Borrowed valid value, never consumed or modified.
 * @return Independently owned negation, or an invalid handle for invalid input, domain or allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_neg(const number2_t number);

/**
 * @brief Return the non-negative real magnitude of an exact or finite real or complex value.
 * @param number Borrowed valid value, never consumed or modified; complex values use their Euclidean norm.
 * @return Independently owned magnitude, or an invalid handle for invalid input, domain or allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_abs(const number2_t number);

/**
 * @brief Evaluate the meromorphic gamma function for real or complex arguments and scalar classified values.
 * @param number Borrowed valid value, unchanged and never retained; complex storage is retained.
 * @return Independent floating or complex owner released with num2_destroy(), or invalid with EINVAL,
 * EDOM for non-positive integer poles, or ENOMEM/EOVERFLOW/ERANGE. Exact positive
 * integer identities round once from their factorial; other real values use Stirling/reflection error
 * enclosures at effective precision. Named and exact sources are recaptured on every retry. Defaults
 * remain unchanged and independent immutable calls are reentrant. Non-real work shares native
 * Bernoulli coefficients, bounded Stirling tails and continuous-phase reflection. A bounded higher-
 * precision region uses absolute component error endpoints; other sources require two wider rounded
 * pairs to agree. These independently checked experimental policies are not a universal rounding certificate.
 * Guarded complex work is bounded below63,872 bits and can fail with ERANGE at exhausted resources.
 * Scalar positive infinity returns positive infinity; negative infinity and NaN return an owned NaN
 * at the original effective precision. These conventions do not extend to complex infinities.
 */
number2_t num2_gamma(const number2_t number);

/**
 * @brief Invert Gamma on its increasing positive real branch or its selected non-real continuation.
 * @param number Borrowed finite real target at least Gamma's positive minimum, or non-real target,
 * unchanged and never retained. A zero imaginary component retains the real branch and container.
 * @return Independent floating or complex root, real roots at or above the positive digamma zero,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Target one
 * returns floating two. Native turning-point bounds decide the real domain; a separate monotone
 * residual enclosure decides final nearest-even rounding. Exact and named sources regenerate on
 * retries. Scalar NaN and either infinity return an owned NaN; finite-domain errors still report EDOM.
 * Non-real Newton work solves analytic log-Gamma against the principal logarithm of the original
 * target, recaptured at every growing precision. A scaled residual and separately guarded final
 * rounding agreement decide acceptance; this experimental policy is not a universal branch or
 * correct-rounding proof. Non-real final precision is bounded by63000 bits and guarded work by63744;
 * exhausted forward/derivative resources report ERANGE. Defaults remain unchanged; new owners
 * honour scopes and immutable calls are reentrant.
 */
number2_t num2_gammainv(const number2_t number);

/**
 * @brief Invert Gamma on its decreasing positive real branch or selected non-real lower continuation.
 * @param number Borrowed finite real target at least Gamma's positive minimum, or non-real target,
 * unchanged and never retained. A zero imaginary component retains the real branch and container.
 * @return Independent floating or complex root, real roots at or below the positive digamma zero,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Target
 * one returns floating one; named sqrt(pi) returns floating one half. Native domain and final-rounding
 * enclosures retain original source information. Defaults are unchanged, ordinary scopes own new
 * results and immutable sources with separate owners permit concurrent calls. Scalar NaN and either
 * infinity return an owned NaN at the original effective precision; finite-domain errors report EDOM.
 * Non-real work uses the principal logarithm of the original target and a small-root seed, followed
 * by progressive native log-Gamma refinement. It retains num2_gammainv()'s experimental residual,
 * independently guarded rounding and resource policies; these do not prove global branch uniqueness.
 */
number2_t num2_gammainv_m1(const number2_t number);

/**
 * @brief Invert factorial's increasing real continuation Gamma(x+1), including its non-real germ.
 * @param number Borrowed finite real target at least Gamma's positive minimum, or non-real target,
 * unchanged and never retained. A zero imaginary component retains the real branch and container.
 * @return Independent floating or complex owner at effective precision, released with
 * num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. The real result is at least the
 * positive digamma zero minus one; target one gives one. Exact factorial identities settle halfway
 * roundings. Other roots are shifted before final enclosure rounding, avoiding an intermediate
 * rounded Gamma inverse. Exact and named targets regenerate on retries; defaults are unchanged,
 * new owners honour ordinary scopes and immutable sources permit independent concurrent calls.
 * Scalar NaN and either infinity return an owned NaN; finite-domain errors still report EDOM.
 * Non-real work follows num2_gammainv() and subtracts one before final rounding, retaining its original
 * target, experimental guarded-agreement policy and numerical resource limits.
 */
number2_t num2_factorialinv(const number2_t number);

/**
 * @brief Evaluate lower incomplete Gamma, gamma(a,z), with its principal finite continuation.
 * @param a Borrowed finite real or complex shape, unchanged and never retained.
 * @param z Borrowed finite real or complex coordinate, with the same ownership and lifetime rules.
 * @return Independent floating or Cartesian owner at the greatest effective input precision,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Non-positive integral shapes are poles. Negative coordinates use principal powers; original
 * positive integers retain their real continuation. Zero coordinates return zero for regular shapes.
 * Native series, finite recurrences and direct upper tails avoid unnecessary cancellation. Original
 * exact/named components regenerate on refinement; guarded work is finite and experimental accuracy
 * policies do not establish universal correct rounding. Defaults and host modes remain unchanged,
 * scopes own new results, and immutable inputs permit independent concurrent calls.
 */
number2_t num2_gammainc_lower(const number2_t a, const number2_t z);

/**
 * @brief Evaluate upper incomplete Gamma, Gamma(a,z), on the principal coordinate branch.
 * @param a Borrowed finite real or complex shape, unchanged and never retained.
 * @param z Borrowed finite real or complex coordinate, allowed to equal a, unchanged.
 * @return Independent floating or Cartesian owner at the greatest effective input precision,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * At non-zero z this family includes non-positive integral shapes through E1 and recurrence.
 * At z=0 regular shapes use complete Gamma; Gamma's poles fail with EDOM. Signed imaginary zero
 * selects the side of a negative coordinate cut. Native direct tails, series and exact finite
 * identities retain original sources before final rounding. Finite guards and experimental agreement
 * are not universal rounding certification. Sources, defaults and host modes stay unchanged; ordinary
 * scopes own new results and independent immutable calls are reentrant.
 */
number2_t num2_gammainc_upper(const number2_t a, const number2_t z);

/**
 * @brief Evaluate regularised lower incomplete Gamma, P(a,z)=gamma(a,z)/Gamma(a).
 * @param a Borrowed finite real or complex shape, unchanged and never retained.
 * @param z Borrowed finite real or complex coordinate, unchanged; aliases are allowed.
 * @return Independent floating or Cartesian owner at the greatest effective input precision,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Non-positive integral shapes give one for non-zero z by analytic continuation; at their zero
 * coordinate the joint singularity fails with EDOM. Regular shapes give zero at z=0. Logarithmic
 * normalisation avoids forming an unnecessary complete-Gamma quotient. Principal powers retain
 * the coordinate cut side. Finite guarded refinement is experimental; defaults, host modes and
 * original sources are unchanged, scopes own results, and immutable calls are reentrant.
 */
number2_t num2_gammainc_P(const number2_t a, const number2_t z);

/**
 * @brief Evaluate regularised upper incomplete Gamma, Q(a,z)=Gamma(a,z)/Gamma(a).
 * @param a Borrowed finite real or complex shape, unchanged and never retained.
 * @param z Borrowed finite real or complex coordinate, unchanged and allowed to equal a.
 * @return Independent floating or Cartesian owner at the greatest effective input precision,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Non-positive integral shapes give zero at non-zero z; their zero-coordinate joint singularity
 * fails with EDOM. Regular shapes give one at z=0. Direct small upper tails avoid subtracting an
 * already rounded lower probability from one. Original exact/named components regenerate at each
 * guarded attempt. Experimental policies and finite resources leave wider qualification open;
 * defaults, host modes and sources are unchanged, scopes own results, and immutable calls are reentrant.
 */
number2_t num2_gammainc_Q(const number2_t a, const number2_t z);

/**
 * @brief Evaluate Euler's beta function Gamma(a)*Gamma(b)/Gamma(a+b).
 * @param a Borrowed valid real or complex first argument, unchanged and never retained.
 * @param b Borrowed valid second argument, with the same ownership and lifetime rules.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/
 * EOVERFLOW/ERANGE/ENOTSUP. Real non-pole arguments use native Gamma-family enclosures at the greater
 * effective operand precision. Exact denominator poles give zero when both numerator factors are regular.
 * A positive integer partner up to 4096 uses a reciprocal polynomial, retaining exact fractions and
 * Cartesian components and cancelling removable Gamma poles before evaluation. Larger cancelled-pole
 * continuations can fail with EOVERFLOW. General finite non-real arguments use native analytic
 * log-Gamma composition; reflection pairs whose original sum is one use exponentially scaled sine
 * reflection, retaining integer parity before shorter work captures. Original conjugacy and exact
 * poles establish zero components without suppressing small non-zero values. Bounded compositions
 * propagate absolute radii; wider and reflection compositions retain the experimental independently
 * widened rounded-agreement policy. Guarded work limits general complex results to 63,680 bits.
 * Broader domain and performance qualification remains open. Defaults, host modes and inputs are unchanged.
 * New owners follow the calling thread's temporary scope; independent immutable calls are reentrant.
 */
number2_t num2_beta(const number2_t a, const number2_t b);

/**
 * @brief Evaluate real log-Beta or its analytic complex log-Gamma composition.
 * @param a Borrowed finite real or complex first argument, unchanged and never retained.
 * @param b Borrowed finite second argument, with the same ownership and lifetime rules.
 * @return Independent floating or Cartesian owner at the greater effective operand precision,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * When both arguments are real, both must be positive; one and one give positive floating zero.
 * A genuinely non-real argument selects Lgamma(a)+Lgamma(b)-Lgamma(a+b), which need not equal
 * the principal logarithm of Beta. Signed imaginary zero chooses a negative real-axis cut bank.
 * Original sums and conjugacy establish poles and vanishing components. Short exact integer-partner
 * polynomials can prove a zero logarithmic modulus while preserving complete imaginary turns.
 * Original exact/named sources regenerate on retries. Bounded Gamma compositions propagate absolute
 * radii; wider and reflection compositions use experimental independently widened rounded agreement,
 * not a universal rounding certificate. General complex precision is limited to 63,680 bits and broader
 * qualification remains open. Defaults, host modes and sources are unchanged; new owners honour
 * temporary scopes and independent immutable calls are reentrant.
 */
number2_t num2_logbeta(const number2_t a, const number2_t b);

/**
 * @brief Evaluate the beta density x^(a-1)*(1-x)^(b-1)/B(a,b).
 * @param x Borrowed valid finite real or complex coordinate, unchanged and never retained.
 * @param a Borrowed finite first shape, unchanged and never retained. With two real shapes, both
 * must be positive; real-valued complex containers are accepted.
 * @param b Borrowed finite second shape, with the same ownership and domain rules as a.
 * @return Independent floating or complex owner at the greatest effective argument precision, released
 * with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE/ENOTSUP. Real coordinates
 * outside the open interval (0,1), including both endpoints, return positive floating zero. Invalid
 * shapes fail with EDOM. Genuinely non-real shapes select principal complex powers and analytic
 * log-Beta normalisation, including real coordinates outside the real density's support. An endpoint
 * unit shape removes its singular factor and returns the other shape; a positive real endpoint-power
 * exponent proves a zero density. Other endpoint singularities fail with EDOM. Original complements
 * and shape differences are formed before finite capture, preserving tiny distances from one.
 * Real work encloses the combined expression; complex work uses guarded rounded agreement, not a
 * universal rounding certificate. Exact/named sources regenerate. General complex-shape result
 * budgets are limited to 63,552 bits, with guarded work below 63,680; other complex work remains
 * bounded below 63,936 bits. Further retries can exhaust resources sooner. Complex storage is retained;
 * inputs, defaults and host modes remain unchanged. New owners honour temporary scopes and immutable
 * arguments with independently owned results permit concurrent calls.
 */
number2_t num2_beta_pdf(const number2_t x, const number2_t a, const number2_t b);

/**
 * @brief Evaluate (a-1)*log(x)+(b-1)*log(1-x)-log(B(a,b)) before final rounding.
 * @param x Borrowed finite coordinate, unchanged and never retained. With positive real shapes,
 * real coordinates must lie in (0,1); genuinely non-real shapes select principal continuation.
 * @param a Borrowed finite first shape, unchanged and never retained. With two real shapes, both
 * must be positive. Real-valued complex containers are accepted.
 * @param b Borrowed finite second shape, with the same ownership and domain rules as a.
 * @return Independent floating or complex owner at the greatest effective argument precision, released
 * with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE/ENOTSUP. Uniform densities
 * give positive zero. The analytic complex log density is the sum of principal logarithmic terms,
 * without reducing the combined imaginary part to the principal logarithm of the density. Unit-shape
 * endpoint identities return the principal logarithm of the other shape; other endpoints fail with
 * EDOM, including zero density limits whose logarithm is not finite. Real work
 * retains original endpoint distances and an absolute cancellation radius; complex work uses guarded
 * rounded agreement. Work limits, real-axis storage, scope, lifetime and concurrency rules match
 * num2_beta_pdf(). No argument, precision default or host rounding mode is changed.
 */
number2_t num2_logbeta_pdf(const number2_t x, const number2_t a, const number2_t b);

/**
 * @brief Evaluate the entire Gaussian error function at the source's effective precision.
 * @param number Borrowed valid real or complex source, unchanged and never retained.
 * @return Independent floating or complex owner released with num2_destroy(), or invalid with
 * EINVAL/ENOMEM/EOVERFLOW/ERANGE. Real work uses explicit error enclosures; complex continuation
 * combines native component radii with common integer endpoint rounding. These experimental bounds
 * are independently checked across the supported grids, rather than a universal rounding certificate.
 * Signed real zero is retained. Real-axis infinities return signed one, and NaN propagates;
 * a Cartesian real-axis NaN gives two NaN components. Genuinely non-real inputs require both coordinate magnitudes below 256;
 * work is bounded by 65,536 bits and 100,000 series terms. Exhausted resources produce ERANGE.
 * Exact and named coordinates are recaptured on wider retries.
 * Defaults and host mode remain unchanged, ordinary scopes reclaim new owners, and immutable sources
 * with independently owned destinations permit concurrent calls. No numerical reference engine is used.
 */
number2_t num2_erf(const number2_t number);

/**
 * @brief Evaluate the entire complementary error function without discarding small real tails.
 * @param number Borrowed valid real or complex source, unchanged and never retained.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. Positive real tails use a separately bounded
 * asymptotic expansion where suitable; unresolved cancellation recaptures original exact or named
 * sources with more working bits. Complex continuation shares num2_erf()'s component error policy,
 * resource limits and experimental accuracy qualification. Zero returns positive floating one;
 * positive infinity gives positive zero, and negative infinity gives two. NaN follows num2_erf().
 * Defaults and host mode are unchanged; results honour the calling thread's numerical scope and
 * immutable sources with independent results permit concurrent calls. No reference digits are imported.
 */
number2_t num2_erfc(const number2_t number);

/**
 * @brief Evaluate the principal inverse Gaussian error function.
 * @param number Borrowed valid real or complex source, unchanged and never retained.
 * @return Independent floating or complex owner at the source's effective precision, released with
 * num2_destroy(), or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. Real arguments in(-1,1) give a
 * real result; arguments beyond that interval use principal complex continuation. Endpoints-1 and1
 * return negative and positive infinity respectively; NaN propagates. Cartesian real-axis endpoints
 * retain the imaginary zero's sign. Real signed zero is retained.
 * Original exact and named sources are recaptured on wider retries. Bounded forward residuals and
 * derivative or Rouche neighbourhoods precede common endpoint rounding; finite work is limited to
 * 65,500 bits and the complex forward family's documented resources. Defaults and host mode are
 * unchanged. Results honour the calling thread's temporary scope; immutable independent calls are reentrant.
 */
number2_t num2_erfinv(const number2_t number);

/**
 * @brief Evaluate the principal inverse complementary Gaussian error function.
 * @param number Borrowed valid real or complex source, unchanged and never retained.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. Real arguments in(0,2) give real results; values
 * beyond that interval use principal complex continuation. Zero and two return positive and negative
 * infinity respectively; NaN propagates. Cartesian endpoint imaginary zeros reverse sign with the
 * negative derivative. One returns positive floating zero. Small complementary
 * probabilities are retained directly, including exact fractions. Source recapture, final enclosure
 * rounding, resource limits, temporary scopes and threading follow num2_erfinv(); defaults and the
 * host rounding mode remain unchanged. No external numerical engine supplies digits.
 */
number2_t num2_erfcinv(const number2_t number);

/**
 * @brief Evaluate the real principal-value exponential integral or its principal complex continuation.
 * @param source Borrowed valid real or complex value, unchanged and never retained.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. Real axes select the real principal value; a Cartesian
 * imaginary zero follows the sign of the real-axis derivative. Non-real inputs use the principal
 * logarithm in Euler's constant+Log(z)+sum(z^k/(k*k!)). Either real zero returns negative infinity;
 * positive infinity returns itself and negative infinity returns negative zero. Real-axis NaN
 * propagates, with two NaN components for a Cartesian source. Exact and named sources regenerate on wider retries;
 * absolute component enclosures precede nearest-even rounding. Series work admits real |x|<4096
 * and Cartesian |Re(z)|,|Im(z)|<512; selected larger real arguments below2^20 use asymptotics.
 * Work/capture budgets are limited to 65536 bits. These experimental resource bounds may reject
 * finite arguments. Defaults and host mode remain unchanged; numerical scopes apply to new owners,
 * and immutable sources with independently owned results permit concurrent calls.
 */
number2_t num2_Ei(const number2_t source);

/**
 * @brief Evaluate E1 with real principal values and principal non-real logarithmic continuation.
 * @param source Borrowed valid real or complex source, unchanged and never retained.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. Positive real values equal the integral of exp(-t)/t
 * from the argument to infinity; negative real axes retain the real principal value -Ei(-x), with
 * derivative-signed Cartesian imaginary zeros. Non-real inputs use -Euler-Log(z)-sum((-z)^k/(k*k!)).
 * Exact and named source components regenerate during refinement; independent component enclosures
 * determine nearest-even rounding. Positive short calls use bounded native moment interpolation.
 * Either real zero returns positive infinity; positive infinity returns positive zero and negative
 * infinity returns negative infinity. Real-axis NaN propagates, with two NaN Cartesian components.
 * Argument/work limits and ownership,
 * scope, default-precision and threading behaviour follow num2_Ei(); host rounding mode is unchanged.
 */
number2_t num2_E1(const number2_t source);

/**
 * @brief Evaluate the logarithmic integral Li(source)=Ei(Log(source)) with original-source refinement.
 * @param source Borrowed scalar or Cartesian value, unchanged and never retained.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. Positive real arguments retain the real principal
 * value; negative scalars and non-real inputs use the principal logarithm and Ei continuation.
 * Real zero returns the negative-zero limiting value; one returns negative infinity. These limits also
 * admit Cartesian real axes, retaining derivative-signed imaginary zeros. Positive infinity returns
 * itself; NaN propagates, with two NaN components for a Cartesian source. Negative infinity remains unsupported.
 * Cartesian positive real axes retain principal real values with derivative-signed imaginary zeros.
 * Every wider logarithm regenerates exact fractional and named sources. Separate component enclosures
 * decide nearest-even rounding. Bounded short calls use native interpolation; other arguments retain
 * guarded logarithms and Ei's finite argument/work limits, including the65,536-bit work ceiling.
 * These experimental resource limits can reject finite inputs. Defaults and host rounding mode remain
 * unchanged; results honour the calling thread's ordinary scopes. Immutable sources with independent
 * result owners permit reentrant calls; precision-growing constants preserve existing generations.
 */
number2_t num2_Li(const number2_t source);

/**
 * @brief Evaluate the positive real inverse Ei branch and bounded non-real continuations of that germ.
 * @param source Borrowed finite real or Cartesian target, unchanged and never retained.
 * @return Independent positive floating or Cartesian owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Original exact fractions and named constants
 * regenerate before wider work. A forward interval and local derivative bound enclose the inverse
 * before nearest-even rounding; successive Newton agreement only schedules refinement. Roots must
 * remain within the forward Ei resources and below2^20, with a 65536-bit working ceiling. Real-axis
 * Cartesian inputs retain their container with a positive imaginary zero, using the widest stored
 * component precision rather than the calling default. A conservative derivative-scaled neighbourhood
 * retains the local fast path; its real germ centre must be below256. Larger non-real targets may use
 * the convex root domain Re(z)>0, |Im(z)|<1, where Re(Ei'(z))>0 proves uniqueness. A forward-residual
 * contraction ball must remain in its admitted domain before component rounding. Tiny imaginary
 * targets retain separate even/odd Cauchy remainders. Other branches and non-finite endpoints remain
 * unsupported; exhausted finite work may return ERANGE. These experimental resource bounds
 * can reject finite targets. Defaults and host rounding mode remain unchanged; ordinary numerical
 * scopes apply and immutable inputs with separately owned results permit reentrant calls.
 */
number2_t num2_invEi(number2_t source);

/**
 * @brief Evaluate the positive real inverse E1 branch and bounded non-real continuations of that germ.
 * @param source Borrowed positive finite real target, or an admitted Cartesian target with positive real part.
 * The source is unchanged and never retained.
 * @return Independent floating or Cartesian owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Non-positive target real parts fail with EDOM;
 * zero's infinite limiting root is unsupported. Beyond the local neighbourhood, a root z=a+ib may
 * be certified in the convex domain |b|<1, a>b*b/(1-b*b), where Re(-E1'(z))>0 proves uniqueness.
 * The entire final residual ball must lie inside this domain. Original-target recapture, derivative and
 * residual certification, Cartesian zero/budget policy, finite work limits, scope ownership, unchanged defaults and host mode,
 * and reentrant immutable calls follow num2_invEi().
 */
number2_t num2_invE1(number2_t source);

/**
 * @brief Evaluate the real inverse Li branch above one and bounded principal continuations of that germ.
 * @param source Borrowed finite real or admitted Cartesian target, unchanged and never retained.
 * @return Independent floating or Cartesian owner at effective precision, released with num2_destroy(), or
 * invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. A certified positive Ei root feeds a guarded
 * exponential; the propagated enclosure precedes a single nearest-even final rounding. A result
 * mathematically above one may round to one for a sufficiently negative target. Non-real targets
 * use inverse Ei's local or convex-domain admission and propagate its root ball through the principal exponential;
 * separate component work radii preserve a small imaginary output. The Cartesian zero/budget policy,
 * original-source regeneration, finite resources, scopes, unchanged defaults and host mode, and
 * reentrancy with independent result owners follow num2_invEi().
 */
number2_t num2_invLi(number2_t source);

/**
 * @brief Evaluate normalised sinc(source)=sin(pi*source)/(pi*source), with the unit limit at zero.
 * @param source Borrowed finite real or complex value, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE.
 * Zero returns exact one and integral real arguments return exact zero. Other real results are
 * floating at effective precision; mathematically real axes return scalar owners. Original exact
 * fractions and named constants regenerate during refinement. Integer-turn reduction retains phase
 * before circular work, with component enclosures preceding nearest-even rounding. Real phase tops
 * are limited to32768 and working precision to 65536 bits. Imaginary-axis magnitudes must be below
 * 65536. The current non-axis complex region requires1/64<=|Re(source)|<2 and
 * 1/64<=|Im(source)|<1/2; wider continuation remains unfinished. These experimental resource limits
 * may reject finite values. Defaults and host mode stay unchanged; ordinary scopes apply and
 * immutable inputs with independently owned results permit reentrant calls.
 */
number2_t num2_sinc(number2_t source);

/**
 * @brief Invert normalised sinc on its real decreasing branch, mapping [0,1] to [1,0].
 * @param source Borrowed finite real target in [0,1], unchanged and never retained. A complex target
 * with zero imaginary part uses the same real branch and retains Cartesian storage.
 * @return Independent Number2 owner released with num2_destroy(), or an invalid owner with
 * EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Scalar zero/one targets return exact one/zero. Other results
 * use effective source precision, including an enclosing complex operand's higher-precision zero.
 * Original fractions and named constants regenerate before refinement. Tiny distances from one
 * are retained before floating capture; residual and derivative enclosures decide nearest-even
 * rounding. Real-axis complex results have the opposite imaginary-zero sign to their input.
 * Non-real continuation is unfinished and returns EDOM; guarded work is limited to 65536 bits.
 * Defaults and host rounding remain unchanged, scratch never escapes, ordinary temporary scopes
 * apply, and immutable sources with separately owned results permit reentrant calls.
 */
number2_t num2_invsinc(number2_t source);

/**
 * @brief Evaluate a selected integer branch of Lambert W with native component enclosures.
 * @param branch Borrowed exactly integral real-valued selector within the signed C-int range, unchanged.
 * @param source Borrowed finite scalar or Cartesian target, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Scalar branch zero retains its real domain [-1/e,infinity), and branch minus one its decreasing
 * real domain [-1/e,0), including exact named identities. Other roots admit original coordinate magnitudes at most
 * sixteen. Zero has only the finite principal result. Cartesian axes retain their signed-zero sides;
 * named -pi/2 additionally preserves the corresponding exact imaginary pi/2 identity. Other results
 * use effective source precision, independent of selector precision; exact sources use the default.
 * Original fractions and named values regenerate during refinement. A native local root disk and
 * disjoint phase windows identify the branch before nearest-even component rounding. Work is limited
 * to 65536 bits; unresolved seeds, disks meeting root axes or ambiguous phase windows may return ERANGE.
 * The broader mathematical domain and non-finite results remain unfinished. Source, default precision
 * and host rounding mode remain unchanged. Normal scopes apply; immutable calls are reentrant.
 */
number2_t num2_lambert_Wn(const number2_t branch, const number2_t source);

/**
 * @brief Evaluate the principal Lambert branch W0 on its real domain and a bounded complex region.
 * @param source Borrowed finite scalar or Cartesian target in the branch-zero domain of
 * num2_lambert_Wn(), unchanged and never retained.
 * @return Independent num2_destroy() owner at effective source precision, or invalid with
 * EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Exact inputs use the default precision; original fractions
 * and named constants regenerate during refinement. Named -1/e returns exact minus one, named e
 * returns exact one, and either signed zero retains its sign and storage precision. Named snapshots
 * retain those identities; ordinary rounded approximations do not acquire them. Residual and
 * derivative enclosures precede nearest-even rounding, with guarded work limited to 65536 bits and
 * finite exponential exponent limits. Cartesian and non-real scalar continuations share the
 * local-root and phase-window enclosures of num2_lambert_Wn(), including signed-zero axes and
 * the named -pi/2 identity. Cartesian results retain both Numr components and effective source precision.
 * Original coordinate magnitudes above sixteen are unsupported outside the finite real domain.
 * Defaults and host mode remain unchanged. Normal scopes apply; immutable calls are reentrant.
 */
number2_t num2_lambert_W0(const number2_t source);

/**
 * @brief Evaluate the decreasing real Lambert branch W-1 and its bounded complex continuation.
 * @param source Borrowed finite scalar or Cartesian target in the minus-one domain of
 * num2_lambert_Wn(), unchanged and never retained.
 * @return Independent num2_destroy() owner at effective source precision, or invalid with
 * EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Named -1/e and its named snapshots return exact minus one.
 * Other results retain original source information through native residual/derivative enclosures
 * and nearest-even rounding. Exact inputs use the default precision. Scalar real inputs in [-1/e,0)
 * return the decreasing real root. Other finite roots share num2_lambert_Wn() with label minus one,
 * including signed-zero Cartesian sides. Zero is outside this finite domain and returns EDOM. Guarded
 * work is limited to 65536 bits and finite exponential exponent limits. Defaults and host mode
 * remain unchanged. Normal temporary scopes apply; independent immutable calls are reentrant.
 */
number2_t num2_lambert_Wm1(const number2_t source);

/**
 * @brief Evaluate product log as an alias for the principal Lambert branch W0.
 * @param source Borrowed finite scalar or Cartesian target in the supported W0 domain, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with the errno failures of num2_lambert_W0().
 * Precision, exact named identities, signed zero, resource limits, admitted and unsupported complex
 * domains, temporary scopes and reentrancy are identical to num2_lambert_W0().
 */
number2_t num2_productlog(const number2_t source);

/**
 * @brief Evaluate the entire standard Gaussian cumulative function erfc(-z/sqrt(2))/2.
 * @param source Borrowed valid real or complex source, unchanged and never retained.
 * @return Independent floating or complex owner at the source's effective precision, released with
 * num2_destroy(), or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. Original exact and named sources
 * regenerate on wider retries; independent component enclosures precede nearest-even rounding.
 * Small negative real tails are retained directly, and real-axis imaginary zero signs are preserved.
 * Positive and negative real infinity return one and positive zero respectively. Real-axis NaN
 * propagates, with two NaN components for a Cartesian source; these limits retain effective precision.
 * General complex work uses the forward error family's bounded coordinate region; work and capture
 * budgets are limited to 65,536 bits. These experimental resource limits can reject finite arguments.
 * Defaults and the host rounding mode remain unchanged. Results honour the calling thread's temporary
 * scope; immutable sources with independently owned results permit concurrent calls.
 */
number2_t num2_normal_cdf(const number2_t source);

/**
 * @brief Evaluate the standard Gaussian density exp(-z*z/2)/sqrt(2*pi).
 * @param number Borrowed valid real or complex source, unchanged and never retained.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. Real work carries an explicit error enclosure before
 * final nearest-even rounding; complex work retains guarded agreement rather than a universal rounding
 * certificate. Zero returns a precision-growing named normalisation value. Original exact and named
 * sources regenerate on retries. Defaults remain unchanged; new owners honour the calling thread's
 * temporary scope and independent immutable calls are reentrant.
 * Either real infinity returns positive floating zero; Cartesian imaginary zeros follow the negative
 * real derivative at positive infinity and the positive derivative at negative infinity. Real-axis
 * NaN propagates, with two NaN components for a Cartesian source, at the original effective precision.
 */
number2_t num2_normal_pdf(const number2_t number);

/**
 * @brief Evaluate the analytic standard Gaussian log density -z*z/2-log(2*pi)/2.
 * @param number Borrowed valid real or complex source, unchanged and never retained.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. The unrounded quadratic avoids an intermediate
 * exponential or density owner. Real and Cartesian quadratic work use explicit error enclosures;
 * unresolved complex rounding retains guarded agreement. Zero returns a named maximum which regenerates
 * at larger precision. Defaults remain
 * unchanged; ordinary scopes reclaim new owners and independent immutable calls are reentrant.
 * Either real infinity returns negative infinity. Cartesian imaginary zeros follow the derivative
 * -z; real-axis NaN gives NaN, with two NaN components for a Cartesian source. Limits retain effective precision.
 */
number2_t num2_normal_logpdf(const number2_t number);

/**
 * @brief Invert the standard Gaussian density on its non-negative real branch.
 * @param target Borrowed valid target, unchanged and never retained. The real branch has
 * 0 < target <= 1/sqrt(2*pi); other non-zero targets use the principal complex continuation.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Either real zero returns positive infinity;
 * Cartesian endpoint imaginary zeros reverse sign with the decreasing real inverse. Real-axis NaN
 * propagates, with two NaN Cartesian components. These limits retain effective precision.
 * A proved named maximum gives zero without a tolerance clamp. Real roots enclose the unrounded
 * logarithmic radicand; complex roots use guarded principal logarithm/square-root work, retaining
 * signed-zero branch sides. Sources/defaults remain unchanged, new owners honour temporary scopes,
 * and independent immutable calls are reentrant.
 */
number2_t num2_normal_pdfinv(number2_t target);

/**
 * @brief Invert the analytic standard Gaussian log density on its non-negative real branch.
 * @param target Borrowed valid target, unchanged and never retained. The real branch has
 * target <= -log(2*pi)/2; other targets use the principal complex square-root continuation.
 * @return Independent floating or complex owner at effective precision, released with num2_destroy(),
 * or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE. A proved named maximum gives zero without comparing
 * rounded approximations. Real roots carry an explicit radicand enclosure; separated bounded complex
 * roots also use an enclosure, with guarded agreement elsewhere and signed-zero branch sides.
 * Original exact and named targets regenerate on
 * retries; defaults remain unchanged, scopes reclaim new owners and immutable calls are reentrant.
 * Negative real infinity returns positive infinity; Cartesian endpoint imaginary zeros reverse sign.
 * Real-axis NaN propagates, with two NaN Cartesian components, at the original effective precision.
 */
number2_t num2_normal_logpdfinv(number2_t target);

/**
 * @brief Evaluate real log-Gamma where Gamma is positive, or its analytic non-real continuation.
 * @param number Borrowed valid real or complex value, unchanged and never retained; complex
 * storage is retained. Non-real values use the branch cut along the non-positive real axis.
 * @return Independent floating or complex owner released with num2_destroy(), or invalid with EINVAL,
 * EDOM for real poles/negative gamma, or ENOMEM/EOVERFLOW/ERANGE. Exact arguments 1 and 2
 * give positive floating zero. Native absolute error bounds preserve cancellation near both zeros;
 * original exact and named sources are recaptured on retries. Defaults are unchanged and immutable
 * independent calls are reentrant. Non-real logarithms retain continuous phase, rather than reducing
 * the imaginary part modulo a turn. Native complex recurrence/reflection uses bounded component
 * enclosures or guarded rounded agreement below63,872 working bits; this is not a universal certificate and exhausted
 * work limits report ERANGE. Scalar NaN propagates; either signed scalar infinity returns positive
 * infinity by the log-Gamma classified convention. Complex infinities remain unsupported.
 */
number2_t num2_lgamma(const number2_t number);

/**
 * @brief Invert log Gamma on its increasing positive real branch or its selected non-real continuation.
 * @param number Borrowed finite real target at least log Gamma's positive-argument minimum, or
 * non-real target, unchanged and never retained. A real-valued complex container retains its real branch.
 * @return Independent floating or complex root, real roots at or above the positive digamma zero,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Target zero
 * returns floating two. This uses the logarithmic target directly, avoiding an overflowing intermediate
 * exponential. Turning-point/domain and monotone-residual bounds precede acceptance; every retry
 * recaptures the original source. Scalar NaN and either infinity return an owned NaN; finite-domain
 * errors still report EDOM. Non-real work uses the original logarithmic target directly; it retains
 * num2_gammainv()'s selected analytic germ, experimental guarded agreement and numerical resource
 * limits. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_lgammainv(const number2_t number);

/**
 * @brief Invert log Gamma on its decreasing positive real branch or selected non-real continuation.
 * @param number Borrowed finite real target at least log Gamma's positive-argument minimum, or
 * non-real target, unchanged and never retained. A real-valued complex container retains its real branch.
 * @return Independent floating or complex root, real roots at or below the positive digamma zero,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Target
 * zero returns floating one. Native residual and turning-point bounds decide the branch, real domain
 * and final rounding without exponentiating the target. Exact/named sources regenerate on retries,
 * defaults are unchanged and new owners honour the calling thread's temporary scope. Scalar NaN
 * and either infinity return an owned NaN; finite-domain errors still report EDOM.
 * Non-real work refines the original logarithmic target. Imaginary magnitudes at least two use a
 * bounded coarse predictor/corrector from the real lower root, or a half-point anchor when that real
 * inverse is unavailable. Exhausted paths report ERANGE; an unrepresentable inverse exponent reports
 * EOVERFLOW. The coarse path only seeds the final original-target refinement. Non-real residual,
 * higher-guard agreement and precision limits follow num2_gammainv(); they are experimental rather
 * than a universal branch or correct-rounding certificate. Immutable independent calls are reentrant.
 */
number2_t num2_lgammainv_m1(const number2_t number);

/**
 * @brief Evaluate digamma, the logarithmic derivative Gamma'(z)/Gamma(z).
 * @param number Borrowed valid real or Cartesian value, unchanged and never retained; a zero imaginary
 * component is accepted and its real-valued container retained.
 * @return Independent floating or complex owner released with num2_destroy(), or invalid with EINVAL,
 * EDOM for non-positive integer poles, or ENOMEM/EOVERFLOW/ERANGE. Real recurrence and exact fractional
 * reflection use explicit rounding enclosures at effective precision. Cartesian original offsets survive
 * capture; bounded Cartesian work carries absolute component radii through cancellation. Other work
 * requires independently widened agreement and remains experimental, without universal certification.
 * Non-real trial real coordinates have finite binary64 coarse magnitudes. Large imaginary magnitudes
 * admit zero-shift left sectors using a whole-line remainder majorant; other prefixes are validated
 * against 16384 before integer conversion. Left-sector tails retain the 32768-term arithmetic bound
 * and request wider work when the bound starts growing or the current term budget is insufficient.
 * The wider endpoint can select a positive recurrence; exhaustion of the final budget reports ERANGE.
 * Positive coordinates beyond the working boundary need no recurrence shifts. Low orders zero through
 * three use original-offset cotangent reflection for real coordinates at most minus64 and imaginary
 * magnitude below32. Exact reductions preserve distances from integers and half-integers before capture;
 * ordinary dyadics lend all stored phase bits. Squared cosecants retain exponentially small values, and
 * a non-cancelling polynomial norm retains the rounding allowance through cancellation. This path still
 * requires independently widened agreement. Final precision is at most63648 bits and guarded work
 * through63840 bits. Further refinement can exhaust resources. Exact/named sources regenerate on
 * every retry; defaults are unchanged and immutable calls are reentrant. Scalar positive infinity
 * returns positive infinity; scalar negative infinity and NaN return an owned NaN. Complex non-finite
 * arguments remain unsupported.
 */
number2_t num2_digamma(const number2_t number);

/**
 * @brief Evaluate principal q-digamma, the logarithmic derivative of q-Gamma.
 * @param q Borrowed positive real or non-zero Cartesian base away from the unit circle, unchanged
 * and never retained; real one selects the implemented ordinary real/Cartesian digamma domain.
 * @param z Borrowed real or Cartesian argument away from the selected branch's poles, unchanged
 * and never retained. Real non-positive integral arguments are poles for positive real bases.
 * @return Independent floating or Cartesian owner at the widest effective input precision,
 * released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Original
 * distances from one and poles survive refinement. Bases above one use reciprocal-base continuation.
 * Short paths require common enclosure endpoint roundings; general work requires two guarded final
 * roundings to agree and retains its experimental agreement policy. Absolute
 * real arguments above 1024, guarded budgets above the finite limit and million-term real or
 * hundred-thousand-term complex series exhaustion are resource failures. Unity-base continuation uses
 * num2_digamma()'s Cartesian coordinate limits and the widest original input budget. Defaults and host
 * mode are unchanged; independent immutable calls are reentrant.
 */
number2_t num2_qdigamma(const number2_t q, const number2_t z);

/**
 * @brief Invert digamma on its positive real branch or selected non-real analytic continuation.
 * @param number Borrowed valid finite real or complex target, unchanged and never retained. A zero
 * imaginary component retains its real branch and complex container.
 * @return Independent floating or complex owner at effective precision, real roots strictly positive, released
 * with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Every finite real target
 * has exactly one positive root. Progressive Newton work only locates the root; a native monotone
 * residual enclosure establishes the final nearest-even rounding. Original exact and named targets
 * regenerate during retries. Scalar NaN and either infinity return an owned NaN; finite-domain
 * errors still report EDOM. Defaults are unchanged and independent immutable calls are reentrant.
 * Non-real work uses native forward and slope orders, with bounded coarse continuation from the
 * real inverse or an anchor at two. Progressive original-target refinement, scaled residuals and
 * independently guarded roundings decide acceptance. These experimental checks are not universal
 * branch or correct-rounding proofs. Final non-real precision is limited to63000 bits and guarded
 * work to63744; exhausted paths and derivative resources report ERANGE. New owners honour scopes.
 */
number2_t num2_digammainv(const number2_t number);

/**
 * @brief Evaluate trigamma, the first derivative of digamma.
 * @param number Borrowed valid real or Cartesian value, unchanged and never retained; a real-valued
 * Cartesian container is retained.
 * @return Independent floating or complex owner released with num2_destroy(), or invalid with EINVAL,
 * EDOM for non-positive integer poles, or ENOMEM/EOVERFLOW/ERANGE. Real differentiated expansions enclose
 * the result at effective precision. Cartesian work shares num2_digamma()'s trial coordinate and guarded
 * precision limits, retaining original offsets. Bounded work uses absolute rounding radii; other work
 * requires two widened rounded results to agree and remains experimental. Sources regenerate on refinement;
 * no identity is inferred from rounded digits, defaults are unchanged and immutable calls are reentrant.
 * Scalar positive infinity returns positive floating zero; scalar negative infinity and NaN return
 * an owned NaN. These conventions do not extend to complex non-finite arguments.
 */
number2_t num2_trigamma(const number2_t number);

/**
 * @brief Invert trigamma on its positive real branch or selected non-real analytic continuation.
 * @param number Borrowed strictly positive finite real target or non-real target, unchanged and
 * never retained. A zero imaginary component retains its real branch and container.
 * @return Independent floating or complex owner at effective precision, real roots strictly positive, released
 * with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Zero and negative targets
 * are outside the real branch. Native differentiated Gamma coefficients and a monotone residual bound
 * establish final rounding; exact and named targets regenerate on retries. New owners honour the
 * calling thread's scope, defaults remain unchanged and independent immutable calls are reentrant.
 * Scalar NaN and either infinity return an owned NaN; finite-domain errors still report EDOM.
 * Non-real work shares num2_digammainv()'s original-target capture, bounded continuation, independent
 * higher guards, precision limits and experimental agreement policy, using forward order one and
 * slope order two. These checks do not establish global branch uniqueness.
 */
number2_t num2_trigammainv(const number2_t number);

/**
 * @brief Evaluate tetragamma, the second derivative of digamma.
 * @param number Borrowed valid real or Cartesian value, unchanged and never retained; a real-valued
 * Cartesian container is retained.
 * @return Independent floating or complex owner released with num2_destroy(), or invalid with EINVAL,
 * EDOM for non-positive integer poles, or ENOMEM/EOVERFLOW/ERANGE. Real error bounds retain cancellation
 * across reflection; half-integer cotangent terms vanish exactly. Cartesian work shares num2_digamma()'s
 * trial coordinate and guarded precision limits, retaining original pole distances. Bounded work uses
 * absolute rounding radii; other work requires independently widened agreement and remains experimental.
 * Sources regenerate on every retry, defaults remain unchanged and immutable calls are reentrant.
 * Scalar positive infinity returns negative floating zero; scalar negative infinity and NaN return
 * an owned NaN. Complex non-finite arguments remain unsupported.
 */
number2_t num2_tetragamma(const number2_t number);

/**
 * @brief Invert tetragamma on its positive real branch or selected non-real analytic continuation.
 * @param number Borrowed strictly negative finite real target or non-real target, unchanged and
 * never retained. A zero imaginary component retains its real branch and container.
 * @return Independent floating or complex owner at effective precision, real roots strictly positive, released
 * with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Zero and positive targets
 * lie outside this branch. Native differentiated Gamma work locates the unique positive root; a
 * monotone residual enclosure decides final nearest-even rounding independently of Newton slopes.
 * Exact and named targets regenerate during retries, defaults remain unchanged and separate immutable
 * calls are reentrant. New owners honour the calling thread's temporary scope. Scalar NaN and either
 * infinity return an owned NaN; finite-domain errors still report EDOM.
 * Non-real work shares num2_digammainv()'s bounded continuation and experimental guarded agreement,
 * with forward order two and slope order three. Exhausted paths report ERANGE, including the tested
 * near-axis targets 1+/-1e-30i. Global inverse-branch and universal correct-rounding proofs remain open.
 */
number2_t num2_tetragammainv(const number2_t number);

/**
 * @brief Evaluate an integral-order derivative of digamma.
 * @param order Non-negative derivative order; zero, one and two select digamma, trigamma and tetragamma.
 * @param number Borrowed valid real or Cartesian value, unchanged and never retained; a real-valued
 * Cartesian container is retained. Genuinely non-real arguments also admit higher integral orders.
 * @return Independent floating or Cartesian owner released with num2_destroy(), or invalid
 * with EINVAL, EDOM for non-positive integer poles, or ENOMEM/EOVERFLOW/ERANGE. Native real recurrence,
 * positive-series bounds and differentiated Bernoulli remainders enclose the result at effective precision.
 * Negative real fractional reduction avoids traversing preceding poles. Cartesian derivatives share
 * num2_digamma()'s trial coordinate and guarded precision limits. Low orders use immutable differentiated
 * coefficients; higher orders advance normalised coefficients without constructing huge factorials.
 * Rapidly decaying orders may use a direct reciprocal sum with an integral remainder bound.
 * Balanced bounded work through order4096 uses an absolute normwise enclosure; other work retains
 * independently widened agreement, without a universal rounding certificate. Original pole offsets,
 * tiny transverse components and both coordinate precisions survive refinement. Exhausted resources
 * can report ERANGE. Exact/named sources regenerate on refinement, defaults remain
 * unchanged and immutable calls are reentrant. Scalar NaN and negative infinity return an owned NaN.
 * At scalar positive infinity, order zero returns positive infinity; positive orders return signed
 * floating zero, positive for odd orders and negative for even orders, including UINT_MAX.
 */
number2_t num2_polygamma(unsigned int order, const number2_t number);

/**
 * @brief Return the exponential.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_exp(const number2_t number);

/**
 * @brief Return the exponential minus one, avoiding cancellation near zero.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_expm1(const number2_t number);

/**
 * @brief Return the base-two exponential.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_exp2(const number2_t number);

/**
 * @brief Return the base-ten exponential.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_exp10(const number2_t number);

/**
 * @brief Return the principal natural logarithm.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_log(const number2_t number);

/**
 * @brief Return the principal logarithm of one plus the input.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_log1p(const number2_t number);

/**
 * @brief Return the principal base-two logarithm.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_log2(const number2_t number);

/**
 * @brief Return the principal base-ten logarithm.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_log10(const number2_t number);

/**
 * @brief Return the principal order-one polylogarithm Li1(z)=-log(1-z).
 * @param number Borrowed valid real or complex value, unchanged and never retained.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW.
 * The cancellation-safe log1p kernel retains small inputs and exact distances to the branch point at one.
 * A real value above one follows -log(1-z); explicit complex signed zeros select the corresponding
 * limiting branch. The pole at one is rejected by the current finite-only implementation. Results use
 * effective precision, named sources regenerate and independent immutable calls are reentrant. Guarded
 * refinement is experimental accuracy evidence, not a universal correct-rounding certificate.
 */
number2_t num2_polylog1(const number2_t number);

/**
 * @brief Evaluate the defining generalised hypergeometric series with native real or Cartesian arithmetic.
 * @param upper Borrowed array of upper_count live finite parameters, unchanged; NULL is allowed for zero count.
 * @param upper_count Number of upper parameters; array and scratch-size arithmetic must fit size_t.
 * @param lower Borrowed array of lower_count live finite parameters, unchanged; NULL is allowed for zero count.
 * @param lower_count Number of lower parameters; denominator poles encountered before termination are rejected.
 * @param argument Borrowed live finite real or Cartesian argument, unchanged and never retained.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * The widest effective operand precision selects floating results; exact terminating polynomials retain
 * exact components. Non-terminating series require p<=q, or p=q+1 inside the open unit disk. Analytic
 * continuation outside the defining region is pending. Work is limited to200000 terms,63840 bits and
 * 32768 guard bits. Original exact/named components regenerate on refinement; Cartesian containers survive.
 * Bounded fixed-grid recurrences enclose coefficient, quotient, term and geometric-tail errors. Other numerical
 * paths use conditioning allowances and two widened endpoint decisions. The general guarded policy is
 * experimental rather than a universal correct-rounding certificate. No inputs, defaults or host modes change;
 * no array is retained after return, ordinary scopes own the result and immutable calls are reentrant.
 */
number2_t num2_hypergeometric_pFq(const number2_t *upper, size_t upper_count,
                                const number2_t *lower, size_t lower_count, const number2_t argument);

/**
 * @brief Evaluate Appell F1 through the shared native Lauricella F_D implementation.
 * @param a Borrowed common upper parameter; unchanged and never retained.
 * @param b1 Borrowed upper parameter associated with x; unchanged and never retained.
 * @param b2 Borrowed upper parameter associated with y; unchanged and never retained.
 * @param c Borrowed lower parameter; poles through a required finite degree are rejected.
 * @param x Borrowed first argument; unchanged and never retained.
 * @param y Borrowed second argument; unchanged and never retained.
 * @return Independent owner released with num2_destroy() or a surrounding NUM2_SCOPE; invalid
 * with EINVAL/EDOM/ERANGE/ENOMEM/EOVERFLOW for invalid sources, poles, unsupported range or exhausted
 * work. Bounded terminating exact sources retain exact polynomials. Ordinary finite polynomial inputs
 * retain every source digit before final rounding; named inputs regenerate during wider refinement.
 * General series work requires Re(c)>=1/2, argument one-norms below1/2 and a, c and total b
 * one-norms below256. The identity a=c, excluding non-positive real integers, uses a product of
 * principal powers and removes the restriction on c. Selected checks include arguments through7/16
 * and parameter one-norms through128. The greatest stored input precision selects the result;
 * all-exact numerical work uses the default. Cartesian containers retain their representation.
 * Final significant precision is bounded by8192. Endpoint decisions and independently wider agreement
 * remain experimental rather than universal rounding certification. Independent immutable calls are
 * reentrant; defaults, host rounding and source owners remain unchanged.
 */
number2_t num2_appell_F1(const number2_t a, const number2_t b1, const number2_t b2, const number2_t c,
                         const number2_t x, const number2_t y);

/**
 * @brief Evaluate Appell F2(a;b1,b2;c1,c2;x,y) with native real or Cartesian arithmetic.
 * @param a Borrowed common upper parameter, unchanged and never retained.
 * @param b1 Borrowed upper parameter associated with x, unchanged.
 * @param b2 Borrowed upper parameter associated with y, unchanged.
 * @param c1 Borrowed lower parameter associated with x; required poles are rejected.
 * @param c2 Borrowed lower parameter associated with y; required poles are rejected.
 * @param x Borrowed first argument, unchanged and never retained.
 * @param y Borrowed second argument, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ERANGE/ENOMEM/EOVERFLOW.
 * Bounded termination through total degree64 retains exact results for exact sources. Ordinary finite
 * polynomials retain complete source digits before rounding; named sources regenerate on refinement.
 * Initial infinite work requires active lower real parts>3/4, source one-norms and upper sums<32,
 * and(4/3)(|x|_1+|y|_1)<1/2. Broad continuation remains pending. Every original source contributes its
 * precision and Cartesian policy, including inactive axes. Final floating precision is at most8192.
 * Error endpoints precede publication; selected qualification is separate from public-name availability.
 * Caller-owned inputs, defaults and host modes remain unchanged; independent immutable calls are reentrant.
 */
number2_t num2_appell_F2(number2_t a, number2_t b1, number2_t b2, number2_t c1, number2_t c2,
                         number2_t x, number2_t y);

/**
 * @brief Evaluate Appell F3(a1,a2;b1,b2;c;x,y) with separate upper lists for each axis.
 * @param a1 Borrowed first upper parameter associated with x, unchanged.
 * @param a2 Borrowed first upper parameter associated with y, unchanged.
 * @param b1 Borrowed second upper parameter associated with x, unchanged.
 * @param b2 Borrowed second upper parameter associated with y, unchanged.
 * @param c Borrowed common lower parameter; poles required before termination are rejected.
 * @param x Borrowed first argument, unchanged and never retained.
 * @param y Borrowed second argument, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ERANGE/ENOMEM/EOVERFLOW.
 * Finite work requires both active axes to terminate with total degree through64. Initial infinite
 * work requires Re(c)>3/4, source one-norms and upper sums<32, and(4/3)max(|x|_1,|y|_1)<1/2.
 * The defining convolution handles the auxiliary x+y=0 recurrence singularity. Remaining precision,
 * exactness, source regeneration, ownership, endpoint and threading policies match num2_appell_F2().
 * No source, default or host rounding mode changes; broad continuation and full qualification remain pending.
 */
number2_t num2_appell_F3(number2_t a1, number2_t a2, number2_t b1, number2_t b2, number2_t c,
                         number2_t x, number2_t y);

/**
 * @brief Evaluate Appell F4(a,b;c1,c2;x,y) with two common upper parameters.
 * @param a Borrowed first common upper parameter, unchanged and never retained.
 * @param b Borrowed second common upper parameter, unchanged and never retained.
 * @param c1 Borrowed lower parameter associated with x; required poles are rejected.
 * @param c2 Borrowed lower parameter associated with y; required poles are rejected.
 * @param x Borrowed first argument, unchanged and never retained.
 * @param y Borrowed second argument, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ERANGE/ENOMEM/EOVERFLOW.
 * Either non-positive integral upper parameter through-64 terminates the total-degree polynomial.
 * Initial infinite work requires active lower real parts>3/4, source one-norms and upper sums<32,
 * and(4/3)(sqrt(|x|_1)+sqrt(|y|_1))^2<1/2. Remaining precision, exactness, source regeneration,
 * ownership, endpoint and threading policies match num2_appell_F2(). Broader continuation is pending;
 * no source, default or host rounding mode changes and independent immutable calls are reentrant.
 */
number2_t num2_appell_F4(number2_t a, number2_t b, number2_t c1, number2_t c2, number2_t x, number2_t y);

/**
 * @brief Evaluate the Lauricella F_D series using its native total-degree generating recurrence.
 * @param a Borrowed common upper parameter; unchanged and never retained.
 * @param b Borrowed array of variable_count upper parameters; NULL is permitted only for zero count.
 * @param c Borrowed lower parameter; required denominator poles are rejected.
 * @param x Borrowed array of variable_count arguments; NULL is permitted only for zero count.
 * @param variable_count Number of readable entries in both arrays, from zero through16.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ERANGE/ENOMEM/EOVERFLOW.
 * Zero active variables give one. Zero arguments or zero upper parameters remove their variables;
 * every original operand still contributes its precision and Cartesian presentation policy.
 * Non-positive integral a through-64, or bounded termination of every active upper parameter with
 * total degree through64, selects exact generating-polynomial work. Poles beyond that degree are
 * irrelevant. Other admission, precision, ownership, rounding and threading rules match num2_appell_F1().
 * Sources and array addresses remain borrowed for the call only; no default or host-mode change occurs.
 */
number2_t num2_lauricella_F(const number2_t a, const number2_t *b, const number2_t c,
                            const number2_t *x, size_t variable_count);

/**
 * @brief Evaluate principal Bessel J from native entire-series and Gamma arithmetic.
 * @param order Borrowed finite real or Cartesian order, unchanged and never retained.
 * @param argument Borrowed finite argument, unchanged; a negative real axis takes the principal power bank.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Negative integral orders use J(-n,z)=(-1)^n J(n,z). Defined zero-argument limits retain exact zero or one;
 * other results use the widest effective input precision and preserve Cartesian containers. Small real
 * integral orders use directed fixed-grid terms; wider real recurrences retain an absolute error radius.
 * Low half orders use circular closed forms and non-real prefactors share log-space work. Each coordinate
 * of the order is bounded by1000. Closed orders ±1/2 and ±3/2 accept larger finite arguments;
 * other argument coordinates are bounded by1000. Final precision is at most63000 bits and guarded work at
 * most63840 bits. Original exact/named values regenerate on refinement. Guarded rounded agreement is
 * experimental, not a universal rounding certificate. Defaults, inputs and host mode remain unchanged;
 * calling-thread scopes apply and independent immutable calls are reentrant. The bounded warm timing
 * cohort passes its gate; unrestricted-domain and cold-performance qualification remain open.
 */
number2_t num2_bessel_J(const number2_t order, const number2_t argument);

/**
 * @brief Evaluate principal modified Bessel I from native entire-series and Gamma arithmetic.
 * @param order Borrowed finite real or Cartesian order, unchanged and never retained.
 * @param argument Borrowed finite argument, unchanged; a negative real axis takes the principal power bank.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Negative integral orders use I(-n,z)=I(n,z). Defined zero-argument limits retain exact zero or one;
 * other results use the widest effective input precision and preserve Cartesian containers. Small real
 * integral orders use directed fixed-grid terms; wider real recurrences retain an absolute error radius.
 * Low half orders use hyperbolic closed forms and non-real prefactors share log-space work. Each coordinate
 * of the order is bounded by1000. Closed orders ±1/2 and ±3/2 accept larger finite arguments;
 * other argument coordinates are bounded by1000. Final precision is at most63000 bits and guarded work at
 * most63840 bits. Original exact/named values regenerate on refinement. Guarded rounded agreement is
 * experimental, not a universal rounding certificate. Defaults, inputs and host mode remain unchanged;
 * calling-thread scopes apply and independent immutable calls are reentrant. The bounded warm timing
 * cohort passes its gate; unrestricted-domain and cold-performance qualification remain open.
 */
number2_t num2_bessel_I(const number2_t order, const number2_t argument);

/**
 * @brief Evaluate principal Bessel Y for real or Cartesian orders and arguments.
 * @param order Borrowed finite cylinder order, unchanged and never retained.
 * @param argument Borrowed finite coordinate; signed Cartesian zeros select the negative-real cut bank.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Integer orders use a harmonic-weighted series and finite polynomial; positive real coordinates have
 * an explicit final error enclosure. Negative integer orders retain their parity. Negative half orders
 * have exact zero limits at zero; other zero arguments report EDOM. Non-integer orders use principal
 * connection formulas with original distances from integer/half-integer orders retained. The widest
 * effective input precision applies and Cartesian containers survive real results. Order coordinates
 * are bounded by1000. Orders ±1/2 and ±3/2 accept larger finite arguments; other argument coordinates
 * are bounded by1000. Final precision is bounded by63000 and work by63840 bits. General guarded agreement
 * is experimental, not a universal rounding certificate. Scopes apply; defaults and host modes remain
 * unchanged, immutable calls are reentrant and accuracy/performance qualification is pending.
 */
number2_t num2_bessel_Y(const number2_t order, const number2_t argument);

/**
 * @brief Evaluate principal modified Bessel K for real or Cartesian orders and arguments.
 * @param order Borrowed finite cylinder order, unchanged and never retained.
 * @param argument Borrowed finite non-zero coordinate; signed Cartesian zeros select the negative-real cut bank.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Integer orders share harmonic and polynomial work; K(-n,z)=K(n,z). Half orders use an exponential
 * times an exact finite polynomial. Non-integer orders retain original distances from the connection
 * formula's removable order poles. Positive real integer cases enclose final rounding; general
 * guarded agreement is experimental. The widest effective precision applies and Cartesian containers
 * survive real results. Order coordinates are bounded by1000. Exact half-integer orders accept larger
 * finite arguments; other argument coordinates are bounded by1000. Final precision is bounded by63000
 * and work by63840 bits.
 * Scopes apply; defaults and host mode stay unchanged and immutable calls are reentrant.
 * Accuracy, complete-domain and performance qualification remain pending.
 */
number2_t num2_bessel_K(const number2_t order, const number2_t argument);

/**
 * @brief Evaluate principal lower-case Lommel s using Number's historical capital-S API spelling.
 * @param mu Borrowed finite first parameter, unchanged and never retained.
 * @param nu Borrowed finite second parameter, unchanged and never retained.
 * @param argument Borrowed finite coordinate; signed Cartesian zeros retain the negative-real cut bank.
 * @return Independent num2_destroy() owner at the widest effective input precision, or invalid with
 * EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Parameter poles mu+1+nu=-2k or mu+1-nu=-2k, k>=0, report EDOM.
 * Real cylinder recurrences have final enclosures; complex work multiplies a native1F2 series by its
 * principal leading power. Original ordinary parameter coordinates become
 * exact dyadic ratios before shifted-parameter classification; named coordinates regenerate during
 * refinement. Defined zero-argument limits and explicit Cartesian containers are preserved. Coordinates
 * currently have magnitude at most1000, final precision at most63000 bits and guarded work at most63800.
 * Outside the positive-parameter region, non-zero ordinary parameter coordinates below2^-63800 exceed
 * the admitted exact-offset resource budget.
 * Guarded rounded agreement is experimental, not a universal rounding certificate. Scopes apply; inputs,
 * defaults and host mode remain unchanged and independent immutable calls are reentrant. Broader accuracy
 * and performance qualification remains pending.
 */
number2_t num2_lommel_S(const number2_t mu, const number2_t nu, const number2_t argument);

/**
 * @brief Evaluate principal ordinary Struve H from native entire-series and Gamma arithmetic.
 * @param order Borrowed finite real or Cartesian cylinder order, unchanged and never retained.
 * @param argument Borrowed finite coordinate, unchanged; a negative real cut follows its principal power bank.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Negative half-integer orders reduce to Bessel J before reciprocal-Gamma zeros arise. Other cases
 * compose a native1F2 series and its normalising coefficient. Defined zero limits remain exact except
 * order minus one, whose2/pi value is rounded at the widest effective input precision. Cartesian
 * containers survive real results. Order coordinates are bounded by1000. Orders -3/2, -1/2 and 1/2
 * accept larger finite arguments; other argument coordinates are bounded by1000 in magnitude. Final
 * precision by63000 and work by63840 bits. Original exact/named inputs regenerate on refinement;
 * general guarded agreement is experimental, not a universal rounding certificate. Scopes apply;
 * defaults and host mode remain unchanged, and immutable calls are reentrant. The bounded warm cohort
 * passes its gate; cold/full-domain and whole-replacement qualification remain open.
 */
number2_t num2_struve_H(const number2_t order, const number2_t argument);

/**
 * @brief Evaluate principal modified Struve L through the shared native cylinder series.
 * @param order Borrowed finite real or Cartesian cylinder order, unchanged and never retained.
 * @param argument Borrowed finite coordinate, unchanged; a negative real cut follows its principal power bank.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Negative half-integer orders reduce to Bessel I before reciprocal-Gamma zeros arise. Other cases
 * compose a native1F2 series and its normalising coefficient. Defined zero limits remain exact except
 * order minus one, whose2/pi value is rounded at the widest effective input precision. Cartesian
 * containers survive real results. Order coordinates are bounded by1000. Orders -3/2, -1/2 and 1/2
 * accept larger finite arguments; other argument coordinates are bounded by1000 in magnitude. Final
 * precision by 63000 and work by 63840 bits. Original exact/named inputs regenerate on refinement;
 * general guarded agreement is experimental, not a universal rounding certificate. Scopes apply;
 * defaults and host mode remain unchanged, and immutable calls are reentrant. The bounded warm cohort
 * passes its gate; cold/full-domain and whole-replacement qualification remain open.
 */
number2_t num2_struve_L(const number2_t order, const number2_t argument);

/**
 * @brief Evaluate Riemann zeta by a native guarded Euler--Maclaurin expansion.
 * @param source Borrowed finite exponent or scalar classified value, unchanged and never retained.
 * @return Independent real or complex owner released with num2_destroy(), or invalid with EDOM at
 * the pole and ERANGE on exhausted finite work/precision bounds. Source precision selects the result;
 * exact sources use the current default. Shared immutable coefficient generations are thread-safe.
 * Scalar positive infinity returns an owned floating one; negative infinity and NaN return an owned
 * NaN. These limits retain physical source precision without the finite8192-bit work cap. Non-finite
 * Cartesian continuations remain unsupported. Rounded agreement is experimental, not universal correct rounding.
 */
number2_t num2_zeta(const number2_t source);

/**
 * @brief Evaluate the analytic first derivative of Riemann zeta with native arithmetic.
 * @param source Borrowed finite exponent or scalar classified value, unchanged and never retained.
 * @return Independent owner released with num2_destroy(), or invalid with the same pole, resource,
 * precision and ownership rules as num2_zeta(). Scalar positive infinity returns an owned positive
 * floating zero, matching Number; scalar negative infinity and NaN return an owned NaN. Classified
 * limits retain physical source precision without the finite work cap. Independent immutable calls are reentrant.
 */
number2_t num2_zetap(const number2_t source);

/**
 * @brief Evaluate Hurwitz zeta with a positive real shift using independent native arithmetic.
 * @param exponent Borrowed finite real or Cartesian exponent, unchanged and never retained; one is the pole.
 * @param shift Borrowed strictly positive real shift, unchanged and never retained; Cartesian real storage is allowed.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. The wider
 * stored operand precision selects the result; two exact operands use the default. Real shifts are currently
 * bounded above by 2^128, general exponent coordinates by64 and1024 respectively, and final precision by8192 bits.
 * Positive real exponents extend through4096; integral values additionally have a reciprocal-power shortcut.
 * Complex shift continuation remains unfinished. Cartesian containers survive real-valued results. Original
 * exact and named inputs regenerate on every refinement. Analytic tails precede experimental wider agreement;
 * this is not universal rounding certification. Defaults and host mode remain unchanged; calls are reentrant.
 */
number2_t num2_zetah(const number2_t exponent, const number2_t shift);

/**
 * @brief Evaluate the native Lerch transcendent Phi(z,s,a) from original numerical sources.
 * @param z Borrowed finite scalar or Cartesian series argument, unchanged and never retained.
 * @param s Borrowed finite scalar or Cartesian order, unchanged and never retained.
 * @param a Borrowed finite scalar or Cartesian shift, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Non-positive integer orders through minus64 use rational generating functions, retaining exact
 * arithmetic for exact inputs and rounding ordinary stored inputs only at the final quotient. Named
 * operands regenerate during guarded refinement. Other admitted inputs require |z|<.99 and |s|,|a|<=128;
 * non-positive real shifts are excluded and at most 65536 terms are used. Zero argument, zero order and
 * unit argument use their power, geometric and Hurwitz identities with those constituent precision rules.
 * General disk results use the greatest stored input precision, or the default when all inputs are exact,
 * through 8192 bits; original shifts near negative integer poles retain their distance before capture.
 * Real-valued Cartesian containers survive. Analytic truncation bounds accompany conservative arithmetic
 * allowances and independent wider agreement, an experimental rather than universal rounding certificate.
 * Selected accuracy and owning-timing evidence is recorded separately. Independent immutable
 * calls are reentrant; host rounding, numerical defaults and all original values remain unchanged.
 */
number2_t num2_lerch_phi(const number2_t z, const number2_t s, const number2_t a);

/**
 * @brief Evaluate the analytic Hurwitz-zeta derivative with respect to its exponent.
 * @param exponent Borrowed finite real or Cartesian exponent, unchanged and never retained; one is the double pole.
 * @param shift Borrowed strictly positive real shift, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with the same domain, resource, precision and ownership
 * rules as num2_zetah(). Shared coefficient generations are synchronised; immutable calls are reentrant.
 * This preserves the existing Number spelling zatahp. Neither defaults nor the host rounding mode changes.
 */
number2_t num2_zatahp(const number2_t exponent, const number2_t shift);

/**
 * @brief Recover the unique positive real shift of Hurwitz zeta at a fixed real exponent above one.
 * @param target Borrowed strictly positive finite real target, unchanged and never retained.
 * @param exponent Borrowed finite real exponent greater than one, unchanged and never retained.
 * @return Independent num2_destroy() root owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * The greater stored operand precision selects the result; two exact operands use the current default.
 * Real-valued Cartesian inputs preserve their container. Original exact and named sources regenerate
 * at guarded work budgets. The initial native domain bounds exponents by4095, shifts by2^128 and final
 * precision by8192 bits. Inverse trigamma and tetragamma enclosures settle fixed exponents two and three;
 * other cases require independently wider root agreement, an experimental rather than universal rounding
 * certificate. Defaults and host rounding remain unchanged; immutable independent calls are reentrant.
 */
number2_t num2_invzetah_a(const number2_t target, const number2_t exponent);

/**
 * @brief Recover the unique real exponent above one of Hurwitz zeta at a fixed real shift at least one.
 * @param target Borrowed positive finite real target; at shift one it must exceed one. Never retained or changed.
 * @param shift Borrowed finite real shift at least one, unchanged and never retained.
 * @return Independent num2_destroy() root owner, or invalid with the precision, ownership and failure
 * rules of num2_invzetah_a(). The initial native finite root range ends at4096. Original near-one
 * differences are formed before capture, and sufficiently large targets have a proved rounded-one
 * endpoint. Other roots retain experimental independently wider agreement. Cartesian storage survives
 * real-valued answers. Neither host rounding nor defaults changes; immutable calls are reentrant.
 */
number2_t num2_invzetah_s(const number2_t target, const number2_t shift);

/**
 * @brief Evaluate Riemann zeta and its analytic first derivative with shared native work.
 * @param source Borrowed finite real/Cartesian exponent or scalar classified value, unchanged and never retained.
 * @param[out] derivative Optional fresh destination receiving an independently owning slope; previous
 * contents are not released. Must not point to the caller's input handle. NULL requests only the value.
 * @return Independent zeta owner, or invalid with EINVAL for invalid input, EDOM at the pole and
 * ENOMEM/EOVERFLOW/ERANGE for failed finite work. Both fresh results are invalid on failure. Destroy
 * each with num2_destroy() or use NUM2_SCOPE(). Both results use the input's effective precision;
 * exact sources use the current default. Cartesian storage survives real-valued results. Original
 * pole offsets are retained before work captures and named identities regenerate on refinement.
 * The guarded expansions can share transient higher-precision Dirichlet powers when their
 * captured complex points agree exactly; their sums and tails retain separate working roundings.
 * Scalar classified inputs share num2_zeta() and num2_zetap() limits, producing independent owners
 * at source precision. Finite precision is currently bounded by8192 bits; guarded agreement is experimental and is
 * not a universal rounding proof. Shared immutable coefficients are thread-safe; independent calls
 * are reentrant and neither defaults nor the host rounding mode change.
 */
number2_t num2_zeta_pair(const number2_t source, number2_t *derivative);

/**
 * @brief Select a non-real Riemann-zeta preimage by height at the supplied target.
 * @param target Borrowed finite target, unchanged and never retained.
 * @param n Borrowed non-zero real integer ordinal: positive above the axis, negative below it.
 * @return Independent complex owner with positive real part, released with num2_destroy(), or invalid
 * with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE when input, ordinal, boundary ordering or refinement fails.
 * Counted solutions exclude real and non-positive-real-part preimages. Ordinals and imaginary heights
 * are bounded by 512 and the right search boundary by 64. Target precision selects the result; the index
 * does not raise it. Original components regenerate at guard precision; no external engine supplies digits.
 * Newton work grows progressively, recapturing the original target at every budget. Only final-budget
 * corrections, box containment and independently widened final rounding agreement can accept a result.
 * Shared immutable coefficients and zero rectangles are synchronised. Each thread also retains at most64
 * copied nonzero-target ordinal certificates, keyed by the complete coarse target-error-ball request;
 * original target digits and both final guarded roots are recomputed on every call. Rounded agreement and native contour
 * allowances remain experimental. Defaults and host modes are unchanged; ordinary temporary scopes apply.
 */
number2_t num2_zetainvn(const number2_t target, const number2_t n);

/**
 * @brief Invert real zeta above one, selecting height index +1 for finite real targets at or below one.
 * @param target Borrowed finite real target, unchanged and never retained.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM for unsupported non-real
 * targets and ERANGE/allocation errors for failed work. The indexed fallback follows num2_zetainvn().
 * Real inversion retains the original target at guard precision. Default precision and host modes are unchanged;
 * shared coefficients are thread-safe and ordinary automatic temporary scopes apply.
 */
number2_t num2_zetainv(const number2_t target);

/**
 * @brief Recover the unique real exponent above one having the supplied negative Riemann-zeta derivative.
 * @param target Borrowed finite strictly negative real target, unchanged and never retained; real-valued
 * Cartesian storage is permitted. Zero and non-real targets are outside this initial real branch.
 * @return Independent num2_destroy() root owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * The stored target precision selects the result; exact targets use the current default. Native paired
 * zeta work supplies the forward derivative. A finite difference only locates Newton steps; independently
 * wider real solves decide acceptance, an experimental rather than universal rounding certificate.
 * The initial finite exponent limit is4096 and final precision8192 bits. Cartesian containers retain both
 * final coordinate budgets. Defaults and host rounding stay unchanged; immutable calls are reentrant.
 */
number2_t num2_zetapinv(const number2_t target);

/**
 * @brief Return the principal inverse of Li1, evaluated as -expm1(-z).
 * @param number Borrowed valid real value or complex value with -pi<Im(z)<pi, unchanged and never retained.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW.
 * Every finite real input is admitted; complex strip boundaries and values outside the strip are rejected.
 * Expm1 preserves near-zero components without subtracting two rounded values near one. Results use
 * effective precision and named sources regenerate. Finite exponent limits still apply. Immutable calls
 * are reentrant; guarded refinement does not provide a universal correct-rounding certificate.
 */
number2_t num2_polylog1inv(const number2_t number);

/**
 * @brief Evaluate the principal dilogarithm Li2(source) with native component enclosures.
 * @param source Borrowed finite scalar or Cartesian value, unchanged and never retained.
 * @return Independent num2_destroy() floating/complex owner at effective source precision, or an invalid
 * owner with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Scalar real arguments through one retain real
 * output, including signed zero; larger scalars use the principal negative imaginary coordinate
 * -pi*log(source). Explicit Cartesian real axes retain both coordinates: above one, a positive
 * imaginary zero selects the upper bank and a negative zero the lower bank. Elsewhere that zero sign
 * survives. Exact fractions and named coordinates regenerate before refinement; original tiny
 * distances from one are formed before floating capture. Non-real continuation retains original
 * coordinates and includes logarithmic reconstruction magnitudes in its separate nearest-even
 * component rounding; unresolved cancellation or work beyond the bounded 65536-bit region fails with
 * ERANGE. Non-finite values remain unsupported. Defaults and host rounding stay unchanged; ordinary
 * numerical temporary scopes apply and independent immutable sources permit reentrant calls.
 */
number2_t num2_dilog(const number2_t source);

/**
 * @brief Return the principal non-negative integer-order polylogarithm Li_order(source).
 * @param order Borrowed exactly integral real selector within the non-negative C-int range.
 * Its own stored precision does not promote source. Neither operand is consumed or changed.
 * @param source Borrowed live real or Cartesian argument, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL for invalid handles, EDOM for
 * an unsupported order or finite-only pole, and ENOMEM/EOVERFLOW/ERANGE for construction/resource
 * failure. Order zero retains exact arithmetic; orders one and two reuse their existing controllers.
 * Orders three through4096 currently admit result precisions through8192 bits with guarded work
 * below15936 bits. Zero and ordinary real floating inputs below unit magnitude can also admit
 * larger C-int orders when a leading-term remainder proves the final rounding. The principal cut
 * is[1,+infinity); an implicit real argument chooses its lower
 * bank, while explicit Cartesian signed zero retains its bank. Ordinary source precision, named
 * identity regeneration, automatic scopes and immutable ownership follow the other mathematical
 * functions. Defaults and host mode remain unchanged; independent immutable calls are reentrant.
 */
number2_t num2_polylog(const number2_t order, const number2_t source);

/**
 * @brief Evaluate the explicitly defined generalised Lambert sum S(a,q,z;r,s;N).
 * @param a Borrowed finite polylogarithm multiplier, unchanged and never retained.
 * @param q Borrowed finite non-zero base; powers use its principal logarithm.
 * @param z Borrowed finite initial coordinate, unchanged and never retained.
 * @param weight Borrowed real integer polynomial degree in [0,64]; its precision does not widen the result.
 * @param order Borrowed real integer polylogarithm order in [-32,32], including private rational orders.
 * @param count Borrowed real integer term count in [0,100000], or positive infinity.
 * @return Independent sum of (n+z)^weight*Li_order(a*q^(n+z)) for 0<=n<count, released with
 * num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Infinite sections require
 * modulus(q)<1 and convergence within the resource bound. Zero sections and zero multipliers are
 * recognised before rejecting a zero base. Bounded exact finite sections and constant-base moments
 * retain exact algebra; numerical results use the greatest stored budget of a,q,z, or the default
 * when all three are exact. Selectors never widen it. Original inputs survive guarded independent
 * wider agreement or bounded real/Cartesian endpoint enclosures. One-term zero moments still reject
 * a polylogarithm pole; rational, dyadic and contracting-disk shortcuts retain their original domains.
 * Finite rational midpoint cases
 * have an exact fallback; this is not a universal correct-rounding certificate for complex arguments.
 * Current numerical budgets are at most 8192 bits. No default or host-mode change occurs; ordinary
 * scopes apply and independent immutable calls are reentrant. The parameter convention is a MARS
 * definition, not a universally standardised special-function notation.
 */
number2_t num2_lambert_S(number2_t a, number2_t q, number2_t z,
                        number2_t weight, number2_t order, number2_t count);

/**
 * @brief Return the principal integer-order Legendre chi, (Li_order(z)-Li_order(-z))/2.
 * @param order Borrowed exactly integral real selector within the non-negative C-int range;
 * its precision does not promote source. Neither input is consumed or modified.
 * @param source Borrowed live real or Cartesian argument, unchanged and never retained.
 * @return Independent num2_destroy() owner, or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE.
 * Order zero retains the exact z/(1-z*z) identity. The small disk uses a direct odd-power series;
 * principal continuation preserves the original two cut banks and tiny offsets from either endpoint.
 * Orders one and two share established enclosed controllers; higher orders currently admit orders
 * through 4096 and result budgets through 8192 bits with work below 15936 bits. Zero and ordinary
 * real floating inputs below unit magnitude also admit larger orders once a remainder proves
 * the final rounding. Finite-only poles fail
 * rather than fabricate infinities. Automatic scopes apply; defaults/host mode remain unchanged and
 * immutable independent calls are reentrant.
 */
number2_t num2_legendre_chi(const number2_t order, const number2_t source);

/**
 * @brief Evaluate the selected real inverse dilogarithm or its local analytic complex germ.
 * @param source Borrowed finite target, unchanged and never retained. Real targets must lie strictly
 * below pi*pi/6 and return roots at or below one. Non-real continuation currently admits the local
 * neighbourhood |Re(source)|+|Im(source)|<=1/4. Exact fractions and named coordinates regenerate
 * during guarded refinement. Real-axis Cartesian targets retain storage and their imaginary zero sign.
 * @return Independent owning result at the source's effective precision, released with num2_destroy(),
 * or an invalid handle with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE for invalid arguments, unsupported
 * domains, allocation, exponent or bounded-work failures. Zero retains its sign. Original dyadics
 * resolve tiny one-sided midpoint corrections without replacing the source by a rounded work capture.
 * Forward residual enclosures certify final nearest-even rounding; trial convergence alone does not.
 * Source/default precision and host rounding mode remain unchanged. Independent immutable inputs
 * permit reentrant calls. Continuation beyond the local complex neighbourhood and non-finite values
 * remain unsupported. The local root is isolated analytically before its residual bounds are used.
 */
number2_t num2_diloginv(const number2_t source);

/**
 * @brief Evaluate an explicit positive-integer-order real or principal holomorphic Clausen function.
 * @param order Positive integer order. Real even orders use sine Fourier coefficients and odd orders
 * use cosine coefficients; order one is -log(2*abs(sin(theta/2))). Order two shares num2_clausen2().
 * @param theta Borrowed finite scalar or Cartesian radian angle, unchanged and never retained.
 * @return Independent floating/complex owner at effective source precision, released with num2_destroy(),
 * or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Non-real inputs follow the principal
 * polylogarithm difference/sum and exclude vertical cuts Re(theta)=2*k*pi. Real order-one poles
 * are rejected under the current finite-only policy. Original exact and named coordinates regenerate
 * during refinement; rounded pi snapshots remain distinct from exact named endpoints. Odd orders
 * preserve zeta/eta endpoint identities, and even orders retain zero sides. Cartesian storage consists
 * of two independent Numr components. Orders other than two currently admit at most8192 result bits
 * and16000 guarded work bits; non-real orders are bounded by4096. Exhausted source-reduction,
 * cancellation, exponent or work budgets fail explicitly. The derivative for order>=2 is
 * (-1)^order*Cl_(order-1). Defaults, source precision and host rounding mode remain unchanged;
 * independent immutable calls are reentrant. Full-domain and non-finite compatibility remain experimental.
 */
number2_t num2_clausen(unsigned long order, const number2_t theta);

/**
 * @brief Evaluate the real or principal holomorphic order-two Clausen function.
 * @param theta Borrowed finite scalar or Cartesian angle in radians, unchanged and never retained.
 * @return Independent owning floating/complex value at effective source precision, released with
 * num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Real values follow the periodic
 * sine Fourier series. Non-real values follow the principal polylogarithm difference, excluding
 * vertical cuts Re(theta)=2*k*pi. Either scalar signed zero survives; named pi and twice pi give
 * exact zero, while ordinary rounded snapshots retain their numerical endpoint gaps. Named sources
 * regenerate during refinement and Numc retains two independent Numr components. Guarded work is
 * currently bounded below64000 bits, including range-reduction and cancellation budgets; unusually
 * large source exponents or severe component cancellation can exceed it. Immutable calls are
 * reentrant; source/default precision and host rounding modes remain unchanged.
 */
number2_t num2_clausen2(const number2_t theta);

/**
 * @brief Invert order-two Clausen on its increasing real branch or selected complex continuation.
 * @param source Borrowed finite scalar or Cartesian target, unchanged and never retained. Original
 * exact fractions and named constants regenerate during refinement rather than becoming fixed snapshots.
 * @return Independent floating/complex owner at effective source precision, released with num2_destroy(),
 * or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW/ERANGE. Real targets must lie in[0,Cl2(pi/3)] and select
 * roots in[0,pi/3]. Either real zero sign selects positive zero; a real-axis complex result has positive
 * imaginary zero. Genuinely non-real targets require positive real part and select the certified
 * preimage in0<Re(z)<pi,Im(z)>0 for positive imaginary part, with conjugation for negative imaginary part.
 * Unsupported image points and unresolved bounded work fail rather than selecting another branch.
 * Forward residual/root enclosures establish nearest-even component rounding; Newton convergence alone
 * does not. Near-real analytic inverse tails retain tiny transverse components. Guarded work remains
 * bounded below64000 bits, including stationary-endpoint and component-separation costs. Non-finite
 * compatibility and exhaustive image/resource qualification remain experimental. Source/default precision
 * and host rounding modes stay unchanged; independent immutable calls are reentrant.
 */
number2_t num2_clausen2inv(const number2_t source);

/**
 * @brief Return the circular sine in radians.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Recognised named-angle identities retain exact rational storage where possible. Inexact results use
 * effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_sin(const number2_t number);

/**
 * @brief Return the circular cosine in radians.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Recognised named-angle identities retain exact rational storage where possible. Inexact results use
 * effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_cos(const number2_t number);

/**
 * @brief Return the circular tangent in radians.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Recognised named-angle identities retain exact rational storage where possible. Inexact results use
 * effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_tan(const number2_t number);

/**
 * @brief Evaluate the versine: 1-cos(x).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Real results propagate source and circular error before rounding.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_versin(const number2_t number);

/**
 * @brief Evaluate the vercosine: 1+cos(x).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Real results propagate source and circular error before rounding.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_vercos(const number2_t number);

/**
 * @brief Evaluate the coversine: 1-sin(x).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Real results propagate source and circular error before rounding.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_coversin(const number2_t number);

/**
 * @brief Evaluate the covercosine: 1+sin(x).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Real results propagate source and circular error before rounding.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_covercos(const number2_t number);

/**
 * @brief Evaluate the haversine: (1-cos(x))/2.
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Real results propagate source and circular error before rounding.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_haversin(const number2_t number);

/**
 * @brief Evaluate the havercosine: (1+cos(x))/2.
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Real results propagate source and circular error before rounding.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_havercos(const number2_t number);

/**
 * @brief Evaluate the hacoversine: (1-sin(x))/2.
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Real results propagate source and circular error before rounding.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_hacoversin(const number2_t number);

/**
 * @brief Evaluate the hacovercosine: (1+sin(x))/2.
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Real results propagate source and circular error before rounding.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_hacovercos(const number2_t number);

/**
 * @brief Evaluate the principal inverse versine: acos(1-x).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Inverse values select the principal acos/asin branch.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_arcversin(const number2_t number);

/**
 * @brief Evaluate the principal inverse vercosine: acos(x-1).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Inverse values select the principal acos/asin branch.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_arcvercos(const number2_t number);

/**
 * @brief Evaluate the principal inverse coversine: asin(1-x).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Inverse values select the principal acos/asin branch.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_arccoversin(const number2_t number);

/**
 * @brief Evaluate the principal inverse covercosine: asin(x-1).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Inverse values select the principal acos/asin branch.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_arccovercos(const number2_t number);

/**
 * @brief Evaluate the principal inverse haversine: acos(1-2*x).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Inverse values select the principal acos/asin branch.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_archaversin(const number2_t number);

/**
 * @brief Evaluate the principal inverse havercosine: acos(2*x-1).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Inverse values select the principal acos/asin branch.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_archavercos(const number2_t number);

/**
 * @brief Evaluate the principal inverse hacoversine: asin(1-2*x).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Inverse values select the principal acos/asin branch.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_archacoversin(const number2_t number);

/**
 * @brief Evaluate the principal inverse hacovercosine: asin(2*x-1).
 * @param number Borrowed real or complex source, unchanged and never retained; angles use radians.
 * @return Independent result at the source's effective precision, released with num2_destroy(), or
 * invalid with EINVAL/ENOMEM/EOVERFLOW/EDOM after a numerical failure. Exact rational endpoint
 * distances and growing named identities are preserved. Inverse values select the principal acos/asin branch.
 * Complex continuations use the existing guarded-agreement policy, without a universal rounding
 * certificate. Defaults remain unchanged and independent immutable calls are reentrant.
 */
number2_t num2_archacovercos(const number2_t number);

/**
 * @brief Return the principal inverse sine in radians.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_asin(const number2_t number);

/**
 * @brief Return the principal inverse cosine in radians.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_acos(const number2_t number);

/**
 * @brief Return the principal inverse tangent in radians.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_atan(const number2_t number);

/**
 * @brief Return the quadrant-aware angle of a real Cartesian pair, or atan(y/x) for non-real inputs.
 * @param y Borrowed ordinate, unchanged and never retained; signed zero selects the branch side.
 * @param x Borrowed abscissa, unchanged and never retained; a real signed zero selects the axis quadrant.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/EDOM/ENOMEM/EOVERFLOW.
 * Real results lie in [-pi,pi], retain signed zero and use the greater effective operand precision.
 * Real-valued complex inputs use their real components. Non-real continuation follows the existing
 * Number convention atan(y/x). No input/default precision changes; independent calls are reentrant.
 */
number2_t num2_atan2(const number2_t y, const number2_t x);

/**
 * @brief Return the non-negative Euclidean norm sqrt(abs(left)^2+abs(right)^2).
 * @param left Borrowed valid real or complex value, unchanged and never retained.
 * @param right Borrowed valid real or complex value, unchanged and never retained.
 * @return Independent real owner released with num2_destroy(), or invalid with EINVAL/ENOMEM/EOVERFLOW.
 * Perfect integer/rational norms retain exact storage. Otherwise results use the greater effective
 * operand precision, rounding to nearest with ties to even. Captured finite coordinates use certified
 * interval rounding with an exact tie fallback; named identities regenerate at increasing precision.
 * Products are scaled before evaluation so an overflowing intermediate square does not reject a
 * representable norm. Temporary scopes apply normally and independent immutable calls are reentrant.
 */
number2_t num2_hypot(const number2_t left, const number2_t right);

/**
 * @brief Compute sine and cosine together in radians, sharing range reduction and working series.
 * @param number Borrowed live real or complex value, unchanged and never retained.
 * @param[out] sin_out Required fresh or cleared destination for an independent num2_destroy() owner.
 * @param[out] cos_out Required distinct fresh or cleared destination, released likewise.
 * @return Zero after publishing both answers, with inexact results at the input's effective precision;
 * recognised named-angle identities may retain exact rational storage. Minus one with
 * EINVAL/ENOMEM/EOVERFLOW leaves both destinations unchanged. Existing live destination contents must
 * be released before the call. Signed zeros are retained. Guarded refinement is extensively checked,
 * but is not a universal correct-rounding certificate. Immutable disjoint calls are reentrant.
 */
int num2_sincos(const number2_t number, number2_t *sin_out, number2_t *cos_out);

/**
 * @brief Return the principal inverse secant, acos(1/x).
 * @param number Borrowed live real or complex value, unchanged and never retained.
 * @return Independent nearest-even result at the effective operand precision, released with num2_destroy().
 * Real-domain failures promote to the principal complex continuation. Poles, invalid inputs,
 * allocation failures and exponent overflow return an invalid handle with errno set. Exact inputs
 * use the default precision; named constants retain their precision-growing identity. Calls are reentrant.
 */
number2_t num2_asec(const number2_t number);

/**
 * @brief Return the principal inverse cosecant, asin(1/x).
 * @param number Borrowed live real or complex value, unchanged and never retained.
 * @return Independent nearest-even result at the effective operand precision, released with num2_destroy().
 * Real-domain failures promote to the principal complex continuation. Poles, invalid inputs,
 * allocation failures and exponent overflow return an invalid handle with errno set. Exact inputs
 * use the default precision; named constants retain their precision-growing identity. Calls are reentrant.
 */
number2_t num2_acosec(const number2_t number);

/**
 * @brief Return the inverse cotangent, (log(x+i)-log(x-i))/(2i), with real range [0,pi].
 * @param number Borrowed live real or complex value, unchanged and never retained.
 * @return Independent nearest-even result at the effective operand precision, released with num2_destroy().
 * Real-domain failures promote to the principal complex continuation. Poles, invalid inputs,
 * allocation failures and exponent overflow return an invalid handle with errno set. Exact inputs
 * use the default precision; named constants retain their precision-growing identity. Calls are reentrant.
 */
number2_t num2_acot(const number2_t number);

/**
 * @brief Return the reciprocal cosine.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Recognised named-angle identities retain exact rational storage where possible. Inexact results use
 * effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_sec(const number2_t number);

/**
 * @brief Return the reciprocal sine.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Recognised named-angle identities retain exact rational storage where possible. Inexact results use
 * effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_cosec(const number2_t number);

/**
 * @brief Return the reciprocal tangent.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Recognised named-angle identities retain exact rational storage where possible. Inexact results use
 * effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_cot(const number2_t number);

/**
 * @brief Return the hyperbolic sine.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_sinh(const number2_t number);

/**
 * @brief Compute hyperbolic sine and cosine together using shared exponential or series work.
 * @param number Borrowed live real or complex value, unchanged and never retained.
 * @param[out] sinh_out Required fresh or cleared destination for an independent num2_destroy() owner.
 * @param[out] cosh_out Required distinct fresh or cleared destination, released likewise.
 * @return Zero after publishing both answers at the input's effective precision; minus one with
 * EINVAL/ENOMEM/EOVERFLOW leaves both destinations unchanged. Existing live destination contents must
 * be released before the call. Signed zeros are retained. Guarded refinement is extensively checked,
 * but is not a universal correct-rounding certificate. Immutable disjoint calls are reentrant.
 */
int num2_sinhcosh(const number2_t number, number2_t *sinh_out, number2_t *cosh_out);

/**
 * @brief Return the hyperbolic cosine.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_cosh(const number2_t number);

/**
 * @brief Return the hyperbolic tangent.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_tanh(const number2_t number);

/**
 * @brief Return the principal inverse hyperbolic sine.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_asinh(const number2_t number);

/**
 * @brief Return the principal inverse hyperbolic cosine.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_acosh(const number2_t number);

/**
 * @brief Return the principal inverse hyperbolic tangent.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_atanh(const number2_t number);

/**
 * @brief Return the principal inverse hyperbolic secant, acosh(1/x).
 * @param number Borrowed live real or complex value, unchanged and never retained.
 * @return Independent nearest-even result at the effective operand precision, released with num2_destroy().
 * Real-domain failures promote to the principal complex continuation. Poles, invalid inputs,
 * allocation failures and exponent overflow return an invalid handle with errno set. Exact inputs
 * use the default precision; named constants retain their precision-growing identity. Calls are reentrant.
 */
number2_t num2_asech(const number2_t number);

/**
 * @brief Return the principal inverse hyperbolic cosecant, asinh(1/x).
 * @param number Borrowed live real or complex value, unchanged and never retained.
 * @return Independent nearest-even result at the effective operand precision, released with num2_destroy().
 * Real-domain failures promote to the principal complex continuation. Poles, invalid inputs,
 * allocation failures and exponent overflow return an invalid handle with errno set. Exact inputs
 * use the default precision; named constants retain their precision-growing identity. Calls are reentrant.
 */
number2_t num2_acosech(const number2_t number);

/**
 * @brief Return the principal inverse hyperbolic cotangent, atanh(1/x).
 * @param number Borrowed live real or complex value, unchanged and never retained.
 * @return Independent nearest-even result at the effective operand precision, released with num2_destroy().
 * Real-domain failures promote to the principal complex continuation. Poles, invalid inputs,
 * allocation failures and exponent overflow return an invalid handle with errno set. Exact inputs
 * use the default precision; named constants retain their precision-growing identity. Calls are reentrant.
 */
number2_t num2_acoth(const number2_t number);

/**
 * @brief Return the reciprocal hyperbolic cosine.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_sech(const number2_t number);

/**
 * @brief Return the reciprocal hyperbolic sine.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_cosech(const number2_t number);

/**
 * @brief Return the reciprocal hyperbolic tangent.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Experimental guarded refinement is tested against reference
 * results but is not a universal correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_coth(const number2_t number);

/**
 * @brief Return the principal square root, preserving exact real roots.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Non-negative real roots use exact integer rounding;
 * complex roots retain guarded refinement without a universal correct-rounding certificate.
 * Independent immutable calls are reentrant.
 */
number2_t num2_sqrt(const number2_t number);

/**
 * @brief Return the principal cube root.
 * @param number Borrowed valid value, unchanged and never retained; real inputs promote to complex when needed.
 * @return Independent owner released with num2_destroy(), or invalid with EDOM/EINVAL/ENOMEM/EOVERFLOW.
 * Floating results use effective precision. Non-negative real roots use exact integer rounding;
 * negative real inputs follow the principal complex branch, whose guarded refinement has no universal
 * correct-rounding certificate. Independent immutable calls are reentrant.
 */
number2_t num2_cubrt(const number2_t number);

/**
 * @brief Return the single principal root for a real integer order greater than one.
 * @param number Borrowed valid radicand, unchanged and never retained.
 * @param order Borrowed mathematically integral real index in the range two through INT_MAX;
 * ordinary integral floating values and real-valued complex containers are accepted as indices.
 * @return Independent result released with num2_destroy(), or invalid with EINVAL for an invalid
 * radicand, EDOM for an invalid index, or ENOMEM/EOVERFLOW on failure. The result uses the radicand's
 * effective precision; the exact index does not increase its budget. Orders two and three retain
 * their existing square/cube-root rules. Positive captured dyadics and exact rational radicands of
 * orders four through one hundred use exact final rounding witnesses. Named constants grow with working precision.
 * Negative real and non-real radicands use the principal complex branch. Large orders and principal
 * continuations use guarded logarithmic-power refinement, without a universal rounding certificate.
 * Inputs, defaults and host rounding modes are unchanged; ordinary ownership scopes apply.
 * Independent immutable calls are reentrant.
 */
number2_t num2_root(const number2_t number, const number2_t order);


/**
 * @brief Conjugate an exact real value.
 * @param number Borrowed integer or rational, never consumed or modified.
 * @return Independently owned unchanged value, or an invalid handle for invalid input, domain or allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_conj(const number2_t number);

/**
 * @brief Extract an exact real value's real part.
 * @param number Borrowed integer or rational, never consumed or modified.
 * @return Independently owned unchanged value, or an invalid handle for invalid input, domain or allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_real_part(const number2_t number);

/**
 * @brief Extract the absent imaginary part of an exact real value.
 * @param number Borrowed integer or rational, never consumed or modified.
 * @return Owned exact zero, or an invalid handle for invalid input, domain or allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_imag_part(const number2_t number);

/**
 * @brief Return the principal argument of a real or complex value in radians.
 * @param number Borrowed valid value, unchanged and never retained; complex signed zeros select the cut side.
 * @return Independent real owner in [-pi,pi], released with num2_destroy(), or invalid with
 * EINVAL/ENOMEM/EOVERFLOW. The result uses the input's effective precision. Real positive values and
 * positive zero give positive zero; negative values and negative zero give pi. Reentrant for immutable inputs.
 */
number2_t num2_arg(const number2_t number);

/**
 * @brief Compute the floor of the non-negative integer square root.
 * @param number Borrowed integer, never consumed or modified.
 * @return Owned non-negative integer root, or invalid for a negative/invalid input or allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_isqrt(const number2_t number);

/**
 * @brief Compute an integer nth root truncated towards zero.
 * @param number Borrowed integer; negative inputs require odd degree.
 * @param degree Positive root degree.
 * @return Owned integer root released with num2_destroy(), or invalid on domain, size or allocation failure.
 */
number2_t num2_iroot(number2_t number, unsigned long degree);

/**
 * @brief Compute an integer root and its exact power remainder.
 * @param number Borrowed integer.
 * @param degree Positive root degree; negative inputs require odd degree.
 * @param root Owning root output, distinct from remainder; may own number.
 * @param remainder Owning output for number-root^degree; may own number.
 * @return Zero on success; -1 on invalid arguments, domain or allocation failure; outputs are preserved on failure.
 */
int num2_irootrem(number2_t number, unsigned long degree, number2_t *root, number2_t *remainder);

/**
 * @brief Test whether an integer is a perfect square.
 * @param number Borrowed integer.
 * @return True for a non-negative perfect square, including zero; false for invalid input or failure.
 */
bool num2_is_square(number2_t number);

/**
 * @brief Test whether an integer is an exact integer power with exponent greater than one.
 * @param number Borrowed integer; negative powers require odd exponents.
 * @return True for a perfect power, including zero and units; false for invalid input or failure.
 */
bool num2_is_power(number2_t number);

/**
 * @brief Count unordered partitions of a non-negative integer.
 * @param number Borrowed integer, never consumed or modified.
 * @return Owned exact count, or invalid on input/range/allocation failure. Negative integers return zero.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_partition(const number2_t number);

/**
 * @brief Complement the infinite two's-complement bit sequence of an integer.
 * @param number Borrowed integer, never consumed or modified.
 * @return Owned exact bitwise complement, or an invalid handle for invalid input, domain or allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_bit_not(const number2_t number);

/**
 * @brief Find the first prime candidate strictly greater than an integer.
 * @param number Borrowed integer, never consumed or modified.
 * @return Owned prime candidate, or invalid on input/allocation failure. Values below two return two.
 * Through 64 bits results are proven; larger results use the documented probable-prime policy.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_next_prime(const number2_t number);

/**
 * @brief Find the first prime candidate strictly less than an integer.
 * @param number Borrowed integer, never consumed or modified.
 * @return Owned prime candidate, or invalid on input/domain/allocation failure. Inputs at most two fail.
 * Through 64 bits results are proven; larger results use the documented probable-prime policy.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_prev_prime(const number2_t number);

/**
 * @brief Compute the non-negative least common multiple of two integers.
 * @param a Borrowed first integer, not consumed or modified.
 * @param b Borrowed second integer, not consumed or modified.
 * @return Zero if either input is zero, as an independently owned value, or invalid on input/domain/allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_lcm(const number2_t a, const number2_t b);

/**
 * @brief Reduce an integer modulo the absolute value of a non-zero modulus.
 * @param number Borrowed dividend, not consumed or modified.
 * @param modulus Borrowed non-zero modulus, not consumed or modified.
 * @return Owned residue in [0,abs(modulus)), or invalid on input/domain/allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_mod(const number2_t number, const number2_t modulus);

/**
 * @brief Find an integer inverse modulo an absolute modulus.
 * @param number Borrowed integer to invert, not consumed or modified.
 * @param modulus Borrowed non-zero modulus, not consumed or modified.
 * @return Owned residue in [0,abs(modulus)), or invalid on input/domain/allocation failure.
 * Non-coprime inputs have no inverse; zero moduli are rejected.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_modinv(const number2_t number, const number2_t modulus);

/**
 * @brief Raise an integer or rational base to an arbitrary-width signed integer exponent.
 * @param base Borrowed integer or rational base, not consumed or modified.
 * @param exponent Borrowed signed integer exponent, not consumed or modified.
 * @return Owned exact power, or invalid on input/domain/allocation failure; 0^0 is one.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_pow(const number2_t base, const number2_t exponent);

/**
 * @brief Return the exact numerical sign as an independently owned integer.
 * @param number Borrowed integer, never modified or retained.
 * @return Owned -1, zero or one, or invalid for an invalid input; release with num2_destroy().
 */
number2_t num2_sgn(const number2_t number);

/**
 * @brief Return the unit step, taking the exact value one half at zero.
 * @param number Borrowed finite real value, including a complex value with a zero imaginary part.
 * @return Exact zero, half or one; release the local result with num2_destroy(). Invalid input returns
 * an invalid handle with EINVAL; non-real input returns invalid with EDOM. Allocation or constant
 * materialisation failure returns invalid with ENOMEM/EOVERFLOW. The input and default precision are
 * unchanged, no borrowed storage is retained, and independent immutable calls are reentrant.
 */
number2_t num2_step(const number2_t number);

/**
 * @brief Return the unit-width rectangular pulse, with half-height endpoints at minus and plus one half.
 * @param number Borrowed finite real value, including a complex value with a zero imaginary part.
 * @return Exact one inside the support, half at either endpoint, or zero outside; release the local
 * result with num2_destroy(). Invalid/non-real inputs return invalid with EINVAL/EDOM; allocation or
 * constant materialisation failure returns invalid with ENOMEM/EOVERFLOW. Comparisons retain every
 * source digit, inputs/default precision are unchanged, and independent immutable calls are reentrant.
 */
number2_t num2_rect(const number2_t number);

/**
 * @brief Return the unit triangular pulse, max(1-abs(number),0), on the real line.
 * @param number Borrowed finite real value, including a complex value with a zero imaginary part.
 * @return Independently owned pulse value, released with num2_destroy(). Integer/rational inputs retain
 * exact results; an interior floating result retains the input's effective precision. Invalid/non-real
 * inputs return invalid with EINVAL/EDOM; allocation or size failure returns invalid with ENOMEM/EOVERFLOW.
 * No input or default precision changes, no source storage is retained, and independent calls are reentrant.
 */
number2_t num2_tri(const number2_t number);

/**
 * @brief Return the even unit-radius aperture profile, with half-height endpoints at minus and plus one.
 * @param number Borrowed finite real value, including a complex value with a zero imaginary part.
 * @return Exact one inside the unit radius, half at either endpoint, or zero outside; release the local
 * result with num2_destroy(). Invalid/non-real inputs return invalid with EINVAL/EDOM; allocation or
 * constant materialisation failure returns invalid with ENOMEM/EOVERFLOW. Comparisons retain every
 * source digit, inputs/default precision are unchanged, and independent immutable calls are reentrant.
 */
number2_t num2_circ(const number2_t number);

/**
 * @brief Evaluate the first-kind Chebyshev polynomial using short Horner or binary doubling evaluation.
 * @param degree Borrowed real integer from zero through INT_MAX; finite integral floating values are accepted.
 * @param argument Borrowed real or complex argument; unchanged and never consumed or retained.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL for invalid handles,
 * EDOM for a non-integral/out-of-range degree (including a named irrational constant), or ENOMEM/EOVERFLOW.
 * Exact inputs
 * retain exact integer/rational real and imaginary components. Inexact inputs use their effective precision
 * and guarded refinement from the original source, without a universal correct-rounding certificate.
 * Degree zero returns exact one. Defaults are unchanged and independent immutable calls are reentrant.
 */
number2_t num2_chebyshev_Tn(number2_t degree, number2_t argument);

/**
 * @brief Evaluate the second-kind Chebyshev polynomial using short Horner or binary doubling evaluation.
 * @param degree Borrowed real integer from zero through INT_MAX; finite integral floating values are accepted.
 * @param argument Borrowed real or complex argument; unchanged and never consumed or retained.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL for invalid handles,
 * EDOM for a non-integral/out-of-range degree (including a named irrational constant), or ENOMEM/EOVERFLOW.
 * Exact inputs
 * retain exact integer/rational real and imaginary components. Inexact inputs use their effective precision
 * and guarded refinement from the original source, without a universal correct-rounding certificate.
 * Degree zero returns exact one. Defaults are unchanged and independent immutable calls are reentrant.
 */
number2_t num2_chebyshev_Un(number2_t degree, number2_t argument);

/**
 * @brief Evaluate the physicists' Hermite polynomial, with H_0(x)=1 and H_1(x)=2*x.
 * @param degree Borrowed real integer from zero through INT_MAX; finite integral floating values are accepted.
 * @param argument Borrowed real or complex argument; unchanged and never consumed or retained.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL for invalid handles,
 * EDOM for a non-integral/out-of-range degree (including a named irrational constant), or ENOMEM/EOVERFLOW.
 * Exact inputs
 * retain exact integer/rational real and imaginary components. Inexact inputs use their effective precision
 * and guarded refinement from the original source, without a universal correct-rounding certificate.
 * Degree zero returns exact one. Defaults are unchanged and independent immutable calls are reentrant.
 */
number2_t num2_hermite_Hn(number2_t degree, number2_t argument);

/**
 * @brief Evaluate the finite harmonic polynomial sum(argument^k/k, k=1..degree).
 * @param degree Borrowed real integer from zero through INT_MAX; finite integral floating values are accepted.
 * @param argument Borrowed real or complex argument, unchanged and never consumed or retained.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL for invalid handles,
 * EDOM for a non-integral/out-of-range degree (including named irrational constants), or ENOMEM/EOVERFLOW.
 * Exact real/complex inputs retain integer/rational components. Inexact inputs retain their effective
 * precision, using guarded refinement from the original source without a universal rounding certificate.
 * Degree zero returns exact zero; degree one returns an independent copy of argument. Horner evaluation
 * uses exact reciprocal coefficients. Defaults remain unchanged; independent immutable calls are reentrant.
 */
number2_t num2_harmonic_poly(number2_t degree, number2_t argument);

/**
 * @brief Construct an exact signed integer power of ten.
 * @param exponent10 Signed decimal exponent; negative values produce a rational.
 * @return Owned exact value, or invalid on domain/allocation failure; release with num2_destroy().
 */
number2_t num2_pow10(int exponent10);

/**
 * @brief Multiply a real or Cartesian value by an integer power of ten.
 * @param number Borrowed live value, unchanged and never retained.
 * @param exponent10 Signed decimal exponent; INT_MIN is accepted for finite components.
 * @return Independent owner released with num2_destroy(), or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE.
 * Exact integers and fractions remain exact. Floating components round once to nearest, with ties to
 * even, at the input's effective precision; exact Cartesian components remain exact. Named constants
 * regenerate while ordinary captured digits stay fixed. Zero scaling and zero values preserve their
 * existing precision, container and signed zeros. Infinities retain their signs and NaNs remain NaNs;
 * Cartesian coordinates scale independently, including when the other coordinate is non-finite.
 * Large finite exponents use bounded powers of five
 * and a separate binary scale rather than exponent-sized integer storage. Exact results still require
 * their complete integer/fraction storage. An exhausted finite refinement budget reports ERANGE.
 * Sources, precision defaults and host rounding mode remain unchanged. Ordinary scopes apply and
 * independent immutable calls are reentrant; shared source mutation requires serialisation.
 */
number2_t num2_mul_pow10(const number2_t number, int exponent10);

/**
 * @brief Intersect infinite two's-complement bit sequences.
 * @param a Borrowed first integer, not consumed or modified.
 * @param b Borrowed second integer, not consumed or modified.
 * @return The exact bitwise AND, as an independently owned value, or invalid on input/domain/allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_bit_and(const number2_t a, const number2_t b);

/**
 * @brief Unite infinite two's-complement bit sequences.
 * @param a Borrowed first integer, not consumed or modified.
 * @param b Borrowed second integer, not consumed or modified.
 * @return The exact bitwise OR, as an independently owned value, or invalid on input/domain/allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_bit_or(const number2_t a, const number2_t b);

/**
 * @brief Take the exclusive OR of infinite two's-complement bit sequences.
 * @param a Borrowed first integer, not consumed or modified.
 * @param b Borrowed second integer, not consumed or modified.
 * @return The exact bitwise XOR, as an independently owned value, or invalid on input/domain/allocation failure.
 * Release successful results with num2_destroy(); no borrowed storage is retained.
 */
number2_t num2_bit_xor(const number2_t a, const number2_t b);

/**
 * @brief Test for exact integer or rational storage.
 * @param number Borrowed value, never modified or retained.
 * @return The predicate result; false for invalid input. No allocation or failure occurs.
 */
bool num2_is_exact(const number2_t number);

/**
 * @brief Test whether a supported finite value is mathematically an integer.
 * @param number Borrowed value, never modified or retained.
 * @return True for exact integers, integral ordinary floating values and complex containers with
 * an integral real component and zero imaginary component; false for other or invalid values.
 * Either signed floating zero is integral. Named non-integral constants retain their identity even
 * when a low-precision snapshot rounds to an integer. This does not change storage or coerce inputs
 * for integer-only APIs. No allocation, ownership transfer, failure or errno/default change occurs;
 * independent immutable calls are reentrant.
 */
bool num2_is_integer(const number2_t number);

/**
 * @brief Test for a supported real numerical value.
 * @param number Borrowed value, never modified or retained.
 * @return The predicate result; false for invalid input. No allocation or failure occurs.
 */
bool num2_is_real(const number2_t number);

/**
 * @brief Test for a finite numerical value.
 * @param number Borrowed value, never modified or retained.
 * @return The predicate result; false for invalid input. No allocation or failure occurs.
 */
bool num2_is_finite(const number2_t number);

/**
 * @brief Test for NaN or a cleared numerical handle.
 * @param number Borrowed live or cleared handle, unchanged and never retained.
 * @return True for a NaN component or an invalid handle; false for other live values.
 * A Cartesian value may contain both NaN and infinity, making both queries true. No allocation, errno, precision-default
 * or environment changes occur; immutable calls are reentrant.
 */
bool num2_is_nan(const number2_t number);

/**
 * @brief Test whether either stored real or imaginary component is an infinity.
 * @param number Borrowed live or cleared handle, unchanged and never retained.
 * @return True for an infinite component of either sign, false for finite values and invalid handles.
 * NaN in the other component does not hide infinity. No allocation, errno, precision-default or
 * environment changes occur; immutable calls are reentrant.
 */
bool num2_is_inf(const number2_t number);

/**
 * @brief Test for exact zero.
 * @param number Borrowed value, never modified or retained.
 * @return The predicate result; false for invalid input. No allocation or failure occurs.
 */
bool num2_is_zero(const number2_t number);

/**
 * @brief Test for exact positive one.
 * @param number Borrowed value, never modified or retained.
 * @return The predicate result; false for invalid input. No allocation or failure occurs.
 */
bool num2_is_one(const number2_t number);

/**
 * @brief Compare two exact real values without rounding either value.
 * @param a Borrowed first integer or rational, not changed or retained.
 * @param b Borrowed second integer or rational, not changed or retained.
 * @return -1, 0 or 1 according to a versus b; invalid inputs return zero and set errno to EINVAL.
 * Integer comparison allocates nothing. Rational comparison may allocate temporary cross products;
 * allocation failure returns zero with errno=ENOMEM, so callers requiring a checked relation should use num2_eq/lt/le.
 */
int num2_cmp(const number2_t a, const number2_t b);

/**
 * @brief Test equality of two exact real values.
 * @param a Borrowed first integer or rational, not changed or retained.
 * @param b Borrowed second integer or rational, not changed or retained.
 * @return The relation result, or false for invalid input or allocation failure. Integers allocate no storage;
 * rationals may need temporary exact cross products. Inputs remain unchanged and no storage is retained.
 */
bool num2_eq(const number2_t a, const number2_t b);

/**
 * @brief Test strict ascending order of two exact real values.
 * @param a Borrowed first integer or rational, not changed or retained.
 * @param b Borrowed second integer or rational, not changed or retained.
 * @return The relation result, or false for invalid input or allocation failure. Integers allocate no storage;
 * rationals may need temporary exact cross products. Inputs remain unchanged and no storage is retained.
 */
bool num2_lt(const number2_t a, const number2_t b);

/**
 * @brief Test ascending order or equality of two exact real values.
 * @param a Borrowed first integer or rational, not changed or retained.
 * @param b Borrowed second integer or rational, not changed or retained.
 * @return The relation result, or false for invalid input or allocation failure. Integers allocate no storage;
 * rationals may need temporary exact cross products. Inputs remain unchanged and no storage is retained.
 */
bool num2_le(const number2_t a, const number2_t b);

/**
 * @brief Test strict descending order of two exact real values.
 * @param a Borrowed first integer or rational, not changed or retained.
 * @param b Borrowed second integer or rational, not changed or retained.
 * @return The relation result, or false for invalid input or allocation failure. Integers allocate no storage;
 * rationals may need temporary exact cross products. Inputs remain unchanged and no storage is retained.
 */
bool num2_gt(const number2_t a, const number2_t b);

/**
 * @brief Test descending order or equality of two exact real values.
 * @param a Borrowed first integer or rational, not changed or retained.
 * @param b Borrowed second integer or rational, not changed or retained.
 * @return The relation result, or false for invalid input or allocation failure. Integers allocate no storage;
 * rationals may need temporary exact cross products. Inputs remain unchanged and no storage is retained.
 */
bool num2_ge(const number2_t a, const number2_t b);

/**
 * @brief Add a native integer to an exact integer or rational.
 * @param number Borrowed exact value, not consumed or modified.
 * @param value Native signed operand.
 * @return Independently owned exact value, or invalid on input/domain/range/allocation failure.
 * Release with num2_destroy(); no input storage is retained.
 */
number2_t num2_add_long(const number2_t number, long value);

/**
 * @brief Multiply an exact integer or rational by a native integer.
 * @param number Borrowed exact value, not consumed or modified.
 * @param value Native signed operand.
 * @return Independently owned exact value, or invalid on input/domain/range/allocation failure.
 * Release with num2_destroy(); no input storage is retained.
 */
number2_t num2_mul_long(const number2_t number, long value);

/**
 * @brief Raise an integer or rational to a signed native integer exponent.
 * @param number Borrowed integer or rational, not consumed or modified.
 * @param exponent Signed exponent; a negative exponent requires a non-zero base.
 * @return Independently owned exact value, or invalid on input/domain/range/allocation failure.
 * Release with num2_destroy(); no input storage is retained.
 */
number2_t num2_pow_int(const number2_t number, int exponent);

/**
 * @brief Scale an integer or rational by an exact power of two.
 * @param number Borrowed integer or rational, not consumed or modified.
 * @param exponent2 Signed binary exponent; fractional results remain exact.
 * @return Independently owned exact value, or invalid on input/domain/range/allocation failure.
 * Release with num2_destroy(); no input storage is retained.
 */
number2_t num2_ldexp(const number2_t number, int exponent2);

/**
 * @brief Shift an infinite two's-complement integer left.
 * @param number Borrowed integer, not consumed or modified.
 * @param bits Native operand or index. A negative distance shifts right arithmetically; no fixed-width wrap occurs.
 * @return Independently owned integer, or invalid on input/domain/range/allocation failure.
 * Release with num2_destroy(); no input storage is retained.
 */
number2_t num2_shl(const number2_t number, long bits);

/**
 * @brief Shift an infinite two's-complement integer right arithmetically.
 * @param number Borrowed integer, not consumed or modified.
 * @param bits Native operand or index. Division rounds towards negative infinity; a negative distance shifts left.
 * @return Independently owned integer, or invalid on input/domain/range/allocation failure.
 * Release with num2_destroy(); no input storage is retained.
 */
number2_t num2_shr(const number2_t number, long bits);

/**
 * @brief Set a bit in an infinite two's-complement integer.
 * @param number Borrowed integer, not consumed or modified.
 * @param bit_index Native operand or index. Bit zero is least significant; negative inputs have infinitely many leading ones.
 * @return Independently owned integer, or invalid on input/domain/range/allocation failure.
 * Release with num2_destroy(); no input storage is retained.
 */
number2_t num2_set_bit(const number2_t number, size_t bit_index);

/**
 * @brief Clear a bit in an infinite two's-complement integer.
 * @param number Borrowed integer, not consumed or modified.
 * @param bit_index Native operand or index. Bit zero is least significant; negative inputs have infinitely many leading ones.
 * @return Independently owned integer, or invalid on input/domain/range/allocation failure.
 * Release with num2_destroy(); no input storage is retained.
 */
number2_t num2_clear_bit(const number2_t number, size_t bit_index);

/**
 * @brief Obtain the number of bits in an integer's absolute magnitude.
 * @param number Borrowed integer, not changed or retained.
 * @return Significant magnitude bits; zero for zero or invalid input. Allocates nothing.
 */
size_t num2_bit_length(const number2_t number);

/**
 * @brief Inspect an infinite two's-complement bit, including sign extension.
 * @param number Borrowed integer, not changed or retained.
 * @param bit_index Zero-based least-significant-first index, including arbitrarily large indexes.
 * @return The bit value, or false for invalid input. Allocates nothing.
 */
bool num2_test_bit(const number2_t number, size_t bit_index);

/**
 * @brief Count set bits in an infinite two's-complement integer.
 * @param number Borrowed integer.
 * @return Population count; SIZE_MAX for a negative integer, invalid input or overflow. No allocation.
 */
size_t num2_popcount(number2_t number);

/**
 * @brief Count differing bits in two infinite integer bit sequences.
 * @param left Borrowed first integer.
 * @param right Borrowed second integer.
 * @return Hamming distance; SIZE_MAX for differing signs, invalid input or overflow. No allocation.
 */
size_t num2_hamdist(number2_t left, number2_t right);

/**
 * @brief Find a selected bit at or above a starting position.
 * @param number Borrowed integer with infinite sign extension.
 * @param start Inclusive least-significant-first bit index.
 * @param set True searches for one, false for zero.
 * @return First matching index, or SIZE_MAX when none is representable or input is invalid. No allocation.
 */
size_t num2_scan_bit(number2_t number, size_t start, bool set);

/**
 * @brief Toggle an infinite two's-complement bit.
 * @param number Borrowed integer.
 * @param bit_index Least-significant-first bit index.
 * @return Owned integer released with num2_destroy(), or invalid on input, range or allocation failure.
 */
number2_t num2_toggle_bit(number2_t number, size_t bit_index);

/**
 * @brief Compute exact modular exponentiation without forming the unreduced power.
 * @param base Borrowed integer, not changed or retained.
 * @param exponent Borrowed non-negative integer, not changed or retained.
 * @param modulus Borrowed positive integer, not changed or retained.
 * @return Owned residue in [0,modulus), or invalid on input/domain/allocation failure.
 * Modulus one returns zero. Release with num2_destroy().
 */
number2_t num2_powmod(const number2_t base, const number2_t exponent, const number2_t modulus);

/**
 * @brief Compute modular power with a fixed arithmetic schedule for secret exponent bits.
 * @param base Borrowed integer; initial public reduction is variable-time.
 * @param exponent Borrowed positive integer; its bit length is public.
 * @param modulus Borrowed positive odd modulus; its bit length is public.
 * @return Owned residue released with num2_destroy(), or invalid on domain, size or allocation failure. Fixed-width
 * masked arithmetic avoids exponent-bit branches and indexed lookups; this experimental implementation has no
 * independent side-channel certification.
 */
number2_t num2_powmod_sec(number2_t base, number2_t exponent, number2_t modulus);

/**
 * @brief Compute g >= 0 and Bezout coefficients satisfying a*x + b*y = g.
 * @param a Borrowed integer; ownership is not consumed.
 * @param b Borrowed integer; ownership is not consumed.
 * @param[out] gcd_out Owning destination for g, live or cleared.
 * @param[out] x_out Owning destination for x, distinct from both other output owners.
 * @param[out] y_out Owning destination for y, distinct from both other output owners.
 * @return Zero on success, -1 on invalid inputs, aliased outputs or allocation failure.
 * Failure preserves all destinations. Inputs may be output owners; all results are computed first.
 * Release each result with num2_destroy(); gcdext(0,0) returns g=0,x=1,y=0.
 */
int num2_gcdext(const number2_t a, const number2_t b,
               number2_t *gcd_out, number2_t *x_out, number2_t *y_out);

/**
 * @brief Compute n! exactly, using balanced products.
 * @param n Non-negative native integer index; no state is retained.
 * @return Owned positive integer, or invalid on allocation/range failure; 0! is one.
 * Release with num2_destroy(). Work and storage grow with n.
 */
number2_t num2_factorial(unsigned long n);

/**
 * @brief Compute n*(n-step)*(n-2*step) and so on.
 * @param n Non-negative starting integer; zero gives one.
 * @param step Positive decrement; two computes the double factorial.
 * @return Owned integer released with num2_destroy(), or invalid on zero step, range or allocation failure.
 */
number2_t num2_multifactorial(unsigned long n, unsigned long step);

/**
 * @brief Multiply all primes not exceeding n.
 * @param n Inclusive non-negative prime bound.
 * @return Owned integer released with num2_destroy(), or invalid on range or allocation failure.
 */
number2_t num2_primorial(unsigned long n);

/**
 * @brief Compute the nth Fibonacci number exactly, with F(0)=0 and F(1)=1.
 * @param n Non-negative native integer index; no state is retained.
 * @return Owned non-negative integer, or invalid on allocation/range failure.
 * Release with num2_destroy(). Work and storage grow with the result.
 */
number2_t num2_fibonacci(unsigned long n);

/**
 * @brief Compute adjacent Fibonacci numbers in one recurrence.
 * @param n Non-negative index; at zero the previous value is F(-1)=1.
 * @param current Owning output for F(n), distinct from previous.
 * @param previous Owning output for F(n-1).
 * @return Zero on success, -1 on invalid outputs, range or allocation failure; outputs are preserved on failure.
 */
int num2_fibonacci_pair(unsigned long n, number2_t *current, number2_t *previous);

/**
 * @brief Compute the nth Lucas number, L(0)=2 and L(1)=1.
 * @param n Non-negative sequence index.
 * @return Owned integer released with num2_destroy(), or invalid on range or allocation failure.
 */
number2_t num2_lucas(unsigned long n);

/**
 * @brief Compute adjacent Lucas numbers.
 * @param n Non-negative index; at zero the previous value is L(-1)=-1.
 * @param current Owning output for L(n), distinct from previous.
 * @param previous Owning output for L(n-1).
 * @return Zero on success, -1 on invalid outputs, range or allocation failure; outputs are preserved on failure.
 */
int num2_lucas_pair(unsigned long n, number2_t *current, number2_t *previous);

/**
 * @brief Compute a binomial coefficient for an exact, finite real or complex upper argument.
 * @param n Borrowed upper number, not consumed or modified; negative and named values are supported.
 * @param k Borrowed integral real lower argument, unchanged; negative values return zero. Finite stored
 * dyadics such as 3.0 are accepted when exactly integral; a named non-integral constant is never an index.
 * @return Independent coefficient, released with num2_destroy(), or invalid with EINVAL for invalid/non-integral
 * inputs, ENOMEM for allocation failure or EOVERFLOW for an unrepresentable lower index or result size.
 * Integer and rational upper arguments preserve exact coefficient products and final fraction reduction.
 * Exact complex arguments preserve exact components; finite real/complex arguments use guarded products
 * at their existing precision, regenerating original named components on every retry. Lower indices above
 * 4096 for floating/complex upper arguments currently return EOVERFLOW; non-integral lower arguments
 * await the gamma family. Non-negative integral n with k>n returns zero. Defaults and borrowed inputs
 * are unchanged; immutable independent calls are reentrant.
 */
number2_t num2_binomial(const number2_t n, const number2_t k);

/**
 * @brief Convert a real numerical value to IEEE binary64 with nearest-even rounding.
 * @param number Borrowed integer, rational, finite float or real-axis complex container, unchanged and never retained.
 * @return Nearest-even double, signed infinity on overflow, signed zero on underflow, or NaN with EINVAL
 * for invalid input and EDOM for a non-real value. Subnormal and halfway results are independent of the
 * host rounding direction. Integer and ordinary finite conversion allocate no numerical storage;
 * fractions may allocate temporary exact integers and named constants may grow their immutable cache.
 * Allocation failure returns NaN with ENOMEM; other generation failures retain errno. Stored source
 * precision, exactness, precision defaults and host mode remain unchanged. Immutable calls are reentrant.
 */
double num2_to_double(const number2_t number);

/**
 * @brief Convert a real value to a nearest-leading-double and nearest exact-residual qfloat pair.
 * @param number Borrowed integer, fraction, finite float or real-axis complex container, unchanged and never retained.
 * @return Pair whose hi is nearest-even binary64 and whose lo is nearest-even binary64 of number-hi.
 * A leading overflow returns signed infinity with a zero low component; invalid/non-real inputs return
 * QF_NAN with EINVAL/EDOM. Exact residual zero has a positive low zero; other underflow signs survive.
 * Source digits are retained through both decisions, including sparse residuals beyond106 relative bits.
 * Ordinary integer/finite conversion allocates no numerical owners; fractions may use exact temporary
 * arithmetic and named constants may grow their immutable cache. Shared identities generate at least
 * the native output budget; explicit rounded snapshots retain their stored digits. Allocation/range failures return QF_NAN
 * with errno set. Defaults, source precision and host rounding mode remain unchanged; immutable calls are reentrant.
 */
qfloat_t num2_to_qfloat(const number2_t number);

/**
 * @brief Convert an exact real value to a normalised binary mantissa and separate exponent.
 * @param number Borrowed integer or rational.
 * @param exponent Required output for the binary exponent.
 * @return Signed mantissa of magnitude in [0.5,1); zero for zero. Integer conversion rounds towards zero,
 * while rational conversion rounds to nearest, ties to even. NaN with errno on invalid input, allocation
 * failure or exponent overflow. The exponent output is unchanged on failure.
 */
double num2_to_double_exp(number2_t number, long *exponent);

/**
 * @brief Convert exactly to a signed native long.
 * @param number Borrowed integer.
 * @param value Required destination, written only if the integer fits.
 * @return True on exact success; false preserves output for invalid input or overflow. No allocation.
 */
bool num2_to_long(number2_t number, long *value);

/**
 * @brief Convert exactly to an unsigned native long.
 * @param number Borrowed integer.
 * @param value Required destination, written only if the integer fits.
 * @return True on exact success; false preserves output for invalid input, negative input or overflow. No allocation.
 */
bool num2_to_ulong(number2_t number, unsigned long *value);

/**
 * @brief Check representability in a specified primitive integer width.
 * @param number Borrowed integer.
 * @param bits Positive target width in bits.
 * @param is_signed True selects a two's-complement signed target; false an unsigned target.
 * @return True when representable; false for invalid input or zero width. No allocation.
 */
bool num2_fits_integer(number2_t number, unsigned bits, bool is_signed);

/**
 * @brief Test an integer for primality, using deterministic evidence through 64 bits.
 * @param number Borrowed integer, never modified or retained.
 * @return True for a proven 64-bit prime or a larger probable prime passing 32 fixed strong witnesses;
 * false for invalid inputs, composites or allocation failure. Larger true results are not proofs.
 * No input storage is retained; work grows with the bit length.
 */
bool num2_is_prime(const number2_t number);

/**
 * @brief Distinguish a proven prime, a composite and an unresolved probable prime.
 * @param number Borrowed integer, never modified or retained.
 * @return PRIME for deterministic evidence through 64 bits, COMPOSITE for a witnessed composite,
 * or UNKNOWN for a larger probable prime, invalid input or failure. Inputs remain unchanged.
 */
number2_primality_t num2_prove_prime(const number2_t number);

/**
 * @brief Factorise a positive integer completely, retaining proven factors only.
 * @param number Borrowed positive integer, never modified or retained.
 * @return Owned complete ascending factorisation, or NULL for invalid input or allocation failure.
 * One has an empty factorisation. Release with num2_factors_free(); no partial result is returned.
 * Native composites use deterministic primality testing and bounded Pollard searches with an exact trial fallback.
 * Larger unresolved factors use exact trial division; runtime can be very large and has no fixed work budget.
 */
number2_factors_t *num2_factors(const number2_t number);

/**
 * @brief Release a complete factorisation and all its independently owned prime values.
 * @param factors Owned result to consume, or NULL. All entries become invalid after this call.
 * @return Nothing. No borrowed numerical input is destroyed.
 */
void num2_factors_free(number2_factors_t *factors);

/**
 * @brief Create an independent reproducible pseudo-random integer stream.
 * @param seed Initial seed expanded into a non-zero private generator state.
 * @return Owned generator released with num2_random_free(), or NULL on allocation failure. Not suitable for
 * cryptography.
 */
num2_random_t *num2_random_new(uint64_t seed);

/**
 * @brief Release a pseudo-random integer stream.
 * @param random Owned generator to consume, or NULL.
 * @return Nothing. All views expire; concurrent use of one generator requires external synchronisation.
 */
void num2_random_free(num2_random_t *random);

/**
 * @brief Generate a uniform integer in [0,2^bits).
 * @param random Borrowed mutable generator, exclusively accessed for this call.
 * @param bits Maximum bit length; zero returns zero.
 * @return Owned integer released with num2_destroy(), or invalid on invalid generator, size or allocation failure.
 * Generator state may advance on failure.
 */
number2_t num2_random_bits(num2_random_t *random, size_t bits);

/**
 * @brief Generate an unbiased integer below a positive bound by rejection sampling.
 * @param random Borrowed mutable generator, exclusively accessed for this call.
 * @param bound Borrowed positive integer.
 * @return Owned uniform integer in [0,bound), released with num2_destroy(), or invalid on input, domain or allocation
 * failure.
 */
number2_t num2_random_below(num2_random_t *random, number2_t bound);

/**
 * @brief Generate an integer with alternating random-length bit runs for stress testing.
 * @param random Borrowed mutable generator, exclusively accessed for this call.
 * @param bits Requested exact bit length; zero returns zero.
 * @return Owned non-negative integer released with num2_destroy(), or invalid on input, size or allocation failure.
 * Distribution is deliberately non-uniform.
 */
number2_t num2_random_runs(num2_random_t *random, size_t bits);

/**
 * @brief Borrow an independent numerical handle for typed numerical formatting.
 * @param value Borrowed live number, retained shallowly until the format call completes.
 * @return Allocation-free descriptor; never destroys or modifies the number.
 * Supports default, n and N presentations, outer sign/alignment/width, colours and compiled numeric masks.
 * Like number_t, n/N precision leaves exact values exact. The additional d presentation rejects precision.
 * Masks support exact decimal rounding, percentages, scientific notation and mixed/improper fractions.
 * Floating n/N output rounds decimal text natively; complex components retain their independent types.
 * Dms presentation formats a real input as radians using num2_to_dms(), with fractional-second precision.
 * Keep value alive and unchanged throughout rendering; separate values may be formatted concurrently.
 * @note Including this header enables FMT() selection. Capturing does not change formatting diagnostics.
 */
fmt_arg_t fmt_arg_number2(number2_t value);

/**
 * @brief Obtain this module's immutable exact-number input adapter.
 * @return Borrowed process-lifetime adapter; never free it. SCAN() selects it automatically for number2_t.
 * Accepts exact decimal integers, finite decimal literals, ASCII fractions and Unicode fraction forms. Parse failures preserve
 * the preceding destination. Successful scans replace its unique ownership; initialise it to zero or a live value.
 * No allocation or diagnostic change occurs when obtaining the adapter; independent calls are reentrant.
 */
const fmt_scan_adapter_t *fmt_scan_adapter_number2(void);

#undef MARS_SCAN_SELECT_NUM2_
/** @brief Select native exact-number input conversion without evaluating the destination. */
#define MARS_SCAN_SELECT_NUM2_(value, next) \
    _Generic(&(value), number2_t *: fmt_scan_adapter_number2(), default: next)

#undef MARS_FMT_SELECT_NUM2_
/** @brief Enable this module's constructor in FMT() without changing other type associations. */
#define MARS_FMT_SELECT_NUM2_(value, next) _Generic((value), number2_t: fmt_arg_number2, default: next)

#endif
