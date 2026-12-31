# Marscalc — Mars Desktop Calculator

Marscalc is a native desktop scientific calculator built with GTK 4 and the
`libmarsnum` numerical runtime. It offers Infix and Reverse Polish Notation (RPN),
adjustable multiprecision arithmetic, real and complex numbers, exact fractions
and the same fourteen skins as MARS Lab. Close it normally and reopen to continue
with the same calculation, stack, memory and unfinished entry.

`libmarsnum` uses MARS's native [number module](number.md) for exact integers,
rational fractions and multiprecision real and complex arithmetic. Production
calculator builds do not require GMP, MPFR or MPC. Those libraries remain available
as independent references in optional verification and comparative benchmarks;
their earlier role is retained in the [third-party notices](../THIRD_PARTY_NOTICES.md).

[![Marscalc's compact full keypad in its default Saturn skin, RPN mode and 97-digit precision](images/marscalc/startup-saturn.png)](images/marscalc/startup-saturn.png)

The screenshots show the current native application with isolated settings.
The main views contain the actual calculated results; the menu images are
framed to the visible popover. Click an image to inspect its original resolution.

## Build, launch and install

On Ubuntu, install the development files with `sudo apt install libgtk-4-dev`.
GTK 4.12 or newer is required for building; an up-to-date executable can be
installed using the runtime libraries alone. The calculator's other development
packages are `build-essential`, `pkg-config`, `libunistring-dev` and
`libsodium-dev`. GMP, MPFR and MPC development packages are needed only when
requesting the optional reference checks. Install `librsvg2-common`
for SVG icons and skins when building on a minimal system. Its build does not require
SQLCipher, libcurl or the Lab tools. See [Building](building.md) for the wider project.
These requirements describe current source builds; published installers retain
the dependencies recorded for their own build.

From the project root:

| Command | Result |
| --- | --- |
| `make marscalc` | Builds `tools/mars_calc/build/release/marscalc`. |
| `make calculator-run` | Builds and opens the calculator directly from the project. |
| `make install-marscalc PREFIX="$HOME/.local"` | Installs the calculator, shared skin assets, application launcher and dock icon for your account. |
| `sudo make install-marscalc` | Installs system-wide under the default `/usr/local` prefix. |
| `make uninstall-marscalc PREFIX="$HOME/.local"` | Removes the per-user installation. |
| `make -j1 package-marscalc` | Builds `build/packages/marscalc/marscalc_0.1.0-1_amd64.deb` on amd64. |
| `make -j1 source-marscalc` | Creates `build/packages/marscalc/marscalc-0.1.0.tar.xz` with the calculator's standalone build sources. |
| `make -j1 snap-marscalc` | Builds and verifies the Snap, source archive, checksums and installation notes in `build/packages/marscalc-snap/assets/`. |

After installation, open **Mars Desktop Calculator** from Applications and pin
it to the dock if desired. Normal launches bring the existing calculator window
forward. An explicit `MARS_CALCULATOR_CONFIG` profile permits a separate instance.
The installed copy needs updating after a rebuild;
the project copy launched by `make calculator-run` needs no installation.
Close and reopen a running calculator to load application or stylesheet changes.

## Help and About

The **?** menu sits beside the settings cog in the title bar. It contains
**Help…**, **Keyboard shortcuts…** and **About Marscalc…**. **F1** opens Help;
the settings menu continues to contain calculator settings.
The circled question mark follows the skin's colour and stays the same across desktop icon themes.

**How to use this Help** is the first topic and opens initially. It contains a
screenshot of the actual Help window with that topic selected, including a few
nested copies of the same screenshot. This is one packaged still image; opening
Help or changing skins does not capture or refresh it. The topic explains navigation, search, practising
beside the calculator, interactive examples and answer reveals, then describes
the function reference and its **bold green ✓** indicators. A tick includes
shortcuts reached through **Inv**, **Hyp** or both; the function entry states
which modifiers to select. No tick means there is no shortcut on the current
keypad, while the function remains available through **ƒ(x)** or typed input.
The still image uses the Saturn skin and fills the available page width while
preserving its proportions. Surrounding controls follow your selected skin.
Developers can regenerate the packaged image with `make calculator-help-image`;
this runs only the native screenshot tool and also updates the guide's Help image.
`make calculator-shortcuts-image` similarly refreshes the keyboard-page screenshot
without running a test suite.
`make calculator-infix-image` captures the Infix walkthrough's single display.

Help is an offline, resizable window with topics for RPN and Infix, the stack,
functions and constants, fractions, percentages, DMS, precision, replay, memory
and saved sessions. Search matches topic text and the function reference without
regard to case. The reference uses the same catalogue as the calculator, including
aliases and functions currently on the keypad. Selecting **Keyboard shortcuts…**
opens that topic directly and clears an earlier search. Escape closes the window;
reopening it retains its size and current topic for this application session.
Headings retain the skin's accent colour when focused. Help text can be selected
and copied manually; changing topics does not automatically select a heading.
Help is non-modal: the calculator stays usable while the guide is open. Place
the windows side by side and click the calculator before typing practice inputs.
**Precision and replay** includes a draggable practice slider with a live
digits/bits readout. It uses the same track-click, drag and keyboard behaviour
as Settings and affects only the demonstration. To change working precision,
use the slider or custom entry in the calculator's Settings.
The shortcuts page names the symbol to type and shows neutral keycaps under
**UK keyboard example**, with separate modifiers such as **Ctrl + C**. Each
symbol keycap shows the shifted character above the unshifted character—for
example, `+` above `=` and `*` above `8`. The used legend is brighter; the other
is muted. All keycaps have the same height, including modifiers and single-label
keys. Single labels are centred in both directions; two-character legends are
centred together as a group. UK examples show **Shift + =** for `+`, **Shift + 8** for `*`,
**Shift + 6** for `^`, **Shift + 1** for `!` and **Shift + 5** for `%`.
These are illustrative UK chords, rather than detected or universal key mappings.
On other layouts, use whichever combination types the indicated symbol.
The page follows the calculator's current entry mode and updates while Help is
open. In **Infix**, arithmetic characters and postfix **!** are inserted into
the expression; **Enter** evaluates it. Parentheses, selection, paste, Backspace
and Delete are shown, with examples such as `2+3*4`, `5!` and `sin(pi/2)`.
The physical **=** key types a character; use **Enter** to evaluate, or click
the calculator's **=** button. **%** immediately toggles percentage presentation
in either mode. In **RPN**, arithmetic and factorial apply immediately, and
Enter commits a pending operand or duplicates X when there is no pending entry.
In either mode, **Ctrl+Z** undoes a transaction and **Ctrl+Shift+Z** or **Ctrl+Y**
redoes it. Both histories survive reopening; changing entry mode is not a transaction.
The main Enter key works; a separate
numeric keypad is optional. F1 may require Fn when it shares a device or media
key. Keys and descriptions retain separate columns when the window is narrowed.
The topic pages illustrate controls with the calculator's existing keypad styles.
Title-bar indicators and the settings cog reuse the same native controls as the
calculator, preserving their text size and button outlines. They follow the
selected skin and wrap to fit the Help window, including on GTK 4.14. Multi-key
illustrations retain compact rows and reserve their wrapped height before the
following text; they are explanatory illustrations rather than working calculator keys.
Getting started follows the selected entry mode, including when it changes while
Help is open. Infix shows expression entry; RPN shows operand-first sequences and
explains that constant keys push values onto the stack.
Both modes state the expression represented by each introductory calculation:
`2 + (3 × 4) = 14` and `2 + (3 × i) = 2 + 3i`. The grouping makes clear which
operands each operation combines.
The worked-example topic also follows the mode: **Key sequence entry** in Infix,
or **RPN and the stack** in RPN. Switching modes updates its navigation title,
instructions, snapshots and practice answers, restarting the walkthrough at its first step.
All Help topics follow the selected mode, including the opening page, memory,
saved sessions, precision/replay, keyboard shortcuts and function-reference
introduction. Infix instructions and search entries omit stack terminology;
RPN retains its operand and stack explanations.

Each reference entry explains the operation and shows its keypad caption alongside
the typed call, for example **Γ** beside `gamma(x)` or **Φ(z)** beside `normal_cdf(x)`.
A **bold green ✓** marks functions available from the current keypad, including
all Inv, Hyp and combined Inv/Hyp functions even before those modifiers are
selected. Otherwise no indicator is shown. Ticks for optional keys follow window
resizing. The reference gives the required modifier settings, Infix instructions
and the RPN operand sequence, including argument order for multi-argument functions.
Search accepts keypad captions and descriptions as well as function names.

[![Marscalc's searchable offline Help and topic navigation](images/marscalc/help.png)](images/marscalc/help.png)

[![Keyboard shortcuts with aligned keycaps and wrapping descriptions](images/marscalc/shortcuts.png)](images/marscalc/shortcuts.png)

To see the following view, open **? → Help…** and enter `normal_cdf` in the
search box. Matching results appear under **Function reference**; the other
topics are hidden until you clear the search. This screenshot uses the Earth
skin and RPN mode, with the Φ(z) keypad shortcut available.

[![Help searched for normal_cdf in the Earth skin, showing its function-reference entry and green keypad tick](images/marscalc/functions.png)](images/marscalc/functions.png)

About names Rob Parry as the creator and copyright holder, alongside the selected
skin's icon, source build identifier, licence and project link. **Credits** names
MARS as the native numerical engine and groups desktop, supporting-library and
data acknowledgements. Development-only numerical references and earlier backends
remain acknowledged in the distributed notices.
The artwork entry is brief: skin artwork is adapted from
NASA, ESA and other credited sources. Full image credits, source links and adaptation
details are retained in the [distributed copyright notice](../packaging/marscalc/copyright),
installed under `share/doc/marscalc/copyright` beneath the installation prefix.
The SVGs retain their source descriptions; the original photographs are not bundled.
Its **System** page includes the executable location, GTK version
and native MARS arithmetic engine. The supporting system libraries retain their own licences;
the About window's MIT licence identifies Marscalc itself.
A build identifier ending in `-modified` indicates uncommitted changes to tracked
files at build time.
This distinguishes the installed copy from a project build. Help and About follow
skin changes while open and do not alter the calculation or saved session.
About uses compact themed tabs with the current page highlighted. Opening it
focuses the current tab, leaving its text unselected; text remains selectable for copying.

[![About Marscalc with the themed icon and source build identifier](images/marscalc/about.png)](images/marscalc/about.png)

## Debian and Ubuntu packages

`make -j1 package-marscalc` creates an APT-installable `.deb` for the build
machine's native architecture and installed system-library versions. Packaging
also needs `dpkg-dev`, `binutils` and `desktop-file-utils`. If `lintian` is
available, the target audits the result and refuses to publish a package with
Lintian errors. It reports when that optional audit is unavailable.

The default package version is **0.1.0-1**. Set `PACKAGE_VERSION` to select
another Debian version, and `PACKAGE_DIR` to change the output directory.
For example, `make -j1 package-marscalc PACKAGE_VERSION=0.1.1-1` produces
`build/packages/marscalc/marscalc_0.1.1-1_amd64.deb` on amd64.
Download filenames replace `~`, `+` and any remaining `:` with dots so GitHub
keeps their names on upload. The Debian package's embedded version is unchanged:
version `0.1.0-1~ubuntu24.04` downloads as `marscalc_0.1.0-1.ubuntu24.04_amd64.deb`.
The release target uses those filenames consistently in installation notes,
checksums, installed-package verification and the final bundle.

The target builds in an isolated temporary directory with Debian hardening
flags, installs into a staging tree under `/usr`, and generates runtime
dependencies from the actual executable. Sound-library dependencies are
explicit because the application loads them dynamically. The SVG loader is
also a required dependency so icons and skins render on minimal installations. The package contains
the executable, skins, icon, launcher, offline Help, keypad sound, manual page
and licence notices. It embeds `libmarsnum.a`; no separate MARS library package,
database, test history, preferences or saved calculation is included.

On amd64, `sudo apt install ./build/packages/marscalc/marscalc_0.1.0-1_amd64.deb`
installs the package and its required runtime libraries. `sudo apt remove marscalc`
removes its installed files, leaving your own preferences and saved calculation.
An existing `~/.local/bin/marscalc` or `/usr/local/bin/marscalc` may take precedence
over `/usr/bin/marscalc`; retire that earlier manual installation when switching
to package-managed releases. Build on each supported Ubuntu or Debian release
to obtain dependencies suitable for that release. Creating a package does not
install it, publish it or configure an APT repository.

`make -j1 source-marscalc` exports a calculator-only source archive, including its
numerical support code, required shared interfaces, skins, Help resources,
generators, native GUI checks and licence notices. Its root Makefile builds
without the rest of MARS. The included `README.md` provides the public repository's
front page, with screenshots, installation instructions and a request for feedback.
Its maintained template is `packaging/marscalc/README.github`; the exporter includes
the two enlarged scientific-keypad screenshots from `docs/images/marscalc/`, including
the RPN stack and multiprecision complex values. These images use the available page width
and link to their original resolutions. The `README.txt` gives
the Ubuntu prerequisites and build, package and GUI-verification commands. Set `SOURCE_VERSION` for the
upstream version and `SOURCE_PACKAGE_DIR` for the output directory.

The source archive contains `SOURCE-SHA256SUMS` for its source and resource files.
`SOURCE-REVISION` derives an identity from that manifest and supplies the About
window's build identifier, including when no Git checkout is present. Release
packages should be built from this exported tree so the executable and published
sources have the same snapshot identity. Keep distinct package filenames and
supported-Ubuntu labels for builds made against different distribution versions.
Prepare the packages, source archive, checksums and installation notes locally,
then publish them together after reviewing the release contents.

### Automated release

`make -j1 release-marscalc` performs the complete local Ubuntu release workflow.
It exports one calculator-only snapshot, builds both amd64 installers, runs the
native GUI suite sequentially on Ubuntu 24.04, then captures the current keypad,
Help and About windows. Each installer is installed and exercised in its disposable
Ubuntu userspace, including all fourteen skins, numerical sanity checks, source
identity, runtime dependencies and installed notices. Installed numerical checks
include complex Lambert W round trips on the principal, minus-one and numbered
branches. Lintian and attachment
checksums must pass before the candidate replaces the preceding release.
Interrupting a release gives the active phase one second to stop, then terminates its remaining child group.
The preceding candidate remains intact. Child build and SDK overrides are removed without changing the
coordinator's own environment.

The default output is `build/releases/marscalc-0.1.0/`. Progress starts with `RELEASE:`;
successful output ends with `Release ready:`, the output directory and its
manifest-derived source identity. The directory contains `assets/`, `screenshots/`,
`logs/`, installation and validation notes, and `marscalc-0.1.0-release.tar.xz` with
its SHA-256 sidecar. Only `assets/` and optional screenshots are publication
attachments. Nothing is committed, tagged, uploaded or published by the target.

When refreshing an existing pre-release under the same version, replace all
seven attachments together and use the regenerated `RELEASE-NOTES.txt` as the
GitHub release description. `INSTALL.txt` uses `apt install --reinstall` so an
existing installation with the same package version is replaced. Publish the
matching calculator-only source snapshot to its repository and keep the
pre-release tag aligned with that snapshot, so GitHub's automatically generated
source downloads agree with the attached source archive and installers.

The prepared Ubuntu roots must already contain their prerequisites. The target
does not download operating systems, install host packages or run memory tools.
It requires Bubblewrap (`bwrap`) and uses read-only build namespaces, temporary
desktop data and writable disposable roots only for package installation.
The 24.04 SDK needs the calculator development and Debian packaging packages,
Lintian and the native GUI-test prerequisites listed below. The 26.04 runtime
root needs the calculator dependencies, `xvfb`, `xauth` and fonts. APT must have
provisioned these dependencies beforehand; installation verification uses dpkg.

| Make variable | Purpose and default |
| :-- | :-- |
| `CALC_RELEASE_VERSION` | Upstream version; defaults to `SOURCE_VERSION` (`0.1.0`). |
| `CALC_RELEASE_REVISION` | Debian revision before the Ubuntu suffix; defaults to `1`. |
| `CALC_RELEASE_DIR` | Final directory; defaults to `build/releases/marscalc-<version>`. |
| `CALC_RELEASE_WORK` | Build work; defaults to `third_party/marscalc-release-work.tmp/automated`. |
| `CALC_RELEASE_24_ROOT` | Disposable 24.04 SDK/runtime; defaults to `third_party/marscalc-release-work.tmp/ubuntu24`. |
| `CALC_RELEASE_26_ROOT` | Disposable 26.04 runtime; defaults to `third_party/marscalc-release-work.tmp/ubuntu26`. |
| `CALC_RELEASE_26_BUILD_ROOT` | Optional 26.04 SDK; otherwise the host must itself be Ubuntu 26.04. Its build still runs in a read-only namespace. |
| `CALC_RELEASE_JOBS` | Compilation jobs, from 1 to 64; defaults to 2. All tests use one job. |
| `CALC_RELEASE_EPOCH` | Reproducible archive timestamp; uses `SOURCE_DATE_EPOCH`, or the last commit timestamp. |

`make check-marscalc-release` checks the configured versions and prerequisite
paths without exporting or building a release. It prints `Release prerequisites:
ready` when those checks pass. `make -j1 test_marscalc_release` verifies rejection
of unsafe/mismatched configurations, host-installation refusal, concurrent-run
locking and preservation of an existing release when export fails.

The target retains failed staging directories and build work for diagnosis.
It also retains the preceding completed candidate at the printed backup path.
Locks are released automatically if the coordinator exits. Review and remove
old work and backups when no longer needed. Existing release directories are
replaced only when they contain the expected release metadata; ordinary
directories are rejected. A failed run leaves the current candidate in place.

## Lean Snap package

Calculator catalogue generators and distribution utilities live in
`tools/mars_calc/tools/`, with their shared internal declarations in
`tools/mars_calc/internal/`. Distribution regression tests live in
`tools/mars_calc/tests/packaging/`; installer recipes and metadata remain in
`packaging/marscalc/`. The standalone source archive preserves this layout.

`make -j1 snap-marscalc` prepares a local amd64 Snap candidate using the native
`snap pack` command. It does not need Snapcraft or Python. The build uses a
read-only Ubuntu 24.04 SDK and the mounted `core24` base, reusing the prepared
release environment described above. `make check-marscalc-snap` prints
`Snap prerequisites: ready` when those prerequisites are available.

A fresh installation opens with Saturn, RPN, 97 digits (320 bits) and Stack
enabled. Its compact 830 × 942 window shows the full keypad. Existing saved
settings, Stack visibility and window dimensions take precedence on updates.

The package bundles GTK and its required support libraries, fonts, icons, SVG
loading, keypad sound and all fourteen skins. It has no dependency on the full
GNOME, Mesa or shared theme content runtimes. The only shared base is `core24`.
The calculator uses Cairo rendering. The Snap defaults to the tested X11 backend,
using Xwayland on a Wayland desktop, and the bundled Adwaita cursor theme at 24
pixels. Its launcher supplies the cursor lookup path, avoiding unavailable host
themes inside confinement. Explicit `GDK_BACKEND`, `XCURSOR_THEME`, `XCURSOR_SIZE`
and `XCURSOR_PATH` overrides are preserved. This does not change the native
installation's backend or the desktop's cursor preferences.
Calculations and built-in Help need no
network connection; the Snap declares no network plug.
Its private Fontconfig file addresses bundled fonts relative to itself, without
mounting over the desktop interface's font directories.

| Setting | Default or purpose |
| --- | --- |
| `CALC_SNAP_VERSION` | `0.1.0-snap`; retained for unpublished rebuilds unless a version change is explicitly requested. |
| `CALC_SNAP_DIR` | `build/packages/marscalc-snap`; completed downloads appear in its `assets` subdirectory. |
| `CALC_SNAP_ROOT` | Prepared Ubuntu 24.04 SDK under `third_party/marscalc-release-work.tmp/ubuntu24`. |
| `CALC_SNAP_BASE` | `/snap/core24/current`, used to exclude base-provided libraries and verify the result. |

The resulting downloads include `marscalc_0.1.0-snap_amd64.snap`, a calculator
source archive, checksums, installation notes, validation details and the exact
bundled binary/source package inventory. The runtime also contains each bundled
package's copyright record and the applicable common licence texts. The source
archive contains calculator/support code and the build tools; Ubuntu library
sources are separate and identified by that inventory.

Repeated builds replace the candidate using these same filenames and regenerate
the checksums. The target does not advance the version or add another suffix.

Metadata declares strict confinement and development grade. The build validates
the metadata and runs the calculator's GUI smoke checks, including all skins and
saved-session tests, against the lean runtime and `core24` on a private X11
display. This reproduces the declared filesystem layouts but does not replace
testing an installed Snap under snapd/AppArmor and the desktop audio server.
The X11 backend was checked interactively on an Ubuntu Wayland desktop; native
Wayland mode remains an explicit development override. Installation checks remain
necessary before Store publication.

Store metadata uses the complete desktop-file ID `org.mars.marscalc.desktop`,
matching the file staged under `meta/gui/`; the build checks this relationship
before packing. The session D-Bus name remains `org.mars.marscalc`, without the
desktop-file suffix. These declarations preserve dock grouping and GTK
single-instance activation. The Store may require approval for the desktop
interface's `desktop-file-ids` attribute and the `calculator-bus` session D-Bus
slot. A successful local build does not grant that approval.

The target also checks real pointer-wheel scrolling throughout the stack, and
Help's practice formulas, interactive examples and
mode-dependent instructions against the Ubuntu 24.04 GTK runtime. To run only
the native Help checks during development, use `make -j1 test_calculator_gui_help`;
use `make -j1 test_calculator_gui_display` for display geometry and wheel-event checks.

The build neither installs nor publishes anything. `INSTALL.txt` gives the
local unsigned-package installation command. Snap preferences and saved sessions
live under `~/snap/marscalc/current/.config/marscalc/`, separately from a native
installation's files. Snap updates retain that private revision-managed state.
Do not replace the published Ubuntu release downloads with this development
candidate; Store registration and publication are separate steps.

## Entering numbers and expressions

There is one display. It shows your entry while you type and the answer after
evaluation. Use either the keypad or the keyboard. You can enter parentheses,
function calls, complex numbers and scientific notation directly.

With Stack hidden, the display is **120px** high, leaving room to read and edit
expressions without squeezing the answer into a narrow strip. It uses the same compact **17px** text and result
layout as stack-mode Ans, without the register-label column. A complex result
uses one line when the complete value fits comfortably, otherwise one line for each visible component;
a purely imaginary result omits the zero real part. Results are vertically centred without reducing the
answer area's height. Long components
scroll horizontally rather than wrapping. The italic *i* follows a short
imaginary component, with a right-edge marker while its inline unit is off-screen.
Hold **Shift** and turn the mouse wheel anywhere within the display to scroll
horizontally. With Stack visible, this moves the stack and Ans together; plain
wheel scrolling retains its normal vertical behaviour.

[![Compact standalone complex answer in the Saturn skin, with one line per component](images/marscalc/answer-saturn.png)](images/marscalc/answer-saturn.png)

**0–9**, the decimal point and **±** form a brighter number-entry block with
larger, heavier labels. Its background uses the selected skin's secondary accent;
constants and function buttons keep their own styling.

[![The Saturn skin with a distinct number-entry block and the expanded scientific shortcuts](images/marscalc/numeric-saturn.png)](images/marscalc/numeric-saturn.png)

To enter **1 × 10⁻¹²²** using the keypad, press **1**, **EE**, **1**, **2**, **2**,
then **±**. The editable display shows **`1e-122`**, meaning **1 × 10⁻¹²²**;
here `e` introduces the power-of-ten exponent. Press **Enter** or **=** to
use the number. You can also type **`1.0e-122`** using the keyboard.
In both Infix and RPN, **±** changes the exponent sign while the cursor is in
that exponent; press it again to restore a positive exponent. Elsewhere, it
negates the whole value. EE starts `1e` when the entry is empty.
The display retains the selected precision, so an inexact value can show more
digits than the short scientific notation used here.

**The on-screen `e` key inserts Euler's constant.** The **exp** key computes
the exponential function. **EE** enters the power-of-ten exponent of a number.

### Infix mode

Click the header's **RPN** indicator to select **INFIX**, or choose Infix in
Settings. Enter an expression in its usual mathematical
order and press **=** or **Enter**. Multiplication precedes addition, and
parentheses control grouping. For example, `2+3*4` displays **14**.

After an answer, typing a number starts a new entry. Pressing an arithmetic
operator continues from the stored answer. Every function button inserts a call
for input that follows it: **sin** inserts `sin(` and **√x** inserts `sqrt(`.
This rule also applies after **=**: the function starts a new entry and does not
automatically use the previous answer. Functions with several arguments follow
the same rule; enter their arguments in the stated order.

To take the square root of an answer, press **0.5 → = → √x → ans → ) → =**.
The new expression is `sqrt(ans)` and the answer is **≈0.707106781187**.
Explicit `ans` uses the full stored answer rather than its rounded display digits.

The exceptions are mathematical operators: **+ − × ÷ ^ !**. The **x²** key
simply inserts `^2`, and **xʸ** inserts `^`. Ordinary precedence determines
their operands; no button inserts grouping around earlier input. For example,
**2 → + → 3 → x² → =** displays **11**, whereas **( → 2 → + → 3 → ) → x² → =**
displays **25**. Selecting text replaces it with the inserted characters, as with
ordinary typing. **AC** clears the entry and memory, leaving a blank display
with the cursor at the beginning.

Constant buttons insert **π**, **e**, **i**, **φ**, **γ**, **G** or **ζ(3)** into
the Infix expression. They retain their mathematical identities, including
after saving and reopening. **=** evaluates the expression and shows a decimal
answer at the selected precision; **ans** refers to the stored numerical answer.
Adjacent operands receive an explicit multiplication operator when a constant
button is used. For example, **sin → π → ÷ → 2 → ) → =** in RAD shows
`sin(π/2)` while entering, then `1.0` after evaluation.
Copying a complete pending expression preserves canonical constant names so
it can be pasted back without losing identities; selected text copies exactly as shown.

Stack controls, including Swap and Drop, appear only in RPN mode. Infix keeps
the memory, clear and copy controls available.

### RPN mode

Click the header's **INFIX** indicator to select **RPN**, or choose it in
Settings. Infix means that an operator sits between its operands, as in `2 + 3`;
RPN enters the operands before the operation. Binary
operations use the next-to-top value as the left operand and the top value as
the right operand.

For one divided by two, press **1 → Enter → 2 → ÷**. The answer is **0.5**.
You do not need a second Enter before ÷: the pending entry and operation are
committed together. Pressing Enter with no pending entry duplicates the top
operand.
The same applies to functions: **2 → x²** displays **4** directly, and in DEG mode
**30 → sin** gives **0.5**. Enter is unnecessary before either function.

[![RPN mode in the Neptune skin, displaying one half as 50 percent](images/marscalc/rpn-neptune.png)](images/marscalc/rpn-neptune.png)

**Stack** switches on a compact register grid above the pinned entry/result pane.
Its narrow header column shows **X** at the bottom, **Y** above it, then **Z** and
**T**. Register labels and values use 14px text, roughly 20% smaller than Ans. Display fonts use whole-pixel sizes.
Deeper levels use **R5**, **R6**, and so on, in the same smaller type.
A small gap and a divider in the skin's colours separate the stack from Ans.
Real values occupy one line. Short complex values also share one line, such as **0.25 + 0.2*i***;
longer values use two, with the real component above the signed imaginary component.
The layout follows the available width when resizing. Precision changes prepare the new register layout
before it is displayed, keeping the rows and scroll position stable from the first frame.
Purely imaginary values use one line,
such as **2*i*** or **−*i***, without a zero real line
or a leading plus. An italic *i* follows the imaginary number. When that inline *i* is
off-screen, a marker at the right remains visible instead. The register label
spans both lines. Unused T, Z, Y and X values remain blank, including when the
stack is empty. There is no vertical scrollbar for four or fewer operands;
larger stacks scroll vertically when they overflow. Turn the mouse wheel anywhere
over the stack, including its register labels, numbers and right-hand gutter, to
browse older or newer entries. This also works with Ubuntu 24.04's GTK runtime.
Shift-wheel retains horizontal scrolling, and scrolling over Ans does not move the stack.
One shared horizontal scrollbar at the bottom moves stack and answer values together when needed,
leaving register names fixed.
Stack values retain their full selected precision even when some trailing digits
are off-screen. **X** and **Ans** use the same rounding and fit rule, with Ans slightly bolder.
GTK centres the complete answer vertically using its native alignment. Result text has no vertical padding or
centring margins; pending entries retain their ordinary editing padding.
Both the total display height and Ans area's height stay fixed
when changing between one-line and two-line results. Individual register rows can become shorter,
leaving unused space between X and Ans. There is no stack vertical scrollbar while the rows fit,
including when that gap is present. Use the
shared horizontal scrollbar to reveal any remaining digits.
The number module advertises the result's display category independently of its storage.
`cos(0)` displays as **1.0**, and `gamma(5)` as **24.0**; integer operations keep whole-number output,
such as **120** for `5!`, **55** for `fibonacci(10)` and **7** for `partition(5)`.
Exact arithmetic retains integer/fraction categories: `2^3` displays **8**, and `2^-1` displays **0.5**
or **½** with Frac selected. A floating operand gives floating display, so `2.0^3` displays **8.0**.
Floating zeros such as `sin(pi)` display as **0.0**, while integer zero displays as **0**;
signed floating negative zero remains **−0.0**. These categories do not change mathematical values or exact storage.
Complex values retain independent component categories, including an exact real fraction beside a floating imaginary part.
**Frac**, **%** and **° ′ ″** change only Ans. Every stack register, including X, keeps
its normal decimal display while Ans shows a fraction, percentage or degrees, minutes and seconds.
The Stack key changes background colour while enabled.
Keep it on while entering numbers and following Help's interactive examples:
operations refresh the pane without replacing your entry or answer. Press Stack
again to hide it. This choice survives AC and closing the application; Infix
temporarily hides the pane, and returning to RPN restores it.

The entry/result pane stays visible below the scrolling grid, even when its
answer duplicates X. Its header shows **E** while entering a pending operand and
**Ans** for a result. Typing does not shift the committed register labels: Enter
or an operation commits the pending operand. The compact display keeps a fixed
height when entering operands, calculating answers or displaying errors. Its
smaller type leaves room for both complex component lines.
The keypad uses shorter buttons when needed, retaining all its permanent keys.

[![Saturn skin with the persistent stack above a pending entry](images/marscalc/stack-saturn.png)](images/marscalc/stack-saturn.png)

Here **Y = 2** and **X = 3** are committed operands; **4** is still being entered
in the main display. `make calculator-stack-image` refreshes this screenshot.

[![A complex register split over two lines, with its answer retained below the grid](images/marscalc/stack-space-saturn.png)](images/marscalc/stack-space-saturn.png)

The short imaginary component in X and Ans reads **+2*i***. Y's longer imaginary
component keeps its right-edge *i* marker while the remaining digits are off-screen.
`make calculator-stack-space-image` refreshes the complex-value illustration.

**Swap** exchanges the top two operands;
**Drop** removes the top one. RPN replaces **(** and **)** with **Roll ↓** and
**Roll ↑**, and replaces **ans** with **Dup**. Roll ↓ moves the top operand to
the bottom of the whole stack; Roll ↑ reverses that rotation. Dup duplicates
the top stored operand. These stack controls preserve an unfinished entry;
press Enter first to put that entry on the stack. In RPN, π, e and i immediately push their
numerical values. Changing modes preserves the existing answer and stack, and
each mode retains its unfinished entry.

### Worked RPN calculations

The **RPN and the stack** Help page includes an arithmetic lesson for `2+3*4`
and a longer calculation combining complex values, powers, a square root,
trigonometry and a logarithm:

$\quad\begin{array}{l}\displaystyle \frac{(2+3i)^2+\sqrt{5^2+12^2}\,\sin(30^\circ)}{(1-i)(2+i)}+\ln(e^2)=\frac54+\frac{15}4i=1.25+3.75i.\end{array}$

That version applies when **DEG** is selected. In **RAD**, the guide replaces
the sine argument with **π/6**, and its input sequence becomes
**π → 6 → ÷ → sin**. The angle setting is preserved. Changing it
while Help is open refreshes the algebra, input, notes and stack snapshots,
and starts the revised walkthrough at its first step. Leave Inv and Hyp off
for the ordinary sine key.

The corresponding Infix inputs are:

| Angle mode | Input, followed by `=` | Output |
| --- | --- | --- |
| DEG | `((2+3*i)^2+sqrt(5^2+12^2)*sin(30))/((1-i)*(2+i))+ln(e^2)` | `1.25 + 3.75i` |
| RAD | `((2+3*i)^2+sqrt(5^2+12^2)*sin(pi/6))/((1-i)*(2+i))+ln(e^2)` | `1.25 + 3.75i` |

The working is:

```text
(2+3i)² = −5+12i
√(5²+12²) × sin(30°) = 13/2 = 6.5
Numerator = 1.5+12i
Denominator = (1−i)(2+i) = 3−i
Quotient = −0.75+3.75i
ln(e²) = 2
Answer = 1.25+3.75i
```

In RAD, `sin(π/6)` gives the same one-half. Work through the numerator first;
it stays on the stack while you form the two denominator factors above it.
Multiplication combines those factors, division consumes the numerator and
denominator, and the final logarithm is evaluated above the quotient before
addition. At the deepest point, four values occupy T, Z, Y and X.

**Previous key** and **Next key** show the effect of one key press at a time.
In Infix, each interactive card has a **Keyboard / Keypad** switch at its top
centre. **Keypad** is selected initially and shows the actual calculator buttons
to click. **Keyboard** shows physical keys to press, starting with **Ctrl+A →
Backspace** to replace the entry and ending with **Enter**. Switching restarts
that card; it does not change the calculator's entry mode or your calculation.
The sequences differ: a keypad function inserts its name and opening parenthesis
in one click and constants insert symbols. **x²** inserts `^2`, including
after **=**, when the new expression is `ans^2` and another **=** evaluates it.
Functions always take following input; press **ans** explicitly to use an answer.

Each interactive example explicitly asks you to click its highlighted **Next key**
button to advance; **Previous key** goes back. The illustrated calculator key
below the controls shows what to press when following along in the calculator.
The controls stay above a stable-height step display, so advancing through the
lesson keeps the buttons in place. Both buttons share the same width and shape.
Algebra uses centred fractions; a narrow window scrolls the formula horizontally
while preserving its layout. Once an example's formula scrolls past the top, it
stays pinned above the walkthrough, with an opaque background and space for the
complete fraction, including its denominator. The pinned formula follows the current lesson
and angle mode, and releases before the following lesson. The interactive walkthrough
covers every step: 35 keys in DEG, or 36 in RAD,
including AC and each individual digit. The pending entry is displayed separately
from committed stack values, and X stays at the bottom of each snapshot. Irrational
values retain symbolic names such as `e`, `e^2` and `pi/6` in the illustrations;
the calculator displays their numerical values at the selected precision.
Viewing the lesson leaves your own calculation, memory and settings untouched.

The native README check replays both lessons in both angle modes and verifies
every intermediate value and the Infix equivalent. Its result output is:

```text
RPN DEG arithmetic    : 14
RPN DEG complex       : 1.25 + 3.75i
RPN RAD arithmetic    : 14
RPN RAD complex       : 1.25 + 3.75i
```

### Infix key sequence entry

In Infix, the same worked-example topic is called **Key sequence entry**. Its
interactive examples show **one display** after every key, without pending-entry
or stack panels. The two calculations remain `2+3*4` and the longer complex
calculation above. The latter uses `sin(30)` in DEG and `sin(pi/6)` in RAD.

Use the centred **Keyboard / Keypad** switch to choose the input sequence.
**Keypad** is initially selected: click the illustrated calculator buttons.
For **Keyboard**, type the illustrated characters, including function names
and their parentheses, and press **Enter** to evaluate. **Ctrl+A → Backspace**
replaces the preceding entry without clearing memory. Ordinary operator
precedence applies to both routes. For the keypad arithmetic lesson:

| Key | Single display after the key |
| --- | --- |
| AC | blank, cursor at the beginning |
| 2 | `2` |
| + | `2+` |
| 3 | `2+3` |
| × | `2+3*` |
| 4 | `2+3*4` |
| = | `14` |

For squares within the longer expression, type **^ → 2** on the keyboard or
click **x²** on the keypad. For example, the key changes `2+3` to `2+3^2`;
enter `(2+3)` before clicking it to obtain `(2+3)^2`. The key does not add
parentheses or infer a target. The final complex display
is **1.25 + 3.75i**. Previous/Next controls retain their position, and the formula
stays pinned while following the lesson. The native README check validates
every keyboard prefix and keypad insertion fragment, then evaluates both lessons
in both angle modes on their final Enter or equals step.

[![Infix interactive example with the Keyboard / Keypad switch](images/marscalc/infix-entry.png)](images/marscalc/infix-entry.png)

[![The complex Infix walkthrough uses x² on the completed group](images/marscalc/infix_square.png)](images/marscalc/infix_square.png)

`make calculator-infix-square-image` refreshes the square-key illustration.

### Practice exercises and answers

Both entry modes end with the same twelve exercises in increasing difficulty. Begin
with arithmetic and functions, then practise retaining and reusing stack values.
Continue through complex arithmetic to combined calculations; the last question
is a nested complex fraction with powers, roots, trigonometry and logarithms.
Try each on the calculator before
clicking **Show answer** to reveal the result, working and actual keypad sequence
for the selected entry mode. Infix includes every digit, function, constant,
parenthesis and operator button, ending with **=**. Function buttons insert their
opening parenthesis in one click; the illustrated **)** buttons close them.
An equivalent expression remains available for keyboard entry. Infix working
does not refer to stack operations. **Hide answer** closes
that answer again. The illustrated keys are
instructions; use the corresponding keys on your calculator. Each suggested
sequence starts with **AC**, which clears the stack and memory. Leave Inv and
Hyp off. The angle exercises follow the currently selected DEG or RAD mode.

Long keypad sequences are divided into numbered mathematical stages, such as
forming the numerator, forming the denominator and finishing the division.
Continue through the groups in order; **AC** appears only at the start. Infix
groups retain every parenthesis and finish with an explicit **Evaluate** stage.
The typeset question stays pinned at the top while you scroll through its
working and grouped keys, just like the interactive examples. It follows the
current exercise and releases before the next exercise's heading; scrolling
back restores the original formula without moving the page.

The same questions can be entered in Infix and evaluated with **=**:

From exercise 8 onwards, Help typesets the questions with stacked fractions,
superscripts and centred mathematical layout, including the final challenge's
nested fractions. The formula follows DEG/RAD in either entry mode; long
formulas scroll horizontally. The equivalent keyboard input remains available
with the revealed answer.

| Exercise | Infix input | Answer |
| --- | --- | --- |
| 1. Operand order | `18/(7-4)` | `6` |
| 2. Grouped arithmetic | `(7+5)*(9-4)` | `60` |
| 3. A right triangle | `sqrt(9^2+40^2)` | `41` |
| 4. Angles in DEG | `sin(30)+cos(60)` | `1` |
| 4. Angles in RAD | `sin(pi/6)+cos(pi/3)` | `1` |
| 5. Two logarithms | `(ln(e^3)+log(1000))/2` | `3` |
| 6. Reuse a polynomial's argument | `(2+3)^3-2*(2+3)^2+(2+3)` | `80` |
| 7. Complex conjugates | `(3+2*i)*(3-2*i)` | `13` |
| 8. A complex quotient | `(1+2*i)/(1-2*i)` | `-0.6 + 0.8i` |
| 9. Two mixed branches | `(sqrt(9^2+40^2)+ln(e^3)+(3+2*i))/(sqrt(5^2+12^2)-log(100))` | `47/11 + (2/11)*i` |
| 10. Powers of complex numbers | `((2+3*i)^3+(1-2*i)^2)/((2-i)*(1+i))` | `-14.2 + 6.4i` |
| 11. Combined functions, DEG | `((2+3*i)^3+sqrt(5^2+12^2)*sin(30))/((1-i)*(2+i))+ln(e^3)` | `-9.75 - 1.25i` |
| 12. Final challenge, DEG | `(((2+3*i)^3+(1-2*i)^2)/((2-i)*(1+i))+ln(e^sqrt(9^2+40^2)))/(sqrt(5^2+12^2)/sin(30)+log(1000))` | `134/145 + (32/145)*i` |

For exercises 11 and 12 in RAD, use `sin(pi/6)` instead of `sin(30)`. The guide
updates both the formula and the suggested keys automatically.

For exercise 6, form `x=5` once with **2 → Enter↑ → 3 → +**. Then
**Dup → Dup → x² → Swap → ×** leaves **Y=5, X=125**. Continue with
**Swap → Dup → x² → 2 → × → Swap → −**, leaving **Y=125, X=45**.
The final **−** gives **80**, without calculating `2+3` again.

The final challenge in DEG is:

$\quad\begin{array}{l}\displaystyle \frac{\dfrac{(2+3i)^3+(1-2i)^2}{(2-i)(1+i)}+\ln\!\left(e^{\sqrt{9^2+40^2}}\right)}{\dfrac{\sqrt{5^2+12^2}}{\sin(30^\circ)}+\log_{10}(1000)}=\frac{134}{145}+\frac{32}{145}i.\end{array}$

Keep the first complex quotient, **−14.2+6.4i**, on the stack while building
the logarithm above it. The logarithm is **41**, so their sum is **26.8+6.4i**.
Retain that complete outer numerator while forming the outer denominator,
**13/(1/2)+3=29**. Dividing gives the stated fractional result. Each answer
reveal includes this working and a complete suggested key sequence.

Automated tests check all 12 exercises in both RPN and Infix, using DEG and RAD
with equivalent angle arguments. Each produces the answer shown in the table above.

## Functions

Increasing the window's width or height reveals additional function buttons
when the keypad has enough space. Digits and arithmetic operators keep their familiar order.
Shortcuts appear in this priority order:

| First six | Next six |
| --- | --- |
| 10ˣ | Γ |
| Cube root | atan2 |
| nth root | Real part |
| Absolute value | Imaginary part |
| nCr — combinations | Complex conjugate |
| mod — remainder | Complex argument |

Extra columns appear on the **left**, and extra rows **above the mathematical
keys**. Every button occupies one cell of the same grid, including utility keys
and constants. **Enter stays at the bottom-right corner**. The layout shows as
many shortcuts as fit comfortably, then favours balanced button sizes. A small
tolerance keeps the arrangement steady while dragging a window edge.
Functions move back into **ƒ(x)** whenever their buttons are hidden; aliases
follow the same rule.
The nth-root button reads **ⁿ√x** in Infix and **ˣ√y** in RPN, where Y is the
radicand and X is the root order. For example, **27 → Enter → 3 → ˣ√y** gives **3**.
The order may also be a finite, non-zero fraction, negative number or complex value.
The calculator selects the principal root, using `exp(ln(y)/x)` for a non-zero radicand.

The next four shortcuts provide **φ** (golden ratio), **γ**
(Euler–Mascheroni), **G** (Catalan) and **ζ(3)** (Apéry). Infix inserts their
symbols and evaluates to a decimal on **=**; RPN pushes their numerical values
at the selected precision. They form one compact group with **π**, **e**
and **i**, using the same button size as the rest of the keypad.
The same constants remain available through
**ƒ(x)** when their buttons are hidden. They are calculated natively; no fixed
decimal strings limit their precision.
All six real mathematical constants use the number module's native identities
and precision-aware kernels. Outward-rounded bounds certify their decimal rendering.
Their final decimal displays are certified separately from their stored binary
approximations. Checks cover the full 262,144-bit ceiling, retaining the existing
maximum custom setting of 78,913 decimal digits.
Stored constants retain both their native identities and their own precision,
including across session saves and changes to the caller's numerical context.

Larger layouts then add **Γ⁻¹**, **B**, **hypot**, **sgn**, **gcd**, **lcm**,
**sinc** and **erf**, in that order. Infix provides **⌫** beside **ƒ(x)**;
the chooser remains one cell wide in both modes.
When the expanded utility position fits, **Copy** moves beside the stack
controls, and **nCr** can use its former position near the power key.
**round**, **floor** and **ceil** remain available through **ƒ(x)** and typed input.

Further expansion adds **Φ(z)**, **Φ⁻¹(p)**, **xeˣ**, **W₀**, **W₋₁**, **erfc**,
**erf⁻¹** and **erfc⁻¹**. Up to 32 shortcuts fit in added columns, rows or a mixture
of both. Related functions occupy compact blocks, retaining their mathematical
order as the window changes shape:

| Family | Arrangement |
| --- | --- |
| Error and probability | `erf`, `erfc` above `erf⁻¹`, `erfc⁻¹` where space permits; **Φ** and **Φ⁻¹** alongside |
| Gamma and beta | **Γ**, **Γ⁻¹**, **B** together |
| Lambert | **xeˣ**, **W₀**, **W₋₁** in that order |
| Complex components | **Re**, **Im**, **conj** together |
| Magnitude | **abs**, **arg**, **hypot** together; **sgn** uses nearby spare space |
| Integer operations | **mod**, **gcd**, **lcm** together |
| Angular functions | **atan2**, **sinc** together |

Narrow spaces use an ordered row, column or compact corner. Keys that do not
fit remain in **ƒ(x)**. Γ⁻¹ uses MARS's principal inverse-gamma branch;
log-gamma remains available as `lgamma` in **ƒ(x)**.

| Button | Typed function | Meaning |
| --- | --- | --- |
| Γ | `gamma(x)` | Gamma function, extending factorial: Γ(x) = (x−1)! for positive integers |
| Γ⁻¹ | `gammainv(x)` | Principal inverse-gamma branch |
| B | `beta(x, y)` | Euler beta function |
| Φ(z) | `normal_cdf(z)` | Area under the standard normal curve from −∞ up to z; Φ(0) = 0.5 |
| Φ⁻¹(p) | `normal_inv(p)` | z-score whose cumulative area is p; Φ⁻¹(0.5) = 0 |
| xeˣ | `xexp(x)` | x multiplied by exp(x) |
| W₀ | `lambert_w0(x)` | Principal inverse of xeˣ; real for x ≥ −1/e |
| W₋₁ | `lambert_wm1(x)` | Lower real inverse branch for −1/e ≤ x < 0, with results ≤ −1 |
| erfc | `erfc(x)` | Complementary error function, retaining small upper tails |
| erf⁻¹ | `erfinv(x)` | Inverse error function |
| erfc⁻¹ | `erfcinv(x)` | Inverse complementary error function |

Both distribution keys use mean zero and standard deviation one. The inverse
accepts probabilities strictly between zero and one; zero and one have infinite
z-scores, which the calculator reports as non-finite results. `normal_quantile(p)`
is an alias for `normal_inv(p)`. Density remains available as `normal_pdf(z)` in **ƒ(x)**.
For a normal distribution with mean μ and standard deviation σ > 0, use
`normal_cdf((x-mu)/sigma)`, `mu+sigma*normal_inv(p)` or `normal_pdf((x-mu)/sigma)/sigma`.
These functions use the selected precision and do not depend on DEG/RAD.
The inverse normal requires a real probability. Error and Lambert functions
follow the native complex continuations and work limits; outside the stated
real intervals, Lambert W can return a complex value. **W₀**, **W₋₁** and
`lambert_wn` preserve the selected arbitrary precision on complex branches too;
for example, `5 → W₋₁ → xeˣ` returns 5 to the selected display precision.

Related scientific keys stay together: **10ˣ** touches **exp**, and **∛x** stays
near **√x**. Where these form a two-by-two block with the complex-component keys,
**√x, ∛x** occupy the upper row and **Re, Im** the row below. The nth-root shortcut
sits below the power key at the right edge.

**10ˣ** and `pow10(x)` accept real and complex exponents, using the selected
precision regardless of DEG/RAD. For complex x they evaluate `exp(x*ln(10))`;
integer exponents retain a decimal-scaling fast path. As with the general power
key, the exponent's magnitude must not exceed one million.

**sgn** returns the sign of a real number or the unit direction `z/abs(z)` of a
finite non-zero complex number. Zero gives zero. It preserves the selected
precision and scales complex components before normalising, avoiding overflow
when the components are large. Non-real infinities and NaNs report an error.

In RPN mode, **Swap**, **Drop**, **Roll ↓**, **Roll ↑**, **Stack** and **Dup**
occupy six adjacent cells along the top row. **MS/MR** remain adjacent; Copy
joins the top controls as the window grows, while AC stays near the main keys.

[![A wider Earth calculator with shortcut columns and named constants](images/marscalc/wide-earth.png)](images/marscalc/wide-earth.png)

[![A taller Neptune calculator with shortcut rows and named constants](images/marscalc/tall-neptune.png)](images/marscalc/tall-neptune.png)

The keypad includes circular trigonometry, logarithms, the exponential,
powers, roots, reciprocal and factorial. **ln** is the natural logarithm;
**log** is base ten. The power key reads **xʸ** in Infix mode and **yˣ** in RPN:
Y is the next-to-top operand and X is the top operand, so **2 → Enter → 3 → yˣ**
gives **8**. **x²** squares a value, and **1/x** takes its reciprocal.

For non-negative integers, **!** computes the exact factorial: `5!` gives `120`.
The integer work limit is 1000000; larger integers report an error.
Oversized integer results are then stored as 6656-bit floating-point values,
matching the slider's maximum, so very large factorials remain manageable and can be saved.
Only the chosen precision is displayed; the additional stored digits supply a
guard margin. Arithmetic uses extra temporary guard bits and rounds back to the
stored mantissa. A custom precision above 6656 bits retains that higher precision instead.
The same rule applies to other calculator integer results and to each complex
component: integers exceeding 65536 bits (roughly 19728 decimal digits), or the
working precision when higher, become floating-point values. Excess integer
digits are discarded and subsequent arithmetic uses that rounded value.
The original input and operations remain available to recompute it when precision increases.
**Only non-integer arguments** use the Gamma continuation, `x! = Γ(x + 1)`,
at the chosen working precision. This includes negative non-integers and complex
values. Negative integers are poles and report an error. `fact(x)` and
`factorial(x)` have the same behaviour in Infix and RPN.

**Inv** changes sin, cos and tan to their inverse functions. **Hyp** changes
them to the hyperbolic functions; select both toggles for inverse hyperbolic
functions. The toggles stay active until pressed again, including after reopening the calculator.
**Inv** stays directly above **sin**, and **Hyp** above **cos**, in every window
size. Additional shortcut rows appear above this control row.

Open **ƒ(x)** to search the remaining functions by name or mathematical family.
Functions already available through the keypad, including its Inv/Hyp modes,
are omitted from the list. Select a function to see its signature and argument
count, then press **Use function**. In RPN, its arguments are consumed from the
stack in the order shown by the signature.
Fixed argument counts appear as text. The count's −/+ buttons appear only for a selected
variable-argument function in RPN; Infix instead shows its allowed range because the arguments
are supplied in the call. No argument controls appear before selection or for constants and `rand()`.

The keypad and chooser share the catalogue's static perfect hash. Generated
membership bits include aliases and every Inv/Hyp combination; chooser rows use
direct catalogue indices. Neither route constructs a runtime hash table.
After changing `tools/mars_calc/data/functions.txt` or `keypad.txt`, run
`make -j1 regenerate-calculator-functions` to update both maintained C tables.

[![The themed function menu in Neptune, searching for inverse zeta and showing its argument](images/marscalc/functions-neptune.png)](images/marscalc/functions-neptune.png)

The catalogue includes integer and bit operations, gamma and beta functions,
probability and error functions, Bessel and Struve functions, polynomials,
Lambert functions, zeta and polylogarithms, and hypergeometric functions.

Full-tree development builds load the shared numerical runtime `libmarsnum.so.0`, including basic
file routines for preferences and skin assets. The subset contains number,
qfloat, qcomplex, formatting, string, array, dictionary, diagnostic and computation
support. It excludes the symbolic engine, matrices, equations, integration,
almanac, jurisdiction and database modules. GTK supplies the desktop interface;
the calculator does not link the full MARS library or require SQLCipher.
`libmarsnum.a` and `libmarsnum.so` are the static and shared forms of this same
numerical runtime. `CALC_LINK=static` selects an embedded runtime; standalone source builds and the
deb/Snap packaging recipes select this form, so downloadable installers need no separate MARS package.
The local shared build reuses the same numerical library as full `libmars.so` and Mars Lab. Restart the
applications after a compatible runtime update; running processes keep their previously loaded library.
You can also type a supported function call directly in the display. The
worked examples below include factorial, a binomial coefficient and a complex
magnitude.

### Selected special-function inverses

The ƒ(x) menu includes `zetainv`, `zetainvn`, `digammainv`, `trigammainv`, `tetragammainv`,
`invE1`, `invEi`, `invLi`, `diloginv`, `polylog1inv`, `lgammainv`, `gammainv_m1`, `lgammainv_m1`,
`factorialinv`, `normal_pdfinv`, `normal_logpdfinv`, `invsinc`, `clausen2inv`
and `zetapinv`. The two Hurwitz operations are `invzetah_s(target, shift)` and
`invzetah_a(target, exponent)`. They are available in Infix input and through
RPN function application, and remain replayable when precision changes.

`zetainvn(target, n)` (aliases `zetainv_n` and `ζₙ⁻¹`) selects a non-real inverse-zeta result by imaginary height,
with positive real part. Positive indices count upper solutions, negative indices lower solutions;
zero is invalid. In RPN, enter the target, then the index, then apply the function.
`zetainv` keeps the real branch for targets greater than one; finite real targets at or below one
select index +1. The offline function reference includes these argument sequences and branch rules.

Each selects an explicit branch; see the [inverse branch table](number.md#selected-special-function-inverses).
For example, `factorialinv(120)` returns 5, `invsinc(0)` returns 1 and
`normal_pdfinv(normal_pdf(-2))` returns the non-negative root 2.
The normal-density inverse differs from `normal_inv`, which converts cumulative
probability into a standard-normal quantile. Invalid real targets and unresolved
complex continuations report an operation failure.

For gamma, `gammainv` (alias **Γ₀⁻¹**) returns the increasing positive branch,
while `gammainv_m1` (alias **Γ₋₁⁻¹**) returns the decreasing positive branch.
At target 1 they return 2 and 1 respectively. To recover a small positive input,
use **gamma**, then **gammainv_m1**. `lgammainv_m1` (alias **lnΓ₋₁⁻¹**) similarly
inverts log gamma on that branch; it is not the logarithm of the gamma inverse.

## Percentages and fractions

The **%** key changes how a value is displayed. It does not divide or otherwise
change the stored number. With Stack enabled, only Ans changes; stack registers
retain their numeric display. One half displays as **50%**, and **0.355** displays
as **35.5%**. While percentage display is active, the key reads **Dec**;
press it to restore decimal display. The keyboard's percent key performs the
same display action. A pasted expression containing a percentage literal is
parsed as a number instead: pasted `50%` has the value **0.5**.

Answers and stack entries use decimals by default. Exact rational values remain
exact internally. While entering a number, **a/b** inserts the fraction separator;
you can also use ordinary division. When an answer is displayed, the same key
reads **Frac**. Press it to show an exact fraction in Ans, then **Dec** to restore its
decimal presentation. Stack registers retain their decimal display. For example, evaluating `1/2+1/3` and pressing Frac shows
**⅚**. Improper fractions appear as mixed numbers: **5/3 → 1⅔**, **17/6 → 2⅚**,
and **−17/6 → −2⅚**. An integral result stays a whole number. The same rule
applies independently to complex components, for example **5/3 + (17/6)i → 1⅔ + 2⅚i**.
For an approximate value, Frac tries continued fractions and repeating
groups that continue through the selected precision. It accepts only convincing
matches within one final displayed decimal digit. Real and imaginary components
are considered separately; unsuitable components stay decimal.

### Entering fractions and calculating with them

Enter the numerator, press **a/b**, then enter the denominator. For example,
**1 → a/b → 2** enters one half as a single exact operand. After the two fields,
the key changes to **a b/c**, offering mixed-number entry. Its **a** remains
full-sized while **b/c** is smaller. A completed answer uses **Frac** or **Dec**.
**Ctrl+/** inserts the same fraction separator from the keyboard.

These keypad sequences add one half and one third, then use the result in a
further calculation. Frac changes the presentation; it does not round or
replace the exact value used by the next operation.

| Mode | Keypad sequence | Output |
| --- | --- | --- |
| RPN | AC, 1, a/b, 2, Enter↑, 1, a/b, 3, +, Frac | `⅚` |
| RPN, continuing | 6, × | `5` |
| Infix | AC, 1, a/b, 2, +, 1, a/b, 3, =, Frac | `⅚` |
| Infix, continuing | ×, 6, = | `5` |

In RPN, Enter↑ commits the first fraction. The addition commits the pending
second fraction automatically, so another Enter↑ is unnecessary. In Infix,
ordinary keyboard input `1/2+1/3`, followed by = and Frac, also produces **⅚**.

For **one and two thirds**, enter **1 → a/b → 2 → a b/c → 3**. The entry shows
**1⅔**. The second separator turns the first two fields into a whole part and
numerator; Enter↑, = or the next operator finishes normally. No third a/b press
is needed. An Infix operator resets the key to **a/b** for the next operand;
RPN Enter↑ or a function commits the operand and resets its entry cue. Backspace,
cursor movement and restored unfinished entries keep the cue consistent with
the fraction being edited. Ctrl+/ follows the same rule. For a fraction without a single Unicode
symbol, the display uses raised and lowered digits: **1 → a/b → 12 → a b/c → 35**
shows **1¹²⁄₃₅**. Backspace removes one entered denominator digit, even from a
single fraction symbol. An unfinished entry survives mode changes and reopening.

| Mode | Keypad sequence | Output after Frac |
| --- | --- | --- |
| RPN | AC, 1, a/b, 2, a b/c, 3, Enter↑, Frac | `1⅔` |
| Infix | AC, 1, a/b, 2, a b/c, 3, =, Frac | `1⅔` |

The mixed-number input is exact, and Frac restores its mixed-number presentation.
Pasting `1⅔` or explicitly calculating `1 + 2/3` also works.
A space between ordinary digits is not a mixed-number separator.

To calculate **1⅔ + 2⅓ = 4**, use these keypad sequences. Each whole-and-fraction
combination is a single operand; no decimal conversion is needed.

| Mode | Keypad sequence | Output |
| --- | --- | --- |
| RPN | AC, 1, a/b, 2, a b/c, 3, Enter↑, 2, a/b, 1, a b/c, 3, + | `4` |
| Infix | AC, 1, a/b, 2, a b/c, 3, +, 2, a/b, 1, a b/c, 3, = | `4` |

The offline Help's **Fractions, percentages and DMS** topic illustrates these
sequences for the current entry mode. Searching Help for **mixed fractions**
finds the instructions.

### Fraction presentation and approximation

Mixed exact/floating complex values use decimals normally. For example,
`1/2+79.33737502024936792276359287711622819061324674312003087844i` at 58 digits displays as
`0.5 + 79.33737502024936792276359287711622819061324674312003087844i`.
Selecting Frac changes only Ans to `½ + 79.33737502024936792276359287711622819061324674312003087844i`;
the exact real fraction and decimal imaginary component coexist, while X keeps its decimal presentation.
Frac also tries the rational-reconstruction rules independently for each floating component:
`1/2+0.355i` displays as `½ + ⁷¹⁄₂₀₀i`. At 58-digit precision, an imaginary decimal
of 58 repeating threes becomes `⅓i`; one ending after only 40 threes stays decimal.

An inferred fraction's reduced denominator can have at most **two-thirds of the
selected significant-digit count**, rounded down. Power-of-ten-style denominators
from **10000** upwards are rejected, including their large reduced decimal forms.
These limits govern approximation; explicitly
stored exact fractions remain unrestricted and use mixed-number presentation where appropriate. Reconstruction
uses bounded, cancellable work and may leave a difficult value decimal.

For example, **24-digit precision** allows a 16-digit denominator, so
`0.121232445665646546121232` can display as
**¹⁷⁴⁹³⁸⁵⁹⁴⁰³⁴¹²²⁄₁₄₄₃₀₀₁₄₄₃₀₀₁₄₄₃**. The repeated prefix continues
at the end of the selected digits. At **58-digit precision**, the same finite
input stays decimal. Likewise, 40 threes followed by zeros cannot become **⅓**
at 58-digit precision; the threes must continue through that boundary.
Ordinary irrational results such as π and √2 stay decimal unless a convincing
match is found. An inferred fraction changes the presentation only: **Dec**,
subsequent arithmetic, Copy, saved state and precision replay retain the original value.

The calculator API exposes the same presentation:

```c
#include "format-t.h"
#include "calc_engine.h"

int main(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, 79) &&
              calc_enter(calculator, "0.121232445665646546121232");
    string_t *fraction = ok ? calc_result_present(calculator, CALC_FRACTION) : NULL;
    int bytes = fraction ? fmt_print("Fraction: {fraction}\n", FMT(fraction)) : -1;
    string_free(fraction);
    calc_free(calculator);
    return bytes < 0;
}
```

Output:

```text
Fraction: ¹⁷⁴⁹³⁸⁵⁹⁴⁰³⁴¹²²⁄₁₄₄₃₀₀₁₄₄₃₀₀₁₄₄₃
```

Beta with exact positive integer arguments also retains an exact fraction.
In RPN, **4**, Enter, **2**, **B** gives **0.05**; press **Frac** for **¹⁄₂₀**,
then **Dec** to return to **0.05**. The same applies to `beta(4,2)` in Infix.

For `beta(7,8)`, **Frac** displays **¹⁄₂₄₀₂₄**:

[![The Earth skin displaying beta(7,8) as the exact fraction 1/24024](images/marscalc/fraction-earth.png)](images/marscalc/fraction-earth.png)

**Ctrl+/** enters a fraction separator even when an answer is shown, using the
stored answer as the numerator. Unicode fractions and mixed-number input are
also supported. Arithmetic and functions return to decimal presentation and
operate on the stored value, rather than parsing the displayed percentage,
fraction or DMS text.

## Angles and DMS

Choose **Radians** or **Degrees** in Settings; the header shows **RAD** or
**DEG**. Circular functions accept the selected unit, and inverse circular
functions return it. Hyperbolic functions are independent of this setting.

In RAD, the native number module retains π's identity through rational-multiple
arithmetic. It returns cardinal values such as **sin(π) = 0**, **cos(π/2) = 0**
and **cos(2π) = 1** directly, rather than hiding a rounding residual. Infix, RPN,
precision replay and reopened sessions all use the same native functions and
values. The calculator does not inspect the replay list to recognise angles.
A typed decimal approximation to π remains numerical. Adding a non-zero offset
uses ordinary finite-precision arithmetic, so choose enough precision to resolve
it; small non-zero results are not generally replaced with zero.

To calculate inverse sine in degrees in Infix, select DEG, turn on **Inv**,
press **sin⁻¹**, enter **0.5**, then press **) → =**. In RPN, press
**0.5 → Inv → sin⁻¹**. The answer is approximately **30 degrees**;
the display retains the selected precision, including any final-digit rounding.

The **° ′ ″** button converts a real angle to degrees, minutes and seconds for
display. In DEG, **12.5** displays as **12°30′00″**. In RAD, it first converts
the angle to degrees: **pi/2** displays as **90°00′00″**.

Fractions follow the same rule. The same stored **⅔** has these presentations;
the RAD seconds below are rounded to six decimal places. The button normally
uses the selected display precision for seconds.

| Selected unit | Input | DMS output |
| --- | --- | --- |
| DEG | `⅔` | `0°40′00″` |
| RAD | `⅔` | `38°11′49.870831″` |

The exact fraction remains **2/3** in both cases. DMS converts a radian value
to degrees for presentation; it never interprets **⅔ radians** as **⅔ degrees**.

The Help page gives a keypad example for each entry mode:

- **RPN, RAD:** **AC → π → 6 → ÷ → ° ′ ″** displays **30°00′00″** for π/6 radians.
  **Dec** restores the decimal value in radians. The division commits the pending 6, so no Enter is needed.
- **Infix, DEG:** **AC → 3 → 6 → . → 4 → 5 → 3 → 4 → 5 → 5 → 2 → 4 → = → ° ′ ″**
  displays **36°27′12.438864″**. **Dec** restores **36.45345524** degrees.

[![The Mars skin displaying 12.5 degrees as 12 degrees, 30 minutes and zero seconds](images/marscalc/angles-mars.png)](images/marscalc/angles-mars.png)

The button becomes **Dec** while DMS is shown. Press it again to restore the
original decimal value in its original unit. DMS changes only Ans; stack registers
retain their numeric display in the original angle unit. In RPN, applying a function also
restores decimal presentation. In Infix, press **sin → ans → ) → =** to use
the stored angle. In RAD, sine of the displayed 90-degree angle above gives
**1**, using the original radians. Percentage, fraction and DMS views are
mutually exclusive and do not change stored precision.

The DMS button shares the number module's `num_to_dms()` renderer. This keeps its
carry and sign rules consistent with library formatting. It adds no quantity,
jurisdiction or database dependency to `libmarsnum` or the calculator executable.

## Worked examples

These examples are exercised by the calculator's README tests. Results marked
**≈** are rounded for readability, usually to twelve decimal places; the other strings are the displayed
answers or explicitly selected presentations.

| Mode or setting | Input and action | Result |
| --- | --- | --- |
| Infix | `2+3*4`, Enter | `14` |
| Infix, RAD | `sin(pi)`, Enter | `0.0` |
| Infix, RAD | `cos(pi/2)`, Enter | `0.0` |
| Infix, RAD, 512 bits | `sin(pi+1e-100)`, Enter | `≈-1.00000000000E-100` |
| Infix | `.5`, =, √x, ans, ), = | `≈0.707106781187` |
| Infix | 2, +, 3, x², = | `11` |
| Infix | (, 2, +, 3, ), x², = | `25` |
| Infix | `5!`, Enter | `120` |
| RPN | `1`, Enter, `2`, Enter, `3`, Enter, Roll ↓ | `2`; stack `[3, 1, 2]`, bottom to top |
| RPN | `1`, Enter, `2`, Enter, `3`, Enter, Roll ↑ | `1`; stack `[2, 3, 1]`, bottom to top |
| Infix | `0.5!`, Enter | `≈0.886226925453` |
| Infix | `binomial(5,2)`, Enter | `10` |
| Infix | `binomial(1/2,2)`, Enter | `-0.125`; Frac shows `-⅛` |
| RPN | `1/2`, Enter, `2`, nCr | `-0.125`; Frac shows `-⅛` |
| Infix | `binomial(pi,3)`, Enter | `≈1.280108130702` |
| RPN | π, `3`, nCr | `≈1.280108130702` |
| Infix | `abs(3+4i)`, Enter | `5.0` |
| Infix | `sgn(3+4i)`, Enter | `0.6 + 0.8i` |
| Infix | `pow10(0.5)`, Enter | `≈3.162277660168` |
| RPN, with the 10ˣ shortcut visible | `i*pi/ln(10)`, Enter, 10ˣ | `≈-1` |
| Infix | `gamma(5)`, Enter | `24.0` |
| Infix | `gammainv(24)`, Enter | `5.0` |
| Either | Type `1.0e-122`, Enter | `1e-122` |
| Either | 1, EE, 122, ± | Editable entry: `1e-122` |
| RPN | 1, Enter, 2, ÷ | `0.5` |
| RPN | Continue the preceding example with % | `50%` |
| RPN | Press the same key, now labelled Dec | `0.5` |
| RPN, with the root shortcut visible | 27, Enter, 3, ˣ√y | `3.0` |
| RPN | 4, Enter, 2, B | `0.05` |
| RPN | Continue the preceding beta example with Frac | `¹⁄₂₀` |
| RPN | Press the same key, now labelled Dec | `0.05` |
| RPN | 7, Enter, 8, B, Frac | `¹⁄₂₄₀₂₄` |
| Infix, pasted literal | Paste `50%`, Enter | `0.5` |
| Either | Enter `0.355`, then % | `35.5%` |
| Infix | `1/2+1/3`, Enter, Frac | `⅚` |
| Infix, DEG | `0.5`, Enter, Inv, sin⁻¹, ans, ), = | `≈30` |
| DEG | `12.5`, Enter, ° ′ ″ | `12°30′00″` |
| RAD | `pi/2`, Enter, ° ′ ″ | `90°00′00″` |
| RPN, RAD | AC, π, 6, ÷, ° ′ ″ | `30°00′00″` |
| Infix, DEG | `36.45345524`, =, ° ′ ″ | `36°27′12.438864″` |
| Infix, DEG | Press the same key, now labelled Dec | `36.45345524` |
| Infix, RAD | Continue the preceding example with sin, ans, ), = | `1.0` |
| Infix, RAD | `sin(pi)`, Enter | `0.0` |
| Infix, RAD | `cos(pi/2)`, Enter | `0.0` |
| Infix | `normal_pdf(0)`, Enter | `≈0.398942280401` |
| Infix | `normal_cdf(1)`, Enter | `≈0.841344746069` |
| Infix | `normal_cdf(0)`, Enter | `0.5` |
| Infix | `normal_inv(0.5)`, Enter | `0.0` |
| Infix | `normal_inv(0.975)`, Enter | `≈1.959963984540` |
| Infix | `erfinv(erf(0.375))`, Enter | `≈0.375000000000` |
| Infix | `xexp(1)`, Enter | `≈2.718281828459` |
| Infix | `lambert_w0(xexp(2))`, Enter | `≈2.000000000000` |
| Infix | `lambert_wm1(xexp(-2))`, Enter | `≈-2.000000000000` |

## Settings, precision and skins

Click **RPN** or **INFIX** beneath the window title to switch entry modes, or
click **RAD** or **DEG** to switch angle units. These compact buttons stay in
sync with Settings and save your choice for the next launch. Switching entry
modes retains each mode's unfinished entry and the stored stack and answer.
Both shortcuts are temporarily disabled while a calculation runs.

The header's **cog** opens Settings. It contains entry mode, angle unit, skin,
**Button sounds**, the precision slider and custom precision. Press the cog again, **×**, Escape,
or click elsewhere in the calculator to close it. Escape dismisses an open
dropdown before closing Settings itself.

**Button sounds** enables a quiet key click with a rounded body and a soft onset
for every available calculator keypad
button, including Inv, Hyp, Stack, ƒ(x), memory controls, and extra function and
constant keys revealed by enlarging the window. Mouse, touch and focused-button
keyboard presses share the same feedback. The click starts on press rather than release.
It starts **off**, takes effect immediately and is remembered between launches.
Typing into the display stays silent. Enabling prepares a small, persistent
audio stream and keeps the output awake between presses. The packaged sample
has no silent lead-in, and button handlers never open a device or wait for audio.
Successive clicks overlap rather than waiting in a queue. Disabling closes the
stream. Unavailable audio leaves the calculator usable and silent; a click made
while disconnected is never played later. No player process is launched per press.
The optional desktop backend uses PulseAudio or PipeWire's PulseAudio service.
On Ubuntu, its runtime packages are `libpulse0` and `libpulse-mainloop-glib0`;
their development headers are not required.

[![Settings in the Mars skin, showing 256 bits as 78 digits](images/marscalc/settings-mars.png)](images/marscalc/settings-mars.png)

The default precision is **320 bits**, shown as **97 digits**. As in Mars Lab,
clicking the track on either side of the thumb moves exactly one offered
precision step, however far away you click. For example, clicking to the right
at **256 bits / 78 digits** selects **320 bits / 97 digits**. Drag the thumb
to make a larger change. The slider applies its selected precision immediately.
The thumb follows a linear **53–6656-bit** axis, rather than the ordinal number
of the offered step. Custom precision within those limits is positioned exactly.
The same rule applies in Mars Lab; higher custom values leave the slider at its
right-hand limit while the precision readout retains the requested value.
For a custom value above that limit, the first slider interaction selects
**6656 bits** without taking a step. Further clicks then use the normal sequence,
for example **6656 → 6592 → 6528 bits** when clicking to the left.
The compact **−** and **+** buttons beside the header's precision readout select
the preceding or following offered step without opening Settings. For example,
at **167 bits**, **−** selects **106 bits** and **+** selects **192 bits**.
Above **6656 bits**, **+** is disabled and **−** selects **6656 bits** first.
At the lower limit of **53 bits**, **−** is disabled. Both buttons are disabled
while a calculation runs. Changes use the same replay and save behaviour as Settings.
The custom precision editor initially selects **digits**, showing **97** for
the default 320-bit precision. For a custom value, enter the precision and press
**Apply**; choose **bits** when you want to enter a binary precision. Switching units converts
the pending value immediately: **256 bits → 78 digits → 256 bits**. Merely
switching units, or applying the unchanged converted value, preserves the
original bit precision.
Entering a custom digit count preserves that count in the header and output:
for example, **24 digits** selects **79 bits** and still displays **24 digits**.

Ordinary calculations and approximate stored values retain **32 extra guard bits**, about
ten decimal digits beyond the selected precision. The header and result display
show your selection; decimal, percentage and DMS output hide the extra working
digits. For example, **320 bits / 97 digits** uses **352 bits** internally.
Stack values, memory, Undo and saved sessions retain those guard bits. Copy keeps
the complete stored value so copying and pasting can preserve the extra precision.
Ordinary integers and exact fractions remain exact; oversized integers use the
rounded-storage rule described under factorial above.

Integers longer than the selected significant-digit budget appear in scientific
notation in both Ans and the stack. Within the exact-storage limit, the full integer
remains exact for subsequent calculations, Copy, Undo and saved sessions. Increasing
display precision reveals more digits. Above that limit, the stored floating-point
value supplies the digits, and precision replay can recompute the original calculation.

Approximate complex components use the whole value's magnitude as their display
reference. A component of `sgn(z) = z / |z|` smaller than `10^-d` is omitted,
where `d` is the selected digit count. This applies equally near either axis
and at large or small scales. Exact components remain visible; a standalone
tiny real or imaginary number is also retained. This is display rounding:
the stored components, clipboard text and saved calculation retain their full
values. Increasing the selected display precision can reveal an omitted component.

The following round trips are checked in both entry modes at several precisions.
At **320 bits / 97 digits**, in RPN:

| Angle mode | Buttons | Result |
| --- | --- | --- |
| RAD | i, log, 10ˣ | `i` |
| RAD | i, 10ˣ, log | `i` |
| DEG | 45, sin, cos, tan, atan, acos, asin | `45.0` |

Use **Inv** for atan, acos and asin after applying the three forward trigonometric
functions. The complex results can retain a tiny real round-off component.
Guard digits reduce accumulated rounding loss; long or ill-conditioned sequences,
cancellation and values close to singularities can consume more than this margin.
Increasing precision replays the original calculation to reduce that accumulated error.

Selected precision can range from **53 to 262144 bits**. The header's decimal
digit count is rounded upwards. Changing precision with either the slider or
**Apply** recomputes every stack operand, MS and the answer from the recorded
original inputs and operations, then redraws the active presentation. The
Infix answer is also retained while using RPN. **Ctrl+Z** restores the previous
calculation at the currently selected precision. **Ctrl+Shift+Z** or **Ctrl+Y**
redoes the last undone transaction. Switching entry modes preserves both histories
and is never undone or redone. A successful new transaction discards Redo; failed
operations preserve it. Both Undo and Redo are saved between launches.
A typed numeric
literal is rounded in the entry without pushing it onto the stack; unfinished
expressions are left for Enter to evaluate at the selected precision.

The replay list retains the digits originally entered, placeholders for named
constants such as π, e and γ, and each operation's original DEG/RAD convention.
Infix is translated to the same RPN replay language as keypad operations, so a
session may mix entry modes freely. `ans` and Dup reuse recorded values. **=**
commits a completed Infix calculation and its answer; unfinished input remains
a draft and does not become replay instructions.
For example, in RPN enter **2, √x** at 53 bits, then select **2304 bits**: the square root
is recalculated and displayed at **694 significant decimal digits**. The same
works after closing and reopening. Lowering precision preserves the sources for
a later increase. Random draws stay fixed, and older saved values without
recorded sources retain only their original accuracy.

Replay runs in a cancellable worker. A failed or cancelled precision change
keeps the preceding selection and values. This is an internal numerical record;
Marscalc remains a non-programmable calculator. **AC** starts a new calculation
and discards the complete old replay list, stack, MS, Undo and Redo.
Exact integers and rational values retain their native exact representation
within the limits of `libmarsnum`;
decimal presentations of exact fractions use the newly selected precision.

The native controller can replay the same calculation without re-entering it:

```c
#include "format-t.h"
#include "calc_engine.h"

int main(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 53) &&
              calc_enter(calculator, "2") && calc_apply(calculator, "sqrt", "");
    string_t *before = calc_result_text(calculator);
    ok = calc_set_precision(calculator, 128) && ok;
    string_t *after = calc_result_text(calculator);
    int bytes = fmt_print("Before: {before}\nAfter: {after}\n", FMT(before), FMT(after));
    ok = before && after && bytes >= 0 && ok;
    string_free(after);
    string_free(before);
    calc_free(calculator);
    return !ok;
}
```

Output:

```text
Before: 1.414213562373095
After: 1.41421356237309504880168872420969807857
```

The skins are **Earth, Mars, Mercury, Venus, Jupiter, Saturn, Neptune, Moon,
Exoplanet, Asteroids, Galaxy, Nebula, Andromeda and Quasar**. Search fields,
numeric editors, dropdowns and their open lists follow the selected palette,
including hover, selection and keyboard-focus colours.

Utility keys have distinct backgrounds: **AC** has a red tint, **stack controls**
use the secondary accent, **MS/MR** use the primary accent, and **Copy** uses a
neutral tint. Each blends with the selected skin's panel and retains its text colour.

**EE** has its own violet tint. The representation controls **Frac**, **° ′ ″**
and **%** share the skin's accent colour, including when they read **Dec**.

Taller windows expand the keypad buttons to use the available space.
The display retains its fixed height, and every keypad row remains visible.
Long entries and numerical components scroll horizontally when needed; their precision is unchanged.
The compact keypad uses six equal-width columns; expanded layouts add
matching rows or columns. Infix keeps ans at the right of the modifier row;
RPN groups its stack controls along the top. EE stays on the bottom row.
**Ctrl+Z** provides Undo; **Ctrl+Shift+Z** or **Ctrl+Y** provides Redo.

The dock and application-menu icon also follow the selected skin, and the saved
skin restores those colours at the next launch. Skin changes retain the same
launcher icon identity so the dock continues to recognise the running calculator.
Existing dock pins are retained.
If several calculator windows use different skins, the shared dock icon follows
the most recently selected skin.

## Memory, editing and copying

| Control | Action |
| --- | --- |
| RPN / INFIX in the header | Switches entry mode, retaining each mode's unfinished entry. |
| RAD / DEG in the header | Switches between radians and degrees. |
| Ctrl+Z | Restores the preceding calculator transaction; up to sixteen snapshots are retained. |
| Ctrl+Shift+Z / Ctrl+Y | Redoes an undone transaction, including after switching RPN/Infix or reopening Marscalc. |
| MS | Stores the current answer in memory. |
| MR | Recalls memory. |
| AC | Starts a fresh calculation: clears both answers, the RPN stack, MS, Undo, Redo and the replay list. |
| Copy | Copies the complete value in parseable calculator syntax, retaining exact fractions and complex components. |
| Ctrl+C | Copies selected text; with no selection, performs the same complete-entry or exact-value copy as Copy. |
| Stack | Keeps the RPN stack visible above the entry/result display; highlighted when enabled and saved between launches. |
| Enter | Evaluates Infix input, or pushes/duplicates an RPN operand. |
| Ctrl+/ | Enters a fraction separator; use it twice to enter a mixed number. |
| F1 | Opens the offline Help window. |
| Escape | Closes a menu, dismisses an error to restore the preceding entry or answer, discards a pending entry, or cancels a running calculation. |

Complex clipboard text places the imaginary coefficient directly before **i**, with no extra parentheses or
multiplication sign. A negative imaginary component uses subtraction. Exact fractions and all stored digits remain
available when the copied value is pasted back into Marscalc.

**Cancel** appears inside the display only after a calculation has run for
half a second. Quick operations finish without flashing the button; **Escape**
can cancel immediately, even before it appears. Completion or closing the window
removes the pending reveal, so it cannot appear over a later result.
It stays on the right, vertically centred within Ans, without moving or resizing
the keypad when Enter is pressed. Cancellation is cooperative. Partition counting
polls for cancellation throughout its recurrence or certified Rademacher series;
large counts remain exact without constructing every preceding partition value.
Precision changes and Undo/Redo receive a work allowance covering the retained
replay instructions, rather than sharing one ordinary calculation's allowance
across the whole session. Cancel remains available and the ten-second deadline
still applies, including when an operation first applies a pending precision change.
Errors preserve the previous committed
values and report the
problem in the main display, including factorial limits and non-finite results.
Escape restores the preceding entry or answer; typing starts a fresh entry.
Diagnostic text is never supplied to the numerical parser. There is no error
message beneath the keypad. Copy copies the diagnostic while it is displayed.

## What is remembered

Entry mode, angle unit, exact working precision, skin and window size are saved
between launches. Resize the calculator and close it normally; the next launch
restores that width and height. GTK keeps the keypad's minimum size so buttons
remain visible. The file is `$XDG_CONFIG_HOME/marscalc/preferences.conf`, or
`~/.config/marscalc/preferences.conf` when no configuration root is set.
`MARS_CALCULATOR_CONFIG` can select an absolute alternative filename.

The optional `MARS_CALCULATOR_LAYOUT=phone` profile reflows the existing keypad
automatically into six columns in portrait and twelve columns in landscape.
It keeps the number block together, places Enter at the bottom right and uses a
shorter display so the keys remain readable. Compact number text leaves room for
more decimal places, and long complex values can use two complete component lines
in both the stack and answer. Swipe horizontally to read any remaining digits.
If several complex registers need more height, swipe vertically through the stack.
The mobile keypad has **ˣ√y** in the desktop Copy key's position. In RPN, enter
the value in Y and the root order in X; for example, `9 Enter 2 ˣ√y` gives `3`.
Tap the **Ans** label to copy the complete value. The button briefly reads **Copied**
after the phone confirms success. The digits remain a scroll area; swiping does not copy.
The expand button at the top of the right-hand imaginary-unit column sits outside the number viewport and
the **i** marker stays aligned with the imaginary component's text line. The button
opens a full-screen view with wrapping and vertical
scrolling for long answers. Its **− / +** controls change working precision in
portrait and landscape; the restore button returns to the keypad. Tapping the
expanded answer copies it too.
The function chooser retains the scientific functions. This changes presentation
only: both entry modes, saved
calculations and precision remain available. Precision can be changed in
Settings or the visible **− / +** buttons beside the phone header's short digit
count. The phone buttons have larger touch targets than the desktop steps.
A browser display host can resize the native window as the phone rotates,
without adding Fit, View or zoom controls to the calculator. The function and
settings menus scroll within the
phone viewport. Landscape hides the title bar and its controls, giving the stack
and answer the same full width as the four keypad rows. Expand Ans to change
precision in landscape. Rotate to portrait for entry mode, angle mode, Help and settings.
The landscape view fills the available safe width, including on short screens.
Rotating back restores the portrait title bar and its controls.
Settings, Help and About fit independently of the keypad, so opening a panel
does not shrink the calculator. About and Credits follow the selected skin.
On a phone, Help replaces the calculator across the available screen in portrait
and landscape. Topics opens a full-screen list of articles with large touch targets.
Choose an article to read it, or use Back to article to keep the current one. Search
also filters this list. The selected article scrolls independently.
Touch gestures scroll the mobile stack, answer and Help instead of highlighting text.
Function-list swipes stay attached to the list where the gesture began, even when the finger moves beyond it.
Horizontal drags pan a long displayed value; entry fields still accept typing and caret
placement. Tapping the calculator display or scrolling its values does not open the phone
keyboard; use the calculator keys for number entry. On a touch device, Search and editable settings fields
open Marscalc's own compact text keyboard, coloured to match the selected skin. It provides letters, Shift, numbers and symbols,
Backspace, Clear, Space and cursor arrows. Done hides it while retaining the text;
tap an editable field to resume typing. Swiping a list continues scrolling. A connected hardware keyboard can still type in
the calculator display. Use the Ans label to copy a value.
On mobile, **ƒ(x)** replaces the calculator with a full-screen Functions page; the display and keypad are hidden.
**‹ Calculator** returns to the unchanged calculation.
Search stays above the scrolling results. **Use function** appears only after tapping a function or constant,
with space above the keyboard for a clear tap. Scrolling does not stage a choice, and editing the search clears it.
Reopening Functions retains the search but clears the selection, so **Use function** starts hidden each time.
When the keyboard is open, the function screen and settings panels fit into the visible space above it.
In landscape, Back, Search and **Use function** share a row above the results.
Dismissing the keyboard restores the full function screen without clearing its search.
The served keyboard does not open Safari's system keyboard or its Previous/Next/Done strip.
The served page checks for viewer updates when reopened. If an older Home Screen
shortcut keeps showing the previous layout, replace it once using the current page.
Wider Help illustrations stay inside the topic's scroll
area rather than enlarging the screen. Desktop text selection remains available.
The close button returns to your calculation. Reopening Help keeps your place.
The served calculator suppresses tooltips so they cannot cover the touch keys.
Its text fields use the served keyboard or a connected hardware keyboard, including function search,
Help search and editable settings, independently of the PC's desktop input method.
Copy sends the complete entry or value to the clipboard on the device running
the browser, including exact fractions and complex values. A brief confirmation
appears after copying. If the browser refuses the first request, a small dialog
lets you tap Copy again without changing the calculation.
In a local full-repository desktop build, click the calculator icon at the top left
to start or stop configured iPhone access. An outline indicates that access is running;
the tooltip shows the next action or an error. There is no separate phone button.
Without a configured readable launcher, the application icon remains visible
with the normal mouse cursor and no phone-access tooltip. Offline Help and its search index omit
the phone-access instructions.
The icon runs `$XDG_CONFIG_HOME/marscalc/phone-server-start`, using `~/.config`
when no configuration directory is set. `MARS_CALCULATOR_PHONE_START` can select
an absolute alternative script filename. The script accepts `status` and `toggle`,
prints `running` or `stopped` on success, and reports failures on standard error.
Checking status does not start or stop the server. The served calculator's icon is decorative.
Deb, Snap and downloadable standalone-source builds exclude the icon's server-control
code. Their offline Help also omits these server-control instructions.
`CALC_PHONE_SERVER=0` disables the feature in a local full-repository build;
standalone distribution builds always disable it.

For a local full-repository installation, run `make -j1 setup-marscalc-phone`
once after installing the native calculator in `~/.local/bin`. This installs
the controller in `~/.local/libexec` and the viewer and Home Screen artwork
under `$XDG_DATA_HOME/marscalc/phone` (normally `~/.local/share/marscalc/phone`).
It prints the controller and calculation-state paths. These installed files
survive `make clean`; running the server does not require its build directory.
Restart it with:

```sh
sh ~/.config/marscalc/phone-server-start restart
```

Output:

```text
running
```

The same command accepts `start`, `stop` and `status`; stopping an already
stopped server succeeds and prints `stopped`. The calculator icon uses
`status` and `toggle`. Phone access runs three transient user services and
configures Tailscale HTTPS on port 8443, without changing other Tailscale ports.
It starts only when requested. Its separate preferences and calculation are
saved under `$XDG_STATE_HOME/marscalc/phone` (normally
`~/.local/state/marscalc/phone`), leaving the desktop calculation separate.
For troubleshooting, add `?phone-diagnose=1` to the viewer URL. While that page
is visible, the host retains its latest connection and window-geometry report
in memory at `/viewer-state`. Reports omit calculation text and are cleared
when the phone server restarts.

The browser host waits for the native window to confirm the rotated layout and
reconnects the display when the app returns from the background.
The same page fits desktop browser windows and adjusts when the window is resized.
Compact landscape viewports retain the twelve-column arrangement and fit it
automatically to the available screen. The display host uses the native
calculator's confirmed column count rather than assuming a fixed width threshold.
The private phone page supplies the Marscalc Home Screen icon and an app manifest.
To add it on an iPhone, open the page in Safari and choose Share, then Add to Home
Screen. Enable Open as Web App when that option appears. If an older shortcut
has the wrong icon, remove that shortcut and add the current phone page again.
See
[Apple's instructions](https://support.apple.com/en-gb/guide/iphone/iphea86e5236/ios).

Changes are autosaved after a short idle interval; normal closing flushes the
latest complete state. This includes the answer, complete RPN stack, memory register,
up to sixteen retained Undo/Redo snapshots, unfinished entries in both modes, Inv/Hyp,
percentage/fraction/DMS presentation and the persistent Stack toggle.
An unfinished entry is restored with its cursor and selection; it is not
evaluated merely by reopening the calculator. Saved numeric values retain their
original precision and exact fractions. Sources and named constant identities
are saved alongside the cached values, so raising precision after reopening
can recompute them. A saved random sample stays the same. **AC** also clears MS
and both Undo and Redo in the saved calculation; they cannot reappear on the next launch.

Switching to Infix parks the entire RPN stack. A newly committed Infix answer
becomes a new **X** when switching to RPN, with all existing operands shifted
down intact, including a stack saved in a previous session. The answer transfers
once; repeated mode changes without a new Infix calculation do not add copies.
With neither an answer nor a saved stack, RPN starts empty. If all 64 stack
positions are occupied, the mode change reports an error and preserves the
Infix answer and stack; Undo can cancel that Infix calculation before returning
to RPN to free space.

For example, in RPN mode:

| Action | Display |
| --- | --- |
| 1, Enter, 2, ÷, % | `50%` |
| Close and reopen Marscalc | `50%`, with Dec available |
| Dec | `0.5` |
| 2, × | `1` |

The session occupies one private file beside the preferences file:
`preferences.conf.session` by default, or the `MARS_CALCULATOR_CONFIG` filename
with `.session` appended. Each save atomically replaces the previous snapshot;
file data and changed parent directories are synchronised before success is
reported. Parent creation and synchronisation stop at the first existing
directory. Unchanged ancestors outside the calculator's private storage are not
opened, so saves work inside confinement without ignoring I/O failures on their
writable storage. There is no accumulating
calculation-history database. Replay instructions are
stored once and discarded instructions are compacted while preserving live values
and the sixteen retained Undo/Redo snapshots, including values needed only for
Redo. Session format version 3 saves both directions; older version 1 and 2 files
retain their existing Undo history when loaded. The list is capped at 65536 instructions and
64 MiB; reaching a limit reports failure and keeps the previous calculation.
Records are checksummed,
versioned and capped at 256 MiB. Cached numbers use lossless hexadecimal numeric
records rather than displayed decimals; typed source digits remain text. If
saving on close fails, the window stays open and
reports the problem. Closing during a calculation cancels that work and retains
the last committed values and pending entry. Diagnostics are not restored as
mathematical input.

Large integer results retain a 6656-bit floating mantissa (or a higher custom precision)
before entering the stack and its history, so
saving does not require their complete integer expansions. Previously saved
oversized exact caches are rounded on restoration too. Session format version 3
and its size bounds are unchanged; reopening loads cached values without replaying
the calculation. Raising precision still uses the existing replay list.

A successful save syncs the private replacement file before its atomic rename,
then syncs the containing directory. Newly created parent directories are also
synced. An interrupted save therefore leaves the previous complete session or
the complete replacement at the session pathname. A failed final directory sync
is reported as a save failure even if the new complete file is already visible.
Unsaved changes since the last completed autosave can be lost in a power failure;
durability also depends on the filesystem and device honouring their sync requests.

Native callers can use `calc_session.h`: `calc_session_path()` derives the
filename, `calc_session_save()` publishes a controller and `calc_session_view_t`,
and `calc_session_load()` restores them without evaluating saved expressions.
Release restored drafts with `calc_session_view_clear()` and the controller
with `calc_free()`. Missing or invalid records do not change an existing controller.

The ordinary calculator tests use this replay path across the numerical case
catalogue: compile, save RPN code, reload it, replay at higher precision and
compare with fresh execution. Independent stack/MS/Undo/Redo sequences also reload
their RPN code periodically. Persistence tests inject failed writes and process
exits around save boundaries, covering initial saves, replacement, saved Redo and AC.
Compatibility cases load version 1 and 2 sessions and retain their existing Undo
history through an upgrade to version 3.

Missing settings use RPN, radians, 97 digits (320 bits), the Saturn skin, button sounds off and an
830 × 942 window with Stack enabled. This compact eight-column, ten-row keypad shows all scientific
shortcuts and named constants below the stack and answer display. Valid saved preferences, session view
and window dimensions take precedence over these defaults.

The coloured dock icon and per-user launcher override use `$XDG_DATA_HOME`,
defaulting to `~/.local/share`. The current SVG occupies the calculator's stable
`icons/hicolor/scalable/apps/org.mars.marscalc.svg` path. Generated icons are
replaced rather than accumulated as a skin history. No test database is created by building,
installing or launching the calculator.

## Tests and screenshot regeneration

Run `make -j1 test_calculator` for the native controller tests and README examples.
Run `make -j1 test_calculator_gui` for real pointer/keyboard checks, including
settings dismissal, session restoration, Enter, Undo and Redo after reopening, failed-save
recovery, desktop icon notifications and stable dock icon identity across skin changes.
`make -j1 test_calculator_gui_runtime` checks browser input-method selection and
desktop renderer settings without opening a display or reading saved calculations.
The GUI smoke check allows up to two seconds for asynchronous font matching to finish
before requiring all tracked GUI objects, including the font map, to be released.
The repeat-launch check uses a private D-Bus session and runtime directory. Its bus
configuration excludes host service activation, keeping desktop portals and their
background writers outside the fixture and its cleanup.
GUI checks and screenshot generation require Xvfb and the XTEST runtime library; on Ubuntu, install them
with `sudo apt install xvfb xauth libxtst6 dbus-x11 fonts-dejavu-core`. Run test targets sequentially.
The pointer fixture observes the rendered header buttons through a test-only launcher, so precision
checks use their actual positions across supported GTK versions and font metrics. The installed application
contains no test observer.
The package build also enables the distribution's hardening and link-time optimisation flags. Check the
produced executable's `--smoke-test` route as well as the development build when preparing a release.
`make -j1 test_calculator_gui_private_storage` additionally exercises the real resize,
close and reopen sequence with settings beneath an ancestor that permits traversal
but denies reading. The fixture restores permissions during cleanup. Storage
regressions cover both first-time directory creation and replacement saves without
opening unchanged ancestors outside the permitted private directory.

`make -j1 memtest_calculator` runs the controller tests under Valgrind.
This includes numeric-scope cleanup in complex display, angle conversion and
normal quantiles, as well as both history directions and saved-session recovery.
`make -j1 memtest_calculator_gui` builds a separate AddressSanitizer,
UndefinedBehaviorSanitizer and LeakSanitizer executable, then checks a minimal
GTK baseline, the full desktop workflow and closing during calculation, in
that order. The release executable and your own preferences are unaffected.
The latest checked reports replace
`tools/mars_calc/build/asan/tests/memory-gui-{baseline,0,1}.log` and unfiltered
reports replace the corresponding `.raw.log` files. Reports do not accumulate
across runs. The raw pass retains every leak report and still fails on a
functional or invalid-access error; the checked pass makes leaks fatal with
one explicit exception described below.

GUI ownership checks verify release of the window, styles, display, function
chooser, Help menu, icon and default font map. Separate Help checks verify
catalogue search, shortcut navigation, About information, all shared skins,
window reuse and release of Help and About when their parent closes. Real-input
checks also open Help with F1 and dismiss it with Escape.
Worker transactions release their local calculation state;
window teardown unregisters its display-wide styles, and final
GTK shutdown releases the main thread's default Pango font map.

Keypad action kinds and worker jobs use direct dispatch tables. Keyboard shortcuts,
operators and special Infix forms use static perfect hashes with no empty slots;
these tables live in C source and require no runtime construction. GUI checks cover
the keyboard actions, modifier/focus guards and ordinary text entry alongside the keypad.
They also check header toggles, retained mode drafts, stack registers and scrolling,
fixed display height, equal key sizes, Enter's corner position across responsive layouts,
stable layout while working, and immediate precision reductions. Controller checks verify
that a new operation on an older operand uses the selected higher precision.

The normal calculator uses GTK's Cairo renderer for its two-dimensional
controls and skin artwork, without initialising unnecessary OpenGL/Vulkan
drivers. The memory checks exercise this production default. An explicit
`GSK_RENDERER` developer override is honoured, but its driver's allocations
are outside the default renderer's memory result and are never covered by
the Fontconfig exception.

The checked pass excludes only `FcPatternObjectInsertElt`, whose encoded
pointers cause [documented Fontconfig false positives](https://gnome.pages.gitlab.gnome.org/librsvg/devel-docs/memory_leaks.html).
It never excludes all allocations from a library, MARS functions, invalid
accesses or undefined behaviour. A minimal GTK baseline, linked without MARS,
is checked using the same rule. Matching Fontconfig debug symbols are needed
when that private function is stripped. For a separate Ubuntu debug file,
pass `CALC_MEMORY_FONTCONFIG_DEBUG=/absolute/path/fontconfig.debug`: the target
verifies its build ID and attaches it to a temporary copy of the installed
library, without changing its executable code or the system installation.
Without matching symbols, an unrecognised report remains a failure.

These optional tests use native Ubuntu module and locale settings instead of
inherited editor Snap overrides. GUI checks and screenshot capture also use local
file access, preventing remote-volume metadata services from recreating temporary
files during cleanup. This avoids testing a mixture of editor and
system GTK/image-loader libraries, and a glibc `LOCPATH` allocation leak that
also occurs in a standalone `newlocale()`/`freelocale()` programme. The normal
calculator launch environment is unaffected.

`make -j1 calculator-screenshots` regenerates the calculator and Help PNGs in
`docs/images/marscalc/`. Window captures retain the title bar and controls while
excluding outer resize borders and shadows. Every scene uses its own temporary
preferences and session file on an isolated display, with disposable desktop
data. Your own settings and saved calculation are untouched. The output lists
the generated files:

```text
Screenshot: …/docs/images/marscalc/infix-earth.png
Screenshot: …/docs/images/marscalc/rpn-neptune.png
Screenshot: …/docs/images/marscalc/fraction-earth.png
Screenshot: …/docs/images/marscalc/angles-mars.png
Screenshot: …/docs/images/marscalc/settings-mars.png
Screenshot: …/docs/images/marscalc/functions-neptune.png
Screenshot: …/docs/images/marscalc/wide-earth.png
Screenshot: …/docs/images/marscalc/tall-neptune.png
Screenshot: …/docs/images/marscalc/numeric-saturn.png
Screenshot: …/docs/images/marscalc/answer-saturn.png
Screenshot: …/docs/images/marscalc/stack-saturn.png
Screenshot: …/docs/images/marscalc/stack-space-saturn.png
Screenshot: …/docs/images/marscalc/scientific_stack_saturn.png
Screenshot: …/docs/images/marscalc/scientific_infix_earth.png
```

Set `CALC_SCREENSHOT_DIR` to write a separate screenshot set. The calculator's
[design notes](design-notes/desktop-calculator.md) cover architecture and native
controller details; [MARS Lab](mars-lab.md) provides the broader symbolic and
graphical mathematics workspace.

<style data-mars-formula-preview>
/* Formula placement belongs to the preview container rather than TeX array columns. */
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

/* Inline formulae already include their TeX indentation; ordinary prose may wrap. */
body p:has(> .katex) {
    text-align: left;
}
</style>
