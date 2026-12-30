/**
 * @file texture_pyramid_notify.c
 * @brief Optional, shell-free desktop progress reports for offline photographic preparation.
 *
 * Waits for the short notification child through the public process API and tolerates missing desktop services.
 * Notification lifetime stays separate from image preparation and cannot leave a waiting helper unbounded.
 */
#include "process-t.h"

#define MARS_TEXTURE_PYRAMID_INTERNAL_ACCESS
#include "texture_pyramid.h"

/* Keep optional desktop reporting outside the preparation success/failure path. */
void texture_pyramid_notify(bool enabled, const char *message)
{
    if (!enabled || !message) return;
    const char *args[] = {"notify-send", "--app-name=MARS", "MARS photographic blocks", message, NULL};
    process_options_t options = {.timeout_ms = 5000};
    process_t *child = process_new(args, &options);
    if (child) process_wait(child);
    process_free(child);
}
