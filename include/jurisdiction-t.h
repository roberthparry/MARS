/**
 * @file jurisdiction-t.h
 * @brief Jurisdiction-aware holidays, working days and local-time rules.
 *
 * The configured jurisdiction engine combines rule data with datetime_t values to
 * answer public-holiday, observance, weekend and working-day queries. It also
 * provides jurisdiction-specific timezone and daylight-saving information, including
 * dated exceptions represented in the installed catalogue.
 * Read-only visitors enumerate jurisdiction choices, representative locations and
 * towns, retaining stored coordinate precision and explicit default-town markers.
 * A separate visitor exposes the machine's installed calendar origin without substituting a selected jurisdiction.
 * Indexed country presentation metadata supplies catalogue-owned names and offline flag artwork by ISO code.
 * Optional local cultural display codes supply regional/parent flag sequences without changing jurisdiction rules.
 * Immutable Lingua date snapshots reuse catalogue names, grammatical month forms and compiled date order,
 * supporting native datetime interpolation without SQL during repeated rendering or an ICU dependency.
 * Offline monetary profiles supply currency symbols, standard fractional places and native punctuation separately
 * from date language; the formatting module compiles these once for its named currency presentation.
 * Geographic country identification belongs to globe_t; choosing a jurisdiction does not establish a point's country.
 * A geographic adapter opens independent globe_t readers on the same catalogue;
 * river geometry remains separate from calendar policy and shoreline classification.
 *
 * Use this module for business calendars and calculations whose result depends on
 * local rules, rather than calendar arithmetic alone. Results depend on the
 * coverage and currency of the configured database; they do not establish legal
 * requirements independently of that data. Use datetime_t for the underlying
 * date representation and ordinary date calculations.
 */

#ifndef MARS_JURISDICTION_H
#define MARS_JURISDICTION_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "array-t.h"
#include "datetime-t.h"
#include "globe-t.h"

/**
 * @brief Opaque jurisdiction policy engine backed by configured rule data.
 *
 * A @c jurisdiction_t owns the private resources needed to resolve holiday
 * rules, observance shifts, weekend policy, timezone defaults, daylight-saving
 * behaviour, and dated exceptions for a requested jurisdiction.
 */
typedef struct _jurisdiction_t jurisdiction_t;

/** @brief Borrowed immutable monetary presentation metadata, using ASCII decimal digits. */
typedef struct {
    const char *code; /**< ISO currency code; no conversion or exchange rate is implied. */
    const char *symbol; /**< Local symbol, or the ISO code when no symbol is available. */
    const char *pattern; /**< Unicode currency pattern; intended for format adapters, not a MARS mask. */
    const char *decimal; /**< UTF-8 monetary decimal separator. */
    const char *group; /**< UTF-8 monetary grouping separator. */
    const char *minus; /**< Local minus sign, including any direction marks. */
    unsigned digits; /**< Standard fractional places; no cash-rounding increment is applied. */
} jurisdict_currency_t;

/**
 * @brief Resolve an offline monetary presentation by country or subdivision, or the configured jurisdiction.
 * @param engine Borrowed engine, required only when code is NULL or empty; not retained or modified.
 * @param code Optional uppercase ISO country/subdivision code; subdivisions inherit their country by default.
 * @param[out] result Required metadata destination; cleared on failure. All returned strings have static lifetime.
 * @return True for a supported current monetary profile, false for invalid arguments or unavailable metadata.
 * @note Uses pinned Unicode CLDR 49 data as at 29 November 2026, with the first listed current tender selected
 * where several coexist. No network, host locale or ICU dependency is involved. The configured calendar origin
 * supplies the default jurisdiction, independently of its display language. Safe for concurrent explicit-code calls;
 * callers sharing an engine must observe its normal threading rules. No ownership transfers or release is needed.
 */
bool jurisdict_currency_info(jurisdiction_t *engine, const char *code, jurisdict_currency_t *result);

/**
 * @brief Open an owned globe controller borrowing this engine's configured jurisdiction connection.
 * @param jurisdiction Borrowed open engine, which must outlive the returned reader.
 * @return Owned controller to release with globe_close(), or NULL on invalid input or allocation failure.
 * @note Query globe_has_layer() for availability; withdrawn WDBII geometry is never exposed.
 */
globe_t *jurisdict_globe_open(jurisdiction_t *jurisdiction);

/**
 * @brief Read presentation metadata by uppercase ISO country or subdivision code.
 * Subdivisions retain their own name; those without artwork inherit their parent country's flag.
 * Optional cultural display codes return regional metadata independently of jurisdiction membership.
 * GB denotes the United Kingdom, including Northern Ireland, rather than Great Britain alone.
 * Crown Dependencies GG, JE and IM retain their own names and flags independently of GB.
 * Display-only emblem codes such as ZZ-SEA (Offshore) return static database artwork, not a jurisdiction.
 * Their self-contained SVG uses a fifteen-second cycle with 2.5-second cross-fades and five-second holds.
 * Reduced-motion viewers keep the regional frame. Other flags, including constituent-country flags, remain static.
 * Required name and flag outputs receive owned strings, released with string_free. A missing optional
 * flag gives NULL while the country name remains available. False clears both outputs. This does not
 * infer a country from the selected jurisdiction, coordinates or a nearby town.
 */
bool jurisdict_country(jurisdiction_t *jurisdiction, const char *code, string_t **name, string_t **flag_svg);

/** @brief Borrowed geographic place record; its definition is owned by globe-t.h. */
typedef globe_place_t jurisdict_place_t;

/**
 * @brief Visit a jurisdiction choice; return false to stop successfully.
 * @param code Borrowed jurisdiction code, valid during this callback only.
 * @param label Borrowed name, prefixed with the parent name for subdivisions.
 * @param context Caller-owned context passed unchanged.
 * @return True to continue, false to stop.
 */
typedef bool (*jurisdict_choice_visit_fn)(const char *code, const char *label, void *context);

/**
 * @brief Visit a location or town; return false to stop successfully.
 * @param place Borrowed record valid during this callback only.
 * @param context Caller-owned context passed unchanged.
 * @return True to continue, false to stop.
 */
typedef bool (*jurisdict_place_visit_fn)(const jurisdict_place_t *place, void *context);

/**
 * @brief Visit the machine origin saved by calendar setup, independently of selected jurisdictions.
 * @param jurisdiction Open engine using the configured jurisdiction database.
 * @param visitor Callback receiving one borrowed place; its return value is ignored.
 * @param context Caller-owned callback context.
 * @return True when a complete setup origin was visited; false when missing or unreadable.
 */
bool jurisdict_setup_origin(jurisdiction_t *jurisdiction, jurisdict_place_visit_fn visitor, void *context);

/**
 * @brief Enumerate database jurisdiction choices in case-insensitive label order.
 * @param jurisdiction Open engine; enumeration covers the whole database, not just its selected code.
 * @param visitor Required callback; must not close or re-enter this engine.
 * @param context Caller-owned context, optionally NULL.
 * @return True on completion or requested early stop, false on invalid arguments or database failure.
 */
bool jurisdict_each_choice(jurisdiction_t *jurisdiction, jurisdict_choice_visit_fn visitor, void *context);

/**
 * @brief Enumerate database default locations in jurisdiction-code order.
 * @param jurisdiction Open engine; enumeration covers all complete database location records.
 * @param visitor Required callback; must not close or re-enter this engine.
 * @param context Caller-owned context, optionally NULL.
 * @return True on completion or requested early stop, false on invalid arguments or database failure.
 */
bool jurisdict_each_location(jurisdiction_t *jurisdiction, jurisdict_place_visit_fn visitor, void *context);

/**
 * @brief Resolve one catalogue reference position without enumerating or retaining the world catalogue.
 * @param jurisdiction Open catalogue engine; its selected jurisdiction does not restrict this lookup.
 * @param latitude Finite latitude in degrees, within [-90, 90].
 * @param longitude Finite longitude in degrees, within [-180, 180].
 * @param visitor Required callback, called at most once with a borrowed record valid only during the call.
 * @param context Caller-owned context passed unchanged; may be NULL. The visitor must not re-enter this engine.
 * @return True when the query succeeds, including an absent position; false on invalid input or database failure.
 *
 * Positions must match within half a millionth of a degree on each axis. This recovers a rounded reference
 * coordinate, not a nearby town or administrative owner. Indexed town latitude restricts candidates before
 * longitude matching. Towns take precedence over representative jurisdiction locations; duplicate towns
 * resolve by jurisdiction code and database ID. The visitor's return value is ignored. No record is retained.
 */
bool jurisdict_place_at(jurisdiction_t *jurisdiction, double latitude, double longitude,
                       jurisdict_place_visit_fn visitor, void *context);

/**
 * @brief Enumerate database towns by jurisdiction, default first, then case-insensitive name.
 * @param jurisdiction Open engine; enumeration covers all complete database town records.
 * @param visitor Required callback; must not close or re-enter this engine.
 * @param context Caller-owned context, optionally NULL.
 * @return True on completion or requested early stop, false on invalid arguments or database failure.
 */
bool jurisdict_each_town(jurisdiction_t *jurisdiction, jurisdict_place_visit_fn visitor, void *context);

/**
 * @brief Visit an indexed batch of towns in ascending database-ID order.
 * @param jurisdiction Open catalogue engine.
 * @param after_id Last ID from the previous batch, or zero initially.
 * @param limit Maximum rows, from 1 to 1024.
 * @param visitor Borrowed-record callback; false stops this batch early.
 * @param context Caller-owned callback context.
 * @param next_id Last visited ID, or zero for an empty batch. Continue until zero.
 * @return True on success. Cursors are valid only while the installed database is unchanged.
 */
bool jurisdict_each_town_batch(jurisdiction_t *jurisdiction, int64_t after_id, size_t limit,
                               jurisdict_place_visit_fn visitor, void *context, int64_t *next_id);

/**
 * @brief Enumerate one jurisdiction's towns in bounded, indexed ID pages.
 *
 * The code must be non-empty; parent and child jurisdictions are not included implicitly.
 * Cursor, limit and borrowed callback semantics follow jurisdict_each_town_batch().
 */
bool jurisdict_each_town_jurisdiction_batch(jurisdiction_t *jurisdiction, const char *code, int64_t after_id, size_t limit,
                                            jurisdict_place_visit_fn visitor, void *context, int64_t *next_id);

/**
 * @brief Enumerate one country's towns across national and direct subdivision memberships.
 * @param jurisdiction Borrowed open catalogue engine; its selected jurisdiction does not restrict the query.
 * @param code Required country code comprising two uppercase ASCII letters; not retained.
 * @param after_id Zero initially, then the last ID returned by the previous page.
 * @param limit Maximum visited records, from 1 to 1024.
 * @param visitor Required borrowed-record callback; false stops successfully. Must not close or re-enter the engine.
 * @param context Caller-owned callback state, optionally NULL; not retained.
 * @param[out] next_id Required output receiving the last visited ID, or zero for an empty or invalid page.
 * @return True on completion or visitor stop; false on invalid arguments, unavailable storage or query failure.
 * @note Each place retains its original jurisdiction, time zone and default marker. Fields live only during the
 * callback and require no release. Continue until next_id is zero; cursors require an unchanged database.
 */
bool jurisdict_each_town_country_batch(jurisdiction_t *jurisdiction, const char *code, int64_t after_id, size_t limit,
                                      jurisdict_place_visit_fn visitor, void *context, int64_t *next_id);

/**
 * @brief Find town references by town, country, region or named-place alias without loading the whole catalogue.
 * @param jurisdiction Borrowed open catalogue engine; its selected jurisdiction does not restrict the search.
 * @param text Borrowed literal UTF-8 place name or phrase, with at least two characters after trimming and at most
 * 256 bytes. Case and accents are ignored; the final word accepts a prefix. FTS operators are treated as text.
 * @param limit Maximum returned places, from 1 to 64.
 * @param visitor Required callback; false stops successfully. Must not close or re-enter this engine.
 * @param context Caller-owned callback state, optionally NULL; not retained.
 * @return True on completion, including no matches, or visitor stop; false on invalid arguments or query failure.
 * @note Requires the managed Unicode town and area indexes. Missing indexes fail without a full catalogue scan.
 * A matching country or region contributes its default town, or first indexed local town when no default exists,
 * including direct subdivision towns for a country without national town records.
 * Exact country names precede same-named subdivisions; both precede same-named towns. Exact town and place
 * names precede prefix-only matches. An area without catalogue towns uses its recorded default location, with elevation zero when
 * no surveyed height is recorded; it does not create a town. An area without either reference has no result.
 * A named-place alias retains the original town record and supplies matched_name for optional display.
 * A recorded qualified alias beginning with the town name and a comma also supplies matched_name when the
 * ordinary town name matches, allowing namesake places to keep their catalogue-owned locality labels.
 * Only 256 ranked candidates reach duplicate elimination. Identical names and coordinates within one country
 * prefer the regional record; distinct places retain their identity. Borrowed fields live only during the callback;
 * no ownership transfers. Names, elevations, time zones and regional rule memberships remain unchanged.
 */
bool jurisdict_search_towns(jurisdiction_t *jurisdiction, const string_t *text, size_t limit,
                            jurisdict_place_visit_fn visitor, void *context);

/**
 * @brief Enumerate an ascending-ID town page within five degrees of a centre on both axes.
 * Latitude must be finite and within [-90,90], longitude within [-180,180]. Longitude
 * wraps at the date line. This is a rectangular priority window, not a distance ranking.
 * Limit, borrowed callback records and next_id follow jurisdict_each_town_batch().
 * Keep the centre unchanged while paging; restart at ID zero for another centre.
 * Packaged databases index numeric latitude; older databases remain readable.
 */
bool jurisdict_each_town_near_batch(jurisdiction_t *jurisdiction, double latitude, double longitude,
                                    int64_t after_id, size_t limit, jurisdict_place_visit_fn visitor,
                                    void *context, int64_t *next_id);

/**
 * @brief One holiday occurrence.
 *
 * When values of this type are yielded to @c jurisdict_visit_fn, the date
 * handle and string pointers are borrowed and remain valid only for the
 * duration of the callback.
 *
 * When values of this type are returned from
 * @c jurisdict_holidays_between() inside an @c array_t, each element owns
 * its own date and text storage. Destroy the returned array with
 * @c array_destroy() when you are finished with it.
 */
typedef struct _holiday_event_t {
    int holiday_id;
    int rule_id;
    int event_year;
    const datetime_t *holiday_date;
    const char *holiday_name;
    const char *holiday_class;
    bool derived_from_observance;
} holiday_event_t;

/**
 * @brief Visitor callback used when enumerating holiday occurrences.
 *
 * Return @c true to continue enumeration, or @c false to stop early without
 * treating the walk as an error.
 *
 * @param event borrowed event view for the current holiday occurrence.
 * @param ctx caller-supplied context pointer passed through unchanged.
 * @return @c true to continue, @c false to stop iteration early.
 */
typedef bool (*jurisdict_visit_fn)(const holiday_event_t *event, void *ctx);

/**
 * @brief Open a jurisdiction engine over the configured rule source.
 *
 * The engine resolves its own configured backing store and owns all resources
 * needed for jurisdiction-aware calendar lookups.
 *
 * @param jurisdiction_code jurisdiction code such as @c GB-ENG, @c ZA, or
 *        @c NL, or @c NULL to use the machine default jurisdiction.
 *
 * When @p jurisdiction_code is @c NULL or empty, the engine assumes a default
 * jurisdiction derived from the local machine configuration, with @c GB mapped
 * to @c GB-ENG. If no usable default can be derived, @c GB-ENG is used as the
 * final fallback.
 *
 * An empty or absent configured database key selects plaintext SQLite. A non-empty key selects encrypted
 * storage and never falls back to plaintext after failure. Existing files are not converted when opening.
 * @return newly allocated jurisdiction engine, or @c NULL on allocation or database-open failure.
 */
jurisdiction_t *jurisdict_open(const char *jurisdiction_code);

/** @brief Owned, immutable snapshot of a jurisdiction catalogue's Lingua date presentation. */
typedef struct _jurisdict_date_locale_t jurisdict_date_locale_t;

/**
 * @brief Load a Lingua date presentation once for repeated native rendering.
 * @param jurisdiction Borrowed open engine; serialise this load with its other operations.
 * @param locale Exact catalogue locale, such as fr_FR, es_ES or cy_GB; NULL or empty selects the installed
 * Lingua setting and then the configured jurisdiction's territory default. Host language variables do not
 * override an installed Lingua choice.
 * @return Owned immutable snapshot, or NULL for missing catalogue data, invalid input or allocation failure.
 * Inspect jurisdict_last_error() on failure. Release with jurisdict_date_locale_free(). The snapshot owns its
 * names and compiled date parts, survives closing the engine, and can be shared by rendering threads.
 */
jurisdict_date_locale_t *jurisdict_date_locale_load(jurisdiction_t *jurisdiction, const char *locale);

/**
 * @brief Release an immutable Lingua presentation snapshot.
 * @param locale Owned snapshot, or NULL; no rendering operation may still use it.
 */
void jurisdict_date_locale_free(jurisdict_date_locale_t *locale);

/**
 * @brief Clear this thread's bounded datetime interpolation locale cache after changing configuration.
 * No formatting operation may be active on the calling thread. Other threads keep their own snapshots;
 * each must clear them separately when required. Does not release explicitly loaded snapshots or access a database.
 */
void jurisdict_date_locale_cache_clear(void);

/**
 * @brief Render a Lingua calendar date without database access or reparsing a format.
 * @param locale Borrowed immutable snapshot.
 * @param date Borrowed civil datetime; synchronise shared lazy datetime caches externally.
 * @return Owned date text, or NULL for invalid input or allocation failure; release with string_free().
 * Uses the catalogue's wording and date order, British English ordinal policy, French first-day suffix,
 * Arabic civil Islamic dates and digits, or fixed Hebrew dates as appropriate. Time of day is omitted.
 */
string_t *jurisdict_date_locale_text(const jurisdict_date_locale_t *locale, const datetime_t *date);

/**
 * @brief Destroy a jurisdiction engine.
 *
 * This releases the engine's private resources.
 *
 * @param jurisdiction jurisdiction engine to destroy, or @c NULL.
 */
void jurisdict_close(jurisdiction_t *jurisdiction);

/**
 * @brief Return the last error message recorded by the jurisdiction engine.
 *
 * The returned pointer is borrowed from the engine and remains valid until the
 * next jurisdiction API call on the same engine or until jurisdict_close().
 *
 * @param jurisdiction jurisdiction engine to query.
 * @return borrowed error string, or @c NULL when unavailable.
 */
const char *jurisdict_last_error(const jurisdiction_t *jurisdiction);

/**
 * @brief Return a representative default location for this jurisdiction.
 *
 * The returned latitude and longitude are intended as a practical observation
 * point for UI defaults, typically a national or subdivision capital.
 *
 * @param jurisdiction open jurisdiction engine.
 * @param latitude output latitude pointer.
 * @param longitude output longitude pointer.
 * @return @c true when a default location is available, otherwise @c false.
 */
bool jurisdict_default_location(jurisdiction_t *jurisdiction, double *latitude, double *longitude);

/**
 * @brief Return the jurisdiction-local GMT offset for a date.
 *
 * This resolves the representative timezone configured for the jurisdiction
 * and returns the local GMT offset, including daylight saving when applicable,
 * for the supplied date.
 *
 * @param jurisdiction open jurisdiction engine.
 * @param date date to evaluate.
 * @param offset_hours output offset pointer, in hours east of GMT.
 * @return @c true when the offset is available, otherwise @c false.
 */
bool jurisdict_default_gmt_offset(jurisdiction_t *jurisdiction, const datetime_t *date, double *offset_hours);

/**
 * @brief Return the daylight-saving transition moments for a jurisdiction year.
 *
 * When the jurisdiction observes daylight saving in the requested year,
 * @p clocks_forward and/or @p clocks_back receive newly allocated
 * @c datetime_t values naming the local date and time at which the offset
 * changes.
 * The caller owns any returned dates and must destroy them with
 * @c datetime_dealloc().
 *
 * Jurisdictions without daylight saving return @c true with both outputs left
 * as @c NULL.
 *
 * @param jurisdiction open jurisdiction engine.
 * @param year calendar year to inspect.
 * @param clocks_forward optional output for the local moment clocks move
 *        forward.
 * @param clocks_back optional output for the local moment clocks move back.
 * @return @c true when the query succeeds, otherwise @c false.
 */
bool jurisdict_dst_transition_datetimes(jurisdiction_t *jurisdiction, int year, datetime_t **clocks_forward,
                                        datetime_t **clocks_back);

/**
 * @brief Return daylight-saving transition moments together with offset change.
 *
 * This is the detailed counterpart to
 * @c jurisdict_dst_transition_datetimes(). When a transition exists, the
 * returned moment describes when the change occurs in local civil time, while
 * the paired offset outputs describe the GMT offset immediately before and
 * immediately after the change.
 *
 * @param jurisdiction open jurisdiction engine.
 * @param year calendar year to inspect.
 * @param clocks_forward optional output for the local moment clocks move
 *        forward.
 * @param forward_from_offset_hours optional output for the GMT offset before
 *        the forward transition.
 * @param forward_to_offset_hours optional output for the GMT offset after the
 *        forward transition.
 * @param clocks_back optional output for the local moment clocks move back.
 * @param back_from_offset_hours optional output for the GMT offset before the
 *        backward transition.
 * @param back_to_offset_hours optional output for the GMT offset after the
 *        backward transition.
 * @return @c true when the query succeeds, otherwise @c false.
 */
bool jurisdict_dst_transition_details(jurisdiction_t *jurisdiction, int year, datetime_t **clocks_forward,
                                      double *forward_from_offset_hours, double *forward_to_offset_hours,
                                      datetime_t **clocks_back, double *back_from_offset_hours,
                                      double *back_to_offset_hours);

/**
 * @brief Return all holidays in the inclusive range [@p start, @p end].
 *
 * The returned array contains @c holiday_event_t values and owns all event
 * storage. Destroy the array with @c array_destroy() when finished.
 *
 * @param jurisdiction open jurisdiction engine.
 * @param start inclusive start date.
 * @param end inclusive end date.
 * @return newly allocated array of @c holiday_event_t values, or @c NULL on
 *         failure.
 */
array_t *jurisdict_holidays_between(jurisdiction_t *jurisdiction, const datetime_t *start, const datetime_t *end);

/**
 * @brief Return whether @p date falls on a weekend in this jurisdiction.
 *
 * @param jurisdiction open jurisdiction engine.
 * @param date date to test.
 * @return @c true when @p date is a weekend day, otherwise @c false.
 */
bool jurisdict_is_weekend(jurisdiction_t *jurisdiction, const datetime_t *date);

/**
 * @brief Return whether @p date is a national holiday in this jurisdiction.
 *
 * @param jurisdiction open jurisdiction engine.
 * @param date date to test.
 * @return @c true when @p date is a national holiday, otherwise @c false.
 */
bool jurisdict_is_national_holiday(jurisdiction_t *jurisdiction, const datetime_t *date);

/**
 * @brief Count working days in the inclusive range [@p start, @p end].
 *
 * A working day is any date in the range that is neither a weekend nor a
 * holiday in this jurisdiction.
 *
 * @param jurisdiction open jurisdiction engine.
 * @param start inclusive start date.
 * @param end inclusive end date.
 * @return number of working days, or -1 on failure.
 */
long jurisdict_working_days_between(jurisdiction_t *jurisdiction, const datetime_t *start, const datetime_t *end);

/**
 * @brief Enumerate holidays in the inclusive range [@p start, @p end].
 *
 * @param jurisdiction open jurisdiction engine.
 * @param start inclusive start date.
 * @param end inclusive end date.
 * @param visitor callback invoked once per holiday occurrence in ascending date
 *        order.
 * @param ctx caller-owned context pointer passed to @p visitor.
 * @return @c true on success, or @c false if rule loading/evaluation failed.
 */
bool jurisdict_each_holiday_between(jurisdiction_t *jurisdiction, const datetime_t *start, const datetime_t *end,
                                    jurisdict_visit_fn visitor, void *ctx);

/**
 * @brief Serialise a jurisdiction engine into a SQLite-ready payload.
 *
 * The payload stores the active jurisdiction code, not the private database
 * handle or cached rule state. On success, the caller owns @p out_type,
 * @p out_encoding, and @p out_data and must release them with
 * @c string_free() and @c free().
 *
 * @param jurisdiction Jurisdiction engine to serialise.
 * @param out_type Receives a newly allocated type label.
 * @param out_encoding Receives a newly allocated encoding label.
 * @param out_data Receives a newly allocated payload buffer.
 * @param out_len Receives the payload length in bytes.
 * @return @c true on success, otherwise @c false.
 */
bool jurisdict_serialize(const jurisdiction_t *jurisdiction, string_t **out_type, string_t **out_encoding,
                         void **out_data, size_t *out_len);

/**
 * @brief Reconstruct a jurisdiction engine from a serialised payload.
 *
 * @param data Serialised payload bytes.
 * @param len Payload length in bytes.
 * @param type Stored type label.
 * @param encoding Stored encoding label.
 * @return Newly allocated jurisdiction engine on success, otherwise @c NULL.
 */
jurisdiction_t *jurisdict_deserialise(const void *data, size_t len, const string_t *type, const string_t *encoding);

#endif /* MARS_JURISDICTION_H */
