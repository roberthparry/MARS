/**
 * @file thread_fixtures.c
 * @brief Shared cancellable start gates for ordinary first-use numerical concurrency fixtures.
 *
 * Mutex/condition coordination preserves simultaneous starts after all created workers arrive.
 * Cancellation opens the gate even for late arrivals, so partial thread creation cannot strand
 * existing workers at a fixed-participant barrier. The caller still owns all numerical work,
 * worker creation and joins. Gate storage is opaque and never enters the numerical archive.
 */
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>

#include "thread_fixture.h"

struct _test_thread_gate_t {
    pthread_mutex_t lock;
    pthread_cond_t changed;
    size_t arrived;
    bool open;
    bool cancelled;
};

/* Initialise one private owner, undoing partial initialisation before reporting failure. */
test_thread_gate_t *test_thread_gate_new(void)
{
    test_thread_gate_t *gate = calloc(1, sizeof(*gate));
    if (!gate)
        return NULL;
    int status = pthread_mutex_init(&gate->lock, NULL);
    if (!status) {
        status = pthread_cond_init(&gate->changed, NULL);
        if (status)
            pthread_mutex_destroy(&gate->lock);
    }
    if (status) {
        free(gate);
        errno = status;
        return NULL;
    }
    return gate;
}

/* Count arrivals before waiting, retaining cancellation for workers which arrive after release. */
int test_thread_gate_wait(test_thread_gate_t *gate)
{
    int status = gate ? pthread_mutex_lock(&gate->lock) : EINVAL;
    if (status) {
        errno = status;
        return -1;
    }
    ++gate->arrived;
    status = pthread_cond_broadcast(&gate->changed);
    while (!status && !gate->open)
        status = pthread_cond_wait(&gate->changed, &gate->lock);
    int result = status ? -1 : gate->cancelled ? 0 : 1;
    int unlocked = pthread_mutex_unlock(&gate->lock);
    if (status || unlocked) {
        errno = status ? status : unlocked;
        return -1;
    }
    return result;
}

/* A cancelled partial cohort never waits for workers which were not created. */
bool test_thread_gate_release(test_thread_gate_t *gate, size_t participants, bool cancel)
{
    int status = gate ? pthread_mutex_lock(&gate->lock) : EINVAL;
    if (status) {
        errno = status;
        return false;
    }
    while (!cancel && !status && gate->arrived < participants)
        status = pthread_cond_wait(&gate->changed, &gate->lock);
    gate->cancelled = cancel || status;
    gate->open = true;
    int broadcast = pthread_cond_broadcast(&gate->changed);
    int unlocked = pthread_mutex_unlock(&gate->lock);
    if (status || broadcast || unlocked) {
        errno = status ? status : broadcast ? broadcast : unlocked;
        return false;
    }
    return true;
}

/* The fixture joins every worker before destroying its now unshared synchronisation objects. */
void test_thread_gate_free(test_thread_gate_t **owner)
{
    if (!owner || !*owner)
        return;
    test_thread_gate_t *gate = *owner;
    pthread_cond_destroy(&gate->changed);
    pthread_mutex_destroy(&gate->lock);
    free(gate);
    *owner = NULL;
}
