/**
 * @file expr_internal.h
 * @brief Private expression graph layout and operator machinery.
 *
 * Defines node metadata, operation kinds, vtables and helpers used throughout the expression implementation. Other
 * modules must use expr_t or the controlled src/internal/expr_internal.h interface rather than depend
 * directly on this full layout.
 *
 * This header is an implementation detail under src/, not an installed public API. Keep its consumers within the
 * documented module boundary and preserve any explicit internal-access guards.
 *
 * Ownership model (internal summary):
 *   • Every expr_t is a reference-counted node.
 *   • Arithmetic builders retain their children; they never steal ownership.
 *   • expr_get_deriv() returns a borrowed pointer to f->dx.
 *   • Derivative builders normally produce owning handles.
 *     expr_create_nth_deriv(0, ...) instead returns its borrowed input unchanged.
 */

#ifndef EXPR_INTERNAL_H
#define EXPR_INTERNAL_H

#if !defined(MARS_EXPR_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_EXPR_INTERNAL_ACCESS."
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "qfloat-t.h"
#include "dictionary-t.h"
#include "expression-t.h"
#include "expr_context-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"

#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_computation_internal.h"

/**
 * @brief Retain authored calculus nodes whilst parsing source for the expression module's presentation adapter.
 * @param[in] text Borrowed native mathematical source; not modified or retained. NULL is invalid.
 * @param[out] bnd_out Optional output receiving owned binding metadata, released with expr_bindings_free().
 * @return Owned expression released with expr_free(), or NULL on invalid source or allocation failure.
 * Parser diagnostics may be written to stderr. No input ownership transfers to the parser.
 * @note Uses the ordinary expression grammar with calculus evaluation temporarily disabled for this thread.
 * The previous parsing mode is restored on success and failure. Explicit later simplification may evaluate nodes.
 * This function is private to expression; public TeX conversion selects its presentation behaviour automatically.
 */
expr_t *expr_from_text_preserving_calculus_internal(const string_t *text, expr_bindings_t **bnd_out);

/**
 * @brief Detect calculus nodes that expression presentation must retain without ordinary beautification.
 * @param[in] expr Borrowed expression kept alive by the caller throughout inspection, or NULL.
 * @return True when any visited node is a derivative, integral, integral transform, summation or product;
 * false for NULL or when none is present. The function neither allocates a result nor transfers ownership.
 * @note Inspects graph structure without evaluating or modifying nodes. Intended only for expression internals.
 */
bool expr_contains_calculus_request(const expr_t *expr);

typedef enum { EXPR_OP_ATOM, EXPR_OP_UNARY, EXPR_OP_BINARY } expr_arity_t;

/**
 * @brief Native expression operation identifiers in alphabetical order.
 * @details Dispatch tables use these symbolic identifiers; EXPR_KIND_COUNT remains the final sentinel.
 */
typedef enum {
    EXPR_KIND_ABS,                          /**< Native abs expression operation. */
    EXPR_KIND_ACOS,                         /**< Native acos expression operation. */
    EXPR_KIND_ACOSEC,                       /**< Native acosec expression operation. */
    EXPR_KIND_ACOSECH,                      /**< Native acosech expression operation. */
    EXPR_KIND_ACOSH,                        /**< Native acosh expression operation. */
    EXPR_KIND_ACOT,                         /**< Native acot expression operation. */
    EXPR_KIND_ACOTH,                        /**< Native acoth expression operation. */
    EXPR_KIND_ADD,                          /**< Native add expression operation. */
    EXPR_KIND_ANALYTIC_DELTA,               /**< Native analytic delta expression operation. */
    EXPR_KIND_APPELL_F1,                    /**< Appell F₁ application. */
    EXPR_KIND_APPELL_F2,                    /**< Appell F₂ application. */
    EXPR_KIND_APPELL_F3,                    /**< Appell F₃ application. */
    EXPR_KIND_APPELL_F4,                    /**< Appell F₄ application. */
    EXPR_KIND_ARBITRARY_FUNCTION,           /**< Native arbitrary function expression operation. */
    EXPR_KIND_ARCCOVERCOS,                  /**< Native arccovercos expression operation. */
    EXPR_KIND_ARCCOVERSIN,                  /**< Native arccoversin expression operation. */
    EXPR_KIND_ARCHACOVERCOS,                /**< Native archacovercos expression operation. */
    EXPR_KIND_ARCHACOVERSIN,                /**< Native archacoversin expression operation. */
    EXPR_KIND_ARCHAVERCOS,                  /**< Native archavercos expression operation. */
    EXPR_KIND_ARCHAVERSIN,                  /**< Native archaversin expression operation. */
    EXPR_KIND_ARCVERCOS,                    /**< Native arcvercos expression operation. */
    EXPR_KIND_ARCVERSIN,                    /**< Native arcversin expression operation. */
    EXPR_KIND_ARGUMENT_LIST,                /**< Native argument list expression operation. */
    EXPR_KIND_ASEC,                         /**< Native asec expression operation. */
    EXPR_KIND_ASECH,                        /**< Native asech expression operation. */
    EXPR_KIND_ASIN,                         /**< Native asin expression operation. */
    EXPR_KIND_ASINH,                        /**< Native asinh expression operation. */
    EXPR_KIND_ATAN,                         /**< Native atan expression operation. */
    EXPR_KIND_ATAN2,                        /**< Native atan2 expression operation. */
    EXPR_KIND_ATANH,                        /**< Native atanh expression operation. */
    EXPR_KIND_BESSEL_I,                     /**< Native bessel i expression operation. */
    EXPR_KIND_BESSEL_J,                     /**< Native bessel j expression operation. */
    EXPR_KIND_BESSEL_K,                     /**< Native bessel k expression operation. */
    EXPR_KIND_BESSEL_Y,                     /**< Native bessel y expression operation. */
    EXPR_KIND_BETA,                         /**< Native beta expression operation. */
    EXPR_KIND_BIT_AND,                      /**< Native bit and expression operation. */
    EXPR_KIND_BIT_LENGTH,                   /**< Exact integer bit length operation. */
    EXPR_KIND_BIT_NOT,                      /**< Native bit not expression operation. */
    EXPR_KIND_BIT_OR,                       /**< Native bit or expression operation. */
    EXPR_KIND_BIT_XOR,                      /**< Native bit xor expression operation. */
    EXPR_KIND_CAUSAL_CONVOLUTION,           /**< Native causal convolution expression operation. */
    EXPR_KIND_CEIL,                         /**< Native ceil expression operation. */
    EXPR_KIND_CHEBYSHEV_T,                  /**< Native chebyshev t expression operation. */
    EXPR_KIND_CHEBYSHEV_U,                  /**< Native chebyshev u expression operation. */
    EXPR_KIND_CIRC,                         /**< Native circ expression operation. */
    EXPR_KIND_CLAUSEN,                      /**< Native clausen expression operation. */
    EXPR_KIND_CLAUSEN2,                     /**< Native clausen2 expression operation. */
    EXPR_KIND_CLAUSEN2INV,                 /**< Native clausen2inv expression operation. */
    EXPR_KIND_CLEAR_BIT,                    /**< Exact integer clear bit operation. */
    EXPR_KIND_CONJ,                         /**< Native conj expression operation. */
    EXPR_KIND_CONST,                        /**< Numerical constant leaf. */
    EXPR_KIND_CONVOLUTION,                  /**< Native convolution expression operation. */
    EXPR_KIND_COS,                          /**< Native cos expression operation. */
    EXPR_KIND_COSEC,                        /**< Native cosec expression operation. */
    EXPR_KIND_COSECH,                       /**< Native cosech expression operation. */
    EXPR_KIND_COSH,                         /**< Native cosh expression operation. */
    EXPR_KIND_COT,                          /**< Native cot expression operation. */
    EXPR_KIND_COTH,                         /**< Native coth expression operation. */
    EXPR_KIND_COVERCOS,                     /**< Native covercos expression operation. */
    EXPR_KIND_COVERSIN,                     /**< Native coversin expression operation. */
    EXPR_KIND_CUBRT,                        /**< Native cubrt expression operation. */
    EXPR_KIND_DELTA,                        /**< Native delta expression operation. */
    EXPR_KIND_DIGAMMA,                      /**< Native digamma expression operation. */
    EXPR_KIND_DIGAMMAINV,                  /**< Native digammainv expression operation. */
    EXPR_KIND_DILOG,                        /**< Native dilog expression operation. */
    EXPR_KIND_DILOGINV,                    /**< Native diloginv expression operation. */
    EXPR_KIND_DIV,                          /**< Native div expression operation. */
    EXPR_KIND_DIVMOD,                       /**< Exact integer divmod operation. */
    EXPR_KIND_E1,                           /**< Native e1 expression operation. */
    EXPR_KIND_EI,                           /**< Native ei expression operation. */
    EXPR_KIND_ERF,                          /**< Native erf expression operation. */
    EXPR_KIND_ERFC,                         /**< Native erfc expression operation. */
    EXPR_KIND_ERFCINV,                      /**< Native erfcinv expression operation. */
    EXPR_KIND_ERFINV,                       /**< Native erfinv expression operation. */
    EXPR_KIND_EXP,                          /**< Native exp expression operation. */
    EXPR_KIND_FACTORIAL,                    /**< Native factorial expression operation. */
    EXPR_KIND_FACTORIALINV,                /**< Native factorialinv expression operation. */
    EXPR_KIND_FACTORS,                      /**< Native factors expression operation. */
    EXPR_KIND_FIBONACCI,                    /**< Native fibonacci expression operation. */
    EXPR_KIND_FINITE_PART,                  /**< Native finite part expression operation. */
    EXPR_KIND_FLOOR,                        /**< Native floor expression operation. */
    EXPR_KIND_FORMAL_DERIVATIVE,            /**< Formal derivative with explicit differentiation coordinates. */
    EXPR_KIND_FOURIER,                      /**< Native fourier expression operation. */
    EXPR_KIND_GAMMA,                        /**< Native gamma expression operation. */
    EXPR_KIND_GAMMAINC_LOWER,               /**< Native gammainc lower expression operation. */
    EXPR_KIND_GAMMAINC_P,                   /**< Native gammainc p expression operation. */
    EXPR_KIND_GAMMAINC_Q,                   /**< Native gammainc q expression operation. */
    EXPR_KIND_GAMMAINC_UPPER,               /**< Native gammainc upper expression operation. */
    EXPR_KIND_GAMMAINV,                     /**< Native gammainv expression operation. */
    EXPR_KIND_GAMMAINV_M1,                  /**< Decreasing positive gamma inverse operation. */
    EXPR_KIND_GCD,                          /**< Native gcd expression operation. */
    EXPR_KIND_GCDEXT,                       /**< Exact integer gcdext operation. */
    EXPR_KIND_HACOVERCOS,                   /**< Native hacovercos expression operation. */
    EXPR_KIND_HACOVERSIN,                   /**< Native hacoversin expression operation. */
    EXPR_KIND_HARMONIC_POLY,                /**< Native harmonic poly expression operation. */
    EXPR_KIND_HAVERCOS,                     /**< Native havercos expression operation. */
    EXPR_KIND_HAVERSIN,                     /**< Native haversin expression operation. */
    EXPR_KIND_HERMITE_H,                    /**< Native hermite h expression operation. */
    EXPR_KIND_HYPERGEOMETRIC_PFQ,           /**< Native hypergeometric pfq expression operation. */
    EXPR_KIND_HYPOT,                        /**< Native hypot expression operation. */
    EXPR_KIND_IMAG_COORDINATE,              /**< Native imag coordinate expression operation. */
    EXPR_KIND_INDEXED_SYMBOL,               /**< Native indexed symbol expression operation. */
    EXPR_KIND_INTEGRAL,                     /**< Native integral expression operation. */
    EXPR_KIND_INTEGRAL_BOUNDS,              /**< Native integral bounds expression operation. */
    EXPR_KIND_INTEGRAL_META,                /**< Native integral meta expression operation. */
    EXPR_KIND_INVE1,                       /**< Native invE1 expression operation. */
    EXPR_KIND_INVEI,                       /**< Native invEi expression operation. */
    EXPR_KIND_INVLI,                       /**< Native invLi expression operation. */
    EXPR_KIND_INVSINC,                     /**< Native invsinc expression operation. */
    EXPR_KIND_INVZETAH_A,                  /**< Native invzetah_a expression operation. */
    EXPR_KIND_INVZETAH_S,                  /**< Native invzetah_s expression operation. */
    EXPR_KIND_INVERSE_FOURIER,              /**< Native inverse fourier expression operation. */
    EXPR_KIND_INVERSE_LAPLACE,              /**< Native inverse laplace expression operation. */
    EXPR_KIND_ISQRT,                        /**< Native isqrt expression operation. */
    EXPR_KIND_IS_PRIME,                     /**< Native is prime expression operation. */
    EXPR_KIND_LAMBERT_S,                    /**< MARS-defined weighted Lambert sum. */
    EXPR_KIND_LAMBERT_W,                    /**< Native lambert w expression operation. */
    EXPR_KIND_LAMBERT_W0,                   /**< Native lambert w0 expression operation. */
    EXPR_KIND_LAMBERT_WM1,                  /**< Native lambert wm1 expression operation. */
    EXPR_KIND_LAMBERT_WN,                   /**< Native lambert wn expression operation. */
    EXPR_KIND_LAPLACE,                      /**< Native laplace expression operation. */
    EXPR_KIND_LAURICELLA_F,                 /**< Native lauricella f expression operation. */
    EXPR_KIND_LCM,                          /**< Native lcm expression operation. */
    EXPR_KIND_LEGENDRE_CHI,                 /**< Native legendre chi expression operation. */
    EXPR_KIND_LERCH_PHI,                    /**< Native lerch phi expression operation. */
    EXPR_KIND_LGAMMA,                       /**< Native lgamma expression operation. */
    EXPR_KIND_LGAMMAINV,                    /**< Native lgammainv expression operation. */
    EXPR_KIND_LGAMMAINV_M1,                 /**< Decreasing positive lgamma inverse operation. */
    EXPR_KIND_LI,                           /**< Native li expression operation. */
    EXPR_KIND_LOG,                          /**< Native log expression operation. */
    EXPR_KIND_LOG10,                        /**< Native log10 expression operation. */
    EXPR_KIND_LOGBETA,                      /**< Native logbeta expression operation. */
    EXPR_KIND_LOMMEL_S,                     /**< Native lommel s expression operation. */
    EXPR_KIND_MOD,                          /**< Native mod expression operation. */
    EXPR_KIND_MODINV,                       /**< Native modinv expression operation. */
    EXPR_KIND_MUL,                          /**< Native mul expression operation. */
    EXPR_KIND_NEG,                          /**< Native neg expression operation. */
    EXPR_KIND_NEXT_PRIME,                   /**< Native next prime expression operation. */
    EXPR_KIND_NONNEGATIVE_INTEGER,          /**< Native nonnegative integer expression operation. */
    EXPR_KIND_NORMAL_CDF,                   /**< Native normal cdf expression operation. */
    EXPR_KIND_NORMAL_LOGPDF,                /**< Native normal logpdf expression operation. */
    EXPR_KIND_NORMAL_PDF,                   /**< Native normal pdf expression operation. */
    EXPR_KIND_NORMAL_LOGPDFINV,            /**< Native normal_logpdfinv expression operation. */
    EXPR_KIND_NORMAL_PDFINV,               /**< Native normal_pdfinv expression operation. */
    EXPR_KIND_ORDERED_DERIVATIVE,           /**< Derivative with an expression-valued order. */
    EXPR_KIND_PARTITION,                    /**< Native partition expression operation. */
    EXPR_KIND_POLYGAMMA,                    /**< Native polygamma expression operation. */
    EXPR_KIND_POLYLOG,                      /**< Native polylog expression operation. */
    EXPR_KIND_POLYLOG1,                     /**< Native polylog1 expression operation. */
    EXPR_KIND_POLYLOG1INV,                 /**< Native polylog1inv expression operation. */
    EXPR_KIND_POW,                          /**< Native pow expression operation. */
    EXPR_KIND_POWMOD,                       /**< Exact integer powmod operation. */
    EXPR_KIND_POW_D,                        /**< Native pow d expression operation. */
    EXPR_KIND_PREV_PRIME,                   /**< Native prev prime expression operation. */
    EXPR_KIND_PRINCIPAL_VALUE,              /**< Native principal value expression operation. */
    EXPR_KIND_PRODUCT,                      /**< Native product expression operation. */
    EXPR_KIND_PROVE_PRIME,                  /**< Exact integer prove prime operation. */
    EXPR_KIND_QDIGAMMA,                     /**< Native qdigamma expression operation. */
    EXPR_KIND_REAL_AT_LEAST,                /**< Indicator that two finite real operands satisfy inclusive ordering. */
    EXPR_KIND_REAL_BOUND,                   /**< Native real bound expression operation. */
    EXPR_KIND_REAL_DOMAIN,                  /**< Native real domain expression operation. */
    EXPR_KIND_REAL_GREATER,                 /**< Indicator that two finite real operands satisfy strict ordering. */
    EXPR_KIND_REAL_PARAMETER,               /**< Native real parameter expression operation. */
    EXPR_KIND_RECT,                         /**< Native rect expression operation. */
    EXPR_KIND_ROOT,                         /**< Native root expression operation. */
    EXPR_KIND_ROUND,                        /**< Native round expression operation. */
    EXPR_KIND_ROUNDN,                       /**< Native roundn expression operation. */
    EXPR_KIND_ROUNDS,                       /**< Native rounds expression operation. */
    EXPR_KIND_SEC,                          /**< Native sec expression operation. */
    EXPR_KIND_SECH,                         /**< Native sech expression operation. */
    EXPR_KIND_SET_BIT,                      /**< Exact integer set bit operation. */
    EXPR_KIND_SGN,                          /**< Native sgn expression operation. */
    EXPR_KIND_SHL,                          /**< Native shl expression operation. */
    EXPR_KIND_SHR,                          /**< Native shr expression operation. */
    EXPR_KIND_SIN,                          /**< Native sin expression operation. */
    EXPR_KIND_SINC,                         /**< Native sinc expression operation. */
    EXPR_KIND_SINH,                         /**< Native sinh expression operation. */
    EXPR_KIND_SQRT,                         /**< Native sqrt expression operation. */
    EXPR_KIND_STEP,                         /**< Native step expression operation. */
    EXPR_KIND_STRUVE_H,                     /**< Native struve h expression operation. */
    EXPR_KIND_STRUVE_L,                     /**< Native struve l expression operation. */
    EXPR_KIND_SUB,                          /**< Native sub expression operation. */
    EXPR_KIND_SUMMATION,                    /**< Native summation expression operation. */
    EXPR_KIND_TAN,                          /**< Native tan expression operation. */
    EXPR_KIND_TANH,                         /**< Native tanh expression operation. */
    EXPR_KIND_TEST_BIT,                     /**< Exact integer test bit operation. */
    EXPR_KIND_TRI,                          /**< Native tri expression operation. */
    EXPR_KIND_TRIGAMMA,                     /**< Native trigamma expression operation. */
    EXPR_KIND_TRIGAMMAINV,                 /**< Native trigammainv expression operation. */
    EXPR_KIND_TETRAGAMMA,                   /**< Native tetragamma expression operation. */
    EXPR_KIND_TETRAGAMMAINV,               /**< Native tetragammainv expression operation. */
    EXPR_KIND_VAR,                          /**< Variable leaf. */
    EXPR_KIND_VERCOS,                       /**< Native vercos expression operation. */
    EXPR_KIND_VERSIN,                       /**< Native versin expression operation. */
    EXPR_KIND_ZATAHP,                       /**< Native zatahp expression operation. */
    EXPR_KIND_ZETA,                         /**< Native zeta expression operation. */
    EXPR_KIND_ZETAINV,                     /**< Native zetainv expression operation. */
    EXPR_KIND_ZETAINVN,                    /**< Height-indexed non-real inverse zeta. */
    EXPR_KIND_ZETAH,                        /**< Native zetah expression operation. */
    EXPR_KIND_ZETAP,                        /**< Native zetap expression operation. */
    EXPR_KIND_ZETAPINV,                    /**< Native zetapinv expression operation. */
    EXPR_KIND_COUNT                         /**< Number of operation identifiers; the final sentinel. */
} expr_op_kind_t;

/**
 * @brief Look up a circular or hyperbolic trigonometric operation in the shared compact dispatch map.
 * @param[in] kind Operation identifier; unsupported identifiers are accepted and rejected without a search.
 * @return Slot 0--5 for sin, cos, tan, sec, cosec, cot; slot 6--11 for their hyperbolic counterparts;
 * 12 for every other kind. Slots describe this map's mathematical roles independently of global enum values.
 * Uses checked offsets within small alphabetical enum ranges, with a dense six-byte map where the mathematical
 * order differs. No allocation, mutation or ownership transfer occurs; immutable data permit concurrent calls.
 */
unsigned expr_trig_slot(expr_op_kind_t kind);

typedef enum expr_diff_kind { EXPR_DIFF_SMOOTH = 0, EXPR_DIFF_NONE } expr_diff_kind_t;

typedef void (*expr_reverse_fn)(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
typedef int (*expr_reverse_accumulate_fn)(void *context, const expr_t *child, const number_t *child_bar);
typedef int (*expr_reverse_many_fn)(const expr_t *expr, const number_t *out_bar, expr_reverse_accumulate_fn accumulate,
                                    void *context);
typedef expr_t *(*expr_apply_unary_fn)(const expr_t *arg);
typedef expr_t *(*expr_apply_binary_fn)(const expr_t *left, const expr_t *right);
typedef number_t (*expr_number_unary_fn)(const number_t value);
typedef expr_t *(*expr_simplify_fn)(const expr_t *tmpl, expr_t *a, expr_t *b);
typedef int (*expr_fold_const_unary_fn)(const number_t *in, number_t *out);
typedef expr_t *(*expr_inverse_unary_fn)(const expr_t *arg);
typedef expr_t *(*expr_integrate_fn)(const expr_t *expr, const expr_t *wrt);
typedef expr_t *(*expr_finite_progression_fn)(const expr_t *upper, const expr_t *step);

static inline number_t expr_reverse_num_sq(const number_t value) { return num_mul(value, value); }

static inline number_t expr_reverse_num_inverse(const number_t value) { return num_div(NUM_ONE, value); }

static inline number_t expr_reverse_num_clone(const number_t value) { return num_clone(value); }

static inline number_t expr_reverse_num_neg(const number_t value) { return num_neg(value); }

static inline number_t expr_reverse_num_mul(const number_t a, const number_t b) { return num_mul(a, b); }

static inline number_t expr_reverse_num_div(const number_t a, const number_t b) { return num_div(a, b); }

/** @brief Shared operator definition borrowed by expression nodes and their native dispatch helpers. */
typedef struct _expr_ops_t expr_ops_t;

/** @brief Evaluation, calculus and rendering callbacks for one immutable expression operation. */
struct _expr_ops_t {
    number_t (*eval)(expr_t *expr);                    /**< Evaluate a borrowed node and return an owned number. */
    expr_t *(*deriv)(expr_t *expr);                    /**< Return an owned derivative for the active coordinate. */
    expr_reverse_fn reverse;                           /**< Propagate the output adjoint to two child contributions. */
    expr_reverse_many_fn reverse_many;                 /**< Accumulate adjoints for operations with multiple children. */
    expr_op_kind_t kind;                               /**< Symbolic identifier of this operation. */
    expr_arity_t arity;                                /**< Ordinary node operand count. */
    num_display_t result_display;                      /**< Native result category, independent of numeric storage. */
    const num_display_t (*result_display_matrix)[2];   /**< Optional explicit exact/floating binary result table. */
    expr_diff_kind_t diff_kind;                        /**< Differentiability classification used by native calculus. */
    bool ranked_result;                               /**< Selects among ordered solutions instead of continuing a branch. */
    const char *expression_name;                       /**< Borrowed mathematical spelling for Expression output. */
    const char *function_name;                         /**< Borrowed callable spelling for Function output. */
    const expr_ops_t *direct_inverse;                  /**< Borrowed inverse operator definition, or NULL. */
    bool direct_inverse_requires_finite_value;         /**< Cancel only after proving the inner inverse is finite. */
    expr_inverse_unary_fn inverse_unary;               /**< Construct the inverse when direct inversion is insufficient. */
    const expr_ops_t *inverse_of;                      /**< Forward operation whose selected inverse this node represents. */
    long inverse_integral_anchor;                     /**< Safe lower anchor for a forward integral in an inverse primitive. */
    unsigned inverse_argument;                        /**< Forward coordinate recovered by this inverse, zero based. */
    expr_apply_binary_fn inverse_binary[2];            /**< Recover either binary operand from the result and other operand. */
    expr_apply_unary_fn apply_unary;                   /**< Construct a unary node while retaining its argument. */
    expr_apply_binary_fn apply_binary;                 /**< Construct a binary node while retaining its arguments. */
    expr_number_unary_fn finite_progression_term_eval; /**< Evaluate an individual finite-progression term. */
    expr_finite_progression_fn finite_progression;     /**< Construct a supported finite-progression closed form. */
    expr_integrate_fn integrate;                       /**< Construct a supported primitive, or NULL when unavailable. */
    expr_simplify_fn simplify;                         /**< Rebuild or reduce a node from its simplified children. */
    expr_fold_const_unary_fn fold_const_unary;         /**< Fold supported unary constants without changing their domain. */
};

static inline const char *expr_ops_expression_name(const expr_ops_t *ops) { return ops ? ops->expression_name : "?"; }

static inline const char *expr_ops_function_name(const expr_ops_t *ops) { return ops ? ops->function_name : "?"; }

/** @brief Private derivative-cache entry owned and released by its expression node. */
typedef struct _expr_deriv_cache_t expr_deriv_cache_t;

/** @brief Link a retained derivative to its differentiation coordinate and the next cached entry. */
struct _expr_deriv_cache_t {
    uint64_t wrt_id;            /**< Stable identifier of the differentiation coordinate. */
    expr_t *dx;                 /**< Owned derivative reference, released when this entry is discarded. */
    expr_deriv_cache_t *next;   /**< Next owned cache entry, or NULL at the end of the list. */
};

typedef struct {
    expr_t *base;
    number_t coeff;
} addend_t;

typedef enum {
    EXPR_BINDING_EXPR_ARRAY,
    EXPR_BINDING_EXPR_NUMBER,
    EXPR_BINDING_EXPR_CONST,
    EXPR_BINDING_EXPR_NEG,
    EXPR_BINDING_EXPR_ADD,
    EXPR_BINDING_EXPR_SUB,
    EXPR_BINDING_EXPR_MUL,
    EXPR_BINDING_EXPR_DIV,
    EXPR_BINDING_EXPR_POWI,
    EXPR_BINDING_EXPR_UNARY_OP,
    EXPR_BINDING_EXPR_BINARY_OP,
    EXPR_BINDING_EXPR_NATIVE_CALL /**< Precision-replayable numeric call parsed by the primary function registry. */
} expr_binding_expr_kind_t;

typedef enum {
    EXPR_BINDING_CONST_E,
    EXPR_BINDING_CONST_I,
    EXPR_BINDING_CONST_PI,
    EXPR_BINDING_CONST_PHI,
    EXPR_BINDING_CONST_GAMMA
} expr_binding_const_id_t;

/** @brief Owned symbolic binding-value tree, released with expr_binding_expr_free(). */
typedef struct _expr_binding_expr_t expr_binding_expr_t;

/** @brief Private binding-value representation with owned children and a precision-aware numerical cache. */
struct _expr_binding_expr_t {
    expr_binding_expr_kind_t kind;               /**< Discriminant selecting the active union member. */
    number_t cached_value;                       /**< Owned cached value when cached_value_valid is true. */
    size_t cached_precision_bits;                /**< Working precision, or SIZE_MAX for an immutable sampled value. */
    bool cached_value_valid;                     /**< Whether the numerical cache is initialised. */
    bool has_samples;                            /**< Whether Function output must retain sampled native calls. */
    uint64_t sample_id;                          /**< Identity of one sampled call, retained when cloning; zero otherwise. */
    union {
        char *text;                              /**< Owned source spelling of a numerical literal. */
        struct {
            expr_binding_expr_t **items;         /**< Owned array of owned element trees. */
            size_t count;                        /**< Number of elements in items. */
            bool unspecified;                    /**< Whether the array has an unspecified value. */
        } array;                                 /**< Array-valued binding payload. */
        expr_binding_const_id_t const_id;        /**< Identity of a supported named mathematical constant. */
        struct {
            expr_binding_expr_t *child;          /**< Owned operand of an explicit negation. */
        } unary;                                 /**< Negation payload. */
        struct {
            expr_binding_expr_t *left;           /**< Owned left arithmetic operand. */
            expr_binding_expr_t *right;          /**< Owned right arithmetic operand. */
        } binary;                                /**< Binary arithmetic payload. */
        struct {
            expr_binding_expr_t *base;           /**< Owned base of an integer power. */
            long exponent;                       /**< Signed integer exponent. */
        } powi;                                  /**< Integer-power payload. */
        struct {
            const expr_ops_t *ops;               /**< Borrowed unary operator definition. */
            expr_binding_expr_t *child;          /**< Owned function argument. */
        } unary_op;                              /**< Unary native-function payload. */
        struct {
            const expr_ops_t *ops;               /**< Borrowed binary operator definition. */
            expr_binding_expr_t *left;           /**< Owned first function argument. */
            expr_binding_expr_t *right;          /**< Owned second function argument. */
        } binary_op;                             /**< Binary native-function payload. */
    } u;                                         /**< Owned payload selected by kind. */
};

/** @brief Private layout of the reference-counted expr_t declared by the public expression API. */
struct _expr_t {
    const expr_ops_t *ops;
    expr_t *a;
    expr_t *b;
    number_t c;
    number_t x;
    int x_valid;
    uint64_t epoch;
    bool simplified;
    uint64_t simplify_epoch;
    expr_deriv_cache_t *dx_cache;
    char *name;
    expr_binding_expr_t *binding_expr;
    expr_t **formal_wrts;
    size_t formal_wrt_count;
    int refcount;
    uint64_t var_id;
};

extern const expr_ops_t ops_const;
extern const expr_ops_t ops_var;
extern const expr_ops_t ops_add;
extern const expr_ops_t ops_sub;
extern const expr_ops_t ops_mul;
extern const expr_ops_t ops_div;
extern const expr_ops_t ops_pow;
extern const expr_ops_t ops_pow_d;
extern const expr_ops_t ops_atan2;
extern const expr_ops_t ops_neg;
extern const expr_ops_t ops_integral;
extern const expr_ops_t ops_integral_meta;
extern const expr_ops_t ops_integral_bounds;
extern const expr_ops_t ops_indexed_symbol;
extern const expr_ops_t ops_summation;
extern const expr_ops_t ops_product;
extern const expr_ops_t ops_formal_derivative;

/** Recognise a locally integrable one-sided logarithm whose derivative must remain distributional. */
bool expr_is_one_sided_log(const expr_t *expr);

/** Recognise a half-line reciprocal with the unit-cutoff finite-part convention. */
bool expr_is_half_line_finite_part(const expr_t *expr);

/** Evaluate a distributional derivative only where its ordinary restriction is defined. */
number_t expr_distribution_derivative_eval(expr_t *expr);
extern const expr_ops_t ops_ordered_derivative;

/** Construct an ordinary derivative of a unary symbolic function with a symbolic order. */
expr_t *expr_new_ordered_derivative(const expr_t *function, const expr_t *order);
extern const expr_ops_t ops_arbitrary_function;
extern const expr_ops_t ops_laplace;
extern const expr_ops_t ops_inverse_laplace;
extern const expr_ops_t ops_fourier;
extern const expr_ops_t ops_inverse_fourier;
extern const expr_ops_t ops_sgn;
extern const expr_ops_t ops_step;
/* Reduce finite real-affine signum sums with fixed integer bounds; retain other sums. */
expr_t *expr_sgn_sum_closed_form(const expr_t *expr);
extern const expr_ops_t ops_rect;
extern const expr_ops_t ops_tri;
extern const expr_ops_t ops_circ;
extern const expr_ops_t ops_sinc;

/** @brief Selected invsinc inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_invsinc;

extern const expr_ops_t ops_delta;
extern const expr_ops_t ops_analytic_delta;

/** Identify analytic evaluation functionals within an expression tree. */
bool expr_fourier_has_analytic_functional(const expr_t *expr);
extern const expr_ops_t ops_principal_value;
extern const expr_ops_t ops_finite_part;

/** Construct an integral transform with explicit or inferred variable mapping. */
expr_t *expr_integral_transform_from_args(size_t count, expr_t *const *args, const expr_ops_t *ops);

/** Construct a forward Fourier transform using angular frequency. */
expr_t *expr_fourier_from_args(size_t count, expr_t *const *args);

/** Construct an inverse Fourier transform, including its normalisation. */
expr_t *expr_inverse_fourier_from_args(size_t count, expr_t *const *args);

/** Return a recognised Fourier formula, or NULL for an unsupported case. */
expr_t *expr_fourier_result(const expr_t *transform);

/** Match a hyperbolic power, returning a borrowed argument and owning effective and branch exponents. */
bool expr_fourier_hyperbolic_parts(const expr_t *f, const expr_t **argument, expr_t **power,
                                  expr_t **branch_power, bool *singular);

/** Describe hyperbolic-power convergence for an affine argument and an effective sinh or cosh exponent. */
const char *expr_fourier_hyperbolic_note(const expr_t *power, bool singular,
                                        const expr_t *rate, const expr_t *offset);

/** Return a Fourier-specific convergence or branch diagnostic, or NULL when none applies. */
const char *expr_fourier_value_note(const expr_t *transform);

/** Substitute supplied constant bindings before selecting a transform rule; return NULL if none are supplied. */
expr_t *expr_transform_bound_constants(const expr_t *expr);

/** Return whether an expression is a forward or inverse integral-transform operator. */
bool expr_is_integral_transform(const expr_t *expr);

/** @brief Borrow the operand of a negation without changing the expression. */
bool expr_match_neg_expr(const expr_t *expr, const expr_t **arg_out);

/** @brief Parse authored mathematical presentation while retaining functions and calculus operations. */
expr_t *expr_from_presentation_text_internal(const string_t *text);

/**
 * @brief Parse operator-notation input without evaluating or reordering its arithmetic.
 * @param text Borrowed native mathematical text; neither retained nor modified.
 * @param formal Allow ordinary undeclared function calls, as required for equation-side presentation.
 * @return Owned expression released with expr_free(), or NULL for invalid input or allocation failure.
 * @note Operator accents and Dirac forms are notation-only arbitrary calls. This private entry point does
 * not add quantum evaluation to the public expression parser; its scoped parsing flags are restored on return.
 */
expr_t *expr_from_notation_text_internal(const string_t *text, bool formal);

/** Simplify a forward or inverse integral-transform operator, retaining unsupported transforms. */
expr_t *expr_transform_result(const expr_t *transform);

/** @brief Check for unresolved transforms or undefined functions without numerical sampling; domains may still fail. */
bool expr_has_numeric_form(const expr_t *expr);

/**
 * @brief Inspect native curve/surface eligibility without evaluating or modifying the graph.
 * @param expr Borrowed source; live variables remain variable even when numerically bound.
 * @return False for missing graphs, unresolved operations, varying ranked selections or cancelled work;
 * otherwise true. Fixed ranked values may be coefficients. Bounds and convergence remain unchecked.
 * No ownership transfers; callers must synchronise access to mutable graphs.
 */
bool expr_has_plot_form(const expr_t *expr);

/** Differentiate a recognised transform result, retaining its domain or a formal derivative when unresolved. */
expr_t *expr_transform_deriv(expr_t *transform);

/** Construct an inverse Laplace operator from its expression and optional variable mapping. */
expr_t *expr_inverse_laplace_from_args(size_t count, expr_t *const *args);

/** Return a recognised inverse Laplace formula, or NULL when no rule applies. */
expr_t *expr_inverse_laplace_result(const expr_t *transform);

/** Recognise Gaussian and error-function inverse pairs from a spectral expression. */
expr_t *expr_inverse_laplace_gaussian_pair(const expr_t *f, const expr_t *s, const expr_t *t);

/** Recognise special-function inverse pairs from a spectral expression. */
expr_t *expr_inverse_laplace_special_pair(const expr_t *f, const expr_t *s, const expr_t *t);

/** Recognise elementary transcendental inverse pairs from a spectral expression. */
expr_t *expr_inverse_laplace_elementary_pair(const expr_t *f, const expr_t *s, const expr_t *t);
extern const expr_ops_t ops_real_domain;
extern const expr_ops_t ops_nonnegative_integer;
extern const expr_ops_t ops_real_parameter;
/** @brief Finite strict real comparison; interpreted as a predicate by domain formatting. */
extern const expr_ops_t ops_real_greater;
/** @brief Finite inclusive real comparison; interpreted as a predicate by domain formatting. */
extern const expr_ops_t ops_real_at_least;
extern const expr_ops_t ops_real_bound;
extern const expr_ops_t ops_imag_coordinate;

/**
 * @brief Construct a real-coordinate projection with live source bindings.
 * @param value Borrowed source expression; its graph is retained, not consumed or detached.
 * @return Owned projection released with expr_free(), or NULL on failure. Later source-binding values remain visible.
 * @note Used by vertical integration and native domain predicates; mutable graph access requires synchronisation.
 */
expr_t *expr_real_coordinate(const expr_t *value);

/**
 * @brief Construct an imaginary-coordinate projection with live source bindings.
 * @param value Borrowed source expression; its graph is retained, not consumed or detached.
 * @return Owned projection released with expr_free(), or NULL on failure. Later source-binding values remain visible.
 * @note Used by vertical integration and native domain predicates; mutable graph access requires synchronisation.
 */
expr_t *expr_imag_coordinate(const expr_t *value);

/** Whether every occurrence of a symbol is confined to a fixed real-coordinate projection. */
bool expr_transform_real_coordinate_only(const expr_t *expr, const expr_t *symbol);

/**
 * @brief Borrow the canonical operand of a non-zero domain restriction.
 * @param condition Borrowed linked condition pair, kept alive while its operand is used; NULL is accepted.
 * @return Borrowed operand with roots, fixed non-zero powers and scalar factors removed, or NULL for other predicates.
 * @note No expression is changed or retained. Mutable parameter values are never treated as fixed scalar factors.
 */
const expr_t *expr_domain_nonzero_operand(const expr_t *condition);

/**
 * @brief Borrow the base of a non-zero restriction after removing fixed non-zero factors, roots and powers.
 * @param value Borrowed expression, or NULL. Mutable named parameter factors remain part of the base.
 * @return Borrowed node owned by value, or NULL for absent input; never release it separately.
 * @note This describes the finite mathematical domain; callers retain the original numerical guard.
 */
const expr_t *expr_domain_nonzero_base(const expr_t *value);

/* Add a borrowed integration constant inside the primitive's outer domain restrictions. */
expr_t *expr_add_integration_constant(const expr_t *antiderivative, const expr_t *constant);
expr_t *expr_laplace_result(const expr_t *transform);
expr_t *expr_laplace_from_args(size_t count, expr_t *const *args);
expr_t *expr_laplace_formula(const expr_t *transform, number_t *abscissa, expr_t **conditions);

/** Build a supported elementary transform, retaining sufficient convergence conditions. */
expr_t *expr_laplace_elementary_rule(const expr_t *f, const expr_t *t, const expr_t *s,
                                   number_t *bound, expr_t **conditions);

/** @brief Transform asin/acos of a sine/cosine with supplied finite real affine coefficients. */
expr_t *expr_laplace_folded_formula(const expr_t *f, const expr_t *rate, const expr_t *offset, const expr_t *s);

/** Construct the principal inverse-hyperbolic Laplace pair for a positive real rate magnitude. */
expr_t *expr_laplace_invhyper_formula(const expr_t *s, const expr_t *rate, bool cosine, bool negative);

/** Construct the inverse-circular Laplace pair for a positive real rate magnitude, retaining real-cut values. */
expr_t *expr_laplace_invcircular_formula(const expr_t *s, const expr_t *rate, bool cosine, bool negative);

/** Build a supported special-function transform, retaining sufficient convergence conditions. */
expr_t *expr_laplace_special_rule(const expr_t *f, const expr_t *t, const expr_t *s,
                               number_t *bound, expr_t **conditions);
extern const expr_ops_t ops_argument_list;

expr_t *expr_new_indexed_symbol(const char *name, const expr_t *index);
expr_t *expr_new_summation(const expr_t *term, const expr_t *index);
expr_t *expr_new_finite_summation(const expr_t *term, const expr_t *index, const expr_t *upper);
expr_t *expr_new_product(const expr_t *term, const expr_t *index);
bool expr_finite_progression_requires_bound_step(const expr_t *expr);
bool expr_is_finite_inverse_progression(const expr_t *expr);

expr_t *expr_new_formal_derivative(const expr_t *dependent, size_t wrt_count, expr_t *const *wrts);
bool expr_is_formal_derivative(const expr_t *expr);

/**
 * @brief Check whether a formal derivative is a native partial in the dependent function's arguments.
 * @param[in] expr Borrowed candidate, which may be NULL; unchanged.
 * @return True for supported native argument partials; false for ordinary formal coordinate derivatives.
 * No allocation, evaluation or ownership transfer occurs; safe with immutable shared expressions.
 */
bool expr_formal_derivative_is_argument_partial(const expr_t *expr);
const expr_t *expr_formal_derivative_dependent(const expr_t *expr);
size_t expr_formal_derivative_order(const expr_t *expr);
const expr_t *expr_formal_derivative_wrt_at(const expr_t *expr, size_t index);
expr_t *expr_new_arbitrary_function(const char *name, const expr_t *argument);
expr_t *expr_new_arbitrary_function_n(const char *name, size_t argument_count, expr_t *const *arguments);
/**
 * @brief Report whether a borrowed expression is an uninterpreted symbolic function call.
 * @param expr Borrowed source expression to inspect or transform without transferring ownership.
 * @return True when the documented structural property holds; false otherwise.
 */
bool expr_is_arbitrary_function(const expr_t *expr);
extern const expr_ops_t ops_sin;
extern const expr_ops_t ops_cos;
extern const expr_ops_t ops_tan;
extern const expr_ops_t ops_sec;
extern const expr_ops_t ops_cosec;
extern const expr_ops_t ops_cot;
extern const expr_ops_t ops_versin;
extern const expr_ops_t ops_vercos;
extern const expr_ops_t ops_coversin;
extern const expr_ops_t ops_covercos;
extern const expr_ops_t ops_haversin;
extern const expr_ops_t ops_havercos;
extern const expr_ops_t ops_hacoversin;
extern const expr_ops_t ops_hacovercos;
extern const expr_ops_t ops_sinh;
extern const expr_ops_t ops_cosh;
extern const expr_ops_t ops_tanh;
extern const expr_ops_t ops_sech;
extern const expr_ops_t ops_cosech;
extern const expr_ops_t ops_coth;
extern const expr_ops_t ops_asin;
extern const expr_ops_t ops_acos;
extern const expr_ops_t ops_atan;
extern const expr_ops_t ops_asec;
extern const expr_ops_t ops_acosec;
extern const expr_ops_t ops_acot;
extern const expr_ops_t ops_arcversin;
extern const expr_ops_t ops_arcvercos;
extern const expr_ops_t ops_arccoversin;
extern const expr_ops_t ops_arccovercos;
extern const expr_ops_t ops_archaversin;
extern const expr_ops_t ops_archavercos;
extern const expr_ops_t ops_archacoversin;
extern const expr_ops_t ops_archacovercos;
extern const expr_ops_t ops_asinh;
extern const expr_ops_t ops_acosh;
extern const expr_ops_t ops_atanh;
extern const expr_ops_t ops_asech;
extern const expr_ops_t ops_acosech;
extern const expr_ops_t ops_acoth;
extern const expr_ops_t ops_exp;
extern const expr_ops_t ops_log;
extern const expr_ops_t ops_log10;
extern const expr_ops_t ops_sqrt;
extern const expr_ops_t ops_cubrt;
extern const expr_ops_t ops_root;
extern const expr_ops_t ops_floor;
extern const expr_ops_t ops_round;
extern const expr_ops_t ops_roundn;
extern const expr_ops_t ops_rounds;
extern const expr_ops_t ops_ceil;
extern const expr_ops_t ops_abs;
extern const expr_ops_t ops_conj;
extern const expr_ops_t ops_hypot;
extern const expr_ops_t ops_erf;
extern const expr_ops_t ops_erfc;
extern const expr_ops_t ops_lgamma;

/** @brief Selected lgammainv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_lgammainv;

/** @brief Decreasing positive lgamma inverse with ordinary evaluation and calculus callbacks. */
extern const expr_ops_t ops_lgammainv_m1;

extern const expr_ops_t ops_erfinv;
extern const expr_ops_t ops_erfcinv;
extern const expr_ops_t ops_gamma;
extern const expr_ops_t ops_digamma;

/** @brief Selected digammainv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_digammainv;

extern const expr_ops_t ops_qdigamma;

/** @brief MARS-defined Lambert-sum operator, with ordinary argument-list storage. */
extern const expr_ops_t ops_lambert_S;

/**
 * @brief Borrow the six Lambert-sum arguments in public API order.
 * @param expression Borrowed expression to inspect.
 * @param args Output array of six borrowed pointers, valid while expression lives.
 * @return True for a valid application, or false for another operation or malformed arguments.
 */
bool expr_lambert_unpack(const expr_t *expression, const expr_t **args);

/**
 * @brief Parse a five- or six-argument Lambert sum, defaulting to infinite limits.
 * @param count Number of borrowed arguments.
 * @param args Borrowed argument array in public API order.
 * @return Owned expression, released with expr_free(), or NULL for invalid arity or allocation failure.
 */
expr_t *expr_lambert_args(size_t count, expr_t *const *args);

/**
 * @brief Preserve unary capital-lambda triangle notation while admitting the Lambert-sum alias.
 * @param count Number of borrowed arguments.
 * @param args Borrowed arguments; one selects tri, and five or six select lambert_S.
 * @return Owned expression, released with expr_free(), or NULL for another arity or allocation failure.
 */
expr_t *expr_lambda_args(size_t count, expr_t *const *args);

/**
 * @brief Construct a Lambert form for a finite quotient progression's derivative.
 * @param upper Borrowed upper limit, starting at one.
 * @param step Borrowed progression step.
 * @param kind Native trigonometric operation.
 * @param wrt Borrowed differentiation coordinate, independent of upper.
 * @return Owned derivative-free expression, released with expr_free(), or NULL for unsupported input.
 */
expr_t *expr_lambert_progression_derivative(const expr_t *upper, const expr_t *step,
                                           expr_op_kind_t kind, const expr_t *wrt);

/**
 * @brief Construct a contiguous primitive of a Lambert-sum application.
 * @param expression Borrowed Lambert application.
 * @param wrt Borrowed integration coordinate.
 * @return Owned primitive, released with expr_free(), or NULL when the contiguous rule does not apply.
 * Supports one varying continuous argument: an affine initial coordinate, or an exponential amplitude/base
 * with a literal non-zero exponent slope. Exponential bases require positive weight. Other arguments must
 * be independent of wrt; its numerical binding does not change this dependency test. Principal-power domains
 * are retained locally, without replacing log(exp(u)) by u across a branch cut. No input is consumed.
 */
expr_t *expr_integrate_lambert(const expr_t *expression, const expr_t *wrt);

extern const expr_ops_t ops_trigamma;

/** @brief Selected trigammainv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_trigammainv;


/** @brief Borrow the tetragamma operator with its inverse, derivative and integral metadata. */
extern const expr_ops_t ops_tetragamma;

/** @brief Selected tetragammainv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_tetragammainv;

extern const expr_ops_t ops_zeta;

/** @brief Selected zetainv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_zetainv;

/** @brief Borrow the indexed inverse-zeta operator; immutable metadata remains library-owned. */
extern const expr_ops_t ops_zetainvn;

extern const expr_ops_t ops_zetap;

/** @brief Selected zetapinv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_zetapinv;

extern const expr_ops_t ops_zetah;

/** @brief Selected invzetah_a inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_invzetah_a;


/** @brief Selected invzetah_s inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_invzetah_s;


extern const expr_ops_t ops_zatahp;
extern const expr_ops_t ops_dilog;

/** @brief Selected diloginv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_diloginv;

extern const expr_ops_t ops_polylog1;

/** @brief Selected polylog1inv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_polylog1inv;

extern const expr_ops_t ops_polylog;
extern const expr_ops_t ops_harmonic_poly;
extern const expr_ops_t ops_chebyshev_Tn, ops_chebyshev_Un, ops_hermite_Hn;
expr_t *expr_orthopoly_expand(const expr_t *expr);
extern const expr_ops_t ops_convolution, ops_causal_convolution;
expr_t *expr_convolution_from_args(size_t count, expr_t *const *args);
expr_t *expr_causal_convolution_from_args(size_t count, expr_t *const *args);
expr_t *expr_convolution_integral(const expr_t *expr);
extern const expr_ops_t ops_clausen2;

/** @brief Selected clausen2inv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_clausen2inv;

extern const expr_ops_t ops_clausen;
expr_t *expr_clausen_xp(const expr_t *order, const expr_t *argument);
expr_t *expr_clausen_sum_closed_form(const expr_t *expr);
extern const expr_ops_t ops_lerch_phi;
extern const expr_ops_t ops_legendre_chi;
extern const expr_ops_t ops_bessel_J;
extern const expr_ops_t ops_bessel_Y;
extern const expr_ops_t ops_bessel_K;
extern const expr_ops_t ops_bessel_I;

/** Expand a finite numerical Bessel I order into its principal hypergeometric form, reflecting negative integers. */
expr_t *expr_bessel_I_hypergeometric(const expr_t *order, const expr_t *argument);
extern const expr_ops_t ops_struve_L;
extern const expr_ops_t ops_struve_H;

/** Expand a finite numerical Struve H order into its alternating hypergeometric form, or return NULL at poles. */
expr_t *expr_struve_H_hypergeometric(const expr_t *order, const expr_t *argument);

/** Expand a finite numerical Struve order into its principal hypergeometric form, or return NULL at parameter poles. */
expr_t *expr_struve_L_hypergeometric(const expr_t *order, const expr_t *argument);
extern const expr_ops_t ops_lommel_S;
/** @brief Immutable Appell F1 operation table; static lifetime, with no ownership transfer. */
extern const expr_ops_t ops_appell_F1;

extern const expr_ops_t ops_lauricella_F;
extern const expr_ops_t ops_hypergeometric_pFq;
extern const expr_ops_t ops_gammainv;

/** @brief Decreasing positive gamma inverse with ordinary evaluation and calculus callbacks. */
extern const expr_ops_t ops_gammainv_m1;
extern const expr_ops_t ops_lambert_w;
extern const expr_ops_t ops_lambert_Wn;
extern const expr_ops_t ops_lambert_W0;
extern const expr_ops_t ops_lambert_Wm1;
extern const expr_ops_t ops_normal_pdf;

/** @brief Selected normal_pdfinv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_normal_pdfinv;

extern const expr_ops_t ops_normal_cdf;
extern const expr_ops_t ops_normal_logpdf;

/** @brief Selected normal_logpdfinv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_normal_logpdfinv;

extern const expr_ops_t ops_pdf;
extern const expr_ops_t ops_cdf;
extern const expr_ops_t ops_logpdf;
extern const expr_ops_t ops_Ei;

/** @brief Selected invEi inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_invEi;

extern const expr_ops_t ops_Li;

/** @brief Selected invLi inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_invLi;

extern const expr_ops_t ops_E1;

/** @brief Selected invE1 inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_invE1;

extern const expr_ops_t ops_beta;
extern const expr_ops_t ops_logbeta;
extern const expr_ops_t ops_gammainc_lower;
extern const expr_ops_t ops_gammainc_upper;
extern const expr_ops_t ops_gammainc_P;
extern const expr_ops_t ops_gammainc_Q;
extern const expr_ops_t ops_polygamma;
extern const expr_ops_t ops_factorial;

/** @brief Selected factorialinv inverse operation with native calculus callbacks. */
extern const expr_ops_t ops_factorialinv;

extern const expr_ops_t ops_fibonacci;
extern const expr_ops_t ops_partition;
extern const expr_ops_t ops_isqrt;
extern const expr_ops_t ops_gcd;
extern const expr_ops_t ops_lcm;
extern const expr_ops_t ops_mod;
extern const expr_ops_t ops_modinv;

/**
 * @brief Lower the inverse parser alias into native scalar operations.
 * @param[in] argument Borrowed argument expression, not consumed; retained where needed by the result.
 * @return Owned expression released with expr_free(), or NULL for invalid operands or component selection.
 */
expr_t *expr_alias_inverse(const expr_t *argument);

/**
 * @brief Test whether a complete function spelling belongs to the primary parser registry.
 * @param[in] name Borrowed function-name view; not retained and need only remain valid during this call.
 * @return True for a registered spelling, false for an empty or unknown name. Uses the existing perfect hash.
 */
bool expr_stringin_has_function(string_view_t name);

/**
 * @brief Parse an expression while reporting whether construction sampled a random constant.
 * @param[in] text Borrowed native expression source, retained for the duration of this call only.
 * @param[out] bindings Optional destination receiving owned bindings, released with expr_bindings_free().
 * @param[out] sampled_out Optional destination receiving true if any successful nested call drew a value.
 * @return Owned expression released with expr_free(), or NULL on syntax, allocation or random-source failure.
 * Sampling observations are scoped to the current thread and propagate to an enclosing observed parse.
 * Used by binding construction to freeze sampled values while preserving replay of deterministic native calls.
 */
expr_t *expr_from_text_with_sampling_internal(const string_t *text, expr_bindings_t **bindings, bool *sampled_out);

/**
 * @brief Lower the square parser alias into native scalar operations.
 * @param[in] argument Borrowed argument expression, not consumed; retained where needed by the result.
 * @return Owned expression released with expr_free(), or NULL for invalid operands or component selection.
 */
expr_t *expr_alias_square(const expr_t *argument);

/**
 * @brief Lower the pow10 parser alias into native scalar operations.
 * @param[in] argument Borrowed argument expression, not consumed; retained where needed by the result.
 * @return Owned expression released with expr_free(), or NULL for invalid operands or component selection.
 */
expr_t *expr_alias_pow10(const expr_t *argument);

/**
 * @brief Lower the mul pow10 parser alias into native scalar operations.
 * @param[in] argument Borrowed argument expression, not consumed; retained where needed by the result.
 * @param[in] exponent Borrowed exponent expression, not consumed; retained where needed by the result.
 * @return Owned expression released with expr_free(), or NULL for invalid operands or component selection.
 */
expr_t *expr_alias_mul_pow10(const expr_t *argument, const expr_t *exponent);

/**
 * @brief Lower the ldexp parser alias into native scalar operations.
 * @param[in] argument Borrowed argument expression, not consumed; retained where needed by the result.
 * @param[in] exponent Borrowed exponent expression, not consumed; retained where needed by the result.
 * @return Owned expression released with expr_free(), or NULL for invalid operands or component selection.
 */
expr_t *expr_alias_ldexp(const expr_t *argument, const expr_t *exponent);

/**
 * @brief Lower the arg parser alias into native scalar operations.
 * @param[in] argument Borrowed argument expression, not consumed; retained where needed by the result.
 * @return Owned expression released with expr_free(), or NULL for invalid operands or component selection.
 */
expr_t *expr_alias_arg(const expr_t *argument);

/**
 * @brief Lower the sincos parser alias into native scalar operations.
 * @param[in] argument Borrowed argument expression, not consumed; retained where needed by the result.
 * @param[in] component Borrowed component expression, not consumed; retained where needed by the result.
 * @return Owned expression released with expr_free(), or NULL for invalid operands or component selection.
 */
expr_t *expr_alias_sincos(const expr_t *argument, const expr_t *component);

/**
 * @brief Lower the sinhcosh parser alias into native scalar operations.
 * @param[in] argument Borrowed argument expression, not consumed; retained where needed by the result.
 * @param[in] component Borrowed component expression, not consumed; retained where needed by the result.
 * @return Owned expression released with expr_free(), or NULL for invalid operands or component selection.
 */
expr_t *expr_alias_sinhcosh(const expr_t *argument, const expr_t *component);

/**
 * @brief Construct either the one-argument Clausen function or a specified integral order.
 * @param[in] count Number of arguments; only one and two are accepted.
 * @param[in] arguments Borrowed non-NULL operand array of count entries; nodes are retained where required.
 * @return Owned expression released with expr_free(), or NULL for unsupported arity.
 */
expr_t *expr_clausen_args(size_t count, expr_t *const *arguments);
/** @brief Immutable powmod dispatch; owned by expression and valid for the process lifetime. */
extern const expr_ops_t ops_powmod;
/** @brief Immutable bit length dispatch; owned by expression and valid for the process lifetime. */
extern const expr_ops_t ops_bit_length;
/** @brief Immutable set bit dispatch; owned by expression and valid for the process lifetime. */
extern const expr_ops_t ops_set_bit;
/** @brief Immutable clear bit dispatch; owned by expression and valid for the process lifetime. */
extern const expr_ops_t ops_clear_bit;
/** @brief Immutable test bit dispatch; owned by expression and valid for the process lifetime. */
extern const expr_ops_t ops_test_bit;
/** @brief Immutable prove prime dispatch; owned by expression and valid for the process lifetime. */
extern const expr_ops_t ops_prove_prime;
/** @brief Immutable divmod dispatch; owned by expression and valid for the process lifetime. */
extern const expr_ops_t ops_divmod;
/** @brief Immutable gcdext dispatch; owned by expression and valid for the process lifetime. */
extern const expr_ops_t ops_gcdext;

/**
 * @brief Retain two unevaluated integer operands in a private argument pair.
 * @param[in] left Borrowed first operand; retained, not consumed. NULL is invalid.
 * @param[in] right Borrowed second operand; retained, not consumed. NULL is invalid.
 * @return Owned pair released with expr_free(), or NULL for invalid operands.
 */
expr_t *expr_integer_pack(const expr_t *left, const expr_t *right);

/**
 * @brief Reconstruct a packed integer operation during binding replay.
 * @param[in] ops Borrowed immutable integer operation descriptor; must outlive the result.
 * @param[in] parameters Borrowed operand pair; retained, not consumed.
 * @param[in] third Borrowed third operand; retained, not consumed.
 * @return Owned expression released with expr_free(), or NULL for missing operands.
 */
expr_t *expr_integer_from_pack(const expr_ops_t *ops, const expr_t *parameters, const expr_t *third);

/**
 * @brief Inspect the three operands of a packed integer operation without evaluation.
 * @param[in] expression Borrowed expression to inspect.
 * @param[out] a Required destination for the borrowed first operand.
 * @param[out] b Required destination for the borrowed second operand.
 * @param[out] c Required destination for the borrowed third operand.
 * @return True for a complete private operand pair; false otherwise, leaving outputs unspecified.
 * Output pointers remain valid whilst expression is retained. No ownership is transferred.
 */
bool expr_integer_unpack(const expr_t *expression, const expr_t **a, const expr_t **b, const expr_t **c);
extern const expr_ops_t ops_is_prime;
extern const expr_ops_t ops_next_prime;
extern const expr_ops_t ops_prev_prime;
extern const expr_ops_t ops_bit_and;
extern const expr_ops_t ops_bit_or;
extern const expr_ops_t ops_bit_xor;
extern const expr_ops_t ops_bit_not;
extern const expr_ops_t ops_shl;
extern const expr_ops_t ops_shr;
extern const expr_ops_t ops_factors;

/**
 * @brief Recognise retained sampled-call history without inspecting or evaluating its tree.
 * @param[in] expr Borrowed expression, or NULL; its binding metadata must remain alive for this read.
 * @return True when native Function output must preserve calls; false otherwise. No allocation, mutation or ownership
 * transfer occurs. Concurrent reads follow the expression's ordinary lifetime rules.
 */
static inline bool expr_has_sampled_call(const expr_t *expr) {
    return expr && expr->binding_expr && expr->binding_expr->has_samples;
}

/**
 * @brief Recognise a numerical zero leaf without sampled-call history.
 * @param[in] expr Borrowed expression, or NULL, kept alive during this read.
 * @return Non-zero for a fixed zero constant; zero for other nodes, NULL or retained sampled calls.
 * No allocation or ownership transfer occurs; callers apply their usual named-constant identity rules.
 */
static inline int expr_const_is_zero(const expr_t *expr) {
    return expr && expr->ops == &ops_const && !expr_has_sampled_call(expr) && num_eq(expr->c, NUM_ZERO);
}

/**
 * @brief Recognise a numerical unit leaf without sampled-call history.
 * @param[in] expr Borrowed expression, or NULL, kept alive during this read.
 * @return Non-zero for a fixed unit constant; zero for other nodes, NULL or retained sampled calls.
 * No allocation or ownership transfer occurs; callers apply their usual named-constant identity rules.
 */
static inline int expr_const_is_one(const expr_t *expr) {
    return expr && expr->ops == &ops_const && !expr_has_sampled_call(expr) && num_eq(expr->c, NUM_ONE);
}

/**
 * @brief Recognise a numerical negative-unit leaf without sampled-call history.
 * @param[in] expr Borrowed expression, or NULL, kept alive during this read.
 * @return Non-zero for a fixed negative-unit constant; zero for other nodes, NULL or retained sampled calls.
 * No allocation or ownership transfer occurs; callers apply their usual named-constant identity rules.
 */
static inline int expr_const_is_minus_one(const expr_t *expr) {
    return expr && expr->ops == &ops_const && !expr_has_sampled_call(expr) && num_eq(expr->c, NUM_NEG_ONE);
}

static inline int expr_is_op(const expr_t *expr, const expr_ops_t *ops) { return expr && expr->ops == ops; }

static inline int expr_is_const(const expr_t *expr) { return expr_is_op(expr, &ops_const); }

static inline int expr_is_var(const expr_t *expr) { return expr_is_op(expr, &ops_var); }

static inline int expr_is_neg(const expr_t *expr) { return expr_is_op(expr, &ops_neg); }

static inline int expr_is_mul(const expr_t *expr) { return expr_is_op(expr, &ops_mul); }

static inline int expr_is_div(const expr_t *expr) { return expr_is_op(expr, &ops_div); }

static inline int expr_is_integral_bounds(const expr_t *expr) { return expr_is_op(expr, &ops_integral_bounds); }

static inline int expr_is_integral_meta(const expr_t *expr) { return expr_is_op(expr, &ops_integral_meta); }

static inline int expr_is_addsub(const expr_t *expr) { return expr_is_op(expr, &ops_add) || expr_is_op(expr, &ops_sub); }

static inline int expr_is_exp_expr(const expr_t *expr) { return expr_is_op(expr, &ops_exp); }

static inline int expr_is_sqrt_expr(const expr_t *expr) { return expr && expr->ops && expr->ops->kind == EXPR_KIND_SQRT; }

static inline int expr_is_pow_d_expr(const expr_t *expr) { return expr && expr->ops && expr->ops->kind == EXPR_KIND_POW_D; }

static inline int expr_is_unnamed_const(const expr_t *expr) { return expr_is_const(expr) && (!expr->name || !*expr->name); }

typedef struct {
    string_t *name;
    expr_t *node;
} sym_t;

typedef struct {
    sym_t *entries;
    int count;
    int cap;
} symtab_t;

typedef struct {
    string_t *name;
    expr_t *expr;
    bool is_constant;
} expr_binding_entry_t;

/** @brief Private layout of the owned expr_bindings_t collection declared by the public expression API. */
struct _expr_bindings_t {
    size_t count;                                /**< Number of active binding entries. */
    expr_binding_entry_t *entries;               /**< Owned entries retaining their names and expression nodes. */
    dictionary_t *index;                         /**< Owned lookup index mapping binding names to entry positions. */
    bool has_symbolic_derivative;                /**< Whether parsing retained a symbolic derivative request. */
    bool has_symbolic_integral;                  /**< Whether parsing retained a symbolic integral request. */
};

/* ------------------------------------------------------------------------- */
/* Internal helpers                                                          */
/* ------------------------------------------------------------------------- */

/* Core construction and evaluation helpers. */
expr_t *expr_alloc(const expr_ops_t *ops);
expr_t *expr_make_const_num(number_t x);
expr_t *expr_make_var_num(number_t x);
int expr_get_default_constant_num(const char *name, number_t *value_out);
int expr_get_default_constant_num_text(const string_t *name, number_t *value_out);

void expr_store_const_num(expr_t *expr, number_t value);
void expr_store_value_num(expr_t *expr, number_t value);
/** @brief Initialise expression's immutable mathematical constants before rendering. */
void expr_init_singletons(void);
/* Return a borrowed cache value; use expr_eval() when the caller needs an owning number. */
number_t expr_eval_num_internal(const expr_t *expr);
expr_t *expr_get_dx_internal(const expr_t *expr);
const expr_t *expr_current_wrt_internal(void);
expr_t *expr_deriv_rational_over_polynomial_power(const expr_t *expr, const expr_t *wrt);
expr_t *expr_deriv_cosine_harmonic_antiderivative(const expr_t *expr, const expr_t *wrt);
/**
 * @brief Build and simplify the native closed form of a recognised finite progression.
 * @param[in] expr Borrowed authored sum; neither it nor its bindings are modified or consumed.
 * @return Owned simplified expression released with expr_free(), or NULL when no identity applies or
 * allocation fails. Generated arithmetic and unit factors are simplified without substituting bound variables.
 * Retained source symbols remain linked to their bindings; use the graph on its owning thread or synchronise access.
 */
expr_t *expr_finite_progression_closed_form(const expr_t *expr);

/**
 * @brief Build a sampling identity for a fixed finite progression or proper rational derivative sum.
 * @param expr Borrowed authored sum; not modified or consumed.
 * @param axes Borrowed array of count coordinate nodes, kept live by the caller during sampling.
 * @param count Number of coordinates, from one to three.
 * @return Owned graph with linked source bindings, released with expr_free(), or NULL for unsupported sums,
 * coordinate-dependent or invalid bounds, invalid arguments or allocation failure. Rebuild after changing
 * non-coordinate bindings. Entire-function identities fall back to expr at removable points; quotient
 * derivatives retain their native poles and use the separate pole-aware interval classification.
 * Proper rational sums with repeated quadratic denominators use digamma and polygamma identities,
 * with phase-dependent precision guards and the authored sum at removable zero-phase points.
 * Access to mutable linked graphs must remain confined to their owning thread.
 */
expr_t *expr_finite_progression_sample_form(const expr_t *expr, const expr_t *const *axes, size_t count);

/**
 * @brief Build a live cancellation guard for weighted or proper rational finite-progression sampling.
 * @param expression Borrowed authored progression; not modified or consumed.
 * @param[out] inverse_power Optional output receiving a conservative inverse-phase power for precision guards.
 * @return Owned guard released with expr_free(), or NULL when no weighted guard applies or allocation fails.
 * A small non-zero guard signals cancellation requiring extra working precision. At an actual zero,
 * evaluate the authored sum instead of its quotient identity to preserve the removable point.
 * The guard shares mutable source symbols and must remain confined to their owning thread.
 */
expr_t *expr_finite_progression_sample_guard(const expr_t *expression, unsigned *inverse_power);

/**
 * @brief Choose a frequency-scaled real window for a fixed finite circular progression.
 * @param expression Borrowed tangent, cotangent, secant or cosecant sum, or its recognised q-digamma form.
 * @param axis Borrowed plotting variable; neither it nor any binding is modified.
 * @param lower Output receiving an owned lower bound, released with num_destroy().
 * @param upper Distinct output receiving an owned upper bound, released with num_destroy().
 * @return True for a fixed positive integer count and a finite non-constant real affine step; false for
 * unsupported expressions, coordinate-dependent bounds, invalid arguments or allocation failure. Valid
 * distinct outputs are initialised to NUM_NAN on failure. The window is centred where the step is zero,
 * with radius pi/(4*n*abs(slope)); cotangent/cosecant retain their central pole. Recompute after changing
 * parameters. Access to mutable source graphs must remain confined to their owning thread.
 */
bool expr_finite_circular_progression_sample_bounds(const expr_t *expression, const expr_t *axis,
                                                    number_t *lower, number_t *upper);

/**
 * @brief Choose a growth-scaled real window for a fixed finite sinh, cosh or exponential progression.
 * @param[in] expression Borrowed finite sum with a real affine step; not modified or consumed.
 * @param[in] axis Borrowed plotting variable, kept alive throughout inspection.
 * @param[out] lower Output receiving an owned lower bound, released with num_destroy().
 * @param[out] upper Distinct output receiving an owned upper bound, released with num_destroy().
 * @return True for a fixed positive integer count n and a finite real step a*x+b with non-zero a.
 * The window is centred at -b/a with radius 2/(n*abs(a)), keeping each summand's exponent within [-2,2].
 * Returns false for unsupported expressions, coordinate-dependent bounds, invalid arguments or allocation
 * failure; valid distinct outputs receive NUM_NAN on failure. Recompute after changing parameters.
 * Neither the axis nor any binding is changed. Use on the source graph's owning thread or synchronise access.
 */
bool expr_finite_growth_progression_sample_bounds(const expr_t *expression, const expr_t *axis,
                                                  number_t *lower, number_t *upper);

/**
 * @brief Prove that a finite circular progression has no poles throughout a real interval near zero phase.
 * @param expression Borrowed sum or recognised q-digamma form; not modified or consumed.
 * @param axis Borrowed plotting variable; source bindings remain unchanged.
 * @param lower Borrowed finite real lower endpoint.
 * @param upper Borrowed finite real upper endpoint, strictly greater than lower.
 * @return True when every term stays in its first pole-free phase interval; false for unsupported forms,
 * uncertain domains, invalid bounds or allocation failure. Cotangent/cosecant intervals crossing zero
 * phase are rejected. This is a sufficient local test, not a complete domain classifier. Call on the
 * source graph's owning thread or with external synchronisation.
 */
bool expr_finite_circular_progression_sample_regular(const expr_t *expression, const expr_t *axis,
                                                     number_t lower, number_t upper);

/**
 * @brief Differentiate the body of a fixed finite sum while retaining its numerical loop.
 * @param expression Borrowed finite sum or recognised q-digamma progression; not modified or consumed.
 * @param axis Borrowed differentiation coordinate, independent of the sum's index and bounds.
 * @return Owned derivative released with expr_free(), or NULL for unsupported forms, non-finite or
 * non-integer bounds, coordinate-dependent bounds, or allocation failure. Symbols remain linked to
 * their source bindings; use on their owning thread or synchronise access. This sampling graph does
 * not replace the symbolic result's closed form.
 */
expr_t *expr_finite_sum_sample_derivative(const expr_t *expression, const expr_t *axis);

/** @brief Identify the upper bound, step and function of a finite progression. */
bool expr_finite_progression_parts(const expr_t *expr, const expr_t **upper, expr_t **step,
                                   const expr_ops_t **function);

/**
 * @brief Construct the digamma form of a finite rational arctangent moment.
 * @param upper Borrowed inclusive integer upper bound; the lower bound is one.
 * @param step Borrowed phase expression, independent of the summation index.
 * @param coefficient Borrowed index-independent multiplier of the rational summand.
 * @return Owned sum of k*coefficient/(1+k^2*step^2), released with expr_free(), or NULL on invalid input or
 * allocation failure. The closed form has a removable singularity at zero step; numerical summation retains
 * that value. Arguments are not consumed; use their owning thread or synchronise access externally.
 */
expr_t *expr_finite_atan_moment_form(const expr_t *upper, const expr_t *step, const expr_t *coefficient);

/**
 * @brief Recognise a proper rational sum over a repeated unit quadratic denominator.
 * @param expression Borrowed finite sum with lower bound one, or its negation; not modified or consumed.
 * @return Owned digamma/polygamma closed form released with expr_free(), or NULL for another algebraic form or
 * allocation failure. The denominator is (1+k^2*step^2)^m, with integer m from one to eight and numerator degree
 * below 2*m. Exact partial fractions retain general complex phases and symbolic numerator coefficients; source
 * bindings are preserved without substitution. Zero-step singularities remain removable in the authored sum.
 * Call on the source graph's owning thread or synchronise it externally.
 */
expr_t *expr_finite_rational_progression_closed_form(const expr_t *expression);

/**
 * @brief Recover the phase of a proper polynomial sum over a repeated unit quadratic denominator.
 * @param[in] expression Borrowed sum or its negation; neither it nor its bindings are modified or consumed.
 * @param[out] upper Optional output borrowing the inclusive upper bound on success; initialised to NULL otherwise.
 * @return Owned linked phase, released with expr_free(), or NULL for unsupported structure or allocation failure.
 * The denominator is (1+k^2*phase^2)^m with m from one to eight, lower bound one and numerator degree below 2*m.
 * The upper bound may remain symbolic; callers must separately validate a fixed integer count and real domains.
 * Access mutable linked symbols on their owning thread or with external synchronisation.
 */
expr_t *expr_finite_rational_progression_step(const expr_t *expression, const expr_t **upper);

/**
 * @brief Collect the polynomial numerator of a finite rational summand without expanding its bound sum.
 * @param[in] expression Borrowed summation, or its negation, retained unchanged with its original index and bounds.
 * @return Owned equivalent sum, released with expr_free(), or NULL for a non-polynomial numerator, degree above
 * fifteen, unsupported structure or allocation failure. Symbolic coefficients retain their source bindings;
 * supplied binding values are not substituted. Call on the graph's owning thread or synchronise access externally.
 */
expr_t *expr_summation_normalise_polynomial(const expr_t *expression);

/**
 * @brief Recover the finite arctangent sum whose derivative equals a complete digamma integer-shift identity.
 * @param[in] expression Borrowed candidate closed form, not modified or consumed.
 * @param[in] axis Borrowed differentiation coordinate, independent of the fixed positive integer upper bound.
 * @return Owned finite source sum released with expr_free(), or NULL for another expression, invalid arguments
 * or allocation failure. Matching checks all four digamma operands and the complete coefficient and denominator;
 * numerical coordinate values are never used as proof. Source bindings remain linked to the returned graph.
 * Confine access to the source graph's owning thread or synchronise it externally.
 */
expr_t *expr_finite_atan_derivative_source(const expr_t *expression, const expr_t *axis);

/** @brief Construct the closed form of a recognised exponential sine progression. */
expr_t *expr_finite_exponential_sine_progression_closed_form(const expr_t *expr);

/** @brief Construct the closed form of a recognised scaled progression. */
expr_t *expr_finite_progression_scaled_closed_form(const expr_t *expr);

/**
 * @brief Reduce a degree-six-or-less polynomial weight on an entire elementary finite progression.
 * @param expression Borrowed sum with inclusive lower bound one; not modified or consumed.
 * @param upper_out Optional output for its borrowed upper bound; cleared when recognition fails.
 * @return Owned elementary graph with linked source symbols, released with expr_free(), or NULL for
 * unsupported functions, non-polynomial weights, excessive degree, invalid structure or allocation failure.
 * The identity assumes a non-negative integer upper bound; sampling must validate its independence of axes.
 * Mutable source bindings and the returned graph must remain confined to their owning thread.
 */
expr_t *expr_finite_weighted_progression_closed_form(const expr_t *expression, const expr_t **upper_out);

/**
 * @brief Recognise weighted expanded derivatives of tangent, cotangent and their hyperbolic counterparts.
 * @param expression Borrowed finite sum beginning at one; no bindings or source nodes are modified.
 * @param upper_out Optional output for the borrowed inclusive upper bound; cleared on failure.
 * @return Owned Lambert expression with linked source symbols, released with expr_free(), or NULL for
 * unsupported structure, a non-polynomial weight, inconsistent derivative coefficients or allocation failure.
 * Supports derivative orders one to 32 and index-polynomial weights through degree 64. Bounds must be
 * independent of the index; sampling also requires fixed non-negative integer bounds independent of its axes.
 * The returned mutable graph must remain on its owning thread or be externally synchronised.
 */
expr_t *expr_finite_quotient_derivative_closed_form(const expr_t *expression, const expr_t **upper_out);

expr_t *expr_finite_weighted_sinh_from_lerch_form(const expr_t *expr);
expr_t *expr_finite_weighted_cosh_from_lerch_form(const expr_t *expr);
expr_t *expr_new_unary_internal(const expr_ops_t *ops, const expr_t *a);
expr_t *expr_new_binary_internal(const expr_ops_t *ops, const expr_t *a, const expr_t *b);
expr_t *expr_new_pow_const_internal(const expr_t *a, number_t exponent);
expr_t *expr_integral_with_dummy_internal(const expr_t *integrand, const expr_t *upper, const expr_t *dummy);
expr_t *expr_integral_with_bounds_internal(const expr_t *integrand, const expr_t *lower, const expr_t *upper,
                                           const expr_t *dummy);
expr_t *expr_polygamma_xp(const expr_t *order, const expr_t *arg);
expr_t *expr_polylog_xp(const expr_t *order, const expr_t *arg);
bool expr_lerch_phi_unpack(const expr_t *expr, const expr_t **z, const expr_t **s, const expr_t **a);
expr_t *expr_legendre_chi_xp(const expr_t *order, const expr_t *arg);
expr_t *expr_lambert_Wn_xp(const expr_t *branch, const expr_t *arg);
bool expr_lommel_S_unpack(const expr_t *expr, const expr_t **mu, const expr_t **nu, const expr_t **argument);
/**
 * @brief Read the borrowed arguments of an Appell F1 node from its shared argument lists.
 * @param[in] expr Borrowed graph node, or NULL.
 * @param[out] a Optional destination for the common upper parameter.
 * @param[out] b1 Optional destination for the first separate upper parameter.
 * @param[out] b2 Optional destination for the second separate upper parameter.
 * @param[out] c Optional destination for the common lower parameter.
 * @param[out] x Optional destination for the first variable.
 * @param[out] y Optional destination for the second variable.
 * @return True for a valid F1 node; false clears supplied destinations. Returned pointers are borrowed and
 * remain valid while the expression remains alive. No graph mutation, allocation or ownership transfer occurs.
 */
bool expr_appell_F1_unpack(const expr_t *expr, const expr_t **a, const expr_t **b1, const expr_t **b2, const expr_t **c,
                           const expr_t **x, const expr_t **y);
bool expr_lauricella_F_unpack(const expr_t *expr, const expr_t **a, const expr_t ***b, const expr_t **c,
                              const expr_t ***x, size_t *variable_count);
bool expr_hypergeometric_pFq_unpack(const expr_t *expr, const expr_t ***upper, size_t *upper_count,
                                    const expr_t ***lower, size_t *lower_count, const expr_t **argument);

/* Simplification helpers. */
expr_t *expr_simplify_passthrough(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_rebuild_binary_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_unary_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_binary_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_root_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_neg_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_add_sub_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_mul_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_div_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_pow_d_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_pow_operator(const expr_t *expr, expr_t *a, expr_t *b);
expr_t *expr_simplify_hypot_operator(const expr_t *expr, expr_t *a, expr_t *b);
bool expr_simplify_is_plain_real_const(const expr_t *expr);
bool expr_simplify_try_get_plain_real_const(const expr_t *expr, number_t *out);
bool expr_simplify_is_simplifiable_const(const expr_t *expr);
bool expr_simplify_allows_const_identity_fold(const expr_t *expr);
number_t expr_simplify_normalise_simple_rational_coeff(number_t coeff);
expr_t *expr_simplify_positive_part_if_negative(expr_t *expr);
expr_t *expr_simplify_try_log10_power_of_ten(expr_t *arg);
expr_t *expr_simplify_try_floor_ceil_const(const expr_t *op, expr_t *arg);
expr_t *expr_simplify_try_unary_const_fold(const expr_t *op, expr_t *arg);
expr_t *expr_simplify_try_unary_const_value_fold(const expr_t *op, expr_t *arg);
expr_t *expr_simplify_try_sqrt_scaled_square_const(expr_t *arg);

/**
 * @brief Extract a certified positive square denominator from a rational radicand.
 * @param arg Owned radicand, consumed only on success; its principal square-root branch is preserved.
 * @return Owned simplified root quotient, or NULL without consuming arg.
 */
expr_t *expr_simplify_try_sqrt_square_denominator(expr_t *arg);

expr_t *expr_simplify_try_sqrt_quotient(expr_t *num, expr_t *den);
expr_t *expr_simplify_direct_inverse_pair(const expr_t *outer, expr_t *inner);
expr_t *expr_simplify_direct_inverse_pair_from_raw(const expr_t *outer, const expr_t *raw_inner,
                                                   expr_t *simplified_inner);
bool expr_ops_is_lambert(const expr_ops_t *ops);
const expr_t *expr_lambert_arg(const expr_t *expr);
bool expr_ops_is_floor_or_ceil(const expr_ops_t *ops);
bool expr_ops_are_direct_inverse_pair(const expr_ops_t *outer, const expr_ops_t *inner);
const expr_ops_t *expr_ops_reciprocal_unary(const expr_ops_t *ops);

/* Integration and inverse-function simplification helpers. */
expr_t *expr_integrate_dispatch_primitive(const expr_t *expr, const expr_t *wrt);
/* Evaluate real affine Li integrals, including removable singularities in their primitive. */
number_t expr_integrate_Li_definite(const expr_t *expr, const expr_t *wrt, number_t lower, number_t upper);
expr_bindings_t *expr_bindings_from_expr_internal(const expr_t *expr);
expr_bindings_t *expr_bindings_merge_internal(const expr_bindings_t *bindings,
                                              const expr_bindings_t *additional_bindings);
bool expr_ops_has_inverse_unary_simplify_rule(const expr_ops_t *ops);
bool expr_inverse_unary_candidate_value_ok(const expr_ops_t *ops, number_t value);
expr_t *expr_simplify_try_vtable_inverse_argument(const expr_t *outer, const expr_t *arg);
expr_t *expr_simplify_try_basic_sum(expr_t *a, expr_t *b);
expr_t *expr_simplify_try_basic_product(expr_t *a, expr_t *b);
expr_t *expr_simplify_try_trig_product(expr_t *a, expr_t *b);
expr_t *expr_simplify_try_trig_weighted_sum(const expr_t *a, const expr_t *b);
expr_t *expr_simplify_try_tangent_addition_quotient(const expr_t *numerator, const expr_t *denominator);
expr_t *expr_simplify_try_lambert_exp(expr_t *arg);
expr_t *expr_simplify_try_lambert_argument(expr_t *arg);
expr_t *expr_simplify_try_lambert_product(expr_t *a, expr_t *b);
expr_t *expr_simplify_try_i_unit_product(expr_t *a, expr_t *b);
expr_t *expr_simplify_try_complex_unary_cartesian(const expr_t *op, expr_t *arg);
expr_t *expr_simplify_try_imag_trig_bridge(const expr_t *op, expr_t *arg);
bool expr_match_double_argument(const expr_t *expr, const expr_t *arg);
expr_t *expr_try_trig_pythagorean_identity(const addend_t *terms, size_t n, number_t c_const, number_t common_coeff);
bool expr_combine_trig_pythagorean_addends(addend_t *terms, size_t n);

/* Term collection and product rebuilding helpers. */
int expr_struct_eq(const expr_t *u, const expr_t *v);

/**
 * @brief Hash a borrowed expression consistently with structural equality.
 * @param expression Borrowed expression graph to hash without evaluating or changing it.
 * @return Structural hash consistent with expr_struct_eq; equal structures have equal hashes.
 * @note A structural mutation may change the hash; callers retain ownership of the expression.
 */
size_t expr_struct_hash(const expr_t *expression);
bool expr_simplify_same_factor(const expr_t *left, const expr_t *right);
bool expr_simplify_additive_terms_equal(const expr_t *left, const expr_t *right);
expr_t *expr_simplify_extract_exact_factor_quotient(const expr_t *expr, const expr_t *factor);
expr_t *expr_simplify_extract_common_factor_quotient(const expr_t *expr, const expr_t *factor);
expr_t *expr_simplify_find_common_factor(expr_t *const *expressions, size_t count);
expr_t *expr_factor_common_post_calculus(const expr_t *expr);
bool expr_contains_half_scaled_symbolic_power(const expr_t *expr);
expr_t *expr_simplify_normalize_negated_mul_factor(const expr_t *expr);
expr_t *expr_make_scaled(number_t coeff, expr_t *base);
expr_t *expr_make_pow_like(expr_t *base, number_t exponent);
void expr_collect_addends(expr_t *expr, number_t scale, number_t *c_const, addend_t **terms, size_t *n, size_t *cap);
void expr_combine_common_denominator_addends(addend_t *terms, size_t n);
void expr_sort_addends(addend_t *terms, size_t n);
int expr_extract_common_addend_coeff(const addend_t *terms, size_t n, number_t c_const, number_t *common_out);
void expr_free_node_array(expr_t **nodes, size_t count);
void expr_append_node(expr_t ***nodes, size_t *count, size_t *cap, expr_t *node);
void expr_split_division_terms(number_t *c_acc, int *is_zero, expr_t **terms, size_t nterms, expr_t ***den_terms,
                               size_t *nden_terms, size_t *den_cap);
void expr_combine_like_powers(expr_t **terms, size_t nterms);
void expr_cancel_common_powers(expr_t **terms, size_t nterms, expr_t **den_terms, size_t nden_terms);
void expr_combine_exp_terms(expr_t **terms, size_t nterms);

/**
 * @brief Recover the exact radicand of a principal square root or an explicitly identified catalogue root.
 * @param[in] expr Borrowed expression, unchanged and not retained; NULL is unsupported.
 * @return Owned radicand released with expr_free(), or NULL for another expression or allocation failure.
 * Ordinary rounded values never establish a root identity. Shared leaves retain their original bindings;
 * use on the expression's owning thread or synchronise graph access externally.
 */
expr_t *expr_sqrt_radicand_owned(const expr_t *expr);

void expr_merge_sqrt_terms(expr_t **terms, size_t nterms);
void expr_merge_coefficient_sqrt_terms(number_t *coefficient, expr_t **terms, size_t nterms);
void expr_merge_sqrt_quotient_terms(expr_t **terms, size_t nterms, expr_t **den_terms, size_t nden_terms);
expr_t *expr_try_expand_shallow_product(number_t c_acc, expr_t **terms, size_t nterms, expr_t **den_terms,
                                        size_t nden_terms);
expr_t *expr_rebuild_product_chain(number_t c_acc, expr_t **terms, size_t nterms);
expr_t *expr_rebuild_division_chain(expr_t **den_terms, size_t nden_terms);

/* Constant-fold hooks. */
/**
 * @brief Recognise an exact zero argument for an operator whose value there is zero.
 * @param[in] in Borrowed numerical argument; not modified or retained. NULL is invalid.
 * @param[out] out Required output receiving NUM_ZERO on success; it may be released with num_destroy().
 * @return One for a zero argument and valid pointers, otherwise zero without changing the output.
 * Used only after symbolic-constant eligibility checks. No input ownership transfers or shared state changes.
 */
int expr_fold_zero_to_zero(const number_t *in, number_t *out);

/**
 * @brief Recognise an exact zero argument for an operator whose value there is one.
 * @param[in] in Borrowed numerical argument; not modified or retained. NULL is invalid.
 * @param[out] out Required output receiving NUM_ONE on success; it may be released with num_destroy().
 * @return One for a zero argument and valid pointers, otherwise zero without changing the output.
 * Used only after symbolic-constant eligibility checks. No input ownership transfers or shared state changes.
 */
int expr_fold_zero_to_one(const number_t *in, number_t *out);
/**
 * @brief Fold a native proven special-angle sin identity for symbolic simplification.
 * @param in Borrowed numerical argument, or NULL to reject.
 * @param[out] out Required destination; release a successful result with num_destroy().
 * @return One for a supported finite identity; zero otherwise, leaving out unchanged. No input is retained.
 */
int expr_fold_sin_const(const number_t *in, number_t *out);

/**
 * @brief Fold a native proven special-angle cos identity for symbolic simplification.
 * @param in Borrowed numerical argument, or NULL to reject.
 * @param[out] out Required destination; release a successful result with num_destroy().
 * @return One for a supported finite identity; zero otherwise, leaving out unchanged. No input is retained.
 */
int expr_fold_cos_const(const number_t *in, number_t *out);

/**
 * @brief Fold a native proven special-angle tan identity for symbolic simplification.
 * @param in Borrowed numerical argument, or NULL to reject.
 * @param[out] out Required destination; release a successful result with num_destroy().
 * @return One for a supported finite identity; zero otherwise, leaving out unchanged. No input is retained.
 */
int expr_fold_tan_const(const number_t *in, number_t *out);

int expr_fold_asin_const(const number_t *in, number_t *out);
int expr_fold_acos_const(const number_t *in, number_t *out);
int expr_fold_atan_const(const number_t *in, number_t *out);
int expr_fold_asec_const(const number_t *in, number_t *out);
int expr_fold_acosec_const(const number_t *in, number_t *out);
int expr_fold_acot_const(const number_t *in, number_t *out);
int expr_inverse_trig_exact_pi_ratio(const expr_ops_t *ops, const number_t *in, long *numer_out,
                                     unsigned long *denom_out);
int expr_fold_log_const(const number_t *in, number_t *out);
int expr_fold_sqrt_const(const number_t *in, number_t *out);
/**
 * @brief Certify an exact rational value for a non-integral power of a non-negative rational base.
 * @param base Borrowed numeric base; no input value is retained or changed.
 * @param exponent Borrowed rational exponent. Explicit roots other than square roots retain their root-family meaning.
 * @param out Required initialised numeric output, replaced only on success; release its value with num_destroy().
 * @return True when perfect integer roots prove a finite exact result; false for unsupported values or failure.
 * Irrational values and complex branches are never inferred from floating-point proximity.
 */
bool expr_fold_rational_power_const(const number_t *base, number_t exponent, number_t *out);
int expr_fold_cubrt_const(const number_t *in, number_t *out);
int expr_fold_floor_const(const number_t *in, number_t *out);
int expr_fold_erf_const(const number_t *in, number_t *out);
int expr_fold_erfc_const(const number_t *in, number_t *out);
int expr_fold_trigamma_const(const number_t *in, number_t *out);

/* Reverse-mode local adjoint hooks. */
void expr_reverse_atom(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_add(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_sub(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_mul(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_div(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_pow(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_pow_d(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_atan2(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_neg(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_sin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_cos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_tan(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_sec(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_cosec(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_cot(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_versin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_vercos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_coversin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_covercos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_haversin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_havercos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_hacoversin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_hacovercos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_sinh(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_cosh(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_tanh(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_sech(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_cosech(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_coth(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_asin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_acos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_atan(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_asec(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_acosec(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_acot(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_arcversin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_arcvercos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_arccoversin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_arccovercos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_archaversin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_archavercos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_archacoversin(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_archacovercos(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_asinh(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_acosh(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_atanh(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_asech(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_acosech(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_acoth(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_exp(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_log(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_log10(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_sqrt(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_cubrt(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_root(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_floor(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_ceil(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_abs(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_conj(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_hypot(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_erf(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_erfc(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_erfinv(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_erfcinv(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_gamma(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_lgamma(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_digamma(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_qdigamma(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_trigamma(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);

/**
 * @brief Propagate a tetragamma adjoint through its analytic Hurwitz-zeta slope.
 * @param[in] expr Borrowed unary node; unchanged.
 * @param[in] out_bar Borrowed output adjoint; unchanged.
 * @param[out] a_bar Required owned argument contribution, released with num_destroy().
 * @param[out] b_bar Required owned zero contribution, released with num_destroy().
 * Scalar failures yield NaN in the argument contribution; no scratch storage escapes the callback.
 */
void expr_reverse_tetragamma(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_zeta(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_polygamma(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_dilog(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_polylog1(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_polylog(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_legendre_chi(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_bessel_J(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_bessel_Y(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_lommel_S(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_parameter_pack(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_hypergeometric_pFq(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
int expr_reverse_appell_F1_many(const expr_t *expr, const number_t *out_bar, expr_reverse_accumulate_fn accumulate,
                                void *context);
int expr_reverse_lerch_phi_many(const expr_t *expr, const number_t *out_bar, expr_reverse_accumulate_fn accumulate,
                                void *context);
int expr_reverse_lauricella_F_many(const expr_t *expr, const number_t *out_bar, expr_reverse_accumulate_fn accumulate,
                                   void *context);
void expr_reverse_gammainv(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_lambert_w(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_lambert_Wn(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_lambert_W0(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_lambert_Wm1(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_normal_pdf(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_normal_cdf(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_normal_logpdf(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_Ei(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_Li(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_E1(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_beta(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_logbeta(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_gammainc_lower(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_gammainc_upper(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_gammainc_P(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_gammainc_Q(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);
void expr_reverse_not_differentiable(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar);

bool expr_is_exact_zero(const expr_t *expr);

/** @brief Recognise affine expressions suitable for guarded zero-surface continuation. */
bool expr_is_affine_surface(const expr_t *expr);
bool expr_is_named_const(const expr_t *expr);
bool expr_is_summation(const expr_t *expr);
expr_t *expr_substitute(const expr_t *expr, const expr_t *needle, const expr_t *replacement);
expr_t *expr_clone(const expr_t *expr);
expr_t *expr_clone_linked_symbols(const expr_t *expr, const expr_t *source);
expr_t *expr_const_zero(void);
expr_t *expr_const_one(void);
expr_t *expr_const_long(long value);
expr_t *expr_retain_expr(const expr_t *expr);
expr_t *expr_simplify_owned(expr_t *expr);
expr_t *expr_beautify(const expr_t *expr);
expr_t *expr_beautify_presimplified(const expr_t *expr);

/**
 * @brief Negate an expression term by term without refactoring its additive display form.
 * @param expr Borrowed expression; neither modified nor retained by the result.
 * @return Owned algebraically negated expression released with expr_free(), or NULL on allocation failure.
 */
expr_t *expr_distribute_negative_for_display(const expr_t *expr);
/* Return a replacement for rational radical factors, or NULL when no rewrite applies. */
expr_t *expr_beautify_radical_factors_for_display(const expr_t *expr);
expr_t *expr_negate_owned(expr_t *expr);
expr_t *expr_add_owned(expr_t *left, expr_t *right);
expr_t *expr_add_long(const expr_t *expr, long value);
expr_t *expr_mul_long(const expr_t *expr, long value);
expr_t *expr_div_long(const expr_t *expr, long value);
expr_t *expr_pow_long(const expr_t *expr, long exponent);
expr_t *expr_add_simplify_owned(const expr_t *left, const expr_t *right);
expr_t *expr_sub_simplify_owned(const expr_t *left, const expr_t *right);
expr_t *expr_mul_simplify_owned(const expr_t *left, const expr_t *right);
expr_t *expr_div_simplify_owned(const expr_t *left, const expr_t *right);
bool expr_match_unary_op(const expr_t *expr, expr_op_kind_t kind, const expr_t **arg_out);
bool expr_match_unary_expr(const expr_t *expr, const expr_t **arg_out);
bool expr_match_cot_expr(const expr_t *expr, const expr_t **arg_out);
bool expr_match_binary_op(const expr_t *expr, expr_op_kind_t kind, const expr_t **left_out, const expr_t **right_out);
bool expr_match_pow_const(const expr_t *expr, const expr_t **base_out, number_t *exponent_out);
bool expr_match_pow_expr(const expr_t *expr, const expr_t **base_out, const expr_t **exponent_out);
bool expr_match_integral_expr(const expr_t *expr, const expr_t **integrand_out, const expr_t **domain_out);
bool expr_child_exprs(const expr_t *expr, const expr_t **left_out, const expr_t **right_out);
/**
 * @brief Borrow the dummy variable encoded by an integral, or return NULL when unavailable.
 * @param integral Borrowed integral expression to inspect without modifying its bounds or operands.
 * @return Borrowed expression owned by the source graph, or NULL when absent; do not free the returned pointer.
 */
const expr_t *expr_integral_dummy_expr(const expr_t *integral);
/**
 * @brief Borrow the upper bound encoded by an integral, or return NULL when absent.
 * @param integral Borrowed integral expression to inspect without modifying its bounds or operands.
 * @return Borrowed expression owned by the source graph, or NULL when absent; do not free the returned pointer.
 */
const expr_t *expr_integral_upper_bound_expr(const expr_t *integral);
/**
 * @brief Borrow the lower bound encoded by an integral, or return NULL when absent.
 * @param integral Borrowed integral expression to inspect without modifying its bounds or operands.
 * @return Borrowed expression owned by the source graph, or NULL when absent; do not free the returned pointer.
 */
const expr_t *expr_integral_lower_bound_expr(const expr_t *integral);
const char *expr_symbol_name(const expr_t *expr);
void expr_set_binding_pi_linear_family(expr_t *expr, long denominator, long n_coeff, long offset);
expr_t *expr_apply_unary_kind(expr_op_kind_t kind, const expr_t *arg);
bool expr_match_const_value(const expr_t *expr, number_t *value_out);
bool expr_match_var_expr(const expr_t *expr, size_t nvars, expr_t *const *vars, size_t *index_out);
bool expr_match_scaled_expr(const expr_t *expr, number_t *scale_out, const expr_t **base_out);
bool expr_match_add_sub_expr(const expr_t *expr, const expr_t **left_out, const expr_t **right_out, bool *is_sub_out);
bool expr_match_mul_expr(const expr_t *expr, const expr_t **left_out, const expr_t **right_out);
bool expr_collect_var_usage(const expr_t *expr, size_t nvars, expr_t *const *vars, bool *used_out);
bool expr_has_unbound_parameters(const expr_t *expr, size_t nvars, expr_t *const *vars);
expr_t *expr_integrate_iterated(const expr_t *integrand, size_t ndim, expr_t *const *vars,
                                const expr_integration_bound_kind_t *kinds, expr_t *const *lo, expr_t *const *hi,
                                size_t max_steps, size_t *completed_steps_out, expr_t **first_antiderivative_out);
expr_t *expr_integrate_iterated_best_effort(const expr_t *integrand, size_t ndim, expr_t *const *vars,
                                            const expr_integration_bound_kind_t *kinds, expr_t *const *lo,
                                            expr_t *const *hi, size_t *completed_steps_out, size_t *remaining_ndim_out,
                                            expr_t **remaining_vars_out, number_t *remaining_lo_num_out,
                                            number_t *remaining_hi_num_out, const number_t *lo_num,
                                            const number_t *hi_num);
bool expr_match_affine_poly_deg0(const expr_t *expr, size_t nvars, expr_t *const *vars, number_t *constant_out);
bool expr_match_affine_poly_deg1(const expr_t *expr, size_t nvars, expr_t *const *vars, number_t *constant_out,
                                 number_t *coeffs_out);
bool expr_match_affine_poly_deg2(const expr_t *expr, size_t nvars, expr_t *const *vars, number_t *poly_coeffs_out,
                                 number_t *constant_out, number_t *coeffs_out);
bool expr_match_affine_poly_deg3(const expr_t *expr, size_t nvars, expr_t *const *vars, number_t *poly_coeffs_out,
                                 number_t *constant_out, number_t *coeffs_out);
bool expr_match_affine_poly_deg4(const expr_t *expr, size_t nvars, expr_t *const *vars, number_t *poly_coeffs_out,
                                 number_t *constant_out, number_t *coeffs_out);
bool expr_collect_single_var(const expr_t *expr, const expr_t **var_out);
bool expr_collect_poly_deg4(const expr_t *expr, const expr_t *var, number_t *coeffs_out);
bool expr_polynomials_equal_deg4(const expr_t *left, const expr_t *right);
bool expr_polynomial_is_zero_deg4(const expr_t *expr);
bool expr_match_unary_affine_kind(const expr_t *expr, expr_pattern_unary_affine_kind_t kind, size_t nvars,
                                  expr_t *const *vars, number_t *constant_out, number_t *coeffs_out);
bool expr_match_affine_poly_deg1_times_unary_affine_kind(const expr_t *expr,
                                                         expr_pattern_unary_affine_kind_t unary_kind, size_t nvars,
                                                         expr_t *const *vars, number_t *constant_out,
                                                         number_t *coeffs_out);
bool expr_match_affine_poly_deg2_times_unary_affine_kind(const expr_t *expr,
                                                         expr_pattern_unary_affine_kind_t unary_kind, size_t nvars,
                                                         expr_t *const *vars, number_t *poly_coeffs_out,
                                                         number_t *constant_out, number_t *coeffs_out);
bool expr_match_affine_poly_deg3_times_unary_affine_kind(const expr_t *expr,
                                                         expr_pattern_unary_affine_kind_t unary_kind, size_t nvars,
                                                         expr_t *const *vars, number_t *poly_coeffs_out,
                                                         number_t *constant_out, number_t *coeffs_out);
bool expr_match_affine_poly_deg4_times_unary_affine_kind(const expr_t *expr,
                                                         expr_pattern_unary_affine_kind_t unary_kind, size_t nvars,
                                                         expr_t *const *vars, number_t *poly_coeffs_out,
                                                         number_t *constant_out, number_t *coeffs_out);
char *expr_normalise_name(const char *name);
string_t *expr_normalise_name_text(const string_t *name);
string_t *expr_normalise_greek_alias_text(const string_t *alias);
/**
 * @brief Resolve a canonical Greek symbol to its at-prefixed ASCII alias.
 *
 * Lower-case and upper-case symbols retain their case in the returned alias.
 *
 * @param symbol Greek Unicode symbol to resolve.
 * @return Borrowed process-lifetime alias, or `NULL` when the symbol is not registered.
 */
const char *expr_greek_symbol_alias(rune_t symbol);
char *expr_take_string_as_c_string(string_t *text);
char *expr_normalise_binding_name(const char *name);
string_t *expr_normalise_binding_name_text(const string_t *name);
size_t expr_match_leading_greek_alias_len(const string_cursor_t *cursor, string_pos_t pos);
int expr_is_default_constant_name(const char *name);
int expr_is_default_constant_name_text(const string_t *name);
const char *expr_default_constant_canonical_name(const char *name);
string_t *expr_default_constant_canonical_name_text(const string_t *name);
char *expr_to_TeX_body_wrapped(const expr_t *expr, size_t line_limit);
void *fs_xmalloc(size_t n);
int fs_is_letter(unsigned int c);
void symtab_init(symtab_t *t);
int symtab_has_text(const symtab_t *t, const string_t *name);
void symtab_add_text(symtab_t *t, const string_t *name, expr_t *node);
expr_t *symtab_lookup_text(const symtab_t *t, const string_t *name);
void symtab_free(symtab_t *t);
int symtab_add_borrowed_text(symtab_t *t, const string_t *name, expr_t *node);
expr_bindings_t *symtab_build_bindings(const symtab_t *t);
expr_bindings_t *symtab_build_bindings_for_expr(const symtab_t *t, const expr_t *expr);
expr_bindings_t *single_binding_from_node(expr_t *node);

typedef struct binding_exact_complex {
    number_t real;
    number_t imag;
} binding_exact_complex_t;

/* Binding-expression constructors. */
expr_binding_expr_t *expr_binding_expr_new_number_text(const char *text);

/**
 * @brief Retain a native call alongside its immutable sampled numerical result.
 * @param[in] source Borrowed, valid Function-syntax call copied into the returned tree.
 * @param[in] value Borrowed finite sample copied without transferring number ownership.
 * @return Owned binding tree released with expr_binding_expr_free(); allocation failure follows the binding allocator.
 * Each construction has a distinct identity; clones share that identity without drawing another sample.
 * Evaluation and mathematical output retain value; Function output retains source. Independent calls are thread-safe.
 */
expr_binding_expr_t *expr_binding_expr_new_sampled_call(const char *source, number_t value);

expr_binding_expr_t *expr_binding_expr_new_const(expr_binding_const_id_t const_id);
expr_binding_expr_t *expr_binding_expr_new_neg(expr_binding_expr_t *child);
expr_binding_expr_t *expr_binding_expr_new_add(expr_binding_expr_t *left, expr_binding_expr_t *right);
expr_binding_expr_t *expr_binding_expr_new_sub(expr_binding_expr_t *left, expr_binding_expr_t *right);
expr_binding_expr_t *expr_binding_expr_new_mul(expr_binding_expr_t *left, expr_binding_expr_t *right);
expr_binding_expr_t *expr_binding_expr_new_div(expr_binding_expr_t *left, expr_binding_expr_t *right);
expr_binding_expr_t *expr_binding_expr_new_powi(expr_binding_expr_t *base, long exponent);
expr_binding_expr_t *expr_binding_expr_new_unary_op(const expr_ops_t *ops, expr_binding_expr_t *child);
expr_binding_expr_t *expr_binding_expr_new_binary_op(const expr_ops_t *ops, expr_binding_expr_t *left,
                                                     expr_binding_expr_t *right);

/* Binding-expression lifecycle and evaluation. */
expr_binding_expr_t *expr_binding_expr_clone(const expr_binding_expr_t *expr);
void expr_binding_expr_free(expr_binding_expr_t *expr);
number_t expr_binding_expr_eval(const expr_binding_expr_t *expr);
expr_t *expr_binding_expr_eval_expr(const expr_binding_expr_t *expr);
bool expr_binding_expr_is_numeric_literal(const expr_binding_expr_t *expr);
bool expr_binding_expr_exact_complex(const expr_binding_expr_t *expr, binding_exact_complex_t *out);
void expr_binding_exact_complex_clear(binding_exact_complex_t *value);
bool expr_exact_complex_value(const expr_t *expr, binding_exact_complex_t *out);
bool expr_exact_complex_rational_power(const binding_exact_complex_t *base, number_t exponent, number_t *value_out);
bool expr_exact_complex_root_seed(const expr_t *expr, number_t *seed_out, long *order_out);
bool expr_exact_principal_sqrt_seed(const expr_t *expr, number_t *seed_out);
/**
 * @brief Report the order of an explicitly authored reciprocal power without transferring ownership.
 * @param expr Borrowed source expression to inspect or transform without transferring ownership.
 * @param order_out Required caller-owned output receiving the recognised mathematical order.
 * @return True when the requested pattern matches; false when it does not match or matching fails.
 */
bool expr_explicit_root_order(const expr_t *expr, long *order_out);

/* Precision-sensitive binding evaluation. */
bool expr_binding_expr_eval_if_precision_increased(expr_binding_expr_t *expr, number_t *value_out);

/**
 * @brief Simplify a differentiable value node using algebraic identities.
 *
 * Returned node is owning (refcount = 1).
 * Input node is borrowed.
 */
expr_t *expr_simplify(const expr_t *expr);
expr_t *expr_expand_products_internal(const expr_t *expr);
expr_t *expr_canonicalize_known_radicals_internal(const expr_t *expr);
expr_t *expr_complex_unary_cartesian_for_display(const expr_t *expr);
expr_t *expr_expand_preserved_for_display(const expr_t *expr);
expr_t *expr_separate_cartesian_for_display(const expr_t *expr);
expr_t *expr_move_imaginary_unit_last_for_display(const expr_t *expr);
bool expr_cartesian_parts_for_display(const expr_t *expr, expr_t **real_out, expr_t **imaginary_out,
                                      bool *has_imaginary_out);

/**
 * @brief Return an owned tangent progression recognised from its q-digamma representation.
 * @param expr Borrowed q-digamma expression to recognise without changing its algebra.
 * @return Owned progression released with expr_free, or NULL when unrecognised or allocation fails.
 */
expr_t *expr_finite_tangent_from_qdigamma_form(const expr_t *expr);

/**
 * @brief Report whether a borrowed expression is a recognised q-digamma tangent progression.
 * @param expr Borrowed expression to inspect.
 * @return True when the documented finite tangent progression is recognised; false otherwise.
 */
bool expr_is_finite_tangent_qdigamma_form(const expr_t *expr);

/**
 * @brief Evaluate a recognised finite tangent progression into an owned output value.
 * @param expr Borrowed finite tangent progression to evaluate.
 * @param value_out Initialised numeric output replaced on success; release the result with num_destroy.
 * @return True when evaluation succeeds; false for unrecognised or unavailable values.
 */
bool expr_finite_tangent_qdigamma_value(const expr_t *expr, number_t *value_out);

/**
 * @brief Return an owned hyperbolic tangent progression recognised from q-digamma terms.
 * @param expr Borrowed q-digamma expression to recognise without changing its algebra.
 * @return Owned progression released with expr_free, or NULL when unrecognised or allocation fails.
 */
expr_t *expr_finite_tanh_from_qdigamma_form(const expr_t *expr);

/**
 * @brief Borrow the argument of a unary function that can be reapplied to another expression.
 * @param expr Borrowed unary-function expression to inspect.
 * @param arg_out Required output receiving the borrowed argument on a match; keep expr alive while using it.
 * @return True when the unary function can be reapplied to another argument; false otherwise.
 */
bool expr_match_reapplicable_unary_function(const expr_t *expr, const expr_t **arg_out);

/**
 * @brief Apply a borrowed unary-function prototype to a borrowed argument; return an owned expression.
 * @param prototype Borrowed unary-function expression selecting the operation.
 * @param argument Borrowed replacement argument; no input ownership transfers.
 * @return Owned expression released with expr_free, or NULL for an unsupported operation or allocation failure.
 */
expr_t *expr_apply_reapplicable_unary_function(const expr_t *prototype, const expr_t *argument);

/**
 * @brief Validate the packed parser function-name perfect hash for regression checks.
 * @return True when every slot contains a keyword that resolves to its own entry, keyword lengths respect
 * the parser limit and unused buckets have zero displacement; false on a violation or allocation failure.
 * No expression ownership transfers. This exhaustive audit is intended for tests, not parser lookups.
 */
bool expr_stringin_function_hash_is_valid(void);

/** @brief Immutable operation table for Appell F2; static lifetime, no ownership transfer. */
extern const expr_ops_t ops_appell_F2;

/**
 * @brief Construct Appell F2 from parser arguments without consuming them.
 * @param count Required argument count, 7; other counts are rejected.
 * @param[in] arguments Borrowed array of count expression pointers; each valid pointer is retained by the result.
 * @return Owned expression released with expr_free(), or NULL for an invalid count or argument.
 * No shared state is modified; callers must provide the normal expression-context synchronisation.
 */
expr_t *expr_appell_F2_args(size_t count, expr_t *const *arguments);

/** @brief Immutable operation table for Appell F3; static lifetime, no ownership transfer. */
extern const expr_ops_t ops_appell_F3;

/**
 * @brief Construct Appell F3 from parser arguments without consuming them.
 * @param count Required argument count, 7; other counts are rejected.
 * @param[in] arguments Borrowed array of count expression pointers; each valid pointer is retained by the result.
 * @return Owned expression released with expr_free(), or NULL for an invalid count or argument.
 * No shared state is modified; callers must provide the normal expression-context synchronisation.
 */
expr_t *expr_appell_F3_args(size_t count, expr_t *const *arguments);

/** @brief Immutable operation table for Appell F4; static lifetime, no ownership transfer. */
extern const expr_ops_t ops_appell_F4;

/**
 * @brief Construct Appell F4 from parser arguments without consuming them.
 * @param count Required argument count, 6; other counts are rejected.
 * @param[in] arguments Borrowed array of count expression pointers; each valid pointer is retained by the result.
 * @return Owned expression released with expr_free(), or NULL for an invalid count or argument.
 * No shared state is modified; callers must provide the normal expression-context synchronisation.
 */
expr_t *expr_appell_F4_args(size_t count, expr_t *const *arguments);

/**
 * @brief Classify a packed Appell F1, F2, F3 or F4 expression by its operation identifier.
 * @param[in] expression Borrowed graph node, or NULL.
 * @return The family index from one to four, or zero for another operation or invalid node.
 * No allocation, graph mutation or ownership transfer occurs.
 */
unsigned expr_appell_family(const expr_t *expression);

/**
 * @brief Unpack the canonical scalar parameters and two variables of an Appell expression.
 * @param[in] expression Borrowed Appell F1, F2, F3 or F4 node.
 * @param[out] arguments Caller-owned array with room for seven borrowed expression pointers.
 * @param[out] count Receives six for F1/F4 or seven for F2/F3 when successful.
 * @return True for a valid packed expression; false leaves outputs unspecified. Pointers remain valid while
 * the graph remains alive. No allocation, ownership transfer or graph mutation occurs.
 */
bool expr_appell_unpack(const expr_t *expression, const expr_t **arguments, size_t *count);

/**
 * @brief Build a non-resonant Appell antiderivative with one affine variable argument.
 * @param[in] expression Borrowed Appell F1, F2, F3 or F4 node with constant scalar parameters.
 * @param[in] wrt Borrowed integration variable; not consumed.
 * @return Owned primitive released with expr_free(), or NULL when affine matching, non-zero parameter
 * factors or valid decremented lower parameters cannot be established. No numerical fallback is fabricated.
 */
expr_t *expr_integrate_appell(const expr_t *expression, const expr_t *wrt);

#endif /* EXPR_INTERNAL_H */
