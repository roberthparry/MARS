/**
 * @file test_number2_scope.c
 * @brief Stateful temporary ownership, automatic block cleanup and thread isolation regressions.
 *
 * Exercise public scope entry, detachment and cleanup on return/goto. Controlled
 * read-only counters verify bounded record reuse and nested ownership; scratch
 * arena reference counts independently confirm that payload destructors ran.
 * Linker-wrapped allocation injects failures without memory-analysis tools or
 * changes to the numerical allocator. Four threads check independent scopes.
 */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMZ_ARENA_INTERNAL_ACCESS
#include "numz_arena.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"

static _Thread_local size_t checks;
static _Thread_local size_t allocations_left = SIZE_MAX;

void *__real_calloc(size_t count, size_t size);
void *__wrap_calloc(size_t count, size_t size);
void *__real_malloc(size_t size);
void *__wrap_malloc(size_t size);

/* Restrict only this test executable's allocations while a failure fixture is armed. */
void *__wrap_calloc(size_t count, size_t size)
{
    if (allocations_left != SIZE_MAX) {
        if (!allocations_left) {
            errno = ENOMEM;
            return NULL;
        }
        --allocations_left;
    }
    return __real_calloc(count, size);
}

/* Count non-zero-initialising payload allocations under the same failure budget. */
void *__wrap_malloc(size_t size)
{
    if (allocations_left != SIZE_MAX) {
        if (!allocations_left) {
            errno = ENOMEM;
            return NULL;
        }
        --allocations_left;
    }
    return __real_malloc(size);
}

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Scope failure after %zu assertions: %s\n", checks, message);
        exit(1);
    }
}

static num2_scope_view_t inspect(num2_scope_t *scope)
{
    num2_scope_view_t view;
    require(num2_scope_inspect(scope, &view), "inspect lifetime counters");
    return view;
}

static size_t references(number2_arena_t *arena)
{
    numz_arena_view_t view;
    require(numz_arena_inspect(arena, &view), "inspect independent scratch owner references");
    return view.references;
}

static number2_t arena_value(number2_arena_t *arena)
{
    number2_t value = num2_new_with_arena(arena);
    require(num2_is_valid(value), "construct heap-backed arena-associated value");
    return value;
}

static void equal_text(number2_t value, const char *expected)
{
    char *text = num2_to_c_string(value);
    require(text && strcmp(text, expected) == 0, "retained exact numerical value survives scope exit");
    free(text);
}

static void check_inline(void)
{
    require(!num2_scope_is_active(), "initially unscoped");
    num2_scope_leave(NULL);
    num2_scope_t *empty = NULL;
    num2_scope_leave(&empty);
    NUM2_SCOPE(scope);
    require(scope && num2_scope_is_active(), "automatic scope enters immediately");
    allocations_left = 0;
    const char *values[] = {"0", "65535", "-32768", "4294967295", "-2147483648", "18446744073709551615",
                            "-9223372036854775808", "340282366920938463463374607431768211455",
                            "-170141183460469231731687303715884105728"};
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        number2_t value = num2_create_from_string(values[i]), clone = num2_clone(value);
        require(num2_is_valid(value) && num2_eq(value, clone), "inline lifetimes need no tracking allocation");
        require(num2_eq(num2_scope_detach(value), value), "detach preserves primitive bits");
        num2_destroy(&value);
        num2_destroy(&clone);
    }
    allocations_left = SIZE_MAX;
    num2_scope_view_t view = inspect(scope);
    require(!view.owned_values && !view.record_blocks && !view.index_capacity,
            "all primitive types bypass both records and address index");
    number2_t invalid = {0};
    require(!num2_is_valid(num2_scope_detach(invalid)), "invalid detach is harmless");
}

static bool early_return(number2_arena_t *arena)
{
    NUM2_SCOPE(scope);
    require(scope != NULL, "enter early-return scope");
    (void)arena_value(arena);
    (void)arena_value(arena);
    return references(arena) == 3;
}

static void early_goto(number2_arena_t *arena)
{
    {
        NUM2_SCOPE(scope);
        require(scope != NULL, "enter goto scope");
        (void)arena_value(arena);
        goto finished;
    }
finished:
    require(!num2_scope_is_active(), "goto outside block invokes cleanup");
}

static void check_exit_and_nesting(void)
{
    number2_arena_t *arena = num2_arena_new();
    require(arena && early_return(arena), "live temporaries exist before early return");
    require(references(arena) == 1 && !num2_scope_is_active(), "return destroys every remaining payload");
    early_goto(arena);
    require(references(arena) == 1, "goto releases the payload's independent arena reference");
    number2_t ordinary = arena_value(arena);
    num2_scope_t *outer = num2_scope_enter();
    require(outer != NULL, "enter explicit outer scope");
    number2_t parent = arena_value(arena);
    num2_scope_t *inner = num2_scope_enter();
    require(inner != NULL && num2_scope_register(parent), "shallow alias retains its original owner");
    (void)arena_value(arena);
    require(inspect(outer).owned_values == 1 && inspect(inner).owned_values == 1,
            "nested scopes own only their newly allocated payloads");
    errno = 0;
    num2_scope_leave(&outer);
    require(outer && errno == EINVAL && num2_scope_current == inner, "out-of-order release changes nothing");
    num2_destroy(&parent);
    require(inspect(outer).owned_values == 0 && inspect(inner).indexed_values == 1,
            "explicitly destroying an ancestor value removes that ancestor's record");
    num2_scope_leave(&inner);
    require(!inner && num2_scope_is_active() && references(arena) == 2, "inner cleanup leaves older ordinary value");
    num2_scope_leave(&outer);
    require(!outer && !num2_scope_is_active() && references(arena) == 2, "scope entry never adopts older values");
    num2_scope_leave(&outer);
    num2_destroy(&ordinary);
    require(references(arena) == 1 && inspect(NULL).index_capacity == 0, "outermost exit discards tracker storage");
    num2_arena_free(arena);
}

static void check_detach(void)
{
    number2_arena_t *arena = num2_arena_new();
    require(arena != NULL, "create detached ownership fixture");
    number2_t detached = {0}, clone = {0};
    {
        NUM2_SCOPE(outer);
        require(outer != NULL, "enter detachment scope");
        detached = arena_value(arena);
        require(num2_set_long(&detached, 1234567) == 0, "initialise detached fixture");
        {
            NUM2_SCOPE(inner);
            require(inner != NULL, "enter nested detachment scope");
            number2_t alias = detached;
            detached = num2_scope_detach(alias);
            require(inspect(outer).owned_values == 0, "detach through a shallow alias removes one owner");
            clone = num2_scope_detach(num2_clone(detached));
            require(num2_is_valid(clone), "detach an independently allocated clone");
            (void)num2_scope_detach(detached);
            (void)arena_value(arena);
        }
        require(references(arena) == 2 && num2_is_valid(clone),
                "nested cleanup retains detached owners; the independent clone has ordinary scratch policy");
    }
    equal_text(detached, "1234567");
    equal_text(clone, "1234567");
    num2_destroy(&detached);
    num2_destroy(&clone);
    require(references(arena) == 1, "detached values are released explicitly once");
    num2_arena_free(arena);
}

static void check_records(void)
{
    enum { count = 4096 };
    number2_arena_t *arena = num2_arena_new();
    require(arena != NULL, "create record stress fixture");
    NUM2_SCOPE(scope);
    require(scope != NULL, "enter large record scope");
    number2_t values[count];
    for (size_t pass = 0; pass < 3; ++pass) {
        for (size_t i = 0; i < count; ++i)
            values[i] = arena_value(arena);
        num2_scope_view_t full = inspect(scope);
        require(full.owned_values == count && references(arena) == count + 1, "every heap value has exactly one record");
        for (size_t i = 0; i < count; ++i) {
            size_t slot = (i * 2053u) % count;
            require(num2_is_valid(values[slot]), "shuffled live value remains valid");
            num2_destroy(&values[slot]);
            num2_destroy(&values[slot]);
        }
        require(inspect(scope).record_blocks == full.record_blocks && full.record_blocks == count / 128,
                "records are reused across pointer churn rather than accumulating with operation count");
        require(!inspect(scope).indexed_values && references(arena) == 1, "manual releases remove all ownership");
    }
    for (size_t i = 0; i < 20000; ++i) {
        number2_t value = arena_value(arena);
        require(num2_scope_register(value), "duplicate registration does not acquire another owner");
        num2_destroy(&value);
    }
    require(inspect(scope).record_blocks == count / 128, "rolling temporaries reuse peak record storage");
    (void)arena_value(arena);
    num2_scope_leave(&scope);
    require(references(arena) == 1, "mixed explicit and automatic reclamation releases the final owner");
    num2_arena_free(arena);
}

static void check_arithmetic(void)
{
    number2_t retained = {0};
    {
        NUM2_SCOPE(scope);
        require(scope != NULL, "enter arithmetic temporary scope");
        number2_t large = num2_create_from_string("10000000000000000000000000000000000000000");
        number2_t sum = num2_add(large, large), product = num2_mul(sum, sum);
        number2_t root = num2_isqrt(product), quotient = {0}, remainder = {0};
        require(num2_divmod(root, large, &quotient, &remainder) == 0, "division outputs register their heap lifetimes");
        equal_text(quotient, "2");
        equal_text(remainder, "0");
        require(num2_eq(root, sum), "nested arithmetic preserves scoped operands");
        retained = num2_scope_detach(num2_sub(product, large));
        require(num2_is_valid(retained) && inspect(scope).owned_values >= 4,
                "owning arithmetic tracks all heap results and detaches the chosen result");
        num2_destroy(&sum);
        num2_destroy(&remainder);
    }
    require(num2_is_valid(retained) && num2_sign(retained) > 0, "detached arithmetic result remains live");
    num2_destroy(&retained);
}

static void check_native_coercion(void)
{
    NUM2_SCOPE(scope);
    require(scope != NULL, "enter mixed native arithmetic scope");
    number2_t positive = num2_create_from_string("85070591730234615865843651857942052864");
    number2_t negative = num2_create_from_long(-1);
    allocations_left = 0;
    number2_t sum = num2_add(positive, negative), difference = num2_sub(positive, negative);
    number2_t product = num2_mul(positive, negative), gcd = num2_gcd(positive, negative);
    allocations_left = SIZE_MAX;
    equal_text(sum, "85070591730234615865843651857942052863");
    equal_text(difference, "85070591730234615865843651857942052865");
    equal_text(product, "-85070591730234615865843651857942052864");
    equal_text(gcd, "1");
    require(!inspect(scope).record_blocks && !inspect(scope).index_capacity,
            "mixed native coercion never boxes a representable inline result");
    number2_t divisor = num2_create_from_string("-18446744073709551617"), q = {0}, r = {0};
    allocations_left = 0;
    int divided = num2_divmod(positive, divisor, &q, &r);
    allocations_left = SIZE_MAX;
    require(divided == 0 && !inspect(scope).record_blocks,
            "mixed two-word division uses bounded borrowed workspace without heap temporaries");
    equal_text(q, "-4611686018427387903");
    equal_text(r, "13835058055282163713");
    number2_t maximum = num2_create_from_string("340282366920938463463374607431768211455");
    allocations_left = 0;
    number2_t rejected = num2_sub(maximum, negative);
    allocations_left = SIZE_MAX;
    require(!num2_is_valid(rejected) && !inspect(scope).owned_values,
            "genuinely wider results fail cleanly when persistent allocation is unavailable");
    number2_t promoted = num2_sub(maximum, negative);
    equal_text(promoted, "340282366920938463463374607431768211456");
    require(inspect(scope).owned_values == 1, "a genuinely wide result acquires exactly one scoped owner");
    num2_destroy(&positive);
    num2_destroy(&negative);
    num2_destroy(&sum);
    num2_destroy(&difference);
    num2_destroy(&product);
    num2_destroy(&gcd);
    num2_destroy(&maximum);
    num2_destroy(&divisor);
    num2_destroy(&q);
    num2_destroy(&r);
}

static void check_failures(void)
{
    number2_arena_t *arena = num2_arena_new();
    require(arena != NULL, "create allocation failure fixture");
    for (size_t fail = 0; fail < 4; ++fail) {
        num2_scope_t *scope = num2_scope_enter();
        require(scope != NULL, "enter before injecting failure");
        allocations_left = fail;
        number2_t value = num2_new_with_arena(arena);
        allocations_left = SIZE_MAX;
        require(num2_is_valid(value) == (fail >= 3), "payload/index/block failures reject construction transactionally");
        require(inspect(scope).owned_values == (fail >= 3) && references(arena) == 1 + (fail >= 3),
                "failed registration leaves neither an adopted payload nor an arena reference");
        num2_scope_leave(&scope);
        require(references(arena) == 1, "failed construction and scope cleanup balance arena references");
    }
    NUM2_SCOPE(scope);
    require(scope != NULL, "enter failure parent");
    allocations_left = 0;
    num2_scope_t *failed = num2_scope_enter();
    allocations_left = SIZE_MAX;
    require(!failed && num2_scope_current == scope, "failed nested entry preserves its parent");
    number2_t values[128];
    for (size_t i = 0; i < 128; ++i) {
        if (i == 48 || i == 127) {
            allocations_left = 1;
            number2_t rejected = num2_new_with_arena(arena);
            allocations_left = SIZE_MAX;
            if (i == 48) {
                require(!num2_is_valid(rejected) && inspect(scope).owned_values == i,
                        "address-index growth failure preserves all existing records");
            } else {
                num2_destroy(&rejected);
            }
        }
        values[i] = arena_value(arena);
    }
    allocations_left = 1;
    number2_t rejected = num2_new_with_arena(arena);
    allocations_left = SIZE_MAX;
    require(!num2_is_valid(rejected) && inspect(scope).owned_values == 128,
            "record-block growth failure leaves all previous values owned");
    require(references(arena) == 129, "failed block growth releases its newly allocated payload");
    for (size_t i = 0; i < 128; ++i)
        num2_destroy(&values[i]);
    num2_scope_leave(&scope);
    require(references(arena) == 1, "cleanup after injected failures remains balanced");
    num2_arena_free(arena);
}

typedef struct {
    pthread_barrier_t *barrier;
    size_t checks;
} worker_t;

static void *thread_scope(void *context)
{
    worker_t *worker = context;
    number2_arena_t *arena = num2_arena_new();
    require(arena && !num2_scope_is_active(), "worker starts without another thread's scope");
    {
        NUM2_SCOPE(scope);
        require(scope != NULL, "enter worker scope");
        for (size_t i = 0; i < 1000; ++i)
            (void)arena_value(arena);
        int status = pthread_barrier_wait(worker->barrier);
        require(status == 0 || status == PTHREAD_BARRIER_SERIAL_THREAD, "synchronise live independent scopes");
        require(inspect(scope).indexed_values == 1000 && references(arena) == 1001,
                "thread ownership index contains only its own allocations");
    }
    require(references(arena) == 1 && !inspect(NULL).index_capacity, "worker exit releases values and tracker");
    num2_arena_free(arena);
    worker->checks = checks;
    return NULL;
}

static void check_result_allocation_failures(void)
{
    const char *text = "-115792089237316195423570985008687907853269984665640564039457584007913129639935";
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        for (unsigned operation = 0; operation < 7; ++operation) {
            for (size_t budget = 0; budget < 5; ++budget) {
                num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
                require(!scoped || scope, "enter owning-result failure scope");
                number2_t input = num2_create_from_string(text);
                require(num2_is_valid(input), "prepare independent borrowed owning-operation input");
                size_t owners = inspect(scope).owned_values;
                allocations_left = budget;
                number2_t result = operation == 0 ? num2_bit_not(input) :
                                   operation == 1 ? num2_shl(input, 513) :
                                   operation == 2 ? num2_shr(input, 64) :
                                   operation < 5 ? num2_pow_int(input, operation == 3 ? 7 : 257) :
                                                   num2_factorial(operation == 5 ? 35 : 512);
                allocations_left = SIZE_MAX;
                equal_text(input, text);
                if (!num2_is_valid(result))
                    require(inspect(scope).owned_values == owners, "failed result retains no partial owner");
                num2_destroy(&result);
                require(inspect(scope).owned_values == owners, "released result restores scope ownership");
                num2_destroy(&input);
                num2_scope_leave(&scope);
                require(!num2_scope_is_active(), "owning-result failures leave no active scope");
            }
        }
    }
}

static void check_modulus_allocation_failures(void)
{
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        for (unsigned width = 0; width < 2; ++width) {
            for (unsigned sign = 0; sign < 2; ++sign) {
                for (size_t budget = 0; budget < 5; ++budget) {
                    num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
                    require(!scoped || scope, "enter residue failure scope");
                    number2_t one = num2_create_from_long(1), high = num2_shl(one, width ? 17000 : 192);
                    number2_t modulus = num2_add_long(high, 51), factor = num2_shl(one, 257);
                    number2_t product = num2_mul(modulus, factor), positive = num2_add_long(product, 17);
                    number2_t input = sign ? num2_neg(positive) : num2_clone(positive);
                    number2_t expected = sign ? num2_add_long(modulus, -17) : num2_create_from_long(17);
                    require(num2_is_valid(input) && num2_is_valid(expected), "prepare scratch and output fixtures");
                    size_t owners = inspect(scope).owned_values;
                    allocations_left = budget;
                    number2_t result = num2_mod(input, modulus);
                    allocations_left = SIZE_MAX;
                    if (num2_is_valid(result))
                        require(num2_eq(result, expected), "successful residue is exact after a bounded allocation budget");
                    else
                        require(inspect(scope).owned_values == owners, "failed scratch or result retains no owner");
                    num2_destroy(&result);
                    require(inspect(scope).owned_values == owners, "residue release restores all ownership");
                    number2_t restored = sign ? num2_neg(input) : num2_clone(input);
                    require(num2_eq(restored, positive), "residue never changes its borrowed dividend");
                    num2_destroy(&restored);
                    num2_destroy(&expected);
                    num2_destroy(&input);
                    num2_destroy(&positive);
                    num2_destroy(&product);
                    num2_destroy(&factor);
                    num2_destroy(&modulus);
                    num2_destroy(&high);
                    num2_destroy(&one);
                    num2_scope_leave(&scope);
                    require(!num2_scope_is_active(), "residue failure fixtures leave no scope active");
                }
            }
        }
    }
}

static void check_lcm_allocation_failures(void)
{
    static const struct {
        const char *left;
        const char *right;
    } fixtures[] = {
        {"-340282366920938463463374607431768211456", "18446744073709551615"},
        {"340282366920938463463374607431768211455", "340282366920938463463374607431768211454"},
        {"340282366920938463463374607431768211456", "340282366920938463463374607431768211457"},
    };
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        for (size_t fixture = 0; fixture < sizeof(fixtures) / sizeof(*fixtures); ++fixture) {
            for (size_t budget = 0; budget < 5; ++budget) {
                num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
                require(!scoped || scope, "enter LCM allocation-failure scope");
                number2_t a = num2_create_from_string(fixtures[fixture].left);
                number2_t b = num2_create_from_string(fixtures[fixture].right);
                number2_t product = num2_mul(a, b), expected = num2_abs(product);
                require(num2_is_valid(expected), "coprime LCM fixture has a separately owned expected product");
                size_t owners = inspect(scope).owned_values;
                allocations_left = budget;
                number2_t result = num2_lcm(a, b);
                allocations_left = SIZE_MAX;
                if (num2_is_valid(result))
                    require(num2_eq(result, expected), "successful LCM agrees with the independent coprime identity");
                else
                    require(inspect(scope).owned_values == owners, "failed LCM retains no intermediate owner");
                if (!budget)
                    require(!num2_is_valid(result), "wide LCM correctly reports failure of its first allocation");
                num2_destroy(&result);
                require(inspect(scope).owned_values == owners, "LCM destruction restores original ownership");
                equal_text(a, fixtures[fixture].left);
                equal_text(b, fixtures[fixture].right);
                num2_destroy(&expected);
                num2_destroy(&product);
                num2_destroy(&a);
                num2_destroy(&b);
                num2_scope_leave(&scope);
            }
        }
        num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
        require(!scoped || scope, "enter native LCM scope");
        number2_t value = num2_create_from_string("340282366920938463463374607431768211455");
        allocations_left = 0;
        number2_t result = num2_lcm(value, value);
        allocations_left = SIZE_MAX;
        require(num2_is_valid(result) && num2_eq(result, value), "bounded LCM need not allocate a quotient or owner");
        num2_destroy(&result);
        num2_destroy(&value);
        num2_scope_leave(&scope);
    }
}

static void check_gcd_primitive_destinations(void)
{
    const char *small_text = "170141183460469231731687303715884105729";
    const char *large_text = "6295223788037361574072430237487711911973";
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
        require(!scoped || scope, "enter primitive-destination GCD scope");
        number2_t small = num2_create_from_string(small_text), large = num2_create_from_string(large_text);
        number2_t result = num2_create_from_long(17);
        require(num2_is_valid(small) && num2_is_valid(large), "prepare exact values with large = 37 * small");
        size_t owners = inspect(scope).owned_values;
        allocations_left = 0;
        bool ok = num2_gcd_into(&large, &small, &result);
        allocations_left = SIZE_MAX;
        require(ok && num2_eq(result, small), "mixed GCD materialises its primitive result without allocating");
        allocations_left = 0;
        ok = num2_gcd_into(&large, &small, &small);
        allocations_left = SIZE_MAX;
        require(ok, "aliased primitive GCD also needs no temporary owner");
        equal_text(small, small_text);
        equal_text(large, large_text);
        require(inspect(scope).owned_values == owners, "primitive publication introduces no scope record");
        num2_destroy(&result);
        num2_destroy(&small);
        num2_destroy(&large);
        number2_t wide = num2_create_from_string("340282366920938463463374607431768211457");
        large = num2_create_from_string("12590447576074723148144860474975423823909");
        result = num2_create_from_long(17);
        require(num2_is_valid(wide) && num2_is_valid(large), "prepare a GCD whose exact result needs a heap owner");
        owners = inspect(scope).owned_values;
        allocations_left = 0;
        ok = num2_gcd_into(&large, &wide, &result);
        allocations_left = SIZE_MAX;
        require(!ok, "failed wide GCD publication reports allocation failure");
        equal_text(result, "17");
        require(inspect(scope).owned_values == owners, "failed publication preserves existing ownership");
        num2_destroy(&result);
        num2_destroy(&wide);
        num2_destroy(&large);
        num2_scope_leave(&scope);
    }
}

static void check_threads(void)
{
    enum { count = 4 };
    pthread_t threads[count];
    pthread_barrier_t barrier;
    worker_t workers[count];
    require(pthread_barrier_init(&barrier, NULL, count) == 0, "create thread fixture barrier");
    for (size_t i = 0; i < count; ++i) {
        workers[i] = (worker_t){.barrier = &barrier};
        require(pthread_create(&threads[i], NULL, thread_scope, &workers[i]) == 0, "start independent numerical worker");
    }
    for (size_t i = 0; i < count; ++i) {
        require(pthread_join(threads[i], NULL) == 0, "join numerical worker");
        checks += workers[i].checks;
    }
    require(pthread_barrier_destroy(&barrier) == 0, "release fixture barrier");
    require(!num2_scope_is_active() && !inspect(NULL).index_capacity, "workers never alter main-thread ownership");
}

/* Full unsigned magnitudes negate into a heap owner; failed allocation and scope registration must undo ownership. */
static void check_pair_promotion_failures(void)
{
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        bool succeeded = false;
        for (size_t budget = 0; budget < 6; ++budget) {
            num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
            require(!scoped || scope, "enter pair-promotion failure scope");
            number2_t input = num2_create_from_string("340282366920938463463374607431768211455");
            require(num2_is_valid(input) && inspect(scope).owned_values == 0, "pair input stays inline");
            allocations_left = budget;
            number2_t result = num2_neg(input);
            allocations_left = SIZE_MAX;
            if (num2_is_valid(result)) {
                succeeded = true;
                equal_text(result, "-340282366920938463463374607431768211455");
                require(inspect(scope).owned_values == scoped, "one result has precisely one optional scoped owner");
            } else
                require(inspect(scope).owned_values == 0, "failed pair publication leaves no scoped owner");
            require(budget || !num2_is_valid(result), "pair promotion reports failure of its first allocation");
            equal_text(input, "340282366920938463463374607431768211455");
            num2_destroy(&result);
            num2_destroy(&input);
            require(inspect(scope).owned_values == 0, "pair release restores ownership after every failure budget");
            num2_scope_leave(&scope);
            require(!num2_scope_is_active() && !inspect(NULL).index_capacity, "pair fixtures release all scope storage");
        }
        require(succeeded, "pair-promotion failure sweep reaches a successful construction");
    }
}

static void check_bit_edit_allocation_failures(void)
{
    static number2_t (*const operations[])(number2_t, size_t) = {num2_set_bit, num2_clear_bit, num2_clear_bit};
    static const size_t positions[] = {255, 0, 513};
    const char *text = "-115792089237316195423570985008687907853269984665640564039457584007913129639935";
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        for (unsigned negative = 0; negative < 2; ++negative) {
            const char *source = negative ? text : text + 1;
            for (size_t operation = 0; operation < sizeof(positions) / sizeof(*positions); ++operation) {
                for (size_t budget = 0; budget < 5; ++budget) {
                    num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
                    require(!scoped || scope, "enter bit-edit failure scope");
                    number2_t input = num2_create_from_string(source);
                    require(num2_is_valid(input), "prepare borrowed positive or sign-extension bit fixture");
                    size_t owners = inspect(scope).owned_values;
                    allocations_left = budget;
                    number2_t result = operations[operation](input, positions[operation]);
                    allocations_left = SIZE_MAX;
                    if (!budget)
                        require(!num2_is_valid(result), "failed independent bit-edit allocation returns an invalid handle");
                    equal_text(input, source);
                    num2_destroy(&result);
                    require(inspect(scope).owned_values == owners, "bit-edit release or failure restores all ownership");
                    num2_destroy(&input);
                    num2_scope_leave(&scope);
                    require(!num2_scope_is_active(), "bit-edit failures leave no active scope");
                }
            }
        }
    }
}

/* Large borrowed inputs may produce native logical results without allocating a transient owner or scope record. */
static void check_logical_result_compaction(void)
{
    NUM2_SCOPE(scope);
    require(scope != NULL, "enter logical compaction scope");
    uint64_t words[] = {5, 0, 0, 256};
    number2_t left = num2_new(), right = num2_new(), mask = num2_create_from_long(7);
    require(num2_set_words(&left, words, 4, false), "construct wide left logical operand");
    words[0] = 0;
    require(num2_set_words(&right, words, 4, false), "construct wide right logical operand");
    size_t owners = inspect(scope).owned_values;
    allocations_left = 0;
    number2_t difference = num2_bit_xor(left, right), narrow = num2_bit_and(left, mask);
    number2_t zero = num2_bit_xor(left, left), rejected = num2_bit_or(left, right);
    allocations_left = SIZE_MAX;
    equal_text(difference, "5");
    equal_text(narrow, "5");
    equal_text(zero, "0");
    require(!num2_is_valid(rejected), "a genuinely wide logical result reports allocation failure");
    require(inspect(scope).owned_values == owners, "native logical results and failed promotion retain no extra owner");
    num2_destroy(&difference);
    num2_destroy(&narrow);
    num2_destroy(&zero);
    num2_destroy(&left);
    num2_destroy(&right);
    num2_destroy(&mask);
}

static void check_shift_and_complement_owners(void)
{
    number2_t wide = num2_create_from_string("1234567890123456789012345678901234567890123456789012345678901234567890");
    number2_t primitive = num2_create_from_string("18446744073709551615");
    number2_t original = num2_clone(wide);
    require(num2_is_valid(wide) && num2_is_valid(primitive) && num2_is_valid(original),
            "construct immutable owning-shift fixtures outside temporary scopes");
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
        require(!scoped || scope, "enter owning-shift scope");
        allocations_left = 0;
        number2_t rejected[] = {num2_shl(wide, 73), num2_shr(wide, 13), num2_shl(primitive, 73), num2_bit_not(wide)};
        allocations_left = SIZE_MAX;
        for (size_t i = 0; i < sizeof(rejected) / sizeof(*rejected); ++i) {
            require(!num2_is_valid(rejected[i]), "owning shift/complement allocation failure returns an invalid handle");
            num2_destroy(&rejected[i]);
        }
        require(num2_eq(wide, original), "failed owning operations preserve their immutable input");
        if (scoped)
            require(inspect(scope).owned_values == 0, "failed owning callbacks retain no scoped record");
        number2_t results[] = {num2_shl(wide, 73), num2_shr(wide, 13), num2_shl(primitive, 73), num2_bit_not(wide)};
        for (size_t i = 0; i < sizeof(results) / sizeof(*results); ++i)
            require(num2_is_valid(results[i]), "owning callback succeeds with its ordinary lifetime policy");
        if (scoped)
            require(inspect(scope).owned_values == 4, "every new wide shift/complement is tracked exactly once");
        for (size_t i = 0; i < sizeof(results) / sizeof(*results); ++i)
            num2_destroy(&results[i]);
        if (scoped)
            require(inspect(scope).owned_values == 0, "explicit release removes each owning callback record");
        num2_scope_leave(&scope);
    }
    require(num2_eq(wide, original), "successful owning operations preserve their borrowed input");
    num2_destroy(&wide);
    num2_destroy(&primitive);
    num2_destroy(&original);
}

/* Mixed logical construction must fail transactionally, register once, and release owners compacted to primitives. */
static void check_signed_or_allocations(void)
{
    const uint64_t magnitudes[][4] = {{5, 0, 0, 1}, {0, 0, 1, 0}, {5, 0, 0, 0}};
    const size_t counts[] = {4, 3, 1};
    for (size_t fixture = 0; fixture < sizeof(counts) / sizeof(*counts); ++fixture) {
        number2_t input = num2_new_with_arena(NULL), expected = num2_new();
        number2_t mask = fixture == 1 ? num2_create_from_string("340282366920938463463374607431768211455") :
                                      num2_create_from_long(4);
        require(num2_is_valid(input) && num2_is_valid(mask) &&
                num2_set_words(&input, magnitudes[fixture], counts[fixture], true), "prepare signed mixed OR input");
        if (fixture == 0) {
            const uint64_t words[] = {1, 0, 0, 1};
            require(num2_set_words(&expected, words, 4, true), "prepare independent wide OR expectation");
        } else {
            num2_destroy(&expected);
            expected = num2_create_from_long(-1);
        }
        number2_t original = num2_clone(input);
        require(num2_is_valid(original), "preserve independent signed input witness");
        for (unsigned scoped = 0; scoped < 2; ++scoped) {
            for (unsigned reversed = 0; reversed < 2; ++reversed) {
                bool succeeded = false;
                for (size_t budget = 0; budget < 5; ++budget) {
                    num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
                    require(!scoped || scope, "enter signed OR allocation scope");
                    allocations_left = budget;
                    number2_t result = reversed ? num2_bit_or(mask, input) : num2_bit_or(input, mask);
                    size_t remaining = allocations_left;
                    allocations_left = SIZE_MAX;
                    if (num2_is_valid(result)) {
                        succeeded = true;
                        require(num2_eq(result, expected), "signed OR retains its exact independently derived value");
                        require(inspect(scope).owned_values == (scoped && fixture == 0),
                                "signed OR tracks a wide result once and removes a compacted owner");
                    } else
                        require(inspect(scope).owned_values == 0, "failed signed OR publication retains no scoped record");
                    if (!scoped && fixture == 0 && budget == 1)
                        require(num2_is_valid(result) && !remaining, "wide signed OR needs exactly one final allocation");
                    require(num2_eq(input, original), "allocation failure and success preserve the borrowed integer");
                    num2_destroy(&result);
                    require(inspect(scope).owned_values == 0, "signed OR release restores empty scope ownership");
                    num2_scope_leave(&scope);
                }
                require(succeeded, "signed OR allocation sweep reaches a successful result");
            }
        }
        num2_destroy(&input);
        num2_destroy(&mask);
        num2_destroy(&original);
        num2_destroy(&expected);
    }
}

static void check_owned_combination_allocations(void)
{
    const size_t lengths[] = {3, 4, 5, 8, 16, 128};
    number2_t (*const operations[])(number2_t, number2_t) = {num2_add, num2_sub};
    uint64_t a[128], b[128];
    for (size_t i = 0; i < 128; ++i) {
        a[i] = UINT64_MAX;
        b[i] = 1;
    }
    for (size_t length = 0; length < sizeof(lengths) / sizeof(*lengths); ++length) {
        size_t count = lengths[length];
        for (unsigned signs = 0; signs < 4; ++signs) {
            number2_t left = num2_new(), right = num2_new();
            require(num2_set_words(&left, a, count, signs & 1) &&
                    num2_set_words(&right, b, count, signs & 2), "construct wide owning combination inputs");
            number2_t saved_left = num2_clone(left), saved_right = num2_clone(right);
            require(num2_is_valid(saved_left) && num2_is_valid(saved_right), "preserve independent input witnesses");
            for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
                allocations_left = 0;
                number2_t rejected = operations[op](left, right);
                allocations_left = SIZE_MAX;
                require(!num2_is_valid(rejected), "failed final allocation rejects owning arithmetic cleanly");
                allocations_left = 1;
                number2_t result = operations[op](left, right);
                size_t remaining = allocations_left;
                allocations_left = SIZE_MAX;
                require(num2_is_valid(result) && !remaining, "wide addition/subtraction needs exactly one allocation");
                require(num2_eq(left, saved_left) && num2_eq(right, saved_right),
                        "successful and rejected owning arithmetic preserve both inputs");
                num2_destroy(&result);
            }
            num2_destroy(&left);
            num2_destroy(&right);
            num2_destroy(&saved_left);
            num2_destroy(&saved_right);
        }
    }
    uint64_t words[] = {17, UINT64_C(1) << 60};
    number2_t left = num2_new_with_arena(NULL), right = num2_new_with_arena(NULL);
    require(num2_is_valid(left) && num2_is_valid(right) &&
            num2_set_words(&left, words, 2, false) && num2_set_words(&right, words, 2, false),
            "construct bounded heap inputs independently of primitive selection");
    allocations_left = 0;
    number2_t sum = num2_add(left, right), difference = num2_sub(left, right);
    allocations_left = SIZE_MAX;
    require(num2_is_valid(sum) && num2_is_valid(difference), "bounded heap combinations need no persistent owner");
    require(num2_sign(difference) == 0, "bounded heap cancellation stays canonical zero");
    num2_destroy(&left);
    num2_destroy(&right);
    num2_destroy(&sum);
    num2_destroy(&difference);
}

/* Run stateful lifetime checks sequentially, with concurrency limited to the isolation fixture. */
int main(void)
{
    check_inline();
    check_exit_and_nesting();
    check_detach();
    check_records();
    check_arithmetic();
    check_native_coercion();
    check_failures();
    check_result_allocation_failures();
    check_modulus_allocation_failures();
    check_lcm_allocation_failures();
    check_gcd_primitive_destinations();
    check_pair_promotion_failures();
    check_bit_edit_allocation_failures();
    check_threads();
    check_logical_result_compaction();
    check_shift_and_complement_owners();
    check_owned_combination_allocations();
    check_signed_or_allocations();
    printf("PASS: %zu automatic lifetime assertions\n", checks);
    return 0;
}
