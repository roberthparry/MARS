/**
 * @file test_random.c
 * @brief Deterministic public precision, random capture, entropy and ownership regression fixtures.
 *
 * A controlled entropy fixture seeds the existing integer and automatic real streams identically.
 * Exact rational comparisons check every drawn bit, independently of decimal rendering. Explicit
 * fork/thread fixtures exercise automatic reseeding; ordinary allocation failures check transactions
 * and scope detachment. This standalone test links no external numerical reference implementation.
 */
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <sys/wait.h>
#include <unistd.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_RANDOM_INTERNAL_ACCESS
#include "number2_random_internal.h"

static _Atomic size_t assertions;
static _Thread_local const char *context;
static _Thread_local long allocation_budget = -1;
static _Thread_local size_t allocation_requests;
static pthread_mutex_t entropy_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t first_draw;
static _Atomic bool registration_failure;
static unsigned entropy_mode, entropy_calls;
static size_t entropy_offset;

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *pointer, size_t size);
int __real_pthread_atfork(void (*prepare)(void), void (*parent)(void), void (*child)(void));

int __wrap_pthread_atfork(void (*prepare)(void), void (*parent)(void), void (*child)(void))
{
    if (atomic_exchange(&registration_failure, false))
        return ENOMEM;
    return __real_pthread_atfork(prepare, parent, child);
}

static void require(bool condition)
{
    size_t index = atomic_fetch_add(&assertions, 1) + 1;
    if (!condition) {
        fprintf(stderr, "Random/precision failure: %s, assertion=%zu errno=%d\n", context, index, errno);
        exit(1);
    }
}

static bool allocation_allowed(void)
{
    ++allocation_requests;
    if (allocation_budget < 0)
        return true;
    if (!allocation_budget) {
        errno = ENOMEM;
        return false;
    }
    --allocation_budget;
    return true;
}

void *__wrap_malloc(size_t size)
{
    return allocation_allowed() ? __real_malloc(size) : NULL;
}

void *__wrap_calloc(size_t count, size_t size)
{
    return allocation_allowed() ? __real_calloc(count, size) : NULL;
}

void *__wrap_realloc(void *pointer, size_t size)
{
    return allocation_allowed() ? __real_realloc(pointer, size) : NULL;
}

/* The entropy seam supplies SplitMix64(42), matching the public seeded integer-stream fixture. */
ssize_t __wrap_getrandom(void *buffer, size_t count, unsigned flags)
{
    uint64_t state[4], seed = 42;
    for (unsigned i = 0; i < 4; ++i) {
        uint64_t word = (seed += UINT64_C(0x9e3779b97f4a7c15));
        word = (word ^ (word >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
        word = (word ^ (word >> 27)) * UINT64_C(0x94d049bb133111eb);
        state[i] = word ^ (word >> 31);
    }
    pthread_mutex_lock(&entropy_lock);
    unsigned call = entropy_calls++;
    ssize_t result;
    if (flags || !count || count > sizeof(state) - entropy_offset) {
        errno = EINVAL;
        result = -1;
    } else if ((entropy_mode == 1 && !call) || entropy_mode == 2) {
        errno = entropy_mode == 1 ? EINTR : EIO;
        result = -1;
    } else if (entropy_mode == 3)
        result = 0;
    else if (entropy_mode == 5 && !call) {
        memset(buffer, 0, count);
        result = (ssize_t)count;
    } else {
        size_t width = entropy_mode == 4 && count > 3 ? 3 : count;
        memcpy(buffer, (const unsigned char *)state + entropy_offset, width);
        entropy_offset = (entropy_offset + width) % sizeof(state);
        result = (ssize_t)width;
    }
    pthread_mutex_unlock(&entropy_lock);
    return result;
}

static void compare_draw(num2_random_t *reference, size_t precision)
{
    number2_t actual = num2_rand();
    number2_t numerator = num2_random_bits(reference, precision);
    number2_t denominator = num2_pow_int(NUM2_TWO, (int)precision);
    number2_t expected = num2_div(numerator, denominator);
    require(num2_is_valid(actual) && num2_is_valid(expected));
    require(num2_get_prec_bits(actual) == precision && num2_get_default_prec_bits() == precision);
    require(num2_eq(actual, expected) && num2_ge(actual, NUM2_ZERO) && num2_lt(actual, NUM2_ONE));
    num2_destroy(&actual);
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    num2_destroy(&expected);
}

static void compare_normal(num2_random_t *reference, size_t precision)
{
    number2_t actual = num2_rand_norm();
    number2_t expected = num2_float_publish(num2_random_normal(reference, precision));
    require(num2_is_valid(actual) && num2_is_valid(expected));
    require(num2_get_prec_bits(actual) == precision && num2_get_default_prec_bits() == precision);
    require(num2_eq(actual, expected) && num2_is_real(actual));
    num2_destroy(&actual);
    num2_destroy(&expected);
}

static void precision_cases(void)
{
    context = "explicit constructor and every-bit random capture";
    const size_t precisions[] = {1, 2, 7, 24, 53, 58, 64, 79, 106, 127, 128, 129, 256, 1024, 6656, 16384};
    num2_random_t *reference = num2_random_new(42);
    require(reference != NULL);
    for (unsigned i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        size_t precision = precisions[i];
        require(!num2_set_default_prec_bits(37));
        number2_t zero = num2_new_with_prec_bits(precision);
        require(num2_is_valid(zero) && num2_is_zero(zero) && !signbit(num2_to_double(zero)));
        require(num2_get_prec_bits(zero) == precision && num2_get_default_prec_bits() == 37);
        num2_destroy(&zero);
        require(!num2_set_default_prec_bits(precision));
        for (unsigned draw = 0; draw < 8; ++draw)
            compare_draw(reference, precision);
    }
    num2_random_free(reference);
    const size_t invalid[] = {0, SIZE_MAX};
    for (unsigned i = 0; i < 2; ++i) {
        size_t previous = num2_get_default_prec_bits();
        errno = 0;
        number2_t zero = num2_new_with_prec_bits(invalid[i]);
        require(!num2_is_valid(zero) && errno == EINVAL && num2_get_default_prec_bits() == previous);
    }
}

static void *thread_case(void *unused)
{
    (void)unused;
    context = "independent automatically seeded thread stream";
    num2_random_t *reference = num2_random_new(42);
    require(reference != NULL);
    int barrier = pthread_barrier_wait(&first_draw);
    require(!barrier || barrier == PTHREAD_BARRIER_SERIAL_THREAD);
    for (unsigned draw = 0; draw < 12; ++draw)
        if (draw % 2)
            compare_normal(reference, 79);
        else
            compare_draw(reference, 79);
    num2_random_free(reference);
    return NULL;
}

static void thread_cases(void)
{
    context = "thread creation and joining";
    require(!num2_set_default_prec_bits(79));
    require(!pthread_barrier_init(&first_draw, NULL, 4));
    pthread_t threads[4];
    for (unsigned i = 0; i < 4; ++i)
        require(!pthread_create(threads + i, NULL, thread_case, NULL));
    for (unsigned i = 0; i < 4; ++i)
        require(!pthread_join(threads[i], NULL));
    require(!pthread_barrier_destroy(&first_draw));
}

/* A fresh executable has no registered handler or seeded stream, unlike an inherited child. */
static void registration_case(void)
{
    context = "first fork-handler registration failure and immediate retry";
    require(!num2_set_default_prec_bits(79));
    atomic_store(&registration_failure, true);
    errno = 0;
    number2_t failed = num2_rand();
    require(!num2_is_valid(failed) && errno == ENOMEM && !entropy_calls);
    num2_random_t *reference = num2_random_new(42);
    require(reference != NULL);
    compare_draw(reference, 79);
    compare_normal(reference, 79);
    num2_random_free(reference);
}

static void registration_recovery(void)
{
    context = "fresh-process registration recovery";
    pid_t child = fork();
    require(child >= 0);
    if (!child) {
        execl("/proc/self/exe", "test_random", "registration", (char *)NULL);
        _exit(127);
    }
    int status = 0;
    require(waitpid(child, &status, 0) == child && WIFEXITED(status) && !WEXITSTATUS(status));
}

static void entropy_cases(void)
{
    context = "fork reseeding, interrupted/partial entropy and recovery";
    require(!num2_set_default_prec_bits(79));
    for (unsigned mode = 0; mode < 6; ++mode) {
        pid_t child = fork();
        require(child >= 0);
        if (!child) {
            entropy_mode = mode;
            entropy_calls = 0;
            entropy_offset = 0;
            if (mode == 2 || mode == 3) {
                errno = 0;
                number2_t failed = num2_rand_norm();
                require(!num2_is_valid(failed) && errno == EIO);
                entropy_mode = 0;
            }
            num2_random_t *reference = num2_random_new(42);
            require(reference != NULL);
            for (unsigned draw = 0; draw < 4; ++draw)
                if (draw % 2)
                    compare_normal(reference, 79);
                else
                    compare_draw(reference, 79);
            require(entropy_calls >= (mode == 1 || mode == 5 ? 2u : 1u));
            num2_random_free(reference);
            _exit(0);
        }
        int status = 0;
        require(waitpid(child, &status, 0) == child && WIFEXITED(status) && !WEXITSTATUS(status));
    }
}

static void allocation_cases(void)
{
    context = "scoped constructor/random failures, immediate retry and detached ownership";
    const size_t precisions[] = {53, 6656};
    for (unsigned p = 0; p < 2; ++p) {
        size_t precision = precisions[p];
        require(!num2_set_default_prec_bits(precision));
        for (unsigned operation = 0; operation < 3; ++operation) {
            num2_scope_t *scope = num2_scope_enter();
            require(scope != NULL);
            allocation_requests = 0;
            number2_t probe = operation == 2 ? num2_rand_norm() :
                              operation ? num2_rand() : num2_new_with_prec_bits(precision);
            size_t requests = allocation_requests;
            require(num2_is_valid(probe));
            num2_destroy(&probe);
            num2_scope_leave(&scope);
            for (size_t failure = 0; failure <= requests + 1; ++failure) {
                scope = num2_scope_enter();
                require(scope != NULL);
                allocation_requests = 0;
                allocation_budget = (long)failure;
                errno = 0;
                number2_t value = operation == 2 ? num2_rand_norm() :
                                  operation ? num2_rand() : num2_new_with_prec_bits(precision);
                int reported = errno;
                bool injected = allocation_requests > failure;
                allocation_budget = -1;
                require(injected ? !num2_is_valid(value) && reported == ENOMEM : num2_is_valid(value));
                num2_destroy(&value);
                number2_t retry = operation == 2 ? num2_rand_norm() :
                                  operation ? num2_rand() : num2_new_with_prec_bits(precision);
                require(num2_is_valid(retry) && num2_get_prec_bits(retry) == precision);
                retry = num2_scope_detach(retry);
                num2_scope_leave(&scope);
                require(num2_is_valid(retry) && num2_get_default_prec_bits() == precision);
                num2_destroy(&retry);
            }
        }
    }
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "registration")) {
        registration_case();
        return 0;
    }
    if (argc != 1)
        return 2;
    thread_cases();
    precision_cases();
    entropy_cases();
    registration_recovery();
    allocation_cases();
    printf("PASS native random/precision: %zu assertions\n", atomic_load(&assertions));
    return 0;
}
