# MARS Lab

The screenshots in this guide were refreshed on 22 November 2026 after the
calculations, plots, flags and layout finished loading. The walkthroughs use the
Earth theme at 100% browser zoom. Desktop worksheets are uncropped, full-page
captures from a 1900-pixel-wide browser window. History captures show the complete
desktop viewport (1900 × 1080), phone portrait viewport (390 × 844) and phone
landscape viewport (844 × 390), with no cropping. The skin gallery retains each
named theme.
Datetime and Almanac retain the example date of 12 November 2026; the Almanac
capture also records its GMT time. Open an image to inspect it at its original resolution.

Startup restores the saved worksheet before revealing mode-specific controls or
starting the initial evaluation. A neutral, dark startup shell is shown meanwhile;
Expression is not painted or evaluated as an intermediate mode when Almanac,
Datetime or another mode was last used. The existing native restoration policy
continues to resolve persisted state and browser-local recovery. Startup failures
reveal the error rather than leaving the worksheet hidden.
Offline history-cache opens and transactions have a two-second deadline. If browser
storage stalls, startup continues with server history; existing recovery records
are retained. Late open callbacks close their connection, and stalled transactions
are aborted so they cannot install delayed recovery state.
Once saved controls are restored, camera restoration and town loading proceed
independently of the initial calculation, including weather and eclipse work.
The globe also retains its camera orientation and zoom in browser-local storage,
independently of the restored observer fields. Native camera validation runs before the
first globe frame; invalid records fall back to observer centring. Startup town
hydration does not recenter a restored camera. `lab_globe_saved_camera()` validates
the saved quaternion and zoom without changing a deliberate pan away from the
observer. Exit snapshots preserve that displayed view even while location fields
are changing; Back/Forward navigation validates destination visibility separately.
Both calendar modes retain a saved
town whose coordinates match the observer while catalogue pages load. Its official
metadata replaces the temporary menu entry when available. A newly resolved town
name refreshes the active worksheet without adding a history entry.
Writes are debounced during gestures and flushed when hiding or leaving the page,
so reopening does not reset the zoom. This camera record is separate from the
worksheet's Back/Forward history and does not change the selected observer.
Native restoration establishes mode ownership before processing saved editors;
inactive editor text is retained without metadata requests or canonicalisation
evaluations. Its usual preparation occurs when that mode is selected.
Integrator reference inspection uses a small native computation budget. If parsing
would trigger expensive mathematics, such as factorising a difficult integer,
the form retains all rows conservatively rather than delaying worksheet restoration.
Full evaluation runs separately with its usual calculation limits.

The HTTP listener starts without opening the astronomical catalogue or preparing
the global shoreline. A separate, supervised native process prepares geometry on
demand and owns the single resident shoreline cache. Each HTTP worker has a
private, bounded anonymous socket channel to that owner; geometry is no longer
decoded independently in every HTTP worker. Cold regional views stream indexed
candidate rings without preparing the global cache. Wide views still pay that
preparation cost; page and non-globe requests remain independent.
Regional selection excludes rings wholly east or west of the requested window
and reuses each compressed database page across adjacent chunks. Transport cells
span at most thirty degrees, reducing repeated continental reads while retaining
native edge subdivision and hemisphere clipping.
Shoreline replies use the Protobuf `BYTES` value kind (6), with its payload in
field 7. Coordinates are not decimal strings: the `MSH1` payload contains
17-byte records, each with a command byte and two little-endian IEEE binary64
coordinates. Command 0 closes a ring (zero coordinate bytes), 16 continues it,
and 1–4 starts a nesting level, optionally ORed with 8 for Antarctic ice.
The projection worker's WASM encodes the bounds request and owns response storage
through the [HTTP module's asynchronous receiver](http.md#asynchronous-host-response-reception).
The shoreline decoder requires a successful `ok` value and binary `vectors`, but skips unrelated
response metadata, including the shared server's `presentation` member. Metadata order does not matter;
missing, duplicated or invalid required members still reject the response without replacing accepted geometry.
Worker-side Fetch supplies networking and copies opaque chunks straight into
reserved native memory. WASM decodes the completed Protobuf directly there,
validates structure, finite coordinates, bounds and nesting, then atomically
publishes geometry. The page and generic codec worker never receive the shoreline
response or construct geometry objects. Projection can continue while Fetch awaits
more bytes; tokens and geometry revisions reject cancelled or stale work.
The strict shoreline reply schema requires only `ok: true` and binary `vectors`.
The native transport tree reserves the single-member `$lab_binary` wrapper for
opaque bytes; the general browser codec represents those as `Uint8Array`, but
the live shoreline receiver bypasses that host-value conversion. Text fixtures remain accepted by
the projector, but the server no longer emits decimal shoreline coordinates.
SVG path output still uses text because the browser SVG renderer requires it.
Natural Earth is the only globe display style; the coarse whole-world map preview
is never requested or displayed. Vector loading starts at zoom four,
before the close-view handoff at zoom eight. Sharper photographic imagery remains
available when reopening directly at close zoom. Photography stays world-anchored
at every zoom; a local land/water palette corrects only pixels that disagree with
the detailed shoreline, rather than flattening the entire view.
The photographic catalogue combines NASA's 86400 × 43200 global source mosaic with
5,358 regional Sentinel-2 photographs. Regional coverage includes the British Isles,
France, Denmark, Netherlands, Iberia and its Atlantic islands, Italy, Greece, Cyprus,
Finland, Sweden, Norway, Iceland, selected Australian areas, New Zealand, Cape
Peninsula, the Nile Delta, Suez Canal and selected Nile Valley areas. Other covered
islands and source resolutions are listed in the [globe guide](globe.md#photographic-textures).
These are historical reference photographs, not live observations.
PNG photographs, their complete provenance manifest and prepared source-block
pyramids are stored in `globe.db`. Indexed geographic queries select visible
coverage; native WASM planning chooses blocks at the required resolution. Bounded
decoded-image and GPU caches reuse completed work while neighbouring cells load.
Existing river, shoreline and water colouring remain in use.
Photographic surface requests include a margin around the visible area and start
during dragging, before the current coverage runs out. A pending tile continues
loading while it still covers the view. Failed loads retry automatically with
delays increasing from one to eight seconds; existing imagery remains visible.
Calendar calculations also retry connection failures without replacing the last
worksheet with an error card. A reconnecting status identifies the retained result
as the previous worksheet. Changing the selection cancels the obsolete retry.
The initial globe overview also retries a failed image load, rather than leaving
the blue placeholder indefinitely. Image loading and decoding have a ten-second
deadline; three delayed retries are allowed. Reconnecting or returning to the app
resumes a missing overview, and closing the page cancels its pending image work.
Areas outside regional coverage retain NASA imagery. `make release` installs changed
catalogue content while preserving the installed geographic and river data; an
unchanged prepared catalogue does not require a fresh import.
Drag samples predict up to 400 ms ahead with a bounded quarter-viewport lead;
native coverage checks keep the current view inside each prefetched region.
Natural Earth retains covered portions of the previous detailed frame while the
next region loads. Outside its geographic and image bounds, the original photograph
remains visible. Corrections fade near the retained image edge and over 350 milliseconds
when detail first arrives, avoiding an abrupt rectangular handoff.
The photographic globe remains opaque while a coastline mask is being rebuilt;
the retained flat SVG never replaces it during travel. Cached regional photographs
and river coverage share a feathered boundary against the underlying NASA imagery.
The launcher uses `lab_surface_service_start` before forking HTTP workers and
`lab_surface_service_select` to retain each worker's channel. Shoreline requests
use `lab_surface_service_request`; failed channels report service unavailability
rather than silently constructing another world cache. All children are reaped
on shutdown. Direct adapter tests can run without starting the service.

Globe rotation never changes the photographic style when the camera crosses a polar
latitude. The deep-zoom threshold selects detailed geometry without changing style.
Natural Earth keeps the locally sampled photographic land and water colours at
close zoom. An overscanned, display-resolution coverage mask is drawn directly
from binary native projection buffers using `src/webgl`, not decoded from SVG
or sampled from the coarse world shoreline texture. The GPU
uses that mask to shade land and water independently without colouring mapped
channels as land. Its camera transform follows the retained SVG during motion;
the mask is rebuilt only with a new exact SVG projection, not on every drag frame.
The mask is capped at 2048 pixels per side; it is a compositing aid, not a change
to the stored coastline or a claim of fully vector terrain imagery.
Shoreline admission and projection run in a dedicated worker
using the native WASM implementation, with one operation in flight and stale camera
results discarded. The main thread retains coverage metadata, not the shoreline
geographic vertices. Binary projected GPU buffers are transferred for submission;
the browser does not interpret or reformat their coordinates. Workers are terminated
when leaving the page outside the back-forward cache. Coverage textures are double-buffered,
and marslib's native renderer owns the vertex buffers, shader program, uniform
locations and texture publication. Its browser bridge retains direct-indexed opaque
objects and forwards API calls; it does not decide resource lifetimes or stencil passes.
The globe's GLSL sources are native-owned and compiled once per context.
`data-shore-project-ms` measures worker projection and transfer-buffer preparation;
`data-mask-submit-ms` measures CPU-side GPU mask submission, not completed GPU time.
The single native surface service also retains its configured plaintext or encrypted database connection
through `globe_reader_t`, checking configuration and database/WAL metadata before reuse.
Each configured reader has an on-demand 8 MiB SQLite main page-cache allowance and
512 KiB for temporary tables. Image routes retain a reader per server worker, so
these allowances apply per active connection, separately from decoded-image and GPU caches.

Native shoreline selection already omits unrelated rings and uses four cached
display resolutions, selecting a coarser one as the geographic tolerance grows.
Clipping also drops consecutive points below that tolerance. These display-only
reductions avoid drawing every source vertex when zoomed out; the exact stored
coordinates remain available for close views and geographic queries.
WASM admission discards exactly collinear clipping remnants before projection.
No area threshold is used, so narrow, non-collinear islands remain available.
Clipping a concave polygon can also leave separate filled pieces connected by a
retraced, zero-width edge. SVG outlines are clipped to the union of filled regions
at each nesting level, preventing those joins from drawing false coastlines across
water while retaining seam coverage between adjacent patches, including polar ones.
Shared geographic edges use a sorted native endpoint index, built once per region,
so overlapping spans receive identical subdivisions in either direction. Native
clipping preserves exact boundary coordinates and corners during simplification;
otherwise a skipped corner can turn a patch edge into a long, thin sliver.
Close-view projection clips both SVG and GPU geometry to the overscanned frame
before publication; far-off-screen vertices do not reach browser tessellation.

At close zoom (8× and above), dragging and zooming retain the detailed local SVG.
A constant-cost native WASM affine camera transform moves the existing paths,
while the dedicated worker supplies exact orthographic redraws after motion settles. The affine step
is a local tangent-plane approximation, not a change to the stored geography.
The native `lab_globe_frame_transform` entry point takes previous and current
quaternion/zoom/CSS-size frames and returns six SVG matrix coefficients, rejecting
invalid frames and centres rotated behind the globe.
Geometry requests follow a continuous drag with at most one request in flight.
Dragging no longer substitutes the coarse world texture for available local vectors.
Retained paths are shown only when their own geometry revision covers the current
view. Their full-globe ocean background must never hide newly exposed, unloaded
land. Requests include a larger geographical margin to accommodate nearby drags.
The native bounds use the tangent meridians of the viewport's spherical cap,
including rolled cameras, poles and date-line crossings. This avoids inflating
regional requests into near-hemisphere downloads which exceed the transport budget.
Multi-patch regions prepare and reuse the native spatial index once, rather than
rereading the same continental polygons for each patch on a cold connection.
Before local vectors are available, and at wide views, WebGL retains the photographic
reference texture. A pending or failed request never selects the coarse flat-colour
map preview. Pending or failed detail requests do not freeze
the camera or disable point selection. Wheel zoom follows delta magnitude and units
rather than fixed percentage jumps per event.

The polar ice visible in the bundled historical photograph is retained as a
separate GPU imagery overlay in photographic and detailed SVG
views. It is not imported into the shoreline, used for land/sea classification or
presented as current sea-ice coverage. Detailed views display a flat, opaque ice colour
instead of magnifying the photograph's shading. When source cells become visibly
enlarged, a bounded nine-sample GPU filter with an oblique circular kernel reconstructs
rounded contours. Geographically anchored undulation at three scales breaks up long
straight edges as well as corners in detailed Natural Earth views. This is an illustrative
treatment, not higher-resolution ice data; small source-cell features may merge or disappear.
It changes neither land/sea classification nor surveyed coastline geometry. The treatment
uses no additional requests or CPU geometry work and remains stable during dragging.
Edge antialiasing is approximately one screen pixel where
standard GPU derivatives are available, with a narrow fixed threshold otherwise.
This is a GPU-rendered imagery contour, not newly surveyed vector coastline. Its visibility
depends on geographic position and the source colours, not zoom level. It also
preserves photographed ice on offshore islands without relying on a mainland flag.

Coordinate lines use consistent middle-light ink, contrasting with both ice and
dark water. Their colour no longer depends on photographic pixels hidden beneath
the SVG map, which previously made portions of the grid fade over dark water.

The latitude/longitude toggle applies immediately while new shoreline geometry
loads. SVG geographic patches use a one-screen-pixel
overlap matching their fill, including polar gradients, to prevent dark
antialiasing seams from resembling coordinate lines when the grid is off.

The Almanac's Location cell combines an identified land country and its flag,
with the town name when selected; there is no separate Country cell. Country lookup
uses the coordinates even without a saved town. Detailed land geometry can resolve
small gaps in the generalised country outline under the
[bounded land-gap policy](globe.md#selected-position-countries). If the country
boundary layer misses a land, coastal or inland-water point, a selected town may
supply its country only when its stored coordinates match the observer within
one millionth of a degree. A geographic country match always takes precedence;
stale town coordinates, unknown surfaces and offshore points cannot use this fallback. Offshore
custom points read “Custom — Offshore”. The scientific surface classification
remains “Sea” for horizon-dip calculations. Map clicks clear stale town/country
selections immediately, then asynchronously select an identified land country
without replacing the clicked coordinates with a town's coordinates. Uncertain
or offshore points leave the country menu at “Country not identified”. Offshore
evaluation replies also clear stale country and town selections; an empty returned
jurisdiction never restores a default country. Once a custom point's jurisdiction
is identified, its date-specific default civil UTC offset replaces the previous
location's offset, without moving the observer or changing the authored altitude.
The native location service supplies this offset; geographic caches do not retain
date-dependent offsets. Zone edits made while lookup is pending take precedence,
and replies for an obsolete point, date or selection are ignored. A jurisdiction's
default is representative, not a coordinate-level time-zone boundary lookup for
countries spanning multiple time zones; the zone remains editable. Nautical
offsets apply only to positively identified inland water outside any jurisdiction.
Date refreshes for an existing Almanac observer use its town timezone and native
evaluation, without requesting a capital-city offset that could overwrite it.
History entries without offset provenance resolve their zone again for the restored
town and date. Entries explicitly marked as manually edited retain that offset.

Explicit country-menu selections await the country's first town page asynchronously
before applying the default town. Further pages continue loading in the background;
the browser controls remain usable. A newer country, town or coordinate selection
cancels the pending selection. This differs from globe-point selection, which keeps
the clicked coordinates and does not wait for the town catalogue.

Observer selections show a native-rendered summary immediately from the current
controls and resident country/flag cache, before the almanac response arrives.
The pending summary uses the completed worksheet's degrees-and-minutes coordinate
format from its first frame, and observer heights use whole metres immediately.
Missing or invalid heights remain pending. A known country without a selected town is displayed
by itself, without a “Custom” prefix; an unresolved location remains “Updating…”.
This pending summary clears the previous observer's results and copy text;
surface classification, weather and calculated results remain explicitly pending.
The validated response replaces it with the complete worksheet. This improves
selection feedback without claiming that the underlying calculations finish sooner.

First-load and history-restored Almanac evaluations show the same pending observer
summary before their calculation returns. Native coordinate recovery queries the
town database's latitude index directly, rather than building a worldwide town
catalogue separately in every calendar worker. Timezones and recorded heights
retain the same ownership and manual-override rules.

Shift-hover coordinates also show the independently resolved land country and its
offline flag after a short pointer pause. Requests are asynchronous and cancelled
on movement or release. Sea or uncertain locations retain coordinates only;
hovering never changes the observer or runs calculations.

The optional globe borders include Wales and Scotland. Wales, Scotland and the
Isle of Man use their own jurisdiction-owned flags in town and selected-position
tooltips and the Navigation Almanac card. The Isle of Man's island edge remains
the detailed shoreline. Existing databases receive these additions through
`make update-mars-db`, also invoked by `make release` when Lab is installed.

Town labels on the globe and Town/Location dropdown rows use the same asynchronous
flag tooltip cache, including keyboard focus. Rows carry small jurisdiction codes,
not copies of flag artwork. Globe redraws retain the custom accessible tooltip
without reintroducing a competing plain browser title.
Town dropdown labels, globe markers, selection status and tooltips omit GeoNames
disambiguation IDs; stored town identities and source attribution remain unchanged.
Other descriptive parts of a town name are retained.
For a selected catalogue town, the observer crosshair and town label use the same
catalogue country and flag, avoiding approximate-boundary disagreements at border
towns. This applies only while the observer coordinates match that town. Custom
points and Shift-hover continue to use geographic boundary lookup, with separate
cache entries so named-town metadata cannot overwrite a coordinate result.

The browser WebAssembly module starts with 66 MiB and may grow on demand to a
96 MiB ceiling. This provides allocation headroom for the native town catalogue
and metadata caches without allocating the maximum at startup. The separate codec
worker remains unchanged. The flag cache's retained text limit is still 1 MiB,
plus small dictionary and entry bookkeeping allocations.

Town records are shared by menus and the globe in native `array_t` storage.
`dictionary_t` indexes jurisdiction lists, selection keys and long-name exceptions;
direct five-degree spatial buckets restrict globe queries to the visible region.
`lab_town_store_add`, `lab_town_store_list`, `lab_town_store_get`, `lab_town_store_policy` and
`lab_town_store_region` copy data across the bridge without retaining scoped browser
handles. Menus receive sorted snapshots and markers use stable jurisdiction/town
keys rather than object identity. Failed batch allocations roll back that batch.
A 16 MiB admission budget covers copied town text and a conservative per-record
index allowance. The two selected countries are protected; native country LRU
links discard older inactive catalogues when space is needed. Direct slot indexes
remove their records from selection and spatial indexes without searching the lists.
Discarded-country notices invalidate completed-loading markers, so revisiting a
country reloads it from the database. Search results can therefore admit new places
after repeated country visits without exhausting a permanent resident catalogue.
Failed batches roll back their own additions; previously discarded inactive
catalogues remain reloadable. Page disposal releases the records and indexes.
Temporary display arrays, DOM nodes, request promises and GPU resources remain
browser-owned. Binding and result-presentation collections are unchanged by this
geography migration.

Town lookup does not search the owning record array. The catalogue key is the
jurisdiction code plus the native town selection value; a separate dictionary
resolves jurisdiction lists, and spatial buckets select globe candidates.
The rendered option lists also have native indexes in `lab_menu_index`: exact
selection values use a dictionary, coordinate restoration binary-searches sorted
latitude and longitude arrays and checks the narrower candidate range, and a
sorted suffix index preserves arbitrary substring matching in normalised Unicode
text. Coordinate matching retains the 0.000001-degree tolerance and first-option
precedence. `lab_menu_index_stats` exposes candidate counts for regression checks.
Browser mutation observers invalidate indexes synchronously when option text,
values, coordinates or order change. Filtering updates matching and previously
visible rows rather than testing every option's text on each keystroke.

Building indexes, rendering complete menus, producing snapshots and freeing
records still require iteration. Native menu indexes have an 8 MiB per-index and
16 MiB combined admission budget, with at most 1,024 UTF-8 bytes of indexed search
text per option to bound suffix-comparison work; if allocation or admission fails, the controls
remain usable through their slower scan-based fallback. Thus fast lookup is the
normal path, not a claim that every operation or low-memory fallback is constant-time.

`lab_country_cache_get` and `lab_country_cache_put` manage the globe's separate
coordinate/town-country metadata in a native dictionary, with FIFO eviction at
64 entries or a 1 MiB text-allocation budget. Flags are not duplicated in this cache.

The Country picker offers one visible entry per country, covering all its
states and provinces. The four UK countries also have separate visible entries:
**United Kingdom - England**, **United Kingdom - Wales**, **United Kingdom - Scotland** and
**United Kingdom - Northern Ireland**. Each keeps its own town list and selected label.
Great Britain comprises England, Scotland and Wales; Northern Ireland is in the
United Kingdom but not Great Britain. Guernsey, Jersey and the Isle of Man retain
their own entries and flags: they are Crown Dependencies, outside both the UK and
Great Britain. The British Isles grouping is geographical, not a country or a
holiday-rule parent. Existing calendar histories resolve these names from the
current catalogue without changing their saved worksheets, dates or locations.
Country town requests include regional memberships in
bounded database pages. The native town store combines that country's directly
indexed lists, removes repeated town selection keys and sorts the resulting menu.
A duplicate with a more specific jurisdiction supplies local rules; the national
default still takes precedence when choosing the initial town. Selecting Canberra
therefore requires only Australia, while its territory membership and time zone
remain available internally. Restored regional selections show their parent
country in the picker, except for the four UK countries. Geographic names and regional flag artwork remain local
to the selected place.

In Almanac and Datetime, **Find a place anywhere** searches towns, countries and
regions independently of the Country picker. Enter at least two characters;
accents are optional, so
`Luderitz` finds `Lüderitz` in Namibia. An area name such as `Svalbard` finds its
default town, Longyearbyen, so you need not know a town name beforehand.
Island aliases also resolve to existing town references: `Pico` or `Pico Azores`
shows **Pico — Madalena** in the Azores. Choosing it retains Madalena's recorded
position, elevation and time zone. Exact named places rank before prefix matches
such as Picos in other countries. Faial, Terceira and São Miguel are also indexed.
`Sardinia` or `Sardegna` finds **Sardinia — Cagliari** or **Sardegna — Cagliari** in Italy.
`Corsica` or `Corse` similarly finds Ajaccio in France. Every country and territory in the
country catalogue can also be searched by its displayed name. Where there are no towns,
the result uses the country's recorded reference location. Managed jurisdiction revision 20
adds missing references and the island aliases when `make release` updates the database.
England, Wales, Scotland, Northern Ireland and the Isle of Man can be searched by
name. Cornwall selects Newquay, and the Isle of Wight selects Newport; the search
also accepts `Isle of White` and displays the correct Isle of Wight name.
`Mersea Island` finds **Mersea Island — West Mersea** in Essex, England.
`Hayling Island` finds **Hayling Island — South Hayling** in Hampshire, England.
Exact country and region matches appear before same-named towns. Searching
`Wales` puts **Wales — Rhyl**, with the Welsh flag, before **Wales, Sheffield**,
the English village. Namesake towns receive jurisdiction qualifiers through a
temporary native dictionary; their original selection keys and flags stay intact.
Suggestions show the available country or regional SVG flag beside the place name,
followed by their country or region
to distinguish places with the same name. Typing leaves the observer unchanged;
choosing a suggestion selects its country, town, coordinates, height and local
time rules through the usual history and globe-travel controls. Search uses the
installed catalogue and works without an internet connection.

Country dropdowns also show available flags beside visible entries
and the selected label, as well as in their tooltips. Opening or focusing the menu
starts lazy observation, including in worldwide place-search menus: artwork loads
sequentially for visible rows, sharing the
32-entry native `dictionary_t` cache with a 1 MiB UTF-8 text budget. C owns copied
country names and flag data, validation, replacement, FIFO eviction and cleanup;
no scoped JavaScript handles survive a native call. Dictionary lookup and linked
eviction avoid linear cache scans. The globe's native coordinate cache retains country
names/codes only, not duplicate artwork. JavaScript retains request promises,
cancellation controllers and DOM images. Concurrent requests for the same country share one
asynchronous fetch. Cached flags are restored immediately after selection, even
while a different country's artwork is loading. A shared request
is cancelled when its last consumer leaves. Artwork decoding
is asynchronous, and textual controls remain usable while flags arrive. Database
lookups use the existing indexed country code, without a separate BLOB-offset format.
Hidden row images are released. Missing artwork
leaves text-only labels; subdivision entries use the catalogue's flag fallback.
Jurisdiction search indexes “United Kingdom” and “UK” for the four UK constituent
countries. “Great Britain” finds England, Scotland and Wales. “British Isles” also
finds Northern Ireland, Ireland and the three Crown Dependencies. These geographic
search aliases retain each entry's own jurisdiction code; UK aliases exclude the
Crown Dependencies and Ireland. Partial searches use the existing suffix index.
The bounded index and its allocation/size-limit fallback share the same native
search-text builder, so aliases remain available when an index cannot be retained.

The flag cache, coordinate-country cache, town catalogue, menu indexes and border
geometry each own their mutable state in a private singleton. Their public entry
points use `lab_serial_dispatch` to cover each complete read, update, eviction or
cleanup operation. Native builds serialise callbacks with an embedded mutex;
browser WASM uses its non-shared instance and the bridge's existing owner-thread
and re-entry guard. Shared-memory WASM builds of these services are rejected:
worker requests must be sent to the browser owner, not passed shared DOM handles.
Dispatch is synchronous, so request structures and scoped handles never outlive
the call. Internal operations do not redispatch to their own service. Immutable
lookup tables remain read-only and require no synchronisation.
The browser bridge uses `lab_flag_cache_get` and `lab_flag_cache_put` for metadata,
`lab_flag_cache_clear` at shutdown, and `lab_flag_cache_stats` for entry/text-byte
diagnostics. Invalid or oversized insertions are rejected without replacing the
existing entry; returned strings are scoped copies rather than native pointers.
The opt-in root Make target `lab-cache-memtest` runs the production flag and
coordinate-country caches with the real dictionary and serial dispatcher under
Valgrind. Its allocation-free browser bridge fixture exercises repeated replacement,
FIFO eviction, byte limits, rejected input and idempotent teardown. The test requires
zero live heap blocks and no Valgrind errors. It does not establish browser-side
handle lifetime safety or cover the town/menu stores; those require separate checks.
Completed globe country lookups also populate the tooltip flag cache. The two
selected-country buttons restore cached artwork after native text/selection
updates even when their menus have never been opened or hovered; this restoration
does not issue a request or wait for observer calculations.

MARS Lab is the browser-based graphical client supplied with MARS. It provides
one workspace for expressions, equations, differential equations, matrices,
symbolic and numerical integration, civil date calculations and the
astronomical almanac. The browser is the presentation layer: mathematical work
is sent to the native server's built-in calculation modes, which use MARSlib.

## Database updates during release builds

After a successful build, `make release` runs `make configure-mars` followed by
`make update-mars-db` if the configured
MARS Lab launcher is installed and executable. Without an installed launcher the
release remains build-only. The updater prepares globe, almanac and jurisdiction
databases sequentially: missing databases are installed from packaged sources, while
existing ones receive only pending migrations. The encrypted configuration key is
retrieved from the desktop key store, which may request an unlock or initial setup.
Once unlocked, it is reused without a separate MARS password. A failed configuration
step stops the release before database updates. Content databases in a fresh
installation default to plaintext. New jurisdiction
installations use saved calendar choices or the locale's default location and language.
Existing database configuration is preserved. This also restores all three databases
after `make uninstall-mars-db`; `make install-mars-db` remains the explicit fresh-rebuild command.

Updates are explicit, versioned migrations, not automatic reruns of the database
installers. The current migrations refresh packaged shoreline/country geometry and
jurisdiction flag metadata; the almanac has no pending migration. Future changes
must register a migration and increase its managed-data revision. Source edits alone
do not trigger a rebuild. Imported rivers, calendar settings and unrelated tables
are preserved. River candidates are never published by a release build.

Each database commits its changes and revision together. Current databases require
no source import. Failed installations or migrations fail the release; failed migrations
roll back. Earlier successful database updates remain committed and are skipped when
retrying. Invalid credentials,
locked databases and revisions newer than this build are errors, never reasons to
recreate a database. Close and reopen MARS Lab after updating so its caches are refreshed;
the updater does not stop running applications automatically.

## Native calculation control

Mathematical results show a small duration beside the **Value** card title, using
the current theme's secondary accent colour on desktop and mobile. Expression,
equation, differential-equation, matrix, integration and goal-seeking calculations
share this timer. It measures one native worker invocation with a monotonic clock,
including parsing, symbolic work and result preparation, and excludes process
communication, TeX rendering and browser drawing. It is an interactive calculation
duration rather than an isolated function benchmark. Measuring it requires only
two clock readings; the calculation is never repeated. Cached mode results retain
their original duration, and clearing or replacing a result clears obsolete timing.
Failed calculations and diagnostic worker overrides without timing metadata show
no duration. Nanoseconds, microseconds, milliseconds or seconds are selected by
the native presentation adapter.

Each HTTP request process owns a resident calculation process. Built-in mathematical
entry points are called directly; a successful request retains that process and its
module caches, including high-precision coefficients. The library remains linked
as `libmars.so`; cache ownership belongs to each resident process. Requests handled
by different HTTP processes warm their own caches.

Every job enters a fresh [`computation_t`](computation.md) scope and numeric ownership
scope. Standard input, output, working directory, environment and default precision
are reset between jobs. Arguments and the environment travel over private Protobuf
transport, using anonymous descriptors rather than temporary disk files. Expression
evaluation and symbolic checkpoints, and nested numerical
integration, share cancellation, a monotonic deadline and optional work accounting.
Set `MARS_LAB_WORK_LIMIT` in the server environment to a non-negative integer;
the default zero means unlimited work. This algorithm-dependent allowance is not
the Integrator card's subdivision ceiling and is not a wall-clock performance measure.
Invalid configuration fails the calculation explicitly.

When the parent observes cancellation or timeout, it sends SIGTERM and allows
up to 250 ms for checkpoint-driven cleanup before terminating and reaping the
process group. The child's signal handler only sets a flag. Existing output limits
and hard process supervision remain necessary for unchecked operations and numerical
primitives. Diagnostic executable overrides retain immediate termination and do not
receive the built-in computation scope.

A small single-threaded supervisor replaces calculation processes after a crash,
cancelled job, exhausted work allowance, 256 completed jobs, or a resident-memory
high-water mark reaching half their allocation ceiling. It starts before rendering
threads; replacement never forks a threaded HTTP handler. Request sockets remain
owned by the HTTP process, not the calculation process. A supervisor failure fails
subsequent calculations explicitly rather than launching replacement processes from
a threaded handler; restarting the Lab restores that service.

Calculation and calculation-supervisor address spaces are limited to one
thirty-second of physical RAM, rounded down to whole MiB and clamped to 128–512 MiB
(256 MiB if RAM size cannot be determined). HTTP processes receive twice that ceiling;
the launcher receives the single ceiling. Stricter inherited hard limits are preserved.
These are allocation safeguards, not a claim that every allocation is leak-free.
The number of processes, captured output (at most 64 MiB per built-in call) and input
(at most 8 MiB) are also bounded. A calculation exceeding its memory budget can fail
without allowing its allocations to grow indefinitely in the HTTP server.

The server polls the request socket during calculation supervision. Browser aborts
that close the connection therefore request cancellation; this is best-effort
through reverse proxies, which may retain the upstream connection. Lab requests
must not half-close their sending side while awaiting a calculation response.
This policy is opt-in at the Lab route layer, not a general webserver restriction.

Stopped calculations return distinct `ECANCELED`, `ETIMEDOUT`, `E2BIG` (work budget)
or `EIO` (control failure) error codes through the existing Protobuf response.
Partially produced mathematical output is not published as a successful result.
Native progress callbacks are available to library callers; this does not add
streaming browser progress or promise a percentage-complete estimate.

## Installing and starting the Lab

MARS Lab runs as a native C server with calculation modes linked into that same
executable. Normal requests reuse resident calculation processes without launching
an executable. `--worker-control TIMEOUT_MS WORK_LIMIT MODE` remains available for
direct diagnostics; no separate scratch worker binaries are required.

The browser runs C/WebAssembly with TypeScript-authored browser adapters and HTML/CSS, served from
`tools/mars_lab/assets/index.html`, with its stylesheet in `tools/mars_lab/assets/index.css`
(served as `/index.css`), an ordered import list for the component styles in `assets/css/`.
Browser source lives in `tools/mars_lab/typescript/`. The native TypeScript 7 compiler
emits JavaScript into `build/typescript/`; those generated files are ignored by Git and
must not be edited. The server maps the existing `/js/` URLs to that build directory,
so `assets/` contains authored assets only. The formatted
`src/page/lab_page_catalogue.c` contains packaged worksheet defaults and presentation constants as native C tables.
Mathematical processing remains in the native C server and workers. The stylesheet is served
with `text/css; charset=utf-8` and the same private-access and no-cache rules as
the page. No Python interpreter is launched by the Lab.
Database and weather installation use the native `mars_config` application.
`make install-mars-lab` labels its desktop installation, cache refresh, database
and weather-configuration stages. Database installation displays live source-byte
progress bars and elapsed-time activity indicators for unmeasured work, so long
imports and calendar generation remain visibly active. When output is redirected,
plain status lines replace animated bars. Password and selection prompts remain
unobstructed; a failed stage does not display successful completion.

### Appearance skins

Open the **Settings** cog at the top-right corner of the page header, then choose
**Theme** to change the appearance immediately in any mode, including on a phone.
Only the cog appears in the header. Close Settings with its close button, Escape,
or a click outside the panel. **0. Earth (Default)** is the existing green design.
The other choices use their own palette and static SVG background artwork.
The header includes transparent Mars and Ophelia statue cutouts standing together.
Ophelia is shorter, with a thin plinth aligned with Mars's base. Both retain their
stone shading while the selected theme's accent colours tint them; the pair fits
the existing header on desktop and mobile without intercepting controls.
The skin menu uses MARS's accessible C/WASM selection control after startup, so
its selected, hovered and keyboard-focused options use the current skin's accent
colour consistently. Arrow keys navigate it; Enter selects and Escape closes it.
Variable and constant rows, their badges, input fields and focus highlights use
the selected palette; the two binding roles retain distinct accent colours.
Button, plot and globe tooltips also use the selected palette for their text,
borders and backgrounds. Help cards, section labels, links and inline examples
follow the same palette on phones and larger screens.
Error and warning panels use the same skin's text, surface and accent colours.
Almanac result tables and their phone-sized body cards use the skin's
surface, border and label colours too.
Mathematical plots use the selected palette for their surfaces, curves, axes and
labels. Earth retains the original blue–teal–sand ramp; Mars uses rust, orange and
pale sand. Other themes use matching colour ramps. Existing plots recolour
immediately, retaining their camera, zoom and data. Canvas fallback rendering and
SVG exports use the same palette. Calculations, flags, globe imagery and worksheet
history retain their existing behaviour when a skin changes.

The selection is saved independently for each browser and site address in
`localStorage`, under `mars.lab.skin.v1`. It is restored before the stylesheet
loads, avoiding a flash of the default skin, and synchronised between open tabs
on the same origin. Another device keeps its own choice. If browser storage is
unavailable, selection still works for the current page; an absent or invalid
saved value selects Earth. Clearing site storage also restores Earth.

Each link below opens an uncropped, full-page capture of the actual Lab after
its calculation completed. Backgrounds are decorative SVG illustrations.

| Skin | Full-page preview |
| :--- | :--- |
| 0. Earth (Default) | [Existing green design](images/mars-lab/skin-earth.png?v=20261122-earth-full) |
| 1. Mars | [Rust-orange terrain, dark canyons and a pale polar cap](images/mars-lab/skin-mars.png?v=20261122-earth-full) |
| 2. Mercury | [Blue-teal terrain, pale rays and muted gold crater highlights](images/mars-lab/skin-mercury.png?v=20261122-earth-full) |
| 3. Jupiter | [Ivory and pale blue clouds, copper belts and the Great Red Spot](images/mars-lab/skin-jupiter.png?v=20261122-earth-full) |
| 4. Venus | [Bright gold, amber clouds and burnt-orange shadows](images/mars-lab/skin-venus.png?v=20261122-earth-full) |
| 5. Saturn | [Cream and tan clouds, silver-white rings and a dark Cassini Division](images/mars-lab/skin-saturn.png?v=20261122-earth-full) |
| 6. Neptune | [Deep ocean blues, icy clouds and swirling storms](images/mars-lab/skin-neptune.png?v=20261122-earth-full) |
| 7. Moon | [Warm ivory, taupe lunar seas and pale cream crater rays](images/mars-lab/skin-moon.png?v=20261122-earth-full) |
| 8. Galaxy | [The Milky Way, with a central bar and branching spiral arms](images/mars-lab/skin-galaxy.png?v=20261122-earth-full) |
| 9. Andromeda | [An inclined elliptical disc, with a warm bulge and soft dust lanes](images/mars-lab/skin-andromeda.png?v=20261122-earth-full) |
| 10. Nebula | [Pink and teal](images/mars-lab/skin-nebula.png?v=20261122-earth-full) |
| 11. Quasar | [Midnight and cyan](images/mars-lab/skin-quasar.png?v=20261122-earth-full) |
| 12. Asteroids | [Weathered rocks, impact pits and warm sunlight](images/mars-lab/skin-asteroids.png?v=20261122-earth-full) |
| 13. Exoplanet | [Lavender and turquoise](images/mars-lab/skin-exoplanet.png?v=20261122-earth-full) |

Authored artwork lives in `tools/mars_lab/assets/skins/`, with the palettes and
surface overrides in `assets/css/skins.css`. The small `appearance.ts` browser
adapter handles only selection, optional preference storage and browser theme
colour. It runs before worksheet restoration and does not enter calculation or
WASM scheduling. `plot_palette.ts` supplies the shared display-colour transform
for SVG, Canvas and WebGL plots, independently of native calculation and camera
state. The artwork has no animation or external image dependency.
The Moon uses simplified vector contours from NASA's north-up full-Moon rendering,
retaining the familiar lunar seas and crater patterns. Warm ivory highlands,
taupe seas and pale cream rays accompany warm neutral panels and ivory accents.
The SVG contains no embedded bitmap. Reference credit: NASA's Scientific Visualization Studio; LROC WAC mosaic,
NASA/GSFC/Arizona State University. See [NASA's source and credits](https://svs.gsfc.nasa.gov/5048/).
Mercury likewise uses simplified SVG contours, based on the MESSENGER globe
centred at 0° N, 0° E (PIA15160), retaining its smaller craters and bright ray
patterns. Its decorative enhanced-colour palette uses blue-teal terrain, pale rays
and muted gold crater highlights, with matching blue panels and gold accents.
Reference credit: NASA/Johns Hopkins University Applied Physics
Laboratory/Carnegie Institution of Washington. See [Mercury's source and credits](https://science.nasa.gov/photojournal/mercury-globe-0n-0e/).
Mars uses simplified SVG contours from NASA's Viking Orbiter colour mosaic
(PIA00407), preserving the Valles Marineris canyon region, rust-orange plains, darker
terrain and a pale north polar cap. The palette uses terracotta surfaces and
rust-orange accents, with brighter artwork to retain the planet's colour.
Its subtle shading rounds the globe without adding
a raster texture. The reference has enhanced colour contrast; the skin is a
decorative interpretation. Reference credit: NASA/JPL/USGS. See [Mars's source and credits](https://science.nasa.gov/photojournal/global-color-views-of-mars/).
Jupiter's detailed SVG contours follow Hubble's 2019 portrait, with gently
diagonal cloud belts. Sixty-four colour classes preserve finer filaments, oval
storms and the Great Red Spot; directional shading and gentle contour blending
soften the transitions. Ivory and pale blue clouds contrast with copper and rust
belts, alongside warm neutral panels, copper accents and pale cloud highlights.
The artwork contains no embedded bitmap.
Reference credit: NASA, ESA, A. Simon (Goddard Space Flight Center), and M.H. Wong
(University of California, Berkeley). See [Jupiter's source and credits](https://science.nasa.gov/asset/hubble/jupiter-2019/).
Venus uses luminous gold and amber cloud texture with burnt-orange shadows,
matching bronze panels, gold highlights and orange accents. Static SVG filters
give the decorative globe fine mottled detail without an embedded bitmap or animation.
Saturn has an oblate globe, soft cream and tan cloud belts and fine silver-white
ringlets separated by the dark Cassini Division. Neutral graphite panels, sand
accents and cool silver highlights echo the artwork. The planet and rings share one gently tilted
axis, with the near rings passing in front of the globe and shadows adding depth.
Its static SVG is a decorative interpretation of Cassini's natural-colour views,
without an embedded bitmap. Reference credit: NASA/JPL-Caltech/SSI/Cornell.
See [Saturn's reference and credits](https://www.jpl.nasa.gov/images/pia17474-jewel-of-the-solar-system/).
Neptune uses deep ocean-blue cloud belts, bright icy ribbons and fine storm
filaments, with matching blue panels and ice-blue accents. Its illustrative cloud
contours adapt the Hubble Jupiter artwork credited above into a blue atmospheric
interpretation, rather than observed Neptune weather. Shading and gentle contour
blending add depth; the static SVG contains no embedded bitmap or animation.
Galaxy depicts the Milky Way as a barred spiral, with a warm stellar bar,
branching blue-white arms, dark dust lanes and scattered starlight. Its static
SVG contours adapt NASA's external-view artist's concept (PIA10748); this is a
decorative illustration rather than a photograph or an exact map of our galaxy.
Reference credit: NASA/JPL-Caltech/R. Hurt (SSC/Caltech). See [the Milky Way reference and credits](https://www.spitzer.caltech.edu/image/ssc2008-10a1-the-milky-way-galaxy).
Andromeda uses a rounded elliptical disc at an oblique viewing angle, with
diffuse outer starlight, a warm central bulge, soft near-side dust lanes and
two faint companion glows.
Asteroids uses irregular rocky silhouettes, fine regolith, overlapping impact
pits and fractures, with warm directional lighting and shaded limbs. Reusable
SVG paths and static surface filters add detail without an embedded bitmap;
the bodies are decorative rather than portraits of named asteroids.

### Configuration and relocatable resources

The small bootstrap file `~/.mars/config/mars.json` contains just the `database`
field. Its initial value is `../mars.db`, locating the encrypted configuration
database at `~/.mars/mars.db`. A relative value resolves from the JSON file's
directory. `MARS_CONFIG_FILE` can select a different bootstrap file; no other
environment variables are required for a configured installation.

`make configure-mars` creates this configuration and imports existing database
locations, weather settings and Lab cache settings. It preserves existing stores
and configuration entries. The desktop's Secret Service key store holds the random
encryption key; the key is never written into the JSON file. Unlocking requires
`libsecret-1.so.0` and the user's running desktop Secret Service (normally GNOME
Keyring), with a 30-second timeout. MARS connects to that service explicitly, so
installation from a sandboxed editor and startup from the desktop use the same
key store. An unavailable key fails
startup explicitly rather than creating a replacement key for an existing database.
Moving the encrypted database to another computer also requires transferring its
key securely into that user's key store; copying `mars.json` alone is insufficient.

Inside `mars.db`, `application_setting` holds settings and database locations;
`resource_path` holds texture sources, packaged data, browser assets, calculation
executables, time-zone data and temporary-directory locations. Relative paths
resolve from `mars.db`'s directory. The native `mars_config` executable provides
`settings list`, `settings set NAME VALUE`, `settings unset NAME` and
`settings import JSON_FILE`, plus corresponding `paths list`, `paths set NAME PATH`
and `paths unset NAME` commands. JSON imports accept a bounded object of string-valued
settings, committed in one transaction. `settings init` creates missing defaults without
changing existing values. Settings listings redact credentials. Restart
the Lab after editing settings; controlled calculations inherit the startup
snapshot without looking up the key again.

Explicit environment values remain available as diagnostic overrides. Builds
generate a separate, unencrypted `mars-config.db` beside each application with
public resource paths only, allowing development runs before user configuration.
Runtime code resolves those paths through the shared configuration layer; it
does not need the repository as its working directory. Installation records the
actual resource locations, which can subsequently be edited without recompiling.
The three content databases remain in their existing format. Installers and Lab read
and persist application settings through `mars.db`; `mars.json` is the only bootstrap file.
Standalone river staging and checkpoint resumption continue to use their explicit
input/candidate files and existing candidate-key setting, so background jobs do
not require a desktop session. Publishing a candidate still loads the normal
application configuration.

Install the native TypeScript 7 compiler as `tsc` on PATH, or supply its absolute
path through the Make variable `TSC`; `LAB_TSC` overrides it for MARS Lab alone.
The native compiler requires neither Node.js nor npm. Run
`make typescript-install-help` for [copyable installation commands](building.md#native-typescript-compiler);
the Debian/Ubuntu `node-typescript` package is not the native compiler.
`make check-deps` and
`make check-lab-deps` check compiler availability and version; compilation and
typechecking targets run the same preflight check. Missing or unusable compilers
produce an actionable error, while successful compiler checks print the version.
`make check-deps` also ends with an explicit confirmation that all its dependency
checks passed, including the C development libraries and the WASM C library/toolchain.
Lab builds compile the browser sources automatically;
`lab-typecheck` checks both the application and browser tests strictly without
emitting JavaScript. Browser tests are authored in `tests/browser/*.ts`;
`lab-test-typescript` compiles them into the ignored `build/typescript_checks/`
directory. The browser-test target performs this compilation automatically before
the native harness loads the generated scripts.
The editor discovers `tests/browser/tsconfig.json`, which inherits the same test
configuration with emission disabled. This includes the application declarations
when editing a browser fixture rather than treating it as an isolated script.
Compilation errors prevent publication of new generated files. There is no
bundler, package-manager install step or JavaScript server runtime.

Browser resource owners are classes: startup manages bootstrap data, observers and
periodic work; the transport bridge scopes native handles; request controllers own
cancellation resources; and plot controllers own rendering and refinement resources.
The HTTP client receives explicit network and response-decoding capabilities. Codec
and worker communication use typed ES modules. Worksheet namespaces group related
controller classes and their application instances; behaviour belongs to those
instances rather than a collection of namespace functions or static methods.
These definition scripts require no bundler. Controllers receive typed capabilities,
with live accessors where bootstrap ordering or current native state requires them.
Application instances carry explicit class types so mutually dependent initialisers
do not lose their types in the editor's TypeScript checker. Compile-time regression
checks guard the transport, request, result and plot owners against this loss of typing.
Pure validation and formatting helpers remain functions rather than artificial
utility classes. Native code continues to own mathematical interpretation and
worksheet policy.

The native workflow runtime combines domain capability providers into an immutable,
directly indexed registry and rejects duplicate service names. It executes native
continuations without taking ownership of editor, calendar, history or result state.
Persistence and history adapters retain native-selected validation, snapshot timing
and request guards. Browser fixtures can construct isolated controllers with fake
capabilities; integration fixtures replace methods on their actual owners, not on
`window`.

Worksheet buffer transfer, UTF-8 validation, snapshot contracts and native-state
views are grouped in `typescript/workspace_native.ts`. Integrator reference metadata
belongs to its controller rather than a shared mutable global. Browser capabilities
use explicit request options and service signatures; opaque values are retained only
at the native transport boundary. Application disposal releases fallback resize
listeners, native event subscriptions, codec workers, observers and owned timers.
Plot-view disposal is separate from permanent renderer shutdown so changing a result
can release geometry without losing the application's resize subscriptions.

Browser-only presentation and binding state belong to their respective controllers;
the worksheet session retains only editor timestamps and calendar data. These typed
owners are independent of the native-state views and do not duplicate the native
mathematical model. TypeScript file headers
and public APIs carry Doxygen-style comments documenting their responsibilities.

Install the external TeX rendering tools and freestanding WebAssembly toolchain as follows:

```sh
sudo apt install texlive-latex-base dvisvgm clang lld wasi-libc
make mars-lab
```

```text
MARS Lab (native C) running at http://127.0.0.1:<port>/
```

The port is selected automatically. Use `make mars-lab ARGS='--help'` to see the
command-line options, including a fixed numeric host or port, `--workers`
(one through eight; default four), and `--no-browser`. The default binding is
IPv4 loopback; `--host ::` explicitly enables dual-stack private-network access.
To install the desktop launcher and its private jurisdiction
database, run `make install-mars-lab` from the repository root. Installation builds
the C server and all native calculation workers before publishing the desktop
launcher. The launcher retains the installation's `DEBUG` setting and starts
only `tools/mars_lab/build/release/mars_lab` (or `build/debug/mars_lab` for `DEBUG=1`),
directly; there is no Python server fallback. Installation also runs entirely
in C, using the existing MARS string, file, database and calendar modules.

The `make mars-lab` target builds `native-lab`, including the server and all
calculation helpers, before starting it. `make native-lab` builds without
launching. The Lab also has its own Makefile: `make -C tools/mars_lab` builds it,
`make -j1 -C tools/mars_lab test` runs its regression suite, and
`make -C tools/mars_lab run` launches it. Both entry points use the same source list,
build rules, library dependencies and compiler options. A normal `make` at the
repository root includes the Lab Makefile and builds `native-lab` directly after
its shared prerequisites are ready, without a redundant recursive build.
Use `DEBUG=1` for a
separate debug build. The superseded Python server and repository shell launcher
have been removed. Reinstall an older desktop launcher once so it references the
native executable directly.

The server and built-in calculation modes link dynamically against `libmars.so` and its numerical runtime
`libmarsnum.so.0`. Marscalc can load that same numerical runtime without loading full MARS.
Each release or debug build has relative links to its matching libraries beside
`mars_lab`. An executable-relative `$ORIGIN` search path makes the desktop launcher,
worker subprocesses and direct execution independent of the current working
directory; no `LD_LIBRARY_PATH` setting or system-wide library installation is
needed. When copying the executable elsewhere, copy both resolved shared libraries
beside it as well. Restart Lab after rebuilding either library, and rebuild the
executable too when its API or ABI changes. Browser WebAssembly still uses its
separately compiled MARS code.

Child processes use argument vectors rather than a shell, with deadlines,
bounded captured output and process-group cancellation. State retains the
existing `MARS_HOME` and `MARS_LAB_STATE_FILE` locations, uses private files and
atomic replacement, and serialises concurrent updates with an advisory lock.
Back/Forward histories for all seven worksheet modes are stored separately in
`$MARS_HOME/lab/mars_lab_history.db` (normally
`~/.mars/lab/mars_lab_history.db`). An overridden `MARS_LAB_STATE_FILE` places
the history database beside that file instead. This is an owner-only, unencrypted
SQLite database containing versioned binary Protobuf snapshot bundles; worksheet
inputs and bindings may be sensitive, and file permissions are not encryption.

Each browser profile, for each site origin, retains a random client identifier.
Its seven mode records contain the current snapshot and both navigation stacks;
mobile and desktop profiles do not overwrite one another. Each page lifetime has
a separate session identifier. Revision and incarnation comparisons reject stale
tab writes, including writes arriving after an older record has been evicted and
recreated. A conflict leaves the tab's live navigation intact and asks for a reload;
histories are not silently merged. Identifiers select histories, not permissions:
the existing server access controls still apply.

Changes are checkpointed incrementally, with an exit/visibility-change save attempt
and one bounded IndexedDB recovery record per mode. Exit delivery is best-effort;
already acknowledged checkpoints survive a process or browser shutdown. Offline
recovery never replaces a newer server revision. A failed browser preference read
or write cannot prevent server history from loading. If the client identifier is
unavailable, the recovery cache can supply it when all retained records belong to
one profile; records from different profiles are never combined. Clearing both
browser stores loses that profile's association with its saved history, but does
not erase other profiles.
If a pending local recovery record cannot be validated or imported, the valid
server record for that same mode is restored instead. Other modes retain their
own recovery choices; an unusable local record cannot hide acknowledged server history.
The last mode and its current snapshot are restored before initial evaluation;
Almanac also restores its saved orientation and zoom without an arrival animation.
Results are recalculated rather than retaining plot images or geography caches.

Each mode's **History** button opens its saved worksheets in navigation order,
with the current entry marked. A new evaluation is inserted immediately after
the current entry: for example, evaluating D while viewing B in A → B → C
produces A → B → D → C. Forward still reaches C. Re-evaluating an unchanged
worksheet does not add another entry, and Clear also retains later entries.

In the history editor, mathematical rows use native TeX formula previews, with
**Current** marking the active worksheet. Authored arithmetic and calculus stay
unevaluated in previews. Long
number tokens show an eighteen-character prefix followed by `...`, including
bound values, while opening the entry restores the full original input. An
unavailable renderer or unfinished formula retains a readable literal preview.
On phones, TeX previews use a larger fixed scale. Long formulae, including
differential equations, can be scrolled horizontally within their row rather
than shrinking the notation to fit the screen.
Factorisation requests also use native TeX, retaining the requested operation instead
of displaying internal factor names. Long integer arguments show as many complete
TeX digits as fit, with a TeX ellipsis and closing parenthesis when needed. Resizing
reveals more or fewer digits; opening the entry retains its full input. The disposable
rendered prefix is bounded to 1024 characters to keep very large integers inexpensive.
Previews load as rows enter the scrolling viewport, with at most two requests
at once and a disposable cache of 64 exact-source previews. Closing or changing
the list cancels obsolete requests; stale responses cannot replace another input.
The native `POST /history-preview` adapter accepts bounded worksheet text and
returns exact source, abbreviated display, optional TeX and optional SVG. It
does not evaluate a worksheet or change saved history. Restricted TeX rendering
uses the existing process deadlines; previews are limited to 4096 TeX bytes and
256 KiB of SVG. `POST /presentation` with action `history` supplies the same
notation metadata without launching the SVG renderer.

Select the formula to open it. Drag its grip to reorder it
with a mouse, touch or pen; the insertion line shows where it will land, and the
list scrolls when held near an edge. Release to save the move, or press Escape
to cancel. **↑ Earlier** and **↓ Later** remain available for keyboard use.
Choose **Remove** to delete an entry. Moving entries keeps the current worksheet
open. Removing the current entry opens its successor, or its predecessor at the
end. The sole remaining open worksheet cannot be removed. Changes use the same
browser-separated persistence and offline recovery as normal navigation; other
modes and browser profiles are unaffected. Existing capacity limits still apply.

Almanac and DateTime entries show the saved town and country names, with the date
and Almanac GMT time beneath. Flags load asynchronously from the jurisdiction
database using the shared bounded country cache. Locations without a saved town
show their coordinates; an unidentified country is resolved without moving the
observer or recalculating the worksheet. Existing history needs no reimport.
The entry list scrolls independently, so the heading and Close
button remain visible. Opening or closing the editor preserves the page position.
Custom coordinates use the same degrees-and-minutes notation as the globe.
On phones, including landscape, History fills the available screen. Each entry
keeps its drag grip beside the worksheet and its three actions together beneath
it, or alongside in landscape, with touch targets at least 44 pixels high. The
introduction and **Help with history** section are shown only on desktop, leaving
more space for entries on phones. After an Earlier or Later move, focus follows
the moved entry so the same control can be used again without selecting a neighbour.

See the [Almanac history screenshot](#almanac-history) for the location names,
flags, saved observation times and drag handles shown in the editor.

Persistent history has these fixed limits:

- 64 Back and 64 Forward entries per mode, retaining the nearest contiguous entries.
- 256 KiB per encoded snapshot; an oversized current worksheet is not persisted and
  produces a warning, while its existing saved history and live session remain intact.
- 1 MiB per mode, hence at most 7 MiB of recovery snapshots per browser profile.
- 16 MiB of server payloads and 448 mode records across all profiles. The
  least-recently-updated mode records are evicted first when either limit is reached.
- A 32 MiB main database. A rollback journal can temporarily require roughly another
  32 MiB plus journal headers; no persistent, unbounded WAL is used. Freed database
  pages are reused, so eviction does not necessarily reduce the file's current size.

These persistence bounds do not pop entries from a running worksheet's native
history, which retains its existing independent memory limits. Browser storage
failures use the available local or server copy silently, with synchronisation retried
in the background. A warning is shown if neither copy can be saved, or if a
conflicting or damaged history needs attention; normal navigation remains available.

The object-store key is retained in encrypted `mars.db`. First-run key creation uses
an immediate SQLite transaction and never replaces an existing non-empty key.
The native server uses four separate request processes by default, not threads.
Named-town time zones use the installed Linux zoneinfo data, including daylight
saving at each event's instant. Jurisdiction choices, default locations and town
menus come from the configured jurisdiction database through `/jurisdictions`.
Search-result buttons remain stationary while pressed, keeping the same pointer
hit area through release, including when filtering leaves only one town.
Selecting a town updates only the previous and new selection rows, indexed by the
native option position. Search filtering runs when opening, rebuilding or editing
the search, not on every selection. Busy-state updates identify the four location
menus once rather than searching their descendants again for each town button.
Cards containing an open selection menu allow the popup to extend beyond their
edges, so lower results remain visible and clickable; closing restores clipping.
Button tooltips size to their text within the viewport and wrap long unbroken
names on narrow screens, rather than truncating them.
That startup response contains jurisdiction metadata only. Towns arrive afterwards
through indexed `/towns?after=…&jurisdiction=…` pages of at most 512 records, without delaying maths
startup. Each page updates menus and globe markers immediately, with duplicate
records suppressed. A separate request with `lat` and `lon` parameters prioritises
a five-degree window around the observer and then the current globe centre.
After rotation settles, an obsolete local request is cancelled and the new centre
takes priority. Each local run is capped at eight pages, and moving within one
degree of the last requested centre avoids repeating that window. Only selected
jurisdictions (and their parent fallback) and viewed areas are fetched: there is
no world-catalogue download. Changing country cancels obsolete country requests.
Already fetched records are retained for reuse during the session.
A failed later page leaves already-loaded towns and observer coordinates usable,
with an incomplete-loading notice. Nearby-request failures do not stop country loading.
Selected-country pages retry connection failures and temporary HTTP errors twice,
at the same cursor. If loading still fails, reconnecting or returning to the app
resumes from the last completed page. A country change cancels requests and retry
delays for the previous selection. Successful recovery clears the warning.
Routine town loading is silent; only loading failures display a notice.
Interactive Almanac requests publish the observer card and body positions before
the annual eclipse/transit search. The existing asynchronous weather refresh then
supplies the upcoming events for the same captured selection; stale replies cannot
replace a newer location. Until then the event section explicitly says it is being
calculated rather than reporting that no events exist. Direct API requests retain
complete results unless `defer_events` is explicitly set to `"true"`.
Fractional gridline tooltip coordinates use degrees and decimal minutes to two
decimal places; whole degrees stay compact, and minute rounding carries into degrees.
There is no duplicated geographic catalogue in the Lab assets. Database changes
appear on the next page load; restart workers to refresh their indexed native
town-to-timezone lookup. A missing or unreadable database disables the country
selectors with an explanatory notice, while mathematical worksheets remain usable.
The packaged worksheet defaults are a snapshot of the saved Lab settings,
including the selected mode, precision, dates and observer location. A complete
snapshot is honoured literally rather than replaced with today's date or the
machine locale. Existing saved worksheets still take precedence. Synchronisation
timestamps are not copied into the defaults.
The server rejects public-network peers, unrecognised Host names and mismatched
browser Origins; forwarded address headers do not grant access. Public funnel
switching remains disabled. TeX rendering additionally rejects non-mathematical
commands and file-access primitives; unsupported TeX produces a rendering
diagnostic rather than discarding the calculation.

Multi-card TeX rendering uses [`executor_t`](executor.md): a request-local pool
has two native workers and three queue slots, handling at most three independent
cards. Each job owns a copied TeX input and supervises its own isolated
`latex`/`dvisvgm` processes and private temporary directory. Mathematical workers
remain separate processes; number precision and mathematical graphs are not shared
between rendering threads. Browser workers are unchanged.

Request cancellation is explicitly copied to each rendering thread. The pool is
joined before the request context is released, then the request thread publishes
SVGs and errors in card order. Workers never mutate shared response objects.
Single-card work stays synchronous; pool allocation or submission failure falls
back to synchronous rendering. Existing subprocess deadlines, output limits and
process-group cleanup still apply. No executor is kept alive across server forks.
Renderer failures use retained `diagnostic_t` records, with child-output details
as a cause; the existing browser-facing error text remains available.

Native failure responses also carry `failure_diagnostic` through the existing
Protobuf value envelope. It contains `domain`, numeric `code`, `message` and a
flat `causes` array, ordered from immediate cause to deepest cause. Flattening
preserves all 64 permitted diagnostic records without exceeding the wire's
nesting limit. This field is separate from any native mathematical `diagnostic`
text. Existing `error`, `error_code`, `timeout_ms` and worker return-code fields
retain their meanings; diagnostic allocation failure does not mask those fields.

| Domain | Meaning of the code |
| --- | --- |
| `lab.request` | HTTP validation or response-contract status, such as 400 or 502. |
| `lab.process` | Saved errno: missing executable, timeout, cancellation, output limit or transport failure. |
| `lab.worker` | Reaped native child exit status, including a status retained beneath a collection failure. |
| `lab.render` | Rendering failure code; its cause may retain renderer output. |

`lab_proc_diagnostic()` builds an owned snapshot from a run's explicit result,
saved errno, exit status and timeout. It preserves errno and does not retain
arguments, input, environment variables or captured output. Calculation, Function,
integrand-binding and calendar adapters use it; calendar callers keep their
existing textual error interface. There is no shared last-error record. Existing
raw calculation output and renderer logs remain potentially sensitive and must
not be treated as safe public logging merely because an error is structured.

Matrix display refinement applies each supplied binding to every cloned symbol
occurrence while retaining the symbolic formula and exact displayed bindings.
Equation conjugate pairing compares structural left-hand-side identity, not
allocation addresses, in both ordinary text and TeX output.

The C regression suite lives in `tools/mars_lab/tests/`. `make -j1 -C tools/mars_lab test`
(or root `make -j1 test_lab_native`) checks worker execution and cancellation, mathematical
response contracts, TeX restrictions, state persistence, cache-key preservation,
time zones and real loopback HTTP routes. Function-card cases execute scalar,
matrix and equation programmes, check rejected source and round-trip generated
cards. The documented Function programmes run last as README examples. The
browser checks also exercise RUN diagnostics, complete source submission and
discarding stale responses. Its filesystem fixtures use private
temporary directories, not the user's worksheets or cache.
The executable is `tools/mars_lab/build/<configuration>/tests/test_lab_native`.
Use `make -j1 -C tools/mars_lab memtest` for Valgrind checks. The suite uses the shared
MARS C test harness and `tests/test_config.json`; its entries retain their
`tools/mars_lab/tests/` paths so individual groups can be selected for bounded,
sequential memory runs.

The optional browser suite is also driven by C, in `tools/mars_lab/tests/browser/`.
Run `make -j1 -C tools/mars_lab browser-test` after the ordinary tests; it requires
Firefox, but no Node.js, Python, WebDriver or external service. `FIREFOX=/path/to/firefox`
selects a particular executable. The suite starts an ephemeral loopback server
and a private browser profile, injects browser assertions into a temporary copy
of the page, and reports through that fixture's state endpoint. It checks native
evaluation and TeX output, authored input, mode controls, history, result cards,
the date picker, persistence, mobile metadata and startup failure reporting.
The lifecycle checks exercise all seven modes, partial native results, exceptions,
history suppression and supersession during binding preparation, fetch and solver
rendering. DOM checks use the actual WASM imports and browser geometry to verify
card projection, accessible expansion, calendar boundary cells, delegated clicks
and recovery after failed or oversized capability calls. Retired script routes
must return 404, and no loader may request them.
Test fixtures use named scenario helpers, explicit record interfaces and ordinary
loops for setup and cleanup. `test_support.ts` provides small timer, paint and
manually completed response helpers; the tests do not need a generic fixture
framework. `native_adapters.ts` maps historical fixture names to owner paths in a
plain table and resolves owners lazily, preserving startup order and temporary
service replacements. Compile-time checks deliberately retain the few generic
contracts needed to detect lost controller types and match the native bridge.
It never uses the running Lab or the user's browser profile. Like the C suite,
it uses `tests/test_config.json`; the browser test has its own source-path entry.

For an opt-in performance report, run `MARS_LAB_PROFILE=1 make -j1 DEBUG=0 lab-browser-test`
from the repository root. Output includes `BROWSER PASS: PROFILE` followed by a
JSON report: startup request counts, encoded message sizes, median encode/decode
times and host-callback counts for scalar, native-result, table and long-text
workloads, including larger table and text messages. It also reports synchronous
decode time, asynchronous submission time and total asynchronous completion time,
and counts requests for a repeated evaluation. This uses the same
private fixture, not the running Lab. Timings are observations rather than test
thresholds; run the ordinary browser suite separately to verify correctness.

The bridge combines child lookup with type lookup, copies UTF-8 directly into
WebAssembly memory and creates/attaches decoded values in one host call. Returned
wire buffers remain owned copies so subsequent operations cannot overwrite an
in-flight request. Town display metadata arrives with the native catalogue, so
selector population needs no additional formatting request or browser cache.
Stale-selection guards still protect asynchronous legacy saved-town matching.

### Background codec jobs

Response bodies of at least 128 KiB are decoded by a dedicated module Worker;
smaller responses and synchronous local-state operations retain the direct codec
path. The initial profile measured roughly 34 ms per encode/decode round trip for
a 601,026-byte structured message, compared with less than 1 ms for a typical small
result on the development machine. Timings vary by hardware and workload: worker
dispatch improves UI responsiveness, not necessarily total completion time.

`wasm/src/lab_jobs.c` owns admission, FIFO selection and non-reused completion
tokens. At most eight queued/running jobs and 8 MiB of retained input are admitted,
with an 8 MiB per-message transport limit. Queue overload rejects explicitly.
Successful plot replies carry the SVG only in `presentation.calculus.plot.svg`;
the redundant top-level `plot_svg` and raw worker transcript are omitted at the
HTTP boundary. Native in-process results remain available for diagnostics and tests.
If a response still cannot be encoded, the server returns HTTP 500 with a bounded
Protobuf diagnostic instead of an untyped failure response. Worksheet storage
retains its separate 4 MiB limit; codec worker memory is bounded to 32 MiB.
Each job has a 30-second deadline including queueing and worker startup. Abort
signals cancel queued work; cancelling running work terminates its worker. Late
messages from a replaced worker cannot complete a newer request. Startup errors,
decode errors and deadlines reject promises and release their admission budgets.

The thin `js/jobs.js` adapter owns browser Workers, promises, timers and transfers.
`wasm/src/lab_job_worker.c` selects startup, serial dispatch, completion,
cancellation and closure through an opaque per-pool phase and explicit host
effects. It rejects out-of-order replies, duplicate readiness announcements and
non-matching tokens without truncating fractional or oversized identifiers.
An invalid reply fails the running and queued jobs; cancelling just the running
job preserves queued work and starts a replacement worker when needed. Closed
controllers cannot be reopened by late events. JavaScript retains the Worker
identity check so callbacks from a replaced browser object cannot enter the
current controller.
`js/codec.js` supplies the shared host-value bridge; all Protobuf validation remains
in C. `js/codec_worker.js` loads the codec-only `wasm/lab_codec.wasm`, with fixed
32 MiB private linear memory and no DOM imports. There is one lazily started worker
per page, reused between jobs; no `SharedArrayBuffer`, atomics, pthreads or blocking
UI waits are introduced. Input buffers remain caller-owned and are not detached.
Transferred decoded objects are still subject to the existing request-token checks
before publication. The admission limit bounds input retention, not total browser
heap usage. All native codec node and depth limits remain in force.

No payloads are persisted or sent to a service by the worker. It fetches only its
same-origin code/module assets. A browser that cannot start module Workers reports
an error for large responses rather than silently decoding them on the UI thread.
Page teardown closes the queue; back/forward-cache suspension preserves it.
The browser tests exercise queue/byte limits, stale tokens, FIFO order, malformed
messages, cancellation, worker startup failure, deadlines, shutdown and recovery.

### Browser implementation layout

`index.html` holds the page structure; startup configuration is fetched from
`/bootstrap` over Protobuf rather than embedded in a JSON script block.
`index.css` imports the styles in their deliberate cascade order;
keep that order when maintaining the component files. No CSS bundler is required.
The styles are divided into:

- `theme.css` and `layout.css`: colours, decorative background, page shell and editors.
- `worksheets.css`: calendar/almanac layouts, tables and basic mode fields.
- `dates.css` and `forms.css`: date picker, local calendar results, input states and selection menus.
- `bindings.css`, `mobile.css` and `buttons.css`: binding controls, mobile access and shared buttons.
- `results.css` and `help.css`: result rendering, help cards and visibility utilities.
- `responsive.css`: tablet and phone overrides.
- `skins.css`: theme palettes and surfaces, applied after responsive styles.

The theme sets a 16-pixel root size so headings, controls and spacing share the
body text's base scale even with an enlarged browser default font. Browser page
zoom still scales the whole interface.

On phones in portrait or landscape, a compact **Mode** button names the current worksheet. Open it to show
the seven choices directly beneath the selector, covering the controls below
without moving the worksheet; selecting one closes the menu. Landscape uses four
columns so all seven choices fit on a short screen. Larger
screens retain the mode tabs. Precision controls stay beside the mode selector at
every width and never wrap underneath it. A compact, labelled precision
slider shows the significant-digit count on both phones and wider screens.
Its thumb is positioned on a linear 53–6656-bit axis: 53 bits is the left limit,
6656 bits the right limit, and intermediate precision is positioned proportionally.
Track clicks and arrow keys select the preceding or following offered precision
(53, 106, 192, then 64-bit steps); dragging selects any whole-bit precision in the
range. Custom values within the range keep their exact position. Higher custom
precision remains available, with the slider clamped at its right limit.
Showing that clamped thumb does not alter the custom precision. The first slider
interaction adopts 6656 bits; subsequent clicks take ordinary steps, such as
6656 → 6592 → 6528 bits when moving downwards. Clicking the thumb itself also
adopts the maximum before any further movement.
Custom decimal precision round-trips without an extra displayed digit; for example,
requesting 24 digits selects 79 bits and displays 24 digits.
The header and decorative background are reduced, editors
use a 16-pixel font and phone card action buttons use a compact 36-pixel minimum height
with rounded rectangular styling. Worksheet actions use a smaller 32-pixel minimum
height with reduced horizontal padding and wrap at their natural widths,
and binding actions sit beside the value rather than adding a full-width row.
Date-picker buttons use a clear vector calendar icon and flat styling, integrated
with the date field on narrow screens; they and editable fields retain their
larger touch targets. Result cards
are never removed merely because the screen is narrow: Expression, Function,
Run output, numerical values, diagnostics and calendar cards remain available
when their native result state calls for them. Copy, zoom and expansion controls
wrap inside each card. Wide mathematical content and almanac tables scroll
within their own containers rather than widening the entire page.

Each result card displays its own content magnification beside its zoom controls.
Changing that magnification preserves the worksheet status and precision in the
page header; the card percentage does not represent browser zoom.

Equation, Differential Equation, Integrator and Datetime instructions appear in
Help rather than as introductory paragraphs within the workspace, on both desktop
and mobile. Help covers notation, bindings, numerical starting values, Bound/Free
rows, integration examples and GMT offsets. The workspace retains the controls
and calculation status messages.

Datetime starts with the selected date, followed by the holiday jurisdiction,
date range and observer. On narrow screens, lightly separated field groups and
rectangular controls avoid nested panels and oversized pill-shaped selectors. Julian Day Number and calendar
year share a row on tablets; phones hide these secondary inputs and their labels,
retaining the selected date and every calendar result. Larger screens retain both fields.
Phones keep the GMT offset control and use quieter sentence-case labels
and compact From/To rows. Date inputs incorporate a vector calendar button with
an accessible name. Touch layouts suppress lingering hover tooltips while
retaining hints for keyboard-focused buttons.
On phones the date picker has its own full-screen view, including in landscape,
regardless of the date input's scroll position. The worksheet and its header are
hidden until the picker closes. The month selector uses the same themed menu as
other Lab controls, including on iPhones. Its dropdown opens directly beneath the
month selector with matching edges, above the year controls. Its twelve choices
use two to four columns to fit the selector's width, with the selected month
highlighted in the skin's accent colour. Portrait phones place the month
and its navigation arrows on the first row, with an editable year and year-step
buttons on a separate second row. Portrait date choices stay a compact 44 pixels
high, with evenly spaced rows filling the available height and **Now** and **Close**
at the bottom. Landscape brackets the month selector with its navigation arrows,
followed by the separate year controls in one compact header. The full-width
calendar fits all six weeks without scrolling, with **Now** and **Close** at the bottom;
date cells adapt to the available height and retain even spacing without growing
beyond 44 pixels. Navigation and action controls are 36 pixels high in landscape
and at least 44 pixels high in portrait. Larger screens retain the anchored popup.
Phone navigation, calendar group headings and field labels share a 12-pixel type
size; non-editable calendar selector buttons use 14 pixels. Editable fields stay
at 16 pixels to avoid focus-triggered zoom on iPhone.
Almanac evaluates automatically when a control selection changes or a field edit is
committed (for example, by pressing Tab). Its Evaluate button is hidden; other modes
retain theirs. Selecting a different mode restores its saved inputs and result cards.
It starts an evaluation only when that mode has no retained result; returning to a
completed worksheet reuses its result and plot view. An interrupted Almanac calculation
restarts when its completed worksheet is unavailable. Mode-entry evaluations preserve
Back and Forward history; selecting the already active mode does not evaluate again.
Globe location selections also evaluate automatically.

The Almanac header's Copy button copies the visible globe as a PNG, including
its vector overlays, place labels and observer marker, rather than the hidden
expression editor. It preserves the displayed camera and does not request fresh
shoreline data. Image copying requires browser clipboard-image support and
clipboard permission; result cards retain their separate copy actions.
The Almanac worksheet's **Copy** button copies its displayed latitude and longitude,
in that order, using degrees and minutes separated by a comma.

The left-hand Almanac card includes an observer globe, initially centred on the
entered town or coordinates. Drag or use arrow keys to rotate; scroll, pinch or
use the plus/minus controls to zoom. Town markers appear at closer scales. Select
a marker to choose its town, or a point on the globe to use custom coordinates.
Enter selects the centre point. Town markers apply the selected town's reference
elevation; custom points preserve the entered observer altitude. Both preserve
camera orientation and zoom, including after asynchronous country lookup and
evaluation. Selecting a location through the dropdown still centres the globe.
“Centre on observer” returns to the entered location without resetting zoom.
“Borders: off/on” optionally adds indicative shared country land borders. Visible
regions load asynchronously; enabled borders remain visible throughout the supported 1×–4096× zoom range
at constant opacity and disappear only when switched off or outside the visible region. The last bounded
native region remains cached, so switching back on reuses it immediately when suitable. Zooming in beyond
1.5 times the cached request zoom selects a smaller region to avoid repeatedly projecting world-wide geometry;
zooming out requests wider coverage when necessary. Identical
in-flight requests are shared rather than restarted. Administrative coastlines are not drawn.
Stationary borders use an SVG overlay with a one-CSS-pixel, non-scaling stroke.
During travel, a separate world layer uses native-generated GPU line geometry,
so enabled borders remain visible throughout rotation and zoom. The worker prepares
at most one million short spherical segments (24 MB of vertex data); the GPU cache
is reused across journeys. GPU shaders clip the hidden hemisphere without generating
SVG on each frame. Native WebAssembly owns the segment array and projects it using
the globe camera, including roll, clipping at the horizon and viewport. Long arcs
are subdivided according to zoom; unchanged camera frames reuse the path. Requests
are cancellable and bounded to 250,000 segments; malformed or oversized data cannot
replace the accepted geometry. Missing border data do not disable observer selection.
The `/almanac-borders` endpoint accepts `format: "segments"` for decimal geographic
segments. `lab_globe_borders_load`, `lab_globe_borders_path` and
`lab_globe_borders_clear` own, project and release this display-only WASM cache;
`lab_globe_borders_mesh`, `lab_globe_borders_vertices` and `lab_globe_borders_shader`
prepare the worker's packed travel layer and its native-owned shader sources.
The worker releases its temporary geometry after transferring the vertex buffer.
Input and generated path text each have a 16 MiB ceiling. Path storage grows with the
visible output rather than allocating that ceiling for every frame, leaving room
for world-wide border geometry alongside the other application caches.
`lab_globe_borders_load_region` publishes geometry and coverage atomically;
`lab_globe_borders_covers` makes the geographic reuse decision in WebAssembly,
including longitude wrapping. JavaScript only coordinates transport and display.
The selected jurisdiction field shows its name and flag without a redundant hover tooltip;
town and globe tooltips remain available.
The status line omits precision in DateTime and Almanac. Both use the same independent
home-origin card: current Moon image, today's sunset and sunrise, current local date/time
and the setup jurisdiction's available flag. The origin comes from calendar setup's
singleton location, coordinates and timezone, never the worksheet or browser language.
The compact header groups the Moon and solar clocks on its first row, with local date/time
and flag below. The clock explicitly shows its GMT offset and omits fractional seconds.
On desktop, both calendar modes align the top of this card with the Mobile button;
mathematical modes retain their existing header layout.
The page title stays top-aligned with the same responsive top padding in every mode,
independently of status-card height or subtitle wrapping.
Wide calendar layouts place this pair beside the toolbar's unused right-hand area,
reducing the gap above the result panel; narrower layouts retain normal document flow.
Mobile layouts (900 pixels wide or less) omit the home-sky card entirely.
Native ephemerides supply the current Moon's phase and home-relative orientation. Solar
clocks use the same accurate rise/set engine as DateTime, including topocentric position,
solar radius, standard horizon refraction and the setup origin's elevation. Times are
rounded to the nearest minute without an approximation mark. Zoneinfo conversion at
each event and local-date matching retain midnight and daylight-saving behaviour.
The selected-observer strip uses the same solver on its GMT date. Polar conditions and
unavailable ephemerides remain explicit; there is no approximate fallback. These are
standard-horizon predictions, not a model of local terrain or actual atmospheric variations.
An absent setup origin is reported rather than guessed from a dropdown.
The browser fetches opaque native markup from `/home-sky` on startup and once per minute;
no browser astronomy is performed. Refreshes do not overlap and stop at page disposal.
Between refreshes, the home clock advances each second from the server instant using
the setup timezone. This local tick performs no worksheet calculation or network request.
Transient transport failures retain the last reading. Worksheet selections and weather
requests do not change the home card or trigger extra home calculations.
Switching modes resets the status immediately; mathematical modes never retain
the previous calendar's sky image or text while waiting for their next result.
Returning to a retained calendar result restores its sky strip alongside the cards,
without requiring another evaluation.
Displaying this card does not require a worksheet calculation.
Mode-switch input focus preserves the page's scroll position; entering Almanac does not
scroll down to the date controls below the globe.
The detailed shoreline remains unchanged. These generalised boundaries are not
surveyed or legally definitive.

Browser/native responsibility audit: globe marker collision admission, selected-label
clamping, viewport projection and coordinate formatting now run in WebAssembly.
`lab_globe_markers_begin` resets a fixed, approximately 44 KiB direct-indexed bitmap;
`lab_globe_markers_place` admits each candidate through its serialised native owner.
The collision grid is no longer represented by JavaScript string-key sets or cell arrays.
Candidate ordering is unchanged: this migration does not yet prioritise capitals.
Nearby-town query reuse also uses native geographic coverage, including longitude
wrapping across the date line, through `lab_globe_nearby_covers`.
JavaScript retains DOM-node indexes, event subscriptions, request cancellation,
opaque native-result metadata and GPU/browser layout plumbing. Those collections
are not evidence of JavaScript performing algebra or geographic computation.

When the selected position is confidently on land and its country can be identified,
the observer tooltip and AstroNav Navigation Almanac card show its country name
and an offline flag. Both come from the jurisdiction catalogue, joined by the
geographically resolved ISO code, not the form's jurisdiction choice. Missing
flags leave the name readable; uncertain or sea positions do not inherit a country.
Only the Location row's flag in the summary card offers an enlarged preview on
hover or keyboard focus. The preview is fourteen times the displayed flag's width
and height (336 × 252 pixels), scaled down proportionally on narrow or short
viewports. It reuses its animated artwork with the same cycle and fades, and respects
reduced-motion preferences. It prefers the space above the flag when it fits in
the viewport at the current scroll position, otherwise falling below. It can
overlap both the summary and worksheet cards without being clipped. Escape dismisses it. Other flag displays
are unchanged.
Click or tap the Location flag to open a large modal artwork viewer. **Zoom in** and
**Zoom out** magnify the same SVG up to eight times its fitted size; scroll to inspect
individual details, or choose **Fit** to see the entire flag. **Close** or Escape returns
to the worksheet. Keyboard activation and flag animation remain available.
Hold **Alt** to show the jurisdiction flag in the Almanac Location card, its hover
preview and its open detail viewer. England, Wales, Scotland, Cornwall and Northern
Ireland show the Union Jack. The Isle of Man, Jersey and Guernsey retain their own
flags. Other regional flags show the country resolved for that location. Release Alt, or switch away
from the window, to restore the ordinary artwork. The card's regional animation
continues underneath; names, jurisdiction selections and other flag displays do
not change. Offshore artwork remains unchanged.
Confirmed sea and coastal-water points without an identified jurisdiction use the jurisdiction
database's `ZZ-SEA` vector emblem: gold Pioneer-plaque-inspired linework on dark green,
with clothed African-Caribbean figures. The card, observer tooltip and selected jurisdiction
control share this artwork; the card retains its enlarged preview. The artwork uses
scalable paths rather than an embedded bitmap. It is a display emblem, not
a national flag: `ZZ-SEA` is an internal artwork key and never a selected or saved
jurisdiction. Coastal water retains its classification and does not gain sea-horizon dip
from displaying the emblem. An identified country's flag takes precedence; inland water,
land and unknown geography do not acquire the emblem. The `/offshore_flag.svg` endpoint reads the SVG through the
jurisdiction API; it does not read a runtime asset file or fall back to one when
the database artwork is missing. `make update-mars-db` installs the artwork into
an existing database without rebuilding towns or calendars.
Only the exact local image path is permitted alongside the
existing embedded SVG flags; arbitrary image URLs remain rejected. The original
design and generated adaptation are recorded in the visual-asset provenance guide.
Town-marker tooltips also display an offline flag, using the town's catalogue
jurisdiction country code rather than a coastal geometry hit-test. Broad UK (`GB`)
town entries carry a separate native display code resolved from the country boundary
layer: English locations use `GB-ENG`, and Welsh and Scottish locations retain their
own codes. Catalogue grouping and selection keys are unchanged. The display code
survives native town caching and is shared by markers, town menus and observer tooltips.
If geography is unavailable, the existing catalogue code remains the fallback.
Hover and keyboard focus load artwork asynchronously; text appears immediately. The tooltip controller
keeps at most 32 country entries within a 1 MiB string budget, cancels obsolete
requests and never attaches a flag to every town in the catalogue. Missing artwork
leaves the textual tooltip usable. Custom observer positions still require the
independent geographic lookup described above.
Custom-point selection, its marker and Shift-hover share an in-flight country
lookup for identical coordinates, including the resolved jurisdiction code. A
cached point can update the dropdown without another database request. Cancellation
of one consumer does not interrupt another consumer of the same lookup.
Update globe geometry with `make update-globe-db`, and refresh flag metadata with
`make update-mars-db`, then restart the Lab. See the
[jurisdiction guide](jurisdiction.md#country-names-and-flags) for ownership and licensing.

The globe always uses Natural Earth, including when reopening or navigating saved
history. There is no display-style toggle. History contains camera orientation and
zoom, not a map-style selection, so existing entries need no database migration.
Close views combine photographic colouring with visible-window coastline vectors
from the installed shoreline database. Space is black with faint stars.
“Lat/long: off/on” toggles a subtle latitude/longitude grid, initially off. Grid spacing
becomes finer as the globe is zoomed in, with a continuous fade between adjacent intervals.
Native policy accounts for the canvas width as well as zoom; the GPU suppresses meridians
where their projected spacing would merge near the poles. Toggling the grid does not
change the observer or evaluate. Grid and border toggles remain available during a
journey and update the overlays without stopping or restarting camera travel.
One left click on a town immediately applies its observer location; one left click on
the globe selects a custom point. Both start evaluation once and preserve entered
observer elevation. Small pointer movement is tolerated; dragging, cancelled gestures
and right clicks do not select a location.

The surface uses NASA's July 2004 Blue Marble: Next Generation image with shaded
topography and bathymetry at every zoom level. The 2048 × 1024 overview and
8192 × 4096 global detail textures are area-resampled from the same source as
the full-resolution local tiles, avoiding a change of colour or season on zoom.
All images are bundled locally, with no external imagery requests. This fixed
reference imagery does not affect land/sea classification.
See the [imagery notice](../THIRD_PARTY_NOTICES.md#nasa-blue-marble-globe-imagery)
for source, credit, reuse terms and checksum.
At 2× zoom, Natural Earth asynchronously loads the bundled 8192 × 4096 version
as PNG, replacing the overview only after a successful GPU upload.
That provides four times the linear resolution and sixteen times the pixels.
The upgrade is requested on closer zoom, with large uploads deferred until a
history journey has finished. A successful upgrade is retained for the globe instance.
Graphics limits or allocation failure select 4096 × 2048 where
possible, otherwise the existing overview remains available. The full texture uses
128 MiB of GPU storage, plus temporary image decoding memory; no extra WASM memory
or build-time image-processing dependency is introduced. This is still global
reference imagery, not street-level satellite tiles.
From 6× zoom, a local four-tile patch adds the 21600 × 10800 NASA Blue Marble:
Next Generation image for July 2004, with shaded topography and bathymetry.
Its source has 2.64 times the linear resolution and about seven times the pixels
of the 8192-pixel image. Each of the 72 bundled tiles is 1800 × 1800 pixels;
tiles are stored as lossless PNGs. The NASA source was already JPEG-encoded; PNG preserves its decoded pixels without
recovering lost detail. The regional Sentinel photographs are generated directly
from their satellite rasters. They are served locally, including when offline.
An additional global grid uses NASA's eight full-resolution July 2004 GeoTIFF quadrants with
topography and bathymetry: 86400 × 43200 source pixels, nominally 500 metres per pixel. The offline
`tools/mars_lab/texture_global.c` utility splits these into 1,152 lossless 1800-square PNGs without
resampling, checking the written pixels against the source before discarding a downloaded quadrant.
Each tile covers 7.5 × 7.5 degrees. Native surface planning selects this grid when its extra detail improves
the requested output; broad views retain the lighter grid. Regional Sentinel photographs still supply
the closest detail. Both source grids use the same bounded GPU and decoded-source caches, and older databases
without the additional grid continue using the original tiles. Source GeoTIFFs are preparation inputs,
not runtime dependencies. `make release` imports a changed prepared manifest even when the managed-data
revision is unchanged, retaining matching PNG rows and the other geographic layers.
The prepared Sentinel-2 catalogue contains 5,358 regional images covering the UK,
Ireland, Denmark, Netherlands, Italy and the requested Mediterranean and Atlantic
islands, mainland Portugal and Spain, coastal Svalbard and Cape Peninsula. It also
includes mainland France, New Zealand and its offshore islands, Finland and Åland,
Sweden, Norway, Iceland, and the requested areas around Brisbane, Sydney, Melbourne, Perth,
Mooloolaba, Maroochydore, Canberra, Cairns, Alice Springs and Gold Coast.
Cyprus and the Cairo area have regional coverage at the same resolution as Spain,
including broad approach images and overlapping detail tiles. Egyptian coverage extends
across the Nile Delta to the Mediterranean coast, from Alexandria through Rosetta and
Damietta to Port Said; along the whole Suez Canal through Ismailia and the Bitter Lakes
to Suez; and along a narrower Nile corridor south through Beni Suef to Minya.
Egyptian overview and detail photographs share one offline RGB colour balance against
the global NASA reference, reducing the bright desert mismatch. The manifest records
the gains and original content digests. Transparency and geographic coverage are
preserved; colour balancing does not recover highlights already clipped in the source preparation.
Offshore pixels remain transparent; the existing sea photograph supplies their colour.
Spain, Svalbard and most of this latest expansion use reduced-resolution 1800-square images;
earlier regional coverage generally uses 3600-square images. Sydney's four tiles now use
3600-square images rebuilt from the original Sentinel rasters, giving approximately
10–13 metres per pixel instead of 20–26 metres. Remaining missing observations are
transparent. `make release` imports the approximately
39.2 GiB PNG package; only photographs
needed for the current view are loaded, using the existing bounded caches.

The fallback `lab_globe_photo_patch` planner wraps longitude at the date line and
clamps tile rows at the poles. This fallback retains at most four decoded tiles
and one 3600 × 3600 GPU patch (about 49.4 MiB each), plus transient replacement
storage. Devices whose texture limit is below 3600 retain the existing image.
Downloads and decoding are asynchronous; failed or cancelled work cannot replace
the last complete patch. New patches load after movement settles, keeping uploads
out of history flights. The shader blends the patch edges and zoom transition;
surveyed shorelines remain independent, and ice comes from the same reference image.
This is fixed reference imagery, not live imagery or selected-date vegetation.
The optional `tools/mars_lab/texture_tiles.c` maintainer utility reproduces the
tiles from the credited NASA source using libjpeg and zlib development files. It is not
part of ordinary builds or releases; no image-processing installation is required
to run the Lab. Source URL, checksum and attribution are in the imagery notice.
The optional `tools/mars_lab/satellite_tiles.c` maintainer utility plans regional
coverage from a source catalogue and country outline, then reprojects downloaded
GeoTIFF bands directly to lossless RGBA PNG using the GDAL C API. It uses earlier
quarterly observations to fill gaps and leaves remaining missing observations
transparent. Rendering writes checksummed per-tile checkpoints and verifies them
before resuming. Its output requires validation and manifest installation before
the Lab uses it; GDAL is not a runtime dependency.
An existing tile is reused during planning only when its recorded valid observations
cover every pixel and its dimensions meet or exceed the requested resolution.
Matching rectangular bounds alone are insufficient: an earlier
country's sources may leave transparent gaps in its neighbour's part of the tile.
Its remote rendering mode reads bounded Cloud-Optimized GeoTIFF windows instead of
downloading complete source archives. An in-memory R-tree selects intersecting RGB
sources for each output tile. The optional shoreline argument applies coastal
transparency before the tile's checksummed checkpoint is published. Inland waters
remain in the imagery, and absent observations remain transparent.
The native `satellite_fetch` utility retrieves paginated source metadata with
bounded retries. `satellite_batch` supervises explicit JSON jobs, writes progress
atomically and sends local desktop notifications every fifteen minutes and at
phase boundaries. Optional notification commands have a five-second deadline and cannot hold up the batch
indefinitely. It verifies a complete candidate catalogue before publishing
immutable image links and then replacing the source manifest. It leaves installed
databases untouched, ready for the user's subsequent `make release`.
Jobs may supply `pyramid_builder`, `block_log` and `publication_marker` to prepare
their image blocks before reporting readiness. The builder's `--plan plan.json`
selector prepares only the listed regional slots, without recreating older
installed preparation copies. A digest marker written before manifest publication
allows an interrupted job to resume block preparation after its catalogue is published.
The requested mainland France batch uses Spain's 1800-square preparation setting;
previously prepared higher-resolution Corsican images are retained.
Extended coast-masked catalogues preserve earlier masking statistics under
`coastal_mask.previous_catalogue`, report the new regional `masked_bytes` total
and retain `coastal_mask_identity` on each newly prepared region.
The companion `satellite_catalogue.c` native preparation utility validates the
checksummed render outputs and combines their metadata into an installable package.
It preserves NASA and Copernicus attribution and publishes the manifest only after
every image passes validation. The database importer then replaces imagery in a
transaction, preserving geographic layers, saved settings and location history.
From managed revision 16, compatible updates retain previously validated PNG rows
whose dimensions, encoded lengths and content digests match the new manifest.
Only new or changed photographs are read and inserted; the small coverage index
and complete provenance manifest are refreshed together. The progress bar counts
all tiles checked. This avoids rebuilding the full image database for a small
regional upgrade. Older formats retain the complete staged rebuild, and a full
integrity check still validates every installed PNG's contents.
Its `--repair-overviews` mode accepts an existing package and a new output directory,
optionally followed by west, south, east and north degrees to limit the repair area.
An R-tree selects intersecting detailed images, which are resampled to fill transparent
overview pixels. Existing observations and source gaps remain unchanged; no new downloads
or drawing-time processing are needed. Original files remain untouched, even when the
candidate package initially shares their hard links. The completed manifest records
updated PNG checksums, sizes, observation counts and repair provenance before publication.
Gaps without detailed observations remain transparent and require additional source coverage.
Before publishing a catalogue, check all its overviews, including overlaps between
batches for neighbouring countries and islands. A rectangular footprint does not
prove complete observations: a gap in an overview can expose the blurred global
photograph at wider zooms even when detailed tiles cover the same ground.

Once the requested longitude and latitude spans are each at most 30°, the
photographic globe uses fixed 512-square geographic cells from the **globe database**.
Cell keys describe geography and resolution, independently of the camera window.
Panning reuses those cells directly through a WebGL atlas instead of rebuilding a
large photograph of each new view. A small indirection texture selects the finest
resident cell or its cached lower-resolution ancestor. Sparse refinement nodes retain
finer resident cells through larger zoom-outs, rather than dropping them after two
resolution tiers. Coverage and detail are measured on the final sparse leaves,
including those finer retained cells. A fully cached fine mosaic therefore does
not request lower-resolution replacements after zooming out. Every displayed cell
is protected before neighbouring work is selected. Offscreen padding and destination
preparation cannot displace the only visible copy of a region. A full atlas defers
speculative work; a complete broader replacement can reuse a finer slot only when
it covers that entire cell, so the replacement does not uncover a hole. Sharp cells remain visible
while adjacent cells load; a coarse regional overview cannot replace them during
a river-mask handover. The initial globe, towns and observer selection never wait
for photographic refinement.

The native `lab_texture_cache` service owns cell keys, page selection, visible-cell
pinning, byte accounting and LRU eviction through `dictionary_t`. Its photographic
page describes 256 spatial root cells and a centre-first next request. Populated
resolution bitsets avoid searching empty cache levels. A stationary view
rounds the chosen 510-pixel geographic core up to meet display pixel demand, avoiding
extra enlargement of a smaller prepared image. It requests that detail immediately,
using the resident world image as its background.
It does not wait for coarse photographs at the view edges. During travel, missing
coverage first loads a broad parent up to two levels below the requested detail,
with initial cells limited to 5.625° where the requested scale permits, then refines it.
Displayed fine cells and the ancestors supplying uncovered areas stay protected, so
zooming out does not uncover an avoidable low-resolution gap. Prefetch is
limited to half a cell beyond the current view on larger caches; caches with fewer
than 32 slots load visible cells only, avoiding repeated offscreen eviction. During
dragging, the existing native camera prediction directs prefetch towards the next
view once current detail is complete, ahead of padding behind the camera. Missing
visible detail always takes priority. Free slots use a
stack and protected slots use a bitset. `lab_photo_source` supplies exact pixel
crops and stable source-block keys. The [image module](image.md) supplies the reusable
pyramid, coverage and prepared-block PNG decoder through WASM; JavaScript performs browser storage
and graphics calls. The renderer still uses eight texture units. The photographic
atlas retains at most 64 one-MiB cells, or 16 cells on a smaller graphics budget;
its geographic lookup texture occupies 16 KiB, including bounded sparse children.
The native revision changes only when lookup contents change, so ordinary camera
redraws reuse the GPU table instead of uploading it again every frame.
Within each fragment, coastline correction and river colouring reuse the existing
photographic sample rather than resolving the atlas repeatedly for the same point.
The spatial root expands as necessary to cover the entire viewport at high display
densities, while the requested photograph detail stays the same. Coverage is measured
against the whole view, so cropped edges cannot be reported as fully loaded. Offscreen
padding is omitted when its grid would exceed the slot budget; this prevents a large
view from continuously evicting and reloading its own neighbouring cells.
The GPU carries geographic degrees directly into the detailed photographic lookup
and calculates fractional texture positions relative to the small current page.
Aligned global page indices are rounded to integers before adding the local phase,
including when sampling a cached ancestor. This avoids close-view rounding errors
from converting through a whole-Earth UV coordinate or taking the fractional part
of a large global tile index. Longitude wrapping and cell gutters remain continuous.
Retained photographic patches and river masks also receive geographic positions
directly, avoiding repeated conversions through the coordinates of the world texture.
Each 512-square GPU slot contains a 510-square geographic core and a one-pixel
overlap on every edge. Native crop planning includes those neighbouring pixels,
with longitude wrapping and polar clipping; the shader filters through the overlap
instead of exposing a bright or dark tile seam. Existing cache entries have a
different identity and are rebuilt using the corrected edge sampling.

Where regional photographs exist, fixed cells contain those photographs with
transparent gaps. WebGL supplies the already resident global image underneath;
the worker does not fetch and decode another NASA tile for each regional cell.
Bounding rectangles do not prove image coverage: an overlapping photograph may
have transparent observation gaps, including large gaps near a neighbouring
country. The native planner retains those potentially useful backgrounds. The
worker draws the finest photographs first and places each required background
behind them. During its existing pixel preparation pass, WASM checks actual alpha
values; once the composed cell is fully opaque, deeper backgrounds are unnecessary.
This preserves Finnish imagery beneath incomplete Norwegian coverage near Inari,
without letting a coarse image paint over detail already supplied by a finer one.
The corrected composition has a new cell-cache identity, so previously cached
holes are rebuilt while decoded source pixels remain reusable. Windows wider than
six degrees use the global source grid, avoiding a truncated regional source list.
Unobserved areas retain the global image, and cells without regional coverage can
still use the finer NASA source tiles. Existing opaque cached cells have a separate
identity and cannot be mistaken for the new transparent cells.

Prepared sources use the [source-block pyramid](globe.md#prepared-photographic-source-blocks).
Native metadata marks complete pyramids; the C image module in WASM selects their resolution and exact
content-addressed block URLs. The worker fetches and decodes only the intersecting
514-square PNG blocks, with at most two operations in flight. PNG decoding runs in C/WASM;
the browser creates graphics resources from the decoded RGBA bytes. It reuses resident
or asynchronously persisted raw blocks before requesting encoded data. Catalogue
identities exclude unrelated database changes and preparation progress. Wider
empty views fill parent coverage first; displayed fine cells remain visible.
Overview parents fully hidden by detail are eligible for normal eviction and do
not keep displacing useful neighbours. GPU storage limits remain unchanged.

For sources not yet converted, a dedicated worker can prepare the next source PNG while the current one is being
drawn. Read-ahead is limited by native admission to one additional photograph of
at most 2048 square (16 MiB), keeping at most two PNG reads or decodes in flight.
It splits the source into
the needed 512-square cores with one-pixel gutters and queues their raw pixels for
background persistence. WASM chooses a stable decoded resolution from the actual
destination pixel demand. A photograph occupying a small part of a broad view
therefore uses a small working image, rather than dozens of full-resolution blocks.
Native planning of the visible crop visits and returns only intersecting source
rows and columns, avoiding construction and transport of unused block records
during dragging.
Decoded photographs and needed blocks share one 128 MiB cache. This permits the
six overlapping 16 MiB photographs of a typical close view to coexist, rather
than repeatedly evicting and decoding one another as neighbouring cells load.
The GPU atlas keeps its existing budget. Resident photographs
are drawn directly using native crop coordinates, without keeping duplicate block
bitmaps or waiting for raw-cache reads. New source blocks still enter background
persistence; a bounded native dictionary tracks queued or saved blocks without
duplicating their pixels, and dropped queue entries remain eligible for saving.
WASM retains a whole photograph only up to 16 MiB. Larger coastal overviews retain
their needed blocks instead, so one 3600-square image cannot evict nearly the entire
neighbourhood. Native read-ahead also permits the narrow shared gutters between
neighbouring source images, up to one sixteenth of the smaller destination area.
Substantial overlaps remain deferred until actual alpha coverage is known; a
gutter overlap cannot force every neighbouring PNG to load in sequence.
Queued source Blobs also have a native dictionary index: a raw block
can be read immediately before its disk write completes, without another PNG
download after the whole photograph is evicted. These are references to the
existing bounded write queue, rather than additional copies of its pixel data.
Completed geographic cells also remain readable from that queue while their
disk write is pending, avoiding reconstruction during a quick revisit.
Adjacent cells can reuse new parts of a resident
photograph without another PNG read or decode. One background job can retain a
snapshot of the decoded photograph and cache its remaining source blocks, one at
a time during idle gaps. This avoids another full PNG decode when a
later view needs a previously unseen part of that same source. The job yields
between blocks and never runs on the drawing thread. It retains at most one
additional decoded image of at most 16 MiB, plus a 514-square scratch canvas. Native
dictionaries track completed sources; a missing raw block invalidates that marker
so evicted data can be cached again. Unavailable storage skips this extra work.
Resolution-specific source keys preserve finer detail on zoom-in. Before another
decode, native source planning probes the minimum adequate tier and then the
sharper cached tiers using dictionary lookups. A whole resident image, or every
intersecting source block across the resident, queued and persistent caches, can satisfy the
request. Crop coordinates are remapped to the reused tier. One missing block
rejects that tier, and lower-resolution data never satisfies finer demand. Zooming
out therefore reuses already decoded sharper pixels instead of necessarily
reading the same PNG again at a smaller size. The standalone source planner
remains independent of cache state, and worker restarts can reuse persisted blocks.
When a close crop requires the original pixels, both 1800-square and 3600-square
sources select their original tier, including prepared blocks. Further magnification
cannot recover detail beyond the source photograph's ground resolution.
When resident pixels do not suffice, one bounded key-range read of the persistent
metadata index supplies up to 512 content addresses; it does not load image Blobs.
Native dictionaries then choose an adequate stored tier. The worker reads and
validates only its required raw blocks, so restarting the browser does not force
another PNG decode merely because the next view uses a different resolution.
Initial coverage stays within 5.625-degree cells for views requesting that scale
or finer, avoiding large photographic requests far beyond the current map.
A complete geographic cell is uploaded as premultiplied
RGBA without another image decode. Prepared PNG blocks are validated and decoded
in WASM by marslib's image module. Older whole-photograph catalogues retain the
browser decoder, which decodes directly to the selected resolution. Encoded input,
temporary codec allocations, upload buffers and
driver allocations use additional temporary memory.
Source reads have an eight-second timeout; finishing useful source blocks does not
hold up the animation thread.
Visible cells publish before optional disk writes finish. One active write and a
ring of at most 24 pending browser Blobs use less than 26 MiB; older queued work
yields to the newest view under pressure. Only one queued pixel write is submitted
at a time. While imagery loads, a timer submits one asynchronous write every
100 ms, without waiting for the journey or loading queue to become idle. Drawing
never awaits those writes, and new requests do not cancel the write timer.
Idle periods drain the queue promptly; unused-block preparation still waits for
visible work to finish. A queue of disk transactions cannot hold up the next view.
Each finished source crop may update the GPU immediately, rather than waiting
for every PNG contributing to a cell. The native page keeps these partial cells
pending and retains an existing complete ancestor until the fine cell finishes.
Final completion promotes the same GPU slot without an extra texture allocation;
interrupting or failing a request retains its already uploaded partial pixels.
Those pixels also survive zoom-out where no complete ancestor is available, but
never claim complete coverage or enter storage as completed geographic images.
Temporary atlas pressure skips a partial upload while the worker continues its
remaining sources, instead of treating it as a failed request. Requested final detail, source PNGs and water
colouring remain unchanged.
During a flight, visible cells remain pinned, and destination cells use the remaining
GPU capacity. Whilst visible refinement remains incomplete, one available slot stays
unreserved so a fully cached destination cannot prevent current-view loading.
A full atlas can also release redundant fine cells where a pinned complete ancestor
already supplies their pixels. This allows refinement after a large zoom-out to
continue instead of stopping after its first broader replacement; partial uploads
cannot evict that sole complete coverage.
WASM predicts the camera four percentage points ahead on the same eased great
circle. Its scheduler first fills missing visible, predicted and arrival coverage,
then shares fine refinement between the visible route and destination. Preparation
continues asynchronously along the route. A native factor gently slows
travel according to the actual visible pixel resolution, increasing towards full
pace as fine detail arrives, with a minimum pace that allows unavailable
imagery to be passed. A failed cell has its own retry delay and does not suspend
its neighbours.
The native scheduler also checks the running photographic job against the current
visible, predicted and arrival windows. A job that cannot supply useful coverage
is replaced; its HTTP and raw-cache reads are cancelled without discarding the
worker's decoded source blocks. Request identities reject late replies, and
superseded work does not start the failed-cell retry delay.
An off-screen job cannot hold up missing visible detail merely because it still
intersects the lookup texture's padding. Neighbour prefetch continues once the
visible view is complete, while useful predicted-route and arrival jobs remain valid.
Photographic and mask planning do not query river coverage or load river geometry.
During photographic composition, WASM records exact opaque-pixel coverage for the
current cell. Sources hidden by an already filled rectangle incur no image download,
cache read or decode. Disjoint crops retain concurrent read-ahead; overlapping crops
wait for the foreground's alpha before deciding whether their background is needed.
Transparent observation gaps continue to reveal available imagery underneath.
Newly decoded photographs paint their complete requested crop once; reusable
source blocks are retained separately, avoiding repeated drawing and fractional
block seams during that first composition.
Completed-cell cache addresses include the compositor revision as well as the
installed globe identity and geographic bounds. Composition fixes rebuild these
cells while retaining reusable source photographs and decoded source blocks.

River masks are requested and rasterised independently of the photographs. Their
alpha coverage preserves surveyed water, islands and land without painting another
photographic preview over the atlas. Stable padded mask windows follow the camera;
requests that still cover the view continue, while obsolete requests are replaced.
Completed land and island corrections remain visible when enlarged river strokes
fade during zooming. With the photographic atlas active, a replacement mask applies
its completed geometry immediately, so repeated window changes cannot fade back to
the old lake outline. Unfinished photographic previews cannot declare surveyed land
or erase a retained correction. Existing decoded mask pixels remain reusable.
Up to four 2048-square masks use a separate GPU budget of 64 MiB. Mapped riverbanks
and lakes have no fixed zoom cutoff; areas smaller than a quarter mask pixel are
omitted until a closer view. Windows wider or taller than 6° use mapped areas
without centreline detail. The global photograph remains available along a journey.

Completed photographic cells, source blocks and masks share a disposable,
per-browser, per-Lab-origin IndexedDB cache limited to **512 MiB and 512 entries**.
Small metadata records maintain byte totals and recency; eviction never reads image
blobs. Cache hits use read-only transactions and update recency asynchronously.
Database identities and source digests invalidate stale data. Older disposable cache
formats are rebuilt automatically. Cache opens, reads and writes have a two-second
deadline. If browser storage rejects or silently stalls a request, that cache owner
bypasses persistence and fetches imagery normally, including on first entry and zoom.
Late callbacks cannot publish stale results or keep writing to a disabled cache.
Storage denial still permits uncached drawing;
unavailable worker or graphics support retains the global photograph and independent
river overlay. These caches do not reduce the source river database's storage.
Photographic storage is independent of the native town cache. Active-country pins
protect the selected towns while inactive country catalogues remain reloadable.
Only spatially indexed chunks intersecting the view are read. Missing
river data leave the globe usable. The WDBII dataset has been withdrawn because
it misses important town-scale meanders. Updated builds reject it even in older
databases. The processed OSM network can be installed separately; a release build
does not publish a river candidate automatically.

River strokes use the same local photographic water-colour sampling and lighting
as sea and fjord fills, including the water-only fallback where narrow channels
are unresolved in the photograph. There is no separate bright-blue river palette.
Where available, recorded widths produce metre-scaled ribbons and mapped water
polygons supply the actual bank outline, retaining islands and bends. Recorded
widths too small to resolve at the current view are omitted instead of exaggerated.
Unknown widths retain the thin centreline fallback. Mapped-water coverage
includes the Severn corridor, including Shrewsbury and the estuary, and the Cape
Peninsula's lakes, lagoons, reservoirs and channels, including Zandvlei and
Zeekoevlei. Wetland tags alone do not create an open-water fill;
recorded-width metadata apply to matching installed centrelines worldwide.
These source mappings are not a survey, depth information or evidence of
navigability, and they do not change observer corrections.

Country and town selectors in both Almanac and Datetime remain usable during
asynchronous calculations, including their search fields and option buttons.
Busy-state presentation does not disable these selectors or override a selector
already disabled because its catalogue is unavailable.
Background town batches refresh only menus whose native-selected catalogue has
changed, including country-level fallback lists and national lists expanded by
state or territory entries. Nearby and worldwide arrivals
share a serial refresh queue, coalescing overlapping updates and yielding to
browser input between menu rebuilds. Duplicate or unrelated batches do not rebuild
the menus; the existing coordinate-selection policy remains native-owned.
Managed jurisdiction revision 18 also adds missing towns from both the packaged
core catalogue and worldwide supplement to older databases, then rebuilds the
worldwide search index. This includes core entries such as Perth and Pretoria.
`make release` applies this update
when Lab is installed, preserving existing town IDs, local memberships, heights
and default selections. The packaged Australian catalogue contains 277 distinct
town names across national, state and territory records.

The photograph remains visible while the initial shoreline mask loads. A failed
mask request leaves the photograph in place; subsequent detail requests can retry.
Regional map masks are not blended
into the photograph while the map base is unavailable.

At 8× zoom the native shoreline mask refines coastal boundaries without switching
away from photographic terrain. Matching land and water pixels keep their original,
world-anchored colours at every zoom; the camera no longer averages entire regions
into flat fills. Only disagreements between the coarse photograph and detailed
shoreline use a bounded neighbourhood of matching photographic samples. If no
matching samples exist, the correction uses the corresponding land or water colour,
never the opposite surface. This does not invent additional photographic detail:
the global reference image still has finite resolution at very close zoom.
Newly available corrections fade in over 350 milliseconds; outside retained coverage
the original photograph remains unchanged. The GPU retains the image throughout.
Two bounded 2048 × 1024 GPU lookup textures cache the land and water neighbourhood
colours once per photographic image, using at most 16 MiB together. Animation uses
lookups instead of repeating the 25-sample calculation for every pixel on every frame.
Allocation failure retains the direct shader path. Original photographic pixels
still come from the full-resolution image, not these correction textures.
Historical ice reconstruction is independent of the land mask and does not claim
current snow or ice coverage.
The image stays on disk until requested; the server does not retain an imagery
cache. Its HTTP body budget is 32 MiB to transfer this asset, while calculation
payloads remain limited to 8 MiB and other static assets to 4 MiB.
A blue-black background carries sparse decorative stars,
and gentle view-relative lighting and blue atmospheric limb shading give the globe depth.
Lighting and stars are illustrative, not a calculated Sun/sky simulation.
Native C streams transparent shoreline SVG outlines from the indexed Almanac database.
These fade in at close zoom without replacing the surface colours; the compact reference
texture is not street-level imagery. WebGL combines the layers and WASM owns
camera projection and picking. The browser retains town-marker elements and prevents overlapping labels.
The globe retains a normalised quaternion orientation, composing screen-space
drag rotations with the shared WASM `lab_surface_quaternion_multiply` helper.
Vertical drags starting in the outer fifth of either side of the globe panel roll
the view about its centre; the two sides turn in opposite directions, following
the pointer. Roll sensitivity stays constant when zoomed in. Central drags retain
the ordinary globe rotation, and two-finger gestures retain pinch zoom.
It can rotate through either pole without latitude clamping or longitude-rate
singularities. The shader, marker projection, picking and grid hover use the same
rotation; extracted centre coordinates only determine geographic coverage.
“Centre on observer” explicitly restores a north-up view of the selected location.
Using an eclipse location also recentres the globe without starting an additional
evaluation. Almanac history retains five camera numbers (quaternion and zoom), not
textures or geographical data. **Back** and **Forward** follow the shortest great
circle between the saved view centres at a distance-dependent pace: longer routes
take longer, with separate departure-heading, travel and arrival-roll phases. The
departure and arrival turns have nominal durations of 0.5 and 1.25 seconds, independent
of route length. Travel takes one second plus two seconds per radian;
screen-motion limits and loading can extend these durations. Missing optional detail
reduces pace by at most 20%, rather than holding the camera back until fine imagery arrives.
The travelling notice includes the total great-circle distance for the camera
route, rounded to kilometres (metres for routes shorter than one kilometre).
Redirecting a journey measures the new route from the camera's current position.
The heading follows the route without north-up correction during travel. Zoom
changes continuously while travelling, reaching its widest view at the geographic
midpoint and returning towards the **current departure zoom** on arrival, rather than
restoring the destination's saved zoom. Arrivals retain that magnification even at
the closest zoom; photographic resolution does not override the chosen scale.
A destination already in view needs no
zoom-out. Other routes use an overview sized to the remaining half-route, not an
automatic whole-globe view. Visible nearby destinations retain the departure
heading to avoid rotating them out of the viewport. Reciprocal magnification
interpolation on routes shorter than 500 km spends less time near the widest view;
these local journeys also retain their departure heading instead of turning to face travel.
Destination rivers and mapped water areas load asynchronously from departure, and
unfinished requests survive arrival without restarting. The notice names the destination
without claiming that the independently updating worksheet has already caught up.
At Inari, explicitly recorded mapped-water survey coverage lets the photographic surface replace the
coarse lake outline and preserve the river connection, islands and surrounding land. Native indexed
queries clip each surveyed rectangle into the requested surface tile; a survey smaller than the
tile still corrects its own portion. Overlapping survey rectangles are filled as one coverage union,
so they cannot turn the half-alpha land marker into water through repeated blending. Outside those
rectangles, mapped water remains an additive overlay; missing polygons do not imply land.
Older cached river masks have a different identity and are rebuilt; decoded photographic caches remain reusable.
Close shoreline rendering samples four subpixel positions per screen pixel to soften
stencil stair-steps at harbour edges without altering the mapped geometry.
Reciprocal magnification
interpolation follows angular progress rather than a separate zoom clock, preventing
zoom-in overtaking the approach. Quintic easing brings ordinary phase boundaries to rest.
Native easing evaluates the complementary polynomial near arrival, keeping interpolation
fractions within their valid range despite floating-point rounding. A near-endpoint frame
therefore cannot fail and trigger an abrupt jump to the destination.
Redirected travel starts with a non-zero route slope and eases to rest on arrival,
rather than restarting the stationary departure easing. Antipodal centres have multiple
equally short routes; the quaternion module chooses one deterministically.
The departing location retains the latest zoom and rotation, including adjustments
made after selecting it. Manual camera adjustments refresh that entry immediately
without adding history steps or clearing the forward branch. Camera ownership is
matched by coordinates and jurisdiction, not the town dropdown's replaceable
catalogue key. Animation frames do not overwrite the retained destination camera.
Capturing a different observer during a flight never borrows that flight's target.
Repeated Back/Forward clicks retain the bounded arrival zoom, not an intermediate
zoom-out. Redirected journeys start from the displayed camera and transport its existing
orientation, skipping a second stationary departure turn; arrival roll remains separate.
The current route continues drawing while the replacement history entry resolves;
only the newest completed restoration may replace it. Failed restorations leave the
existing route running. Camera orientation is continuous on redirection, but a new
great-circle bearing need not have the same velocity direction as the old route.
Manual zoom or dragging ends that retained travel intent. Browser camera bookmarks saved
during travel retain the intended destination camera, not a temporary overview.
Town catalogue key refreshes alone cannot interrupt an active journey.
`lab_globe_history_camera()` checks that a saved camera actually shows the accompanying
observer. A mismatched legacy camera recentres north-up while retaining its valid zoom;
matching cameras retain their pan and roll. This repair occurs on restoration without
rewriting the history database or removing entries.
Destination photographs are requested when navigation starts and prepared
asynchronously during travel. Source-image reads have an eight-second deadline;
missing tiles leave the existing photograph usable.
A travelling notice names the destination and updates the remaining great-circle
distance during travel. It identifies the final orientation adjustment once the
destination is reached. Saved town names remain available before the town catalogue
has loaded. The selected destination marker remains visible whenever it projects
into view. Navigation buttons stay beside the globe title; the view controls occupy
their own wrapping row.
Broad geographic cells supply the approach while finer route and destination cells
are prepared and retained; the global photograph remains the fallback. Old raster river ink fades when magnified
beyond its prepared scale while its photographs remain useful during refinement.
This stroke fade does not remove surveyed land or island corrections.
Town labels allow up to 220 CSS pixels, including padding and borders, and can use
the space on either side of the marker. Labels truncate only when that budget is exceeded.
Destination shoreline detail is prefetched off-thread. Projection and large stencil
texture uploads wait until arrival so they cannot stall GPU travel rendering.
The global photograph covers the
journey; flight rendering does not parse invisible SVG paths. The duplicate SVG
surface is hidden whenever WebGL supplies the full surface, avoiding compositor
repaints beneath its alpha canvas. Native reprojection rejects a retained coastline
mask when its spherical depth error can exceed one CSS pixel, keeping the photograph
visible until a suitable replacement is available. Travel waits for
only the base photographic texture before departure, then accelerates gently. Regional
photographs and border downloads continue without holding departure. Large global-texture
uploads and their colour-palette rebuilds wait until arrival; if navigation starts during
image decoding, the resident photograph stays in use and the upgrade retries afterwards. Local vector
requests do not brake and restart the camera: photographic coverage remains visible
while they refine it. Slow rendering still limits the display clock and frame steps.
Town requests and local SVG border projection wait until arrival; enabled
world borders rotate on the GPU throughout travel, alongside the selected marker.
The first border buffer appears as soon as it is prepared, and later journeys reuse it.
Flight camera updates render in the same animation frame at up to one drawing pixel
per CSS pixel. Sustained slow frames reduce the moving framebuffer in eighths, at most
once per half-second, down to half that resolution. Recovery requires two seconds of
faster frames per increment, preventing repeated framebuffer reallocations. Arrival and
manual cancellation restore the normal stationary resolution of up to 1.5 pixels per CSS
pixel. Photographic source requests retain their original pixel demand independently of
the moving framebuffer, so adapting GPU work does not reduce requested image detail.
The native pacing bridge limits combined translation, roll and scale motion to
900 CSS pixels per second, with a separate limit of eighteen CSS pixels per frame.
Healthy refresh rates retain elapsed-time pacing. On slower displays the journey takes
longer rather than making larger visible jumps; adaptive rendering reduces the GPU work
needed to recover smoother frame intervals.
It caps elapsed time at 50 milliseconds per frame;
slow rendering never creates catch-up jumps. The base global photograph is ready
before departure, and source-imaged polar ice is preserved
in both hemispheres. This historical imagery does not represent current sea-ice coverage.
New navigation or manual globe input
cancels the previous flight. Reduced-motion preferences skip the animation, and
older history entries without camera data centre the observer at the current zoom.
The native `lab_globe_flight()` bridge validates the five-number camera records and
interpolates zoom and quaternion orientation. `lab_globe_flight_render()` owns the
framebuffer adaptation state without changing the camera or photographic source requests.
`lab_globe_flight_advance()` supplies
the bounded display clock; the browser schedules frames and reports loading readiness.
Saving an unchanged observer does not reset a rotated view.

In Almanac mode, **Back** and **Forward** sit in the globe toolbar alongside
**History** and the grid, border and zoom controls. Narrow phones show a single row
with **Back**, **Forward**, **History** and **Map**. Open **Map** to reveal the grid,
border, zoom and **Centre on observer** controls over the map; close it to reclaim
the view. Pinch zoom and dragging remain available with the controls closed.
The redundant visible heading is omitted on phones but
remains available to screen readers. Buttons are at least 36 pixels high and
follow the selected skin.
Mobile layouts omit inline history status messages and prose in the globe toolbar,
keeping its space for navigation and map controls.
**Help** remains directly below the globe. Their former area below the observer
fields remains empty on larger screens to leave room for country and town dropdowns;
mobile layouts omit that empty spacer. Other modes
retain the usual action-row position; the same buttons and handlers are reused.
Almanac hides **Evaluate** and **Clear** because its results update automatically.
Opening Almanac with no completed worksheet starts its calculation automatically,
showing the observer summary while the result is prepared. Returning after an
interrupted calculation starts a replacement; returning to a completed worksheet
reuses it. Mode entry preserves both directions of location history.

The selected town keeps a gold label beside the observer marker, including at overview zoom;
it takes priority over nearby labels while its location is visible on the globe.
Other labels reserve their measured text width, favour jurisdiction default towns,
and can extend to the left of their town marker when the right side is occupied.
Globe town buttons and navigation remain available during an Almanac refresh.
Selecting another town starts a replacement refresh, cancelling superseded
evaluation and background requests; stale results cannot replace the latest town.
Town labels retain their position while pressed so a single click stays on target.
Their hover tooltips show the town and full country name in British English,
rather than only the internal jurisdiction code.
Wheel zoom covers the entire globe viewport, including town labels; moving over
a label during a zoom gesture does not hand the gesture back to page scrolling.
With latitude/longitude lines enabled, hovering near a line displays its coordinate
in degrees with a hemisphere label. Intersections show both coordinates. Labels
include an outlined marker snapped to the highlighted line or intersection,
and the grab cursor becomes a crosshair while the coordinate tooltip is visible.
The GPU coordinate conversion uses a range-reduced inverse-tangent series to
keep close-up shorelines and gridlines aligned with native picking and markers.
Labels follow the displayed grid spacing. Both tooltip and marker disappear
during dragging or when the grid is switched off; they do not change the observer
location.
The browser reuses overscanned detail imagery during small pans. Detail requests are serialised, and
WebGL backing resolution is capped at 1536 pixels and 1.5 device pixels per CSS pixel.
Finer visible-window geometry loads asynchronously after zoom or rotation.
Shoreline requests include a twofold zoom margin and refresh before the margin runs out.
A published detailed frame retains
its own native-checked coverage while replacement geometry is projected and its colour
mask decoded, so cache replacement alone does not flash the coarse world preview.
Late responses never move the camera, and detail imagery is only sampled within its
geographic extent. No online map service is used.
The native server prepares a resident shoreline cache before forking request
workers. Full-resolution coordinates and a spatial tree are shared read-only;
four display resolutions accelerate wide views without changing hit-testing.
Newly built shoreline database chunks are uncompressed, while older compressed
databases remain supported. These native allocations do not enlarge the WASM module.
Missing shoreline data or unavailable WebGL leaves the ordinary observer fields
usable, with a status message. This display is not a nautical chart.

Almanac uses the same compact field styling, with GMT time and zone on one row
and latitude and longitude on another. On phones its repeated introduction and
ephemeris coverage/accuracy note are omitted; all input fields and result cards
remain available. Larger screens retain the coverage/accuracy note.

The browser regression suite inventories live worksheet and help cards at
320, 390, 430, 768 and 844 pixels, including portrait and landscape dimensions,
and checks visibility, page overflow and control geometry across all modes.
These responsive checks complement, rather than replace, testing on a real
iPhone, particularly for Safari's keyboard, safe areas and touch gestures.

`app.ts` (served as generated `js/app.js`) loads the C browser module, bootstrap configuration, database catalogue
and definition scripts, then loads `workspace.js` to initialise browser references
and views of native state. Native modules register controls through the generic
event bridge before startup begins the initial evaluation. Startup errors are
shown in the result pane rather than leaving an
apparently ready but unusable worksheet.

The worksheet adapters retain the existing shared lexical state and explicitly
controlled classic-script loading. Codec, queue and worker code use ES modules;
type-only imports do not alter runtime loading. This preserves the worksheet's
behaviour without adding a bundler or framework. Maintained source boundaries are:

- `transport.ts`: browser value/network bridge to the bounded C Protobuf codec and scoped DOM capabilities for C.
- `api.ts`: network resources and callback capabilities for C-owned request workflows.
- `state.ts`: storage adapters for C-owned history and persistence.
- `workspace.ts`: page-instance wiring, browser references and ordered worksheet initialisation.
- `workspace_controllers.ts`: mode, integrator, precision and presentation owners with explicit contracts in `workspace_controller_types.d.ts`.
- `bindings.ts`: native editor views, binding controls and delegated card events.
- `bindings_controller.ts`: input commit sequencing, refresh ownership and native binding service callbacks.
- `results.ts`: result-card controllers, tooltips, clipboard feedback and fitting lifetimes.
- `results_services.ts`: named browser service adapters for C-owned result and evaluation workflows.
- `locations.ts`: browser location, clock and date-control conversion adapters.
- `surface*.ts`: retained plot resources, camera adapters, refinement scheduling and SVG export.
- `codec.ts`, `jobs.ts`, `codec_worker.ts` and `codec_types.ts`: codec instances, worker lifecycle and validated messages.
- `api.ts` also applies native private-network access metadata; the separate `mobile.js` adapter is removed.

TypeScript functions, methods, parameters, local variables and browser-owned fields
use camelCase; classes and types use PascalCase. Named uppercase constants retain
their existing spelling. C/WASM import and export names, native callback keys and
wire-format fields retain their exact native spelling, including snake_case.
An import table can therefore map a snake_case native key to a camelCase browser
method without changing the ABI. Source filenames and module URLs remain unchanged.

`bindings_types.d.ts` describes explicit browser capabilities and the three native
event payload shapes: binding cards, integrator inputs and integrator row edits.
Common native calls, binding controls and panel values are declared once; each
owner's dependency list names only the additional capabilities it uses. Data
members have short inline descriptions, while callable APIs retain Doxygen comments.
Binding controllers use named callback methods and workflow identifiers. Per-request
callbacks retain the admitted text and request; refresh and feedback work remains
cancellable by its owner. Each file creates its own page instances with lazy
dependencies, allowing concurrent definition loading before worksheet initialisation.
Mathematical interpretation and binding policy stay in C/WASM.

Workspace controller definitions load before `workspace.ts` creates the page owners.
The contracts name each borrowed capability directly, and asynchronous operations use
named workflow identifiers. Browser code retains result snapshots, event subscriptions
and animation frames. A single native `lab_workspace_dom_calculus` call formats the
variable labels and renders their calculus controls, reusing the same C binding-label
formatter as individual labels. This replaces one browser/WASM round trip per label;
the existing explicit-label rendering entry remains available. Calculus clicks use one
owned handler per presenter and resolve the current request methods when clicked.

`application_types.ts` groups bootstrap fields by responsibility and describes the
native catalogue without reshaping it: jurisdiction options are code/label pairs,
and towns are named objects grouped by jurisdiction. Coordinates remain exact
text; the integrator interval cap is a number. Startup promises carry completion,
not result data. These contracts and their compile-time regression checks introduce
no browser behaviour or additional WebAssembly work.

`results_types.d.ts` gives result controllers explicit capability contracts rather
than selecting methods from global implementations. Native response records are
named at their consuming boundary, and result workflow IDs have readable enum
names. `results.ts` keeps page-instance wiring together, with lazy owner lookups
so bootstrap does not access the workspace before it is ready. Frame completion
releases its callback before invoking it; clipboard feedback and status timers
remain owned and cancellable. Native service names and argument ordering are
unchanged by the split into `results_services.ts`. Mathematics, card selection
and workflow policy remain in C/WASM. Forwarding adapters use named argument
tuples where omitted optional arguments must remain omitted at the receiving owner.

`api_types.ts` describes request dependencies as explicit inputs and operations,
not selections from application globals. Each request controller has its own
service contract, checked where its capabilities are assembled. Continuation
frames are plain records crossing the C/browser boundary: the browser captures
inputs, C selects and advances the workflow, and browser callbacks supply I/O
results. Their comments identify the native consumer and when later fields become
available. They do not implement a second workflow in TypeScript.

Runtime services are separated into request ownership, native execution and error
propagation contracts. Their checked service groups are assembled into the flat
registry consumed by C. Evaluation uses one `fetch` operation with a named mode
and mode-specific inputs; C selects the mode and continues to own sequencing.
Request `run` and `runUI` use one type parameter to preserve the callback's result
type, including asynchronous results and `undefined` when admission is refused.
Opaque native results, effects and thrown values remain `unknown`: the browser
must not invent a shape or reinterpret values owned by those boundaries.

The request composition root uses compact, signature-checked callback tables.
Already available services are passed directly; callbacks defer access to worksheet
controllers loaded by later scripts and retain their receivers. Getters are kept
only for late-created state and forward references. Constructors list detachable
public methods for a shared binding helper, without inspecting or binding private
methods. Plot dragging separates local preview, remote sampling and native
completion, retaining revision checks and request cleanup around asynchronous work.

`state.ts` uses named methods for persistence, save timers, restoration and history
cursors. Its native execution contracts use explicit operation signatures rather
than generic result-type calculations. Methods passed as callbacks retain their
owner, while service tables resolve the current application owners when invoked.
Each capability group has responsibility-based sections. Stateless helpers live
in a plain callback object; delayed save and location callbacks receive their
runtime explicitly. The runtime's operation guide summarises the checked
operation/frame overloads without replacing their compile-time checks.
`state_types.d.ts` retains implementation-linked types for complete forwarding
capabilities, with briefs spelling out their inputs and results. Narrow wrappers
declare their actual signatures explicitly rather than advertising optional
arguments they do not forward. The declaration file also includes the runtime's
operation/frame guide and emits no runtime code.
Local fallback storage uses `Codec.encodeStored()` and `Codec.decodeStored()`;
`lab_browser_storage.c` owns both base64 conversion and Protobuf validation.
Existing padded base64 records remain compatible. Missing, corrupt, oversized or
inaccessible records return no fallback. Conversion reuses bounded native buffers,
without browser base64 calls, byte-to-string loops or spread-argument chunks.
Write and encoding errors remain visible to callers, while asynchronous server
publication failures remain non-fatal. C owns saved-record selection, recovery
ordering, stale-save rejection and history contents.
Plain history-cursor pushes use flags zero. Recorded snapshot pushes use flag one
to deduplicate adjacent snapshots while retaining Forward entries. Timeline edits
reorder native snapshot descriptors without copying worksheet payloads. Opening a
selected entry preserves the live worksheet in its existing position before
restoring the chosen entry through the normal request-ownership workflow.

The redraw scheduler in `surface_volume.ts` uses named methods and concrete data
records rather than generic utility types or nested callbacks. Its control flow
is `schedule()` → `redrawWhenReady()` → `finishRedraw()`: capture the request
context, wait until interaction ends, then await native sampling. Browser event
handlers are bound once so disposal can remove the same listeners. Native C
continues to own range calculations and clipping.

`surface_hover.ts` follows the same style. `inspect()` captures the pointer,
`updateHover()` checks the chart, `findPoint()` asks native C for the nearest
sample, and `showPoint()` displays the marker and tooltip. Tooltip placement
uses explicit boundary checks. `hide()` cancels queued inspection and removes
both overlays; `dispose()` also removes the inspector's event subscriptions.

`surface_camera.ts` uses a plain native interface and named operation numbers
matching the C camera entry point. Each method forwards its arguments and identifies
the native result type; camera mathematics and per-plot orientation remain unchanged.

`surface_types.ts` groups documented geometry records, retained view state and
controller dependencies. Camera angles are a fixed three-number tuple ordered
azimuth, elevation and roll. Initial views have an optional volume; ready views extend
that interface with a required volume after native initialisation. Drawing callbacks,
cached plans, resize observers and settle timers retain their separate optional lifetimes.
Named text and tick records avoid inline
object declarations, and renderer dependencies name their controller classes directly.
These declarations add no runtime state or mathematical processing.

`surface.ts` keeps browser resource ownership separate from native geometry.
View creation separates DOM and drawing-resource allocation from assembling the
retained view; observers become active only after native volume initialisation.
The draw method labels its five stages, from preparation through rendering to
presentation and settling. Original SVG geometry is hidden once per overlay
cycle and its saved visibility is restored when that cycle ends; the settled SVG
layer is managed separately.
Named methods handle hover, deferred drawing, idle SVG replacement, resize and
context-loss recovery; bound event handlers can be removed during shutdown.
Snapshot capture restores the retained overlay even if capture fails. WebGL
allocation, Canvas drawing and browser pixel sizing stay in TypeScript, while
projection, clipping, mesh preparation and painter ordering use the native APIs
described below.

`workspace_native.ts` uses plain capability interfaces and a descriptor factory
for live editor, precision and source properties. The factory selects the field
kind once; reads and writes borrow the current native exports without caching
another copy of those values. The frozen source-name tuple also defines the
writable TypeScript source keys; regression checks verify its native ABI order.
The mode overloads retain precise editor-string and precision-number types.
Workspace and request controllers share the transport callback-binding helper,
with explicit public method lists rather than binding every prototype member.
Zero-length snapshots return null before reading native memory; negative native
lengths remain errors.
`lab_workspace_snapshot_validate()` validates decoded snapshot envelopes, required
fields and exact membership in the supplied catalogue of at most seven modes.
It returns the original state object (including opaque extra fields), null for an
explicitly empty state, or a distinct envelope/state error code. TypeScript keeps
UTF-8 transfer and error reporting, without interpreting mathematical text.

`jobs.ts` uses named callbacks for queue submission, worker messages, cancellation
and deadlines. Each pending job owns its copied bytes, timer and abort subscription;
retirement releases those resources before resolving or rejecting its promise.
The native queue continues to own admission limits, FIFO selection, token validation
and worker lifecycle transitions. Browser code owns the Worker, promises and event
subscriptions. Ordinary typed Promise, Map and byte-array declarations remain;
there are no custom generic helpers or nested arrow callbacks in this adapter.

`codec_worker.ts` separates message receipt, codec startup, decoding, error replies
and input cleanup into named methods. Its message contracts have named interfaces.
Boundary validation remains in TypeScript because messages can arrive before the
worker's WebAssembly instance exists. A per-call JSON validator uses an explicit
stack, rejects cycles and accessor properties without invoking getters, and accepts
shared noncyclic data without repeatedly walking it. Binary parsing and decoding
continue to run in C/WebAssembly.

`codec.ts` binds named browser capability methods to the native imports. Explicit
container-snapshot helpers preserve enumerable data properties without invoking
getters or accepting sparse arrays. Native decoding validates the complete message,
including node types, finite numbers and depth limits, while host callbacks create
fresh JSON containers and check UTF-8 and duplicate keys. The browser therefore
checks the returned root without repeating a full-tree validation pass. Worker
replies retain their separate validation because they cross a message boundary.

`app.ts` separates each script load into its own resource owner, with named handlers
for success, failure and cancellation. The application registers named startup
capabilities and releases its subscriptions and controllers in reverse ownership
order. Native bootstrap still selects assets and controls startup ordering; script
elements, promises, observers and page-lifetime events remain browser resources.

Retained geometry preparation and painter ordering run in C/WebAssembly. Native
code decodes the renderer's normalised SVG coordinates, validates units, expands
colours and triangulates polygon fans before returning browser-owned vertex arrays.
This reads display metadata only; it does not parse mathematical expressions.
`lab_surface_polygons()` reads a projection frame once, clips the primitives and
returns stable far-to-near drawing order. Canvas fallback and SVG export share
this plan, computed lazily and invalidated when the camera frame changes; WebGL
interaction continues to use its depth buffer without requesting a software plan.
Temporary bridge handles are released per primitive and sorting step rather than
retained for the whole scene.

Curve inspection likewise submits the retained geometry in one native call.
`lab_surface_hover()` owns traversal, clipping and nearest-point selection, with
a 65,536-primitive admission limit and bounded temporary handle usage. TypeScript
retains pointer scheduling and DOM overlays, not sampling or distance decisions.

`surface_export.ts` creates and serialises SVG elements from a native vector plan.
`lab_surface_svg_plan()` constructs path commands, closes mesh faces and batches
only adjacent curve primitives of the same colour. Each segment starts a new
subpath, so batching cannot bridge domain gaps or change painter order. Axis path
commands also come from C; browser code applies literal attributes and labels,
clones the figure and strips internal metadata. Fragment arrays are joined once
per completed path through a browser string capability, with temporary handles
released throughout construction. The TypeScript exporter uses plain interfaces
and named methods, without generic helpers or nested callbacks.

`evaluation.js` and its route are removed. Its evaluation, goal-seek and auxiliary
workflows are C continuations, not JavaScript workflows relocated into another
script. `wasm/src/lab_flow.c` supplies the shared native continuation dispatcher;
`lab_flow_evaluation.c`, `lab_flow_goal.c` and `lab_flow_aux.c` own their respective
workflow decisions. The generic host runner executes allowlisted callbacks and
awaits browser operations outside the synchronous WASM scope. Browser-only
request, result and binding callbacks remain in the existing `api.js`, `results.js`
and `bindings.js` modules. Retired `/js/evaluation.js` requests return 404, and
startup no longer loads that script.

The same native continuation mechanism also owns saved-state restoration, history
navigation, worksheet changes, binding commits and edits, location refreshes,
calculus and Function requests, optional render requests, clipboard completion,
and transferring results back into the editor. These responsibilities are split
between `lab_flow_state.c`, `lab_flow_binding.c`, `lab_flow_binding_edit.c`,
`lab_flow_location.c`, `lab_flow_request.c` and `lab_flow_result.c` under
`tools/mars_lab/wasm/src/`, with private declarations in `wasm/include/`.
Synchronous save and restoration plans live in `lab_flow_state_sync.c`; binding
projection policy lives in `lab_binding_projection.c`. Exact editor metadata
selection and retained-source recovery live in `lab_editor.c`: compact display
text is never treated as a new mathematical expression or reparsed in the browser.
`lab_flow_transport.c` owns POST publication, stale-error suppression and ordered
UI recovery, while browser callbacks retain the actual fetches and request resources.
`lab_flow_state_forms.c` owns worksheet clearing and integrator bounds/form
restoration, including revision checks before applying asynchronous responses.
`lab_bootstrap.c` selects definition scripts and validates the native bootstrap
and jurisdiction catalogue before creating the workspace.

Workflow stages use bounds-checked, directly indexed C function-pointer tables,
including synchronous state plans and bootstrap. Each handler owns one continuation
step; shared destinations use the same handler, and immediate transitions call the
next handler explicitly. Missing table entries retain the workflow's completion
behaviour. Sparse terminal stages are handled separately rather than allocating
large, mostly empty tables. Calculus and plot request sequencing lives in
`lab_flow_request_calculus.c`, separate from the other request workflows.
Handler contexts are stack-local to a single native call: they never retain DOM
handles across a browser await or share mutable state between requests.

`transport.js` supplies the shared synchronous and promise interpreters for these continuations. Each
request has its own browser-owned frame; C chooses the next operation, await
boundary, stale-result guard and recovery destination. Scoped DOM handles never
survive a yield. Exceptions remain browser objects, and their display text is
converted lazily, so discarded requests need not inspect exception properties.
The native and browser sides still communicate exclusively through the existing
Protobuf messages; mathematical expressions are not interpreted in the client.

The remaining JavaScript adapters provide browser capabilities: WebAssembly
instantiation and byte staging, fetch streams and abort controllers, promises,
DOM references and events, timers and animation frames, storage and clipboard
access, and browser `Date`/`Intl` services. Keeping these adapters in separate
responsibility-based files does not imply separate JavaScript implementations
of the native workflows. Moving these capabilities themselves would still require
JavaScript imports and would not remove the browser bridge.

The separate `result_text.js` script and route are removed. Native C supplies
escaped Function highlighting and matrix-heading markup alongside the exact
source and lexical spans. User text is escaped, including carriage returns so
HTML parsing cannot normalise them; class names come only from native token
kinds. `src/evaluate/lab_evaluate_numbers.c` formats numeric display tokens
without rounding, evaluating or changing the saved source. The same native
markup supplies symbolic cards, matrix cells, calculus values, equation
solutions and integrator estimates; Function execution receives separate
display text. Oversized presentations omit markup and display literal source instead.
`results.js` installs these presentations and the native calendar markup;
the Function Run browser handler lives with the other requests in `api.js`.

`src/worker/lab_worker_colours.c` captures binding roles through the native
renderers' structural prefix hooks in the same rendering pass as plain source.
Its optional `binding_style` records carry exact text segments, without terminal
escape codes. `src/evaluate/lab_evaluate_colours.c` validates each record against
its source, indexes it by that exact source and merges it with lexical spans.
Each record is limited to 64 KiB of source and 1024 segments; at most 64 records
are considered per calculation. Missing or malformed metadata retains the
ordinary display. The CSS variables `--binding-variable` and
`--binding-constant` are shared by result bindings and their conversion buttons.

`editor.js` and its route are also removed following migration of source state
and matching into WASM. Presentation metadata caches now sit with result
installation, editor preparation with requests, and field synchronisation with
binding controls. Pending editor preparation is shared only within the same
native request context; switching away and back cannot reuse stale work, and an
old finaliser cannot remove a newer request for the same text.

`integrator.js` and its route are removed too. C/WASM owns row selection,
reconciliation, editing, structured row-text formatting and monotonically
numbered form revisions. Formatting copies names and bounds verbatim rather
than parsing their mathematics; transfer buffers remain bounded to 8 MiB.
The whole row batch now crosses into C once: C normalises each structured row,
copies its UTF-8 fields, inserts notation and newline separators, and publishes
one completed string. Batches are limited to 256 rows and 4 MiB of output;
invalid Unicode or an oversized row rejects the batch without publishing partial
text. Authored whitespace, embedded NUL bytes and supplementary Unicode remain
unchanged. The host bridge only performs bounded UTF-8 conversion.
Stale preparations and changed expressions cannot claim the current revision.
Remaining integrator DOM fields live with binding controls, request transport
with the other API helpers, and row-plan adapters with worksheet state.

`events.js` and its route are removed. `wasm/src/lab_event_dom.c` registers worksheet
controls and owns keyboard, calendar, zoom and lifecycle event decisions. The
generic browser bridge installs listeners and invokes a fixed set of asynchronous
services after the scoped WASM call returns. Repeated registration does not add
duplicate listeners. Clipboard, timers, fetch and browser observers remain in the
JavaScript adapters that use them.

Binding refresh policy now runs in C too. `wasm/src/lab_events.c` turns input
changes into ordered save, source-update and refresh actions; host services run
only after the scoped WASM call has returned. Live workspace views remain owned
by their existing setters, and unchanged input cancels a pending refresh before
marking its binding metadata reusable.
`wasm/src/lab_binding_sync.c` constructs binding request records and projects
accepted editor metadata. It preserves authored values, nullish defaults and
sparse-array positions without interpreting mathematical text. Browser promises
still check request ownership and unchanged input before applying a reply.
`wasm/src/lab_binding_commit.c` builds binding-merge requests and orders accepted
value edits and variable/constant toggles. Exact source and binding records remain
opaque. Expression commits normalise all captured controls before updating the
authored-value Map; duplicate names retain their original update order, and unset
values delete their cache entries. Other worksheets apply the native replacement,
start their existing background refresh, then update history and persistence.
Expression kind changes still await their native evaluation. Request, editor,
source and per-input freshness checks remain at the browser's asynchronous boundary.

`wasm/src/lab_function.c` owns Function-card availability, running/empty states,
output selection and diagnostics. It reads only the stored full programme, never
the abbreviated display. Output keeps its leading whitespace and is installed as
text, not HTML. Failed requests retain useful output alongside their diagnostic;
stale replies do not touch the card. Cancellation, network I/O and request ownership
remain in the browser adapter. The generic text bridge supplies trailing-whitespace
trimming so C uses the browser's Unicode whitespace conventions.

`wasm/src/lab_binding_integrator_state.c` selects editable parameters using exact
bound-name membership, then orders editor, binding-card and saved-source updates.
It uses server-authored editor metadata to recognise wrapped expressions; it
does not infer their structure from display text. Temporary handles are released
per binding so response size does not grow the synchronous handle table.

`wasm/src/lab_evaluation_cards.c` selects the native result representations for each
mode and composes diagnostic and weather sections without interpreting mathematics.
`wasm/src/lab_storage.c` owns saved-control normalisation, recovery precedence and
history restoration plans; browser storage access and awaited editor preparation
retain their cancellation checks in the host.

Automatic evaluations after user edits to DateTime or Almanac controls record the
previous committed worksheet in that mode's Back history. This includes town,
jurisdiction, coordinates, altitude, date and time changes. Back restores those
controls and enables Forward; a new edit after going Back discards the abandoned
forward branch. Unchanged evaluations do not add duplicate entries. History
restoration and presentation-only refreshes still suppress new history entries.

`almanac.js` and its route are removed. Native calendar markup is installed by
`results.js`, request transport lives in `api.js`, and shared observer controls
live in `locations.js`. `wasm/src/lab_profile.c` owns the directly indexed DateTime
and almanac field schemas: field order, DOM IDs, bootstrap default keys, dependent
date/year fallbacks, restore/capture/fill/reset choices and change-event actions.
Server state, local Protobuf fallback and history restoration use the same
schema. Browser code supplies strings and validation flags and applies the
returned choices; it does not maintain a second field-policy table.

Restoration retains authored DateTime whitespace while capture trims values.
Clear preserves town selection and the almanac jurisdiction. Named-town offsets
and manually edited DateTime offsets retain priority over jurisdiction replies.
The codec and worker admission share a native 8 MiB message limit. The browser
stream and buffer adapters obtain this bound through `lab_browser_message_limit()`;
they still reject oversized input before copying it into WebAssembly memory.

The codec also supplies host container and temporary-handle bounds through
`lab_browser_member_limit()` and `lab_browser_handle_capacity()`. Saved-state
admission uses `lab_browser_base64_limit()`, derived from the encoded message
bound including base64 padding. Host checks reject oversized text before staging;
native code independently checks the base64 alphabet, padding, decoded byte limit
and Protobuf envelope. Non-canonical padding, whitespace and unpadded text are
rejected; saved records have always used canonical padded base64. The shared input
buffer accommodates the base64 expansion, while binary messages remain limited
to 8 MiB. The adapter clears staged storage data after success or failure.

The browser ABI is version 43; mismatched assets require a rebuild/restart
rather than falling back to old JavaScript policy.
The native `/bootstrap` response also carries its compiled browser ABI. Startup
checks that it matches WASM before loading worksheet code. This catches an old
server process serving new assets from disk: restart with `make mars-lab-restart`
and reload the page. Without this check, newly required native presentation
metadata could be absent and structured calendar cards could degrade to text.
Calendar result installation also rejects missing native markup. An incomplete
Almanac response reports an error rather than publishing an empty worksheet with
`Ready` status; structured DateTime sections cannot silently fall back to text
when their markup is missing. Failed Almanac installation retains the previous
accepted worksheet data for subsequent visibility controls.

`result_layout.js` and its route are removed. `wasm/src/lab_layout.c` now drives
zoom projection, SVG frame sizing, exclusive card expansion, accessible button
labels, compact/wrapped selection and error-state projection. Native SVG and TeX
are used unchanged. Browser services measure CSS/SVG geometry; the browser's SVG
parser still handles units and view boxes. The asynchronous wrapped-solver fetch
remains in `api.js`, guarded by native request ownership and unchanged source
identity, and completion rechecks current geometry before choosing a variant.
Zoom projection reads inherited base settings before writing styles. The browser
bridge skips unchanged inline-style and disabled-state assignments; it still clears
stale CSS priorities. Busy-state queries stay within their owning control panels,
avoiding traversal of large result SVGs while still finding newly inserted controls.
`wasm/src/lab_solver_view.c` now owns request preparation, deduplication,
snapshot comparison and publication. Its snapshot retains browser values for the
card, source, parent and restored-result owner, never temporary integer handles.
The JavaScript adapter only begins, awaits and finishes the requested operation;
stale responses cannot update either cached SVG or the visible card.
Restored solver cards receive a fresh browser identity tied to the current mode
generation instead of reusing an expired evaluation token. Their wrapping requests
use the same cancellable solver channel and 45-second deadline. Replacement,
mode changes and a new evaluation invalidate obsolete replies, even when their
TeX is identical. Differential-equation and calculus cards enable fitting of
their supplied wrapped representations directly.
Error colours remain in the stylesheet rather than being duplicated as inline CSS.

The scoped DOM bridge in `transport.js` lends node, string and structured-value handles only for
one synchronous C call. C never retains them. A call is limited to 4,095 handles,
rejects re-entry, and releases its handle table even after exceptions. Browser
animation callbacks capture their required DOM node separately, never a scoped
handle. Selector/property strings crossing from C are bounded to 4,095 bytes.
Only native presentation is installed as HTML; error messages remain text.

The WebAssembly C sources follow the same project C rules as the native library.
Headers in `wasm/include/` are application module APIs, not installed library
headers; callers include them without implementation-access macros. Binding-only
value helpers live in `wasm/src/lab_binding_internal.h`, and request continuation
helpers live in `wasm/src/lab_flow_request_internal.h`. Each private include needs
its owning access macro immediately above it. Private-header checks remain active
inside translation units even when IntelliSense is defined.

Native predicate results and true/false options use C `bool`. At the WebAssembly
boundary these remain `i32` values: browser callers pass exactly `0` or `1` for
boolean options, and predicate results arrive as numeric `0` or `1`. The scoped
DOM bridge still boxes JavaScript booleans as value handles; a boolean option
must therefore be converted explicitly with `Number(flag)` before `labDOM.call`.
Handles referring to boolean values remain integer handles, not C `bool`. Counts, indices, status codes
and action masks keep their numeric or enum types wherever more than two values
have distinct meanings.

The WASM APIs, their helpers and callback tables use named `_jsref` types rather
than plain integers for borrowed browser objects. `jsref` accepts any
scoped browser value; `node_jsref`, `event_jsref`, `chart_jsref`,
`gesture_jsref`, `frame_jsref`, `view_jsref` and `snapshot_jsref` identify
more specific roles. `quaternion_jsref` denotes a browser quaternion array in
`[x, y, z, w]` order. Reference-returning functions use these types too.
The `_jsref` suffix denotes an opaque integer reference to a JavaScript value, not a callback or pointer.

The Protobuf bridge uses `codec_jsref` for its separate host-value table.
DOM and codec handles must not be exchanged, retained between synchronous calls,
or treated as pointers into WebAssembly memory. The aliases preserve the existing
`i32` ABI; C typedefs document roles but do not enforce distinct integer types.
Counts, byte lengths, comparison results and packed dates retain numeric types.
The plot-drag dispatcher's event operand remains `int` because its action tag
selects either an event handle or a numeric wheel-timer revision.

The browser projection is split into native modules by responsibility:

- `lab_workspace_dom.c` applies mode panels, help, busy controls, result snapshots,
  calculus buttons and measured editor sizing.
- `lab_binding.c` constructs binding/integrator controls and chooses interaction
  actions. Constant labels use stable merge sorting with browser locale collation;
  post-commit focus uses an indexed name/kind lookup.
- `lab_binding_rows.c` supplies integrator defaults, candidate names, reference
  retention and bound reconciliation. `lab_binding_editor.c` selects visible
  bindings and goal-start precedence from native editor metadata.
- `lab_location.c` projects jurisdiction/town catalogues, calendar defaults and
  returned fields. Named-town restoration checks option identities across awaits.
  C issues a fresh identity token when options are populated or selection changes;
  asynchronous restoration must still own both that token and its option snapshot.
  C selects exact-key, native compatibility-match, coordinate and empty fallbacks
  in that order. JavaScript retains only the awaited request and timezone services.
- `lab_result.c` owns presentation-cache limits, copy sources, digit toggles and
  calendar/result installation. Pending rendering uses request identities and is
  invalidated when another result or restored worksheet replaces the card.
- `lab_evaluation_dom.c` installs supplied solver representations without parsing
  or rewriting TeX, SVG or mathematical source.
- `lab_persist_dom.c` assembles history and local/server save records from the
  native schemas; browser storage failures cannot suppress server saves.
- `lab_payload.c` builds Protobuf request records and applies background mobile
  and eclipse replies after the asynchronous owner has accepted them.
- `lab_events.c` selects editor-refresh, clear, page-inactivity and precision
  actions; calendar precision cannot accidentally trigger integration.
- `lab_widgets.c` owns date-picker opening, navigation, date commits, Today
  selection and measured popup placement, as well as constructing the grid.

The host exposes generic DOM, object, Map, Unicode and geometry capabilities.
Returned values retain their actual browser objects, never transient integer
handles. Native loops release temporary handles per rendered item. JavaScript
continues to deliver DOM events, manage promises, fetch/abort, timers, clipboard,
storage and browser date/time services. Asynchronous adapters retain explicit
freshness checks after awaits; moving display decisions into C does not weaken
request ownership. Mathematical evaluation remains in the native server.

`controls.js` and its route are removed. `wasm/src/lab_select.c` constructs rounded
selection menus and owns filtering, selected/disabled state, opening/closing,
keyboard navigation and change decisions. Town detail columns, accents and
non-Latin labels remain searchable; the browser supplies Unicode normalisation
and string comparison primitives. Native select options remain the source of
truth. Keyboard navigation skips disabled choices, wraps at the ends, and does
not process a search-field arrow key twice through bubbling.

The same C module registers menu, label, keyboard and outside-click subscriptions.
The host bridge attaches listeners idempotently for each DOM node and context;
rebuilding a menu does not duplicate change notifications.

`wasm/src/lab_almanac_events.c` also registers worksheet visibility and totality
actions. It validates server presentation before replacing a card, ignores an
unchanged visibility choice, and orders visibility updates, persistence, rerendering
and totality refresh. Without a retained worksheet it requests a fresh evaluation
without adding history. Browser services run after native dispatch returns;
repeated binding does not duplicate listeners or retain expired WASM handles.
The server's HTML and copy text pass through unchanged.

Menu rendering visits each option but releases temporary handles after each row,
so a large town catalogue does not exhaust the scoped bridge table. Focus,
scroll and change effects retain DOM nodes separately and run only after the C
call releases its handles; resulting event handlers can safely call WASM again.
Failed calls discard their queued effects. Date adapters sit in
`locations.js`, and tooltip adapters in `results.js`, both loaded before event
wiring. Browser regressions exercise 1,500-option rebuilds, keyboard/focus
behaviour, native disabled states, Unicode searches and single change delivery.

`wasm/src/lab_tooltip.c` owns control-hint labels, authored-title precedence, result-card
names, accessibility descriptions and DOM placement. Its fixed ID catalogue uses
binary search. JavaScript only forwards events and retains the active DOM node;
WASM never retains borrowed handles. Repeated hover/focus refreshes do not replace
the original `aria-describedby`, and hiding restores absent, empty or populated
attributes exactly, even for detached controls. Explicitly clearing an authored
title clears its cached hint. Labels are inserted as text, never HTML. Browser
tests cover label precedence, Unicode, focus/hover transitions and restoration.

`wasm/src/lab_widgets.c` builds date-picker month options, weekday headings and all
42 date buttons directly from the existing C calendar model. It handles selected,
today and outside-month classes, zero-padded dates and disabled year-boundary
cells. Invalid displayed months leave the DOM unchanged. Browser code supplies
clock readings and structured dates, positions the popup and delegates button
clicks through one listener instead of allocating 42 listeners per render.

`wasm/src/lab_evaluation.c` owns per-mode preparation, failure-recovery and response
action plans plus status labels. `wasm/src/lab_flow_evaluation.c` coordinates all
seven evaluation modes through the shared continuation runner: C chooses history,
recovery and completion steps, while the host performs requests and awaits their
results. There is no separate JavaScript evaluation workflow or mode-policy loop.
`wasm/src/lab_evaluation_install.c` owns their directly indexed completion plans;
six dedicated JavaScript installers have been replaced by a shared service adapter.
Partial Expression results,
Integrator diagnostics/bindings, DateTime weather follow-ups and awaited
differential-equation solver rendering retain their individual policies.
Preparation flags, diagnostic selection and recovery ordering are decoded only
in C. Named preparation records and response plans replace the duplicate JavaScript
flag catalogue. A plan names allowlisted synchronous browser services; these run
after the WASM handle scope has closed, in native-defined order. Explicit exception
text, partial results and integration raw-error precedence remain distinct.
Native continuations select request-ownership checks at asynchronous boundaries;
the host executes those checks against the native request controller.

`transport.ts` groups its native imports by responsibility. Named field and
measurement indices label the numeric dispatch tables and match the ABI documented
in `wasm/include/lab_dom.h`. Synchronous and asynchronous runners repeatedly ask C
for a plan, dispatch its services, save the final result when requested and stop
at a completion plan. Only plans marked for waiting await their service result;
cancellation prevents later dispatch or publication. Declared failure stages let
C choose recovery without retaining scoped handles.

Plot-control dispatch uses `lab_plot_control_action_t` for change, input, timer,
Auto-click and pointer-down events. Its explicit values retain the browser ABI
(`0` through `4`). `lab_plot_slices_edit()` returns `lab_plot_slice_edit_t` to
distinguish unrelated events, sampling requests and control-only changes; its
target is a scoped browser element handle, not an element index or pointer.

The native browser interfaces use enums for finite choices: worksheet modes,
request operations and outcomes, workflow kinds, editor projections, plot actions
and DOM accessors. `lab_mode_t` in `wasm/include/lab_mode.h` is the shared worksheet
mode contract, including the mode passed to `lab_binding_projection_update()`.
`lab_value_kind_t` names the value classifications shared by the codec and DOM
bridges; their scoped handles remain separate. Explicit enum values preserve the
existing numeric browser ABI. Lengths, indices, handles, bitmasks and packed
dispatcher codes remain numeric, and boundary validation still rejects invalid
selectors before indexing dispatch tables.

Enums also name choices that previously looked like boolean flags: server/local
storage origin (`lab_persist_origin_t`), calendar navigation units
(`lab_forms_period_t`), polygon/segment topology (`lab_surface_primitive_t`) and
absolute/stepped card zoom (`lab_layout_zoom_operation_t`). Their values remain
zero and one. APIs that historically treated every non-zero value as the second
choice retain that behaviour; strict schema-name lookups still reject unknown
origins. Ordinary on/off flags and mode-specific schema field indices are not
enum selectors.

Native action routing uses bounded, directly indexed tables for workflow families,
browser events, worker lifecycle operations and camera actions. Reserved entries
retain their existing no-op, completion or rejection behaviour. Individual handlers
keep ownership, validity and sequencing checks explicit: a table selects an action,
but does not replace the checks that make that action safe. DOM hit-testing and
ordered fallback rules remain conditional where their priority is significant.

`transport_types.ts` groups the numeric ABI, browser service plans, lazy module
contracts and DOM capabilities into separate sections. Plain lookup declarations
replace nested utility types; each service call has a named record and each plan
field documents its role. The service registry accepts callbacks with different
parameter lists, but only the checked dispatcher supplies their native-selected
arguments. Module aliases retain the codec and job controllers' own contracts
without loading them or adding a runtime module wrapper.

Deferred DOM effects capture browser nodes, not native handle numbers. A failed
native call discards its effects; successful calls release their handle scope
before executing them. An effect's event handler may therefore start a fresh
native call. Calling back into the bridge while a native scope is still active
remains forbidden. Effect exceptions propagate after cleanup and stop the rest
of that effect queue. The shared DOM and wire instances use lazy constructor
callbacks so neither accesses the other before both have been initialised.

`wasm/src/lab_evaluation_setup.c` also owns request preparation stages. Visible
bindings are captured before their commit; editor text is captured afterwards.
Only after binding assembly completes does C choose between the authored source
and the last exact input used for a precision change. Equation and
differential-equation inputs are trimmed, whereas Matrix and Integrator sources
keep their supplied whitespace. Calendar snapshots use the existing location
services. The service bridge returns its last
callback's result without awaiting it; a preparation plan explicitly marks that
final callback as asynchronous, and the host checks ownership before proceeding.
Getter-backed views are read lazily and are never overwritten.

`wasm/src/lab_evaluation_weather.c` selects weather completion services. Stale
replies do nothing; failed requests and presentation exceptions retain the current
overview and report weather unavailability. Accepted weather uses the native
section merger before reporting readiness. Native continuations select the
parent-request guards; network I/O remains a browser capability.

Obsolete JavaScript entry points for result-text formatting, binding-value policy
and workspace snapshots have been removed. Their browser regression assertions
call the owning C exports directly; production no longer carries wrappers solely
for test access.

Calculations run in native server workers and Protobuf responses decode in a browser
worker. Before installing a completed result in any worksheet mode, the browser gives
animation and input a turn: a frame callback schedules installation in a subsequent
task, rather than resuming a promise inside the drawing callback. Hidden or suspended
pages use a bounded timer fallback. Native policy rechecks request ownership after
this yield, so an intervening selection cannot receive an obsolete result or save.
This does not move DOM work to a worker; individual DOM updates remain synchronous.
Globe travel does not wait for worksheet calculation or result installation.

Completion has two phases: initial card/editor projection, then persistence and
derivative controls. The second phase reads the live editor after the first has
finished, rather than saving a pre-projection snapshot. Differential equations
await their optional SVG request between phases; current rendering failures keep
the plain derivation, while stale success and failure replies skip completion.
Services stop on the first exception. In particular, Almanac markup must be
accepted before replacing its retained worksheet data, and DateTime saves observe
the evaluated fields. Getter-backed workspace views are never replaced with plain
data properties.
`wasm/src/lab_goal.c` similarly orders successful goal-seek completion and failure
recovery. `wasm/src/lab_flow_goal.c` coordinates the preparation and request
continuations around these plans. History is captured before editor replacement;
browser callbacks retain execution-time getters, request resources and asynchronous
binding preparation. `wasm/src/lab_flow_aux.c` supplies the auxiliary workflow
continuations through the same runner. Native source, target, binding values and
mathematical renderings are used unchanged.

`wasm/src/lab_persist.c` owns the mathematical worksheets' save schemas, local
storage keys, empty-value rules and independent deferred-save tokens. A single
browser adapter captures values and performs local storage and Protobuf I/O.
Expression and Equation autosaves defer by 250 milliseconds when requested;
other saves remain immediate. Superseded callbacks cannot publish old snapshots
or cancel another mode's save. Blank Expression input preserves a pending useful
save, whereas blank Equation input is sent to the server. Empty editors and
integrator bounds retain the last useful local copy; empty Matrix operands clear
it. Local storage failures do not prevent server saves. Token exhaustion fails
closed until the page reloads, rather than reusing a stale token.
Server and local editor restoration also share this schema and a C action plan:
empty or abbreviated saved matrix, differential-equation and integrator editors
cannot overwrite useful text. Server text is trimmed; local editor whitespace
is preserved. Binding-aware restoration obtains canonical text from native MARS,
not from a browser-side mathematical parser.

The freestanding C implementations live in `wasm/src/`, with separate
module interfaces in `wasm/include/`. Each implementation includes its own
header and only the interfaces it uses; there is no umbrella header.
`lab_browser.h` covers the Protobuf codec and scalar limits, while
`lab_host.h` and `lab_dom.h` declare the JavaScript host imports for codec values
and scoped DOM access respectively. Worksheet state, requests, bindings,
presentation and the other browser modules have their own matching headers.
These interfaces are tool-private, not installed MARS library headers.

The retained surface renderer separates display geometry from mathematical coordinates:

- `lab_surface_math.c` provides bounded display arithmetic and quaternion camera operations,
  using the standard `sin`, `cos`, `atan2`, `exp2` and `log2` implementations from WASI libc.
  The library is compiled for WebAssembly and linked into the page module, not called
  through JavaScript. The zero vector still has direction zero; binary zoom exponents
  remain clamped to -1022 through 1023, and invalid gesture ratios still return zero.
- `lab_surface_geometry.c` supplies projection, six-plane clipping, axis placement and
  uniform viewport fitting for WebGL, the canvas fallback and vector export.
- `lab_surface_volume.c` retains exact endpoint text and constructs native zoom-bound
  recipes from a dimensionless binary exponent. It does not evaluate absolute bounds
  using browser doubles.

These C/WebAssembly operations use double-precision display values, not the native
arbitrary-precision matrix or number modules. Native MARS evaluates the range recipes
and performs precision-aware sampling; normalised mesh coordinates then cross the
browser/GPU boundary. JavaScript supplies DOM and pointer-event bindings, asynchronous
request coordination and drawing API access. Pixel layout and approximate readouts
are not the authority for mathematical coordinates. See
[3-D surface interaction](#3-d-surface-interaction) for controls and precision limits.

All page implementations compile into `lab_browser.wasm`. The codec and job
policy also link into the separate `lab_codec.wasm` worker asset;
that smaller module has no DOM imports or worksheet state.
Both compile the allocation-free MARSlib wire core from
`src/protobuf/protobuf_wire.c`, using the public `protobuf_wire-t.h` interface.
Varints, fixed-width numeric fields and bounded field reads are shared with the
native Protobuf codec. Only this source is included: no owning message records,
dynamic arrays, allocator or threading code is pulled into WASM. The shared
helpers have hidden visibility and do not expand the browser ABI. Object
traversal, schema checks, nesting limits and fixed buffers stay in the Lab adapter.
See [Protobuf wire operations](protobuf.md#allocation-free-wire-operations).
Both modules link standard `memset`, `memcpy`, `memmove` and `memcmp` from WASI libc,
without JavaScript shims. Worksheet history compaction and codec message compaction
use `memmove` because their ranges can overlap. Disjoint transfers use `memcpy`,
and length-checked byte equality uses `memcmp`. Static label lengths use `strlen`;
host strings retain their browser Unicode semantics. Fixed buffer capacities,
validation and stable depth sorting remain owned by the application.
Integrator row formatting also uses `memcpy` between its separate, preflighted
workspace buffers. Angle wrapping uses `fmod`, retaining each caller's zero and
negative-angle convention. Two-coordinate screen distances use `hypot` to avoid
overflow or underflow from squaring the coordinates before taking a square root.
Finite checks and special values use `isfinite`, `NAN` and `INFINITY` from
`<math.h>`. The `sqrt`, `fabs`, `floor` and `ceil` compiler builtins remain
intentional: they generate direct WASM instructions, whereas the freestanding
`-fno-builtin` build emits function calls for the ordinary library spellings.
The `wasi-libc` build dependency supplies C headers and a static archive;
its musl maths implementation resides in `libc.a`, not the empty compatibility `libm.a`.
Only required archive members are linked; no WASI system imports are permitted.
System header discovery is disabled for WASM compilations so a missing target header
cannot silently fall back to the host's libc. Generic arrays use owner-thread locking
in non-shared WASM and do not require WASI pthread support. Native arrays retain their
recursive mutexes; shared-memory WASM builds are rejected explicitly.
Application symbols use default visibility and the linker exports them with
`--export-dynamic`; do not use `--export-all`, which also retains library internals.
The codec worker links memory operations but no maths routines. `LAB_WASM_INCLUDE` and `LAB_WASM_LIBC`
override the packaged header directory and archive path. The dependency probe compiles
and links the actual array implementation as well as calls to all five maths functions, the four memory operations and `strlen`
without allowing unresolved imports. Browser regressions also reject unexpected
imports in both modules and check overlapping, unaligned and zero-length memory operations.
Only browser bridge functions listed in `wasm/lab_browser.imports`
(declared in `lab_host.h` and `lab_dom.h`) may remain unresolved. Keep this
allowlist synchronised when changing the bridge. The worker has its own smaller
`wasm/lab_codec.imports` allowlist; other missing functions fail the link
rather than producing a module that fails during browser startup. This also
catches compiler/toolchain differences when building on another machine.
The WASM compiler checks that exported functions have prior declarations, and
generated dependency files rebuild the implementations affected by a header change.
Objects and dependency files mirror the source layout under
`build/<configuration>/wasm/src/`; the shared wire object and its optional
assembly listing live under `build/<configuration>/wasm/marslib/`. Both browser assets live in
`build/<configuration>/wasm/`.
The optional `make lab-wasm-asm` target writes per-source `.s` assembly listings
beside the objects, with separate `.s.d` dependencies. See
[inspecting WebAssembly assembly](building.md#inspecting-webassembly-assembly)
for the command, output and debug-build paths. Normal builds do not generate listings.
Native result-markup generation in `src/calendar/lab_calendar_markup.c` and
`src/evaluate/lab_evaluate_markup.c` runs on the server, not in WebAssembly.

The freestanding sources in `wasm/src/` separate binary transport, worksheet state,
request policy, view policy and form arithmetic. `lab_workspace` owns editor bytes, committed
snapshots, mode selection, precision and back/forward history. It also owns editor
full/display text, last evaluation input and goal-seek source/target bytes in the
same bounded arena. These active fields are pinned, not evictable history.
Exact display matching and source recovery happen in C without interpreting
mathematics; browser properties are read/write views, not duplicate storage in
globals or DOM attributes. The workspace controller also owns editor
capture and restoration policy: blank mathematical input retains the previous
editor, empty saved editors display catalogue defaults, and calendar summaries
always use their form defaults. Restoration does not overwrite saved text.
Binding-aware versus plain-text restoration is selected in C from the mode and
native editor metadata; the browser only applies the resulting DOM update.
Saved result-card metadata is also normalised in C. Each restored variable list
is an independent array, missing labels default to empty text, and only explicit
`false` disables differentiability. Restoring reusable input clears bindings from
the previous mode. Browser code assigns the returned state before refreshing
derivative controls and scheduling layout; absent snapshots use the existing clear
path instead.
The view controller owns each registered result card's zoom and the single
expanded-card selection. DOM attributes and CSS classes are outputs, not state
stores. Changing expansion preserves zoom, and hiding an expanded card collapses
it through the same controller. Registration is bounded to 64 cards; invalid
card operations leave existing state unchanged. Browser adapters retain only
DOM references and apply native decisions, including accessibility attributes.
`lab_requests`
owns request identity, endpoint selection, busy state and stale-response rejection,
including mode changes away and back. Operation names, endpoint paths and expression action names come from
its own policy tables. The browser builds a direct name index once at startup
instead of maintaining a duplicate routing catalogue. Unknown operations fail
closed; inactive requests expose no endpoint.
`lab_forms` owns Gregorian calendar
arithmetic, numeric limits and the date-picker controller. Its open/closed state
and visible month/year live only in WASM. Month/year selection preserves the
input day where possible, clamps leap days and saturates at the supported year
limits. Invalid navigation leaves state unchanged; closed pickers reject edits.
The former `date_picker.js` and `worksheet.js` scripts and their HTTP routes are
removed. `locations.js` retains browser input conversion and clock access;
its TypeScript source, `locations.ts`, uses named service methods and explicit
calendar records. Controller methods retain their owner when passed as callbacks,
and browser dependencies are resolved when an action runs, not during script
loading. Stateless host providers and ownership guards use plain objects, and
the location service table is sectioned by responsibility. The calendar host port
exposes only calendar flags, not editor or result session state.
Rounded-select registries index controllers by element in a `WeakMap`, without
attaching callback properties to DOM elements. Each registry dispatches native
rebuild/synchronisation plans to its own controllers; individual disposal removes
that controller's registration, while registry disposal closes its remaining menus.
Browser number inputs deliberately perform form-value conversion so blank or
invalid text remains `NaN`, rather than becoming zero through `Number()`.
Browser `Intl` supplies time-zone and daylight-saving data; C continues
to own date validation, arithmetic, town matching and picker policy.
`workspace.js` retains browser references and read-only views of the native
year/month. `lab_workspace_dom_references` supplies the control catalogue as
browser-owned references and array snapshots without changing worksheet state.
`wasm/src/lab_widget_events.c` owns opener toggles, navigation, commits,
outside-click handling, tooltip event boundaries and subscription registration.
The generic event bridge deduplicates subscriptions by target, event, dispatcher,
action and browser context, retaining actual objects rather than scoped handles.
Native dispatch returns ordered browser services; commits and focus changes run
after the WASM call returns, so nested browser events can safely enter WASM.
The date picker builds its complete 42-cell grid in one WASM call, including
valid-date, outside-month, today and selected flags. C projects that grid through
the DOM bridge. Invalid months leave the previous buffer unchanged,
and cells beyond years 1–9999 are disabled. `lab_rows` plans active integrator
bounds and reconciles result bounds with retained free parameters in batched
calls. The C binding-row adapter supplies presence/reference flags and applies
returned indices; JavaScript passes structured rows and native reference metadata.
Plans retain authored row values unchanged and enforce the native 256-row limit. The same
module now plans add/remove/toggle edits as index/flag pairs, protects the last
bound, clears bounds when changing a row to Free and appends a replacement bound
when needed. One browser edit handler awaits binding commits and applies the
plan without interpreting mathematical text. Failed plans
leave the previous output intact. Reference detection remains in native MARS,
with stale or incomplete reference metadata conservatively retaining rows. `lab_view` owns
mode/card titles and visibility, control availability, zoom levels, matrix fitting
and compact-versus-wrapped result selection, along with date-picker popup sizing
and placement. It also decides tooltip placement and conditional editor resizing:
overflow enables resizing, deliberate manual sizes survive content changes, and
unused manual sizing resets. The extra-height budget is shared between visible
editors and bounded between 96 and 320 pixels in total. The host supplies measured geometry;
the browser's SVG API resolves intrinsic units and view boxes. Invalid geometry
cannot initiate a wrapped-render request, and non-finite zoom indices select 100%.
JavaScript keeps
DOM events, browser storage, fetch/abort resources, timezone API access, syntax
highlight spans and the application of layout decisions; no mathematical engine is shipped
to the browser.

Convenience adapters used only by browser regression checks live in
`tools/mars_lab/tests/browser/native_adapters.ts`, not in the production scripts.
The private browser fixture injects them and initialises their native-dependent
values after startup; they have no public asset route.

The native jurisdiction catalogue supplies each town's selection key and formatted
coordinate detail directly. `lab_forms_town_presentation` shares the legacy town
formatter when building that catalogue. Town selectors apply those fields without
posting the catalogue back for formatting; the former browser detail cache and
preparation requests are removed. Legacy saved-town matching still uses `/forms`.

Text preparation uses native `string_t` helpers through `/forms` and
`/presentation`. These handle integrator bounds and symbol references, time and
town input, authored binding edits, integration-constant removal, exact goal-seek
starts, matrix layout, Function-card lexical spans and numerical display metadata. Async edits and restoration
are checked for staleness before applying results. Domain conditions and exact
binding values are retained; metadata is installed only after an accepted response.
Function highlighting is limited to 1,024 lexical spans per variant and 64 KiB
of source. Larger programmes retain their full text without colouring; execution
and copying still use the unchanged complete source.

Native presentation metadata also supplies equation solution text, integrator
detail/value text, matrix section-heading spans and normalised calculus cards.
`lab_evaluate_calculus.c` selects derivative/integral expressions, exact and
abbreviated Function variants, numerical values and compact/wrapped TeX. One
browser request handler in `api.js` applies both kinds of card through `results.js`;
scalar matrix calculus uses the same native projection. Native editor preparation
constructs matrix calculus input with validated variable names and retains the
authored bindings and conditions. The former `calculus.js` and its route are
removed, and ordinary matrix evaluation shares the matrix result renderer.
Function text falls back to the native expression
when no programme was returned, and absent numerical values keep Value hidden.
The browser does not infer
these from English status messages or parse the returned mathematics. Almanac
responses contain both all-body and visible-body variants, including exact
clipboard text, compact event times, visibility labels and land-search eligibility.
`lab_calendar_markup.c` supplies escaped HTML for both worksheet variants,
event tables, deferred totality actions and DateTime/weather sections. The browser
installs this native markup and binds DOM events; it no longer reconstructs these
tables or sections in JavaScript. Variable text and action attributes are escaped
before publication, retaining exact Unicode and carriage returns. Browser layout
tests consume native fixtures through Protobuf, including compact clocks,
accessible scrolling and mobile event cards.
Matrix layout requests likewise supply escaped native HTML with exact factors and
cells. CSS uses native column counts to choose intrinsic-width or fitted grids;
JavaScript no longer builds matrix terms, brackets or cells. Ragged input retains
the native plain-text fallback.
Changing the body filter selects a supplied variant without another astronomy
evaluation. Metadata construction is bounded to 256 bodies and 64 events and is
published only after successful preparation.

The remaining JavaScript supplies browser capabilities and asynchronous adapters:
event delivery, measured geometry, clipboard and storage access, Unicode/locale
operations, network cancellation and bridge value marshalling. C owns control
and result projection, while JavaScript still coordinates promises and checks
request freshness at asynchronous boundaries. Local display updates stay
synchronous. WebAssembly cannot directly call browser APIs; moving these
capability wrappers into more WASM-to-host calls would not remove that dependency.

All browser API requests, bootstrap data and application errors use typed
Protobuf envelopes exclusively. JSON POST requests receive HTTP 415 and the
browser rejects non-Protobuf API responses. `response.labData()` decodes the
binary response; it is not a JSON parser. Calendar fallback snapshots in browser
local storage use the same C/WASM Protobuf codec, with base64 solely because
local storage accepts strings. Versioned `.protobuf` keys replace the former
JSON snapshots; old keys are neither read nor deleted. The server's saved state
remains authoritative. Missing, corrupt or oversized browser snapshots are
ignored independently. Scalar browser settings remain ordinary strings, and
the native saved-state file still uses JSON. The schema, binary64 policy
and resource limits are documented in the [Protobuf guide](protobuf.md#mars-lab-browser-wire-contract).
The Makefile probes Clang and `wasm-ld` by compiling and linking a small module.
No Emscripten, Python, npm or JavaScript Protobuf generator is required. TypeScript
compilation produces the host adapters; the Protobuf codec remains native C. Rebuild and
restart the Lab together: an incompatible browser-module ABI reports a startup
error, not a silent JavaScript fallback.

The server registers individual asset routes; it does not expose arbitrary files
under `assets/`. JavaScript uses `text/javascript; charset=utf-8`; the browser
installation manifest uses its standard `application/manifest+json` format.
All assets retain private-access checks, `no-store` and
`nosniff`. `lab_page_catalogue()` builds an owned settings object from native C tables;
`/catalogue` returns it as Protobuf. The former JSON asset and `/catalogue.json`
route are removed. Edit the native tables and rebuild to change packaged defaults;
the existing saved worksheet state still takes precedence.
`lab_page_jurisdictions()` reads configured database storage through the public
jurisdiction visitors and returns owned `options`, `locations` and `towns`
collections, with an explicit availability flag. The native timezone index uses
that complete representation. The browser uses `lab_page_jurisdiction_index()`
for metadata and `lab_page_town_batch()` for bounded pages instead, keeping both
the byte and value-node transport limits intact. A zero `next` cursor marks the
empty final page. Metadata failures fall back to unavailable geography so that
ordinary maths remains usable; metadata requests have a three-second timeout.
`lab_page_defaults()` returns the owned worksheet-default snapshot and
`lab_page_render()` renders the escaped template with request-specific state.
`lab_page_bootstrap()` returns owned startup configuration for the Protobuf wire format.
`MARS_LAB_ASSET_FILE` selects only a custom HTML template; defaults are compiled in
and scripts use the packaged asset directory. Jurisdiction data always comes from the configured database, not from
that custom template directory.

### Native implementation layout

The Lab follows the library's public-interface/private-implementation layout.
These interfaces are private to the Lab application, not installed MARSlib APIs.

```text
tools/mars_lab/
  Makefile          Local entry points, source inventory and shared build rules
  include/          Documented interfaces between Lab modules
  tests/            C regression suite and private test fixtures
  src/
    app/            Command-line options and worker-process supervision
    server/         Opaque server ownership, routes and access checks
    evaluate/       Mathematical worker records, native editor metadata and TeX rendering
    forms/          Native string_t form parsing and symbolic reference metadata
    calendar/       DateTime, almanac, weather and town time zones
    page/           Client template, defaults and escaped substitutions
    mobile/         Private-network discovery and separate QR encoder
    process/        Independent child execution core and built-in calculation adapter
    runtime/        Startup cache configuration and key preservation
    state/          Locked, atomic worksheet persistence
    wire/           Native typed Protobuf adaptation
    worker/         Built-in calculation modes, including Ophelia
    internal/       Controlled white-box test façades
  assets/           HTML template, CSS import list, css/ styles and js/ scripts
  proto/            Versioned Lab wire schema
  wasm/             Freestanding C browser modules
  build/release/    Generated mars_lab, module objects and dependencies
```

Debug output uses `build/debug/`; generated output is ignored by the root
`.gitignore`. The single Lab `Makefile` supplies its source inventory and build
rules when included by the root build. Invoked directly, it delegates commands
to that same root graph, keeping compiler flags and dependencies consistent.
`make -C tools/mars_lab clean` removes only Lab build output, leaving the
library and saved worksheets intact. All ten calculation modes are compiled from
`tools/mars_lab/src/worker/` and linked into the single
`tools/mars_lab/build/<configuration>/mars_lab` executable. There are no separate
calculation binaries. A request starts an isolated instance of that executable
with `--worker MODE`, before listener, browser or cache initialisation; the child
receives only the calculation's arguments and optional standard input. This keeps
timeouts, cancellation, output limits and mathematical global state isolated from
the request handler without depending on scratch console applications.

`make native-lab` builds that same server executable, and `make mars-lab` starts
the web application. Calculation modes are an internal `--worker` interface,
not separate Make targets. Explicit per-mode executable
environment overrides remain available for diagnostics and failure-injection
tests, but are not required in normal operation. The repository's `scratch/`
directory retains standalone examples and experiments, not production Lab workers.

The reusable process core in `lab_process.c` has no calculation-registry dependency.
Server-specific command construction is isolated in `lab_process_worker.c`, so
consumers of generic process execution need not link the calculation modules.

Both module APIs and static implementation functions use module-specific
prefixes: `lab_cal_` for calendar, `lab_eval_` for evaluation, `lab_proc_` for
process handling and `lab_svr_` for the server. Other modules retain prefixes
such as `lab_page_` and `lab_mobile_`. Filenames and opaque type names are
unchanged. The opaque `lab_server_t`
owns its listener and route set: callers create, serve, query its port and free
it without accessing transport internals. Stateless adapters accept borrowed
strings or JSON and return caller-owned results; they do not need artificial
handle types. Module-private headers stay beside their implementation, and
tests needing white-box access use the controlled `src/internal/` façades.

The desktop icon calls the installed launcher, which starts the already-built
`tools/mars_lab/build/release/mars_lab`; its name, icon and browser address
are unchanged. Direct binaries use the configured resource locations or the
build-generated resource database beside the executable. `MARS_ROOT` remains
an optional compatibility fallback for explicit development setups.

Use `make mars-lab-stop` to stop a Lab process belonging to the current user,
or `make mars-lab-restart` after changing the native helper or client.
These targets also recognise older Lab binary names and locations. Restart waits
for the old processes to exit; if shutdown takes more than ten seconds, it stops
with an error instead of launching a competing instance.

### Result-card conventions

Exceptionally large integers use scientific notation at the selected significant
decimal precision, consistently across the native result cards. The cutoff is
65,536 bits, or the working precision when that is higher. A million factorial
therefore displays a short mantissa and an exponent rather than millions of
decimal digits. This is a presentation rule: the calculation remains exact,
and the original input is retained for recalculation when precision changes.
The native formatter applies the limit before creating the response, keeping
large integers within the transport budget.

**Help** opens mode-specific guidance across the full workspace width, temporarily
hiding the editor and result cards. **Return to worksheet** restores them without
changing the input and returns keyboard focus to the Help button. The mode tabs
remain available while Help is open. Cards cover current binding roles, symbolic
evaluation, Function RUN, numerical notation, equation branches, transforms,
matrix operations, integration limits, calendars and almanac tables.

Each mode retains its most recent editor text, binding values and controls
between sessions. Input events save an in-progress edit as well as a submitted
calculation, so moving between modes or restarting the Lab does not restore an
older expression or equation.
Binding cards list variables first, followed by constants; each group uses natural
name order, with `x2` before `x10`. Assigning or clearing a value does not move its row.
The precision toolbar is hidden in Datetime and Almanac modes, where it does not
apply. Returning to a mathematical mode restores it without changing saved precision.
The precision slider changes the working precision used by the mathematical
helpers. Its native-defined positions start at 53 bits (binary64), then 106 bits,
then 192 bits, followed by equal 64-bit steps through 6,656 bits. The maximum displays 2,004
digits after rounding up; it is the first step above 2,000 digits. Binary and decimal
precision are not exactly equivalent. Clicking the track moves one step towards the click;
dragging the thumb previews the
significant-digit count; releasing the thumb or committing a keyboard change saves
the selection and refreshes the calculation once. The accessible value and tooltip
also report bits. The `…` button opens a custom-precision editor with bits and
decimal-digit units, a conversion preview and Apply/Cancel controls. Enter applies
the draft; Escape or clicking outside dismisses it without changing precision.
Custom entries accept 53–262,144 bits or 17–78,913 requested decimal digits;
decimal requests select whole bits whose displayed digit count matches the request. This is the current application
ceiling for the native number module. Existing calculation time limits still apply.
The current result stays visible while a calculation is pending.
A compact “Updating…” status appears in the card header until the latest result arrives;
its tooltip explains that the displayed result belongs to the previous calculation.
The status reserves only inline header space, with no blank notice above the worksheet,
so starting or finishing a calculation does not move the worksheet vertically.
Back and Forward are enabled whenever their respective history direction has an entry,
in every mode, including during calculation. At an empty history endpoint, that
direction's button is disabled; navigation attempts leave any active calculation
alone. Run remains responsive when its input is ready; Run or navigation to an existing
history entry cancels and supersedes unfinished work, and late results
cannot overwrite the latest selection. Copy remains available for the displayed
result. Precision controls also remain available during calculation. Committing a
slider change or applying custom precision cancels and replaces unfinished work
at the new precision; an obsolete result cannot overwrite the replacement.
Previewing the slider or editing a custom draft leaves the running calculation
alone. A calculation finishing during an edit preserves the slider preview and
the open custom draft. Goal seeking remains disabled until calculation completes.
New Almanac history records distinguish automatically supplied zones from manually
entered offsets. Automatic zones are resolved at the saved UTC instant using the town's
IANA rules, or the identified jurisdiction's rules when town rules are unavailable.
Typing a zone makes it manual. Older records without this provenance retain their
explicit offsets; the application does not guess whether they were intentional.
Each mode retains its own precision. Values above the slider maximum show a
Custom readout; moving the slider selects a value within its ordinary range again.
Loading a saved precision does not round it to a slider step, although values
outside the custom-entry bit limits are clamped. The result cards provide independent zoom, expansion and copy
controls; **Use as input** returns a suitable result to the editor.
When numerical results use powers of ten, the mantissa is joined directly to
`×10` and its superscript exponent, without an intervening space. Real and
imaginary components use the same notation. Native display markup applies this
consistently to Expression, Equation, Differential equation, Matrix and Integrator
cards, including calculus values, matrix cells, bounds and error estimates.
Small numbers retain ordinary decimals through the fourth decimal place;
smaller magnitudes use superscript exponents. Practical positive exponents are
expanded to ordinary decimals, with a 4096-place bound on expansion.
Function cards and their Run Output use the same display typography, but copying, running and reusing
their source preserves the original executable notation. Identifiers, quoted
strings and comments are not rewritten; TeX remains independently rendered.
Compact displays retain the exponent when shortening a mantissa. The original
full source remains available through expansion and the card's source metadata.

On a desktop-sized screen, each mode now follows the natural page height rather
than forcing the editor and result panels into the remaining viewport. This
keeps the controls directly below their editor and avoids large artificial
blank areas. A resize grip appears only when an editor genuinely runs out of
space. Result cards still scroll or expand independently when their content
requires it.

## Expression mode

Numerical functions use the native expression registry, including exact-integer
`powmod(base,exponent,modulus)`, bit-length and bit-editing helpers, and primality
proofs. Large integer operands remain exact at every precision setting.
`divmod(a,b,k)` selects quotient or remainder for `k=0,1`; `gcdext(a,b,k)` selects
the GCD or either Bézout coefficient for `k=0,1,2`. The paired trigonometric
helpers similarly accept a zero or one component selector. The
[expression guide](expression.md#value-only-functions-owning) lists these
functions and their domain restrictions. The benchmark catalogue is checked
against the parser to catch functions that would otherwise be available only
through the C API.

Clausen input names distinguish aliases from explicit orders: `clausen(x)`
and `clausen2(x)` both produce Cl₂(x), as does `Cl(2,x)`. Use `Cl(n,x)`
or `cl(n,x)` for a chosen positive integer order; `Cl(3,x)` produces Cl₃(x).
Angles are in radians. Lab's Help includes this distinction; the
[expression guide](expression.md#clausen-functions) lists all accepted aliases.

### Native function plots

Fixed value-only subexpressions, including large factorials and integer helpers,
do not hide derivative and integral actions for the surrounding expression.
Variable-dependent discrete operations still have no calculus controls; numerical
bindings do not change that distinction.

Derivative and antiderivative actions automatically plot the displayed native result
without replacing the input editor. An indefinite integral omits its plot when the
integration variable has a supplied value, while retaining the symbolic antiderivative.
With that variable unset, the generated integration constant remains an adjustable
plot-only slider, initially zero; it never becomes a plotting coordinate. Range changes
and restored mode views retain that result as their plotting source; ordinary evaluation
returns to plotting the input.
Finite Lambert forms of real trigonometric derivatives, including repeated derivatives,
retain real-valued samples and use frequency-aware automatic ranges that avoid the nearest poles.
Complex antiderivatives retain both components, including constant imaginary offsets.
When their derivative identifies a finite circular progression, automatic bounds use
its pole-aware window; parameter slices are applied before complex sampling as well as real sampling.
An automatic complex-plane viewport pads a transverse span smaller than one display
pixel, keeping an almost horizontal or vertical curve visible without changing its samples.
Entering the expanded derivative sum directly uses the same native recognition:
`sum(k,1,N,k*(tan(k*x)^2+1))` retains its summation on the left of the TeX identity
and uses the corresponding Lambert form for the result cards and plotting.
For this input the closed result is `-4*lambert_S(-1,exp(2i*x),1,1,-1,N)`;
the rendered answer also includes the definition of `Λ`.

Real curve sampling can concentrate deeper refinement around narrow finite peaks
within its existing evaluation budget. A wide input range therefore retains steep
smooth arcs instead of introducing artificial gaps. Dense circular progressions
outside a proved pole-free window retain a balanced subdivision allowance, so
refinement does not spend the whole budget chasing their singularities.

Nested roots and powers use the expression module's guarded native sampler on
their positive real branches. Uncertain points and branch boundaries retain
ordinary native evaluation, and non-real surface regions remain gaps. When
optional surface refinement exceeds the output allowance, the full-size validated
grid is reused without repeating its numerical sampling. A smaller grid is sampled
only if that full-size fallback also exceeds the allowance.
Reusable calculation workers also use the number module's indexed temporary
ownership, so a large surface does not repeatedly scan its growing set of live
numbers. Request cleanup still releases all remaining temporary numbers.

Single-real-input functions with non-zero imaginary samples have four linked
views inside the Plot card: a rotatable three-dimensional curve with input, real
and imaginary axes; an equal-unit complex-plane projection; real and imaginary
components; and amplitude. One adaptive native sample supplies all four views,
including their domain breaks. Amplitude uses the native hypotenuse operation on
the real and imaginary components, equivalent to complex absolute value without
forming an avoidable squared intermediate.

Interior zero-coordinate guides are dashed, distinguishing them from solid data
curves. Domain breaks remain disconnected in each projection. Near singularities,
the last finite sampled point is not a finite limit of the function.

The views form a two-column grid on wide displays and stack on narrow displays.
The four-view grid uses a single narrow outer gutter and compact gaps between
cards. Cards fit their content instead of stretching to match a neighbouring camera
panel. Each plot scales to fit its card without horizontal scrolling. Expanding a view
retains the expression title, which is rendered natively in all four projections, and
replaces the entire grid with that projection; collapsing restores all four views.
The outer Plot card retains its own expansion. All four chart viewports are height-limited
to fit the browser viewport, rather than growing indefinitely with the card width.
Expanded curve views use thin,
non-scaling strokes so enlarging the chart does not magnify line thickness.
Camera controls are docked directly below the 3-D curve, inside its own card;
they follow that view through expansion and are hidden when another projection
is expanded. The curve's display height is limited to leave viewport space for
its controls. Compact camera sliders fill their fields, with smaller desktop rows
and larger touch targets on coarse-pointer devices.
The controls continue to work after docking, expansion and mode restoration.
Range gestures update only their targeted complex-view card; sibling charts and
the retained 3-D camera are not replaced. Wheel gestures outside the individual
cards do not fall through to the first chart in the grid.
Releasing a camera gesture on a coarse preview requests full native detail;
the preview notice disappears when that full-detail result replaces it.
Evaluate (including the editor's keyboard shortcut) resets plot bounds, automatic
height, camera orientation, zoom and slice controls, even for unchanged input.
It also clears individual plot expansion and restores the complete four-view grid.
Internal plot redraws and precision-only reevaluations retain their current view.
The input range panel has Auto and Manual choices, independently of vertical
scaling. Auto is the default and lets the native plotter choose the interval;
Manual reveals the From/To fields. Returning to Auto clears explicit input bounds,
including retained zoom coordinates. Evaluate restores Auto. Restored or
gesture-selected input bounds select Manual.
Automatic complex sampling initially
uses the input interval from −10 to 10; manual input limits override it. The complex-plane view preserves
equal coordinate units in a square native viewport, centred vertically within its card.
Amplitude starts at zero to avoid magnifying numerical
round-off in an otherwise constant magnitude.
In Auto or Fit all, wheel, button and pinch zoom in Components and Amplitude
change the input interval while retaining native automatic height. Manual limits
enable two-axis zoom, which can intentionally move the curve outside the viewport.
Components use gold for the real part and teal for the imaginary part, with a
boxed native legend and numerical vertical ticks but no redundant “Value” title.
Dragging inside Components or Amplitude pans its input and
value axes; these two views share the manual value range and all projections
share the newly sampled input interval. Mouse and touch gestures use the same
native pan path. Amplitude retains its input-axis label and numerical ticks,
without repeating the card's amplitude heading beside the vertical axis.
During an ordinary drag, the existing full-detail SVG is translated locally;
native resampling runs on release rather than replacing the chart mid-gesture.
Ticks, tick labels, grid lines and zero guides move with their corresponding
coordinate axis during the preview; out-of-frame ticks are hidden until the
native redraw supplies the new tick layout. Axis titles and the frame stay fixed.
Hover inspection is suspended during dragging, and the gesture reuses its initial
screen scale instead of repeatedly measuring the chart after moving its curves.
The Complex Plane and space curve use Gothic ℜ and ℑ axis titles. Dragging the Complex Plane pans
its real/imaginary viewport independently of the sampled input interval and the
other projections. Its zoom and Reset controls also operate on that viewport;
equal coordinate units are preserved, so circles remain circular.
The space curve returns to vector SVG after interaction stops, including its
axis arrows and labels. Dragging resumes the retained local preview immediately;
the idle SVG uses the same C/WebAssembly projection without resampling or resetting
the camera. Surface meshes retain their existing renderer.
For 3-D curves, zoom narrows or widens the sampled input interval about its
centre and requests fresh native samples. For example, 200% selects half the
original input span; it does not magnify and crop the existing image. The real
and imaginary ranges are fitted to the new samples, preserving the camera
orientation and the coordinate box's original proportions. Narrowing the input
interval spreads the selected section across the x-axis rather than shortening
that axis. Only the 3-D card is replaced; the other projections retain their
views. Reset restores the input range from before zooming.
The zoom slider retains its track while the thumb moves; wheel or pinch gestures
can extend it, and Reset restores the original track. During refinement, the preview
uses the actual sampled interval, including offsets caused by missing finite samples.
Failed or superseded refinement restores the last accepted curve and zoom setting;
it does not leave an unrefined preview or overwrite a sibling plot's newer controls.
An interval containing only real values remains a 3-D curve with zero imaginary
component; zooming does not switch that card to a different plot type.
Rotation uses a fixed enclosing-sphere fit to avoid changes of apparent scale
as the camera turns. The initial drawing uses that same fit, avoiding a framing
jump on the first camera interaction. The settled SVG
batches same-colour segments while preserving their native gaps.
Hover near a space-curve segment to show a marker and its approximate input,
real and imaginary coordinates. Inspection interpolates the displayed native
samples, never across a domain gap, and follows the current camera projection.
The marker and tooltip disappear during gestures and are not included in copied SVG.
The cursor changes from a dragging hand to a crosshair on a curve hit. The outlined
marker stays above both the canvas and tooltip, including while the plot settles
back to SVG; moving between the figure and its curve paths does not dismiss it.
Pointer entry also restores inspection when a replacement SVG arrives beneath
a stationary mouse, without requiring an extra mouse movement.
Retained 3-D viewports clip overlays instead of creating scrollbars, so inspection
cannot resize the plot repeatedly. Idle redraws re-pick the stationary pointer;
leaving the plot or starting a gesture clears that pointer state.

Real-only samples retain the existing real-curve presentation. Distributional
Fourier results retain their components and labelled impulse weights, with an
explicit notice that the full distribution has no pointwise 3-D, complex-plane or
amplitude view; they are not passed to the ordinary complex-function sampler.
Plotting just the non-impulse curve in those views would omit part of the result.

Supported Fourier distributions use real and imaginary curves for the regular
part and thin dotted-tip stems for Dirac impulse weights. A stem is not a finite
function value. A boxed legend pairs curve lines and matching impulse stems with their
labels, using separate colours for all four component/series combinations. It sits
in a reserved strip above the axes, without covering curves or impulses. The
vertical axis reads **Value / weight**. The spectrum title displays the authored transform;
identically zero sampled components do not add duplicate curves or legend entries.
The explanatory caption sits beneath the figure, aligned with the vertical axis.
Distribution spectra hide the plot-type selector because ordinary curve/surface
selection does not apply to them; input and vertical range controls remain available.

The native transform display retains one complete identity, including its Dirac
impulses. Principal-value and finite-part qualifications remain explicit; the compact
TeX operator `Fp` denotes the Hadamard finite part; the half-line case uses a unit cutoff. Curve-only
pointwise exclusions are not appended to this distributional identity.
The complete distribution remains in the copyable Expression and Function output;
it is not replaced internally by a punctured ordinary function. Unsupported or
infinite-series forms retain their complete distribution notation.
For mixed curve-and-impulse spectra the default frequency window is −10 to 10, with editable bounds;
automatic height limits retain impulse weights as well as the regular curves.
Infinite impulse sums show the first 100 terms, with no term count in the title.
Spectrum titles retain the authored mathematical transform rather than replacing it with the impulse sum.
Pure impulse spectra use uniformly thin, equal-height stems with dotted upper
sections and no arrowheads. Their heights are schematic; hover titles give the
coordinates and weights. Only horizontal-range controls apply, including zoom.
Installing a spectrum clears retained surface and second-variable selections;
zoom changes only its frequency interval, and Reset restores the preceding view.
Automatic bounds include zero and fit the preview's support. These conventions
give two-sided spectra a small margin beyond both endpoint impulses; the zero
axis then lies inside the chart rather than at its right edge. They
apply to all pure impulse spectra, not just the zeta transform.
The complete series remains in the symbolic result. Delta derivatives and
nonlinear products of distributions are not approximated as narrow peaks.

**Evaluate** in Expression, Equation, Differential Equation and Integrator modes installs the
mathematical result cards first, then generates a separate **Plot** card asynchronously.
Expression results without a non-constant plotting variable, or with an unresolved
transform or undefined function that prevents numerical evaluation, leave the Plot
card hidden. Varying ranked solution selectors, including `zetainvn`, also omit
the card: selecting a root by height at each input does not define a continued
curve. Numerical evaluation and the ordinary result cards remain available.
The same native eligibility check rejects direct curve and surface requests;
wrapping a ranked selection in a real-part, imaginary-part or magnitude operation
does not make it a supported curve. A genuinely fixed ranked value may still be
a coefficient in an otherwise supported expression.
Native operation metadata determines this before scheduling a plot;
an unsuccessful automatic range search alone does not make a result ineligible.
Supported numerical integrals and sums remain eligible even without an elementary
closed form. There is no separate Plot button.
Plot failures remain local to that card; they do
not hide successful mathematical results. New evaluations, editor changes and mode
changes invalidate obsolete plot work. Plotting does not keep Evaluate busy.

**Plot type** offers **Auto**, **2-D curve** and **3-D surface**.
Auto chooses the type automatically. Automatic selection draws
a surface when another non-constant variable is unset; otherwise
it draws a curve. The first eligible remaining variable becomes the second
axis; **Second variable** can override this choice. Additional unset symbols
receive plot-local slice controls rather than becoming extra axes.
Explicit 3-D mode can sample two variables even when their worksheet values
are already supplied. Constant bindings remain parameters, never automatic axes.

Automatic two-coordinate equation framing probes beyond the first discovered
contour, allowing nested components such as both equatorial circles of a torus
to share one view. Enclosed components are checked in wider windows until their
extents stabilise, within a bounded discovery budget. Explicit coordinate limits
remain fixed. Finite sampling cannot certify that every remote or tiny component
has been found.

Three-dimensional axes share the surface's perspective. Where an axis passes
behind the surface it retains 40% opacity, so its course remains clearly visible;
sections in front remain solid. The torus hole therefore leaves the axes solid
where they are unobstructed. Software drawing and SVG export use the same rule.
Camera fitting includes extended shafts, cone tips and axis names, with sixteen
pixels of clearance inside the viewport. Rotating towards an edge therefore
keeps the arrow clear of the plot card's padding without changing the sampled ranges.

#### Parameter slices

In Equation mode, unset constant bindings use plot-local parameter controls too.
They do not count towards the three-coordinate plotting limit. Supplied constants
stay fixed, and slider choices change only the isolated plotting problem; the
worksheet and its symbolic solution retain their original bindings. Both implicit
curves and three-coordinate meshes use those selected parameter values. Exact
supplied constants are re-evaluated from the original source at the precision
needed by the viewport, including deep zooms.

Supplied finite real coordinate values select a cross-section. Fixing `x` leaves
a two-dimensional contour in `y` and `z`, including when `x` was the selected first
plotting variable. The native worker chooses an unset coordinate and updates the
axis choices. Clearing that value restores the three-dimensional surface. The
coordinate's variable/constant role is preserved.
Plot replies expose the ordered coordinates in `plot_axis_names`; these drive
the browser's axis choices without reinterpreting the equation.
The native plot caption substitutes supplied coordinate and parameter values,
leaving only the active plotting coordinates symbolic. Exact fractions and radicals
are retained and simplified in both the plain and TeX captions. Thus fixing `z = 1`
removes `z` from the equation above its two-dimensional cross-section. Clearing
the binding restores it to the surface caption. This also applies to cached
plots and exported headings; the worksheet and its symbolic solution remain unchanged.
Captions use lossless decimal alternatives when they are shorter than an exact fraction. Long decimal
literals show an explicit ellipsis after their leading digits, in both plain and TeX headings. This is
caption formatting only: sampling, saved bindings and full-precision result cards retain every digit.
Editable binding rows preserve authored decimals and symbolic arithmetic across Expression, Equation
and Matrix modes, rather than replacing them with their evaluated numerical representation.

Up to eight additional unset parameters share a compact vertical slider panel
to the right of the chart, keeping the curve or surface visible while adjusting a slice.
For a 2-D expression curve, unset constant bindings receive these controls too:
`@S 1/sqrt(2e^y+C) dy` plots against `y` with a labelled `C` slider to explore
the family of curves. Its elementary closed forms avoid repeated quadrature.
Unset free variables are not silently treated as constants in an explicitly selected 2-D plot.
Vertically stacked radio buttons select the parameter when there is more than one; only
one slider is visible at a time. Switching preserves each parameter's value and
limits without resampling. The panel is hidden when there are no extra parameters.
Each parameter has an exact-value field and **Auto**/**Manual** range choices.
Every **Evaluate** selects Auto, including re-evaluation of unchanged input.
Auto hides the lower and upper limits; Manual reveals them for editing. Returning
to Auto requests fresh native limits, retaining the current value when it lies
within them and otherwise choosing the native starting value. Range mode is
remembered independently for each parameter. Supplied
worksheet bindings remain fixed; slice controls never rewrite the worksheet.
The plot title identifies the current parameter values, including in exports.
Native results with no supported numerical form omit the Plot card. A failed
automatic range search still leaves the range controls available for a manual
retry, because a failed search does not prove that no plot exists.

Native C selects initial limits. A limited structural domain analysis handles
principal inverse sine and cosine with affine parameter dependence and bounded
real trigonometric residuals. Other expressions use bounded real-value probes
on a fixed 25-point axis grid; this is a useful starting range, not a proof of
the complete domain. Zero is preferred when suitable. Limits remain fixed while
dragging and can be edited when a different range is needed.

For example, evaluate `acos(sin(2-x*y)+z)` with all three variables unset.
The output is an `x,y` surface with a `z` slider initially at zero, ranging from
−2 to 2. The accompanying README test prints:

```text
Surface slice ready: x,y axes; z = 0; slider limits: -2 to 2
```

The slider sends integer positions over its selected interval. Native numerical
arithmetic calculates the parameter value at sufficient precision; JavaScript
does not interpolate mathematical coordinates. Typed exact values are retained
independently of the rounded handle position. During dragging, coarse previews
are requested one at a time, with only the newest pending position retained;
release requests full detail. WebGL displays the sampled mesh, but does not
interpolate between mathematically different slices. An empty slice keeps the
controls available; when a previous plot is retained, an explicit notice marks it
as the previous view.

#### Surface axes

For example, enter `x^2 + y^2`, leave both variables unset, and press **Evaluate**.
With **From** −2 and **To** 2 in each variable group, the output is a shaded
paraboloid titled \(u(x,y)=x^2+y^2\). At the default view, the rightward base axis is
the first variable, the leftward base axis is the second, and height is the formula value.
Arrows at the positive ends identify the two variable axes by name and the
height axis by `u` (the formula value). The native renderer chooses an unused
name: `u`, then `v`, then `w`, then numbered `u` names, avoiding all existing
variable and constant bindings. The title uses the selected first and second
variables in that order; the height axis uses the same function name.
They follow the camera; their text stays
upright. No surrounding box is drawn. The formula title, expansion and copying
work as for curves.

The accompanying README test prints:

```text
Surface plot ready: u(x,y) = x^2 + y^2; height axis: u
```

Plot type, variables, ranges, Y scale and camera controls live inside the
**Plot** card, below the image, including when the card is expanded. Changes
redraw automatically after a short pause; no update button is needed.
Choose variables using the compact radio buttons populated from native binding
metadata. Automatic plotting uses the selected first variable, initially the
first available variable in the native catalogue;
the second is chosen automatically unless an explicit radio choice is selected. The same variable
cannot occupy both axes. Each variable keeps its **From/To** pair together.
The vertical-range controls are available for both curves and surfaces; the
3-D camera controls are displayed only for surfaces.
Complex 3-D views are automatically resampled at lower detail when their SVG
would exceed a 6 MiB chart budget, leaving room within the 8 MiB response limit
for the title and other fields. The complete requested coordinate range is
retained; facets are not truncated. Sampling detail remains available in plot metadata,
without an annotation over the chart.
Zoom in for finer sampling. This safeguard does not impose a fixed zoom-out limit.
For equal sine/cosine expressions, the native ordinary-precision mesher separates
the two periodic phase families before triangulation. This avoids joining the
wrong sheets at crossings. Extremely crowded views that exceed the bounded sheet
or output budget are rejected with a request to narrow the bounds, rather than
silently omitting sheets. Other expressions and high-precision local frames retain
residual sampling; finite sampling cannot guarantee discovery of every component.
Plot settings use compact button-style radio choices, not dropdowns. Choosing
**Auto** for the range clears explicit bounds and hides all bound-entry fields
in Expression, Equation and Differential Equation plots. For a single variable,
the whole range panel, including its heading and border, is hidden until **Manual**
is selected. Axis choices remain available when there are multiple variables.
The separate **Manual limits** setting reveals vertical bounds. Blank horizontal bounds
remain automatic. Manual vertical limits wait until both fields are filled.
Delayed edits are discarded after a worksheet change or newer explicit request.
Incomplete or invalid live bounds leave the last valid plot visible and show
validation feedback above the drawing, explicitly identifying the retained view;
correcting the bounds redraws the plot.
Failed plot redraws also retain the previous coordinate-bearing view and show a
separate diagnostic. Zoom out or use **Reset** to recover; the zoom buttons never
switch to enlarging the diagnostic while a previous plot is available.

#### 3-D surface interaction

The compact **3-D view** controls come first, directly beneath the chart. The **Zoom** slider
starts with a 12.5% to 6400% coordinate-volume range and extends as zoom continues,
with 100% as the initial ranges. Its readout follows wheel, pinch and button zoom,
using a binary exponent at extreme scales. Horizontal spans change by the
same factor about their current centres; height follows the policy described below.
Axes remain fitted to the chart.
Gesture instructions are in **Help**, rather than beneath the sliders.
The **Azimuth** slider in **3-D view** rotates around the surface; **Elevation** tilts the view;
**Roll** turns the view clockwise in the screen plane. All three support mouse,
touch and keyboard adjustment, with live degree readouts.
The defaults are 315°, 30° and 0°, respectively: both horizontal axes initially
increase from left to right, and the height axis increases from bottom to top.
Rotating the view changes their screen directions without reversing the values.
Azimuth and roll span a full turn; elevation accepts −90° to 90°.
For the example above, set azimuth to 120° and elevation to
40°: the output is the same paraboloid viewed from the other side, with its
three ticked axes and formula title retained. Orientation controls update the retained
WebGL view live and remain local when released: no sampling or SVG redraw is
requested merely because the camera moved.

Alternatively, **left-button drag** or **drag with one finger** over a 3-D plot
to turn a virtual trackball. Dragging can pass over either pole and turn the plot
upside down. Hold **Shift** when starting the drag for screen-plane roll.
The initial pointer position and unit quaternion anchor the gesture; orientation
is never reconstructed from rounded slider readouts during dragging.
Azimuth, elevation and roll remain useful explicit controls. At a pole, their
Euler representation is ambiguous: the readout retains the previous azimuth,
while quaternion rotation remains unrestricted. Crossing a pole can change the
equivalent Euler readouts abruptly without a discontinuity in the camera.
The projected volume is fitted uniformly to the available chart space during rotation.
Height grids and implicit meshes preserve equal coordinate units on all three axes;
shorter numerical ranges occupy proportionately shorter edges, without axis stretching.

The three scales lie on adjoining edges of the outer plotting frame, meeting at
their actual viewport corners rather than crossing through the surface. The same
native frame selector keeps the initial SVG, interactive view and copied
drawing consistent as the camera rotates. It considers the projected length of
each scale and separation at adjoining corners, avoiding a short depth scale
folding back over another axis. At least two edges remain on the silhouette;
equally readable arrangements favour the lower-left outline.
During rotation, the selected edges remain fixed until their exterior placement
or projected clearance becomes unsuitable. Compatible refinements and saved
views retain that arrangement, so small reversals do not flip the scales back and forth.
The formula occupies a separate heading band above a 3D chart, clear of its rotating scales.
Labels use larger type, emphasised axis
names and a dark outline; crowded numbers are omitted while tick strokes remain.
Tick strokes are thinned only when their current projected spacing is too small,
prioritising zero and the outer values. The full tick catalogue is retained, so
rotating or resizing an axis restores intermediate marks as soon as space permits.
Mathematical bounds and scale values remain unchanged.

Only 3-D plots use shaded cylindrical axes with solid cone arrowheads. Their
surface, axes and tick positions share a pinhole projection: camera coordinates
\((X,Y,Z)\), with depth increasing away from the eye, become
\((c_x+fX/(D+Z),c_y+fY/(D+Z))\). The eye distance is four enclosing-sphere
radii. Equal coordinate intervals appear closer together farther away, and
end-on surfaces are foreshortened. Axis thickness follows the projection of
constant-radius cylinders. Label sizes follow the same reciprocal-distance law,
referenced to a readable size at the far sphere plane. A face-on view keeps the
depth scale joined at a box corner when that edge direction is hidden by the
front face. Two-dimensional plots retain their existing axes and projection.

The HTML plot container reserves touch gestures before movement starts, including
touches near an axis. Page scrolling remains available outside the plot.
The complete native mesh stays in a persistent WebGL viewport, with depth testing.
Geometry and label canvases are redrawn at their displayed device-pixel size when
the plot is resized or expanded, rather than stretching a fixed-resolution image.
Backing dimensions are capped at 4096 pixels per side and the WebGL device limits.
Mode snapshots retain clean native SVG and the camera/volume state, not canvas
pixels or GPU resources. Returning to a mode recreates its renderer without
requiring another evaluation.
A depth-sorted canvas is the fallback when WebGL is unavailable or its context is
lost. HTML overlays align the canvases to the fitted plot and retain the native
TeX heading. Pointer movements are coalesced at animation-frame boundaries.
Releasing a gesture leaves the same viewport and geometry visible, ready for the
next gesture. Escape, losing browser focus or a cancelled pointer restores the
starting orientation; a superseding plot invalidates an unfinished gesture.

Recognised finite sine, cosine, hyperbolic sine/cosine and exponential sums use
their native closed form for range detection, curve values and derivatives.
This includes polynomial weights through degree six, such as the
\(-k^2\sin(kx)\) summand obtained by differentiating a sine sum twice.
Their integer upper bound must be fixed with respect to the plotted coordinates.
At removable singularities, including the sine/cosine formula at zero, evaluation
falls back to the authored finite sum so valid points remain visible. Weighted
formulas also check for cancellation close to these points. If the guarded double
plan cannot safely evaluate a weighted moment, the worker raises its mantissa
precision according to the small denominator before evaluating the compact form.
It restores the ordinary plotting precision afterwards. First and second
sampling derivatives reduce the differentiated sum to separate weighted moments,
avoiding repeated differentiation of a large quotient. This keeps cubic and
quartic weighted plots on the compact numerical path even near zero.

Sampling and camera presentation are separate. Native MARS still supplies the
normalised coordinates, colours, tick labels, precision checks and domain gaps.
Axis arrowheads always point towards increasing coordinate values, independently
of camera rotation or the exterior frame's traversal order. They extend past the
upper coordinate endpoint so their direction remains clear at shared corners.
No expressions are evaluated or algebra rewritten in the client. Initial and
replacement geometry currently arrive in the native SVG transport; the client
does not request new SVG for camera movement. Editing coordinate bounds requests
new native samples. The old view remains available while that request runs.

3-D wheel zoom, pinch gestures, the Zoom slider and the zoom buttons change all
three coordinate spans uniformly in Manual height and for implicit meshes, not the on-screen size of the axes.
For explicit height grids in Auto, zoom instead changes the two horizontal spans;
the preview retains its sampled height and native refinement selects a fresh Auto
height for that region. The complete box is refitted uniformly, preserving equal
coordinate units even when its proportions change. The selected
volume stays centred on the starting volume. The retained mesh is transformed and
clipped at all six faces immediately; tick labels follow the selected bounds.
On release or after a short pause, native MARS samples that volume at full detail,
subject to the chart budget and its range-aware precision policy. The preview
remains interactive meanwhile.
A new zoom or rotation cancels an obsolete refinement; late replies cannot restore
old bounds. Rotation preserves both the selected volume and quaternion orientation.

Zoom is represented by a binary exponent rather than rounded absolute browser
coordinates. C/WebAssembly owns quaternion rotation, projection, clipping and
gesture mathematics. It sends a fixed-size native range recipe based on the
original endpoints, retaining authored symbolic bounds where supplied and native
round-trip decimal bounds for automatic ranges; native MARS evaluates that recipe and samples using
its arbitrary-precision number module. Successive gestures do not nest recipes
or rebase through double precision. The slider follows the current exponent,
allowing continued zoom beyond its initial range. The controller permits binary
exponents from −1024 to 32000; native plotting retains its 65,536-bit resource
ceiling and may reject a request requiring more precision. GPU coordinates are
normalised before conversion to display precision. Reset restores the original range controls
and height policy, including Automatic. Editing bounds manually establishes a new
zoom baseline after the native result arrives. Empty volumes retain their axes
and controls, allowing zoom out or Reset to recover the surface.

Auto height includes the full finite sampled extent unless extreme tails trigger
the robust range policy. Equal coordinate units do not require equal axis ranges:
the entire volume is fitted uniformly inside the card, with space for labels.
Selecting Auto or Fit all discards a clipped zoom preview even when the returned
mesh is unchanged. Manual height and implicit meshes retain strict coordinate-volume
zoom: refinement does not expand the height again or undo a microscopic selection.
Fit all also uses strict volume zoom; select Auto for an explicit surface whose
height should follow the horizontally selected region. Auto's extreme-tail safeguards
remain in effect for poles and unusually large values.

Zoom-generated range fields use interval-aware precision: broad intervals show
short bounds, while narrow intervals retain more digits, without trailing zeroes.
The C/WebAssembly formatter covers all three axes. Displayed values do not replace
the exact sampling recipes; manually entered bounds retain their authored precision.
During microscopic zoom, controls retain the recipe until native decimal labels arrive.
Preview tick labels that cannot be represented safely are omitted until refinement finishes.
For a very large single zoom jump, axes remain interactive while old geometry outside
the safe relative GPU range is hidden until fresh native samples arrive.

**Copy** generates SVG on demand from the current mesh, orientation and zoom,
including the native TeX title and projected axes. SVG uses depth-sorted triangles
rather than a GPU depth buffer, so intersecting triangles can have different
occlusion in the vector export.

This also works when expanded. Right-click keeps its normal behaviour.
Two-dimensional plots retain SVG rendering; dragging pans and wheel zooms
their sampled ranges. A second finger on a 3-D plot starts pinch zoom; further
fingers are ignored. Touch and pen gestures do not change page scrolling outside
the plot.

Wheel zoom is captured only inside the projected coordinate volume. Plain wheel,
**Shift+wheel**, **Alt+wheel** and **Ctrl+wheel** all zoom, matching the Almanac
globe's wheel behaviour. Up zooms in and down zooms out; the camera does not rotate.
Labels, headings, margins and empty corners outside the projected box leave the
wheel available for page scrolling. Drag to rotate, or Shift-drag to roll;
the camera sliders also remain available. Wheel zoom is inactive during a drag.
Axis numbers are spaced to avoid collisions at shared corners and during
rotation; crowded numbers may be omitted while their tick marks remain visible.

Surfaces start with 70×70 uniformly sampled vertices (9,522 triangles for a complete grid)
and an adjustable perspective view, with
blue/teal/gold height shading. Automatic height scaling crops extreme spikes near
poles so they do not flatten the rest of the surface. **Height range** in the Plot
card offers **Fit all** or **Manual limits**; enter a finite **Minimum** and
**Maximum**; the plot updates automatically. **Auto** restores automatic cropping.
The range applies to the height axis named in the formula title (usually `u`),
not either independent variable. Rotation previews and animation use the same
selected policy; manual limits remain fixed. Clipped facets stop at the chosen
heights rather than creating flat caps. Full-quality plots also sample edge
midpoints and cell centres. Cells whose interpolation error exceeds 0.2% of the
sampled height span subdivide locally, up to two levels and 10,000 leaf cells.
Cells containing both real and non-real samples also subdivide before being
discarded, preserving more of the valid surface near domain boundaries. Unresolved
boundary cells remain omitted at the refinement limit rather than bridging detected
non-real samples.
Shared boundary vertices join coarse and fine patches without cracks. The native
sampler retains precise coordinates; only normalised error estimates use doubles.
The original uniform grid still determines robust height statistics, while new
extrema extend an untrimmed automatic range. Manual limits remain unchanged.
Preview plots skip this extra work. If the refined response is too large, the
sampler retries the complete 70×70 uniform grid before considering a coarser grid;
optional refinement must not lower the baseline resolution. Individual facets
are never discarded to meet the response-size limit.
Refinement is bounded rather than a guarantee that all oscillations are resolved;
narrow the axes for finer detail. Steep finite facets are not deleted merely for
their height differences. Missing real values leave holes. Opposite-sign edges
receive up to eight bisection probes: non-real/non-finite interiors or sustained
growth beyond eight times the endpoint magnitudes mark sampled gaps. This is a
bounded singularity heuristic, not a domain proof. Coarse
7×7 higher-precision checks increase the working precision when needed; the
normal starting mantissa is 53 bits, independent of worksheet precision.
Neither sampled binding is changed in the worksheet. Local refinement does not
guarantee detection of every pole or narrow feature. See
[surface rendering limitations](plot.md#height-surfaces).

Evaluate an expression with a variable to generate its plot. **From** and **To** select the parameter
range; bounds accept native mathematical text, including
`-@pi` and `@pi`. Other parameters must have numerical bindings. The chosen
variable is sampled independently of its worksheet value, which is preserved.

Blank horizontal bounds mean **Automatic**, independently for each endpoint and
each surface variable. The native worker probes the expression at bounded
coordinate scales, including intermediate scales between powers of ten, looking
for enough finite real values and visible variation. Well-populated discrete
levels count as variation even when there are no intermediate heights;
it trims invalid outer margins only where no bound was supplied. An entered
endpoint is never moved. This is an expression-dependent viewing heuristic, not
a fixed −10-to-10 range or a proof of the complete real domain. It can miss narrow
or distant features; when no useful window is found it reports that automatic
range selection failed and asks for explicit bounds. That failure does not prove
the expression is unplottable. Explicit ranges bypass this range search.
Plots retain gaps inside the chosen window.

For example, enter `asin(x)`, leave both bounds blank, and press **Evaluate**.
The output is the inverse-sine curve over its real interval:

```text
Automatic curve: asin(x), x from -1 to 1
```

The **Vertical range** (curves) or **Height range** (surfaces) sub-card offers
**Auto**, **Fit all** and **Manual limits**. Auto is the default.
Automatic scaling
uses a horizontally distributed range estimate for curves, or finite grid heights
for surfaces, to keep extreme values near poles from flattening the rest of the plot.
It is a viewing heuristic, not a proof of divergence. Cropping adds no visible annotation.
Fit all includes every finite sampled value.
For Manual limits, supply finite **Minimum** and **Maximum**, with minimum
strictly below maximum. Changes update the plot automatically.
Tick labels use rounded decimal steps, never fractions; very
large or small labels use `×10` with superscript exponents.
Solid bottom and left axes sit beside the numerical tick labels, with the top
and right edges open and no axis titles. Interior zero guides remain visible.
Teal curves, muted green-grey axes and tick labels, and a faint dashed grid
complement the gold TeX heading. These native SVG colours are preserved when
the plot is expanded or copied.

The **Plot** card receives native SVG generated dynamically in memory by
[`sampler_t`](sampler.md) and [`plot_t`](plot.md). Curves display that SVG directly;
surfaces retain its mesh in the interactive renderer described above. Its title is the
entered formula rendered in TeX, without numerical binding substitutions.
Recognised ellipsis series use sigma notation: entering
`1/1^x + 1/2^x + 1/3^x + ...` gives the title
\(\sum_{n=1}^{\infty}\frac{1}{n^x}\), not just the closed-form function name.
With X bounds −5 and 5, this example draws only the convergent part, where
\(x>1\); the rest is blank. It does not draw the analytic continuation of zeta.
If no finite real samples exist, the error asks you to check the domain,
convergence and unset parameters, without displaying internal worker records.
The existing restricted TeX renderer supplies the title glyphs, using its bounded
temporary-file workflow; native code combines title and curve into one in-memory
SVG. If title rendering is unavailable, an escaped plain-text formula remains
alongside a rendering diagnostic. The image travels in the existing Protobuf
response. No external plotting programme or browser-side mathematical evaluation
is involved.
The Expression card retains the formula and bindings. The mathematical rendering,
Function and any available numerical Value or Solutions cards remain independent of the plot.

**Expand** uses both workspace columns, temporarily hiding the editor and the
other result cards. At 100% zoom the plot fits the available width; **Collapse**
restores the two-column workspace. Mode switches restore that mode's own result
headings and its separate plot card rather than carrying a plotting heading into another mode.

#### Curve navigation and inspection

Use the mouse wheel inside a plot's data area to zoom in (up)
or out (down), with or without Shift, Alt or Ctrl. For 2-D plots, wheel changes both axis ranges
around the pointer and requests fresh native samples. Surface controls instead use
the [coordinate-volume zoom described above](#3-d-surface-interaction).
For 2-D plots, **−** and **+** change the sampled ranges, and **Reset** restores the
range controls and height policy captured before zooming. Pointer coordinates use the
SVG screen transformation, so nested headings, clipping and fitting do not offset
hover readings or gesture anchors. Nested SVG viewports use a retained child-coordinate
basis so their own position is included consistently across browsers; canvas overlays,
native pointer measurements and settled-curve inspection share that mapping.
Vertical and horizontal hover guides meet at
the reported curve point, marked by a small outlined circle. The marker and
horizontal guide are hidden when no visible curve
crosses the pointer's x coordinate. The tooltip shows
the pointer's x coordinate and the plotted curve's approximate y value at that x,
interpolated from visible native line segments without bridging gaps. Where several
branches cross that x, the selected DE curve is preferred; otherwise the crossing
nearest the pointer is used. No y value is shown when there is no visible crossing.
The tooltip uses renderer-owned viewport metadata
and includes the native integration-constant values when a solution-family curve is hovered.
Each coordinate and each constant appear on separate lines. The guide disappears
outside the chart. It does not obscure curve-identity tooltips or
appear in copied SVG output. Native SVG hover titles are suppressed in the interactive
curve plot to avoid duplicate tooltips; their text remains accessible and is preserved
in copied SVG output. Curve inspection and gesture arithmetic use browser-sized
coordinates; non-finite or collapsed coordinate ranges require manual native bounds.
Curve zoom changes sampled bounds rather than magnifying the SVG.
Drag a 2-D plot with the mouse or a finger to pan horizontally and vertically
without changing its scale. Existing curves move immediately inside clipped
plot windows while moves are coalesced into native redraws. Drag previews use
an adaptive sampling budget of 513 evaluations per curve instead of 8193, with fewer subdivisions and
no derivative construction; numerical precision checks remain enabled. Release
finishes at full detail. Escape or pointer cancellation restores the starting
view. Reset restores the view from before zooming or panning.
Adaptive subdivision depth fits the callback allowance even when every interval
needs refinement. Unresolved edges remain gaps, rather than exhausting the budget
and discarding the whole curve. Automatic ranges use a recognised finite
progression's native closed form for value and slope probes, falling back to the
original sum at removable singularities. This avoids repeated term-by-term
differentiation during range probes.
Automatic ranges prefer a smaller informative window when repeated value jumps
contradict the endpoint tangents, or when tangent excursions between probes exceed
the complete observed height span. The latter check catches rapid oscillations
that alias on the coarse grid. Both checks are bounded heuristics; explicit
range endpoints are preserved. If detailed sampling leaves no resolved curve
segment, the worker reports a sampling or domain limit instead of returning
successful empty axes.
Spread two fingers to zoom in and bring them together to zoom out. Curves track
the midpoint by changing sampled ranges, with coarse previews and full sampling
when either finger lifts. Further fingers are ignored.
Lift the remaining finger before starting another drag. Pointer
cancellation restores the pre-gesture view, and Reset undoes the zoom.
For curve plots, Fit all retains the complete sampled range of continuous curves.
When the sampler marks discontinuities, it protects the view from extreme tails
near asymptotes instead of flattening all other curves. This uses the same robust
range policy as Auto; manual limits always take precedence. It does not assert
that the function is bounded or that every discontinuity is a pole.
The **2-D curve** choice is hidden while another plotting variable is unset.
Fix the other variable's value to make a curve available; clearing that value
returns an incompatible curve selection to **Auto**.
Curve range fields use interval-aware formatting without trailing zeroes.
Sampling retains the unrounded gesture coordinates until a bound is edited;
manually entered bounds keep their authored precision.
Scrolling outside a 2-D plot's data rectangle or a 3-D plot's projected volume,
including over labels, headings, margins and controls, behaves normally;
other result cards still require Ctrl or Command with the wheel to zoom.

#### Native sampling and precision

Plotting normally uses **hardware doubles** (a 53-bit mantissa, roughly 16 decimal
digits), independently of the worksheet precision. Shared native evaluation plans
accelerate supported curve values, curve derivatives and surface samples.
Unsupported operations retain the ordinary native evaluator; higher-precision
reference passes never use the double plan. Coordinates outside the safe double
exponent range select native arbitrary-precision arithmetic as well. X bounds and manual Y
bounds are parsed with guard precision first; narrow ranges at large offsets
automatically request more bits. A private copy of the authored formula and
bindings is parsed at the plotting precision, leaving worksheet output unchanged.

Before the full sample, 17 distributed points are compared with higher-precision
evaluations. Disagreement triggers a higher-precision retry, including when
cancellation would otherwise erase a small result. These checks are heuristic,
not a guarantee of numerical accuracy everywhere. They include additional guard
precision for very small ranges and up to 4,096 bits of the worksheet precision.
The plotting limit is 32,768 working bits, with bounds and reference checks
limited to 65,536 bits; unresolved precision requirements produce an error.

Adaptive chord tolerances include an absolute floor of one hundred-thousandth of
the visible height observed by those reference probes, in addition to the minimum
coordinate tolerance. This keeps smooth curves connected near zero without
requiring accuracy far below a displayed pixel. Tangent, curvature and domain
checks still leave gaps at unresolved singularities; the floor does not join
points across detected poles.

Equation mode generates a plot asynchronously after evaluation. It draws the left and right
sides of a one-free-variable equation as separately coloured curves on common axes; their intersections
represent real solutions within the plotted range. If the completed solve instead finds finite non-real roots,
the plot shows its numerical solutions as unconnected points with `Re(z)` and `Im(z)` axes (using the selected
variable name). Both members of a conjugate pair are plotted. Hover over a point for its numerical value;
tooltips show at most 30 significant digits, or 15 for double-precision previews, with an ellipsis to indicate
an abbreviated decimal. The worksheet solution cards retain their selected precision.
Zoom, pan, expand and copy work on this diagram too. The horizontal range has a minimum initial width of one,
so tiny numerical differences around a common real part do not become exaggerated. The root values are never
forced onto a line. The caption reports the number found; it does not claim the finite search is exhaustive.
For `zeta(z)=0`, the plot reuses the first completed worksheet batch, including both conjugates. Panning or
zooming to expose new imaginary-height bands searches those bands asynchronously, using double precision
during a drag preview and 31-digit working precision for the completed view. The original roots are reused;
newly plotted roots do not change the worksheet solutions. Requests are limited to 96 new roots per band,
256 retained points and imaginary heights within ±10000; a caption identifies a reached search limit.
Repeated identical views use the existing plot cache. The initial diagram also includes the exact trivial
zeros −2, −4, −6, −8 and −10 and expands its real frame to show them. Panning or zooming along the negative
real axis enumerates the visible members of this exact family directly in the native equation module;
there is no repeated numerical solve. Their tooltips use an equality rather than an approximate decimal.
They appear only when the imaginary viewport includes zero. Enumeration is bounded to real coordinates
at least −10000 and the shared 256-point budget, with a zoom-in notice when either limit is reached.
The infinite exact family also remains in the solution notes. Numerical root diagrams are limited
to 256 roots. Ordinary real-only equations retain their
curve plots. The completed solve supplies the point data directly, without repeating the solve for plotting
or viewport changes. Select one equation variable
and bind any remaining parameters. The equation in the editor is unchanged.

Affine integer solution families use a discrete point diagram too. For `i^x = 2`,
the initial view shows eleven members of `x = 4n - 2i·ln(2)/π`, with integer `n`.
The solved formula is cached independently of the viewport. Native coefficient
matching derives each family's spacing; both the real and imaginary limits then
select the visible integer interval directly. Panning to real limits 36 to 44
and imaginary limits −1 to 0 shows the three members for `n = 9, 10, 11`,
without another equation solve. Tooltips identify the integer and a shortened
numerical value. Points remain unconnected; empty views retain their axes.
Dense views are bounded to 256 labelled representative integer members with a
zoom-in notice. The caption also identifies views beyond the supported integer
index range ±4503599627370495. Non-affine families and unresolved parameters do
not become invented point sets. The complete symbolic formula remains in the
Rendered TeX and Solutions cards.

The Rendered TeX card can also extend a **limited numerical solution list**, when the native solver supplies
a continuation. This currently applies to non-trivial zeta zeros, not ordinary finite solution sets, symbolic
families or other TeX cards. An ellipsis at the end means more results are available: scroll down, or activate
the ellipsis, to calculate another batch asynchronously. Existing rows stay visible and retain their scroll
position. Every new row uses the worksheet's selected precision, independently of the shorter plot tooltips.
Copy includes all loaded pages as separate TeX display blocks.

At higher precision, the first zeta response contains a smaller batch instead of waiting for forty roots in
one request. Background requests then fill the initial search range through imaginary height 80. Beyond
that range, scrolling requests further batches. Editing the equation, changing precision, reevaluating or
switching modes invalidates obsolete continuations. A failed later request preserves earlier results and
allows retry through the ellipsis. A card is bounded to 128 pages and imaginary height 10000; this exploration
does not certify completeness or turn the infinite set of zeros into a completed finite solution set.

For an equation with exactly two unset variable bindings, an explicitly isolated vertical coordinate,
such as `y=gamma(x)` or `gamma(x)=y`, uses the adaptive curve sampler directly. It retains both coordinate
labels, the complete equation caption, manual limits and gaps at poles without searching a two-dimensional
grid. Other relations draw the real zero contour of the residual in their coordinate plane.
An authored restriction such as `0.9 = gamma(x) where (x > 0)` also constrains native solving:
Solutions lists both positive inverse branches, approximately 1.284206909411600 and 1.649226502862134.
Further bounds filter those solutions; they are mathematical restrictions, separate from plot viewport limits.
The same rule applies to positive-domain log gamma. See [Solving Model](equation.md#solving-model)
for the corresponding library example and branch limitations.
For example, evaluating `x^2+y^2=1`
produces a unit circle centred at the origin, with both coordinate ranges initially
about −1.2 to 1.2. This is a curve, not a height surface. The first-axis choice
selects the horizontal coordinate; the vertical limits control the other coordinate.
Bound parameters stay fixed. When the selected height coordinate is explicitly defined by the other two,
the native height sampler draws its graph and Auto height refits the vertical range after zooming. This keeps
low parts of the graph visible instead of cutting them away with a shrinking three-dimensional box.
The initial axis choices put its input coordinates first and its explicitly defined coordinate on the height axis.
Manual height limits still clip the graph deliberately. Self-referential equations and relations with multiple
height branches use the implicit sampler. Three free coordinates otherwise produce a triangular isosurface
of the residual, with the existing camera controls; more than three require bindings.
The isosurface sampler uses a 25-point grid per axis (13 during interaction), caches
shared edge intersections, and stops safeguarded edge refinement once its residual
is small enough for plotting. This limits repeated evaluations without extending
the worker timeout. Coarse meshes can miss small features; narrower bounds improve
their resolution.
The volume search starts at −2 to 2 for omitted coordinate ranges. If no surface
is found, it makes at most eight expanding 13-point-grid searches, changing only
omitted endpoints. Once found, full-quality requests resample the expanded volume
at the normal grid density, and automatic bounds fit the mesh with padding.
When a discovered surface touches an automatic boundary, up to three additional
coarse searches expand the affected endpoints to look for a complete bounded
surface. If it remains open or the search exceeds its budget, the original volume
is retained, so unbounded surfaces do not force unlimited expansion. The selected
volume is then sampled at the requested detail. Edge refinement allows for
floating-point round-off near roots without treating poles as surface crossings.
Explicit endpoints are never expanded. An empty fully specified volume retains
its axes and zoom controls with a “No surface found in this view” notice. Implicit meshes use
equal coordinate units and a uniform camera scale, so a sphere remains spherical
at every viewing angle; explicit ranges remain untouched.
The contour search refines cells whose curvature could hide a closed component,
including small curves inside a tall manually selected viewport. A new expression
starts with automatic ranges rather than inheriting a different expression's zoom.
The bounded grid searches reject non-finite samples and pole-like crossings,
but cannot certify completeness or guarantee detection of tiny components, isolated
points or zero sets without a sign change. Explicit bounds can focus the search.
When the search produces no suitable surface or contour, the initial Plot card and its camera controls stay
hidden and the status reports **Plot unavailable**. This does not claim there are no real solutions: they may
form curves or isolated points that the selected plot cannot represent. The equation and solution cards remain
available. A failed viewport update retains an existing valid plot, with feedback, so its navigation remains usable.

```text
Implicit curve: x^2+y^2=1; x and y from -1.2 to 1.2
```

The **Solutions** card stays visible below the plot, including during live range
updates. Its values are computed from the current equation using the same native
solver and numerical formatter as Evaluate, rather than retained from an older result.
Structurally opposite symbolic branches share a single ± row in plain text and
rendered mathematics. Unavailable or non-finite numerical approximations are omitted;
the symbolic solutions remain visible when their parameters are unset.
Complex constant-base exponentials retain their complete logarithmic family.
For example, `i^x = 2` displays the exact closed form `x = 4n - 2i·ln(2)/π`,
with `n ∈ ℤ`, even if `x` already has a numerical starting value. The integer
parameter is detected from the native expression's symbols, including compact
terms such as `4n`; the card does not infer it by parsing formatted mathematics.
There is no generic left/right legend; hovering over a curve identifies its native
expression. Automatic equation framing samples both sides and their residual,
using connected crossings and detected turning points to choose padded horizontal
and vertical limits. Large outer tails do not flatten the root region. This is a
bounded viewing heuristic inside the initial domain, not a guarantee of finding
every solution. Without usable features, the ordinary automatic policy remains.
Explicit horizontal endpoints are preserved, manual vertical limits take precedence,
and **Fit all** bypasses feature cropping.
Evaluating again after a plot restores the mathematical result heading and the
Solutions card, including the numerical roots; plotting does not remove solver results.

Differential Equation mode generates asynchronous plots for explicit ordinary differential-equation
solutions, using the declared independent variable and the problem's initial
conditions. All returned explicit branches are drawn (up to sixteen). The plot
title shows the solved equation or equations; a single solution has no redundant
legend, while multiple branches retain numbered legends. With no or incomplete
initial conditions, up to two free integration constants per branch produce representative
family curves: one selects five values; two select a nine-member Cartesian grid.
Scaled Bessel equations use the native ordinary or modified Bessel basis, with elementary
half-order reductions. Mathematical solutions include their independent coordinate, such as
**y(x)**, and reciprocal factors use fraction notation. Their plots retain the native real-domain
restrictions, exclude the
singular origin and avoid evaluating derivatives where the solution value is unavailable.
See [second-order linear equations](diffequation.md#second-order-linear-equations) for the supported family.
Independent-coefficient modified-Emden equations instead show **Equation and quadratures**,
with the simultaneous parametric pair and its separate exceptional branches identified in the native result.
The first two equations are labelled as functions of their common parameter, and must be read together.
Constant solutions are separate equilibria, not missing time dependence. For this quadrature family the plot
samples the original ODE natively, using nine combinations of initial value and slope from −1, 0 and 1.
It is labelled **Representative numerical trajectories**. Adaptive double-precision integration stops at poles;
it does not evaluate nested quadratures at every point or change the exact symbolic result.
The point-linearisable case β = α²/9 uses its simpler exact rational family and the ordinary explicit plotter.
Bare scalar coefficients such as `alpha` and `beta` are discovered automatically and receive inputs and sliders;
the independent coordinate is not a coefficient input. Series and quadrature results retain their original
independent-coordinate metadata.
The parameter selection retains an exact zero reference when that member is defined.
Private copies promote the generated constants to sampling variables. Adaptive
sweeps use first and second derivatives with respect to each constant over
−4 to 4, at x = −2, 0 and 2 and companion-constant values −1 and 1.
Values are selected by quantiles of bounded angular ordinate sensitivity, with
a uniform floor to retain quieter regions. This bounded exploratory heuristic
is not a global search; when no usable sensitivity exists, fixed seeds are retained.
Discovered equation parameters have numeric input boxes. Supplied values are honoured; unassigned parameters
receive plot-local sliders and labelled illustrative values, selected subject to the authored assumptions.
These controls reuse the native exact-value, automatic/manual range and slider protocol; the worksheet's
general solution remains symbolic. Each change re-solves the plotted problem, so moving a damping parameter
through a repeated characteristic root selects the appropriate oscillatory, repeated-root or exponential form.
At most eight unassigned authored parameters have sliders. Manual values outside their declared domain are
rejected. No finite probing strategy guarantees a suitable slice for every coupled parameter domain.
The general solution stays in the title, marked as representative real
members; hover over a curve to see its selected constants in a tooltip, without
an overlapping family legend. Reaching a curve keeps it at full brightness and
dims the other solution curves; moving into empty plot space or leaving the plot
restores the whole family. These are illustrations,
not additional initial conditions or an exhaustive family. Non-real members in
the selected viewport are omitted. At most sixteen curves are drawn across all
branches; larger families require more initial conditions.

For fully automatic horizontal family bounds, a fixed 129-point sampler pass measures
ordinate changes in evenly spaced horizontal bins. Independent higher-precision probes check these samples,
without repeating the complete adaptive drawing pass for every candidate viewport. Final curves retain their
full 8193-evaluation allowance and precision checks. Framing uses the central 80% of
that activity with padding, retains located stationary points and sampled slope-change brackets, and leaves
edge-dominated growth alone. Extreme ordinates are limited for this framing
estimate so that poles do not dominate it. This is a viewing heuristic, not a
complete feature search. Explicit horizontal endpoints disable this refinement.
Live updates apply the selected ranges in Equation and Differential Equation
modes as well as Expression mode; manual vertical limits override automatic scaling.

Authored parameters are never varied automatically: bind any unresolved problem
parameters first. Implicit solutions, arbitrary functions and series-only results
are not guessed or silently replaced; use an explicit expression in Expression
mode where appropriate. The plot card explains unsupported implicit,
series-only and unsupported-dimensional results without removing the solver cards. A PDE with two independent variables and
one explicit solution is plotted as a refinable surface, including solutions constant
along either coordinate. The surface retains the usual camera controls, touch
gestures, previews and automatic/manual height limits. Higher-dimensional problems
and multiple PDE branches currently require selecting a concrete expression or
slice in Expression mode; no branch is silently chosen. Both solver modes share
native sampling and SVG rendering with Expression mode. Plot requests use `/eval` with
`action: "plot"` and `plot_source_mode: "equation"` or `"diffequation"`; the
unchanged mathematical source remains in `expression`.

The existing server keeps a bounded, shared-memory cache for Equation and
Differential Equation plots. Repeated identical requests reuse completed native
results; changed viewports reuse solved curves and representative family choices
but still sample the new view. Source, mode, precision and executable changes
invalidate the relevant records. Displayed numerical solutions retain worksheet
precision; heuristic family-parameter exploration is capped at 128 bits. Curve
sampling retains its independent precision validation and escalation policy.
There is no additional server or persistent cache. Restarting the server clears
the records; `MARS_LAB_PLOT_CACHE=0` disables reuse for profiling. Requests with an
explicit non-zero calculation work limit bypass the cache.

Implicit 2-D contours and 3-D isosurfaces use the same guarded native double plans.
Uncertain values and unsupported operations fall back to a separately parsed
equation with at least 128 bits and additional coordinate guard bits. Narrow or
out-of-double-range coordinate boxes use local unit coordinates for grid and edge
interpolation, then reconstruct native world coordinates before rendering. Thus a
large offset does not erase the distance between adjacent mesh vertices. Authored
bounds are parsed before conversion; grid density and edge-refinement limits are
unchanged. This is not a certified error bound or a guarantee of resolving arbitrary
ill-conditioning. Curve gestures and hover interpolation remain limited to
browser-sized coordinates. Surface zoom instead retains exact endpoint text and
sends native range recipes, so display precision does not limit the mathematical
bounds. Its C/WebAssembly camera and normalised GPU geometry still use display
precision, with the preview safeguards described under
[3-D surface interaction](#3-d-surface-interaction).
Symbolic solutions and worksheet precision
are unaffected. The expression guide describes the bounded sampling plan and its
numerical limitations.

Title composition stream-validates native chart SVG, then copies its body
verbatim into a small XML-built wrapper with the rendered TeX heading. This avoids
retaining, cloning and reserialising every triangle or curve segment. Geometry,
hover metadata and body whitespace are preserved; malformed XML remains rejected.
Documents with prologues or other non-native root layouts retain the general XML
tree path, and failed TeX rendering still produces an escaped plain-text heading.

Complete plot records larger than 1 MiB can now be compressed into the existing
1 MiB cache slots, with an 8 MiB decoded-record limit. Compression and decompression
run outside the shared cache lock; records that cannot fit still evaluate normally.
Reuse restores the exact worker output, including SVG coordinates and labels.

A completed one-variable equation evaluation also seeds this shared preparation
cache with its original curves and verified numerical solutions. The following
plot request reuses those solutions at their selected precision while sampling
the chart at its own range-aware display precision. It does not repeat the
completed high-precision solve merely to rebuild the Solutions card. Exact source,
axis, precision and executable identities protect reuse; changed inputs or an
unavailable preparation record retain the ordinary fresh-plot path. Preparation
metadata is removed from the worker response before it reaches the browser.

Adaptive curves use native first derivatives and repeated differentiation for
second derivatives. Tangent/secant and curvature checks supplement the value
probes; bounded bisection investigates first-derivative sign changes. Located
stationary heights with resolved neighbouring edges expand the automatic vertical
range, so they are not discarded merely as percentile outliers. Unsupported or
undefined derivatives retain value-only checks, and explicit limits still win.

Full automatic-height surfaces additionally inspect interior grid extrema. Up to
eight candidates receive at most twelve local Newton steps using the gradient and
Hessian (including mixed second derivatives), confined to neighbouring grid cells.
Finite small-gradient candidates with a definite Hessian contribute height limits;
saddles and unresolved or unsupported candidates do not. Preview and manual-height
plots skip this search. Extrema search changes the height range, independently of
midpoint-driven mesh refinement; flat or unsampled extrema can still be missed.

The final curve sampling pass uses 64 initial intervals, at most 8,193 evaluations and
eight adaptive subdivision levels. Validation probes additionally consume the
request's shared calculation budget. Detected domain gaps and
unresolved edges are not joined. Detection is heuristic: narrow features and
oscillations can still be missed. Finite samples near poles are clipped in native
precision before conversion to drawing coordinates, so large off-screen values
do not abort a manually bounded plot. Narrow the range for difficult curves; a
budget failure is reported rather than publishing a partial image. The current
Lab control draws one real-valued curve with selectable vertical bounds; the
library also supports multiple series, measured points and explicit viewports.

Expression mode parses, simplifies and evaluates scalar or matrix-valued
expressions. When variables are present, the buttons beneath the editor can
differentiate or integrate with respect to each variable. **Goal seek** finds a
numeric value for a selected variable.

Native display probes for complex-number formatting do not numerically evaluate
integrals or summations. Numerical quadrature belongs to the Value calculation,
not to the checks that choose a symbolic presentation. High-precision quadrature
can still exceed the Lab's calculation timeout; this separation does not reduce
the requested numerical precision.

The Expression-mode integral action recognises Gaussian cumulative integrals
directly, including affine upper endpoints and infinite lower endpoints. Native
integration produces an `erf`/`erfc` primitive with symbolic parameters and its
Gaussian decay condition; it does not numerically integrate the cumulative
integral again or increase the worker timeout. Evaluation of the original
probability and integration of that probability with respect to its endpoint
remain separate operations. See [symbolic integration](expression.md#symbolic-integration).
The native simplifier cancels common Gaussian factors and places convergence
conditions after the complete formula. For display, supplied real parameter signs
can remove roots of squares while keeping the parameters symbolic. A positive
width binding therefore cancels its root-to-width ratio; negative bindings use
the opposite sign. Conditions proved by the current parameter values are omitted.
Unknown or complex parameter signs retain their generic roots; conditions remain
unless the supplied values prove them.
The active integration variable stays free. These display choices are recomputed
on each evaluation and do not change the generic antiderivative.
The native [`expr_context_t` module](expr_context.md) owns these binding snapshots
and symbol roles, including the matching Function Run display path. No
assumption inference or algebraic rewriting is performed in the browser.
Equation solutions, differential-equation solutions and symbolic matrix results
also use the shared context simplifier in their native workers. Supplied named
constants can justify sign and domain simplifications; free-variable values remain
evaluation data, not assumptions. This does not change solver branch selection or
matrix pivot rules, and unknown restrictions remain visible.
In Equation mode, the Rendered TeX card includes the dependent solution's complete native domain and
principal-branch conditions below its formula, introduced by “provided that”, with one restriction per
line. These qualify the displayed inverse branch; they do not impose unrelated assumptions on the
whole authored equation. Restrictions on nested operands retain their local scope. The Solutions card
keeps the same conditions in parseable native notation.
The native formatter combines matching interval bounds, simplifies non-zero tests
and replaces square-root branch indicators with a standard argument condition,
including its zero case. No real-valued assumptions are inferred from a plot.
When repeated coordinates make those restrictions unwieldy, the native display
introduces at most two short definitions beside the answer. The conditions remain
visible and refer to those definitions; their full numerical checks remain active.
The generated integration constant is the last term of the displayed formula,
before any domain condition; conditions remain after the binding bar in the
Expression card.

Supported elementary functions with an explicit symbolic complex argument are
presented in Cartesian `p + qi` form. The complete set comprises `exp`, `ln`,
`lg`; the circular functions `sin`, `cos`, `tan`, `sec`, `cosec`, `cot`;
their hyperbolic counterparts; and all twelve inverse circular and inverse
hyperbolic functions. This applies to inputs written with both parts—
`exp(x + iy)` is displayed as `exp(x)·cos(y) + exp(x)·sin(y)·i`—and to
pure-imaginary inputs, for which `sin(iy)` is displayed as
`sinh(y)·i`. A zero real component is omitted rather than displayed as `0 +`.

When the symbolic integrator has no supported closed-form primitive, the integral
button retains a formal integral with an arbitrary constant instead of reporting
an error. The Function card still calls `integral(integrand, variable)`; this
operation generates the constant and can be differentiated back to the integrand.

For example, enter `gamma(a+[time]i)` and select the *time* integral button.
The resulting antiderivative family, without its bindings, is:

```text
∫^[time] Γ(t·i + a)·dt + C
```

Here `t` is a dummy integration variable; `[time]` remains the result's free variable.

Logarithm input follows the calculator convention: `log(x)`, `log10(x)`, and
`lg(x)` all mean the base-10 logarithm, while `ln(x)` means the natural
logarithm. Result cards use `lg` and `ln` consistently, regardless of which
accepted alias was entered.

The derivative and integral buttons use the same separated Cartesian algebra
for differentiation or integration with respect to either component. Their
Rendered TeX, Expression and Function cards do not fall back to the original
unsplit function call. The imaginary unit is the final factor of the imaginary
term, and indefinite integrals place their constant of integration last in all
three representations.

Explicit fractional powers retain their complete root family. Their
derivatives likewise show every Cartesian branch; when bindings permit numeric
evaluation, the result card is titled **Values** and contains one value per
branch. Named `sqrt`, `cubrt` and `root` calls remain principal and
single-valued.

### Inverse zeta at zero

Expression mode uses the same scalar inverse as the Number API and Marscalc. For real targets greater
than one, `zetainv` keeps its real exponent branch. At other finite real targets it selects the first
upper non-real preimage with positive real part. The algebra cards retain the authored expression;
the Value card shows its numerical result. See [the inverse-zeta definition and finite limits](number.md#selected-special-function-inverses).

For example, select 17 digits and evaluate:

```text
zetainv(0)
```

Output:

```text
Input: zetainv(0) (17 digits)
Value: 0.5 + 14.134725141734694i
```

`zetainvn(target, n)` selects another non-real preimage by imaginary height: positive indices count
upper solutions, negative indices lower solutions; zero is invalid. The aliases are `zetainv_n` and
`ζₙ⁻¹`. Bindings and nested arithmetic retain their ordinary scalar meanings. Trivial negative-even
zeroes are not part of this indexed family. The native layer supplies the result and all renderings;
the browser does not reinterpret the mathematics.

Additive ellipses are interpreted by the native expression parser. It first
tries exact geometric and inverse-index-power models, then uses a Lagrange
polynomial fitted to the supplied coefficient terms and verified against the
terminal term. The Rendered TeX derivation shows the inferred sigma before the
simplified formula and value. The browser neither extrapolates nor rewrites the
series.

The same native recognition covers finite `sin`, `cos`, `sinh` and `cosh`
progressions, including inputs such as
`cos(x)+cos(2x)+cos(3x)+...+cos(nx)`. MARS returns the corresponding geometric-
series closed form and uses its continuous value at removable singularities
such as `x = 0`. Integrating the cosine progression produces

$\quad\begin{array}{l}\displaystyle \frac{H_n(e^{ix})-H_n(e^{-ix})}{2i}+C, \qquad H_n(z)=\sum_{k=1}^{n}\frac{z^k}{k}.\end{array}$

Expression input accepts `Hn(n,z)`, `harmonic_poly(n,z)`, and `harmonicpoly(n,z)`. The Function card
uses `harmonicpoly`, and the same native node supports repeated symbolic
differentiation and direct integration.

Formal finite sums and products use `@Z_(k=1)^n term` and `@P_(k=1)^n term`.
The lower-bound parentheses may be omitted, as in `@Z_k=1^n term`;
`@Z_(k=1)^n` is the ASCII replacement for `Σ_(k=1)^n`.
Omitting the upper bound produces the corresponding infinite operator, as in
`@Z_k=1 term` or `@P_k=1 term`. The operator index is local: it does not create
a binding control. Mathematical output renders sums with Σ; Function output
uses `sum(k, 1, n, term)` when the summation itself remains the simplified
result.

An explicit common minus sign appears outside the sigma, for example
$-\sum_{k=1}^{100}k^2\sin(kx)$, in all three native output styles.
Weighted progressions retain a closed form after differentiation and when their
result is used as fresh input; plotting samples that form rather than summing
100 terms at every coordinate. See the runnable
[finite-sum differentiation example](expression.md#cooperative-calculation-control).

The native closed form is simplified before all three result cards are generated.
For example, taking the **x derivative** of `@Z_(k=1)^1000 sin(kx)` gives

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{1000} k\cos(kx)=\frac{1001\cos(1000x)-1000\cos(1001x)-1}{4\sin^2(x/2)}.\end{array}$

The leading minus is absorbed into the numerator and redundant unit multipliers
are removed in Rendered TeX, Expression and Function output.

Formal `sin(kx)`, `cos(kx)`, `sinh(kx)` and `cosh(kx)` sums from 1 to `n`
use the same native geometric-series identities as recognised ellipsis input.
For example, with supplied `x` and `n`, `@Z_(k=1)^n sin(kx)` displays

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\sin(kx) =\frac{\sin(nx/2)\sin((n+1)x/2)}{\sin(x/2)},\end{array}$

and supplies its numerical Value without iterating through a large upper
bound.

The exponential progression is geometric as well:

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}e^{kx} =\frac{e^x}{e^x-1}\left(e^{nx}-1\right).\end{array}$

For `{ @Z_(k=1)^n exp(kx) | x=2; n=100000 }`, MARS Lab displays that
identity, Expression style emits
`exp(x)/(exp(x) - 1)·(exp(nx) - 1)`, and Function style evaluates the same
formula using a shared `exp(x)` temporary. Its Value is
`9.110304914770879911502042940141264278041407847643843263784059825E+86858`.
At `x = 0`, MARS evaluates the removable limit directly and returns `n`.

The exponential-sine progression is the imaginary part of a complex geometric
series, so MARS also reduces it without iterating through its terms:

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}e^{kx}\sin(kx) =\frac{e^x\left(\sin x-e^{nx}\sin((n+1)x)+e^{(n+1)x}\sin(nx)\right)} {1-2e^x\cos x+e^{2x}}.\end{array}$

For `{ @Z_(k=1)^n exp(kx)sin(kx) | x=1; n=100000000 }`, the Value begins
`1.804482674473709321302888821113364953E+43429448` at 128-digit precision.

Products inside logarithms reduce the corresponding logarithmic progression:

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\ln(kx)=n\ln(x)+\ln\Gamma(n+1).\end{array}$

For `{ @Z_(k=1)^n ln(kx) | x=2; n=100000 }`, Expression style emits
`n·ln(x) + lnΓ(n + 1)`, Function style emits `n.ln(x) + lgamma(n + 1)`, and the
Value is
`1120613.939955116396071001320351928512056894536584146906526018233`.

Because `log` denotes the common logarithm, it remains distinct from `ln`:

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\lg(kx) =n\lg(x)+\frac{\ln\Gamma(n+1)}{\ln(10)}.\end{array}$

For `{ @Z_(k=1)^n log(kx) | x=2; n=100000 }`, the parseable result is
`n·lg(x) + lnΓ(n + 1)/ln(10)` and the Value is
`486676.4504663690278820372835671954350107214367484924045390786799`.

The summand function now owns any exact finite-progression reducer. This keeps
the recogniser independent of function names and lets related functions reuse
the same mathematics. For example,

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\operatorname{versin}(kx) =n-\frac{\sin(nx/2)\cos((n+1)x/2)}{\sin(x/2)}.\end{array}$

For `{ @Z_(k=1)^n versin(kx) | x=2; n=100000 }`, Expression style emits
`n - sin(nx/2)·cos(x/2·(n + 1))/sin(x/2)` and the Value is
`100000.0242173437116803434689891041295735315676686381885043434219`.
The other seven versed and haversed functions reduce through the same sine and
cosine progression operations.

The progression step may itself be a symbolic product. The recogniser removes
the local index wherever it occurs as one multiplicative factor, so `kax`,
`akx`, and `axk` all have step `ax`. For
`{ @Z_(k=1)^n sin(kax) | a=2; x=3; n=100000 }`, Expression style outputs
`sin(nax/2)·sin(ax/2·(n + 1))/sin(ax/2)` with the supplied bindings,
Function style introduces `v1 = a.x.` and evaluates
`v2 = v1/2.` before returning
`sin(n.v1/2).sin((n + 1).v1/2)/sin(v2)`, and the Value is
`-0.1868614750758504223995060240052491962444814290852506553280866826`.
Rendered TeX shows the original sigma followed by that identity. A nonlinear
argument such as `k²ax` retains another `k` after extraction and therefore
remains a formal sum.

Positive integer scaling also gives exact homogeneous progressions. In
particular,

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\sqrt{kx} =\sqrt{x}\left(\zeta(-1/2)-\zeta(-1/2,n+1)\right).\end{array}$

For `{ @Z_(k=1)^n sqrt(kx) | x=2; n=100000 }`, Expression style emits
`√(x)·(ζ(-1/2) - ζ(-1/2, n + 1))` and the Value is
`29814463.01298576613569741465397922838928192939324835606473553721`.
The analogous cube-root reducer uses exponent `-1/3`; `abs(kx)` and `conj(kx)`
use the triangular number `n·(n + 1)/2`.

Floor and ceiling use an arithmetic progression for a proved integral step. For
`{ @Z_(k=1)^n floor(kx) | x=2; n=100000 }`, all result cards retain the native
domain-required specialisation `x·n/2·(n + 1)` and the Value is `10000100000`.

A proved small rational step `x = p/q` has a repeating residue pattern. Writing
`m = floor(n/q)` and `r = mod(n, q)`, MARS reduces

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\left\lfloor\frac{pk}{q}\right\rfloor =m\left(\frac{pq(m-1)}{2}+p+\frac{(p-1)(q-1)}{2}+pr\right) +\sum_{s=1}^{r}\left\lfloor\frac{ps}{q}\right\rfloor .\end{array}$

The native expression expands the last sum into no more than `q - 1` residue
indicators, so it never conceals a large term-by-term loop. For
`{ @Z_(k=1)^n floor(0.6k) | n=100000 }`, Expression style outputs
`{ ⌊n/5⌋·(15/2·(⌊n/5⌋ - 1) + 7 + 3·mod(n, 5)) + (⌊1/5·(mod(n, 5) + 3)⌋ + ⌊1/5·(mod(n, 5) + 2)⌋ + 2·⌊1/5·(mod(n, 5) + 1)⌋) | n = 100000 }`
and the Value is `2999990000`. Rendered TeX shows the original sum followed by
this equality, while Function style emits the same period formula with
temporaries for `n/5`, `floor(n/5)`, and `mod(n, 5)` rather than
`sum(k, 1, n, ...)`.

Non-integral rationals currently require reduced denominator `q <= 32` and
`|p| <= 1000000`. MARS leaves an unset, irrational, or larger rational step
formal rather than claiming a reduction it has not proved. Ceiling uses the
corresponding ceiling residues.

The weighted hyperbolic sums `@Z_k=1^n sinh(kx)/k` and
`@Z_k=1^n cosh(kx)/k` have native Lerch-transcendent forms built from Li₁ and
Φ. MARS Lab always displays the applicable form, including when a stable
large-bound evaluator supplies the Value, so the interface never suggests that
an enormous number of terms was summed directly. TeX stays on one line when
space permits, Expression output uses `Li1` and the capital symbol `Φ`, and
Function output uses `li1` and `lerchphi`. **Use as input** copies the original
weighted sum back to the editor while retaining the supplied bindings. The
rendered result retains the sum's identity. Differentiating the weighted-sinh
sum, or its directly entered Lerch form, returns

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\cosh(kx) =\frac{\sinh(nx/2)\cosh((n+1)x/2)}{\sinh(x/2)}.\end{array}$

The Value card evaluates the combined weighted sum through a stable native
path rather than exposing the large cancelling imaginary parts of individual
principal-branch terms. It also avoids iterating through every term for a very
large finite upper bound. The browser receives the simplified algebra,
renderings and value from MARSlib; it does not parse, simplify or substitute
the mathematics itself.

Weighted circular sums use the corresponding unit-complex Lerch form. For
example, the input

```text
{ -Σ_(k=1)^n cos(kx)/k | x = 2; n = 100000 }
```

has this Expression output:

```text
{ -½·(Li1(exp(ix)) - exp(ix)^(n + 1)·Φ(exp(ix), 1, n + 1) +
  (Li1(exp(-ix)) - exp(-ix)^(n + 1)·Φ(exp(-ix), 1, n + 1))) | x = 2; n = 100000 }
```

Its Function implementation reuses the reciprocal unit exponential:

```text
expression expr(x, const n) {
    const c1 = n + 1.

    v1 = i.x.
    v2 = exp(v1).
    v3 = 1/v2.

    return -1/2.(li1(v2) - v2^c1.lerchphi(v2, 1, c1) +
                  (li1(v3) - v3^c1.lerchphi(v3, 1, c1))).
}

x = 2.
const n = 100000.
output(expr(x, n)).
```

The accompanying Value is approximately
`0.52053867649950756146719704452337066`. An outer sign is retained in the
formula and numerical result instead of hiding recognition of the underlying
weighted sum.

The captured editor input is `1+1/2^p+1/3^p+...+1/n^p`; its binding boxes
supply `p = 2.5` and `n = 100`. MARS recognises

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\frac{1}{k^p} =\zeta(p)-\zeta(p,n+1),\end{array}$

and the supplied bindings produce approximately
`1.3408255697514640082147074818471`. At `p = 1`, MARS uses the harmonic
formula `digamma(n + 1) + gamma` consistently in the Rendered TeX, Expression
and Function cards, with the sigma summand shown as `1/k`; non-positive integer
exponents use the corresponding Faulhaber polynomial. With `n = inf`, `p = 2`
simplifies exactly to `pi^2/6`,
while another real `p > 1` evaluates to `zeta(p)`,
while a divergent infinite series has no finite Value card. A literal infinite
terminal term such as `1/inf^2` is also accepted.

Riemann zeta accepts `zeta(s)` or `ζ(s)`. Hurwitz zeta accepts the two-argument
forms `zeta(s,a)` and `ζ(s,a)`, as well as `zetah(s,a)` and `zeta2(s,a)`.
Their first-argument derivatives use the trailing-`p` names `zetap`,
`zatahp`, and `zeta2p`.

A finite tangent progression is shown with its q-digamma identity rather than
pretending that a large explicit summation was performed symbolically. MARS
uses the reduced identity

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\tan(kx) =in+\frac{\psi_{e^{4ix}}(1)-\psi_{e^{4ix}}(n+1)-\psi_{e^{2ix}}(1)+\psi_{e^{2ix}}(n+1)}{x}.\end{array}$

The Expression and Function cards show the same q-digamma formula. The Value
card evaluates the recognised finite combination by a stable native real sum:
the separate q-digamma terms are not assigned artificial values on the unit
circle. Using the displayed formula as input recovers the same summation,
identity, bindings and value.

The derivative action differentiates this closed form, retaining the differentiated
sum on the left of the rendered equality. Its q-digamma base depends on the
coordinate, so ordinary trigamma, which differentiates the other argument, cannot
replace the required base derivative. MARS expresses the result using its evaluable
`lambert_S` convention, displayed as capital `Λ` with its defining equation beneath
the answer. Analytic chain rules also support repeated derivatives within the
[documented numerical limits](expression.md#mars-defined-lambert-sum), without
leaving unevaluated partial derivatives. This also applies to cotangent, secant,
cosecant and their hyperbolic counterparts, with fixed upper bounds and scaled or
renamed coordinates.

Automatic plotting accounts for the largest frequency before sampling these
circular pole families. With an affine step `a*x+b`, the initial window is centred
at `-b/a` and has radius `pi/(4*n*abs(a))`. For `@Z_(k=1)^1000 tan(kx)`, this gives:

```text
Automatic x range: -pi/4000 to pi/4000
```

This window lies inside the nearest tangent poles. A native interval check allows
adaptive value sampling there, avoiding thousands of unnecessary derivative-term
evaluations. Cotangent and cosecant retain their central gap. Manually supplied
bounds remain unchanged, with ordinary pole and resolution checks; a wider range
may require more sampling work. The q-digamma identity stays visible while its
finite real combination supplies the plotted values.

Rapidly growing finite `sinh`, `cosh` and exponential progressions also scale
their initial automatic window to the largest summand. For a real affine step
`a*x+b`, the centre is `-b/a` and the radius is `2/(n*abs(a))`. For
`@Z_(k=1)^1000 sinh(kx)`, this gives:

```text
Automatic x range: -0.002 to 0.002
```

The closed form supplies the curve while each summand's exponent remains within
`[-2,2]`. This avoids spending the sampling budget on exponential tails. Supplied
manual bounds retain their requested values and the usual resolution checks.

Inverse circular and inverse hyperbolic progressions use log-gamma identities
where those identities are genuinely shorter than the original sum. Define

$\quad\begin{array}{l}\displaystyle D_n(s)=\ln\Gamma(n+1+s)-\ln\Gamma(1+s) +\ln\Gamma(1-s)-\ln\Gamma(n+1-s).\end{array}$

Then MARS uses

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\operatorname{acot}(kx)=\frac{D_n(i/x)}{2i}, \qquad \sum_{k=1}^{n}\operatorname{acoth}(kx)=\frac{D_n(1/x)}{2},\end{array}$

and

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\operatorname{atanh}(kx) =\frac{n\left(\ln x-\ln(-x)\right)+D_n(1/x)}{2}.\end{array}$

For real non-zero `x`, arctangent combines the conjugate log-gamma terms into the
compact real-valued identity

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\operatorname{atan}(kx) =\frac{n\pi}{2}\operatorname{sgn}(x)+\operatorname{Im}\!\left[\ln\Gamma\left(1+\frac{i}{x}\right)-\ln\Gamma\left(n+1+\frac{i}{x}\right)\right].\end{array}$

The native result explicitly retains `x ∈ ℝ` and `x ≠ 0`. Here `lnΓ` is the
continuous analytic log-gamma function, real on the positive real axis; it is
not the principal logarithm of a gamma quotient, whose wrapped phase would
introduce incorrect jumps. Explicitly complex inputs retain their finite sum
rather than being projected onto the real axis.
The Value card evaluates the supplied terms directly at
the active precision, while the reduced identity remains visible in every
non-Value card. At `x = 0`, the finite sum evaluates directly to zero. Other
displayed log-gamma formulae may likewise use their finite terms to cross a
removable numerical singularity without hiding the symbolic identity.

Differentiating the arctangent progression uses the compact conjugate-pair form

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\frac{k}{1+k^2x^2}=\frac{\psi(n+1+i/x)-\psi(1+i/x)+\psi(n+1-i/x)-\psi(1-i/x)}{2x^2}.\end{array}$

Rendered TeX retains the differentiated sum on the left of the equality and
shows this closed form on the right. Expression and Function use the same
simplified closed form, with the supplied bindings kept separate.

For plotting, MARS recognises this complete identity and samples its equivalent
real rational sum, including the removable point at `x = 0`. The peak there is
`n*(n+1)/2`, so `n = 1000` gives `500500`. Automatic limits resolve the peak;
manual limits are honoured. This produces one real 2-D curve instead of complex
views triggered by rounding residues in separately evaluated digamma terms.

Derivatives of finite tangent, cotangent, secant, cosecant and their hyperbolic
counterparts use the evaluable MARS-defined `lambert_S` function. Native TeX
shows capital `Λ` and always includes its [defining sum](expression.md#mars-defined-lambert-sum)
beneath the identity. For example, the tangent derivative is
`-4*lambert_S(-1,exp(2ix),1,1,-1,n)`. This is an explicitly defined convention,
not an assertion that `lambert_S` is a standard special-function name. The sigma
on the left stays visible; no unresolved base partials are required on the right.

MARS evaluates its complex digamma terms through the active arbitrary-precision
backend and returns the mathematically real result. At 386 requested digits,
`{ @Z_(k=1)^n atan(kx) | x=1; n=1000000000 }` therefore returns a 386-digit
derivative Value beginning `20.6286155168239341793067112756040338`, without a
spurious imaginary residue.

The other inverse circular, inverse versed and inverse hyperbolic functions
have no shorter identity in MARS's current special-function vocabulary. Their
Rendered TeX and Expression cards therefore keep the sigma visible, and the
Function card explicitly retains `sum(...)`. With supplied finite bounds of at
most one million terms, the Value card evaluates that displayed finite sum
directly. The unchanged sigma and `sum(...)` make this numerical route visible;
they do not imply an undisplayed closed form. When a sum exceeds the safe direct
evaluation limit and has no supported shortcut, the Value card instead displays
`Value not computed: the finite sum exceeds the safe direct-evaluation limit and
has no supported numerical shortcut.`

Integrating an inverse-function progression likewise operates term by term and
retains the finite sigma when the resulting weighted logarithmic sum has no
shorter supported form. MARS does not attempt a large numerical sum merely to
populate the integral Value.

An exact inverse-function pole remains a numerical result rather than becoming
an absent Value. For example,
`{ @Z_(k=1)^n acoth(kx) | x=1; n=1000000000 }` contains
`acoth(1)` as its first term, so its Value is `∞`; changing `x` to `-1` gives
`-∞`. The same signed-infinity handling applies when a finite `atanh(kx)`
progression reaches `kx = 1` or `kx = -1`.

The corresponding hyperbolic-tangent progression uses a real q-digamma
identity. With `q = exp(-2x)`, MARS uses

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\tanh(kx) =n-\frac{2}{\log q}\left(\psi_q(1)-\psi_q(n+1)\right) +\frac{4}{\log(q^2)}\left(\psi_{q^2}(1)-\psi_{q^2}(n+1)\right).\end{array}$

For example, `{ @Z_(k=1)^n tanh(kx) | x=2; n=100000 }` displays this
identity in Rendered TeX, uses `ψq` in Expression style and `qdigamma` in
Function style, and produces
`99999.96334436219613677993759997968616482017617755510022062027824`.
Using that displayed Expression as input recovers the sum identity and the
same value.

The cotangent, secant and cosecant families use the same native q-digamma
machinery. Write

$\quad\begin{array}{l}\displaystyle D_q(a,n)=\psi_q(a)-\psi_q(a+n).\end{array}$

Then the cotangent pair is

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\cot(kx)=-in-\frac{2i}{\log q}D_q(1,n),\qquad q=e^{2ix},\end{array}$

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\coth(kx)=n+\frac{2}{\log q}D_q(1,n),\qquad q=e^{-2x}.\end{array}$

The cosecant pair follows from
`cosec(y) = cot(y/2) - cot(y)` and
`cosech(y) = coth(y/2) - coth(y)`:

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\operatorname{cosec}(kx) =-\frac{2i}{\log q}D_q(1,n)+\frac{2i}{\log(q^2)}D_{q^2}(1,n), \qquad q=e^{ix},\end{array}$

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\operatorname{cosech}(kx) =\frac{2}{\log q}D_q(1,n)-\frac{2}{\log(q^2)}D_{q^2}(1,n), \qquad q=e^{-x}.\end{array}$

Finally, let `a = pi*i/(2*ln(q))`. The secant identities are

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\sec(kx) =\frac{i}{\log q}\left(D_q(1-a,n)-D_q(1+a,n)\right), \qquad q=e^{ix},\end{array}$

$\quad\begin{array}{l}\displaystyle \sum_{k=1}^{n}\operatorname{sech}(kx) =\frac{i}{\log q}\left(D_q(1-a,n)-D_q(1+a,n)\right), \qquad q=e^{-x}.\end{array}$

MARS displays each identity in Rendered TeX, writes `ψq` in Expression style
and `qdigamma` in Function style, and recovers the original finite sum when the
displayed Expression is used as input. Circular values and the
shifted-argument `sech` value are evaluated through the recognised real finite
sum, avoiding unsupported unit-circle terms and spurious complex cancellation;
the remaining real-q hyperbolic forms are evaluated directly.

The result cards deliberately show different representations of the native
calculation:

- **Rendered TeX** shows the simplified mathematical result without bindings.
- **Expression** shows the parseable MARS expression, including variable and
  constant bindings when the input has them. Riemann and Hurwitz zeta use the
  shared mathematical symbol `ζ`, distinguished by their one- and two-argument
  forms.
- **Function** shows MARS function source. Its **RUN** control executes the
  initial scalar, equation and matrix Ophelia subset described below. Reused expression-DAG nodes
  are named once as intermediate constants or variables before the return
  expression. A shared subexpression such as `x/2` is assigned once and reused.
  When both `exp(x)` and `exp(-x)` are needed, the second temporary reuses the
  first as `v2 = 1/v1`.
  For a top-level Laplace, Fourier or inverse-transform request, the programme
  preserves the original transform operation: RUN performs it instead of returning
  a precomputed formula. TeX and Expression continue to show the simplified result.
- **Value** appears whenever supplied bindings allow a numerical result. It is
  the only card that substitutes those bindings; it also appears when
  simplification proves a binding-independent value despite an unset binding.

Expression cards colour complete variable and constant bindings
using the selected theme's role colours. Variable bindings match **→ Variable**;
constant bindings match **→ Constant**. Changing the theme recolours existing
results immediately. Native renderers supply the binding boundaries, while CSS
supplies the colours; the browser does not interpret the mathematics. Function
cards retain ordinary syntax highlighting throughout, including binding declarations. Copying,
**RUN** and **Use as input** retain the original plain source, and Rendered TeX
continues to show the result without bindings.
Matrix cards, including multiline Expression layouts, use the same native binding annotations and theme colours.
The **→ Constant** and **→ Variable** controls also work on bindings discovered in bare input, such as
`(1,2;3,4)^x`. Converting a binding adds its explicit declaration when necessary, preserving the formula,
existing exact binding values and conditions. An unset binding remains unset through either conversion.
Conversion refreshes the native result cards automatically, including their binding colours, without requiring
another **Evaluate** click or adding a second history entry.

Equation mode requires one equality, written `=` or `==`, with an expression on each side. A formula without an
equality belongs in Expression mode. Invalid equation input produces one readable error card; unused result cards
are hidden until a successful calculation restores them. Parser implementation names and repeated diagnostics
remain outside the displayed message.

The browser suite checks these colours in every available theme. Setting
`MARS_LAB_SYNTAX_CHECKS=1` when running `make lab-browser-test` selects the focused
native syntax and binding-colour checks; they also remain in the full browser suite.
Focused browser modes have separate test identities, so their shorter timings do
not enter the full suite's baseline.

**Use as input** takes native parseable mathematical text, rather than TeX or
Function presentation. For a finite-sum identity, including its differentiated
sum, it copies the sum into the editor while the result retains **sum = closed form**.
Evaluating the copied sum recognises the identity again. The Expression and Function
cards continue to show the simplified closed form. Further differentiation uses
the recognised closed form when the differentiated summand has no direct reduction.
Copying and evaluating later rational derivatives also restores their digamma
and polygamma identities; recognition covers repeated quadratic denominators
through power eight, independently of earlier calculus actions.
Later derivatives collect the exact coefficients and cancel phase powers before
assembling their symmetric polygamma terms. The displayed summand is simplified
as well; repeated differentiation does not retain uncombined coefficients.
Long additive closed forms place their signed terms on separate aligned rows
beside the sum, with an outer minus absorbed by reversing numerator signs. Compact
sum identities stay on one line.
For real rational arctangent derivatives, numerical values use the closed form
after agreement at two guarded precisions; removable points and unresolved
cancellation fall back to the finite sum. Plotting recognises these proper rational
sums through higher derivatives, proves their real regular domain and selects a
frequency-scaled automatic window. High-precision reference probes use the guarded
digamma/polygamma closed form; ordinary drawing samples retain the faster compiled
finite sum. The guard increases precision according to the rational derivative's
inverse phase powers, with the finite sum preserving the removable zero-phase value.
If a complex closed form leaves an imaginary rounding residual for a structurally
proved real rational sum at a real coordinate, sampling uses the authored finite
sum for that point. This prevents false gaps and unnecessary precision escalation;
complex coordinates retain their genuine complex values.
Its binding-aware transfer preserves
the expression body's order and notation while applying the result bindings to
the editor controls.

Binding controls retain the native Expression spelling internally when
editing, clearing or transferring bindings. Their visible name labels,
tooltips and derivative/integral buttons omit enclosing square brackets.
The calculus buttons italicise only the variable name, leaving the action word
upright. Multi-character names keep their square brackets in Expression syntax, while ordinary Ophelia
identifiers are unbracketed in Function source. Rendered TeX also omits these
brackets, presenting each multi-character name as a single italic identifier.
Native TeX inserts a small centred dot between these names and adjacent factors
to make multiplication clear.
Products of single-letter symbols retain their existing notation.

The current Expression capture shows `acos(sin(2-x*y))` with both plotting
variables from −3 to 3. The output is the principal-value surface
`u(x,y) = acos(sin(2-x*y))`, with equal coordinate units and the compact
azimuth, elevation, roll and coordinate-volume zoom controls beneath it.

[![MARS Lab expression mode plotting the principal-value inverse-cosine surface with compact 3-D controls](images/mars-lab/expression.png?v=20261122-earth-full)](images/mars-lab/expression.png?v=20261122-earth-full)

Function cards use MARS syntax rather than C syntax. A full stop terminates a
statement, `.` within a statement denotes multiplication, and `/` is printed
without surrounding spaces. Constants use `const`; arrays use `array`; and
generated intermediate values use compact names such as `c1` and `v1`.
The source annotation above a generated function is enclosed by single
backticks, so it remains one valid delimited comment even when the card wraps
it over several visual lines. Two backticks remain the separate line-comment
syntax.
Typeable named constants use `@pi`, `@phi`, `@gamma`, `@tau` and `@inf`, with
their own syntax colour. Values edited in Expression-mode binding controls are
committed to the expression before evaluation, differentiation or integration.
Each populated binding input has an × button inside its right edge. It clears
the value using the same rules as deleting it manually. For ordinary bindings,
this leaves the value unset and returns focus to the input. The button is also
accessible by keyboard.
Descriptive `$[...]` identifiers remain accepted as input aliases for
bracketed names and use the subdued off-white italic styling of variable and
constant names, but result cards do not generate the `$[...]` form.
The syntax colouring distinguishes keywords, functions, variables, numbers and
comments. Function-call brackets use the same gold hue as operators without
bold weight, while grouping brackets retain the ordinary text colour. The
colouring does not alter the copyable Function text.

### Running Function cards

Every card titled **Function** has a **RUN** button, including the cards in
Expression, Equation and Matrix modes. RUN submits the card's complete,
unabbreviated source at the selected precision to the native Ophelia prototype.
It does not re-evaluate the editor input, execute JavaScript or change the
Expression and Value cards. Output and source-position diagnostics appear in
the Function card's **Run output** area. Replacing the result or switching modes
clears this area and prevents an older response from appearing on a newer card.
Evaluate again after editing bindings before pressing RUN.

The first supported subset accepts one expression, equation or matrix function with scalar
parameters, variable and constant assignments, generated intermediate values,
returns, numerically decidable comparisons, symbolic scalar domain guards, and
top-level output calls. Paired-backtick comments and double-backtick line
comments are accepted. A full stop followed by whitespace or the end of the
statement terminates it; an internal full stop multiplies. Commas can separate
ordinary assignments on one line. Function-local constant definitions retain
their exact algebra, including surds, rather than appearing as generated names
with decimal bindings in symbolic results. External parameters and unset local
constants remain bindings; mutable scalar assignments retain their live values.

Bracketed multi-character symbolic names are supported in expressions,
declarations, function parameters and transform coordinates. Their contents are
one name, not a product of letters or an array literal.

For example, RUN executes this Function source:

```text
expression expr(x, y) {
    return sqrt(x^2 + y^2).
}
x = 3.
y = 4.
output(expr(x, y)).
```

Output:

```text
5
```

Derivative and integral Function cards retain the requested operation, so RUN
performs the calculation. This applies both to authored calculus requests and
to the derivative/integral buttons. The TeX and Expression cards still show the
evaluated algebra.

Nested operations remain nested in both the Function programme and the
left-hand side of the transform's TeX identity. An unresolved transform also
retains those operations in TeX, without claiming an evaluated equality.
For input `@L{@S^t sin(x) dx}`,
the Function card contains:

```text
expression expr(s) {
    if (realpart(s) > 0) {
        return laplace(integral(sin(x), x, t), t, s).
    } else {
        return @nan.
    }
}
s = ?.
output(expr(s)).
```

RUN output:

```text
{ -s/(s² + 1) | s = ?; Re(s) > 0 }
```

The inner integral remains visible on the left of the TeX identity; it is not
replaced there by its evaluated primitive. The integration coordinates `x` and
`t` are local to their calls, not programme input bindings.
The Function card carries the same domain restrictions as the result, as an
`if` guard with an `@nan` fallback. Supplying a valid numerical binding does not
remove this guard from the generated function. With unset bindings, RUN retains
the condition on its symbolic result; outside the domain it returns `NAN`.

For an indefinite integral:

```text
expression expr(x, const C) {
    return integral(sin(x), x).
}
x = ?.
const C = ?.
output(expr(x, C)).
```

RUN output:

```text
{ -cos(x) + C | x = ?; C = ? }
```

The two-argument call generates the integration constant itself. Its parameter
allows a supplied value of that constant to be used; the programme does not
append `+ C`. Definite integrals retain the four-argument form
`integral(expression, variable, lower, upper)` and generate no arbitrary constant.
Symbolic RUN output places the integration constant last. Like the main integral
cards, it uses supplied constant bindings to simplify parameter square roots and
omit conditions they prove, without replacing parameter names by numbers. Free
variables remain symbolic; unknown conditions remain visible. Each run rebuilds
this display from the current bindings.
Supplied bindings are preserved in the executable programme, including exact
symbolic values. With the indefinite integral above, setting `x` to `pi` and `C`
to zero produces:

```text
expression expr(x, const C) {
    return integral(sin(x), x).
}
x = @pi.
const C = 0.
output(expr(x, C)).
```

RUN output:

```text
1
```

The integrand always comes first and the integration variable second. For example:

```text
output(integral(sin(x), x, 0, @pi)).
```

Output:

```text
2
```

An explicit upper endpoint selects a primitive without adding an arbitrary
constant. Thus `@S^z sin(x) dx` generates this programme, and RUN agrees with
the TeX and Expression cards:

```text
expression expr(z) {
    return integral(sin(x), x, z).
}
z = ?.
output(expr(z)).
```

RUN output:

```text
{ -cos(z) | z = ? }
```

This is not a definite integral from zero: at `z = 0`, this chosen primitive
is `-1`, whereas the definite integral with both limits zero is `0`.

For a derivative:

```text
expression expr(x) {
    return derivative(sin(x), x, 1).
}
x = ?.
output(expr(x)).
```

RUN output:

```text
{ cos(x) | x = ? }
```

For an inverse Laplace request, the Function card keeps the calculation executable:

```text
expression expr(t) {
    return inverselaplace(5.(s + 3 + 10/s^2)/(s^2 + 4.s + 5), s, t).
}
t = ?.
output(expr(t)).
```

RUN output:

```text
{ 10t + exp(-2t)·(13·cos(t) + 11·sin(t)) - 8 | t = ? }
```

Here `s` is the transform's local source coordinate, not an uninitialised function
argument. Changing `t` to a numerical binding allows RUN to evaluate the result.

An unset binding may be written as `?`. Ordinary scalar output falls back to
native algebraic expression output when no numerical value is available;
`outputa` explicitly requests algebraic output. Stored expressions retain their
variable dependencies when numeric bindings are subsequently changed.
RUN displays unset variable and constant bindings as `name = ?`, matching the
Expression card; a standalone undefined numerical result remains `NAN`.
Generated scalar domain guards can retain an unset binding symbolically when
their `else` block returns `@nan`. Supported predicates are strict real-part
lower bounds, nonzero comparisons, real-variable checks and conjunctions of these
predicates. RUN preserves the native domain conditions alongside the returned
expression; it does not assume that an unknown condition is true or false.
For example:

```text
expression expr(s) {
    if (realpart(s) > 0) {
        return 1/s.
    } else {
        return @nan.
    }
}
s = ?.
output(expr(s)).
```

RUN output:

```text
{ 1/s | s = ?; Re(s) > 0 }
```

Supplying a binding evaluates the condition normally; values outside the domain
return `NAN`. Expressions constructed with symbolic guards retain their variable
dependencies for subsequent binding changes. General symbolic branching, including
an unknown condition whose branches return different ordinary expressions, is not
yet supported and produces a diagnostic. Boolean combinations retain normal
short-circuit behaviour, including when a known operand determines their result.

Equation functions return native equation values. `solve` accepts one equation
value and returns the native solver's solution set; output prints every returned
solution rather than choosing one root. Generated equation programmes use
`outputa()` to retain exact fractions and surds; an explicit `output()` still
requests numerical evaluation. For example:

```text
equation equ(Y) {
    return equation(26.Y = 320/9).
}
`` Y = ?
outputa(solve(equ(Y))).
```

Output:

```text
Y = ¹⁶⁰⁄₁₁₇
```

The commented hint leaves `Y` as an implicit uninitialised variable. Constant
parameters remain constants during solving. Equation output preserves the
left-hand side and evaluates the right-hand side when possible; `outputa`
keeps it algebraic. Unsuccessful solving reports that no solution was established,
not that none exists, unless the native solver proves an empty solution set.
Any native search limitations or separate solution-family notes are also printed.

Matrix functions execute the native generated return body, including shared
scalar temporaries, a common scalar prefactor and an additive constant matrix.
Scalar parameters may be real or complex. Matrix Function initialisers retain
authored exact bindings, including named constants, fractions and surds;
decimal input remains decimal input.
Named constants such as pi use mathematical symbols in both Expression layouts
and their Function aliases in Function initialisers, rather than decimal
approximations. `output` evaluates every entry when possible; otherwise it retains
the symbolic matrix and its bindings. `outputa`
always requests algebraic output. Long symbolic results use the native multiline
matrix layout, with shared non-vanishing powers factored out and their bindings
retained. For example:

```text
matrix mat(x) {
    const scale = 2.
    v1 = x^2.
    return scale.(v1, x; x + 1, v1).
}
x = 3.
output(mat(x)).
```

RUN output:

```text
(18, 6; 8, 18)
```

Generated matrix functions use the same principal complex powers as Matrix
mode. Fractional powers of negative eigenvalues can therefore produce complex
entries; they are not coerced to real values.

This is not yet the full Ophelia language. Matrix-valued parameters and assignments,
arrays, convolution, loops, recursion, multiple function definitions, nested
user-function calls, in-programme precision changes and undeclared captures
from an outer scope are not implemented. Equation and solution-set assignments
and the two-argument `solve(e, variable)` design are not implemented yet;
the generated one-argument solve-and-output form is supported. Native mathematical calls retain their
current expression semantics; an unresolved transform or formal derivative can
remain symbolic. Unsupported statement forms report an error rather than being
sent to a shell or silently ignored.

Ophelia is a built-in server mode. The command
`tools/mars_lab/build/release/mars_lab --worker ophelia` reads programme source
from standard input and accepts an optional decimal-precision argument after
`ophelia`. Lab requests have a 30-second
execution timeout. The prototype limits source to 64 KiB, scope size to 256
symbols, parameters to 64, nesting to 32, executed statements to 2048 and output
calls to 128. Shell, network and file-access operations are not language features.
The wider design remains in the
[Ophelia design notes](design-notes/expression-language.md).

## Equation mode

For a two-variable equation, the default horizontal coordinate is time `t`, then
`x`, then the first variable in native binding order. The Rendered TeX card prefers
solutions for the other coordinate, giving the usual orientation of `y(x)` or
`x(t)`, and retains every branch the native solver supplies for it. The Solutions
card keeps all derived forms. When isolation of the dependent coordinate is not
available, the original relation is retained and its real contour is plotted;
the client does not invent an inverse or discard principal-branch restrictions.
Changing the horizontal plot coordinate remains available through the plot controls.

Unwrapped equations infer `C` and `D`, including their indexed forms, as constant
parameters. Native isolation can walk affine arithmetic around principal roots,
exponentials, logarithms and `atanh`, retaining their domain restrictions with the
dependent-coordinate formula. Constant parameters remain editable bindings and
plot controls; they do not become plotted coordinates or independent solution rows.
Leaving a constant value blank keeps its unset binding and control in every mode;
an ordinary binding commit does not remove a named integration constant.
The primary Rendered TeX formula stays compact and identifies conditional results;
the Solutions card retains their complete native domain restrictions.

Each binding's **→ Variable** or **→ Constant** button names the role it will become.
Clicking it converts the binding; its tooltip and accessible label describe the change.

Numerical solution rows normally use ordinary decimal notation at the selected
significant-digit precision. Values below `0.0001` use `×10` with a superscript
exponent instead of `E` notation. Real and imaginary components follow the same
rule, including genuinely tiny imaginary components. Positive exponents are
expanded to decimal notation up to exponent 4096; larger magnitudes retain the
compact superscript form to bound output size. Exact symbolic solutions and
Function-card source are not rewritten by this display policy.

Zeta equations with an unset unknown use a bounded multi-start Newton search.
For a zero target, the cards show up to forty numerically verified non-trivial
zeros in the critical strip up to imaginary magnitude eighty; the trivial
negative-even family is labelled separately. Both **Rendered TeX** and
**Solutions** combine numerical conjugates into one `±` row, so twenty rows
can show forty roots at the selected precision. The native backend compares
the actual numbers before pairing; it does not merge rounded display values
or sampled symbolic families. Complex roots whose real and imaginary components
are exact rationals use `=`, including their numerical evaluations; inexact
components retain `≈`. Exact algebraic conjugates are paired structurally,
retaining surds and shared denominators with `=` rather than `≈`. Certified
rational factors preserve short cubic and quartic surds. General exact
real-coefficient cubics use coupled Cardano cube roots; non-degenerate quartics
use Ferrari radicals when no shorter factorisation is certified. RUN output
retains these exact forms too. Long solutions use shared, collision-free
single-letter definitions: the cards show definitions and root rows, while
algebraic RUN output puts the definitions after a binding bar in a curly-braced
solution block. Degenerate cases retain their existing handling, and inexact or
complex coefficients retain the numerical fallback. See the
[equation guide](equation.md) for details and examples.
Both cards omit a unit coefficient before the imaginary unit in conjugate
pairs. The search is not exhaustive. A literal
inverse-power series starting at one retains its convergence domain and, when
equated to zero, reports no solutions in that domain. It does not acquire
analytic-continuation zeros. **Solutions** says only **No solutions** for a
proved empty solution set; an unsuccessful numerical search remains a distinct
status. With no solution rows, **Rendered TeX** retains the entered equation in
summation notation. For a recognised infinite inverse-power sum, it also shows
the native zeta identity with the restriction that the real part of its argument
exceeds one. The identity uses the actual index, exponent and lower bound.
The editor, saved input, bindings, history, Equation and Function cards retain
the original problem. **Evaluate** does not start a separate zeta solve, and
there is no additional root card.
The native backend supplies the mathematics; the client only displays it.
Restart a running Lab server and reload the page after updating the client.

Equation mode tries symbolic isolation first and uses the numeric solver when a
symbolic result is unavailable. Bindings after `|` distinguish variables from
constants and supply starting values for numeric solving.
Equation calculations may run for up to 40 seconds before the Lab reports a
timeout. Other modes retain their own time limits.

The captured input is `(sqrt(x^2+y^2)-2)^2+z^2=1`. The symbolic output is
`z = ±sqrt(1-(sqrt(x^2+y^2)-2)^2)`; the automatic implicit plot shows the
complete torus, with equal coordinate units and the retained 3-D controls.

[![MARS Lab equation mode showing a torus and its symbolic height branches in automatic mode](images/mars-lab/equation.png?v=20261122-earth-full)](images/mars-lab/equation.png?v=20261122-earth-full)

## Differential-equation mode

Strict real coordinate intervals can follow the equation after a semicolon.
They restrict the returned solution and supply missing automatic limits for ODE plots,
without counting as initial or boundary data. Explicit plot ranges may extend
beyond an interval, but the solution is not evaluated outside its domain. See
the [coordinate-interval example](diffequation.md#coordinate-intervals) for the
accepted syntax and native endpoint accessors. Inclusive bounds and arbitrary
inequality constraints are currently unsupported.

Differential-equation mode accepts ordinary and partial derivatives,
polynomial differential operators, differential forms and optional initial or
boundary conditions. MARSlib selects a matching rule and, when derivations are
enabled, returns the rule-derived working shown in the **Solver** card.

The native editor preserves empty constant and condition sections when committing ODE parameters,
so a second evaluation reads the same differential problem. Compact saved envelopes also remain readable.
Replacing the equation removes its previous coefficient controls before evaluation, and merging new binding
values keeps shorthand initial conditions and parameter assumptions outside the governing equation.
Initial conditions and assumptions remain visible after the equation in the editor. Conditioned or parameterised
ODE plots retain the symbolic equation and its conditions as their heading, with plot-local coefficient choices
alongside it. Slider controls show decimal values while interpolation remains native; extra decimal places are
retained when needed to distinguish very close range endpoints.
Automatic scalar time plots start at zero, or at the earliest negative time appearing in the point conditions.
Explicit plot limits and authored coordinate intervals take precedence. Other independent coordinates keep
the ordinary automatic range selection.
Only coefficient values have binding inputs in this mode. Independent coordinates keep the roles defined
by the derivatives and are not offered a control to turn them into constants.

The captured input is `y''+6y*y'+4y^3=0; y'(0)=0`. The modified Emden
solver returns the one-constant family

$\quad\begin{array}{l}\displaystyle y = \frac{C_1(2C_1x+1)}{2C_1x(C_1x+1)+1}.\end{array}$

The zero-slope condition removes one arbitrary constant. The compact TeX
fraction, representative real solution curves and solver working are shown together.

[![MARS Lab differential-equation mode displaying the modified Emden solution family, representative curves and solver working](images/mars-lab/differential-equation.png?v=20261122-earth-full)](images/mars-lab/differential-equation.png?v=20261122-earth-full)

Select **Help** in this mode for the accepted prime, `D`, partial-derivative and
differential-form notation. Arbitrary constants are preserved when the problem
has no conditions.

## Matrix mode

Matrix mode accepts complete numeric and symbolic matrix expressions. Spaces
separate columns and semicolons separate rows in compact input; comma-separated
entries are also accepted. Write matrix functions directly in the expression,
so `sin(1 2; 4 5)` means the sine of that complete matrix. The **Matrix
operation** selector provides **Evaluate expression**, **Inverse**, **Multiply
by another matrix**, **Eigenvalues**, **Eigendecompose**, **Characteristic
polynomial**, **Determinant**, **Trace**, **Rank**, **Simplify symbolic matrix**
and **Solve A X = B**. Functions such as the inverse, logarithm and
trigonometric families require a square matrix.

MARS Lab passes the entered text unchanged to
`mat_expression_from_string(...)`. MARSlib owns the complete grammar and
performs all matrix parsing and evaluation; neither the browser nor the native
MARS Lab helper interprets matrix-expression syntax.

Rendered matrix values automatically fit the available Value-card width at the
default zoom. Zoom and expansion recalculate that fit, so a wide matrix remains
visible without changing the native matrix output.

### Matrix-expression notation

Matrix expressions may be grouped and composed directly. `.` is matrix
multiplication, while `+` and `-` combine equally sized matrices. Integer,
fractional and symbolic powers use `^`; for example,
`((1 2; 3 4) - lambdaI)^x` is accepted. Where the matrix order is clear,
`lambdaI`, `lambda.I` and `lambda*I` all mean the scalar `lambda` multiplied by
the identity matrix. Matrix division is deliberately not defined because the
side on which an inverse should act would be ambiguous.

The structural function names and their aliases are:

| Operation | Accepted notation |
|---|---|
| Inverse | `inverse(A)`, `inv(A)` |
| Determinant | `det(A)`, `determinant(A)`, `|A|`, `||A||`, `‖A‖` |
| Trace | `trace(A)`, `tr(A)` |
| Transpose | `transpose(A)`, `trans(A)` |
| Conjugate transpose | `hermitian(A)`, `adjoint(A)`, `ctranspose(A)`, `conjtrans(A)`, `conjugate_transpose(A)`, `A^dagger`, `A^H`, `A^*`, `A^†`, `A†` |

Any unary scalar function supported by the native expression registry may be
written around a square matrix. This includes exponential, logarithmic,
trigonometric, inverse-trigonometric, hyperbolic, error, gamma, normal-density,
Lambert W and exponential-integral families. The parser reports the canonical
function name even when an alias such as `log`, `log10`, `Γ` or `productlog`
was entered. In particular, `log` and `log10` report the canonical base-10 name
`lg`, whereas natural logarithms report `ln`. Exact symbolic matrices are
supported where MARSlib has an exact
structured rule; otherwise, bind the entries to obtain a numeric matrix before
applying a general numeric matrix function. Symbolic exponents on supported
constant diagonalizable numeric square matrices are retained for any matrix
order; the exact `1 x 1` and eligible `2 x 2` cases additionally retain exact
spectral projectors.

Determinant bars must be paired: an input beginning with `|` or `||` without
the corresponding closing delimiter is rejected. A determinant is a scalar,
not a one-by-one matrix. The function vocabulary is recognised by MARSlib's
native collision-free lookup table; the browser does not recognise or rewrite
these names.

Scalar entries use the expression grammar. `conj(z)` and `conjugate(z)` are
equivalent to the postfix form `z^*`. Likewise, `abs(z)` and `|z|` denote the
same scalar absolute value. For a complex expression this is the modulus
`sqrt(z*z^*)`. Context distinguishes scalar absolute-value bars from the
determinant bars surrounding a matrix.

`sqrt(z)`, `cubrt(z)`, and `root(z,n)` return one principal scalar root. Exact
complex arguments are written in Cartesian `a + bi` surd form when such a form
is available. The order `n` may be any finite, non-zero real or complex value;
the [Expression guide](expression.md) describes the principal branch and zero-radicand domain.
Explicit fractional-power syntax such as `z^(1/n)` instead
denotes the complete family of `n` roots when MARS Lab presents an expression
result.

Greek names may be entered as Unicode or through their ASCII aliases. Thus
`lambda`, `@lambda` and `λ` identify the same symbol and are normalised to `λ`
in output. This also applies inside compact matrix literals and identity
multiples.

Entrywise calculus uses `Dx(A)` for differentiation. Write `@S(A)dx` for an
indefinite entrywise integral with an additive constant matrix, or `@S^x(A)dx`
for the corresponding antiderivative without additive constants. Repeating a
derivative variable requests higher-order calculus, as in `Dxx(A)`, while a
suffix containing distinct variables requests ordered mixed calculus, as in
`Dxy(A)`. The variable buttons
below the editor invoke the corresponding first-order native operation. A
matrix antiderivative is displayed as `A(x) + C`, where `C` is a constant
matrix with entries such as `C₁₁`, `C₁₂`, `C₂₁` and `C₂₂`.

| Input | Output |
|---|---|
| `Dxx(x^3 xy; y^2 x^2y)` | `(6x, 0; 0, 2y)` |
| `Dxy(x^2y x*y^2; y^3 x^3y)` | `(2x, 2y; 0, 3x²)` |

For a symbolic matrix-power example, enter `(1 2; 3 4)^x`.
Writing `A = (1 2; 3 4)`,

- `λ₊ = (5 + √33)/2` and `λ₋ = (5 - √33)/2`, and
- `P₊ = (A - λ₋I)/√33` and `P₋ = (λ₊I - A)/√33`,

the evaluated expression is `A^x = λ₊^x P₊ + λ₋^x P₋`. The **x derivative**
button returns
`ln(λ₊)λ₊^x P₊ + ln(λ₋)λ₋^x P₋`. The **x integral** button returns
`λ₊^x P₊/ln(λ₊) + λ₋^x P₋/ln(λ₋) + C`, where `C` is the independent constant
matrix. MARS Lab expands these projector expressions into a `2 x 2` matrix in
the result cards while retaining the exact `√33` terms.

MARSlib applies the spectral scalar rule before reconstructing the matrix. In
compact notation, `d(A^x)/dx = A^x ln(A)` and, when `ln(A)` is invertible,
`∫A^x dx = A^x inverse(ln(A)) + C`. An eigenvalue-one projector is integrated
as a linear term rather than divided by zero. The same machinery supports
ordered higher and mixed derivatives and iterated integrals, and is not limited
to `2 x 2` matrices.

<figure>
  <a href="images/mars-lab/matrix.png?v=20261122-earth-full"><img src="images/mars-lab/matrix.png?v=20261122-earth-full" alt="MARS Lab evaluating the symbolic matrix power (1 2; 3 4) raised to x"></a>
  <figcaption><em>After clicking <strong>Evaluate</strong>.</em></figcaption>
</figure>

<br>

<figure>
  <a href="images/mars-lab/matrix-power-derivative.png?v=20261122-earth-full"><img src="images/mars-lab/matrix-power-derivative.png?v=20261122-earth-full" alt="MARS Lab differentiating the symbolic matrix power with respect to x"></a>
  <figcaption><em>After clicking <strong>x derivative</strong>, with the complete matrix visible at the default TeX zoom.</em></figcaption>
</figure>

<br>

<figure>
  <a href="images/mars-lab/matrix-power-integral.png?v=20261122-earth-full"><img src="images/mars-lab/matrix-power-integral.png?v=20261122-earth-full" alt="MARS Lab integrating the symbolic matrix power with respect to x and displaying the constant matrix"></a>
  <figcaption><em>After clicking <strong>x integral</strong>, including the independent constant matrix.</em></figcaption>
</figure>

Result cards have distinct purposes:

- **Rendered TeX** shows the exact symbolic result. Long decimal mantissas are
  abbreviated with an ellipsis by default. Large integers use 23 significant
  digits followed by an ellipsis and an `e` exponent in the Expression and
  Function cards, for example `1.3322938598456934859438...e+45`.
  **Show more digits** reveals the complete exact integer in those cards.
  Rendered TeX instead uses a multiplication sign and a power of ten. The
  Value card is never abbreviated and wraps its complete numerical value.
- **Expression** shows the same native simplified matrix expression as a
  bracketed grid. Variable and constant bindings are placed on a separate row
  beneath the matrix, and unset bindings are shown as `?`. Copy still returns
  the complete native expression in reusable curly-brace notation.
- **Function** shows the same result as a native MARS matrix function, followed
  by the declarations and initialisations for its bindings. Repeated
  calculations shared by several entries are assigned once to intermediate
  variables and reused throughout the returned matrix.
- **Value** appears only when every matrix entry can be evaluated numerically.
  It remains hidden while a binding or integration constant is unresolved, and
  its complete numerical entries wrap within their columns rather than being
  abbreviated. For example, setting `lambda` to `3` evaluates
  `(1 2; 3 4) - lambdaI` to `(-2 2; 3 1)` without replacing the symbolic
  algebra in the other cards.

MARSlib creates all four representations from the same simplified matrix. The
browser transports and displays the native full or abbreviated fields; it does not parse,
simplify or reinterpret the matrix mathematics.

Symbolic matrix calculus constructs expression DAGs. It does not depend on the
numeric automatic-differentiation mode: the scalar expression evaluator has a
reverse-mode gradient path, while a numeric forward-mode JVP path is a separate
future facility. The symbolic Jacobian is therefore not described as either a
JVP or a VJP.

**Use as input** copies the reusable result expression back into the Matrix
editor. **Back** and **Forward** navigate the Lab's Matrix workspace history;
the editor, selected operation and right-hand operand are retained between
sessions.

The direct symbolic forms use the same editor:

| Input | Output |
|---|---|
| `inverse(a b; c d)` | `1/(ad - bc).(d, -b; -c, a)` |
| `det((1 2; 3 4) - lambdaI)` | `(1-λ)(4-λ)-6` |
| `tr(a b; c d)` | `a+d` |
| `(a b; c d)^dagger` | `(conj(a) conj(c); conj(b) conj(d))` |
| `(a b; c d).(e f; g h)` | `(ae+bg, af+bh; ce+dg, cf+dh)` |
| `inverse(a b; c d).(x; y)` | `1/(ad - bc).(dx - by; ay - cx)` |
| `Dx(ax+b cx+d; y xy)` | `(a, c; 0, y)` |
| `Dxx(x^3 xy; y^2 x^2y)` | `(6x, 0; 0, 2y)` |
| `Dxy(x^2y x*y^2; y^3 x^3y)` | `(2x, 2y; 0, 3x²)` |
| `@S(ax+b cx+d; y xy)dx` | `(½(ax²+2bx), ½(cx²+2dx); xy, ½x²y) + (C₁₁, C₁₂; C₂₁, C₂₂)` |

## Integrator mode

Integrator mode also generates an independent asynchronous Plot card on Evaluate.
For one integration variable it draws the integrand, not the antiderivative.
The plot title renders the integrand in TeX without its worksheet bindings.
Finite definite limits are marked with dashed lines and the interval is shaded
between the curve and zero: teal for positive contributions, gold for negative
ones. Reversing the integration limits reverses the contribution colours.
Plot zoom and range edits do not change the integration limits or recompute the
integral. The curve uses drawing precision independently of the requested result
precision. Gaps are not filled, and shading does not assert convergence.
Infinite integration limits shade the visible part of the interval; only finite
endpoints receive dashed markers. Indefinite and unresolved-limit integrals show
an unshaded curve; multidimensional integrands report that their plots are not yet available.

Integrator mode combines exact symbolic antiderivatives with the numerical
integrator. Add one bound row for each variable to be integrated. Leave both
bounds blank for an antiderivative, or enter lower and upper bounds for a
definite integral. Mark a symbol **Free** when it is a parameter rather than an
integration variable. The work-budget selector limits numerical fallback.

Infinite real bounds use the native integrator's improper-domain mapping.
Recognised logarithmic Bose moments return exact zeta expressions and their
requested-precision numerical values. Calculation failures display a concise
labelled explanation; protocol fields remain in the diagnostic data rather than
being appended to the error card.

The Integral card omits the error-estimate line when the native estimate is strictly below the requested
absolute/relative accuracy: `max(1, |result|) × 10^(-digits)`. Estimates at or above that threshold remain visible,
as do invalid or unknown estimates. Visible finite estimates are rounded to three significant digits, with
powers of ten for very small or large values. The full error estimate remains in the native result data. This changes
only the card's presentation, not the computed integral, its convergence status or the integration tolerance.

For exact definite results, the Exact Result card retains the antiderivative and
bound-substitution working. Certified rational power reductions are shown before
the final simplified value, rather than discarding those intermediate steps.

The calculation deadline is separate from that numerical work ceiling. In
seconds it is the smaller of 120 and the sum of three allowances: a 30-second
base, the work ceiling divided by 500 and rounded down, and 10 seconds for each
additional block of 96 requested decimal digits beyond the first. Partial
precision blocks count as complete blocks. This gives high-precision requests
extra time even with a small work ceiling, while every calculation remains
bounded by two minutes. Arithmetic saturates at the upper limit before large
precision or work-ceiling values can overflow.

When that worker deadline expires, the evaluation response has HTTP status 422,
`ok: false`, `error_code: "ETIMEDOUT"`, the deadline in `timeout_ms`, and a
timeout-specific `error` message. Worker availability and output-limit failures
retain a separate generic diagnostic. This deadline applies to the integration
worker; subsequent binding and rendering work has its own time limits. Increasing
the deadline does not change the requested precision, numerical tolerance or
work ceiling.

The captured input is `exp(-x^2/2)` with `x` from `-inf` to `2`.
MARS returns the exact definite result
`sqrt(pi/2)*(erf(sqrt(2))+1)`, approximately `2.44960215063810845`.
The antiderivative is `sqrt(pi/2)*erf(x/sqrt(2))`. Both exact-result cards
use the same native beautification pass, including rational radical cancellation.
The infinite endpoint has reduced to its exact limit; the plot shades the
visible portion of the integration interval under the Gaussian curve.

[![MARS Lab integrator mode showing the Gaussian improper integral with its simplified endpoint and shaded plot](images/mars-lab/integrator.png?v=20261122-earth-full)](images/mars-lab/integrator.png?v=20261122-earth-full)

## Datetime mode

Datetime mode combines civil-calendar, jurisdiction, solar, lunar and optional
weather calculations. Enter a selected date, a date range and an observer
location. A Julian day number may be used in place of the selected civil date.
The GMT offset includes daylight saving when applicable.

The captured request uses 12 November 2026 in Shrewsbury, with a date range
from 1 January 2026 to 1 January 2027. Its output includes the weekday,
sunrise and sunset, moonrise and moonset, moon phase, clock changes, the
selected date range and the year's calendar observances. Weather is disabled in
the capture session; the Weather section explains how to configure a personal key.

The ten calendar sections retain datetime's observance calculations, including
estimated festivals and local sunset-start times. Jurisdiction rules continue
to supply local public holidays and time-zone policy. Older cached results that
lack the full calendar sections are bypassed and recomputed; no jurisdiction
database reinstall or deletion of existing cache records is required.

Non-English observance names keep their original labels and show an English name
or explanation on hover. This covers the Ethiopian, Hindu, Buddhist, Muslim,
Mayan and Aztec sections, including local sunset-start rows. Descriptions explain
the observance rather than claiming a literal translation of every proper name.
The native presentation layer supplies and escapes these tooltips for fresh and
cached results alike; copied text, dates and estimation qualifiers are unchanged.
No database migration is needed, and unknown names receive no guessed translation.

[![MARS Lab datetime mode showing Shrewsbury calendar and astronomical results for 12 November 2026](images/mars-lab/datetime.png?v=20261122-uk-labels)](images/mars-lab/datetime.png?v=20261122-uk-labels)

MARS supplies no shared WeatherAPI account or key. Weather is shown only when
the person installing MARS Lab creates their own WeatherAPI account, configures
that account's key during desktop installation, and the service can be reached.
The installer runs `tools/mars_config/build/release/mars_config weather`, without
starting a listener, browser or object cache. This option can also be run later.
Interactive setup offers an opt-out and hidden, confirmed key entry.
`--noninteractive` suppresses prompts: `--weather-key KEY` takes precedence over
`MARS_WEATHER_API_KEY`, then the saved setting in encrypted `mars.db`.
Prefer the interactive prompt or environment to putting a secret in command-line
history. With no key, non-interactive setup creates nothing.
The key is saved transactionally in encrypted `mars.db`, with owner-only file permissions.
`mars.json` locates this store; the desktop key store retains its encryption key.
Final symlinks, non-regular files and multiply-linked destinations are refused.
Keys are limited to 4096 printable ASCII characters;
outer whitespace is trimmed. Invalid input leaves existing contents intact.
Setup prints only a confirmation or generic error, never the key. The C installer
regressions are in `tools/mars_config/tests/test_cfg_weather.c`.
The calendar and astronomical results do not depend on that optional service.
They are displayed as soon as the native datetime helper completes; weather is
fetched asynchronously and updates its own card afterwards, without delaying
or replacing those results.

Unavailable weather reports the native failure instead of a single generic
provider message. The DateTime Weather card distinguishes an invalid or disabled
key, account quota or access restrictions, DNS and verified-TLS connection
failures, timeouts, unreadable responses, and missing data for the selected date.
The Almanac adds the same **Weather status** alongside its estimated or cached
observing conditions. Recognised [WeatherAPI error codes](https://www.weatherapi.com/docs/error-codes/)
are included to identify account failures; raw provider messages, transport
diagnostics, request URLs and API keys are never copied into these statuses.
The existing shared four-second request deadline is unchanged. Configuration is
loaded when the native server starts, so a changed key requires restarting the
server and requesting fresh weather from the corresponding browser address.

Each lookup sends the configured key, selected date, latitude and longitude
from the local Lab server to WeatherAPI.com over HTTPS. The key is not sent to
the browser. MARS retains only validated current temperatures in a bounded local
cache for up to one hour, and reuses them only within one hour of both the current
time and selected moment when a later request fails;
it does not cache complete responses, forecast arrays or API keys. A separate
indexed cache retains provider-derived almanac temperature and pressure for
15 minutes, matching the exact coordinates, GMT moment and elevation. Returning
to that worksheet uses these conditions immediately while an asynchronous refresh
runs; a failed refresh retains them until expiry.
The follow-up uses the initial result's resolved observer fields, including its
time-zone offset and jurisdiction, so weather cannot restore superseded defaults.
The date and coordinates remain in private local Lab state so that its
inputs can be restored. The weather card identifies WeatherAPI.com as its
source and displays the required end-user warning. Forecasts and conditions are
probabilistic and may be inaccurate for an exact place or time. Do not use them
as the sole basis for personal safety, aviation, marine navigation, emergency
planning or any other safety-critical decision; consult official
meteorological services and authorities. See the [MARS privacy notice](privacy.md),
[WeatherAPI privacy policy](https://www.weatherapi.com/privacy.aspx) and
[WeatherAPI terms](https://www.weatherapi.com/terms.aspx).

## Almanac mode

Almanac mode is the AstroNav worksheet. Enter a GMT date and time, time-zone
offset, latitude, longitude and altitude. The packaged ephemeris covers
1550–2649 GMT. Results include declination, Greenwich hour angle, right
ascension and observer-relative altitude and azimuth for the navigational
bodies.

The Almanac Help screen explains every body-table coordinate and abbreviation:
declination, GHA, RA, altitude, azimuth, semi-diameter and apparent visual magnitude.
It gives angle units and reference directions, distinguishes RA hours from clock
time and angular altitude from observer elevation, and explains the brightness scale.
The event glossary distinguishes diameter-based eclipse magnitude from area-based
obscuration, including negative lunar umbral magnitudes and penumbral eclipses with
zero umbral obscuration. It explains First, Greatest and Fourth, the local/GMT time
conventions, and the fact that lunar First/Fourth are P1/P4 rather than totality contacts.
Solar and lunar partial/total phases, annular and hybrid eclipses, the umbra and
penumbra, and date-only planetary transits are described separately, with links to
USNO and NASA references.

Observer elevation (−500 to 11000 metres above sea level) is passed to the native
topocentric calculation, including the Moon's parallax; it is not replaced by sea
level. Body-table altitudes include an approximate refraction correction. The
existing optional WeatherAPI configuration supplies temperature and pressure for
the observation hour, matched by UTC timestamp rather than provider-local time.
Provider requests and replies use JSON; Protobuf is only the separate browser-to-Lab
transport. If returned hourly epochs show that the selected GMT moment falls in
the preceding or following local day, Lab requests that adjacent day once. Both
requests share the existing four-second network budget. This handles either side
of local midnight without changing the observation time, relying on the editable
display zone, or shifting the daily weather card. Missing hours within a returned
day and failed requests still use explicitly labelled fallback conditions.
Current observations require the same UTC hour and a separation of at most thirty
minutes from the selected moment. Otherwise valid hourly temperatures bracketing
the selected GMT timestamp are linearly interpolated, including across day arrays.
Gaps exceeding one hour are not interpolated. A lone value for the containing hour
is labelled as an hourly value, not a live measurement; extrapolation is not used.
Daily minimum and maximum values remain in the daily weather card: without the
times of those extremes they do not define a trustworthy daily temperature curve.
Cached observations must be at most one hour old and within one hour of the
selected moment. SQL prefers matching coordinates rounded to three decimal places,
then ranks nearby observations by squared spherical chord distance relative to
500 km plus time separation relative to one hour, with newest retrieval breaking ties.
Candidates outside 500 km are rejected using unit-vector dot products, including
across the date line. The location/time index limits candidates before ranking;
only the selected row is returned. This is a fallback heuristic, not a weather model:
nearby terrain and weather systems can differ, and no altitude correction is inferred
without a known observation elevation. The source label includes distance for nearby
readings, their age and separation from the selected time. Estimates
never renew cache age. Only temperature is reused; pressure retains its independent fallback.
The unencrypted SQLite database `weather_cache.db` lives beside the configured
Lab state (normally `~/.mars/lab/weather_cache.db`). Its `weather_records` table
stores native numeric location, altitude, UTC epoch, expiry, temperature and pressure
columns, plus bounded source and note text. `kind` is zero for observations and one
for calculated conditions; observation altitude is an unused zero sentinel. Nullable
pressure columns distinguish unknown values. The `weather_readable` view adds
readable UTC date columns for database inspection. No JSON payloads or arbitrary
slots remain. Expired entries are removed on writes; oldest retrievals are evicted
above 512 records, with a 1 MiB database limit. It contains no credentials. Transactions protect
workers from partial writes; lock contention skips the cache without waiting.
Existing slot records and JSON cache files are imported automatically and removed only after the
transaction commits; the old directory is then removed if empty. Unavailable or
corrupt entries simply fall back to the seasonal
model. Without a recent reading, a deliberately rough latitude/season estimate is reduced by
6.5 °C per kilometre of elevation. Its northern seasonal maximum is in July,
reversed in the southern hemisphere. This has no time-of-day information: it is
labelled **Rough seasonal assumption** and displayed as an approximate whole-degree
value, not a local weather prediction.
[WeatherAPI describes hourly forecast pressure as mean sea-level pressure](https://blog.weatherapi.com/pressure-tendency-short-term-forecast-logic/).
Lab interpolates valid bracketing hourly pressures at the selected GMT moment,
without crossing gaps greater than one hour; otherwise it uses the containing hour.
It converts this to pressure at the observer's elevation using the tropospheric
barometric formula, `P = P0 × (1 − Lh/T0)^(gM/(RL))`, with height `h` in metres,
`L = 0.0065 K/m`, `T0 = 288.15 K`, `g = 9.80665 m/s²`,
`M = 0.0289644 kg/mol` and `R = 8.31432 J/(mol·K)`.
`P0` is the provider's sea-level pressure; without it, the fallback is 1013.25 hPa.
This assumes the standard tropospheric temperature lapse rate, rather than a
measured vertical temperature profile, and is labelled **estimated pressure at
observer altitude**. The local weather temperature remains a separate input to refraction.
The pressure cell shows observer pressure (used for refraction) and the provider's
sea-level pressure on separate lines, when available; copied results retain both.
The weather-source cell puts the pressure-estimate note on a separate line beneath the provider description.
Below-sea-level elevations increase pressure; at sea level it remains unchanged.
Current-observation pressure is not substituted: its station elevation is unavailable,
so it cannot reliably be transferred to the observer. Missing hourly pressure uses
the separately labelled standard-atmosphere estimate. Conditions cached under the
previous pressure interpretation are not reused.
The provider's observation site may differ from the observer's exact location or
elevation. The summary card shows temperature and atmospheric pressure on their
own line, identifying whether each input comes from weather or an estimate. A
separate line explains the altitude corrections; both lines are included in
copied text for the All and Visible body lists. Missing or invalid temperature
and pressure fall back independently.
The initial table uses estimated conditions and never waits for weather. A separate
background request uses the existing four-second provider deadline and refreshes
the native altitudes when it completes. Failure leaves the estimated table usable;
responses belonging to superseded evaluations or another mode cannot replace it.
The current All/Visible filter is preserved during weather refresh. No weather API key is required.
The summary uses nine separate cells in three columns (two on phones): GMT moment,
location, zone, latitude, longitude, observer altitude, temperature, pressure and
weather source. Coordinates display degrees and decimal minutes to two decimal
places with compass directions; the calculation retains the original precision.
Observer altitude is displayed to the nearest whole metre; native calculations use the unrounded `double` value.
Corrections appear below a subtle divider; copying retains the plain-text summary.
Location labels omit trailing numeric GeoNames identifiers in the card, observer
text and clipboard output. Full catalogue names and selection keys retain those
identifiers to distinguish towns with the same name. Successful calculations save
the resolved jurisdiction returned in the result, including an empty jurisdiction
for an unidentified location, rather than restoring an obsolete submitted country.
Editing observer altitude retains the named town when its coordinates are unchanged.
Manual heights are recorded separately from catalogue heights, so evaluation,
weather refresh and history restoration preserve an explicitly entered height.
Older saved town heights are refreshed from the current catalogue. Exact catalogue
coordinates also recover a missing town selection, including its subdivision.
Selecting a town from the globe, town list
or jurisdiction controls applies that town's catalogue reference elevation, replacing
the previous location's altitude. Selecting a custom globe point retains the entered
altitude and labels it as a retained height with unknown terrain altitude.
Catalogue heights describe reference coordinates, not every point in a town;
an explicit location action can also supply a new observer altitude.

Where a subdivision has no separate town catalogue, a unique namesake seat takes
precedence over the national capital. Unnamed Antarctic locations use UTC with a
station-timezone-unknown label; named stations retain their own timezone rules.
The observer crosshair has a dark outline that remains visible over bright ice.
Photographic refinement loads finer geographic cells as the view approaches;
the source photograph still limits the real detail available at close viewing distances.
During dragging, fixed photographic cells follow their geographic coordinates.
Already resident sharp cells remain visible while adjacent cells load, and cached
lower-resolution ancestors cover refinement until finer cells are ready. River masks
follow the camera independently; neither a selected town nor a coarse preview locks
the photographic layer to an obsolete view. The shoreline colour correction preserves
neutral-grey roofs, roads and rock on surveyed land, rather than substituting a coarse
green palette. A positive blue-water signal can still be corrected where the detailed
shoreline identifies land; the water colour rule is unchanged. The same eligibility
rule supplies both the photographic surface and its correction palettes.

Temperature changes refraction, not parallax. Below −0.575° the displayed altitude
receives no refraction correction. The native globe hit-test classifies the
observer's latitude and longitude using the installed, spatially indexed shoreline
in the globe database. Town and Custom selections use the same geographical rule.
The card uses exact polygon containment for its surface label: mapped land remains
**Land** even on a narrow peninsula or small island within 500 metres of the shore.
The library's default proximity classification remains available independently.
Sea points within five kilometres of mapped shoreline are labelled **Coastal water**,
not **Offshore**. This conservative presentation policy covers near-shore basins
without claiming to identify a harbour or its jurisdiction; administrative polygons
remain independent. Such points do not automatically receive sea-horizon dip.
The five-kilometre check uses `globe_hit_test_radius()` and leaves the normal
500-metre uncertainty band and displayed geometry unchanged. If that extra check
fails, sea mode is withheld rather than assuming an unobstructed horizon.
Sea beyond this proximity band uses sea mode: the entered altitude is height of eye above sea level
(non-negative), and geometric horizon dip is added to the predicted body-centre
altitude above the assumed unobstructed sea horizon. Land, inland water, the
exact shoreline boundary and unavailable data do not receive sea-horizon
dip. The summary identifies the classification and
corrections. This is not a sextant sight reduction, for which dip is subtracted
from a measured altitude. Waves and terrestrial refraction are not modelled.
Thus the worksheet corrects predicted sighting altitudes for the observer's
topocentric position and refraction everywhere, and adds sea-horizon dip only
where the shoreline data passes this open-water proximity policy, which cannot
guarantee a clear horizon or navigational safety. It deliberately withholds that dip
near coasts and on land: an entered elevation is not evidence of an unobstructed
sea horizon.
Eclipse contact searches and rise/set calculations retain their existing
geometric/standard-atmosphere conventions, rather than applying today's weather
to future events. The estimates are not intended for precision sight reduction.

Wide worksheet tables scroll within their own keyboard-focusable areas rather
than overflowing the result card. Event contacts show compact times; their full
dates and GMT offsets remain in tooltips and copied worksheet text. On mobile,
events use stacked, labelled fields instead of tightly squeezed columns. At phone
widths (up to 560 pixels), each navigational body has a compact heading with its
symbol, name and visibility indicator, followed by all seven measurements in two
labelled columns. No measurement is dropped or rounded by the browser. The native
table retains its accessible row/column roles and clipboard text; desktop and
tablet layouts continue to use a horizontally scrollable table. Both All and
Visible filters use the same responsive presentation.

In both **All** and **Visible** views, the Sun and planets carry their conventional
astronomical symbols beside their names: ☉ Sun, ☿ Mercury, ♀ Venus, ♂ Mars,
♃ Jupiter, ♄ Saturn, ⛢ Uranus and ♆ Neptune.
Stars have warm pale-gold SVG star shapes sized by apparent visual magnitude: brighter
(lower-magnitude) stars are larger. The native renderer uses the unrounded
magnitude, mapping the radius to `8 − magnitude` SVG units, limited to 3–10
within a fixed-width slot so names remain aligned. This is a schematic scale,
not stellar angular diameter or proportional light flux. Missing or invalid
magnitudes use a neutral radius of 6 and an explicit unavailable tooltip.
Tooltips and accessible labels identify the magnitude used.
All body symbols are native-generated inline SVG geometry, not bitmap images
or font glyphs, so they remain crisp at any zoom. The symbols use gold for the
Sun, purple for Mercury, yellow for Venus, red
for Mars, coral for Jupiter, amber for Saturn, cyan for Uranus and violet for
Neptune; the Moon uses muted blue-grey illumination with a dark grey shadow and
grey outline. Uranus uses the circle-and-upward-arrow symbol.
These inline icons retain their own colours and compact spacing inside the result
card; formula-only SVG recolouring, scaling and bottom margins do not apply to them.
The Moon has an in-memory SVG phase disc calculated from the selected instant's
native phase angle. Its bright limb points towards the Sun, rotated for the
selected latitude, longitude and time with the local zenith upwards. This varies
continuously across both hemispheres and the equator, including tilted crescents;
it is not a fixed northern/southern flip. Its tooltip and accessible label give
the illuminated percentage and orientation. This is a schematic disc, without
lunar terrain, topocentric parallax or atmospheric refraction. At the zenith or
nadir, where horizon-relative orientation is undefined, or if observer data is
missing, it explicitly falls back to celestial north up (east to the left).
The Sun's coordinates remain available for this diagram even when the Sun is
excluded by the visibility filter. Missing phase or coordinate data falls back
to ☾, not a guessed phase. Copied worksheet text retains the ordinary body names.

Solar and lunar eclipse names also have inline SVG previews at the event's
**greatest eclipse** time. Native angular radii and separation determine the
overlap: solar previews distinguish partial, annular and total coverage; lunar
previews show the penumbra in grey and umbra in muted reddish brown. The solar
disc uses the same gold as the Sun's body symbol. Colours
and sharp shadow edges are schematic, not a prediction of atmospheric colour,
brightness or lunar surface detail. Magnitude is not substituted for area coverage.
Solar obscuration measures the covered area of the Sun, not its covered diameter.
Lunar obscuration is explicitly labelled **umbral**: a penumbral eclipse can have
zero umbral coverage and negative umbral magnitude while still showing grey
penumbral shading in its preview. Cell tooltips explain both measurements.
The named-totality search uses `jurisdict_each_town()` and the jurisdiction
module's installed configuration, including database-backed town coordinates and
timezones. Catalogue failures are reported as failures, not as an absence of
totality. A single catalogue pass screens every town against shared, two-minute
Sun/Moon samples over the same twelve-hour window used by local refinement.
An initial 0.1-degree apparent-separation screen is followed by a chord-interpolated
check against the apparent radius difference, with a 0.001-degree allowance.
Only possible totality locations are retained and distance-sorted; there is no first-1,024-towns cut-off. Surviving
candidates undergo the exact local-maximum calculation and a shoreline land
check before becoming actionable. The approximately 17 KiB screening grid is
released after each event; rejected towns are not retained. This remains a
sampled named-location search, not a guarantee of the nearest point on all land.
The existing 20-second worker timeout and asynchronous request ownership remain.
The preview is rotated for the selected observer at the event time, with the
local zenith upwards, including hemisphere, longitude and time-dependent tilt.
Solar geometry is topocentric; lunar shadow sizes use the engine's geocentric
convention, with the shadow direction projected into the observer's local view.
Undefined orientations are explicitly labelled; missing geometry omits the
preview rather than inventing a shape. Changing to a nearest-totality location
requires a new evaluation, just as the contact times do.
The nearest-totality **Use** action supplies the destination's greatest-eclipse
date and time in GMT, matching the worksheet inputs. Its label and event contact
times remain local civil time, and the destination's zone remains selected for
display. A non-zero zone must not shift the observation away from totality.

The captured request is for London at `2026-11-12 19:27:23` GMT, at an observer
elevation of 25 metres. The globe and observer controls appear beside the
navigational-body table, including bodies below the horizon. The summary identifies
London as land, so sea-horizon dip is excluded. This capture uses the labelled
seasonal temperature and standard-atmosphere pressure estimates because WeatherAPI
is disabled in the capture session. A configured WeatherAPI response instead shows
both the estimated observer pressure used for refraction and the supplied sea-level
pressure. Weather values may vary when the request is repeated.

[![Full-page MARS Lab Almanac showing the London observer globe, land classification, weather inputs, corrected body altitudes and upcoming events](images/mars-lab/almanac.png?v=20261122-uk-labels)](images/mars-lab/almanac.png?v=20261122-uk-labels)

### Almanac history

Select **History** to browse saved locations. Each entry shows its town and country
names, flag, date and GMT time; **Current** identifies the open worksheet. Drag a
row's grip to reorder it, select its location to open the worksheet, or use
**Earlier**, **Later** and **Remove**.

[![Complete desktop MARS Lab Almanac History viewport in Earth, showing loaded location flags, the current worksheet and drag handles](images/mars-lab/almanac-history.png?v=20261122-uk-labels)](images/mars-lab/almanac-history.png?v=20261122-uk-labels)

This uncropped viewport capture shows completed worksheets for several locations,
with every flag loaded. The dialog and its backdrop belong to the same settled
browser frame. Open the image to inspect it at its original resolution.

On a phone, the editor fills the available screen and keeps the entry list
scrollable directly beneath its heading, omitting the introduction and help section.
These captures show the complete portrait and landscape
viewports, without cropping:

[![Phone portrait History with flags, place names and grouped touch controls](images/mars-lab/history-mobile.png?v=20261122-uk-labels)](images/mars-lab/history-mobile.png?v=20261122-uk-labels)

[![Phone landscape History with entry actions alongside the place names](images/mars-lab/history-mobile-landscape.png?v=20261122-uk-labels)](images/mars-lab/history-mobile-landscape.png?v=20261122-uk-labels)

## Mobile and private remote access

The access card is available on desktop and hidden in the mobile layout (viewports
up to 900 pixels wide), including its URL, QR code and copy button.

When MARS Lab listens on a wildcard address (as the desktop launcher does), its **Mobile** control
shows the best private access route currently available:

- with Tailscale active, the QR code contains the private Tailscale URL;
- otherwise, it contains a local Wi-Fi URL when one is available;
- when neither route is reachable, no mobile URL is advertised.

For access away from the local network, connect both the MARS computer and the
mobile device to the same Tailscale network, start MARS Lab, open **Mobile** and
scan the displayed code. MARS Lab recognises an existing private Tailscale Serve
configuration; it does not change Tailscale settings or enable public Funnel access. A phone
that is not connected to the same Tailscale network cannot use the private QR
code.

The card prefers a verified HTTPS Serve proxy even when the desktop page was
opened through localhost or a LAN address. Discovery reads the daemon's local
Unix-socket HTTP API through marslib; it does not start the Tailscale command-line
programme or relax the Lab's memory limits. The exact online node name, proxy
port and disabled Funnel configuration are checked before advertising the URL
or accepting its Host header. Browser page errors use readable text rather than
a binary API response that a phone might download as a document.

## Troubleshooting

- **No rendered mathematics:** install `texlive-latex-base` and `dvisvgm`, then
  restart the Lab. The renderer accepts native mathematical spacing, including
  `\mkern`, but rejects file access and macro-definition commands. If a native
  result reports an unsupported command, rebuild and restart the Lab to ensure
  its renderer matches the library's current output.
- **A helper is missing:** run `make release` and restart the Lab from the
  repository root.
- **A mobile QR code is absent or unreachable:** confirm that MARS Lab is using
  the wildcard host, then check that the phone is on the same Wi-Fi network or
  Tailscale network as the computer.
- **A result is too wide:** use the result card's zoom controls. Long rendered
  mathematics is broken over lines where possible and continues vertically.
  Lines that still exceed the card width have a horizontal scrollbar, including
  in expanded cards.
- **A previous result is still visible:** evaluate the new input or use
  **Clear**. **Back** and **Forward** navigate the Lab's own workspace history.

<style data-mars-formula-preview>
/* Formula placement belongs to the preview container, not to the alignment
 * of columns inside a TeX array. Apply this to every Markdown guide. */
body .katex-display {
    margin: 1em 0;
    padding-left: 1em;
    text-align: left;
    overflow-x: auto;
    overflow-y: hidden;
}

body .katex-display > .katex {
    text-align: left;
    white-space: nowrap;
}

/* Standalone inline formulae already contain their small TeX indentation.
 * Do not add padding here or prevent ordinary prose from wrapping. */
body p:has(> .katex) {
    text-align: left;
}
</style>

## Random sampling

Enter `rand()` or `random()` in Expression mode and press **Evaluate** to draw a real number in `[0, 1)`
at the precision selected in the Lab. Every evaluation of that source draws again. The native result supplies
one sampled value to the result cards; rendering or copying a card does not draw another value.

| Input | Result |
| --- | --- |
| `rand()` | A real sample in `[0, 1)` at the selected precision. |
| `random()` | The same distribution, using the alias. |
| `{x+x \| x=rand()}` | Twice one stored sample, in `[0, 2)`. |
| `(rand(),random();rand(),rand())` in Matrix mode | A matrix with four independent samples. |
| `output(rand()).` in a Function programme | A fresh sample printed whenever the programme runs. |

The Function card keeps `rand()` calls, including calls inside arithmetic and binding initialisers. Its **Run**
button therefore draws fresh values. The other cards keep the current evaluated sample; merely rendering,
copying or expanding a card does not draw again. A shared binding is initialised once per function run, whereas
separate calls request independent draws.
Random calls take no arguments. They are sampled while constructing the native expression; a call inside a
finite sum is one constant draw rather than a separate draw for each term. See
[expression random sampling](expression.md#random-sampling) for the native rules and runnable C example.
