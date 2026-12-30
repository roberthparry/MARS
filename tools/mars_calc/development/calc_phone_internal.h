/**
 * @file calc_phone_internal.h
 * @brief Private interface between the local phone controller and its HTTP bridge.
 *
 * Only the development phone-server executable consumes this declaration. The desktop calculator and
 * distributed installers do not link the bridge or manage its services.
 */
#if !defined(MARS_CALC_PHONE_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CALC_PHONE_INTERNAL_ACCESS immediately before including calc_phone_internal.h"
#endif
#ifndef MARS_CALC_PHONE_INTERNAL_H
#define MARS_CALC_PHONE_INTERNAL_H

#include <stdint.h>

/**
 * @brief Serve the installed phone viewer and bounded native layout requests on IPv4 loopback.
 * @param directory Borrowed absolute directory containing calc_remote.html and icon.svg; not modified.
 * @param application Borrowed valid GTK application ID whose phone actions receive layout requests.
 * @param port Listener port; zero requests an ephemeral port reported on standard output.
 * @return Zero after normal signal-driven shutdown; non-zero on invalid resources or startup failure.
 * The call owns its listener, cached resources and bus connection until it returns. It is single-threaded
 * and must not run concurrently with another invocation in the same process.
 */
int calc_phone_serve(const char *directory, const char *application, uint16_t port);

#endif
