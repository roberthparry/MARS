/**
 * @file number2_dispatch_internal.h
 * @brief Private representation registry and primitive operation contract for number2.
 *
 * The common numerical facade and backend implementations share these declarations.
 * Handles carry inline integer or floating value bits, or a payload pointer, plus an immutable
 * operation-table pointer. All persistent storage remains opaque. Reserved representation
 * identifiers do not enable construction, coercion or arithmetic for unfinished backends.
 * The private numr real-value layer groups numz, numq and numf storage, including inline
 * integer and floating values. The private numc owner contains two numr components. Registry kinds
 * identify concrete storage backends rather than the collective real-value layer.
 * Public callers use number2-t.h and never select or inspect an operation table.
 */
#pragma once

#if !defined(MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS)
#error "Define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS immediately before including number2_dispatch_internal.h"
#endif

#include "number2-t.h"

/** @brief Private representation identifiers; unregistered entries have no operational backend. */
typedef enum _number2_kind_t {
    NUMBER2_INVALID, /**< Invalid or unavailable representation. */
    NUMBER2_INTEGER, /**< Signed exact integer, implemented by numz. */
    NUMBER2_U16, /**< Inline unsigned 16-bit integer. */
    NUMBER2_I16, /**< Inline signed 16-bit integer. */
    NUMBER2_U32, /**< Inline unsigned 32-bit integer. */
    NUMBER2_I32, /**< Inline signed 32-bit integer. */
    NUMBER2_U64, /**< Inline unsigned 64-bit integer. */
    NUMBER2_I64, /**< Inline signed 64-bit integer. */
    NUMBER2_U128, /**< Inline unsigned 128-bit integer. */
    NUMBER2_I128, /**< Inline signed 128-bit integer. */
    NUMBER2_RATIONAL, /**< Reduced exact rational, implemented by numq. */
    NUMBER2_FLOAT, /**< Native finite numf owner, also admitted by the real-only numr layer. */
    NUMBER2_COMPLEX, /**< Native numc owner containing two independently typed numr components. */
    NUMBER2_KIND_COUNT /**< Exclusive bound for registry indexing. */
} number2_kind_t;

/** @brief Logical operation indices shared by concrete integer tables. */
typedef enum _number2_bitwise_operation_t {
    NUMBER2_BITWISE_AND, /**< Infinite two's-complement intersection. */
    NUMBER2_BITWISE_OR, /**< Infinite two's-complement union. */
    NUMBER2_BITWISE_XOR, /**< Infinite two's-complement exclusive OR. */
    NUMBER2_BITWISE_COUNT /**< Exclusive logical-operation bound. */
} number2_bitwise_operation_t;

/** @brief Exact binary-operation columns shared by primitive rows and the arbitrary-width backend. */
typedef enum _number2_integer_operation_t {
    NUMBER2_ADD, /**< Exact addition. */
    NUMBER2_SUBTRACT, /**< Exact subtraction. */
    NUMBER2_MULTIPLY, /**< Exact multiplication. */
    NUMBER2_GCD, /**< Non-negative greatest common divisor. */
    NUMBER2_INTEGER_OPERATION_COUNT /**< Exclusive operation-column bound. */
} number2_integer_operation_t;

/** @brief Concrete signed-copy action, selected before inspecting a value's private representation. */
typedef enum _number2_sign_mode_t {
    NUMBER2_SIGN_NEGATIVE = -1, /**< Copy the magnitude with a negative sign; zero remains unsigned. */
    NUMBER2_SIGN_REVERSE = 0,   /**< Reverse the source sign, preserving zero. */
    NUMBER2_SIGN_POSITIVE = 1   /**< Copy the non-negative magnitude. */
} number2_sign_mode_t;

/**
 * @brief Immutable primitive operations for one representation, borrowing inputs and numerical payloads.
 * @note Successful constructors and clones return independently owned handles, released through
 * destroy(). Arithmetic and copy permit input/destination aliases; failure preserves numerical
 * destinations. divmod requires distinct destination payloads. No callback retains input handles.
 * Core lifecycle and arithmetic slots are mandatory; optional native slots document their fallbacks.
 * Payload callbacks receive non-NULL
 * payloads of this representation: the facade checks handle validity and compatibility first.
 * Independent values are thread-safe; shared values and associated arenas require serialisation.
 */
typedef struct _number2_backend_t {
    /**
     * @brief Owning arithmetic/GCD results written directly into the ABI return destination.
     * @param left Borrowed valid handle, never consumed or modified; arithmetic rows receive their common representation.
     * @param right Borrowed valid handle; GCD accepts mixed primitive representations, and heap methods may borrow natives.
     * @return Independent exact result, or invalid on promotion allocation failure; release with num2_destroy().
     * Every registered integer row supplies every entry. Column indices agree with binary[].
     */
    number2_t (*owned_binary[NUMBER2_INTEGER_OPERATION_COUNT])(const number2_t *left, const number2_t *right);

    number2_kind_t kind; /**< Representation registered by this table. */
    bool exact; /**< Whether the representation stores exact numerical values. */
    bool primitive; /**< Whether the handle stores native bits instead of an owning payload pointer. */
    bool primitive_signed; /**< Whether native bits use a signed two's-complement interpretation. */
    /** @brief Representation-local byte: integer sign placement or non-integer inline payload selection. */
    union {
        unsigned char primitive_sign_shift; /**< Active for primitive rows: shift placing the sign at bit127. */
        unsigned char inline_payload; /**< Active for non-primitive rows: one for handle-local numerical storage. */
    };

    /**
     * @brief Capture a native primitive bit pattern in this concrete representation.
     * @param bits Two's-complement or unsigned pattern, proved representable by the caller's coercion matrix.
     * @return Owned allocation-free value; NULL for this slot indicates non-primitive storage.
     */
    number2_t (*from_bits)(unsigned __int128 bits);

    /**
     * @brief Read a native primitive as a sign-extended or zero-extended 128-bit pattern.
     * @param number Borrowed valid handle of this representation, not retained or modified.
     * @return Exact extended pattern, with no allocation or failure; NULL slot for non-primitives.
     */
    unsigned __int128 (*native_bits)(const number2_t *number);

    /**
     * @brief Read the normalised magnitude length without exposing storage.
     * @param number Borrowed valid handle, not retained or modified.
     * @return Significant word count, zero for numerical zero; no allocation or failure.
     */
    size_t (*word_count)(const number2_t *number);

    /**
     * @brief Read a magnitude word through this representation's native accessor.
     * @param number Borrowed valid handle, not retained or modified.
     * @param index Least-significant-first word index.
     * @return Magnitude word, or zero beyond the normalised span; no allocation or failure.
     */
    uint64_t (*word)(const number2_t *number, size_t index);

    /** @brief Logical columns selected by primitive: native payload methods or independently owned heap methods. */
    union {
        /**
         * @brief Concrete native logical operations, active only for primitive rows.
         * @param left Borrowed input payload in the selected common primitive representation.
         * @param right Borrowed input payload in the same representation.
         * @param result Borrowed primitive destination, updated only on success.
         * @return True on exact success; false preserves result on allocation failure. Inputs are never retained.
         */
        bool (*bitwise[NUMBER2_BITWISE_COUNT])(const void *left, const void *right, void *result);

        /**
         * @brief Concrete owning logical operations, active only for non-primitive rows.
         * @param left Borrowed valid handle of this representation, unchanged and never retained.
         * @param right Borrowed valid handle of the same representation; may equal left.
         * @return Independently owned exact result, released with num2_destroy(), or invalid on allocation/size failure.
         * Every non-primitive integer row supplies every column. Independent read-only calls are reentrant.
         */
        number2_t (*owned_bitwise[NUMBER2_BITWISE_COUNT])(const number2_t *left, const number2_t *right);
    };

    /**
     * @brief Required concrete complement method for an infinite integer bit sequence.
     * @param number Borrowed valid native integer, not modified or retained.
     * @return Independently owned complement, or invalid on allocation failure; release with num2_destroy().
     * Every registered row supplies this method, using an explicit fallback when no dedicated kernel exists.
     */
    number2_t (*complement)(number2_t number);

    /**
     * @brief Required concrete exact left-shift method.
     * @param number Borrowed valid native integer, not modified or retained.
     * @param bits Signed distance; negatives shift right arithmetically.
     * @return Owned exact result, promoting when needed, or invalid on allocation/range failure.
     * Release with num2_destroy(); no input storage is retained.
     * Every registered row supplies a concrete method or explicit span fallback; NULL is unsupported.
     */
    number2_t (*shift_left)(number2_t number, long bits);

    /**
     * @brief Required concrete arithmetic right-shift method.
     * @param number Borrowed valid native integer, not modified or retained.
     * @param bits Signed distance; negatives shift left exactly.
     * @return Owned exact result, or invalid on allocation/range failure; release with num2_destroy().
     * Every registered row supplies a concrete method or explicit span fallback; NULL is unsupported.
     */
    number2_t (*shift_right)(number2_t number, long bits);

    /**
     * @brief Compare two valid payloads of this representation without allocation.
     * @param left Borrowed first payload, not modified or retained.
     * @param right Borrowed second payload, not modified or retained.
     * @return -1, zero or one according to the exact numerical ordering; no failure occurs.
     */
    int (*compare)(const void *left, const void *right);

    /**
     * @brief Clone an integer with a specified concrete signed-copy action.
     * @param value Borrowed valid integer handle, not consumed or modified.
     * @param mode Select negative magnitude, reversed source sign or non-negative magnitude; zero stays unsigned.
     * @return Independently owned integer, or invalid on allocation failure; release with num2_destroy().
     */
    number2_t (*with_sign)(number2_t value, number2_sign_mode_t mode);

    /**
     * @brief Construct a zero in this representation.
     * @return Independently owned handle to release with num2_destroy(), or invalid on allocation failure.
     */
    number2_t (*create)(void);

    /**
     * @brief Capture a native integer using this backend's construction policy.
     * @param value Signed native input, captured without retaining caller storage.
     * @return Owned handle, possibly in a narrower concrete primitive representation, or invalid on allocation failure.
     * Release with num2_destroy().
     */
    number2_t (*from_long)(long value);

    /**
     * @brief Parse this representation's supported numerical syntax.
     * @param text Borrowed NUL-terminated input, never retained; NULL is rejected.
     * @return Owned handle to release with num2_destroy(), or invalid on syntax/allocation failure.
     */
    number2_t (*from_string)(const char *text);

    /**
     * @brief Clone persistent numerical storage independently.
     * @param value Borrowed valid handle of this representation; not consumed.
     * @return Owned copy to release with num2_destroy(), or invalid on allocation failure.
     */
    number2_t (*clone)(number2_t value);

    /**
     * @brief Release an owned payload and clear its handle.
     * @param value Owning handle of this representation; NULL is harmless.
     * @return Nothing. The payload and all views into it become invalid.
     */
    void (*destroy)(number2_t *value);

    /**
     * @brief Replace a valid destination with a native integer.
     * @param value Borrowed destination handle, updated without changing its scratch policy.
     * @param input Signed input to capture numerically.
     * @return true on success; false preserves the numerical destination on allocation failure.
     */
    bool (*set_long)(number2_t *value, long input);

    /**
     * @brief Inspect the numerical sign of a valid real value.
     * @param value Borrowed handle of this representation, not modified.
     * @return -1, 0 or 1; this callback currently applies only to real representations.
     */
    int (*sign)(const number2_t *value);

    /**
     * @brief Render a valid numerical payload exactly as decimal C text.
     * @param value Borrowed non-NULL payload of this representation, not modified or retained.
     * @return Owned NUL-terminated text released with free(), or NULL on allocation/size failure with errno set.
     * Independent calls are reentrant; shared mutation requires serialisation.
     */
    char *(*to_text)(const void *value);

    /**
     * @brief Copy a value into reusable compatible storage.
     * @param result Borrowed destination handle, possibly equal to value; scratch policy is retained.
     * @param value Borrowed source handle of this representation.
     * @return true on success; false preserves result numerically on allocation failure.
     */
    bool (*copy)(number2_t *result, const number2_t *value);

    /**
     * @brief Exact arithmetic columns selected directly by number2_integer_operation_t.
     * @param left Borrowed first operand payload.
     * @param right Borrowed second operand payload, possibly equal to left for a square.
     * @param result Borrowed destination payload, which may alias either input.
     * @return true on success; false preserves result numerically on allocation failure.
     * ADD, SUBTRACT and MULTIPLY retain exact signed results and promote overflow.
     * GCD returns a non-negative value, with gcd(0,0) equal to zero. Destinations
     * retain their scratch policy; no callback consumes or retains its inputs.
     */
    bool (*binary[NUMBER2_INTEGER_OPERATION_COUNT])(const void *left, const void *right, void *result);

    /**
     * @brief Divide compatible integer payloads with a quotient truncated towards zero.
     * @param left Borrowed dividend payload.
     * @param right Borrowed divisor payload; zero is rejected before either destination changes.
     * @param quotient Borrowed destination payload, distinct from remainder; may alias either input.
     * @param remainder Borrowed destination payload, distinct from quotient; may alias either input.
     * @return true on success; false preserves both numerical destinations for zero divisor or allocation failure.
     * The dispatcher proves distinct destination payloads before calling. Results retain no borrowed operand storage.
     */
    bool (*divmod)(const void *left, const void *right, void *quotient, void *remainder);

    /** @brief Exact and finite/Cartesian families share the final slot, retaining the dense native row stride. */
    union {
        /**
         * @brief Compute a concrete integer's floor square root; NULL rejects this operation.
         * @param number Borrowed valid handle of this concrete representation; not modified or retained.
         * @return Independently owned exact non-negative root, or invalid for a negative argument (EDOM),
         * allocation failure or an excessive storage bound.
         * Active only in exact representation rows. Release with num2_destroy(). Independent calls are
         * reentrant; native methods do not allocate.
         */
        number2_t (*integer_root)(number2_t number);

        /**
         * @brief Scale a concrete finite or Cartesian value without rounding its decimal factor first.
         * @param number Borrowed live handle of this representation, unchanged and never retained.
         * @param exponent10 Non-zero signed decimal exponent; zero source values retain their storage policy.
         * @return Independent scoped num2_destroy() owner, or invalid with EINVAL/ENOMEM/EOVERFLOW/ERANGE.
         * Active only in finite/Cartesian rows: floating components round once and exact Cartesian
         * components remain exact. Exact rows use their common integer/rational implementation.
         * The concrete row selects the effective precision without repeating generic source dispatch.
         * Defaults and host mode stay unchanged; calls are reentrant.
         */
        number2_t (*multiply_pow10)(number2_t number, int exponent10);
    };

} number2_backend_t;

/** @brief Immutable integer primitive table; its payload layout belongs exclusively to numz.c. */
extern const number2_backend_t number2_numz_backend;

/** @brief Immutable reduced-rational operation row; its payload remains private to numq. */
extern const number2_backend_t number2_numq_backend;

/** @brief Immutable finite floating operation row; numerical storage remains private to numf. */
extern const number2_backend_t number2_numf_backend;

/**
 * @brief Obtain the immutable floating dispatch variant for allocation-free inline dyadics.
 * @return Static-lifetime floating row, initialised once without allocation or numerical work.
 * Only the payload-location policy differs from the owning floating row. Numerical kind and public
 * API remain unchanged. Concurrent first callers synchronise through pthread_once(); subsequent
 * numerical owners may retain the row for the process lifetime. No input or precision default changes.
 */
const number2_backend_t *num2_float_inline_dispatch(void);

/** @brief Immutable complex operation row; each owner embeds two independently typed numr values. */
extern const number2_backend_t number2_numc_backend;

/**
 * @brief Copy a validated arbitrary-width integer with the dispatch row's selected sign action.
 * @param value Borrowed integer-backend handle, unchanged and not consumed; primitive handles are unsupported.
 * @param mode Reverse the original sign, force a positive magnitude or force a negative magnitude. Zero stays zero.
 * @return Independent owning integer released with num2_destroy(), or invalid on allocation or size failure.
 * The complete integer constructor retains temporary-scope registration. No input is retained; immutable
 * values may be read concurrently, while mutation requires serialisation.
 */
number2_t numz_with_sign_owned(number2_t value, number2_sign_mode_t mode);

/**
 * @brief Find a registered representation without constructing a numerical value.
 * @param kind Representation identifier, including possibly invalid or out-of-range values.
 * @return Borrowed immutable table of static lifetime, or NULL for unavailable identifiers.
 * @note Does not allocate or mutate state; safe to call concurrently.
 */
const number2_backend_t *num2_backend_for_kind(number2_kind_t kind);

/**
 * @brief Read a known-live concrete payload without retaining storage.
 * @param value Required live handle, never forged or shallow-destroyed.
 * @return Borrowed inline handle address or heap payload, valid only while the handle remains live and unchanged.
 */
static inline void *num2_live_payload(const number2_t *value) {
    const number2_backend_t *backend = (const number2_backend_t *)value->storage[2];
    return backend->primitive || backend->inline_payload ? (void *)value : (void *)value->storage[0];
}

/**
 * @brief Read an optional numerical payload, selecting its concrete storage policy.
 * @param value Borrowed valid or cleared handle, or NULL; no storage is retained.
 * @return Borrowed inline handle address or heap payload, or NULL for invalid input.
 */
static inline void *num2_payload(const number2_t *value) {
    return value && value->storage[2] ? num2_live_payload(value) : NULL;
}

/**
 * @brief Read a handle's representation operations without inspecting its numerical payload.
 * @param value Borrowed handle, or NULL; must follow the public ownership contract.
 * @return Borrowed immutable table of static lifetime, or NULL for an invalid handle.
 */
static inline const number2_backend_t *num2_backend_of(const number2_t *value) {
    return value ? (const number2_backend_t *)value->storage[2] : NULL;
}

/** @brief Recognise a shared constant without reading or materialising its numerical payload.
 * @param value Borrowed live or cleared handle, or NULL; unchanged and not retained.
 * @return True for a non-primitive handle carrying its immutable constant identity; allocates nothing.
 * Primitive word one remains numerical storage and must never be interpreted as an identity.
 */
static inline bool num2_immortal_handle(const number2_t *value) {
    const number2_backend_t *backend = num2_backend_of(value);
    return backend && !backend->primitive && value->storage[1] != 0 && !backend->inline_payload;
}

/**
 * @brief Transfer a backend payload into an owning handle without allocation.
 * @param payload Owned payload, or NULL on construction failure.
 * @param backend Borrowed immutable table of static lifetime, required when payload is non-NULL.
 * @return Owning handle to release through num2_destroy(), or an invalid handle for NULL payload.
 */
static inline number2_t num2_wrap(void *payload, const number2_backend_t *backend) {
    return (number2_t){{(uintptr_t)payload, 0, payload ? (uintptr_t)backend : 0}};
}
