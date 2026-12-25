/**
 * @file test_random.c
 * @brief Shared linker-wrapped random-source fixtures for numeric and expression tests.
 *
 * Supplies caller-authored bytes during exact sampling regressions and otherwise delegates to the original source.
 * Source-initialisation failure covers libsodium and the native numerical stream without changing global state. The qfloat,
 * qcomplex, number and expression test executables share this helper; every fixture is used sequentially.
 */
#include <stdint.h>
#include <string.h>

#include "number-t.h"
#include "test_random.h"

extern void __real_randombytes_buf(void *buffer, size_t size);
extern int __real_sodium_init(void);
extern num_random_t *__real_num_random_automatic_stream(void);
extern uint64_t __real_num_random_word(num_random_t *random);

static const unsigned char *script;
static size_t script_size;
static size_t script_used;
static bool script_overrun;
static bool fail_initialisation;

/* Borrow a raw stream until the fixture ends. */
void test_random_begin(const void *bytes, size_t size)
{
    script = bytes;
    script_size = size;
    script_used = 0;
    script_overrun = false;
    fail_initialisation = false;
}

/* Make only the wrapped initialisation fail. */
void test_random_fail_init(bool fail)
{
    fail_initialisation = fail;
}

/* Restore live draws and report incomplete fixture coverage as an invalid byte count. */
size_t test_random_end(void)
{
    size_t used = script_overrun ? SIZE_MAX : script_used;
    script = NULL;
    fail_initialisation = false;
    return used;
}

void __wrap_randombytes_buf(void *buffer, size_t size)
{
    if (!script) {
        __real_randombytes_buf(buffer, size);
        return;
    }
    size_t available = script_size - script_used;
    size_t copied = size < available ? size : available;
    memcpy(buffer, script + script_used, copied);
    script_used += copied;
    if (copied < size) {
        memset((unsigned char *)buffer + copied, 0, size - copied);
        script_overrun = true;
    }
}

int __wrap_sodium_init(void)
{
    return fail_initialisation ? -1 : __real_sodium_init();
}

/* Preserve the same source-failure fixture for the native numerical stream. */
num_random_t *__wrap_num_random_automatic_stream(void)
{
    return fail_initialisation ? NULL : __real_num_random_automatic_stream();
}

/* Script full native words while retaining the ordinary generator outside a sequential fixture. */
uint64_t __wrap_num_random_word(num_random_t *random)
{
    if (!script)
        return __real_num_random_word(random);
    uint64_t value;
    __wrap_randombytes_buf(&value, sizeof(value));
    return value;
}
