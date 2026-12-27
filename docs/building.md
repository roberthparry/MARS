# Building MARS

MARS uses `make` as its main build entry point. The supported and guaranteed
build target is Linux with GCC or Clang, using C17 with GNU extensions
(`-std=gnu17`). The root Makefile selects this dialect explicitly for native
programmes, test harnesses and WebAssembly assets; the README checker uses the
same dialect. VS Code's C/C++ configuration also selects `gnu17`, and Makefile
Tools obtains it from the actual compiler commands.

C17 includes the C11 facilities used by MARS: atomic operations, thread-local
storage, compile-time assertions and fundamental alignment through `max_align_t`.
The build does not rely on the compiler's default language version.

The independent Number implementation changes the binary layout of `number_t`.
Recompile MARS and its C consumers against the current headers and libraries;
objects built against the previous Number layout must be rebuilt together.

Make keeps compiler temporary files in the active build tree: `build/release/tmp`
or `build/debug/tmp`. It creates the directory before compilation and dependency
probes. An explicit `TMPDIR` still takes precedence. This avoids relying on spare
space in the system temporary filesystem during a large build.

Compiler dependencies are loaded only from the selected build's library, test
and application object directories. Archived builds, package staging trees and
other build modes do not contribute dependency rules or slow Make's start-up.

The native checker executables are replaced atomically after successful linking,
so the existing runner remains usable during a rebuild. A failed link leaves the
previous executable intact. `make test` stops immediately if its runner cannot
execute; ordinary test failures still allow the remaining suites and README
examples to run.

## Numerical runtime libraries

The default `make` builds `libmarsnum.a` and `libmarsnum.so` alongside the existing
`libmars.a` and `libmars.so`. Use `make marsnum-libs` to build just the static and
shared forms of the numerical runtime and their prerequisites. The outputs follow the selected build mode:

| Build mode | Static library | Shared library |
| --- | --- | --- |
| Default, or `DEBUG=0` | `build/release/libmarsnum.a` | `build/release/libmarsnum.so.0` |
| `DEBUG=1` | `build/debug/libmarsnum.a` | `build/debug/libmarsnum.so.0` |

Each shared build also creates the linker symlink `libmarsnum.so`. The `.so.0` suffix identifies the current
binary interface; incompatible interface changes require a new suffix and rebuilt applications.

This numerical runtime contains qfloat, qcomplex, number, string,
formatting and computation-control APIs, with array, dictionary, diagnostic and
basic file support. It uses the existing public headers and function names; numerical clients link
`libmarsnum`, while clients using full MARS and numerical APIs link both shared libraries. The symbolic expression engine,
matrix, equation, calculus, quantity, quaternion and plotting modules are excluded,
as are datetime, network, Lab application and almanac facilities. Use `libmars`
when those APIs are required. `libmarsnum` does not currently provide an infix input
parser or an RPN controller; these remain application responsibilities.

The shared library has soname `libmarsnum.so.0` and does not depend on `libmars.so`.
Full `libmars.so` depends on this same numerical runtime rather than defining a second copy of its code.
Its remaining modules supply symbolic, database, geographic and other full-MARS facilities. Full `libmars.a`
remains a complete static archive: a static application does not need to list a second MARS archive.
For a shared-library client, add the library directory with `-L`, link with
`-lmarsnum`, and make that directory available to the dynamic loader, for example
through a development `rpath` or an installed library search path. For a static
client, pass `libmarsnum.a` followed by `-lsodium -lm -pthread`, and `-lunistring`
when Unicode support is enabled. Its numerical arithmetic does not require GMP,
MPFR or MPC.

For a full shared client, use `-lmars -lmarsnum` after the object files. `libmars.so` also records its runtime
dependency on `libmarsnum.so.0`; both must be available beside one another or on the loader's search path.
Processes can share the library's read-only code pages; precision settings, calculation state and mutable caches
remain private to each process. Restart applications after replacing a compatible library.

Full `libmars` also links the system libcurl. Its indirect dependencies depend on
the distribution: the development machine's libcurl uses librtmp and GnuTLS,
which load GMP. This is separate from MARS's native numerical arithmetic and does
not require the GNU numerical development packages to build production MARS.

`libmarsnum` has no jurisdiction or database dependency and does not require
SQLCipher. Number masks, percentages, colours and Unicode formatting remain
available. Jurisdiction-based `currency` and `currency_*` presentations report
an unsupported-format error when only the numerical library is loaded; full `libmars` attaches those facilities
to the shared formatter when loaded. Basic
file stream, text, metadata and directory routines support output, preferences
and calculator assets; compression, encryption and database APIs are excluded.
Building or loading the numerical libraries
does not create an application or test database. The shared library has no curl
dependency, although the current native build still runs the common native
dependency checks described below.

`make install` installs both forms of the numerical library and the linker symlink into the configured library
directory alongside `libmars`; `make uninstall` removes them. Both honour
`DESTDIR` and the existing prefix settings. Independent static and shared client
regressions run with the native checker tests; the static fixture links the
whole archive to check references beyond the operations exercised at runtime.

## Native desktop calculator

`make marscalc`, also available as `make calculator`, builds the optional GTK 4
application at `tools/mars_calc/build/release/marscalc`. The window title is
**Mars Desktop Calculator**. `make calculator-run` launches it; `DEBUG=1`
selects the debug build. GTK 4.12 or newer development files are required;
on Ubuntu install them with `sudo apt install libgtk-4-dev`. The calculator
uses native widgets and links `libmarsnum`; it does not use WebKitGTK.
Its dependencies do not apply to an ordinary library build.

The numerical controller tests are included in `make test` and can be run
separately with `make -j1 test_calculator`, without GTK or a display.
They cover Undo/Redo across entry-mode changes and saved sessions, including
compatibility with older session files and interrupted-save recovery. Real
keyboard shortcuts and close/reopen behaviour are checked separately by
`make -j1 test_calculator_gui`; run test targets sequentially.
The shared test harness links full MARS for its test database and reporting;
this is separate from the desktop executable, which loads only `libmarsnum.so.0`
for its MARS facilities. The full-tree calculator build defaults to `CALC_LINK=shared`; `CALC_LINK=static`
embeds the numerical archive instead. Changing this setting relinks the executable automatically.
The shared build places a relative runtime symlink beside the executable and uses an `$ORIGIN` search path.
`make install-calculator` installs the shared runtime into `LIBDIR` with a shared build; removing just the
calculator leaves that common library available to other applications. Independent static and shared library clients also run
without full MARS or a database dependency.
The first prototype's entry modes, precision behaviour, skins, limitations
and accompanying README output are described in the
[Marscalc guide](marscalc.md), with screenshots and worked examples. The
[design notes](design-notes/desktop-calculator.md) cover the native implementation.

`make install-marscalc` installs the executable, desktop launcher, SVG dock icon and palette
assets using `PREFIX`, `DATADIR` and `DESTDIR`. `make uninstall-marscalc`
removes those files. The earlier `install-calculator` and `uninstall-calculator`
target names remain aliases for the same operations. For a per-user installation,
use `make install-marscalc PREFIX="$HOME/.local"`. The build copies palettes and artwork from the maintained
Lab assets rather than retaining a second source catalogue. Developers can
override `CALC_GTK_PKG_CONFIG` for a separate native SDK and
`MARS_CALCULATOR_ASSETS` at runtime for a relocated asset directory.
GTK development files are required when compiling or relinking the calculator;
installing an up-to-date build only requires the runtime libraries.

`make -j1 package-marscalc` builds a native Debian binary package in
`build/packages/marscalc/`, using a fresh calculator-only build with `/usr` as
its installation prefix. It requires `dpkg-dev`, `binutils` and
`desktop-file-utils` in addition to the calculator development packages;
`lintian` enables the optional package audit. `PACKAGE_VERSION` defaults to
`0.1.0-1`; the output on amd64 is `marscalc_0.1.0-1_amd64.deb`.
The package declares its runtime dependencies and includes desktop resources and licence
metadata, with `libmarsnum.a` embedded in the executable. The build and package
contain no requirement for full MARS, SQLCipher or HTTP support. See the
[Marscalc packaging instructions](marscalc.md#debian-and-ubuntu-packages) for
installation, version overrides and switching from a manual installation.

`make -j1 snap-marscalc` builds a lean GTK Snap using native packaging tools and
the prepared Ubuntu 24.04 SDK, without the full GNOME content runtime. Its only
shared base is `core24`. See the [Snap build and validation details](marscalc.md#lean-snap-package).

`make -j1 release-marscalc` coordinates the complete calculator-only release:
both Ubuntu installers from one source snapshot, sequential GUI verification,
installed-package checks, fresh screenshots, notices, release notes, checksums
and a reviewable archive. It uses prepared, disposable Ubuntu userspaces and
never installs on the host or publishes the result. `make check-marscalc-release`
checks those environment paths first. See the [release configuration](marscalc.md#automated-release)
for the SDK/runtime requirements and Make variables.

## Requirements

### SQLCipher version and database features

MARS links to SQLCipher, including for plaintext databases. Updating the separate
`sqlite3` programme or SQLite development package does not update that library.
Use a SQLCipher development build whose embedded SQLite and headers are version
3.27.0 or newer, with FTS5, the Unicode tokenizer's `remove_diacritics 2` option
and window functions enabled. FTS5 is optional at build time, so a recent version
number alone does not establish that the library is suitable.

**SQLCipher version baseline: 4.1.0 or newer.** The upstream
[SQLCipher 4.1.0 release](https://discuss.zetetic.net/t/sqlcipher-4-1-0-release/3490)
includes SQLite 3.27.2, meeting the minimum SQLite version above.
**Verified build: SQLCipher 4.13.0 with SQLite 3.51.2.** The version baseline
does not replace the FTS5 and window-function requirements: distribution packages
can omit optional features, so the dependency probe checks the actual linked library.

`make check-sqlcipher-deps` compiles and runs a small probe using the same
`SQLCIPHER_CFLAGS`, `SQLCIPHER_LIBS` and linker flags as the build. It prints the
SQLCipher version, embedded SQLite runtime version and SQLite header version,
then exercises the required search and window-function SQL in an in-memory
database. It rejects SQLCipher releases older than 4.1.0, SQLite runtimes or
headers older than 3.27.0, and builds missing required features. The `sqlcipher`
command-line programme is not needed.
`make check-native-deps` and `make check-deps` include this probe.
`make release` runs the native dependency gate before compliance or compilation,
and database installation/update targets check it before changing installed data.
Release prints the successful SQLCipher/SQLite version summary once; its recursive phases still run the checks
but suppress repeated success messages. Failures always retain version details and repair instructions.
On failure, the build prints the Debian/Ubuntu commands below to install the
verified release with the required features, including when Lab is already installed.

On Debian/Ubuntu, the development package is `libsqlcipher-dev`. An older
distribution may require a newer SQLCipher package or a source build with
`SQLITE_ENABLE_FTS5`; upgrading to another build without FTS5 will still fail
the feature probe. After selecting the upgraded library and matching headers,
run `make check-native-deps` before retrying `make release`.

#### Updating SQLCipher on Debian or Ubuntu

If the probe reports SQLCipher 4.5.6 with SQLite 3.44.2 but `no such module: fts5`,
the version is sufficient; that particular library was built without FTS5.
Reinstalling the same distribution package will not add it. The following commands
build the verified SQLCipher 4.13.0 release with FTS5 and R-tree support on the
computer reporting the failure. They follow the
[upstream Linux build requirements](https://www.zetetic.net/sqlcipher/sqlcipher-linux-community/).

Close MARS Lab before replacing its shared library. Install the build prerequisites:

```sh
sudo apt update
sudo apt install build-essential git pkg-config libssl-dev tcl-dev
```

APT reports the packages installed or already current. Then build and install:

```sh
(
    set -eu
    sqlcipher_build=$(mktemp -d)
    trap 'rm -rf "$sqlcipher_build"' EXIT
    git clone --depth 1 --branch v4.13.0 \
        https://github.com/sqlcipher/sqlcipher.git "$sqlcipher_build/source"
    cd "$sqlcipher_build/source"
    ./configure --prefix=/usr/local --libdir=/usr/local/lib \
        --includedir=/usr/local/include/sqlcipher --disable-tcl \
        --with-tempstore=yes --enable-fts5 --enable-rtree \
        CFLAGS="-O2 -DSQLITE_HAS_CODEC -DSQLITE_EXTRA_INIT=sqlcipher_extra_init -DSQLITE_EXTRA_SHUTDOWN=sqlcipher_extra_shutdown" \
        LDFLAGS="-lcrypto"
    make -j2 libsqlite3.DLL.basename=libsqlcipher \
        LDFLAGS.libsqlite3.soname=-Wl,-soname,libsqlcipher.so.0 so
    sudo make -j1 libsqlite3.DLL.basename=libsqlcipher \
        LDFLAGS.libsqlite3.soname=-Wl,-soname,libsqlcipher.so.0 install-dll install-headers
    sudo install -d /usr/local/lib/pkgconfig
    sed -e 's/^Name: SQLite$/Name: SQLCipher/' \
        -e 's/-lsqlite3/-lsqlcipher/g' sqlite3.pc \
        | sudo tee /usr/local/lib/pkgconfig/sqlcipher.pc >/dev/null
    sudo ldconfig
)
```

The build reports `SQLITE_ENABLE_FTS5` and `SQLITE_ENABLE_RTREE` among its feature
flags. It installs `libsqlcipher.so` and its versioned links under `/usr/local/lib`,
headers under `/usr/local/include/sqlcipher`, and `sqlcipher.pc` under
`/usr/local/lib/pkgconfig`. The explicit library name and installation targets
avoid installing SQLCipher as the ordinary `libsqlite3` library. The distribution's
SQLCipher package remains installed; the source build takes precedence for MARS.
The temporary source and build files are removed when the subshell exits.

From the MARS checkout, select the new package metadata and check the library:

```sh
export PKG_CONFIG_PATH="/usr/local/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
make check-native-deps
```

The SQLCipher part of the successful output is:

```text
SQLCipher 4.13.0 community; SQLite runtime 3.51.2; SQLite headers 3.51.2.
SQLCipher version and required SQL features verified.
```

After the checks pass, run `make release` in that same terminal and restart Lab.
If the probe still reports the old version, run
`pkg-config --variable=pcfiledir sqlcipher`; it should print
`/usr/local/lib/pkgconfig`. Explicit `SQLCIPHER_CFLAGS`, `SQLCIPHER_LIBS`,
`LD_LIBRARY_PATH` or `LD_PRELOAD` overrides can select a different library and
must agree with this installation.

### Native maintenance applications

`tools/mars_checks` owns the repository's compliance, public-distribution,
Markdown API-coverage and executable README-example checks, measured file
coverage reports, release evidence and source-policy audits. Its subcommands are
`compliance`, `public-distribution`, `markdown-api`, `readme-examples`,
`file-coverage`, `release-evidence` and `source-policy`;
`--help` lists their options. Existing root Make check targets call this application.
The compliance command normally requires its control files in the Git index;
`--allow-untracked` supports checking a new working tree before its first commit.
`COMPLIANCE_ARGS=--allow-untracked` passes that option through `make check-compliance`.

`tools/mars_config` owns the `almanac`, `jurisdiction` and `weather` installation
subcommands and the `locales` calendar-name SQL generator. Existing
`install-almanac-db`, `install-jurisdiction-db` and
`install-mars-lab` targets call it. Configuration uses `string_t` for literal
parsing, the file module for filesystem operations and the database module for
SQLCipher access. It does not invoke a shell to interpret credentials.
`make configure-mars` creates or migrates the encrypted application configuration;
`make release` runs it before preparing databases when MARS Lab is installed.
The desktop key store holds its random key and may ask for an unlock or initial
setup. No separate MARS password is required. The small `mars.json` locator and
the `settings` and `paths` commands are described in the
[Lab configuration guide](mars-lab.md#configuration-and-relocatable-resources).
The `locales` command regenerates or verifies the maintained seed from pinned
inputs under `tools/mars_config/data/`; see the
[jurisdiction guide](jurisdiction.md) for its options and data provenance.

The native configurator keeps encrypted settings access in a separate process during
content-database work. The helper retains SQLCipher memory protection and the desktop
key-store connection; copied settings and automatic path updates use a bounded private
socket. Large plaintext image buffers therefore do not inherit SQLCipher's process-wide
memory locking. An unavailable helper fails settings access without decrypting locally.

Database installers build and validate private staged databases before publishing
them. Existing databases and saved configuration are retained when validation
fails. Database and configuration publication uses separate atomic renames with
rollback on reported errors; the pair is not a crash-atomic filesystem
transaction. Run installations serially and close database consumers first.
For a one-time full re-import on the next `make release`, set the saved
`MARS_RELEASE_DB_REIMPORT` setting to `1`. Release fully reimports the globe, almanac and
jurisdiction databases in that order. The existing plaintext globe's packaged geography
and photograph tables are recreated in one SQLite transaction: every source photograph is
validated and inserted again, including images whose digests have not changed. Rivers,
prepared photographic blocks and custom tables stay on their existing pages, avoiding a
large preservation copy. SQLite's durable rollback journal protects the complete reimport;
failure or interruption restores the previous committed state. The almanac and jurisdiction
installers publish fresh replacement files. The saved stage
advances only after success, so retrying a failed release resumes at the unfinished
database. Completion clears the request. Settings, calendar choices and Lab history
are preserved. This request is also honoured by `make update-mars-db`. The globe reimport
needs rollback-journal space for replaced content, but no duplicate of the retained image-block
tables. Discarded photograph pages are reused and the rollback journal is removed after commit.
Live source-byte progress bars and elapsed-time indicators distinguish measured
imports from work without a known total. Every measured bar displays completed/total counts with the
appropriate unit: bytes processed, tiles imported, files prepared, river chunks processed, river points copied
or calendar days generated. Source bytes are counted as they are processed, including the final line of a SQL
file without a newline; read-ahead bytes are not reported as completed work. Redirected output receives periodic
status lines instead of terminal animation. The desktop installer also labels
its stages; progress never claims successful completion after a failed stage.
Interactive terminals use smooth UTF-8 block bars with blank space for unfinished work and a Braille activity spinner,
with a green ✓ on completion or a red ✗ on failure. Animation updates four times
per second independently of database work. Unknown totals use a moving solid block,
and redirected logs retain plain periodic status lines without terminal escapes.
Measured bars retain an animated activity marker while a single item is being processed. After enough
observations, they show an approximate remaining time for the current source. Measured item stages also show
the current segment and its elapsed time as `; segment 1/351 (Corsica) - 16s` when its region is known.
Image and prepared-block imports obtain the name directly from the catalogue; acquisition and tile-number
suffixes are omitted. Globe preservation shows the table being copied in parentheses instead of a region.
Stages without either name leave the parentheses out. The index identifies the segment currently
processing; the timer starts at the source's beginning or the preceding segment's completion. Each tile or source
is one segment; preserved globe rows use batches of 4,096, including a shorter final batch. Bulk table copies are
one segment. Byte-only stages omit an unknown segment total. Estimates reset when the source changes or a resumed
count moves backwards.
A full count awaiting stage completion is identified explicitly. Unmeasured stages
state that no intermediate count is available; a reporting heartbeat alone does not prove that work is advancing.
Expensive photograph preparation, import, finalisation and rollback stages explain their work above the live
line. Extra timing detail is omitted when it cannot fit beside the counts on a narrow terminal.
Full SQLite globe-integrity scans also show a live elapsed-time indicator and explain that no intermediate
item count is available; scanning large copied tables and indexes can take several minutes.
Photographic updates report table preparation before removing the previous image
tables, then image import and finalisation. Preparation stays animated with elapsed
time during blocking SQLite work; it has no estimated percentage. Image import shows the number of validated,
inserted PNGs against the manifest total alongside the bar and percentage. The count includes global images
and regional tiles, advances only after a successful insertion, and remains visible during finalisation.
Managed updates also report the final database commit or restoration after a failure.
Compatible photographic updates from globe revision 16 retain validated PNG rows with matching dimensions,
encoded lengths and content digests. Only changed or new photographs are read and inserted; the complete
coverage index and provenance manifest are refreshed in the same transaction. The progress bar counts tiles
checked, including retained rows. A small regional upgrade therefore avoids copying the whole image database.
The explicit integrity check still reads and validates every installed photograph.
A current installed catalogue remains usable when optional preparation sources are unavailable.
Older plaintext photographic globe migrations build a replacement beside the installed database. They copy the
non-image tables and preserve their rowids, indexes, views, triggers, sequence counters and database metadata,
then import the verified photographs once into new pages. The source is writer-locked until publication.
Rowid tables copy in single-pass batches: SQLite reports the inserted count and final rowid, avoiding a preliminary
scan over each batch's large data pages. Source and destination row counts are still checked.
The replacement uses 64 KiB pages, a bounded 64 MiB main cache and an 8 MiB source cache; rollback journalling
and full commit synchronisation remain enabled. The completed file is synchronised and atomically renamed
into place. Failure leaves the installed file unchanged. This needs temporary space for the complete replacement,
but avoids journalling and rewriting the previous multi-gigabyte image catalogue. Each imported tile is validated;
publication checks table counts, stored image lengths and foreign keys without rehashing all image bytes again.
Other bulk map updates use a bounded 16 MiB page cache. Discarding public image and river tables temporarily
disables SQLite's secure erasure, then restores its previous setting. Private settings protection is unchanged.
Packaged SQL steps name the operation being performed, such as adding island
locations or updating subdivision membership and location defaults. Import traces
identify the corresponding packaged SQL filename.

For import diagnostics, set `MARS_CONFIG_IMPORT_TRACE=1` when running an
installer. It reports bounded-source byte counts and wall/CPU timings, separating
native SQL processing from importer parsing and I/O. Diagnostic source labels are
allowlisted; the trace does not print credentials or SQL contents. SQLCipher's
memory-protection settings remain enabled.

Each application has one Makefile, public-to-tool headers under `include/`,
responsibility-specific `src/` subdirectories and C tests under its own `tests/`.
The root `native-checks` and `native-config` targets build the applications;
running Make in either application directory delegates to the same root graph.
Executables and object files live in that application's `build/release/` or
`build/debug/`, with test binaries beneath `build/<mode>/tests/`. These generated
directories are ignored by Git. The source and test directories are not ignored.

The root build first prepares the static MARS library required by these tools,
then builds both maintenance applications before the shared library, Labs,
scratch programs, benchmarks and test executables. The `native-tools` target
groups this bootstrap stage. Explicit order-only dependencies preserve this
ordering with parallel Make without causing unnecessary rebuilds.

Standalone examples under `scratch/` are optional: normal `make`, `make release`
and `make debug` do not build their executables. Use `make scratch` to build all
of them, or `make scratch/<name>` to build one. Their sources remain part of the
documentation regression tests, which compile and exercise the examples directly.

### Compiler and libraries

Build tools:

- GCC or Clang on Linux
- `make`
- `ar`
- standard C library headers
- the standalone native TypeScript 7 compiler (`tsc`) for browser assets in the default build

Required libraries:

- `libm`
- pthreads (`-pthread` during both compilation and linking; checked by `make check-deps`)
- SQLCipher
- Zstandard, with the streaming `ZSTD_compressStream2` API
- libsodium, with the XChaCha20-Poly1305 secretstream API
- libcurl 7.86.0 or newer, with HTTPS, HTTP/2, WS/WSS and thread-safe global initialisation

Optional libraries:

- libunistring, enabled by default with `ENABLE_UNISTRING=1`
- GMP, MPFR and MPC for explicitly requested reference benchmarks

On Debian/Ubuntu, install the packaged requirements used by the default build with:

```sh
sudo apt install build-essential pkg-config clang lld wasi-libc libsqlcipher-dev libunistring-dev libzstd-dev libsodium-dev zlib1g-dev libcurl4-openssl-dev libssl-dev
```

Install the [standalone native TypeScript compiler](#native-typescript-compiler)
separately, with `tsc` on PATH, or set the Make variable `TSC` to its absolute
path. Node.js and npm are not required. `LAB_TSC` can override the compiler for
MARS Lab alone.

If you disable libunistring support, it is not required:

```sh
sudo apt install build-essential pkg-config clang lld wasi-libc libsqlcipher-dev libzstd-dev libsodium-dev zlib1g-dev libcurl4-openssl-dev libssl-dev
make ENABLE_UNISTRING=0
```

Builds automatically check the required development headers and link libraries
before compiling or linking. This covers default, debug, release and test builds,
including direct object and executable targets and parallel builds. The check
does not force otherwise current artefacts to rebuild. You can also run it alone:

```sh
make check-deps
```

The general dependency check also verifies that each configured TypeScript
compiler can run and reports version 7 or newer. After checking the C development
libraries, both native TypeScript compilers and the WASM C library/toolchain, it prints the compiler versions
and the successful WebAssembly probe, followed by
`All dependency checks passed (C development libraries, native TypeScript compilers and WebAssembly runtime).`
This final confirmation appears only if every check succeeds. It returns a
non-zero status with installation or path guidance when
a compiler is missing, unusable or too old. These failures print the native
compiler installation commands described below. Compilation and typechecking
targets perform the same check before invoking the compiler.

If a required C dependency is missing, the check prints the Debian/Ubuntu package
name to install, for example `sudo apt install libsqlcipher-dev`. For library-only
work, `make check-native-deps` checks just these C dependencies and is quiet on
success. Native library, maintenance-tool and database-installation targets use
that narrower check and do not require TypeScript.

For file-module test coverage, `make -j1 coverage-file` additionally requires
`gcov` from the GCC toolchain and `gzip`. The native `mars_checks file-coverage`
command reads GCC's compressed JSON reports. It reports measured execution
coverage and enforces minimums; see the
[file testing guide](file.md#coverage-and-failure-path-tests) for details.

### Native TypeScript compiler

The [Ubuntu `node-typescript` package](https://packages.ubuntu.com/resolute/node-typescript)
is the older, Node.js-based compiler, not the standalone native compiler used
by this build. Installing it would introduce the runtime that MARS does not need.
Use Microsoft's [native TypeScript 7.0.2 release](https://github.com/microsoft/typescript-go/releases/tag/typescript/v7.0.2)
instead.

Run `make typescript-install-help` to print copyable installation commands. On
Linux x86-64 and ARM64, these begin with `sudo apt install ca-certificates curl tar`
for the download and extraction tools. The remaining commands download the
matching official archive, verify its published SHA-256 checksum, retain the
compiler together with its declaration files under
`$HOME/.local/lib/typescript/7.0.2`, and create `$HOME/.local/bin/tsc`.
Other platforms receive the official release link so the appropriate archive
can be selected. No installation command runs during dependency checks or when
requesting help; the user chooses whether to execute the printed instructions.

The commands are for a new per-user installation. They refuse to replace an
existing version directory or `tsc` entry. If the compiler is already installed,
use `TSC=/absolute/path/to/tsc` or correct PATH instead of reinstalling it.
The printed `export PATH` command makes `$HOME/.local/bin` visible in the current
shell; ensure it is also on PATH in future sessions. Finish with `make check-deps`,
which reports the configured compiler versions and confirms that all dependency
checks passed on success.

### HTTP transport dependency

The [HTTP module](http.md) uses system libcurl. Install the development package
`libcurl4-openssl-dev`, not merely the runtime library. Make queries the
`libcurl` pkg-config record and falls back to `-lcurl` if unavailable.
`CURL_CFLAGS` and `CURL_LIBS` can override discovery for non-standard installs.
Static archive consumers must also link libcurl and its transitive dependencies.
`make check-curl-deps` compiles and runs a transport probe against the same linked
libcurl as MARS. It checks header/runtime versions, TLS, thread-safe global
initialisation, HTTP/2, WS/WSS protocols and WebSocket URL configuration without
contacting a server. `make check-native-deps`, `make check-deps` and `make release`
include this check. Exported WebSocket API symbols alone are insufficient: some
distribution builds provide the symbols while disabling the protocol.
Success is silent; a failure identifies the missing capability, reports the
runtime and header versions, and prints the upgrade commands below.
The ordinary HTTP tests use native C loopback fixtures; they do not contact
external services. The fixture executable is built in
`tests/build/<mode>/http/fixtures/` and links OpenSSL for HTTPS and mutual TLS.
Install `libssl-dev` on Debian/Ubuntu; `check-http-fixture-deps` verifies its
headers and link libraries. `HTTP_FIXTURE_CFLAGS` and `HTTP_FIXTURE_LIBS` may
override pkg-config discovery. This is a test dependency, not an additional
public MARS link requirement.
The WebSocket API needs a libcurl build with ws/wss enabled; unary gRPC needs
HTTP/2 support. The runtime reports missing protocol support explicitly.
The same native fixture supplies WebSocket and HTTP/2/gRPC peers, including
deliberately malformed replies. Protocol Buffers encoding is native C and adds
no external dependency.
Recent libcurl releases are recommended; the protocol tests were verified with
libcurl 8.18.0. Older distribution packages may need upgrading or rebuilding
with these optional protocol features enabled.

The [webserver module](webserver.md) uses Linux sockets and adds no dependency.
The verified libcurl build uses nghttp2 for HTTP/2, including unary gRPC; nghttp2
is a transitive client dependency, not a web-server library. Building libcurl
itself with this backend requires `libnghttp2-dev` on Debian/Ubuntu; building
MARS against an already configured libcurl does not require direct nghttp2
headers or linker flags. Both projects are acknowledged in the
[third-party notices](../THIRD_PARTY_NOTICES.md) and
[dependency inventory](../DEPENDENCIES.spdx).
The web-server tests and example need loopback sockets and process creation; they do
not need internet access. Source, header and test discovery includes the module
automatically. Run `make -j1 test_webserver` for its dedicated suite.

#### Updating libcurl on Debian or Ubuntu

On the affected computer, first try the distribution update:

```sh
sudo apt update
sudo apt install --only-upgrade libcurl4-openssl-dev
make check-curl-deps
```

Output when the linked runtime has every required capability: no output; exit
status zero. Otherwise, the check reports the missing features and repair steps.
WebSocket support became enabled by default in
[curl 8.11.0](https://curl.se/ch/8.11.0.html), but its availability depends on the
library's build options. If the distribution still lacks WS/WSS, close MARS Lab
and build the official curl 8.23.0 release with the required features. The
following commands install under `/usr/local`, retain distribution packages,
verify the downloaded archive's SHA-256, and remove the temporary source tree:

```sh
sudo apt install build-essential pkg-config curl ca-certificates xz-utils libssl-dev libnghttp2-dev libpsl-dev zlib1g-dev
(
    set -eu
    curl_build=$(mktemp -d)
    trap 'rm -rf "$curl_build"' EXIT
    curl -fL https://curl.se/download/curl-8.23.0.tar.xz -o "$curl_build/curl.tar.xz"
    printf '%s  %s\n' '8dadd7d2536a314f982ad05a651b713f426bf7d02cc2c76cffb9796f2218e6c5' "$curl_build/curl.tar.xz" | sha256sum -c -
    tar -xJf "$curl_build/curl.tar.xz" -C "$curl_build"
    cd "$curl_build/curl-8.23.0"
    ./configure --prefix=/usr/local --libdir=/usr/local/lib \
        --with-openssl --with-nghttp2 --with-libpsl --enable-websockets \
        --enable-threaded-resolver --enable-shared --disable-static
    make -j2
    sudo make -j1 install
    sudo ldconfig
)
export PKG_CONFIG_PATH="/usr/local/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
make check-curl-deps
```

Expected output includes `OK` from the checksum check and the configure/build
progress; the final MARS dependency check is silent on success. These commands
follow curl's [source installation guide](https://curl.se/docs/install.html).
`make curl-install-help` prints the same commands without downloading or
installing anything.

After the feature check passes, rebuild and rerun the HTTP tests:

```sh
make release
make -j1 test_http
```

Expected outcome: the release completes and the HTTP cases pass, including the
local WebSocket README example. Updating only the `curl` executable does not
update the library MARS links. When using a different installation prefix, set
`CURL_CFLAGS`, `CURL_LIBS` and the runtime library path consistently, then rerun
the probe. No test is skipped because the linked library is missing a feature.

### File compression and encryption dependencies

Native PNG encoding in the image module requires zlib development files
(`zlib1g-dev` on Debian/Ubuntu). The dependency checker verifies its headers and
link library for every native build. PNG regression fixtures also use system
zlib independently. The WASM image module uses its portable C codec without
JavaScript or external codec imports.

The Makefile requires Zstandard and libsodium for the file module's streaming
compression and authenticated encryption APIs. Applications invoke these APIs
explicitly; existing file operations do not automatically compress or encrypt.

Install the development packages `libzstd-dev` and `libsodium-dev`, not just
their runtime libraries. Install `pkg-config` for library discovery: MARS queries
the `libzstd` and `libsodium` package records for compiler and linker flags.
If those records are unavailable, it falls back to `-lzstd` and `-lsodium`
and the compiler's standard header search paths. For non-standard installation
prefixes, configure `PKG_CONFIG_PATH` before invoking Make.

`make check-deps` compiles and links probes for Zstandard streaming compression
and libsodium secretstream, reporting the relevant development package if
either is unavailable. This is a build-availability check, not a compression
or cryptographic correctness test. A successful check produces no diagnostic
output and exits with status zero.

Both libraries are included in the shared-library and test link commands.
Applications linking the static MARS archive must also link its dependencies,
including Zstandard and libsodium. Neither the `zstd` command-line tool nor a
separate encryption command-line program is required.

See the [file guide](file.md#compression-encryption-and-object-storage)
for API behaviour and examples, and the
[third-party notices](../THIRD_PARTY_NOTICES.md) for redistribution information.

MARS Lab's native C calculation modes are linked into its server executable;
isolated child instances run them with `--worker MODE`, without scratch binaries.
Starting and using the Lab does not require Python. TeX rendering uses `latex`
and `dvisvgm`; building its C/WebAssembly browser module requires Clang and LLD's
`wasm-ld` linker and the `wasi-libc` maths headers and archive, even when GCC
builds the native library and server.
Database and weather configuration use the native `mars_config` application,
linked directly to SQLCipher; installation needs neither Python nor the SQLCipher
command-line programme. To install the rendering and WebAssembly prerequisites:

```sh
sudo apt install texlive-latex-base dvisvgm clang lld wasi-libc
make check-lab-deps
```

With these dependencies installed, the check includes this successful probe:

```text
MARS Lab WebAssembly compile/link probe passed.
```

Run `make check-lab-wasm-deps` to check only the WebAssembly toolchain. Set
`LAB_WASM_CC` and `LAB_WASM_LD` to select versioned compiler and linker executables.
The probe checks viewport maths, memory and string functions as well as compilation and linking.
For a non-packaged WASI libc installation, set `LAB_WASM_INCLUDE` to its header
directory and `LAB_WASM_LIBC` to its `libc.a` archive. The defaults are
`/usr/include/wasm32-wasi` and `/usr/lib/wasm32-wasi/libc.a`.
The toolchain is needed at build time, not to run an already-built browser module.

The browser, codec and image WebAssembly modules reserve a 256 KiB C stack before
their static data. Solid-axis projection needs more than the linker's default
64 KiB; placing the stack first also makes an overflow trap before it can damage
resident menus or allocator state. This reservation is included in the existing
module memory limits.

The Lab builds both `lab_browser.wasm` for the page and `lab_codec.wasm` for
background response decoding in `tools/mars_lab/build/<mode>/wasm/`. The normal
Lab build includes both; neither needs Emscripten, shared-memory WASM threads or
a WASI host runtime. The page module statically links the required maths routines;
the codec module links memory routines only. Keep the executable, browser adapters and WASM assets
together when deploying a build, then restart the Lab and reload the page.
Module Worker support is required for responses of at least 128 KiB; failure to
start the worker is reported rather than silently blocking the browser thread.
See the [Lab guide](mars-lab.md) and [third-party notices](../THIRD_PARTY_NOTICES.md).

### Inspecting WebAssembly assembly

To generate Clang's per-source WebAssembly assembly listings without building or
restarting the native server, run:

```sh
make -s -j1 lab-wasm-asm
```

Output:

```text
MARS Lab WebAssembly compile/link probe passed.
MARS Lab WebAssembly assembly: tools/mars_lab/build/release/wasm/src/
```

Each C module produces a matching `.s` file, such as
`tools/mars_lab/build/release/wasm/src/lab_surface_math.s`. Add `DEBUG=1` to use
`build/debug/wasm/src/`; both configurations use the same optimised WASM flags
and source-specific include paths as their normal object builds. The Lab-local equivalent is
`make -C tools/mars_lab wasm-asm`.

These are pre-link WebAssembly instructions, not native CPU assembly or the
final linked module's WAT representation. Listings have their own `.s.d` header
dependencies, remain optional in normal builds, are ignored by Git, and are
removed with the other Lab build artefacts by `make clean` or `make clean-lab`.

## Common Targets

Default release build, libraries, native maintenance applications, MARS Lab
and its WebAssembly assets, tests, and registered benchmarks:

```sh
make
```

Release build:

```sh
make release
```

Debug build:

```sh
make debug
```

Clean build outputs:

```sh
make clean
```

This removes `build`, `tests/build` and application build outputs. Installed databases, packaged
textures and the ignored geographic source cache at `packaging/globe-db/source-cache/` are retained.
Keep long-running geographic inputs and accepted candidates in that cache rather than in `build`.
Stop the running Lab before cleaning; its executable and browser assets are build outputs.

Install headers and libraries:

```sh
sudo make install
```

Check development libraries, configured TypeScript compilers and the WASM C library/toolchain before building:

```sh
make check-deps
```

Check development libraries and MARS Lab TypeScript, TeX rendering and WebAssembly tools:

```sh
make check-lab-deps
```

By default, installation uses:

```text
PREFIX=/usr/local
LIBDIR=$(PREFIX)/lib
INCLUDEDIR=$(PREFIX)/include
DOCDIR=$(PREFIX)/share/doc/mars
```

That places libraries in `/usr/local/lib` and public headers in
`/usr/local/include/mars`. The MARS licence, third-party notices, SPDX
dependency inventory, licensing policy, privacy notice, almanac and visual
provenance records, and compliance status are installed in
`/usr/local/share/doc/mars`, so they remain with packaged installations.
Public header filenames follow `<module>-t.h`, for example `string-t.h`,
`regex-t.h` and `file-t.h`; their guards use `MARS_<MODULE>_H`. Include these
names from the installed `mars` directory (or add that directory to your
compiler's include search path). This is a source-level rename: earlier header
names are no longer supplied as compatibility wrappers. Public type and function
names are unchanged. Private implementation headers are not installed.
Public headers are included normally, without implementation-mode or private-access
macros; their declarations are the same for library implementations and consumers.

Private implementation headers require an explicit `MARS_<MODULE>_INTERNAL_ACCESS`
definition immediately before each include, including nested includes and authorised
white-box tests. Their checks reject accidental access; ordinary include guards only
prevent duplicate declarations. Controlled cross-module façades have their own access
macros and grant access to the owning header after checking them. An editor may open
a private header directly, but IntelliSense mode does not waive checks for includes
from a translation unit. These macros document dependencies, not security boundaries.
The native checker suite discovers private headers and runs positive, negative and
editor-mode compiler probes for each one before its README examples.

Override paths as needed:

```sh
make install PREFIX=/opt/mars
make install DESTDIR=/tmp/package-root PREFIX=/usr
```

Install the desktop MARS Lab launcher with:

```sh
make install-mars-lab
```

During development, the Makefile can manage the local Lab process without a
manual `pgrep` and `kill` cycle:

```sh
make mars-lab
make mars-lab-stop
make mars-lab-restart
```

```text
MARS Lab (native C) running at http://127.0.0.1:<port>/
Stopped MARS Lab.
MARS Lab (native C) running at http://127.0.0.1:<port>/
```

`make mars-lab-restart` stops a Lab process belonging to the current user,
rebuilds the server and browser assets when necessary and launches it again.
`make mars-lab` performs the same native server and built-in calculation-mode build check
before starting the browser client; the installed desktop launcher starts the
native executable directly.

The native Lab server and its calculation workers dynamically link to the matching
`libmars.so`, which loads the same `libmarsnum.so.0` used directly by Marscalc.
The build places relative links to both libraries beside the executable; its
`$ORIGIN` runtime search path finds that library independently of the working
directory, without `LD_LIBRARY_PATH` or a system-wide installation. Keep the build
tree together, or copy the executable and both resolved shared libraries together
when relocating them. Rebuild for API or ABI changes and restart Lab after updating
the library; an existing process continues using its loaded copy. Browser
WebAssembly modules remain separate builds and do not load the native shared library.

The database-only targets `make install-mars-db` and `make uninstall-mars-db` are
listed in `make help`. When MARS Lab is installed, `make release` also installs any
missing databases and applies pending updates to existing ones, preserving their other
data and settings. `make update-mars-db` performs this database preparation separately.
The uninstall target removes the three configured databases and their SQLite sidecars,
including custom database paths. Configuration, Lab history, weather settings and
river-processing checkpoints are preserved. Stop the Lab before uninstalling databases.

New content databases default to plaintext; existing encrypted databases retain
their keys. The jurisdiction installer records its selected database location,
with `~/.mars/jurisdiction/mars_jurisdiction_rules.db` as the default. MARS supplies no shared
WeatherAPI account or key. If the installer creates their own WeatherAPI
account and chooses to enable weather lookups, that account's key is stored in
encrypted `mars.db` after setup. The small `mars.json` file locates this configuration store.
Reinstalling replaces the selected jurisdiction database and updates its settings transactionally,
preserving unrelated settings and saved Lab state.
Each lookup sends the configured key, selected date,
latitude and longitude from the local MARS Lab server to WeatherAPI.com over
HTTPS; the key is not sent to the browser. MARS does not cache or persist the
weather response, although the date and coordinates remain in private local
Lab state so that its inputs can be restored. The displayed weather is general,
probabilistic information and must not be the sole basis for safety-critical
decisions. See the [MARS privacy notice](privacy.md),
[WeatherAPI privacy policy](https://www.weatherapi.com/privacy.aspx) and
[WeatherAPI terms](https://www.weatherapi.com/terms.aspx).

Remove installed MARS files:

```sh
sudo make uninstall
```

Run the full test suite:

```sh
make test
```

The normal build also runs `check-native-numeric-boundaries`. This guard checks
both source references and undefined object symbols to ensure that the qfloat
and qcomplex modules do not include MPFR/MPC headers or call their APIs directly.
Bessel Y/I/K and Struve H/L deliberately delegate through the public number API;
their kernels use native arithmetic inside the number module. GMP, MPFR and MPC
are confined to explicitly requested reference benchmarks. Ordinary test targets use
stored expected values, native identities and application contracts. The retained
live-oracle cases run with `make -j1 bench-reference-tests`; their objects and executables
use separate benchmark directories. `make check-reference-deps` checks these optional
development packages without adding them to native or calculator dependency checks.
The guard checks the qfloat/qcomplex source boundary:

```sh
make check-native-numeric-boundaries
```

Run a single module's selected tests afresh, with detailed per-test output:

```sh
make test_expression
make test_matrix
make test_integrator
```

Run the integrator benchmark:

```sh
make bench_integrator
```

Run the symbolic `expr` matrix benchmark:

```sh
make bench_matrix_expr
```

See [`benchmarks.md`](./benchmarks.md) for notes on output units and current
sample results.

Show the target summary:

```sh
make help
```

## Notes

- Run commands from the repository root.
- The code uses C17 with intentional GNU C extensions such as
  `__attribute__`, so GCC or Clang is required.
- The Linux system toolchain is the supported path; MSVC/Windows builds are not
  currently guaranteed.
- `libm`, pthreads, SQLCipher, Zstandard, libsodium and libcurl are required.
- `libunistring` is optional but enabled by default through `ENABLE_UNISTRING=1`.
- `make install` installs MARS headers and libraries only. It does not install
  external dependencies such as SQLCipher, Zstandard, libsodium, libcurl or libunistring;
  install those through your OS package manager before building MARS.
- Benchmarks are discovered automatically from `bench/bench_*.c`.
- Current benchmark targets include `bench_integrator` and
  `bench_matrix_expr`.
- The build currently adds `include/`, `src/`, `tests/`, and `tests/include/`
  to the compiler search path so project modules and tests can share internal
  headers.
  External consumers should treat only `include/` as public API.
