/**
 * @file number2_display.c
 * @brief Independent value and component presentation policies without extra numerical allocations.
 *
 * Private immutable variants copy the concrete numerical dispatch rows once. A handle can therefore
 * carry an explicit presentation category without altering its 24-byte layout, its numerical payload,
 * shared constants or the canonical arithmetic rows. Real components retain policies independently.
 */
#include <pthread.h>
#include <stdatomic.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_PRIMITIVE_INTERNAL_ACCESS
#include "number2_primitive_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"

typedef struct {
    number2_backend_t backend;
    const number2_backend_t *original;
    num2_display_t display;
} display_backend_t;

static display_backend_t variants[2][NUMBER2_KIND_COUNT + 1];
static pthread_once_t once = PTHREAD_ONCE_INIT;
static atomic_bool ready;
_Atomic(const number2_backend_t *) num2_integral_float_backend;

static const display_backend_t *policy(number2_t value)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    return backend && backend->clone == num2_display_clone ? (const display_backend_t *)backend : NULL;
}

static number2_t canonical(number2_t value)
{
    const display_backend_t *entry = policy(value);
    if (entry) value.storage[2] = (uintptr_t)entry->original;
    return value;
}

/* Observe only metadata; the shared numerical owner is never materialised. */
num2_display_t num2_display_override(number2_t value)
{
    const display_backend_t *entry = policy(value);
    return entry ? entry->display : NUM2_DISPLAY_INHERIT;
}

/* Whole-value policy takes precedence; otherwise each real-only component remains independent. */
num2_display_t num2_display_kind(number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) return NUM2_DISPLAY_INHERIT;
    num2_display_t display = num2_display_override(number);
    if (display) return display;
    if (backend->kind != NUMBER2_COMPLEX)
        return backend->exact ? NUM2_DISPLAY_EXACT : NUM2_DISPLAY_FLOATING;
    return numc_display_kind((const numc_t *)number.storage[0]);
}

/* A real scalar's missing imaginary component is exact zero regardless of its own display policy. */
num2_display_t num2_component_display(number2_t number, bool imaginary)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) return NUM2_DISPLAY_INHERIT;
    if (backend->kind != NUMBER2_COMPLEX && imaginary) return NUM2_DISPLAY_EXACT;
    num2_display_t display = num2_display_override(number);
    if (display) return display;
    if (backend->kind != NUMBER2_COMPLEX)
        return backend->exact ? NUM2_DISPLAY_EXACT : NUM2_DISPLAY_FLOATING;
    return numc_component_display((const numc_t *)number.storage[0], imaginary);
}

/* Clone numerical ownership before restoring the caller's presentation category. */
number2_t num2_display_clone(number2_t value)
{
    const display_backend_t *entry = policy(value);
    return num2_with_display(entry->original->clone(canonical(value)), entry->display);
}

static number2_t sign_copy(number2_t value, number2_sign_mode_t mode)
{
    const display_backend_t *entry = policy(value);
    return num2_with_display(entry->original->with_sign(canonical(value), mode), entry->display);
}

static bool set_long(number2_t *value, long input)
{
    const display_backend_t *entry = policy(*value);
    number2_t alias = canonical(*value);
    if (!entry->original->set_long(&alias, input)) return false;
    *value = num2_with_display(alias, entry->display);
    return true;
}

static bool copy(number2_t *result, const number2_t *value)
{
    const display_backend_t *entry = policy(*value);
    number2_t source = canonical(*value), destination = canonical(*result);
    if (!entry->original->copy(&destination, &source)) return false;
    *result = num2_with_display(destination, entry->display);
    return true;
}

/* Scalar arithmetic carries decimal presentation even when the numerical result stays exact. */
number2_t num2_display_binary(const number2_t *left, const number2_t *right, unsigned operation)
{
    number2_t a = canonical(*left), b = canonical(*right);
    number2_t result = operation == 3 ? num2_div(a, b) :
        num2_primitive_owned(&a, &b, (number2_integer_operation_t)operation);
    bool scalar = num2_is_real(*left) && num2_is_real(*right);
    if (scalar && (num2_component_display(*left, false) == NUM2_DISPLAY_FLOATING ||
                   num2_component_display(*right, false) == NUM2_DISPLAY_FLOATING))
        result = num2_with_display(result, NUM2_DISPLAY_FLOATING);
    return result;
}

static number2_t add(const number2_t *a, const number2_t *b)
{
    return num2_display_binary(a, b, 0);
}

static number2_t subtract(const number2_t *a, const number2_t *b)
{
    return num2_display_binary(a, b, 1);
}

static number2_t multiply(const number2_t *a, const number2_t *b)
{
    return num2_display_binary(a, b, 2);
}

static void initialise(void)
{
    for (unsigned display = 0; display < 2; ++display) {
        for (unsigned kind = NUMBER2_INTEGER; kind <= NUMBER2_KIND_COUNT; ++kind) {
            display_backend_t *entry = &variants[display][kind];
            entry->original = kind == NUMBER2_KIND_COUNT ? num2_float_inline_dispatch() :
                                                          num2_backend_for_kind((number2_kind_t)kind);
            entry->backend = *entry->original;
            entry->display = (num2_display_t)(display + NUM2_DISPLAY_EXACT);
            entry->backend.clone = num2_display_clone;
            entry->backend.with_sign = sign_copy;
            entry->backend.set_long = set_long;
            entry->backend.copy = copy;
            entry->backend.owned_binary[NUMBER2_ADD] = add;
            entry->backend.owned_binary[NUMBER2_SUBTRACT] = subtract;
            entry->backend.owned_binary[NUMBER2_MULTIPLY] = multiply;
        }
    }
    atomic_store_explicit(&num2_integral_float_backend, &variants[0][NUMBER2_FLOAT].backend, memory_order_release);
    atomic_store_explicit(&ready, true, memory_order_release);
}

/* Change the local dispatch tag alone, retaining both numerical bits and their existing lifetime. */
number2_t num2_with_display(number2_t value, num2_display_t display)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (!backend || (display != NUM2_DISPLAY_EXACT && display != NUM2_DISPLAY_FLOATING)) return value;
    value = canonical(value);
    if (backend->kind != NUMBER2_COMPLEX &&
        display == (backend->exact ? NUM2_DISPLAY_EXACT : NUM2_DISPLAY_FLOATING)) return value;
    if (backend->kind == NUMBER2_COMPLEX && display == num2_display_kind(value)) return value;
    pthread_once(&once, initialise);
    unsigned row = !backend->primitive && backend->inline_payload ? NUMBER2_KIND_COUNT : backend->kind;
    value.storage[2] = (uintptr_t)&variants[display - NUM2_DISPLAY_EXACT][row].backend;
    return value;
}

/* Concrete publishers already know both the numerical row and the required integer presentation. */
const number2_backend_t *num2_integral_backend(bool cartesian)
{
    if (!atomic_load_explicit(&ready, memory_order_acquire))
        pthread_once(&once, initialise);
    return &variants[0][cartesian ? NUMBER2_COMPLEX : NUMBER2_FLOAT].backend;
}
