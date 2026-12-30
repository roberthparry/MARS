# `globe_t`

The opaque geographic controller in `include/globe-t.h` owns the shoreline,
country and river readers behind a single public interface. Implementations live
under `src/globe`; there are no separate public shoreline or river headers or guides.
SVG and WebGL rendering remain application responsibilities.

## Photographic textures

`globe.db` stores the photographic PNG layers alongside the geographic data.
The offline source package is `packaging/globe-db/textures/`; its manifest records
dimensions, byte counts, SHA-256 digests and NASA source attribution.
Fresh installations include the 74 overview and original NASA images, 1,152 full-resolution NASA tiles
and 5,358 regional Sentinel-2 photographs.
Managed database revision 16 installs the expanded coastal PNG catalogue and its complete manifest
to existing installations through `make update-mars-db` or `make release`,
preserving coastline, country, regional and river layers. Import validates every
image before committing; a missing or damaged image rolls back the replacement.
The `globe_texture_manifest` table retains the complete original JSON in its `json`
column (row `id=1`), including regional names, processing notes, gap-fill sources
and any additional provenance fields. Indexed texture and regional tables support
runtime lookups without repeatedly parsing that document. The snapshot is replaced
in the same transaction as the images, so its metadata describes the installed set.
Release preparation also compares this snapshot with the prepared manifest. A changed catalogue is imported
even when the managed-data revision is unchanged; matching PNG rows remain in place. This allows a separately
completed imagery batch to be installed by the next `make release` without rebuilding geographic layers.

`globe_texture_metadata(globe, level, column, row, &info)` reads an indexed record
without loading PNG bytes. Level 0 is the 2048 × 1024 overview; level 1 is the
8192 × 4096 detail image. Both use column and row zero. Level 2 contains a 12 × 6
grid of 1800 × 1800 tiles, indexed west to east and north to south from zero.
Level 3 contains regional 1800 × 1800 or 3600 × 3600 photographs, addressed by slot 0–16383 and row zero.
Level 4 contains the optional 48 × 24 full-resolution NASA grid, with 1800-square tiles covering 7.5 degrees
on each axis. Its source mosaic is 86400 × 43200 pixels, nominally 500 metres per pixel. Addresses run from
column 0–47 west to east and row 0–23 north to south. Older databases without this grid return false;
applications can retain level 2. The `global_detail` manifest entry records the layout and all eight source
GeoTIFF URLs and SHA-256 digests. Level 4 uses the existing encoded-image bounds and decoded-image cache budgets.
`globe_texture_regions` enumerates intersecting slots and their geographic bounds through
a `globe_texture_region_fn` callback without loading their PNGs. Older stores without
the optional catalogue return an empty enumeration. New imports use an R-tree spatial index
and the `GLOBE_TEXTURE_REGION_LIMIT` bound of 16384 slots. Serialised manifests are limited
to `GLOBE_TEXTURE_MANIFEST_LIMIT` (16 MiB); their image bytes remain separate. Older unindexed catalogues retain
their 64-slot bound. Results place larger photographs first, allowing finer photographs
to overlay them. Catalogue capacity does not increase decoded-image cache budgets.
Missing data or invalid addresses return false and clear the output structure.

The prepared catalogue covers the UK, Ireland, Denmark, Netherlands, Italy, Corsica,
Sardinia, Capri, Greece including its mainland and islands, mainland Portugal, Azores, Madeira, Spain, Canaries,
Falklands, Ascension, Isle of Man, Jersey, Guernsey, coastal Svalbard and Cape Peninsula.
The completed expansion adds mainland France, New Zealand and its offshore islands,
Finland including Åland, Sweden, Norway, Iceland, and selected Australian areas: Brisbane,
Sydney, Melbourne, Perth, Mooloolaba, Maroochydore, Canberra, Cairns, Alice Springs and Gold Coast.
Further coverage includes Cyprus, the Nile Delta up to the Mediterranean coast,
the Suez Canal and selected stretches of the Nile Valley south of Cairo.
The regional PNG package occupies about 36.6 GiB after coastline trimming. The full-resolution NASA grid
adds 2,199,613,908 bytes (about 2.05 GiB); its temporary source GeoTIFF downloads are removed after verification.
France, New Zealand, Finland, Sweden, Norway, Iceland, the Australian areas, Spain and Svalbard use
1800-square tiles; earlier regional coverage generally uses 3600-square tiles. These dimensions describe individual images,
not an allocation of the whole catalogue: indexed queries select only the visible
coverage and existing decoded-image and GPU cache limits still apply.
The source observations are fixed 2025 quarterly mosaics, with transparent remaining
gaps retaining underlying imagery. This is reference imagery, not live satellite data.


Welsh coverage spans 5.51–2.61° W and 51.24–53.493333° N, including Anglesey and the
coastal islands. A 3600-square overview and 42 overlapping 3600-square detail tiles
use July–September 2025 Copernicus Sentinel-2 observations, filling missing pixels
from April–June 2025. The source resolution is 10 metres; reprojection to WGS84 gives
approximately 9–10 metre detail pixels. The original Cambrian Mountains patch is retained.
The manifest records sources, processing, bounds and attribution. Regenerating the original NASA
manifest preserves both the full-resolution global grid and the regional catalogue. Regional PNGs may be 1800 or 3600 pixels square.
Both RGB and RGBA PNGs are accepted; transparent missing observations retain the underlying image.
Browser PNG reads use bounded encoded-byte buffers before decoding, avoiding
temporary-file-backed response Blobs. The decoded photographs and completed GPU
pixels retain their existing cache limits.
The optional native `tools/mars_lab/satellite_catalogue.c` preparation tool combines
labelled rendering plans with a base texture package. It checks slot continuity,
bounds, observation counts, PNG dimensions, chunk CRCs and SHA-256 digests before
publishing a new manifest. It uses immutable hard links where possible and copies
between filesystems. Assembly needs no GDAL and makes no database changes. Rendering
with `satellite_tiles.c` still requires the optional GDAL development environment.
`make release` installs this prepared package through the normal managed update;
ordinary builds and runtime need neither tool nor a network imagery download.

For surface windows at most 30 degrees across, Lab composites regional overviews
over NASA imagery off-thread; windows at most one degree across also receive detail tiles.
Plans contain at most 68 photographs, with broad coverage first. Native code chooses
smaller decoded images when the display cannot use their full resolution.
Four-per-cent tile overlaps cover the two-per-cent edge feathers, avoiding gaps between
adjacent photographs. Existing water colours and river cut-outs remain in use. These are
historical photographs, not live imagery; areas outside the coverage retain NASA detail.

Regional PNGs are trimmed to the packaged coastline using transparency. Their
rectangular geographic bounds and pixel spacing stay unchanged; offshore colour and
alpha are cleared, while inland lakes, islands and missing observations are preserved.
Two-by-two coverage samples antialias the coast. The global NASA ocean photographs
remain intact beneath the regional land imagery. Clearing hidden colour as well as
alpha improves PNG compression; decoded texture dimensions and GPU memory do not shrink.
`globe_coastline_window(globe, bounds, &may_cross)` supplies a conservative indexed
outer-coastline check without loading polygon coordinates. A successful false result
proves that the window contains no coastline crossing; a separate point classification
can then identify its uniform land or sea footprint. True includes bounding-box false
positives, and failures leave the result true. Bounds must form a finite increasing
window within −180° to 180° longitude and −90° to 90° latitude; split date-line windows.
Inland lake boundaries are excluded from this outer-coastline predicate.

The optional native `satellite_coastmask` preparation executable takes a source texture
directory, an existing shoreline database and a separate output directory. Build its
explicit target under `tools/mars_lab/build/release/` with the GDAL development files;
`LAB_GDAL_CFLAGS` and `LAB_GDAL_LIBS` select a non-system development installation.
Ordinary builds and runtime gain no GDAL dependency. The tool reuses unchanged inland
photographs, retains attribution and global imagery, verifies source digests and records
restartable per-image checkpoints. A known source observation count avoids decoding
wholly inland or offshore images. Coastline geometry is indexed and retained once;
raster working buffers stay below 256 MiB. An 8 GiB free-space reserve stops safely.
Only the completed package receives a new manifest; publication and database installation
remain separate operations. Changed asset digests invalidate browser imagery after installation.

`globe_texture_png(globe, level, column, row, &info)` returns an owned byte array,
or `NULL` if the record has changed or its payload fails validation. Release the
array with `array_destroy`. Reads work with plaintext and encrypted databases;
they neither decode images nor preload the full texture set. Encoded payloads are bounded
to 128 MiB for global detail, 64 MiB for regional images and 16 MiB otherwise. Applications remain
responsible for progressive loading and image decoding.

The Lab retains its image URLs and loads the overview before requesting more
detail. Private browser caching uses the content digest as an ETag: an unchanged
image receives a bodyless 304 response after revalidation. Unavailable or corrupt
images return an error; there is no filesystem fallback.

With an installed texture layer:

```c
#include <stdio.h>

#include "format-t.h"
#include "array-t.h"
#include "globe-t.h"

int main(void)
{
    globe_t *globe = globe_open_configured(NULL);
    globe_texture_info_t info;
    if (!globe_texture_metadata(globe, 0, 0, 0, &info)) {
        globe_close(globe);
        return 1;
    }
    array_t *png = globe_texture_png(globe, 0, 0, 0, &info);
    if (!png) {
        globe_close(globe);
        return 1;
    }
    fmt_print("{width} x {x}; {size} bytes\n", FMT(width, info.width), FMT(x, info.height), FMT(size, array_size(png)));
    array_destroy(png);
    globe_close(globe);
    return 0;
}
```

Output:

```text
2048 x 1024; 2623195 bytes
```

### Prepared photographic source blocks

The recording from 5 November 2026 exposes a limitation in the current photographic
pipeline: it discovers large overlapping source photographs, decodes and resizes
them, then assembles fixed geographic cells in the browser. Fast source lookup
does not make that work small. A narrow crop can still require an entire
3600-square PNG, and new camera positions repeat preparation before complete
coverage becomes visible. Increasing a decoded-image cache helps some revisits,
but does not replace a display-oriented storage layout.

Read-only native measurements of the installed catalogue confirm that SQLite uses
the regional R-tree, followed by primary-key metadata lookups. Average warm
discovery and metadata times over 100 iterations were 1.56 ms for Abruzzo,
0.63 ms for Naples, 8.56 ms for the larger Spanish window, 1.31 ms around Richmond
and 1.05 ms around Hawick. These are source-discovery measurements, not complete
frame timings. The first Spanish lookup took 92 ms; it still does not account for
the multi-second rendering delays in the recording.

The replacement uses a **precomputed source-block pyramid**. Preparation
does the large-image work once; camera movement requests small, directly indexed
blocks at the resolution that the display can use. It retains the source's
geographic mapping and finest pixels, rather than vectorising the photographs or
inventing sharper detail.

- Divide each source into 512-square cores with a one-pixel gutter on every side.
  The encoded blocks are 514 square, including the gutters. Edge blocks retain
  their actual core extents; padded pixels do not extend geographic coverage.
- Prepare lower-resolution tiers offline, with alpha-aware filtering and gutters
  taken from the same tier. Keep the original source resolution as the finest tier.
  A 3600-square source can supply tiers 3600, 2048, 1024, 512, 256, 128 and 64.
- Identify a block by source content digest, tier, row and column. A compact
  metadata table has this tuple as its primary key, independently of the PNG BLOB
  table. Metadata remains cheap to search and duplicate payloads can share a digest.
  The spatial index selects relevant source coverage; it does not search individual
  pixels or decoded images. Changing unrelated river or jurisdiction data must not
  invalidate immutable image blocks.
- Let native code and WASM own tier selection, visible-block addresses, request
  priority, cache admission and resource lifetime. Browser code performs the
  asynchronous HTTP, storage and WebGL operations. The shared [image module](image.md)
  supplies tier selection, crop/gutter mappings, alpha coverage and prepared-block
  PNG decoding in C/WASM. The worker paints only the
  addressed small blocks into a 512-square display cell; it never reconstructs or
  decodes the original large photograph when a prepared pyramid is available.
- Retain a drawable parent until usable children cover its pixels. Keep displayed
  detail when zooming out, prioritise missing visible coverage before offscreen
  refinement, and cancel only work that has become irrelevant. An existing block
  must not disappear merely because another resolution has been requested.
- Keep bounded native dictionaries for decoded and GPU resources. Persist reusable
  raw blocks asynchronously. Actual observation alpha distinguishes uncovered
  pixels from water and from a completed transparent block; rectangular source
  bounds alone cannot establish complete photographic coverage.

A separate native experiment prepared UK source 201, covering the Richmond area,
into a disposable plaintext SQLite database. All 88 encoded blocks were decoded
again and compared with their prepared pixels. An independent check compared all
16,908,544 finest-level block pixels, including gutters and edge padding, with the
original photograph. The database passed its integrity
check, and its block queries used the tuple primary key and indexed payload digest.
The installed globe and original photograph were unchanged.

In an isolated Firefox/WebGL comparison using the existing native source planner:

| View of the same source | Full photograph | Prepared block | Full-image bytes | Block bytes |
| --- | ---: | ---: | ---: | ---: |
| Overview | 760 ms | 238 ms | 21,701,755 | 538,032 |
| Close crop | 726 ms | 34 ms | 21,701,755 | 440,949 |

These times include local fetch, decode and GPU display for one source, not a
complete globe scene. Five subsequent small pans within the resident fine block
took 1–4 ms and needed no downloads. Sampled GPU colours differed by at most one
channel value; the independently checked finest block pixels were lossless.
The coarser prototype tiers use area filtering, so their pixels need not match
the current browser's high-quality resize filter exactly.

The prepared PNG payloads totalled 32,181,669 bytes, about 48% more than this
source image. This single-source result is not an estimate for the whole catalogue;
transparent blocks, source dimensions and compression affect the final size.
Preparation must be resumable by source digest, report verified blocks completed
out of the total, and publish atomically. Installing a small change must not rebuild
all photographic data, and expensive preparation must not run during interaction.

The production interface is `globe_texture_pyramid_build`, with a synchronous
producer callback supplying owned PNG byte arrays. The writer consumes each array,
validates dimensions, chunk CRCs and content digests, and publishes a completion
marker only after every tier succeeds. A failed source rolls back. Repeating a
complete source does not invoke the producer. `globe_texture_pyramid_import`
streams prepared sources into another database with the same per-source atomicity;
an interruption retains earlier completed sources.

`globe_texture_metadata` reports whether its source has a complete pyramid.
`globe_texture_block` reads one source digest/tier/row/column tuple and returns an
owned, checksum-verified PNG byte array, released with `array_destroy`.
`globe_texture_identity` returns an owned catalogue identity, released with
`string_free`. This identity follows the source manifest rather than database file
timestamps, so adding blocks or updating rivers does not expire photographic cells.

The optional native `texture_pyramid` utility prepares packaged images under
the configured texture directory's `pyramid` subdirectory, one SQLite shard per
source digest. It retains the original PNGs. Its command-line arguments are the
texture directory, an optional relative image name or `all`, and an optional
existing plaintext globe path for immediate incremental installation. `--notify`
adds desktop reports at fifteen-minute intervals and completion. Each optional notification has a five-second
deadline; an unavailable notification service does not fail image preparation. The image module
supplies PNG decoding, resizing and encoding; this tool requires no GDAL installation.
Geographic source selection and SQLite block storage remain in globe.
The `--plan plan.json` selector prepares only the regional slots named by a
satellite rendering plan. This allows a new batch to gain prepared blocks without
recreating disposable shards whose contents are already installed for older imagery.

`make prepare-globe-blocks` prepares the packaged catalogue. Existing complete
shards are reused. These generated SQLite shards are local preparation data and
are excluded from Git. On another machine, run `make prepare-globe-blocks` before
`make release` to prepare and import them from the versioned PNG sources.
`make release`, database updates and fresh globe installation
import available matching shards without rewriting original photographs. Missing
optional shards keep the original loading path available during conversion.
Checking progress counts sources checked and reports how many are already installed,
unavailable locally or awaiting import. Completed sources are checked through their
content-addressed completion markers without reopening preparation files or rewriting
blocks. If nothing needs importing, release reports `Photographic source blocks: up to date;
nothing to import.` An installation bar appears only for available missing sources and
counts sources imported; each completed source commits independently.
Prepared sources use the directly indexed `/earth-block` route,
immutable HTTP caching and native-selected addresses; the worker decodes at most
two small blocks concurrently. Its decoded and persistent raw caches use the same
content addresses. Wider empty views request drawable overview coverage before
fine cells, while close views request useful detail immediately.

## Regional flag coverage

`globe_import_regions(db, source)` transactionally imports a bounded GeoJSON
FeatureCollection into independent `region_name`, `region_chunk` and integer
R-tree tables. Features require Polygon/MultiPolygon geometry, closed rings and
a local display identifier in `properties.code`. Limits are 16 MiB, 1,023 features
and one million vertices. Invalid replacement data rolls back without affecting
the previous layer. Country, coastline, river and town tables are untouched.

`globe_region_code_at(globe, latitude, longitude)` returns an owned display code
or `NULL` for absent data, invalid coordinates, ambiguous overlaps or points
within one microdegree of an edge. Release results with `string_free`.
This is an indexed display lookup, not a jurisdiction or time-zone lookup.
Reopen a controller after replacing its data. Existing country APIs are unchanged.

The offline `packaging/globe-db/flag_regions.geojson` package covers Cornwall;
historical Brittany (including Loire-Atlantique); Catalonia, Valencia, Balearics;
Northern Catalonia excluding the 28 Occitan Fenouillèdes communes; Corsica;
Sardinia; Spanish Basque Country and Navarre; the French Pays Basque outline;
Dutch Fryslân; East Frisia (Aurich, Leer, Wittmund, Emden); North Frisia
(Nordfriesland district and islands, plus Helgoland); Saterland; Sorbian Lusatia;
Kashubia in northern Poland; Finland's Sámi homeland; and selected Kazakh cultural
areas in Mongolia; and Northern Cyprus's mapped control area.
It does not assign all of Lower Saxony,
Schleswig-Holstein or Pyrénées-Atlantiques to those cultural areas. Other disputed
or wider historical extensions are not inferred.

These are explicit display conventions, not definitive cultural boundaries.
Generalised source coastlines can omit very small coastal places. The French
Basque authority outline and administrative district/commune polygons provide
reviewable proxies; nearby unrecognised places retain their ordinary flag.

Kashubia uses the broader ethnic and historical coverage described by Jan Mordawski
in *Polska dydaktyka geografii* (2008), pp. 181–182, represented by selected PRG
municipal polygons. Included are the Bytów, Chojnice, Kartuzy, Kościerzyna, Lębork,
Puck, Słupsk and Wejherowo districts; Gdańsk, Gdynia, Sopot and Słupsk cities;
and the Człuchów, Koczała, Przechlewo, Rzeczenica, Kolbudy and Przywidz municipalities.
Whole municipalities are a display approximation: in particular, the southern
Chojnice/Czersk fringe extends beyond the study's partial-municipality boundary.
Tczew, Starogard Gdański, Malbork, Pruszcz Gdański and the rest of Poland keep their
ordinary flag. The regional code is `PL-KAS`; geographic jurisdiction stays `PL`.

Finland's Sámi homeland uses the Finnish Environment Institute's official outline:
Enontekiö, Inari and Utsjoki, plus the Lappi reindeer-herding district in northern
Sodankylä, including Vuotso. The rest of Finnish Lapland keeps Finland's ordinary
flag. The display code is `FI-SAP`; geographic jurisdiction stays `FI`. This layer
does not extend the Finnish coverage into Norway, Sweden or Russia.

German coverage retains separate East and North Frisian artwork (`DE-OFR` and
`DE-NFR`). Helgoland uses the North Frisian flag, reflecting its participation in
the Friesenrat's northern section. Saterland (`DE-SAT`) uses its own municipal
flag. These two additions use BKG municipal outlines, selected by municipality
codes `01056025` and `03453013`; neighbouring mainland municipalities are excluded.

Sorbian coverage (`DE-SOR`) follows the settlement polygons published by
Brandenburg's LGB and Landkreis Bautzen, covering Lower and Upper Lusatia
respectively. The Brandenburg source reports an update date of 2 July 2026;
the Saxon source is the dedicated `L356` settlement layer. These are cultural
display boundaries, not a determination of current statutory minority rights.
The whole of Brandenburg, Saxony, Bautzen district or Görlitz district is not
assigned the Sorbian flag. All German regions retain jurisdiction `DE`.

Mongolia's Kazakh cultural coverage (`MN-KAZ`) includes Bayan-Ölgii aimag and
the Khovd, Buyant and Jargalant (Khovd city) soums of Khovd aimag, plus Nalaikh
district. These administrative outlines are display proxies for established
Kazakh communities, not claims that every resident is Kazakh. Other Khovd soums
and central Ulaanbaatar retain Mongolia's ordinary flag. Bayan-Ölgii uses Natural
Earth admin-1; the four additional districts use pinned geoBoundaries identifiers
to avoid selecting identically named districts elsewhere. Jurisdiction remains `MN`.

Northern Cyprus (`CY-NCY`) uses the Natural Earth admin-0 `CYN` multipolygon,
including its western exclave. Separate UN buffer-zone and British-base features
are excluded. The country identifier for the northern control area is `CY`; its
distinct regional flag is display metadata. Southern Cyprus retains its ordinary
country flag. These generalised boundaries are suitable for globe display, rather
than property-level decisions beside the Green Line.

`tools/mars_config/region_extract.c` prepares the package from twelve offline
GeoJSON inputs (Natural Earth admin-1, German districts, French Basque outline,
department 66 communes, French departments, Polish PRG municipalities and the
Finnish Sámi homeland, Frisian municipalities, Brandenburg Sorbian settlement
and Saxon Sorbian settlement, Mongolian districts, Natural Earth admin-0 map units),
followed by the output path.
It uses native MARS JSON
and file APIs, retains selected source coordinates and requires no Python or
runtime downloads. `make update-mars-db` applies the independent geometry and
artwork migrations, preserving installed coastline and river data. Fresh globe
and jurisdiction installations include their respective parts.
Sources, licences and attribution are in [third-party notices](../THIRD_PARTY_NOTICES.md#regional-flag-artwork-and-coverage).

Package SHA-256: `e980cf8bc5403ca93a6c3dcf88e0f5abb54445e004a5903a952ae691d6366269`.
Preparation input SHA-256 values, in argument order:

| Input | SHA-256 |
| --- | --- |
| Natural Earth admin-1 | `22d0e3ad85eb3e27f17cabf8ba2d50e554fbc27a87796ff891d958185da62fb5` |
| German districts | `bd81935bfad67f377bda3edfd2972e48df76df7dbd200dff1b1e107ab4e07ce0` |
| French Basque outline | `825adbd166ac5ecaf9d2f472666026c14d594d051e90f809d34f5f01125fcb46` |
| Department 66 communes | `6d5dcdb4c63b5e8ae2b13e1cf80a3d85da97836e1fdb736359065e2211189a96` |
| French departments | `6f551c26ebe6a02ebbab47ca4309b03a8a6c5b24d454713a00d921210c105279` |
| Polish PRG municipalities | `538228ba332e67a8b4af2aefde1ca6ec72407be1415eb16c481ba41d4ae5f427` |
| Finnish Sámi homeland | `aed46490051b08388c73c052a30a20c250a42d8b68bbf26fc069724ddb075ce7` |
| Frisian municipalities | `18c1a0b06a04cde0d83765e6281ed3a68bc3f6de8d53e74711d1f97fcd6232a2` |
| Brandenburg Sorbian settlement | `80e4a443182d34d5bc6d559b2acb92eab81f33b0e0636c947da7c56fca7baa5f` |
| Saxon Sorbian settlement | `1d433333b9bd9419b0096ebafa938af7871b62bea4b4d77fde30048c8450d2bb` |
| Mongolian districts | `dc4ffaa394bfd6a5d278bea15d8c302cbce38d8650b8b4859862bacb1f63a91f` |
| Natural Earth admin-0 map units | `57da82be755f4afccd8f3b14251bb2752f5df1395f47d2d86f817470c4a48862` |

## Named inland waters

`globe_water_name_at` returns an owned geographic name independently of country
identification. It currently recognises the Caspian Sea. Indexed ray intersections
check that the selected point and a known reference point occupy the same shoreline
polygon; a rectangular region is only an early rejection optimisation. Land,
islands, nearby separate lakes and the coastal uncertainty band are excluded.
Invalid input, unrecognised water and unavailable or corrupt geometry return
`NULL`. Release a returned name with `string_free`.

The lookup reads the installed shoreline data without a database migration or
network request. It is not a complete gazetteer and does not assign nationality,
maritime jurisdiction or navigation rights. Surface classification remains
independent: recognising a water body's name does not change its inland-water
classification.

On a custom globe selection, the Lab suggests longitude-based nautical time only
for inland water with no identified geographic jurisdiction, and only when the
country-boundary layer is available. Ocean points, land, coastal uncertainty and
inland water belonging to an identified jurisdiction keep their existing zone.
The zone control and summary identify its value as a UTC offset: positive east,
negative west, the opposite sign from a traditional nautical *zone description*.
Defaults use 15-degree bands, with half-band ties rounded away from Greenwich;
the two representations of the date line retain offsets of +12 and -12.
This is not a civil-time or daylight-saving lookup. The editable value persists
through evaluation and relaunch; a new selection may offer a new default, but a
pending geographic reply never overwrites a zone edited while that reply was in
flight. Cached geographic replies retain their suggestion without another lookup.
The band convention is described in [NGA Bowditch, volume 2, table 26](https://msi.nga.mil/api/publications/download?key=16693975%2FSFH00000%2FBowditch_Vol_2_LoRes_2019.pdf);
the control uses UTC-offset signs rather than that table's zone-description signs.

With a configured globe database whose shoreline includes the Caspian Sea:

```c
#include <stdio.h>

#include "format-t.h"
#include "globe-t.h"
#include "string-t.h"

int main(void)
{
    globe_t *globe = globe_open_configured(NULL);
    string_t *name = globe_water_name_at(globe, 41, 51);
    fmt_print("{c_str}\n", FMT(c_str, name ? string_c_str(name) : "Unnamed water"));
    int status = name ? 0 : 1;
    string_free(name);
    globe_close(globe);
    return status;
}
```

Output:

```text
Caspian Sea
```

## Live SVG shoreline display

MARS Lab's map surface uses filled SVG paths, not a shoreline image uploaded to
a WebGL texture. The native calendar endpoint selects and clips installed shoreline
polygons into geographic patches no larger than thirty degrees, preserving land,
lake and island nesting. WebAssembly owns these polygons in `array_t` storage,
projects them with the globe camera, clips the hidden hemisphere and constructs
the displayed SVG. JavaScript only requests geometry and inserts the native output.
The cache is a serially dispatched singleton; replacement is atomic and rejected
input leaves the previous geometry intact.

Cold regional reads intersect opposing spatial ray selections before decoding
complete rings, retaining enclosing land while excluding distant rings on either
side. A bounded 64 KiB page buffer reuses compressed database pages across their
coordinate chunks. Thirty-degree transport patches avoid repeatedly reading the
same continental rings for unnecessarily small cells; the WASM projector still
subdivides edges before horizon clipping.

A file-backed regional reader retains one padded local window of exact clipped
coordinates, bounded to 524,288 events (approximately 16 MiB). Nearby requests
inside it re-clip that bounded stream at their own display tolerance, avoiding
repeated continental reads without retaining a coarse zoom's simplification.
File and WAL identity changes invalidate it; anonymous databases do not share
this cache. Oversized windows fall back to streamed selection. Cold loads still
pay the database-selection and decoding cost; cached timing is not cold timing.

`globe_reader_new`, `globe_reader_get` and `globe_reader_free` provide an explicitly
owned, lazy configured session. `get` borrows a controller, reusing its configured
connection while the resolved path/key and database/WAL metadata are unchanged.
Missing files, changed keys or changed metadata discard the old connection before
attempting a replacement. The borrowed controller expires on the next `get` or
`free`; callers must serialise access and create sessions after forking. The Lab's
single geometry service owns one such session and closes it on service exit.
Configured connections use an on-demand 8 MiB main database-page cache and a
512 KiB temporary-table allowance. This permits reuse of spatial-index and image-block
pages between requests. These SQLite allowances apply per connection, are separate
from decoded imagery and GPU caches, and are released when the connection closes.
Callers supplying their own connections retain their chosen cache settings.

`globe_reader_identity()` refreshes a session and returns an owned, opaque fingerprint
of its resolved database path and database/WAL metadata, or `NULL` if unavailable.
It exposes neither paths nor keys and does not read the whole database or require image payloads. It is a cache
generation identifier, not a content checksum; compare identities before and after
preparing derived imagery. Release the returned string with `string_free()`.

With a configured, readable globe database:

```c
#include <stdio.h>
#include <stdlib.h>

#include "format-t.h"
#include "globe-t.h"
#include "string-t.h"

int main(void)
{
    globe_reader_t *reader = globe_reader_new();
    string_t *identity = globe_reader_identity(reader);
    fmt_print("Cache identity available: {cache_identity_available}\n",
        FMT(cache_identity_available, identity ? "yes" : "no"));
    int status = identity ? EXIT_SUCCESS : EXIT_FAILURE;
    string_free(identity);
    globe_reader_free(reader);
    return status;
}
```

Output:

```text
Cache identity available: yes
```

Closed display rings reduced to one or two vertices by simplification are discarded
without rejecting the remaining coastline. Unclosed rings, invalid coordinates and
invalid nesting levels still reject the replacement atomically. This distinction
prevents tiny collapsed islands from forcing a whole regional view back to enlarged
photographic imagery.

Transport is bounded to 500,000 events and the 8 MiB Protobuf envelope budget,
and generated SVG to 32 MiB. Live coordinates are packed binary64, not decimal
text; the native projector validates the byte records before accepting them.
The drawing worker receives its HTTP response through bounded WASM-owned storage
and decodes Protobuf directly into native geometry admission. JavaScript provides
browser Fetch and the unavoidable chunk copy, not coordinate parsing or a relay
through the main page. Retained geometry remains projectable during the download;
failed, cancelled and stale replacements cannot publish a partial response.
Display simplification follows the requested geographic extent; it does not change
the installed data or improve its source accuracy. Photographic wide views remain
raster imagery, and gridlines and rivers remain WebGL overlays. While requested
vector data is unavailable, the last rendered view is held with selection paused;
the client does not substitute photographic ice or render missing coverage as sea.
Gridlines default to off and change only through the user's toggle.

Views centred at or beyond 60 degrees latitude use vectors at every zoom. Native
SVG gradients fade Antarctic land colour between 55 and 80 degrees of absolute
latitude, independently of zoom. The earlier decorative screen-sized floes have
been removed: they were not geographically anchored ice coverage. This display
represents the installed land/ice-front geometry, not current offshore sea ice.
The photographic composite is not used to infer ice extent. The imagery and
installed geographic database remain unchanged.

## Allocation-free quaternion rotations

`quaternion-t.h` provides caller-owned `quaternion_t` values: four binary64
coefficients in `[x,y,z,w]` order. It requires no allocation, global state or
JavaScript arithmetic. The same `src/quaternion` implementation builds natively
and into the Lab's WASM module, replacing its private quaternion algebra,
matrix conversion and spherical interpolation. Camera-specific screen mapping
and persistence remain application responsibilities.

`quaternion_identity`, `quaternion_normalise` and `quaternion_is_unit` initialise,
normalise and validate values. `quaternion_multiply` is the unnormalised Hamilton
product; `quaternion_conjugate` and `quaternion_inverse` retain general algebraic
semantics. `quaternion_axis_angle` and `quaternion_from_vectors` construct unit
rotations. `quaternion_matrix3` produces a row-major matrix for column vectors,
`quaternion_rotate` applies it, and `quaternion_slerp` interpolates along the
shortest rotation arc. Angles are radians; multiplication applies the right
rotation first. Directions of exactly opposite vectors use a deterministic
perpendicular axis. Interpolation accepts only fractions from zero to one.

Inputs may overlap output storage of the documented extent. Boolean operations
reject NULL, invalid inputs and non-finite results without changing the output.
Zero is valid for algebraic multiplication and conjugation, but not as a rotation
or inverse. Normalisation scales extreme magnitudes to avoid norm overflow or
underflow. Precision is binary64, not arbitrary precision; this geometry API does
not add symbolic expression operations. No operation guarantees a browser frame
time. See the public header for individual parameter and failure contracts.

The general Hamilton product uses 16 multiplications and 12 additions/subtractions,
without an extra norm or implicit normalisation. Only pointers are checked before
arithmetic: every input coefficient contributes to every output coefficient, so
the final finite-result check also rejects non-finite inputs. Conjugation likewise
needs only one finite-result check. Neither operation publishes a partial result.

The developer benchmark `bench/quaternion/bench_quaternion.c` compares this kernel
with the eight-product Howell–Lafon factorisation, including exact small-integer
checks and floating-point counterexamples. Its eight variable multiplications
require 28 additions/subtractions and four halvings: 40 ordinary scalar arithmetic
operations when each halving is a multiplication. That is fewer variable products,
not fewer total operations. Preparatory sums can also overflow or cancel tiny
rotation components. The checked direct kernel remains the library implementation;
timings are machine-dependent. The alternative is described in
[Algorithm 41 of Dumas, Pernet and Sedoglavic](https://arxiv.org/abs/2101.01025).

This README example rotates the positive x axis onto the positive y axis:

```c
#include <math.h>
#include <stdio.h>

#include "format-t.h"
#include "quaternion-t.h"

int main(void)
{
    quaternion_t rotation;
    double axis[] = {0, 0, 1}, vector[] = {1, 0, 0}, result[3];
    bool ok = quaternion_axis_angle(rotation, axis, acos(-1) / 2) && quaternion_rotate(result, rotation, vector);
    if (ok) fmt_print("Rotated: {x:.0f} {y:.0f} {z:.0f}\n", FMT(x, result[0]), FMT(y, result[1]), FMT(z, result[2]));
    return ok ? 0 : 1;
}
```

Output:

```text
Rotated: 0 1 0
```

## Native GPU coverage plans

The `webgl-t.h` API in `src/webgl` supplies a small, portable coverage-plan builder,
not a browser context implementation. `webgl_mask_new` sets the vertex budget;
`webgl_mask_begin`, `webgl_mask_point` and `webgl_mask_end` accept simple projected
rings in nesting order. `webgl_mask_vertices` and `webgl_mask_batches` expose
borrowed binary32 XY buffers and uint32 first/count/colour commands.
`webgl_mask_reset` reuses allocations; `webgl_mask_free` releases them. A failed
or incomplete frame is not readable until reset and successful reconstruction.
`webgl_mask_vertex_shader` and `webgl_mask_fragment_shader` supply immutable
WebGL 1 GLSL sources.

`webgl_mask_commands` validates the complete batch list and produces a bounded
binary submission stream. Native code chooses signed winding operations, colour
writes, paint order and stencil resets. Invalid ranges, colours or insufficient
output capacity fail before any commands are written.
The `webgl_mask_renderer_new`, `webgl_mask_renderer_draw` and
`webgl_mask_renderer_free` APIs own GPU resource IDs, shader compilation,
buffer capacities, double-buffered textures and submission. Its synchronous
`webgl_backend_t` callback forwards WebGL operations through a direct operation
table and stores the actual browser objects in indexed slots. Failed frames retain
the previously published texture. Disposal releases owned resources while preserving
the borrowed quad and published texture. A renderer has one serial owner and one
GPU context; a replacement context requires a new renderer.

Geographic calculations live separately in `src/globe/globe_view.c`.
`globe_view_project` projects points through a camera rotation; `globe_view_bounds`
calculates spherical-cap bounds across the poles and date line for a caller-supplied
angular radius. These pure functions need neither SQLite nor browser state.
Applications choose their own zoom limits, viewport padding and texture-cache window
rules. The coverage renderer likewise accepts a caller-selected texture unit.

The backend uses signed non-zero stencil winding, normalises ring orientation,
and limits each batch to 127 rings to prevent eight-bit wraparound with overlapping
simple polygons. Concave rings need no expensive triangulation; successive levels
paint land, lakes and islands in order. Self-intersecting rings are outside this
simple-ring contract. The Lab bounds the plan to 1,048,576 vertices and 16,384
batches, and transfers binary buffers from its isolated WASM projection worker.

Visible coastlines remain SVG. Their coverage texture is drawn directly from the
same native projection into a GPU framebuffer; there is no SVG Blob, image decode
or image upload in the production mask path. Horizon arcs are subdivided to
subpixel error. Reusable GPU buffers and double-buffered textures keep the previous
complete frame until replacement succeeds. Close-view gestures transform retained
SVG and coverage rather than rebuilding geometry each animation frame. Clipboard
capture still composites the visible SVG, labels and GPU image into a PNG.

Globe compositing shaders also live in native application code. Browser code
compiles GLSL once per context, caches uniform locations and submits numeric state.
Binary geometry is not binary shader code, and WASM still uses browser WebGL APIs.
Projection and CPU submission timings are separate from completed GPU frame time;
neither cached geometry nor shader ownership guarantees a particular frame rate.

## Outstanding delivery priority — 22 October 2026

The user's active implementation priority is to deliver and install the worldwide coastline and rivers with an
**8 m simplification tolerance**. Extraction or staging alone is not completion.
This tolerance is not a guarantee of source positional accuracy or point spacing.
The targeted flag/country cache and dictionary memory checks have now passed;
they are no longer a prerequisite. Resume this delivery work before unrelated improvements.

- Resolve the restored coastline candidate's cross-ring contacts against the
  original geometry; validate waterway preservation, nesting, quantisation and
  the final point budget while retaining existing inland waters.
- Package and integrate the validated coastline, install it, and verify visible
  before/after improvement at Málaga and representative other locations.
- Recover the timed-out river staging safely, add resumable checkpoints, and
  finish simplification at the same tolerance. Prioritise larger rivers worldwide,
  including the Severn; omit narrow sections rather than entire rivers. Keep the
  final river database footprint within the authorised **7 GB** budget.
- The user explicitly requested on 22 October that the work not time out.
  For these offline preparation jobs, replace expired wall-clock deadlines with
  `RuntimeMaxSec=infinity` when launching the next validated stage, and verify the
  effective service setting. Preserve existing CPU, memory, no-swap, file-size
  and disk-I/O caps; this is not permission to remove resource safeguards.
  Do not restart the existing monolithic river import unchanged: it commits only
  after simplification. First implement and test durable phase/batch checkpoints
  and resumable staging, keeping incomplete candidates unpublishable. Preserve
  the failed candidate and journal until recovery has been assessed safely.
  Removing a runtime deadline does not prevent crashes, OOM or shutdown; durable
  checkpoints are required as well. Report the actual launched unit and verified
  limits rather than implying that recording this task starts a background job.
- Run the relevant native and almanac browser tests sequentially, install the
  validated river data, and verify that both layers are actually displayed.

As of this checkpoint neither replacement is installed. The coastline review
finished with 530 contacts requiring investigation. The river service timed out
at 17:00 on 22 October; input and junction processing completed, but final
simplification was not confirmed. Recheck live files and service status on resume;
do not treat these snapshots as current progress or promise an unmeasured ETA.

The offline `globe-stage-rivers` command now records versioned checkpoints and
the source SHA-256 in `rivers_stage`. `globe-resume-rivers` takes the same input
and existing candidate paths; a mismatched source or older staging format is
rejected. Input checkpoints commit every 10,000 records, and junction/simplification
checkpoints every 1,000 chunks, with geometry and cursor committed together.
Input-phase resume streams the compressed source from its start but skips already
validated records without reinserting nodes or geometry. Later phases resume by
indexed chunk ID. Dataset publication metadata remains absent until simplification
finishes. The ordinary transactional importer remains all-or-nothing.
Compaction, integrity checks, the 7 GB limit and geographic acceptance are still
required; a successful resume alone does not install or approve the dataset.
The local operational launcher is `build/mapdetail-source/run-rivers-checkpointed.sh`.
It uses a separate `rivers-261012-selected-8m-checkpointed.sqlite3` candidate and
`mars-rivers-checkpointed-20261022.service`, with no wall-clock deadline and an
8 GiB disk-space reserve. It verifies kernel resource caps, never installs data,
and requires administrator authentication. Its existence does not mean it is running.
The eight focused river regressions passed after this change, including a forced
junction-phase interruption after chunk 1,000, successful resume, input replay without
duplicate records and rejection of a different source hash. The configuration build
and compliance check also passed. The original test configuration was restored.
The broad configuration suite was stopped after its river checks passed, during
unrelated calendar-installation fixtures; it was not recorded as a complete suite pass.
Live status checked at 22:47 BST on 22 October: the checkpointed service is active,
started at 22:20:11, with `RuntimeMaxUSec=infinity`. Its latest input checkpoint is
860,000 records and 26,306,022 points; this is ingestion, not completed simplification.
The latest 800,000-record summary retained 792,009 sections and omitted 7,991 narrow
sections. Memory was about 779 MiB and free disk space 62 GiB. No coastline service
was active; its completed review still requires the 530 contacts to be resolved.
Neither candidate is installed. The old river candidate and journal remain untouched.

## Selected-position countries

`globe_country_at(globe, latitude, longitude)` returns an owned `string_t` country
name, released with `string_free`, or NULL if unavailable or ambiguous. The
administrative polygons determine coverage independently of shoreline availability
and land/water classification. Harbour water, inland water and the 500-metre
near-shore band do not suppress a covered country's name or flag code. If a point
falls outside every administrative polygon, an exact detailed-shoreline test can
confirm that it is land despite the generalised country outline. An indexed search
then accepts a country only if its outline is within 2.5 kilometres and no other
country's outline occurs within that distance. This covers small coastal gaps such
as central Juneau and narrow Norwegian headlands without a saved town or selected jurisdiction. Water, missing
shoreline, administrative border points, overlapping polygons and competing nearby
countries do not use this fallback. Distances use the same local tangent-plane
approximation as shoreline proximity queries. No maritime buffer is introduced,
and the land/water classification remains unchanged.
`globe_has_layer(globe, GLOBE_LAYER_COUNTRIES)` reports administrative-layer availability.
`globe_country_code_at()` returns the independently resolved ISO alpha-2 code, or a UK constituent-country code
such as `GB-WLS` or `GB-SCT`, or `RU-KGD` for Kaliningrad Oblast.
Installation and managed updates identify the existing detached Kaliningrad polygon
as that subdivision without changing its boundary edges.
The Lab joins that code to jurisdiction-owned country names and flag artwork;
it never substitutes the form's selected jurisdiction for a geographic result.

Natural Earth 5.1.1 admin-0 map units are public-domain data at **1:10 million
map scale**, not ten-metre accuracy. The packaged Ukraine and Russia polygons
use the source's Ukrainian viewpoint so that Crimea, including Sevastopol, is
identified as Ukraine, consistent with
[UN General Assembly resolution 68/262](https://digitallibrary.un.org/record/767883).
Other map units retain the source's de facto boundary policy; this is not a
worldwide conversion to UN-recognised boundaries. Names are indicative and are
not legal or navigational determinations. This country correction does not
alter civil time-zone rules or reinterpret occupation as sovereignty.
The detailed shoreline remains unchanged. Robben Island and Seal Island in False Bay
have their complete packaged shoreline rings added to South Africa's country polygon.
Other small islands and border locations can still lack an answer at this administrative scale.

`globe_import_countries(db, shapes, attributes)` imports open SHP/DBF streams in
a savepoint, preserving unrelated tables and rolling back malformed input.
It creates `country_name`, `country_chunk` and `country_bounds` (an integer
R-tree). Each chunk contains at most 256 edges; lookup selects eastward-ray
candidates and combines ring parity, including holes. Reads are bounded to
10,000 chunks; exceeding that bound yields no name. Connections require the
same serialised ownership as other globe operations.

The imported 5.1.1 layer measured approximately **9.3 MB including shared borders
and spatial indexes** in the isolated SQLite test. Encryption/page layout may change this
slightly; no world-sized country geometry cache is allocated by lookup.

New globe installations include the layer. Existing databases acquire it with
`make update-globe-db`, preserving other layers, or `make install-globe-db` for a fresh database.
Restart MARS Lab afterwards. `/almanac-country` performs only the independent
geographic lookup. The browser requests it asynchronously on selection changes,
cancels superseded requests, ignores stale replies and caches at most 64 results,
with a 1 MiB budget for country-name and flag string contents.
Ordinary pointer movement never starts a country lookup. Shift-hover shows coordinates
immediately, then requests country metadata after a 220 ms pause. Each new point
cancels obsolete work and clears its old label; releasing Shift, dragging or leaving
the globe cancels pending hover work. Hover and selection share the bounded cache,
but retain separate request ownership. Only unidentified positions lack country
metadata; water and coastal classifications do not erase a verified jurisdiction.
Almanac evaluation returns the same verified country to the observer dropdown as
to the result card, replacing an empty or stale selection even if the earlier
asynchronous lookup failed. A compatible regional jurisdiction is retained.
An unidentified evaluation clears stale country and town selections without moving
the observer. Lookup failures leave coordinates usable and never trigger Almanac calculations.

### Optional country borders

The **Borders** button is off by default. It requests only the visible region's
shared land borders asynchronously, using `globe_border_segments()` and the
`/almanac-borders` endpoint. Import matches identical quantised edges belonging
to different map units; unmatched administrative coastlines are omitted. This
deliberately favours omission over invented connections where source topology
does not match. Borders are indicative and use the same country policy as lookup:
there is no international border between Crimea and mainland Ukraine.

`country_border_chunk` stores at most 256 segments per BLOB; `country_border_bounds`
is an integer R-tree. Queries handle the date line and cap output at 250,000
segments. Import matches edges using a bounded ordinary-heap buffer of public
source coordinates, rather than a large SQLCipher temporary table. The buffer
accepts at most 1,048,576 edges (20 MiB of records, plus sorting workspace) and is
released before publication. This avoids exhausting the usual 8 MiB locked-memory
allowance during border matching, without disabling SQLCipher memory protection,
raising system resource limits or writing plaintext scratch tables.
No worldwide vertex cache is needed at runtime. A single 1024×1024 RGBA texture
uses about 4 MiB; new regional imagery replaces it rather than accumulating tiles.
Borders fade between 24× and 64× zoom and unload at 64×, or when disabled. Returning
to a wider view reloads them. Superseded requests are cancelled and stale responses
cannot publish. The detailed shoreline remains untouched.

The 298 map units distinguish England, Wales, Scotland and Northern Ireland.
Shared Welsh and Scottish land borders are included. The Isle of Man has its own
identity and flag; its island edge uses the detailed shoreline, not an invented
administrative or maritime border. Existing installations migrate to revision 4
with `make update-mars-db` (also run by `make release` when Lab is installed).
Revision 4 replaces the country layer atomically and rebuilds shared borders;
databases already at revision 3 retain their shoreline without reimporting it.
River data and database credentials remain unchanged. Older databases also receive
the previously required shoreline update. Failed migrations retain the preceding
data and revision. Restart the Lab and reload the page to discard cached country results.

Source: [Natural Earth admin-0 map units](https://naturalearth.s3.amazonaws.com/10m_cultural/ne_10m_admin_0_map_units.zip),
[public-domain terms](https://www.naturalearthdata.com/about/terms-of-use/).
The DBF attribute stream remains unchanged. The SHP retains all 298 map-unit
records and their ordering; the UA and RU geometries are replaced from the
pinned [5.1.1 Ukrainian viewpoint SHP](https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.1/10m_cultural/ne_10m_admin_0_countries_ukr.shp)
and [matching DBF](https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.1/10m_cultural/ne_10m_admin_0_countries_ukr.dbf).
`tools/mars_config/country_compose.c` performs this offline composition using the
file module. Its five positional arguments are the original map-unit SHP and DBF,
the viewpoint SHP and DBF, and a new output SHP. It matches `ISO_A2_EH`, requires
exactly one UA and RU record in each input, and refuses an existing output. Reuse
the original map-unit DBF and compress the resulting SHP with Zstandard level 19.
It neither downloads data nor opens installed databases. The globe importer and
country regression tests validate the composed polygons before publication.

`tools/mars_config/country_islands.c` appends the complete Robben Island and False Bay
Seal Island rings from the packaged October 2026 shoreline to the ZA record. It reads
a plain globe database without writing to it, rejects clipped or multiple rings and
duplicate additions, and writes a new SHP. The preparation windows are
18.34, −33.83, 18.39, −33.78 and 18.578, −34.14, 18.587, −34.13
(west, south, east, north). These windows select geometry; they are not country boundaries.
The two additions contain 119 and 21 closed-ring vertices respectively. All existing
vertices, record ordering and DBF attributes are retained. Managed globe revision 7
imports the updated countries without rebuilding shoreline, rivers or textures;
jurisdiction revision 5 adds both names with Africa/Johannesburg time rules while
preserving existing town IDs and defaults.
Jurisdiction revision 6 adds Duiker Island near Hout Bay as a separate location,
also using Africa/Johannesburg; its mapped land already resolves to South Africa.

Original map-unit archive SHA-256: `45bebe2aaf8bf42b9daf4428594925bcb11eabd32fe9dc6e0acf681438053eb5`.
Original compressed SHP SHA-256: `58c3b3b36ebb1ef48d9e375f7c743db90a8b82fae093c64c1d1e269a808a7729`.
Viewpoint SHP SHA-256: `ec923b81a27e36efce7bb293c45ce87134f967330ef137d04e1be9c4940b6d82`.
Viewpoint DBF SHA-256: `4fe3184c24f5cb7516aee1c20ebc6326a3ad6c2158cf844bcb5a1620c3670862`.
Ukraine-viewpoint compressed SHP SHA-256: `b7deb7448e69864e898728530a5df345d492fd2db7d4a6e8f4531e12ad7cb66c`.
Packaged SHP including the two South African islands SHA-256: `b1e2a1359e29dd4a35a4b2f482e84f3705295f3bf8e0b41d7ab4f44b0e38fb83`.
Packaged DBF SHA-256: `49b3ac0ff0d35a70d6a2d9502a32f45d2df460c7224988e4fe34942401c3c99f`.

Town batches use the same elevation fallback as the jurisdiction catalogue:
missing elevations and legacy `-9999` DEM no-data markers become `0` metres.
Valid negative elevations remain unchanged. The fallback is an assumption for
observer selection, not a measured altitude; users should supply their actual height.

The shared `globe_place_t` record also has an optional `matched_name` for
geographic searches that resolve an island or area to a reference town. Ordinary
enumeration leaves it NULL; the original town name and selection identity remain unchanged.

## Ownership and layer availability

`globe_open()` accepts borrowed shoreline and jurisdiction SQLite connections,
either of which may be NULL. It returns an owned controller unless both
connections are NULL or allocation fails. Missing datasets do not prevent a
controller from opening. `globe_close()` accepts NULL and releases readers,
never their connections. Both connections must outlive the controller; serialise
calls and close controllers before replacing their datasets.

`globe_open_databases()` separates the shoreline, map-geometry and town
connections. It permits an independent globe database alongside the jurisdiction
town catalogue, while keeping the almanac shoreline connection during migration.
After migration, both geometry arguments can use the same globe connection.
Each layer reads only its designated store; missing geometry never falls back
to tables accidentally left in the town database. All connections are borrowed.
The original two-connection API retains its existing behaviour for current callers.

`globe_open_configured()` owns an independent geometry connection and optionally
borrows a jurisdiction connection for towns. It consumes the inherited `MARS_GLOBE_DB_PATH` and
`MARS_GLOBE_DB_KEY` settings. Applications load these from encrypted `mars.db`, located by `mars.json`,
before starting library work; explicit environment values retain precedence.
An empty or absent key selects plaintext SQLite; a non-empty key selects encrypted SQLCipher.
An explicitly empty environment key overrides a saved key. A failed keyed open never retries without encryption.
It opens only an existing database, with read queries enabled, and closes its
owned connection after releasing layer readers. The almanac's surface APIs and
the Lab's river adapter use this entry point; neither reads legacy geometry from
the astronomical or jurisdiction database. Missing globe storage does not disable
the jurisdiction town catalogue.

### Installation targets

`make install-globe-db` creates a separate globe database from the complete
validated OSM/GSHHG shoreline, Natural Earth country sources, regional coverage
and photographic texture package, with no download. Its default location is
`$MARS_HOME/globe/globe.db` (normally `~/.mars/globe/globe.db`); settings are saved
in encrypted `mars.db`, located by `config/mars.json`. `MARS_GLOBE_DB_PATH` and `MARS_GLOBE_DB_KEY`
override saved values. Fresh installations default to plaintext, without password prompts;
non-empty configured keys retain encryption. Every installation builds a fresh staged database from the packaged
sources, with import progress shown, even when a database already exists. The completed database replaces the
destination only after validation. Existing river and custom tables are removed on successful reinstallation;
failed builds leave the installed database unchanged. The selected path, storage mode and saved river staging
key are retained. Separate river candidate files are not modified.
Staged import, integrity checking, shoreline availability and texture validation must
succeed before publication. Missing packaged data is an error, not an empty installation.

`make check-globe-db` checks integrity, shoreline availability and all photographic textures with the saved
settings. It does not prove positional accuracy or import other geographic layers.
`make update-globe-db` replaces the shoreline, country, regional coverage and texture tables in an existing globe
database, using the packaged complete sources without geometry repairs. These imports commit
together; source preparation failures leave the database untouched and
import failures roll back. The saved key, configuration and other layers are
preserved. Plaintext updates build a new database beside the installed file, copying the non-image data and
preserving unrelated schema before importing the photographs into fresh 64 KiB pages. This avoids copying old
image pages into a rollback journal. Bounded caches and full synchronisation remain enabled. The source stays
writer-locked until the validated replacement is atomically renamed into place; temporary space for that
replacement is required. Managed photographic migrations during `make release` use the same publication path,
preserving installed geography and rivers. Individual image checks are performed during import, so publication
does not hash the entire catalogue a second time. Stop MARS Lab before updating and restart it afterwards. This is
not a river installation command. `make uninstall-globe-db` removes the configured globe
database and its SQLite sidecars. `make uninstall-mars-db` also removes the configured almanac
and jurisdiction stores, including custom paths. Stop the Lab before uninstalling.
The saved paths, history, weather settings and separate river-processing files are preserved.
Repeating an uninstall with absent files succeeds.
When MARS Lab is installed, the next `make release` restores missing databases from
packaged sources and migrates existing databases without rebuilding them. The same
operation is available directly as `make update-mars-db`.
`make install-mars-db` uses each database's own configured storage mode, defaulting to
plaintext when no key is supplied. Calendar questions may still appear, but passwords
are not prompted for. Standalone installers use the same rules. Installation creates a new database in the
selected storage mode; it does not open or decrypt the previous database. Updating requires its correct key.
The three installations run sequentially, stopping on failure. This is not a transaction spanning three files:
an earlier successful installation remains if a later one fails. Stop the Lab
before rebuilding databases and restart it afterwards. New almanac installations
contain no shoreline geometry; existing copies are not deleted merely by opening
the configured globe.

River staging, resume and publication use unencrypted SQLite databases. The desktop keyring
protects the separate `mars.db` configuration store.

`globe_has_layer()` reports availability through `globe_layer_t`. Shoreline and
future detailed geometry belong in the globe database; towns remain in the
jurisdiction database. New installations include the complete validated shoreline.
Managed globe revision 3 updates existing installations through `make update-mars-db`
or the database-update stage of `make release` when the Lab launcher is installed.
Subsequent release builds skip the already-current globe revision. Standalone
`make update-globe-db` explicitly refreshes the data using the saved settings; `make install-globe-db`
instead rebuilds a fresh database, removing other installed layers.

The complete artifact contains **841,233 rings and 35,346,818 points**. The archive
is packaged as seven sequential `packaging/globe-db/shoreline-20261023.cf64.zst.00`
through `.06` files: six 64 MiB parts and one 14,916,563-byte part. These are byte
segments of one archive, not geographic layers or a runtime source composition.
The installer reassembles and verifies its SHA-256, decompresses at most 602,563,348
bytes, verifies the decoded SHA-256 and imports the lossless `MARSCF64` coordinates.
Missing, damaged or substituted parts fail before geometry replacement. It does
not call offline repair tools or silently fall back to GSHHG. Staging needs approximately
1.02 GB for the archive and decoded stream, in addition to database and rollback-journal space.

Holding **Shift** while hovering over the globe shows the latitude and longitude
beneath the pointer in degrees and decimal minutes, even with the coordinate grid
disabled. Pressing or releasing Shift updates the tooltip without moving the mouse.
When enabled, the grid retains every line at the selected zoom spacing. Stroke
width is capped relative to that spacing so converging polar meridians cannot
merge into a pale wash. Subtle dark strokes on bright ice and light strokes on
darker surfaces improve contrast without replacing shoreline geometry or imagery.
Hovering does not change the observer or trigger calculations; leaving the globe
or switching windows clears the tooltip.
Town-marker tooltips also include coordinates alongside the full name and country.
Hovering the observer crosshair shows its exact selected coordinates without Shift,
even when the grid is disabled; the crosshair remains transparent to dragging.

The browser uses a directly indexed, jurisdiction-qualified long-name exception
table for display labels. Currently Llanfairpwllgwyngyll is the only entry.
Its full name appears in the tooltip at every zoom level and on the globe from
12× zoom when 430 pixels of label space are available. Narrow views retain the
short label. Expanded labels reserve their full width for decluttering; neither
catalogue identities nor selection values change.

`globe_towns_jurisdiction_batch()` uses indexed membership to read only one
jurisdiction, with the same cursor and callback ownership as `globe_towns_batch()`.
It does not implicitly include parent or child jurisdictions.

`globe_towns_country_batch()` includes a country's own towns and those of its
direct administrative subdivisions, using the catalogue hierarchy. It accepts
a two-letter uppercase country code and preserves each town's original
jurisdiction and time zone. Page sizes, ascending-ID cursors and borrowed
callback lifetimes match the other town visitors; it does not merge duplicates
or change regional calendar rules.

`globe_towns_batch()` reads bounded, ascending-ID pages of at most 1024 towns
through `globe_place_visit_fn`. Its borrowed `globe_place_t` fields retain stored
coordinate precision and are valid only during the callback. An optional nearby
filter prioritises a five-degree window on both axes, wrapping longitude. Pass
the last returned ID to continue, stopping when the next ID is zero. A visitor
may stop a page early. The jurisdiction catalogue's paged API delegates to this
controller, preserving existing client behaviour without retaining the catalogue
in the native controller.

Roads and buildings remain explicitly unavailable; their import and query
implementations are not yet installed. An unavailable layer is not evidence
that a region has no features.

## Shoreline classification

`globe_hit_test()` accepts finite WGS-84 decimal degrees: latitude from −90 to
90 and longitude from −180 to 180. Its `globe_surface_t` result is `GLOBE_LAND`,
`GLOBE_SEA`, `GLOBE_INLAND_WATER`, `GLOBE_COAST` or `GLOBE_UNKNOWN`.
`GLOBE_COAST` represents the 500-metre uncertainty band around a mapped boundary;
this is a planning policy, not a surveyed accuracy guarantee. Invalid input,
missing geometry and read failures are unknown, never implicitly sea.

`globe_hit_test_radius()` uses the same exact geometry with a caller-selected
proximity band from zero to 20,000 metres. It returns `GLOBE_COAST` near a physical
boundary on either side, ignoring virtual polygon closures. Distances use a local
tangent-plane approximation. Invalid radii and unavailable or corrupt data return
`GLOBE_UNKNOWN`. This does not change the default 500-metre classification, alter
polygons, establish harbour membership or assign maritime jurisdiction.

Cold hit-tests use indexed chunks; resident hit-tests use exact coordinates,
not simplified display geometry. Islands within lakes retain their nesting.

## Shoreline paths and resident geometry

`globe_surface_prepare()` makes exact shoreline geometry, its spatial index and
four display resolutions resident. File-backed readers share immutable geometry;
anonymous databases use reader-local geometry. The cache does not own an open
database connection.

`globe_surface_paths()` streams clipped polygons through `globe_path_fn`, using
`globe_path_event_t` move, line and close events. Odd nesting levels are land;
even levels are inland water. The Antarctic ice-front flag allows a renderer
to colour Antarctica separately. Fill levels 1–4 over water in nesting order.
Cold regions spanning at most 90° on each axis read indexed candidate rings directly;
they do not first decode the global dataset or build its display resolutions. Candidate
selection includes eastward ray crossings so enclosing land and lakes remain filled.
Existing resident geometry is reused, and wider requests still prepare the shared cache.

Bounds may cross the date line: west is between −360° and 180°, east is greater
than west by at most 360°, and latitude bounds lie within −90° to 90° with north
greater than south. Display tolerance is between 0° and 1°; zero retains every
vertex. Clipping intersections retain the exact bound coordinate, and simplification
preserves transitions onto and off clipping boundaries to avoid artificial slivers.
Clipped concave polygons may contain retraced, zero-width joins: these contribute
no filled area and must not be interpreted as physical coastline strokes.
This tolerance never changes hit-test classification. Discard partial
output when a query fails or its visitor cancels.

`globe_import_shoreline()` transactionally replaces shoreline tables from an
open GSHHG 2.3.7 binary stream or a lossless `MARSCF64` stream. It retains unrelated tables and rolls back
malformed input. Its savepoint also permits a caller-owned transaction, so the
installer publishes geometry and source provenance atomically.
Stored uncompressed coordinate chunks use BLOB pages and an
integer R-tree; older compressed chunks remain readable. Levels 1–5 are retained,
using the Antarctic ice front rather than the alternative grounding line.

Lossless streams begin with the eight ASCII bytes `MARSCF64`, followed by the
same 44-byte polygon headers and big-endian IEEE binary64 longitude/latitude
pairs in degrees. Header bounds are outward-rounded integer microdegrees; they
do not reduce the coordinate precision. Version 2 datasets use raw binary64
chunks (codec 2) or bounded Zstandard frames of the same pairs (codec 3).
Version 1 and its integer codecs remain readable. Each chunk still contains
at most 257 points and each page at most 64 KiB; binary64 chunks are at most
4,112 bytes. Non-finite or out-of-range coordinates are rejected. Import checks
encoding and bounds, not topology: the source still requires geographic validation.

For an exactly preserved polar-complete polygon, flag bit 24 marks an explicit
virtual closure. Header words at byte offsets 28 and 32 give its first edge and
edge count, wrapping modulo the number of non-duplicated ring vertices. This
extension requires a closed level-1 polygon spanning both dateline edges and
reaching 90°S. The importer splits chunks at physical/virtual transitions without
moving vertices: virtual edges contribute to land filling but not coastline
classification. Legacy level-5 ice-front streams retain their existing implicit
polar-cap behaviour. Older importers do not understand the explicit marker and
must not be used to install these new artifacts.

Indexed hit-testing and resident full-resolution paths now retain coordinates
in degrees without rounding through the microdegree grid. Spatial indexes use
outward-rounded bounds, so sub-microdegree islands are not excluded by truncation.
This addresses the 35 rounding failures without removing rings or moving their
vertices: the already validated source coordinates can be retained exactly.
Binary64 uses 16 raw bytes per coordinate pair rather than 8, and resident
vertices use the same width. Installation and the resident point budget must
account for that increase; the lossless codec alone is not installation approval.
The optional native `check_shoreline_precision` diagnostic reads a completed
quantisation-failure audit and staging database read-only, then checks bit-exact
encoding and decoding of every original vertex in every rejected ring. The
ordinary shoreline tests cover tiny-ring preservation through import and paths,
full-sized chunks, compressed reads, cold and resident queries, malformed-input
rollback and legacy world-data compatibility.
The read-only check of the 23 October audit passed for all 35 rejected rings:
7,600,134 original coordinate pairs survived native binary64 encoding and decoding
bit-for-bit. This removes the need to alter those rings to fit a coarse integer
grid. The installed globe is still unchanged; the exporter must use the lossless
format and the remaining installation acceptance checks still apply.

Offline `coastline_export` now streams the effective eight-metre candidate into
an exclusive `MARSCF64` intermediate. It consumes the completed boundary review's
chunks in their indexed order and compares every coordinate, including periodic
date-line copies, with the geometry being exported. It rejects stale geometry,
missing or extra chunks, mismatched totals and unsuccessful reviews. Original
binary64 coordinate bits are written unchanged; polygon identifiers are assigned
sequentially for the native stream. The exporter performs no geometry repair.
Its self-test covers exact tiny-ring preservation, the effective repair overlay,
native import compatibility, rejection of stale and incomplete reviews, and
refusal to overwrite an existing output. Failed outputs remain incomplete and
must not be installed. The initial coastline-only intermediate required inland-water
composition, nesting and polar-boundary acceptance before packaging. The complete
accepted artifact described below includes those stages. The normal importer consumes a finished validated
artifact, not invoke these offline preparation tools or repair bad geometry.
The exporter accepts completed boundary reviews produced before the optional
`invalid_rings` quantisation-diagnostics table was introduced. When that table
exists it must be empty; missing required review tables, unsuccessful status,
non-zero contacts and geometry mismatches still reject the candidate. The first
worldwide export stopped at preflight because it incorrectly required this newer
table in the older fourth-pass review. Its empty output is retained; the retry
uses a distinct output and log without modifying the accepted review database.

The retry completed: 833,417 rings and 34,485,968 coastline coordinate pairs,
verified against 924,803 reviewed chunks, occupy 588,445,844 bytes in the
coastline-only intermediate. This is not yet the installed shoreline.
Offline `coastline_compose` combines this intermediate with the existing GSHHG
level-two to level-four inland rings in a separate, exclusively created staging
database. It preserves closed coordinate sequences, closes open legacy rings
without moving vertices, and records source identifiers, levels, orientation,
area, polar bounds and invalid-ring diagnostics. It never repairs geometry or
opens the installed globe. Its targeted self-test covers nested levels, invalid
rings, exact binary64 coordinates, legacy longitude wrapping, level filtering,
open legacy closure and truncated inputs (including skipped levels).
Composition success means only that the candidate is ready for cross-ring and
nesting review; it does not approve installation. The bounded background worker
runs composition and the boundary reviewer sequentially, records input and
executable checksums, and stops on failure. Nesting, polar interpretation and
native-reader resource acceptance remain separate installation gates.

The first composition completed with 841,524 rings and 35,377,402 coordinate
pairs, but boundary review found 556 crossing-chunk records across 337 ring
pairs. All involved legacy inland rings meeting the new coastline: 174 legacy
rings and 255 coastline rings. No individual ring was invalid. The candidate
was rejected and not installed.

Offline `coastline_reconcile` implements the subsequently authorised policy that
the reviewed coastline takes precedence at source conflicts. It works on an
exclusive copy, supersedes crossing legacy rings, and records their original WKB,
metadata and the corresponding coastline ring identifiers. This is whole-ring
source replacement, not vertex snapping or a claim that every old water outline
survives. Geographic coverage review of these replacements remains mandatory.
All retained coordinate sequences remain unchanged. The tool builds nesting
using R-tree envelope queries and prepared containment tests, including periodic
longitude copies. Since crossing rings have been excluded, an interior sample
establishes containment among the remaining non-crossing rings. Equal land/water
classifications identify redundant legacy coverage. Nested coastline land rings
require an additional full-polygon coverage proof: the enclosing high-resolution
land must cover the entire inner polygon, including periodic longitude handling.
Only then can its redundant inner outline be omitted without changing the union
of land coverage. Its geometry and the containment proof remain in the audit,
and its lakes and islands are reparented rather than discarded. No ring is flipped
to water, no coordinate is moved, and older data does not override the new coastline.
Nested levels are recomputed, and unsupported
depth or inconsistent coastline orientation fails preparation. Removed ancestors
are bypassed through indexed parent links so their useful descendants survive.
Self-tests cover both directions of duplicate nesting, preserved islands and
ponds, periodic longitudes, exact retained coordinates, original-geometry audit,
full-polygon containment, preservation of descendants of redundant coastline land,
and rejection of partial coverage, same-source crossings and inconsistent coastline nesting.
The first reconciliation stopped at the first of 63 land-inside-land coastline
pairs. An independent ray test confirmed that all nine vertices of ring 66168
lie within ring 28012; this was not a containment-test error. The next pass requires
the stronger full-polygon proof for each such redundancy and retains the failed
candidate separately. Geographic acceptance remains outstanding.
The second pass progressed through redundant land coverage but stopped at five
clockwise, uncontained coastline shells. They map to closed source coastline ways
1567122037, 1567122042, 1567122046, 1567136415 and 1567136428 from the 12 October
extract; none came from the repair overlay. Their source edits date to 10 October.
The preparer now treats an uncontained coastline shell as land independently of
winding, recording the old and new classification in `classification_overrides`.
This is a topology-based interpretation, not independent geographic verification.
Coordinates and original winding remain unchanged, and enclosed clockwise water
rings are not reclassified. Tests cover clockwise outer land containing a lake,
exact geometry preservation, audit records and continued rejection of inconsistent
nested water. The third pass uses new output paths; earlier failed candidates
remain available for comparison. The normal importer performs none of this work.

The third reconciliation and boundary review passed with 841,226 rings and
35,340,423 points. Subsequent acceptance found the Antarctic polygon closed at
approximately 85.051129°S rather than the South Pole. Offline `coastline_polar`
therefore makes one candidate with the newer polygon retained north of its exact
coverage limit and the packaged GSHHG ice-front coverage retained south of it.
It checks equality of land coverage on each side and requires a valid single
polygon without holes. Original geometry, source identifier and cutoff are
recorded in `polar_completion`; a fresh global boundary review is required.
The legacy source contains an irrelevant self-intersection near 75°S. Its ring
is clipped to the required southern half-plane before validation, excluding that
northern defect. The actual retained legacy fallback is a five-coordinate polar
cap. No normal import performs this merge. Final export must distinguish synthetic
polar closure from physical coastline, and a complete native trial import remains
required before installation.

The first polar completion correctly rejected a disconnected union: the source's
synthetic southern closure slopes from 85.0511289°S to 85.05°S. Using its minimum
latitude made the fallback meet it at only one point. The preparer now recognises
the connected, full-width synthetic closure and uses its northernmost latitude,
85.05°S, as the complete-coverage cutoff. It rejects an unrecognised closure rather
than guessing. The northern and southern coverage comparisons still require zero
area difference; no tolerance was relaxed and no coastline vertex was snapped.
A regression reproduces the disconnected result and checks the corrected union.
The read-only `--check-merge` diagnostic passed on the actual Antarctic geometry:
one valid polygon, no holes, and equal regional coverage. The second full polar
run completed successfully with 841,226 rings, 35,340,425 points and zero boundary
contacts, retaining the failed first output.

The offline exporter now supports complete compositions through its `--complete`
mode, preserving nesting levels and positive legacy longitudes. It checks each
coordinate against the fresh review and recognises the single artificial polar
closure without changing the reviewed polygon. The optional `coastline_trial`
tool imports into an exclusive encrypted database with an unrelated sentinel
table, compares every stored coordinate and boundary flag against the artifact,
checks integrity and representative geography, and prepares the full native
surface cache. The capped export/trial worker has no runtime deadline and does
not install anything. Successful export and trial results are required
before packaging the artifact and changing the managed database revision; the
second marine composition completed these checks on 23 October 2026.

The first complete export and native import passed, including exact readback of
all 35,340,425 points. Geographic acceptance then exposed an incorrect expectation:
the Málaga centre probe is on land but 375.4 metres from the mapped coastline,
inside the reader's intentional 500-metre uncertainty band. Acceptance now checks
strict containment independently and verifies proximity-aware classification
against that result; a coastal classification alone cannot pass the land/water
check. All probe sites use this distinction. Small nested-polygon regressions
cover both sides of land, lake and island boundaries before and after cache
preparation. Read-only `--resume` mode repeats exact readback, integrity checks,
geographic acceptance and cache checks on the existing trial database. No import
or source preparation is repeated, and no installation occurs.

The resumed trial passed Málaga and the polar checks but exposed missing Sydney
Harbour water coverage. Both failed water probes lie inside the unsimplified OSM
coastline shell as well as the simplified candidate. The separately retained OSM
marine-water relation 1252425, version 123, covers both points. Its geometry was
not part of the coastline-only source selection.

The optional offline `coastline_water` preparer incorporates a supplied valid
marine-water GeoJSON polygon into an exclusive candidate copy. It spatially
selects intersecting level-1 shells, subtracts the water and assigns resulting
shells and holes their nesting levels using a spatial tree. It rejects overlapping
nested layers, polar edits, invalid geometry and nesting deeper than four levels.
Source GeoJSON, original geometry and replacement identifiers are retained in
`marine_source`, `marine_original` and `marine_replacements`. The input coordinates
are not snapped or simplified; computed intersection coordinates retain binary64
precision. A repeated-overlay coverage check permits only discrepancy area below
1e-14 square degrees that is wholly within 1e-9 degrees (at most 0.12 mm) of the
original input boundaries. This numerical verification allowance never changes
output coordinates and is separate from the eight-metre simplification ceiling.

The first full marine review rejected one contact: simplification had replaced
the harbour-mouth source path with a straight edge, creating a false triangular
island when the unsimplified water polygon was subtracted. The optional source-join
GeoJSON restores the original nodes across exactly one matching simplified edge,
in either direction. Every restored node must lie within a conservative eight-metre
bound of that edge; endpoints must match exactly, and the resulting polygon must
be valid. This is an offline source restoration, not snapping or removal of small
islands. The source path is retained in `marine_join`; the original land geometry
remains in `marine_original`. Sydney uses original OSM ways 576802264, 899661018
and the first four nodes of 153496653. The preparer also rejects touching output
boundaries locally, before the mandatory global review.

Read-only Sydney composition with that restoration passes, replacing one mainland
ring with eight rings. The second full run completed successfully on 23 October
2026: global boundary review, lossless export, exact native readback of all
35,346,818 points, all 16 geographic probes, full surface-cache construction and
all 16 cached probes passed. Compression and archive verification also passed.
Small regressions cover enclosed water with an island, sea-connected water with
an island, database storage, preservation of unrelated tables and rollback of an
unsupported nested-layer intersection, together with source-join direction,
displacement and endpoint checks and rejection of touching components.
The accepted complete candidate passed fresh
global boundary review, complete export, exact native readback and geographic and
surface-cache acceptance. All these stages ran sequentially under the capped
marine-composition worker without a runtime deadline; normal import performs none
of this source composition or repair work.

The resident reader now permits up to 64 million stored chunk vertices only within
a 1.5 GiB geometry-array budget. This includes vertices, boundary flags, ring
metadata, tree compaction and simultaneous old/new display-index allocations.
The budget is not a process RSS guarantee: SQLite, allocator overhead, other
retained geometries and application working memory are additional. Targeted tests
cover the higher-resolution count, oversized display-index growth and arithmetic
overflow, alongside existing lossless, nested-ring and packaged-world regressions.
The capped background worker then runs a fresh boundary review. Neither tool
is called by the normal importer, and neither approves or performs installation.

See [almanac data provenance](almanac-data-provenance.md#shoreline-data) for
source, checksums and licence notices.

### OSM coastline candidate: detail budget and acceptance

The optional offline `tools/mars_config/coastline_stage.c` preparer joins the
audited way-reference OPL file to coordinate-bearing OPL (or a GeoJSON sequence)
by OSM way ID. Coordinate-bearing OPL is preferred: a lines-only GeoJSON export
can omit closed coastline ways tagged as areas, and area construction can change
ring direction. The completeness audit rejects an export with missing ways.
Its SQLite staging file retains unmodified WKB geometry, original point counts
and first/last OSM node identities. Unique endpoint indexes reject branching or
duplicate joins; indexed audits reject missing geometry and unmatched endpoints.
Coincident coordinates never manufacture a connection between different nodes.
The output starts marked `incomplete`. Following the coordinate and endpoint
audit, indexed traversal assigns every way to a directed closed ring and records
ring point counts without loading worldwide coordinates into memory. Successful
staging marks it `closed_ring_topology_checked`, **not** polygon-valid or installable.
The optional build target accepts `GEOS_CFLAGS` for the GEOS C headers and links
GEOS only into this preparation executable, never into MARS at runtime. Its
`--self-test` checks sequence parsing, source-point reconciliation and rejection
of disconnected node identities. Existing staging files are never overwritten.
The separate `--validate-rings` pass records individual polygon validity and
diagnostics in `ring_validation`; it does not approve publication. It unwraps
date-line crossings and checks coordinate agreement at node joins. Rings above
two million points, polar closures and construction failures are explicitly
deferred for separate bounded processing, never silently accepted. Cross-ring
relationships and simplification still require further validation. The native
self-test also checks a valid triangle and rejection of a self-crossing ring.
The separate `--validate-large-rings` pass permits up to eight million points per
ring under an external memory cap and retries deferred rings. Completed validation
batches are checkpointed. The complete repaired extract was assembled into
833,418 directed rings containing 78,988,079 points after shared way endpoints
were removed. All passed individual-ring validity on 22 October 2026, including
the two continental rings of 7,109,768 and 7,274,308 points. This supersedes the
earlier inability to complete worldwide ring construction, but does not establish
cross-ring relationships, simplification safety or installation readiness.

`--simplify-rings` accepts a staged file and a tolerance in metres, restricted to
0.5–40 m. It writes separately keyed, resumable `simplified_rings` candidates,
retaining source coordinates. The angular tolerance uses a conservative
111,700 metres per degree for both axes; it is not a positional-accuracy claim.
Each candidate must remain a valid polygon without holes and retain its source
orientation, otherwise the original ring is retained. Global cross-ring checks,
waterway checks, point-budget measurements and visual comparisons are still
required before publication. This command never updates the installed globe.
For rings above 500,000 points, boundary-only Douglas–Peucker simplification
avoids the topology-preserving simplifier's large segment index. It does not run
polygon repair: invalid or orientation-changing results fall back to the source.
The review tool's `--classify-contacts` mode reads an existing review database without
changing it and separates chunk-level touches, crossings, overlaps and other
contacts. These are diagnostic categories, not installation approval: chunk endpoints
can affect the classification, and source geometry still needs comparison.
The first local-section repair restored 76 small rings and six large-ring regions.
Its complete review reduced 530 contacts to 64 (8 touches, 38 crossings, 16 overlaps
and 2 other contacts), with 34,477,698 candidate points. It is not installed or approved.
Of the 23 contacts between unchanged source rings, 22 lie on the artificial date-line
split and one is a genuine crossing near Vancouver Island. Neither category is silently
waived by the validator. The other 41 contacts involve simplified boundaries.
Later repair passes must retain earlier repair regions. The native review tool's
`--merge-contacts NEW-regions.sqlite3 OLD-review.sqlite3 NEW-review.sqlite3` mode copies
contact geometry into an exclusive new, transactional cumulative repair input. It rejects
incomplete reviews, leaves inputs unchanged and marks the output as repair regions only,
not a fresh validation. This prevents a later pass from undoing earlier local restoration.
The second and third cumulative passes reduced the contact counts to 29 and 27
respectively. The third candidate has 34,485,970 points. Its remaining contacts
comprise 26 date-line joins and one crossing between unchanged source island rings.
The fourth pass uses a coverage-preserving source repair overlay and a seam-aware
review; it keeps the memory, CPU, no-swap and I/O caps with no runtime deadline.
That pass completed successfully on 23 October 2026: 833,417 effective rings,
34,485,968 points, 768,862 neighbour comparisons and zero unresolved boundary
contacts. The 26 complementary date-line joins are recorded separately. Both
original island records remain in the repair overlay. The result is explicitly
`boundary_contacts_clear_not_install_approved`, not a delivered shoreline update.
The subsequent complete-artifact work described above preserved inland waters,
checked nesting, adopted lossless coordinates instead of microdegree quantisation,
and raised the reader and decompression budgets before managed revision 3.
Visual verification in the user's rebuilt Lab remains separate from the native
acceptance checks.
The review tool's optional final `--microdegrees` flag rounds the effective
candidate to the globe's stored integer-microdegree grid before checking validity
and cross-ring contacts. It retains the exact reviewed geometry in `quantized_rings`
for subsequent export, without changing the staging or installed databases. A
collapsed or invalid rounded ring leaves the review incomplete; rounding-induced
contacts fail the review. Native tests cover exact coordinate conversion, collapse
and a contact introduced by rounding. The capped installation-check launcher is
prepared for this global review; it is not an installation command.
The first stored-coordinate review failed on ring 2955146 after microdegree
conversion, before completing the boundary comparison. The installed globe is
unchanged. The next audit records every invalid rounded ring, its GEOS reason
and error coordinates in `invalid_rings`, rather than stopping at the first one.
Any such ring gives the result `quantization_invalid_not_install_approved` and
prevents the boundary comparison from running on an incomplete subset. An I/O
or database failure still stops the run as incomplete; it is not a geometry repair.
The full second microdegree audit completed on 23 October 2026 and rejected 35
of 833,417 effective rings: 33 self-intersections, one ring self-intersection and
one collapsed component with too few points. Diagnostics are retained in
`coastline-261012-microdegree-audit-r2-8m.sqlite3`. This is a completed failure
audit, not a timeout; no global boundary comparison or installation was approved.
The next repair must address stored-coordinate topology, including the collapsed
component, without silently dropping rings or closing water passages.
Installation remains blocked until the contacts, nesting, water-preservation and export
checks pass; a successful repair pass alone does not authorise the candidate.
The same cross-ring and water-preservation acceptance checks still apply. Rings
above 100,000 points are individually checkpointed so a resource-limit failure
does not discard all preceding continental work.
If a large boundary-only candidate is invalid, independent sections of at most
16,385 vertices use topology-preserving simplification. Original section endpoints
are retained. Whole-ring validity checks locate any remaining contacts and an
STRtree finds affected sections, which are restored from the original geometry.
After at most 256 attempts the tool falls back to the complete original ring;
it never repairs invalid polygons by inventing components. The separate
`--refine-large-rings` mode retries only previously retained large source rings,
preserving all other candidate records and checkpointing replacements individually.

The optional offline `coastline_review` executable accepts a completed staging
database, its simplification tolerance and a new review-database path. It refuses
incomplete candidates and never overwrites an existing review. It validates each
candidate ring and divides boundaries into overlapping chunks of at most 256
vertices. An R-tree restricts cross-ring contact tests to spatial neighbours;
periodic copies also test contacts across the date line. Results and offending
chunk/ring pairs are recorded separately from the read-only source. A clear result
is deliberately labelled `boundary_contacts_clear_not_install_approved`: it does
not establish unchanged nesting, water preservation, acceptable point counts or
export correctness. Its native self-test covers ordinary and date-line crossings,
separated rings and rejection of a self-crossing polygon. No mutable global state
or installed-database mutation is involved.

The reviewer records complementary date-line joins separately in `seam_contacts`.
Both complete polygon envelopes must lie on opposite sides of exactly the same
±180-degree boundary, and their entire intersection must lie on that boundary.
Same-side contacts, near-seam contacts and crossings remain errors. This does not
assert global seam completeness or replace nesting and water-preservation checks.

The offline `coastline_repair` tool takes a staging database, tolerance, completed
contact review and exclusive new overlay path. It unions only overlapping original
fallback polygons of at most 500,000 points each, with equal orientation, and rejects
holes, disconnected unions and reused repair members. The overlay stores both original
WKB records, the replacement and the absorbed-ring mapping; the source database is
unchanged. The review tool accepts this overlay as its optional fourth argument,
checks its original WKB against the current candidate and validates the effective
geometry rather than counting an absorbed island twice. Stale overlays are rejected.
An overlay is not an installed shoreline: export must consume the same effective
geometry, and all other acceptance checks remain required. Native self-tests cover
coverage preservation, reversed orientation, separated polygons, overlay provenance,
effective candidate selection and stale-overlay rejection.

`coastline_stage --restore-small-contacts` takes the staging database, tolerance
and a completed contact-review database. For contacting rings of at most 500,000
source points it restores valid original geometry, archiving the replaced
candidate rows in `contact_restoration_prior`. Larger rings remain unchanged.
This is a conservative preparation step, not automatic approval: the entire
candidate must undergo a fresh boundary review and point-budget check afterwards.

The 12 October 2026 planet coastline extract is an offline candidate, not an
installed replacement. Its 555,379,506-byte PBF contains 78,154,276 nodes and
1,291,616 ways. A complete readability scan and a node-reference audit passed:
no node referenced by a coastline way was missing. This does not establish
polygon validity or positional accuracy. The worldwide polygon builder exceeded
a 2 GiB memory cap before completing validation.
A separate endpoint audit checked all 2,583,232 way endpoints and found six
unmatched endpoints, no branching endpoint joins and no two-endpoint direction
mismatches. These six open ends must be investigated rather than automatically
bridged. Endpoint checks do not detect interior intersections or invalid rings.
They form three geographically close pairs near (longitude, latitude)
(-70.239, 41.726), (122.412, 30.622), and (67.378, 24.109), separated by
approximately 118 m, 2.8 m, and 4.27 km respectively. Proximity alone does not
authorise joining them, particularly the multi-kilometre pair.

An independent repaired candidate applies upstream OSM corrections retrieved on
20 October 2026, rather than artificial straight-line bridges. The inputs are
ways 375613734 v20, 1442623440 v3, 1567136426 v2, 1567301894 v3,
1567301892 v3 and 1567557982 v3, with their referenced nodes from the official
OSM API. The corrected ways contain **zero unmatched endpoint joins**. The full
candidate contains 78,154,662 nodes and 1,291,618 ways and passes the missing-node
reference check. Its SHA-256 is
`1a6790b1f0da07d8da891d3e57bb4db71aafaf1d5e6799c5568dca3bff427d3a`.
Both the original extract and downloaded repair inputs remain separate;
these checks still do not establish worldwide polygon validity.

Four regional exports succeeded without geometry-export errors. Unsimplified
comparisons on 20 October 2026 measured:

| Region | Current clipped GSHHG vertices | OSM vertices in window | Median OSM segment spacing |
| --- | ---: | ---: | ---: |
| Limfjord | 769 | 20,205 | 17.82 m |
| Severn estuary | 1,101 | 11,640 | 12.22 m |
| Pembrokeshire | 1,871 | 60,133 | 7.79 m |
| Cape Peninsula | 1,021 | 7,095 | 19.20 m |

These counts include way endpoints, and the sources do not cover precisely the
same features. Segment spacing is not positional accuracy. The OSM coastline
sample ends below the upper Severn outline present in GSHHG: riverbank geometry
must supply that continuation before replacing the old water outline.

The target is approximately two to three times the current effective detail,
not a compulsory per-region vertex quota. Diagnostic per-way simplification
retained 1,665 Limfjord vertices and 4,414 Pembrokeshire vertices at 40 m, and
2,316 Cape Peninsula vertices at 10 m. These measurements use a local metric
approximation and preserve way endpoints, but do **not** prove topology safety.
They are not production tolerances or permission to discard narrow waterways.

Whole-region GEOS topology-preserving trials subsequently retained 1,745
Limfjord, 2,540 Severn, 5,590 Pembrokeshire and 2,338 Cape Peninsula vertices,
using respective tolerances of 40, 8, 40 and 10 metres. All four retained their
line-component counts, way endpoints and closed-way status and passed multiline
simplicity checks. These totals approach the requested two-to-three-times budget,
but **the candidates are not approved for installation**.

A directional guard found source spans where simplified chords would move land
over existing water, by up to nearly the selected tolerance. Restoring those
spans retained 10,026 Severn and 5,914 Cape Peninsula vertices without crossings.
The mixed Limfjord and Pembrokeshire results introduced crossings and were
rejected in favour of their original regional geometry. Thus the current
experiment has not met the detail budget while satisfying the water-preservation
requirement. GEOS is used only by the offline diagnostic, not as a new MARS
runtime dependency.

Regional polygonisation now provides a checked, unsimplified baseline for all
four sample windows. Each produced valid land polygons with no polygoniser
cuts, dangling edges or invalid rings. Probes one millimetre to either side
of source segment midpoints, in the local metric projection, confirmed the
OSM land-left convention:

| Region | Polygon coordinates | Land/water-side probes | Mismatches |
| --- | ---: | ---: | ---: |
| Limfjord | 20,188 | 40,190 | 0 |
| Severn estuary | 11,563 | 23,098 | 0 |
| Pembrokeshire | 59,549 | 118,240 | 0 |
| Cape Peninsula | 6,953 | 13,860 | 0 |

The offline `land-source-<region>.geojson` files retain these polygons.
Polygon coordinate totals differ from raw way totals because clipping,
joining and ring closure change the representation. These checks validate
regional construction against the source, not surveyed accuracy or worldwide
coverage.

An inward polygon-hull trial avoided adding land over water and retained
component and hole counts, but still failed the display requirements. Sampled
boundary displacement reached approximately 3,145 m in the Limfjord, 207 m
in the Severn estuary, 532 m in Pembrokeshire and 140 m in the Cape Peninsula;
the Limfjord regional seam also changed. These are sampled diagnostics, not
guaranteed maximum error bounds. All four candidates were rejected.

A subsequent trial intersected ten-metre topology-preserving simplification
with the original land and restored a twenty-metre regional-edge collar.
Regional seams were unchanged, but land-component counts changed, strict
source-containment checks failed, and the Limfjord failed a whole-boundary
twenty-metre buffer check. None of these results is approved for installation.
Further simplification must constrain displacement and preserve regional joins
as well as polygon validity; meeting a vertex quota alone is insufficient.

Acceptance requires coherent closed land/water polygons, preserved small islands
and channel connectivity, checked river-mouth joins, and no newly introduced
crossings or invalid rings. Detailed source geometry must remain recoverable
while overview and regional display layers use bounded, spatially indexed
queries. The full OSM source must not be loaded into browser memory.

## Rivers

OpenStreetMap conversion belongs to the database installation tools, not the globe
runtime. The private `cfg_database_import_osm_rivers()` implementation lives in
`tools/mars_config/src/database/cfg_database_globe.c`; the staging command uses
it when creating or updating a dataset. Neither `globe-t.h` nor `libmars` exposes
or contains that OSM importer. The runtime reads indexed database chunks and applies
display-only simplification with shared junctions fixed. The legacy WDBII importer
below remains solely for its existing format fixtures; it is not the OSM import path.

`globe_river_segments()` streams rectangularly clipped segments selected by an
integer R-tree. Bounds follow the longitude and latitude rules above. The
`globe_river_segment_fn` visitor receives source feature IDs, classes and two
longitude/latitude endpoints, unwrapped into the requested window. Segment
order is unspecified; each segment can be drawn independently. False from a
visitor cancels the query; discard partial output on any failure. Recursive
queries on the private river reader are rejected.

Invalid bounds, corrupt selected geometry, database failures and unavailable
data return false. An empty successful query is distinct from unavailable data.
Native queries read intersecting chunks, not a resident worldwide river network.

`globe_import_rivers()` retains the legacy WDBII binary importer for format
fixtures. It replaces only river tables transactionally and preserves previous
data on failure. Uncompressed chunks contain at most 257 points, overlapping
by one endpoint; no closing edges are invented. Source classes are raw bytes,
not navigability ratings. The legacy format supplies neither river names nor
surveyed widths, depths or navigability.

### Withdrawn dataset and replacement work

WDBII rivers were withdrawn because their geometry omits the Severn's town-centre
meander at Shrewsbury. The globe controller refuses that source even in older
installed databases. `make install-jurisdiction-db` no longer imports it;
reinstallation removes the retired data. Towns, calendars and shoreline data
are unaffected. Historical licensing and provenance remain in the
[third-party notices](../THIRD_PARTY_NOTICES.md#river-data).

No replacement is packaged yet. An independent rendering of the 19 October 2026
[Geofabrik Shropshire extract](https://download.geofabrik.de/europe/united-kingdom/england/shropshire.html)
confirms that OpenStreetMap river centrelines preserve the missing Shrewsbury
loop. OpenStreetMap also represents riverbank areas. British streets and
waterways were the initial integration scope; the river source scope now covers
the worldwide OpenStreetMap dataset. Coverage and ODbL redistribution requirements
must be checked during integration.
Buildings are also planned, not currently provided by the controller.

### Worldwide source and regional derivatives

The selected upstream snapshot is
[OpenStreetMap planet, 12 October 2026](https://planet.openstreetmap.org/pbf/planet-261012.osm.pbf),
95,380,942,829 bytes compressed. Download staging belongs in the ignored
`build/mapdetail-source` directory, alongside the upstream checksum. A partial
download is not an importable dataset; verify the completed file before extraction.
Keep the original snapshot unchanged and retain source attribution in derivatives.
The source file is not the installed jurisdiction database and must not be loaded
wholesale into application memory.

The planned extraction pipeline will select regions and feature classes as needed,
storing derived geometry in spatially indexed globe tables. Worldwide source
availability does not mean every region has already been imported. Track imported
coverage separately from successful empty queries.

Worldwide river extraction was started on 20 October 2026 from this verified
planet snapshot. Its staging filter selects ways and relations tagged
`waterway=river,stream,canal,tidal_channel,riverbank`, `natural=water`, or
`water=river,stream,canal`, retaining referenced nodes and relation members.
Water areas include lakes and reservoirs so that later processing can preserve
connections through them. Selection is not proof that every selected object is
a river, a valid polygon or a navigable waterway; classification and geometry
validation remain required.

The extraction is capped at 3 GiB RAM, with no swap and one CPU core. The output
`build/mapdetail-source/rivers-261012.partial.osm.pbf` remains staging data until
the job succeeds and readability, references and representative river geometry
have been checked. It is not installed by the database installer. The replacement
OSM importer must publish spatially indexed river and water-area geometry into
the **globe database**, preserving its shoreline tables transactionally; neither
the jurisdiction nor almanac database is its destination. The existing legacy
binary importer cannot consume this PBF.

The extraction completed on 20 October 2026 at approximately 20:54 BST after
164 minutes 48 seconds. Its output is **11,966,197,014 bytes**. The separate full
decode completed with CRC32 `fd3bc392`, ordered objects and no duplicate versions; neither
successful extraction nor a CRC calculation alone establishes reference integrity
or geographic correctness. The installed globe database remains unchanged.

The staged export configuration `packaging/globe-db/osm-water-export.json` retains
OSM object types, 64-bit IDs and way-node IDs alongside water classification tags.
Where present, names, Wikidata identifiers and stated/estimated widths are retained
for later selection and review; they are not proof of a complete river course or
surveyed channel width.
These IDs are required to identify shared junctions before reducing stored or displayed detail.
Water areas must remain distinct from centreline features. The configuration is
not itself a packaged replacement dataset. The initial worldwide export was stopped:
its 26 GB sparse coordinate index under a 3 GiB memory cap caused excessive random
disk reads. The verified 12 GB water extract and partial export are retained.
A centreline-only derivative was prepared from that completed extract, retaining
all worldwide river, stream, canal and tidal-channel ways and their referenced nodes.
Water-area boundaries remain available in the original extract but do not need to
inflate the centreline conversion index. This does not filter by river width or region.
The previous waiting import has been stopped. Preparation retained the 3 GiB RAM cap,
no swap and one CPU core. It completed in 27 minutes 56 seconds on 20 October 2026,
producing **6,148,008,561 bytes**. A subsequent full decode completed successfully,
reporting 831,471,832 nodes and 32,410,488 ways, ordered without duplicate versions.
This decode did not calculate a checksum and does not prove reference completeness
or geographic correctness. The installed database is not automatically replaced.

Conversion resumed at 23:11 BST on 20 October 2026 using `dense_file_array`, the
installed Osmium manual's recommended disk index for very large extracts. The
direct index avoids the binary searches of the earlier sparse index. Its address
range is approximately 114.2 GB because OSM node IDs are retained; this is temporary
disk storage, not installed river data or a RAM allocation. The run retains the
3 GiB RAM cap, no swap and one CPU core, with a six-hour safety timeout rather
than a promised completion time. Index files are limited to 128 GiB and compressed
output to 32 GiB. Output is streamed to
`build/mapdetail-source/rivers-261012-centrelines.geojsonseq.zst`, followed by a
Zstandard integrity check. The source and previous attempt's files remain intact.
Export geometry errors are logged for review; completion alone is not geographic
acceptance, and no installation is queued.

The 23:11 conversion was interrupted by a machine reboot at 23:21 BST, leaving
an incomplete 35.1 GB index and no GeoJSON output. The source remains intact.
Pre-reboot logs record memory pressure but do not establish the crash's cause.
A lower-resource recovery was stopped before index construction because the user
service manager did not expose `io.max`: accepted unit properties alone did not
prove disk throttling. A system-managed transient job running the converter as
the ordinary user was then launched with local administrator authentication. Its
limits are 1.5 GiB RAM, no swap, half a CPU core, 64 MB/s reads and 16 MB/s writes;
the recovery launcher checks the actual kernel controls and stops the job if
verification fails. The running job's kernel controls were verified. It preserves
interrupted files and does not change permanent system configuration or install
river data.

The installed river layer has a **7,000,000,000-byte total budget** (decimal
7 GB), including tables, metadata and spatial/feature indexes. This replaces
the previous 3.8 GB limit with the user's approval to retain the complete processed
network, including streams, canals and tidal channels. Coverage is worldwide,
with the Severn explicitly retained. The complete source extract remains separate.
If further selection is needed to meet
the limit, it must not pick arbitrary first-arriving way fragments. Width filtering
is section-by-section: a narrow upper reach must not discard wider downstream reaches.

The installer-owned staging command `globe-stage-rivers` accepts an exported
GeoJSON sequence, either plain or Zstandard-compressed, and a new candidate path. It refuses existing destinations,
uses unencrypted SQLite with mode 0600 and checks SQLite integrity. Saved key settings cannot enable encryption
for river candidates. The full-resolution extract remains
separate. Compressed input is detected by its frame signature and streamed through
64 KiB buffers directly into the record parser, without an expanded staging file.
It must contain exactly one complete frame with a window no larger than 8 MiB.
Truncation, checksum failures, trailing data, concatenated frames and a missing
final record newline roll back the import. Both forms have a 128 GiB decoded-input
safety ceiling, distinct from the final database budget. Progress reports every
100,000 input records include retained and omitted section counts.
The importer validates each bounded record's JSON syntax before decoding metadata
with the ordinary JSON module. Coordinate and node-reference arrays are read
directly into a reused native buffer, avoiding arbitrary-precision number trees
for geographic values. Coordinate conversion uses a private C numeric locale;
node IDs retain their exact positive 64-bit values. The existing 100,000-vertex
per-way ceiling remains, with a 128-level JSON nesting limit. Reordered and escaped
field names and last-value-wins duplicate fields retain their normal interpretation.
Input and junction passes report elapsed times separately from simplification.
Record validation or storage failures report the one-based input record number
and byte length before rolling back, allowing bounded diagnostic replays without
changing installed data. Unicode names, including leading combining marks, remain
valid metadata and do not cause river sections to be discarded.
After identifying shared junctions with disk-backed node counts, the
installer reduces stored centrelines with an eight-metre maximum displacement
budget, chosen conservatively from the finest regional shoreline trial tolerance.
This is a candidate detail target, not a claim of surveyed accuracy or a uniform
shoreline resolution. Geographic-axis distance uses a conservative 112 km per
degree bound, retaining extra detail at high latitudes. Junctions, mouths and chunk
endpoints remain fixed; small loops are not collapsed. The separate width filter
uses a user-selected three-metre minimum, retaining sections exactly three metres
wide. This is a coverage choice, not a claim that narrower sections can never be
visible at maximum zoom, nor a consequence
of the eight-metre simplification error ceiling. Only source ways with a usable
width below the cutoff are omitted. Wider sections of the same named river remain,
and no replacement segment bridges an omitted section. Rivers, streams, canals
and tidal channels use the same width rule; canal classification alone never
causes exclusion.

Width handling follows the [OSM width convention](https://wiki.openstreetmap.org/wiki/Key:width):
bare decimal values are metres. The importer also recognises explicit metre,
centimetre, millimetre, kilometre, foot, inch, yard and mile units, and feet/inches
notation. Estimated widths (`est_width`) cannot justify permanent exclusion.
Missing, malformed,
range-valued or unsupported widths remain unknown and are retained by this filter;
they are not inferred from the name or waterway class. A malformed explicit width
does not fall back to an estimate that could silently exclude the section.
The original source remains intact. New staging databases use selection-policy
version 3 and reject earlier resume checkpoints, avoiding a mixture of different
width selection rules. Existing installed datasets are not
filtered or rebuilt automatically; their omitted sections require source replay.
These tags describe whole OSM ways: detecting a narrowing within a way without
separate width tags would require further riverbank geometry analysis. Neither
tagged width nor inclusion in the globe establishes navigability.

Recorded widths and mapped water polygons can be supplied alongside the completed
centreline network. `globe_river_width_metres()` reads indexed `rivers_width`
metadata; zero means unknown, while invalid metadata fails the query.
`globe_river_banks()` streams spatially indexed polygons from `rivers_bank` and
`rivers_bank_bounds`, with an outer ring and its holes kept together. Its callback
borrows interleaved longitude/latitude coordinates and per-ring point counts only
for the duration of the call. Absent bank tables produce an empty successful
query; malformed geometry fails rather than publishing a partial overlay.

The optional `river_water` preparation tool accepts an OSM GeoJSON sequence or a
metadata-only OPL extract and creates a new, separate candidate database. It uses
the same strict width parser as centreline selection. GEOS validates bank polygons
and all mapped `natural=water` areas, including lakes, lagoons and reservoirs;
areas tagged only as wetlands are excluded. It clips valid polygons into
one-degree pieces at microdegree coordinate precision,
preserving islands. Geometry crossing the date line without being split first,
invalid polygons and oversized features are rejected. The tool never installs
the candidate or changes the original source. Like the existing coastline tools,
its build accepts `GEOS_CFLAGS`; GEOS is not a runtime Lab dependency.

The Lab projects recorded widths in metres into rounded ribbons, taking latitude
and segment direction into account. Widths below half a regional texture pixel
are omitted at that view; unknown widths retain the centreline fallback. Bank
polygons have consistent outer/hole winding and use a combined nonzero fill, so
islands remain land, overlapping water stays filled and adjoining pieces avoid
raster seams. Both photographic surface
tiles and the SVG fallback use these rules. A new surface cache generation
invalidates tiles made before width and bank support. These are display layers;
they do not change observer geography, jurisdictions or navigation calculations.
The initial auxiliary installation contains 13,412 matching recorded widths
worldwide and 1,240 mapped bank pieces in the Severn corridor, adding 2,064,384
bytes to the installed globe. Other regions still require their own bank data;
the reader does not infer worldwide polygon coverage from this regional import.
Source identities and coverage are retained in `rivers_water_source`.
The Cape Peninsula extension adds 852 open-water pieces and 331,776 bytes,
including the Zandvlei lagoon, Marina da Gama channels and Zeekoevlei. It uses
the general open-water selection rule, without special rendering cases for
individual towns or water bodies. Other regions still need mapped-water imports.

The Inari extension supplies 322 mapped water pieces, including the Juutuanjoki
connection and Lake Inari islands. The reviewed water outlines, widths, source provenance
and explicit survey coverage are bundled in `packaging/globe-db/mapped_water.sql`.
Fresh globe installations and managed-data revision 19 import this required package,
including upgrades through `make release` when Lab is installed. They require neither
the ignored preparation databases nor a separately installed river centreline network.
The package preserves 54,987 water pieces and 13,412 recorded widths across the reviewed
regions. Imports preserve other source features and centrelines; repeated imports do not
duplicate the packaged geometry. Missing or invalid package data fail the update and retain
the previously installed tables. `GLOBE_LAYER_RIVERS` also reports independently available
mapped-water geometry, and centreline enumeration then succeeds with no segments.

`globe_river_water_complete()` checks the optional
`rivers_water_coverage` integer R-tree for a complete survey enclosing the requested
window. `globe_river_water_coverage()` streams the indexed survey rectangles intersecting a
window, clipped into its longitude frame, including windows crossing the date line. Its
`globe_water_coverage_fn` visitor receives borrowed west, south, east and north degrees for
the duration of each call; false cancels the query. Rectangles may overlap and must be combined
as coverage, rather than accumulating opacity. Missing optional coverage yields an empty
successful enumeration; invalid data or more than 4096 intersections fail the query.
Only the explicitly surveyed portions may replace the coarse lake mask, restoring islands
and surrounding land even when a rendering tile is larger than the surveyed area. Remaining
portions retain ordinary overlays. Polygon bounds alone never establish completeness.
The query reads coverage metadata, not the water-polygon or image payloads, and keeps
the existing bounded rendering caches. This describes completeness of the imported mapped areas, not
a guarantee that every real water feature has been surveyed.

The Nykøbing Mors extension retains 256 mapped inland-water polygons after source review. These remain
additive overlays: inland-water coverage does not establish the extent of the sea
or replace the coastal shoreline.
Two additional surviving Danish ponds are supplied by OpenStreetMap ways 902239253
(Gårdbo Sø area) and 1139175080 (Sperring Sø area), retrieved through the public
OpenStreetMap API on 26 October 2026. Their individual mapped outlines are additive
water overlays; the much larger drained lakebeds remain land. The installed
`rivers_water_source` record retains the extract checksum and ODbL attribution.

The Limfjord and Zealand/Lolland extension adds 52,315 previously absent water pieces
from Geofabrik's Denmark extract dated 25 October 2026. Selection windows are
`[8,56.25,10.2,57.25]` and `[10.9,54.55,12.75,56.15]` (west, south, east, north);
whole intersecting mapped features and their island holes are retained. Existing
source identities are not duplicated. The unsupported Højriis permanent-lake polygon
and one sub-metre triangle that degenerates at microdegree precision are excluded.
These remain additive overlays, not a declaration of complete water coverage.
The source and filtered-extract checksums are retained in `rivers_water_source`.
Mapped areas smaller than a quarter pixel in a 2048-pixel surface tile are omitted
from that drawing request, keeping regional views within their response budget;
their geometry remains stored and becomes visible in closer views. Water colours
and centreline data are unchanged.

Photographic river tiles encode surveyed land separately from water and unknown
coverage. Within complete windows they use mapped polygons instead of width ribbons;
elsewhere the existing width and centreline rules remain. Surface cache generation 4
invalidates earlier encodings. The SVG fallback remains an additive water overlay.

Shortcuts are checked against retained segments and spatially indexed neighbouring
chunks, including across the date line. A bounded per-chunk cache decodes neighbours
once and reuses them across its shortcuts, avoiding repeated database
reads. It holds at most 128 chunks in each of three longitude frames (under 2 MiB).
If the whole-chunk envelope exceeds that capacity, queries fall back to individual
shortcut bounds; a crowded envelope alone does not prevent simplification.
Conflicts or more than 128 neighbours for an individual shortcut cause the affected
chunk to retain its original geometry. These checks do
not prove that a centreline stays within riverbanks: bank polygons remain a separate
acceptance requirement. Each chunk holds at most 257 points. Temporary node counts
are removed and the candidate is compacted before measuring its size. Metadata
records source and retained point totals and the storage tolerance; staging prints
the totals instead of extrapolating a worldwide size from incomplete export data.
Neither the PBF nor the complete network is held in application memory.
On 25 October, a 20,000-record source replay completed in 34.76 seconds with this
cache, compared with 69.81 seconds before it. All 18,815 output chunks had identical
coordinates, anchors and feature identities; both runs retained 565,772 points.
This measures the bounded replay, not an estimated completion time for the full
dataset. The nine focused river regressions also passed, including crowded-cache
fallback and date-line crossing checks. The full candidate subsequently completed
all 32,780,598 chunks, retaining 351,363,987 of 848,247,640 source points across
32,194,860 features. Its compacted encrypted size is 6,587,858,944 bytes. This
exceeded the former budget and prompted the approved increase to 7 GB.
Installation and verification completed on 26 October. The unencrypted installed
river layer occupies 6,553,923,584 bytes, including indexes. Metadata totals,
database integrity, seven regional renderings and the Lab HTTP endpoint passed;
pre-existing shorelines, photographs, countries and regional coverage were unchanged.
After compaction, staging rejects a candidate larger than 7,000,000,000 bytes.
The limit applies to the installed derivative, not temporary conversion files,
the retained source extract or the existing shoreline layer.

After geographic review, `globe-install-rivers` accepts the candidate path. It
opens unencrypted source and destination databases, validates every copied coordinate and anchor,
rebuilds spatial bounds and checks feature/point totals and storage-detail metadata.
Candidates without that metadata or with a tolerance above eight metres are rejected.
Publication also rejects an oversized source candidate and measures the destination
river tables as they are rebuilt: different database page sizes and index layouts
can change their footprint. The check counts newly occupied pages even
when they reuse free space, reserving two additional pages for shared header/schema
overhead. An over-budget replacement rolls back; unrelated shoreline pages are
not charged to the river budget. These checks enforce size, not coverage or
geographic correctness, and do not themselves select larger rivers. The checks
use 64-bit sizes; regressions use a smaller explicit private budget to exercise
rollback without allocating gigabytes and verify that production now accepts
layers exceeding the former 3.8 MB limit.
Only river tables are
replaced, in one transaction; failures preserve the previous river tables and
all unrelated shoreline data. It does not reinstall towns or almanac data.
Publication reports copied/total point counts beside its live progress bar; stored-river simplification
reports processed/total chunk counts, including its resumed checkpoint position. These are uncommitted
until the complete replacement passes validation. The
installation connection uses a bounded 64 MiB SQLite page cache.
Publication accepts river, stream, canal and tidal-channel centrelines. The optional native
`river_select` preparation target produces a smaller plaintext candidate containing only OSM
`waterway=river` features. It removes stream, canal and tidal-channel centrelines from that candidate;
it keeps every chunk, anchor and coordinate of each retained river, including tributaries and
narrow connecting reaches. Missing width information does not exclude a retained river.
This classification is a practical reduction in clutter, not a ranking of river importance or navigability.
Installing this candidate replaces the previous centreline tables; discarded rows are removed from the
installed dataset rather than hidden by a rendering filter. Existing mapped water areas and widths remain.

The prepared candidate and mapped-water inputs are kept in the ignored
`packaging/globe-db/source-cache/` directory, outside all build directories. This cache contains the
`rivers-main-8m.sqlite3` candidate, reviewed water-area databases and compact satellite preparation records;
`make clean` leaves them intact. The selected candidate retains source attribution, original point counts,
the eight-metre storage tolerance and its selection policy. River strokes do not establish channel width,
depth or navigability.

Display simplification should use zoom-dependent error bounds, preserve junctions
and shared boundaries. Finer derivatives require source geometry with sufficient detail;
the prepared candidate cannot recover discarded source coordinates. Fewer points must not erase narrow waterways
or disconnect river mouths from coastal water. Unconstrained B-spline interpolation is unsuitable:
smooth curves can cut across land or overshoot a bend. Any future curve fitting
must respect the source geometry's error bounds and connectivity; it is not a
substitute for missing coordinates. The new centreline reader implements bounded
deviation with fixed shared-node anchors; bank-crossing and water-area topology
validation remain separate work and are not implied by centreline simplification.

#### River display-detail target

The replacement river display should roughly match the new shoreline's detail
at the same zoom level, rather than drawing every extracted OSM vertex.
Retain the full-resolution source separately; simplify the stored candidate as
described above, not the extraction. Shoreline and river display levels share a spatial
error budget, constrained by screen scale. The Lab now passes the same tolerance,
the smaller viewport angular span divided by 2048, to both shoreline and river
display queries. `globe_river_display_segments()` keeps source geometry unchanged,
retains junctions and chunk endpoints, and bounds the deviation of omitted points.
Zero display tolerance requests the stored candidate geometry, not the unsimplified
OSM source. The shoreline's two-to-three-times
detail target is not a river vertex quota or an instruction to drop small rivers.

Keep confluences, river mouths, feature endpoints and regional boundaries fixed.
Simplify between these anchors, preserving bends and network connectivity.
Riverbank polygons must preserve waterways and their connections to coastal
water; do not simplify opposite banks independently if that can close a channel.
Reject candidates that cross banks, detach a tributary or alter a shared mouth.
Where these constraints require more points, retain them instead of forcing the
nominal detail budget. Close views can request a finer derived level through the
existing asynchronous regional-loading mechanism. Import, publication rollback
and shared-junction simplification have native regressions. Worldwide geographic
acceptance and installation are still pending; the withdrawn legacy dataset is
not re-enabled by these changes.

## Application loading and memory

MARS Lab requests regional water surfaces independently when longitude and latitude
spans are each at most 30°, without a fixed zoom cutoff. Mapped riverbanks and lakes
use their projected area to omit subpixel geometry. Windows spanning more than 6°
in either direction contain mapped water areas only, avoiding unbounded centreline
work; closer windows also include the usual river lines and recorded-width ribbons.
The shader does not hide a loaded water area merely because the camera zoom changes.
Movement is debounced;
obsolete requests are cancelled and late responses ignored. This mechanism
does not make withdrawn or uninstalled data available.

On a cache miss, native code supplies photographic crop rectangles and a bounded
river path. A dedicated browser worker composites a 2048 × 2048 regional photograph
with river cut-outs; WebGL fills these with the existing water palette and lighting, mixed with a
restrained local terrain tint to soften the river contrast against photographic tiles.
Photographs load alongside the river query and can be displayed before it finishes.
Completed river coverage replaces that preview at the same geographic cache address;
only completed surfaces are persisted.
The worker decodes one source photograph at a time and never processes the whole
network. The base globe stays visible throughout. Missing worker or photographic
support falls back to the independent river SVG overlay.

Completed raw RGBA pixels are cached in IndexedDB per browser and Lab origin, with at most
32 2048-square tiles, 16 MiB each and 512 MiB in total. Browser storage overhead is
additional. Least recently used entries are evicted. Pixels are stored premultiplied
and transferred directly to WebGL, without image decoding or rebuilding an ImageBitmap.
Disk reads and GPU uploads remain necessary; resident textures are reused directly.
The cache format upgrade discards older straight-alpha entries.
Database identities invalidate stale imagery, and cache hits avoid querying or
rasterising river geometry again. Denied or unavailable storage does not prevent
drawing. This cache does not replace or reduce the installed river database.

The browser retains up to four regional GPU textures (64 MiB), rebinding a matching
view without another upload. New destination loads protect the displayed texture.
Stable geographic bounds improve reuse across small camera changes. History keeps
the outgoing detail, and idle destination requests allow visible route coverage to load.
Travel prepares a broad destination overview before its close arrival tile. Retained
photographs remain visible during refinement; excessively magnified old raster strokes
fade until correctly scaled river coverage arrives.
Persistence runs in the worker after publication, yielding between pixel batches;
at most two extra canvases hold the active write and newest pending destination.
Older pending intermediate views may be skipped. Graphics drivers may retain freed
allocations internally. Towns remain resident and observer selection is
unaffected. This browser policy does not evict the separate native shoreline
cache or establish a memory budget for the planned road and building layers.

The Lab's WASM `lab_texture_cache` service uses native `dictionary_t` lookup and
LRU eviction for GPU and decoded-photo resources. `lab_globe_surface_bounds`
selects stable windows, and `lab_texture_premultiply` prepares small pixel batches.
Browser adapters retain only direct-indexed resource slots; IndexedDB operations
and GPU uploads remain browser-owned. Temporary upload allocations are additional
to the 64 MiB retained GPU working set.

River strokes use the same local water-colour sampling, lighting and water-only
fallback as sea and fjord fills. They do not invent surveyed channel widths or
change shoreline classification or observer corrections. See
[MARS Lab](mars-lab.md) for the other globe controls.

## Limitations

These layers are geographic planning data, not nautical charts. They cannot
establish safe navigation, water depth, legal access or surveyed coastal position.
Do not interpret a rendered waterway as proof that it is navigable.
