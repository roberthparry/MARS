/**
 * @file matrix_vtable_defs.h
 * @brief Private matrix operation-table declarations.
 *
 * Declares storage and element dispatch functions and tables used to connect numeric or symbolic values to dense
 * and structured matrix implementations. It is intended for table definition and matrix-internal dispatch, not
 * caller-side type switching.
 *
 * This header is an implementation detail under src/, not an installed public API. Keep its consumers within the
 * documented module boundary and preserve any explicit internal-access guards.
 */

#ifndef MATRIX_VTABLE_DEFS_H
#define MATRIX_VTABLE_DEFS_H

#if !defined(MARS_MATRIX_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_MATRIX_INTERNAL_ACCESS."
#endif

#define MARS_MATRIX_INTERNAL_ACCESS
#include "matrix_internal.h"

extern const struct store_vtable dense_store;
extern const struct store_vtable sparse_store;
extern const struct store_vtable identity_store;
extern const struct store_vtable diagonal_store;
extern const struct store_vtable upper_triangular_store;
extern const struct store_vtable lower_triangular_store;
bool dense_alloc(struct _matrix_t *A);
void dense_free(struct _matrix_t *A);
void dense_get(const struct _matrix_t *A, size_t i, size_t j, void *out);
bool dense_is_diagonal(const struct _matrix_t *A);
bool dense_is_sparse_like(const struct _matrix_t *A);
bool dense_is_sparse_storage(const struct _matrix_t *A);
size_t dense_nonzero_count(const struct _matrix_t *A);
void dense_row_eliminate_from(struct _matrix_t *A, size_t dst_row, size_t src_row, size_t col_start, const void *factor);
void dense_set(struct _matrix_t *A, size_t i, size_t j, const void *val);
void dense_swap_rows(struct _matrix_t *A, size_t r1, size_t r2);
bool diagonal_alloc(struct _matrix_t *A);
void diagonal_free(struct _matrix_t *A);
void diagonal_get(const struct _matrix_t *A, size_t i, size_t j, void *out);
bool diagonal_is_sparse_like(const struct _matrix_t *A);
bool diagonal_is_sparse_storage(const struct _matrix_t *A);
void diagonal_materialise(struct _matrix_t *A);
size_t diagonal_nonzero_count(const struct _matrix_t *A);
void diagonal_row_eliminate_from(struct _matrix_t *A, size_t dst_row, size_t src_row, size_t col_start,
                                 const void *factor);
void diagonal_set(struct _matrix_t *A, size_t i, size_t j, const void *val);
void diagonal_swap_rows(struct _matrix_t *A, size_t r1, size_t r2);
void expr_add_wrap(void *o, const void *a, const void *b);
void expr_conj_elem(void *o, const void *a);
void expr_copy_value(void *dst, const void *src);
void expr_destroy_value(void *slot);
void expr_init_zero_slot(void *slot);
void expr_inv_wrap(void *o, const void *a);
bool expr_is_structural_zero(const void *val);
void expr_mul_wrap(void *o, const void *a, const void *b);
void expr_scalar_acos(void *out, const void *a);
void expr_scalar_acosh(void *out, const void *a);
void expr_scalar_asin(void *out, const void *a);
void expr_scalar_asinh(void *out, const void *a);
void expr_scalar_atan(void *out, const void *a);
void expr_scalar_atanh(void *out, const void *a);
void expr_scalar_cos(void *out, const void *a);
void expr_scalar_cosh(void *out, const void *a);
void expr_scalar_digamma(void *out, const void *a);

/**
 * @brief Apply digammainv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_digammainv(void *out, const void *a);
void expr_scalar_E1(void *out, const void *a);

/**
 * @brief Apply invE1 through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_invE1(void *out, const void *a);
void expr_scalar_Ei(void *out, const void *a);

/**
 * @brief Apply invEi through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_invEi(void *out, const void *a);

/**
 * @brief Apply Li through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_Li(void *out, const void *a);

/**
 * @brief Apply invLi through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_invLi(void *out, const void *a);
void expr_scalar_erf(void *out, const void *a);
void expr_scalar_erfc(void *out, const void *a);
void expr_scalar_erfcinv(void *out, const void *a);
void expr_scalar_erfinv(void *out, const void *a);
void expr_scalar_exp(void *out, const void *a);
void expr_scalar_gamma(void *out, const void *a);

/**
 * @brief Apply factorialinv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_factorialinv(void *out, const void *a);
void expr_scalar_gammainv(void *out, const void *a);

/**
 * @brief Apply gammainv_m1 through the ordinary symbolic matrix element table.
 * @param[out] out Borrowed initialised scalar output slot; its old value is released.
 * @param[in] a Borrowed scalar input slot; retained only through the result where appropriate.
 * @return No value. Failure is represented by the scalar operation's NaN or NULL result.
 */
void expr_scalar_gammainv_m1(void *out, const void *a);
void expr_scalar_lambert_W0(void *out, const void *a);
void expr_scalar_lambert_Wm1(void *out, const void *a);
void expr_scalar_lgamma(void *out, const void *a);

/**
 * @brief Apply lgammainv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_lgammainv(void *out, const void *a);

/**
 * @brief Apply lgammainv_m1 through the ordinary symbolic matrix element table.
 * @param[out] out Borrowed initialised scalar output slot; its old value is released.
 * @param[in] a Borrowed scalar input slot; retained only through the result where appropriate.
 * @return No value. Failure is represented by the scalar operation's NaN or NULL result.
 */
void expr_scalar_lgammainv_m1(void *out, const void *a);
void expr_scalar_log(void *out, const void *a);
void expr_scalar_normal_cdf(void *out, const void *a);
void expr_scalar_normal_logpdf(void *out, const void *a);

/**
 * @brief Apply normal_logpdfinv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_normal_logpdfinv(void *out, const void *a);
void expr_scalar_normal_pdf(void *out, const void *a);

/**
 * @brief Apply normal_pdfinv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_normal_pdfinv(void *out, const void *a);
void expr_scalar_productlog(void *out, const void *a);
void expr_scalar_sin(void *out, const void *a);
void expr_scalar_sinh(void *out, const void *a);
void expr_scalar_sqrt(void *out, const void *a);
void expr_scalar_tan(void *out, const void *a);
void expr_scalar_tanh(void *out, const void *a);
void expr_scalar_trigamma(void *out, const void *a);

/**
 * @brief Apply trigammainv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_trigammainv(void *out, const void *a);

/**
 * @brief Apply tetragamma through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_tetragamma(void *out, const void *a);

/**
 * @brief Apply tetragammainv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_tetragammainv(void *out, const void *a);
void expr_scalar_sec(void *out, const void *a);
void expr_scalar_cosec(void *out, const void *a);
void expr_scalar_cot(void *out, const void *a);
void expr_scalar_versin(void *out, const void *a);
void expr_scalar_vercos(void *out, const void *a);
void expr_scalar_coversin(void *out, const void *a);
void expr_scalar_covercos(void *out, const void *a);
void expr_scalar_haversin(void *out, const void *a);
void expr_scalar_havercos(void *out, const void *a);
void expr_scalar_hacoversin(void *out, const void *a);
void expr_scalar_hacovercos(void *out, const void *a);
void expr_scalar_sech(void *out, const void *a);
void expr_scalar_cosech(void *out, const void *a);
void expr_scalar_coth(void *out, const void *a);
void expr_scalar_cubrt(void *out, const void *a);
void expr_scalar_asec(void *out, const void *a);
void expr_scalar_acosec(void *out, const void *a);
void expr_scalar_acot(void *out, const void *a);
void expr_scalar_arcversin(void *out, const void *a);
void expr_scalar_arcvercos(void *out, const void *a);
void expr_scalar_arccoversin(void *out, const void *a);
void expr_scalar_arccovercos(void *out, const void *a);
void expr_scalar_archaversin(void *out, const void *a);
void expr_scalar_archavercos(void *out, const void *a);
void expr_scalar_archacoversin(void *out, const void *a);
void expr_scalar_archacovercos(void *out, const void *a);
void expr_scalar_asech(void *out, const void *a);
void expr_scalar_acosech(void *out, const void *a);
void expr_scalar_acoth(void *out, const void *a);
void expr_scalar_zeta(void *out, const void *a);

/**
 * @brief Apply zetainv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_zetainv(void *out, const void *a);
void expr_scalar_zetap(void *out, const void *a);

/**
 * @brief Apply zetapinv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_zetapinv(void *out, const void *a);
void expr_scalar_dilog(void *out, const void *a);

/**
 * @brief Apply diloginv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_diloginv(void *out, const void *a);
void expr_scalar_clausen2(void *out, const void *a);

/**
 * @brief Apply clausen2inv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_clausen2inv(void *out, const void *a);
void expr_scalar_polylog1(void *out, const void *a);

/**
 * @brief Apply polylog1inv through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_polylog1inv(void *out, const void *a);

/**
 * @brief Apply sinc through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_sinc(void *out, const void *a);

/**
 * @brief Apply invsinc through the ordinary symbolic matrix element table.
 * @param[out] out Initialised expr_t * slot replaced by an owned result.
 * @param[in] a Borrowed expr_t * slot; its value is not consumed.
 * @return No value. Allocation or construction failure stores NULL; release a successful result with expr_free().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void expr_scalar_invsinc(void *out, const void *a);
void expr_simplify_value(void *slot);
void expr_sub_wrap(void *o, const void *a, const void *b);
int expr_cmp_wrap(const void *a, const void *b);
bool generic_is_lower_triangular(const struct _matrix_t *A);
bool generic_is_upper_triangular(const struct _matrix_t *A);
bool ident_alloc(struct _matrix_t *A);
void ident_free(struct _matrix_t *A);
void ident_get(const struct _matrix_t *A, size_t i, size_t j, void *out);
void ident_materialise(struct _matrix_t *A);
void ident_row_eliminate_from(struct _matrix_t *A, size_t dst_row, size_t src_row, size_t col_start, const void *factor);
void ident_set(struct _matrix_t *A, size_t i, size_t j, const void *val);
void ident_swap_rows(struct _matrix_t *A, size_t r1, size_t r2);
bool identity_is_sparse_like(const struct _matrix_t *A);
bool identity_is_sparse_storage(const struct _matrix_t *A);
size_t identity_nonzero_count(const struct _matrix_t *A);
const struct store_vtable *identity_unary_store(const struct _matrix_t *A);
bool lower_triangular_alloc(struct _matrix_t *A);
void lower_triangular_get(const struct _matrix_t *A, size_t i, size_t j, void *out);
bool lower_triangular_is_diagonal(const struct _matrix_t *A);
bool lower_triangular_is_sparse_like(const struct _matrix_t *A);
bool lower_triangular_is_sparse_storage(const struct _matrix_t *A);
void lower_triangular_materialise(struct _matrix_t *A);
size_t lower_triangular_nonzero_count(const struct _matrix_t *A);
void lower_triangular_row_eliminate_from(struct _matrix_t *A, size_t dst_row, size_t src_row, size_t col_start,
                                         const void *factor);
void lower_triangular_set(struct _matrix_t *A, size_t i, size_t j, const void *val);
void lower_triangular_swap_rows(struct _matrix_t *A, size_t r1, size_t r2);
const struct store_vtable *lower_triangular_transpose_store(const struct _matrix_t *A);
void num_add_wrap(void *o, const void *a, const void *b);
void num_conj_elem(void *o, const void *a);
void num_copy_value(void *dst, const void *src);
void num_destroy_value(void *slot);
string_t *num_format_scalar_text(const void *v, int scientific);
void num_init_zero_slot(void *slot);
void num_inv_wrap(void *o, const void *a);
bool num_is_structural_zero(const void *val);
void num_mul_wrap(void *o, const void *a, const void *b);
void num_scalar_acos(void *out, const void *a);
void num_scalar_acosh(void *out, const void *a);
void num_scalar_asin(void *out, const void *a);
void num_scalar_asinh(void *out, const void *a);
void num_scalar_atan(void *out, const void *a);
void num_scalar_atanh(void *out, const void *a);
void num_scalar_cos(void *out, const void *a);
void num_scalar_cosh(void *out, const void *a);
void num_scalar_digamma(void *out, const void *a);

/**
 * @brief Apply digammainv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_digammainv(void *out, const void *a);
void num_scalar_E1(void *out, const void *a);

/**
 * @brief Apply invE1 through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_invE1(void *out, const void *a);
void num_scalar_Ei(void *out, const void *a);

/**
 * @brief Apply invEi through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_invEi(void *out, const void *a);

/**
 * @brief Apply Li through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_Li(void *out, const void *a);

/**
 * @brief Apply invLi through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_invLi(void *out, const void *a);
void num_scalar_erf(void *out, const void *a);
void num_scalar_erfc(void *out, const void *a);
void num_scalar_erfcinv(void *out, const void *a);
void num_scalar_erfinv(void *out, const void *a);
void num_scalar_exp(void *out, const void *a);
void num_scalar_gamma(void *out, const void *a);

/**
 * @brief Apply factorialinv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_factorialinv(void *out, const void *a);
void num_scalar_gammainv(void *out, const void *a);

/**
 * @brief Apply gammainv_m1 through the ordinary numeric matrix element table.
 * @param[out] out Borrowed initialised scalar output slot; its old value is released.
 * @param[in] a Borrowed scalar input slot; retained only through the result where appropriate.
 * @return No value. Failure is represented by the scalar operation's NaN or NULL result.
 */
void num_scalar_gammainv_m1(void *out, const void *a);
void num_scalar_lambert_W0(void *out, const void *a);
void num_scalar_lambert_Wm1(void *out, const void *a);
void num_scalar_lgamma(void *out, const void *a);

/**
 * @brief Apply lgammainv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_lgammainv(void *out, const void *a);

/**
 * @brief Apply lgammainv_m1 through the ordinary numeric matrix element table.
 * @param[out] out Borrowed initialised scalar output slot; its old value is released.
 * @param[in] a Borrowed scalar input slot; retained only through the result where appropriate.
 * @return No value. Failure is represented by the scalar operation's NaN or NULL result.
 */
void num_scalar_lgammainv_m1(void *out, const void *a);
void num_scalar_log(void *out, const void *a);
void num_scalar_normal_cdf(void *out, const void *a);
void num_scalar_normal_logpdf(void *out, const void *a);

/**
 * @brief Apply normal_logpdfinv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_normal_logpdfinv(void *out, const void *a);
void num_scalar_normal_pdf(void *out, const void *a);

/**
 * @brief Apply normal_pdfinv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_normal_pdfinv(void *out, const void *a);
void num_scalar_productlog(void *out, const void *a);
void num_scalar_sin(void *out, const void *a);
void num_scalar_sinh(void *out, const void *a);
void num_scalar_sqrt(void *out, const void *a);
void num_scalar_tan(void *out, const void *a);
void num_scalar_tanh(void *out, const void *a);
void num_scalar_tetragamma(void *out, const void *a);

/**
 * @brief Apply tetragammainv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_tetragammainv(void *out, const void *a);
void num_scalar_trigamma(void *out, const void *a);

/**
 * @brief Apply trigammainv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_trigammainv(void *out, const void *a);
void num_scalar_sec(void *out, const void *a);
void num_scalar_cosec(void *out, const void *a);
void num_scalar_cot(void *out, const void *a);
void num_scalar_versin(void *out, const void *a);
void num_scalar_vercos(void *out, const void *a);
void num_scalar_coversin(void *out, const void *a);
void num_scalar_covercos(void *out, const void *a);
void num_scalar_haversin(void *out, const void *a);
void num_scalar_havercos(void *out, const void *a);
void num_scalar_hacoversin(void *out, const void *a);
void num_scalar_hacovercos(void *out, const void *a);
void num_scalar_sech(void *out, const void *a);
void num_scalar_cosech(void *out, const void *a);
void num_scalar_coth(void *out, const void *a);
void num_scalar_cubrt(void *out, const void *a);
void num_scalar_asec(void *out, const void *a);
void num_scalar_acosec(void *out, const void *a);
void num_scalar_acot(void *out, const void *a);
void num_scalar_arcversin(void *out, const void *a);
void num_scalar_arcvercos(void *out, const void *a);
void num_scalar_arccoversin(void *out, const void *a);
void num_scalar_arccovercos(void *out, const void *a);
void num_scalar_archaversin(void *out, const void *a);
void num_scalar_archavercos(void *out, const void *a);
void num_scalar_archacoversin(void *out, const void *a);
void num_scalar_archacovercos(void *out, const void *a);
void num_scalar_asech(void *out, const void *a);
void num_scalar_acosech(void *out, const void *a);
void num_scalar_acoth(void *out, const void *a);
void num_scalar_zeta(void *out, const void *a);

/**
 * @brief Apply zetainv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_zetainv(void *out, const void *a);
void num_scalar_zetap(void *out, const void *a);

/**
 * @brief Apply zetapinv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_zetapinv(void *out, const void *a);
void num_scalar_dilog(void *out, const void *a);

/**
 * @brief Apply diloginv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_diloginv(void *out, const void *a);
void num_scalar_clausen2(void *out, const void *a);

/**
 * @brief Apply clausen2inv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_clausen2inv(void *out, const void *a);
void num_scalar_polylog1(void *out, const void *a);

/**
 * @brief Apply polylog1inv through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_polylog1inv(void *out, const void *a);

/**
 * @brief Apply sinc through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_sinc(void *out, const void *a);

/**
 * @brief Apply invsinc through the ordinary numeric matrix element table.
 * @param[out] out Initialised number_t slot replaced by an owned result.
 * @param[in] a Borrowed number_t slot; its value is not consumed.
 * @return No value. Domain or evaluation failure stores NaN; release the result with num_destroy().
 * Input and output may alias; replacement releases the previous output and retains required operand storage.
 */
void num_scalar_invsinc(void *out, const void *a);
void num_sub_wrap(void *o, const void *a, const void *b);
int number_cmp_wrap(const void *a, const void *b);
bool sparse_alloc(struct _matrix_t *A);
void sparse_free(struct _matrix_t *A);
void sparse_get(const struct _matrix_t *A, size_t i, size_t j, void *out);
bool sparse_is_diagonal(const struct _matrix_t *A);
bool sparse_is_sparse_like(const struct _matrix_t *A);
bool sparse_is_sparse_storage(const struct _matrix_t *A);
void sparse_materialise(struct _matrix_t *A);
size_t sparse_nonzero_count(const struct _matrix_t *A);
void sparse_row_eliminate_from(struct _matrix_t *A, size_t dst_row, size_t src_row, size_t col_start,
                               const void *factor);
void sparse_set(struct _matrix_t *A, size_t i, size_t j, const void *val);
void sparse_swap_rows(struct _matrix_t *A, size_t r1, size_t r2);
struct _matrix_t *store_create_dense(size_t rows, size_t cols, const struct elem_vtable *elem);
struct _matrix_t *store_create_diagonal(size_t rows, size_t cols, const struct elem_vtable *elem);
struct _matrix_t *store_create_identity(size_t rows, size_t cols, const struct elem_vtable *elem);
struct _matrix_t *store_create_lower_triangular(size_t rows, size_t cols, const struct elem_vtable *elem);
struct _matrix_t *store_create_sparse(size_t rows, size_t cols, const struct elem_vtable *elem);
struct _matrix_t *store_create_upper_triangular(size_t rows, size_t cols, const struct elem_vtable *elem);
const struct store_vtable *store_self_transpose(const struct _matrix_t *A);
const struct store_vtable *store_self_unary(const struct _matrix_t *A);
bool store_true(const struct _matrix_t *A);
void triangular_free(struct _matrix_t *A);
bool upper_triangular_alloc(struct _matrix_t *A);
void upper_triangular_get(const struct _matrix_t *A, size_t i, size_t j, void *out);
bool upper_triangular_is_diagonal(const struct _matrix_t *A);
bool upper_triangular_is_sparse_like(const struct _matrix_t *A);
bool upper_triangular_is_sparse_storage(const struct _matrix_t *A);
void upper_triangular_materialise(struct _matrix_t *A);
size_t upper_triangular_nonzero_count(const struct _matrix_t *A);
void upper_triangular_row_eliminate_from(struct _matrix_t *A, size_t dst_row, size_t src_row, size_t col_start,
                                         const void *factor);
void upper_triangular_set(struct _matrix_t *A, size_t i, size_t j, const void *val);
void upper_triangular_swap_rows(struct _matrix_t *A, size_t r1, size_t r2);
const struct store_vtable *upper_triangular_transpose_store(const struct _matrix_t *A);

#endif
