/**
 * @file checks_marsnum_fixture.c
 * @brief Independent client validating the static and shared mathematical distributions.
 *
 * Compiled twice without libmars, this programme checks exact and multiprecision arithmetic, fixed-precision
 * real and complex operations, numeric input parsing, masks, percentage formatting and basic file I/O. Currency requests
 * fail explicitly in this distribution. Loaded-library checks reject SQLCipher, SQLite and full MARS.
 * An optional library pathname loads full MARS locally, checks shared symbol/precision identity and currency
 * registration, then unloads it and checks that numerical-only formatting is restored. All owning values are released.
 */
#include <dlfcn.h>
#include <link.h>
#include <stdio.h>
#include <string.h>

#include "file-t.h"
#include "format-t.h"
#include "qfloat-t.h"
#include "qcomplex-t.h"
#include "number-t.h"
#include "string-t.h"

static int unexpected_library(struct dl_phdr_info *info, size_t size, void *context)
{
    (void)size;
    (void)context;
    return strstr(info->dlpi_name, "libsqlcipher.so") != NULL || strstr(info->dlpi_name, "libsqlite3.so") != NULL ||
           strstr(info->dlpi_name, "libmars.so") != NULL;
}

static bool file_roundtrip(const string_t *text)
{
    string_t *parent = string_new_with(".");
    file_t *directory = parent ? file_create_temp_directory(parent) : NULL;
    string_t *path = directory ? fmt_string("{directory}/value.txt", FMT(directory, file_path(directory))) : NULL;
    file_t *file = path ? file_new(path) : NULL;
    bool written = text && file && file_write_all_text(file, text);
    string_t *read = written ? file_read_all_text(file) : NULL;
    bool ok = read && !string_compare(read, text);
    if (file)
        ok = file_delete(file) && ok;
    if (directory)
        ok = file_remove_directory(directory) && ok;
    string_free(read);
    file_free(file);
    string_free(path);
    file_free(directory);
    string_free(parent);
    return ok;
}

static bool full_roundtrip(const char *path)
{
    void *full = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!full) {
        fprintf(stderr, "Cannot load full MARS: %s\n", dlerror());
        return false;
    }
    size_t (*get_precision)(void) = dlsym(full, "num_get_default_prec_bits");
    Dl_info owner = {0};
    void *shared_add = dlsym(full, "num_add");
    bool ok = get_precision && get_precision() == 256 && shared_add == dlsym(RTLD_DEFAULT, "num_add") &&
              dladdr(shared_add, &owner) && strstr(owner.dli_fname, "libmarsnum.so.0");
    double amount = 1234.5;
    string_t *currency = fmt_string("{amount:currency_GB}", FMT(amount));
    ok = currency && !strcmp(string_c_str(currency), "£1,234.50") && ok;
    string_free(currency);
    fmt_cache_clear();
    bool closed = dlclose(full) == 0;
    currency = fmt_string("{amount:currency_GB}", FMT(amount));
    ok = closed && !currency && fmt_last_error()->code == FMT_ERROR_TYPE && ok;
    string_free(currency);
    return ok;
}

/* Exercise the same public APIs against either numerical library, optionally loading full MARS afterwards. */
int main(int argc, char **argv)
{
    num_set_default_prec_bits(256);
    number_t third = num_create_from_frac(1, 3), three = num_create_from_long(3);
    number_t exact = num_mul(third, three);
    number_t two = num_create_from_string("2.0"), root = num_sqrt(two), square = num_mul(root, root);
    number_t residual = num_sub(square, two), error = num_abs(residual);
    number_t tolerance = num_create_from_string("1e-70");
    qfloat_t real = qf_mul(qf_sqrt(qf_from_double(4)), QF_HALF);
    qcomplex_t imaginary = qc_make(QF_ZERO, QF_ONE), complex_square = qc_mul(imaginary, imaginary);
    double amount = 1234.5;
    string_t *text = fmt_string("{amount:#,##0.00} {rate:.1percent}", FMT(amount), FMT(rate, 0.355));
    string_t *currency = fmt_string("{amount:currency_GB}", FMT(amount));
    bool currency_rejected = !currency && fmt_last_error()->code == FMT_ERROR_TYPE;
    string_free(currency);
    bool ok = !dl_iterate_phdr(unexpected_library, NULL) &&
              num_eq(exact, NUM_ONE) && num_get_prec_bits(root) == 256 && num_lt(error, tolerance) &&
              qf_eq(real, QF_ONE) && qc_eq(complex_square, qc_make(qf_from_double(-1), QF_ZERO)) &&
              text && !strcmp(string_c_str(text), "1,234.50 35.5%") && file_roundtrip(text) && currency_rejected;
    if (argc == 2)
        ok = full_roundtrip(argv[1]) && ok;
    else if (argc != 1)
        ok = false;
    string_free(text);
    num_destroy(&tolerance);
    num_destroy(&error);
    num_destroy(&residual);
    num_destroy(&square);
    num_destroy(&root);
    num_destroy(&two);
    num_destroy(&exact);
    num_destroy(&three);
    num_destroy(&third);
    if (!ok)
        return 1;
    int bytes = fmt_print("libmarsnum: exact, 256-bit, complex and formatting checks passed\n");
    fmt_cache_clear();
    return bytes < 0;
}
