# Desktop Calculator

## Status and aim

The first native prototype is `tools/mars_calc/`, built as the executable
`marscalc`. Its window title is **Mars Desktop Calculator**. It is a MARS tool
using GTK 4 widgets and `libmarsnum`, with no embedded browser. The calculator
build is opt-in and does not add GTK to the library build requirements. Later
extraction into a separate project remains possible; the initial repository
placement and desktop toolkit have been chosen.

Build a desktop calculator with selectable **RPN** and **standard (infix)** entry,
MARS's numerical precision, all the appearance skins available in MARS Lab, and
the Lab's precision slider and custom-precision controls. The initial desktop
target is Ubuntu Linux.

The user's closest existing reference is **galculator**. The motivation is to
retain the usefulness of a dedicated calculator while addressing the user's
dissatisfaction with its display precision and uninteresting buttons. This is a
record of the desired experience, not a comparative review of current products.

## Essential requirements

- A dedicated desktop application with its own window, launcher and keyboard
  interaction, usable offline without launching MARS Lab or a browser tab.
- A clear choice between RPN and infix entry, using the same MARS operations and
  numerical rules in both modes.
- All MARS Lab skins, including their artwork, palettes, surfaces and control
  states, adapted to a calculator's proportions.
- The Lab's precision slider, digit and bit indications, and custom-precision
  editor, without introducing a lower calculator-specific precision ceiling.
- A display that makes the chosen precision useful, rather than calculating at
  high precision and then limiting results to a short fixed-width readout.
- Distinctive, carefully designed calculator buttons. Their shape, surfaces,
  depth, typography and interaction states matter as much as their colours.
- A deliberately limited MARS dependency set, rather than a second copy of the
  entire Lab or of MARS's mathematical implementation.

## Entry modes

### RPN

Use one display for the pending entry or current result. The **Stack** toggle
adds labelled operand rows above the answer within that display, retaining the
separate pending-entry/result row. Store
typed MARS values in the stack, not formatted display strings. For subtraction,
division and powers, use the next-to-top value as the left operand and the top
value as the right operand. Label the power button **yˣ** in RPN, matching the
stack register names; Infix retains **xʸ**. Entering 2, Enter, 3, yˣ gives 8.

Provide Enter, swap, duplicate, drop, stack inspection, Undo and Redo. Agree the exact
Enter, stack-lift, last-operand and entry-editing behaviour before implementation;
switching to RPN should feel deliberate and consistent to an experienced user.
The normal presentation shows the answer; stack inspection retains every
stored operand while keeping the entry/result visible. Put X at the bottom, followed
upwards by Y, Z and T, then R5, R6 and subsequent deeper levels. Display the
deepest operand first without changing the stored order or pending entry.

### Standard / infix

Use ordinary operator precedence and parentheses, with an editable expression
and an explicit evaluation action. Button presses and keyboard entry should
operate on the same input model. Define unary minus, exponentiation, implicit
multiplication and repeat-equals behaviour explicitly rather than accumulating
inconsistent shortcuts.

Both modes should expose the same supported numerical functions. Switching modes
must preserve existing results and must not silently reinterpret unfinished
input or destroy the RPN stack. Each mode retains its own draft when the user
switches away.

## Precision and the result display

Reuse the behaviour described in
[MARS Lab's precision controls](../mars-lab.md#result-card-conventions), with the
current policy and controls in `tools/mars_lab/wasm/src/lab_workspace.c` and
`lab_precision.c`. The shared design
should have one definition of precision steps, conversions, limits and keyboard
behaviour; copying the slider's appearance alone is insufficient.

Keep working precision distinct from presentation choices such as fixed,
scientific or engineering notation. Exact integers and fractions should remain
exact where MARS supports them. Store results and operands as MARS values, and
never feed a shortened display string back into a calculation.

The single display shows the full result at the selected precision, with a
copy action. Long numbers need deliberate layout
and navigation, not clipped digits, forced tiny text or an unexplained ellipsis.
The standalone display is 120 pixels high to leave room for editing expressions.
Answers use compact 17-pixel text in both modes; stack labels and values use
14-pixel text. A small gap and a divider in the skin's colours separate Ans
from the stack. Short complex answers share one line; longer answers occupy two
component lines without wrapping. With Stack enabled, labelled register rows sit
above the pinned Ans pane; with Stack hidden, the answer uses the same layout
without a label column. One bottom horizontal scrollbar moves all values together,
and Shift+wheel scrolls horizontally from anywhere within the display. Larger
stacks scroll vertically, initially to X at the bottom; four or fewer registers
need no vertical scrollbar. Earlier operands remain accessible above.

Increasing precision must not merely append digits to an already rounded
approximation. Where higher-precision reevaluation is possible, retain the
original entry or operation history needed to obtain it. Where it is not,
identify the precision of the stored value honestly. In particular, moving the
slider must not silently draw fresh random numbers. Precision changes replay
every operand, the visible and parked answers and MS, retaining an Undo snapshot.
Exact integers and fractions retain their native representation. Redraw the active presentation;
round a pending numeric literal without evaluating unfinished expressions or
pushing an operand. Undo restores the preceding values without changing the
new working precision. Numerical operations prepare temporary approximate
arguments at that working precision before dispatch. Original literal digits,
constant identities and recorded calls allow existing stack entries to be recomputed.

Preview slider changes without repeatedly starting expensive work; commit the
chosen precision once, keep the previous result visible while computing, and
prevent an obsolete calculation from replacing a newer result. Expensive
operations must be cancellable without freezing the desktop window.

## Calculation provenance and precision replay

The controller retains native values, bounded Undo/Redo snapshots and a linear
instruction list for recomputing values at a higher precision.

Give every answer, stack operand and memory value an immutable numerical recipe
alongside its cached result and evaluation precision. Instructions are stored
in a paged forward list, with direct references to earlier result positions.
Every value has a start and finish position. Literal instructions retain the
original digits; constant instructions retain mathematical identities. Calls
retain the resolved operation, ordered argument positions, argument count and
context, including the angular convention used for that particular operation.

Named constants use stable identities for pi, e, Euler-Mascheroni, golden ratio,
Catalan, Apery and every other supported named constant. Their aliases and glyphs
resolve once to the same identity. An optional cached approximation is separate
from the constant recipe; reevaluation requests the constant at the new working
precision. Never infer a constant identity by comparing an ordinary numeric
literal or calculated result with an approximation of a known constant.

Both entry modes compile to one RPN replay language. The existing Infix parser
records instructions as it evaluates precedence and function calls; RPN records calls
from consumed operands. Answer references and memory recalls capture the recipe
that existed when they were used, rather than looking up a subsequently changed
register during replay. Duplicate and stack movement share or move references.
Numerical replay uses operand pushes, operations and recall/store instructions
for shared results. Infix **=** publishes a finish position and an Undo snapshot;
unfinished drafts contribute no arithmetic instructions. RPN Enter and each
successful operation publish their corresponding value boundaries.
Presentation toggles do not become numerical operations. This remains a compact
numerical facility in the calculator controller, without importing the
symbolic expression engine.

Changing entry mode never discards an existing RPN stack or its recipes. Infix
can work while the complete stack remains parked. A newly committed Infix
answer becomes the new X on returning to RPN, shifting all existing operands
down intact. A saved pending-transfer flag prevents repeated mode changes from
adding the same answer again. If no answer or stack exists, RPN starts empty.
A stack restored from a previous session remains intact even if this launch
began in Infix. A full stack rejects the transfer without changing either mode
or values. Repeated mode changes without a new calculation do not create
duplicates. Unfinished drafts remain drafts and are never evaluated by switching.

**Ctrl+Z** undoes the preceding transaction; **Ctrl+Shift+Z** or **Ctrl+Y** redoes
it. Keep at most sixteen snapshots across the two directions. History traversal
keeps the currently selected mode and precision, refreshing recorded sources as
needed. Switching RPN/Infix preserves both histories and adds no history entry.
A successful new transaction discards the undone branch; failed operations and
no-ops preserve it. Worker clones retain both directions so asynchronous desktop
operations follow the same rules as direct controller calls.

On a precision change, mark the instructions required by every live stack
operand, the current answer and memory, using the selected precision plus guard
bits, then play the required list forwards once. Shared results are evaluated
once. Preserve source recipes when
lowering precision so a subsequent increase can recompute them. Publish the
new precision and results atomically after successful evaluation; cancellation,
failure or superseded work must retain the preceding usable state. Exact
integers and terminating decimal presentations need not visibly gain digits.
Frozen approximations, including imported values without recipes, cannot regain
lost information and must retain their actual precision honestly. A random
sample remains the same draw during replay; only an explicit new random
operation requests another sample.

Extend the existing versioned, checksummed atomic session file to save the
forward list, its live finish positions, cached values and their actual precisions. Restore
the entire stack independently of the launch mode, together with the current
answer, memory, bounded Undo/Redo roots, entry drafts and presentation state. Loading
cached results allows immediate continuation; retained recipes allow a later
precision increase without reconstructing the user's actions. Validate operation
identifiers, arities, strictly earlier references and resource bounds before replacing
the current state. Session format version 3 retains both history directions;
version 1 and 2 files remain readable with their existing Undo snapshots intact.
Older value-only sessions load as frozen values.

Reuse the current default locations: `~/.config/marscalc/preferences.conf` for
preferences and `~/.config/marscalc/preferences.conf.session` for the calculation.
Honour `XDG_CONFIG_HOME` and the existing absolute `MARS_CALCULATOR_CONFIG`
override. Extend the existing length-prefixed session format with a new version:
a forward instruction table stores literal sources, constant identities, stable operation
identifiers, earlier operand positions and captured context; finish records identify stack
slots, answers, memory, Undo and Redo states. Native numeric records retain exact
integer/fraction data, binary significands, exponents, signs and actual precision
without converting results to display decimals. Serialise each shared instruction once.

The initial extension should reuse the existing lossless hexadecimal text
encoding for cached numbers. Fixed floating-point backends store their original
word bits; multiprecision floats store the precision, binary exponent, sign and
integer significand in hexadecimal. Exact integers and rational components also
use hexadecimal, and complex components are framed independently. These are
portable numeric records rather than raw C structures or rounded decimal output.
Their parsing occurs during session loading, independently of arithmetic.

Literal recipes additionally retain the user's original input digits, including
decimal exponents, so they can be evaluated afresh at a different precision.
Calculated values retain their operation recipes rather than treating displayed
digits as original input. At the maximum selected precision of 262144 bits, a
full-width scalar significand needs 32 KiB in binary or about 64 KiB as hexadecimal
text, plus metadata and any guard bits. Magnitude is represented by an exponent,
without expanding a large run of zeros. Canonical binary payloads remain a future
storage optimisation if measurements justify changing the established codec.

Debounce autosaving after committed calculations, stack/register changes and
draft edits, and flush the latest complete snapshot on normal close. Write a
temporary private file, sync it and atomically replace the previous session;
sync the containing directory after replacement and newly created parent directories
before publication. Report a final directory-sync error even if a complete new
snapshot is already visible; its crash durability has not been confirmed.
never expose a partially written list as the current state. Restore and
validate cached values before displaying the session, deferring numerical replay
until precision changes require it.

Keep this as a replacement snapshot rather than an appended operation log.
Compact instructions no longer required by live values, memory or retained Undo/Redo
states, and share repeated results when saving. Apply explicit instruction, byte
and replay-work limits. Never silently remove a live ancestor to meet a limit
or claim that a truncated recipe can still recover higher precision. The list
has a 65536-instruction and 64 MiB limit; numerical work also uses the existing
cooperative work budget and deadline. Worker copies share immutable 64-entry
pages, copying only a modified final page. AC clears MS, both answers, the
whole stack, Undo and Redo, releases the old list and starts a new empty list.

## Skins and buttons

Reuse the complete
[MARS Lab skin catalogue](../mars-lab.md#appearance-skins), rather than selecting
only a few palettes. The current artwork lives in
`tools/mars_lab/assets/skins/`; the theme and surface rules live in
`tools/mars_lab/assets/css/theme.css` and `skins.css`.

Aim for a shared theme source, with calculator-specific layout and keypad rules.
New or corrected Lab skins should not require maintaining an unrelated second
catalogue. Preserve the character of each skin while keeping digit, operator,
function and action keys easy to distinguish.

Buttons should have convincing resting, hovered, pressed, selected, disabled and
keyboard-focus states. Visual depth and decorative backgrounds must not reduce
label contrast, obscure mathematical symbols or make the calculator difficult
to use. Provide comfortable mouse targets, a usable numeric keypad, visible
shortcuts and sensible resizing and desktop scaling.
The action and function controls share the mathematical keys' grid, button shape,
spacing and depth. Every button occupies one cell, including **ƒ(x)** in both
entry modes. Infix provides backspace beside the chooser; RPN groups its stack
controls along the top, keeping memory controls paired and Copy near the stack controls when space permits.
All keypad rows share extra window height evenly, enlarging the buttons
while the display retains its fixed height. Scrollbars use the full display area.
The complete control layout determines the minimum window size, keeping every
key visible when shrinking the window. Long results scroll inside the display.

Optional buttons use a fixed priority: twelve common functions, four named
constants (φ, γ, Catalan G and Apéry ζ(3)), then sixteen further functions.
The final eight add normal cumulative/inverse probability, xeˣ, both real Lambert W
branches, erfc and the two inverse error functions. Keep the normal pair adjacent
and the Lambert trio ordered as xeˣ, W₀ and W₋₁.
Consider fifteen layouts with up to four added columns on the left or five rows
above the mathematical keys, using only rectangles with at most 32 extra cells.
Use the actual allocated keypad area. Add cells only when they
can remain at least 92 by 54 logical pixels, allowing eight-pixel column gaps
and six-pixel row gaps. These targets govern optional keys; the permanent keypad
retains its ordinary GTK minimum.

Prioritise the number of visible shortcuts, then maximise the smaller of the
normalised cell width and height. Retain a fitting existing arrangement unless
another exposes more functions or improves that score by at least eight percent.
This hysteresis avoids repeated direction changes during small resizes. Every
button shares one homogeneous grid cell, including utilities and constants.
When extra constants appear, group them with π, e and i in a compact block.
Use the lower left of added columns, or part of the added rows when no column
fits, and move function shortcuts into the original three constant cells.
Insert additional rows before the modifier row, keeping Inv immediately above
sin and Hyp immediately above cos at every size. The other modifier-row controls
move together with them.
Digits and arithmetic operators retain their relative positions, with Enter anchored at the
bottom right. RPN puts Swap, Drop, both rolls, Stack and Dup together along the
top; memory store/recall remain a pair. Copy takes an upper expanded utility
position when it fits; nCr can occupy its former cell near power. Round, floor
and ceil remain in the function chooser, with Γ, Γ⁻¹ and beta using their
scientific priorities. Log-gamma remains in the chooser. Cube root stays near
square root, while nth root sits below power at the right edge.
Base-ten and natural exponentials touch each other.
Reserve connected two/three-cell patterns nearest the permanent function, moving
that function with its family where needed, then fix the nth-root and Copy positions.
Pack the other scientific cells as ordered probability/error, gamma/beta,
Lambert, complex-component, magnitude/sign, integer and angular families.
Prefer rectangular error-function blocks with forward functions above inverses,
using compact rows, columns or corners where necessary. A bounded geometry-only
search handles the supported shapes and caches coordinates by geometry and
available-cell mask; resizing never searches operation names or evaluates mathematics.
Keep Copy when it fits without moving a root or exponential key. Ctrl+C copies
the complete entry or exact underlying value when no text is selected, while
explicit selections retain the native editor's ordinary copying behaviour.
Infix has a backspace key in the original Stack position, keeping the
function chooser one cell wide in both modes. Optional widgets never
raise the window's permanent minimum. Visibility filters the chooser through the
catalogue's static perfect hash, including aliases; no function becomes inaccessible.
Measure the permanent minimum directly from the fixed keys, independently of
their current grouping, so an expanded layout cannot prevent later shrinking.

The prototype uses GTK 4 directly. It reads the maintained Lab palette
declarations, adapts their colours to native GTK CSS, and reuses their SVG
artwork. Website CSS is not passed directly to GTK. All fourteen current skins
are selectable, including Earth. Digits, decimal point and sign share a brighter
background tinted with the skin's secondary accent and larger, heavier labels,
keeping the number-entry block distinct from constants and functions in every skin.
The Earth palette is present; faithfully
reproducing its layered decorative landscape remains further appearance work.

## MARS subset and application boundaries

Keep the arithmetic, numerical functions, parsing and formatting in native MARS.
The UI should send typed operations or input to the native controller and display
its results. It must not implement a competing arithmetic engine or round-trip
numbers through a UI language's ordinary floating-point type.

The likely starting subset is:

| Facility | Responsibility |
| --- | --- |
| `number_t` and its required numerical backends | Exact values, configurable precision and numerical operations in both modes |
| Calculator input controller | Numeric infix parsing and RPN operations using the same native number APIs |
| `string_t` and formatting facilities | Lossless input handling, display notation and copyable results |
| Computation control | Cancellation, bounded work and responsive evaluation |
| A calculator-owned controller | RPN stack, entry state, mode selection, memory and Undo/Redo |

Basic and scientific layouts are the natural starting point. Complex numbers,
exact fractions and additional numerical families are candidates supported by
the engine; their initial keypad and workflow scope is still to be agreed.
Symbolic solving, plotting, almanac functions and the other Lab workspaces are
not prerequisites for a useful first calculator.

The build provides `libmarsnum.a` and versioned `libmarsnum.so.0`, with a `libmarsnum.so` linker symlink,
as the numerical runtime. Local Marscalc and full `libmars.so` reuse the shared form; standalone deb/Snap
builds embed the static form so the downloads remain self-contained.
See [Numerical runtime libraries](../building.md#numerical-runtime-libraries) for its scope
and linking requirements. It excludes the symbolic expression engine and its
matrix, equation and calculus dependencies. Number masks, percentages and colours
remain available without jurisdiction or SQLCipher; jurisdiction-aware currency
formats require full MARS. The prototype now has a bounded numeric Pratt parser and a
typed RPN controller using native number operations for arithmetic. This is a
usable starting boundary, rather than a promise of the smallest possible package.
Keep the desktop shell's dependencies separate from those of the numerical engine;
this library target does not decide the desktop toolkit or repository placement.
Use public MARS APIs and shared assets; do not copy mathematical code or depend
on private implementation headers to achieve a smaller application.

Saved preferences cover entry mode, angular convention, skin, exact working precision
and window width and height. Capture GTK's remembered size on normal close and
restore it at startup; retain the natural minimum that keeps every keypad row visible.
The current session snapshot restores the calculation, both history directions and complete stack on
reopening. The replay list extends that same bounded storage, with
explicit clearing controls. Ordinary use must not create an indefinitely
growing history store.

## Tool or separate project?

The initial implementation is a MARS tool. Keeping its controller and GTK shell
separate leaves later extraction possible.

| Option | Advantages | Trade-offs |
| --- | --- | --- |
| A tool in the MARS repository | Immediate access to the engine, skins, shared controls and regression tests; coordinated changes | Must keep its build, dependencies and release packaging distinct from the full Lab |
| A separate desktop project | Independent application identity, release schedule and packaging | Requires a stable MARS subset, a shared-theme distribution strategy and coordination across repositories |

The `make calculator` target implements that initial tool boundary inside MARS.
The controller has no GTK dependency, and the GTK executable links only the
numerical distribution rather than the full MARS library.

Controlled declarations shared by native sources and tests live in
`tools/mars_calc/internal`. These headers do not include implementation headers.
Controller storage, replay pages and numerical callback layouts remain private
in `src`. Headless fixtures inspect opaque state through a narrow test interface;
its implementation is linked only into the test executable.

## Using the first prototype

For usage instructions, worked examples and current screenshots, see the
[Marscalc user guide](../marscalc.md).

Install GTK 4 development files on Ubuntu with `sudo apt install libgtk-4-dev`.
Build with `make marscalc` (or `make calculator`) and launch with
`make calculator-run`. The executable is
`tools/mars_calc/build/release/marscalc`; add `DEBUG=1` for the debug build.
The window title is **Mars Desktop Calculator**. `make install-marscalc`
installs the executable, launcher, scalable calculator icon and shared skin assets using the usual prefix
and `DESTDIR`; `make uninstall-marscalc` removes those calculator files.
The `install-calculator` and `uninstall-calculator` targets perform the same operations.
For a per-user Ubuntu installation, use `make install-marscalc PREFIX="$HOME/.local"`.
GTK development files are checked only when a build needs compilation or linking,
so an up-to-date executable can be installed using its runtime libraries alone.
This registers **Mars Desktop Calculator** in the application menu and supplies
its dock icon. Building or launching the executable directly does not install
the desktop entry. After installation, close any existing calculator window
and launch it from the application menu; it can then be pinned to the dock.

The [SVG application icon](../../tools/mars_calc/assets/org.mars.marscalc.svg)
uses a bold calculator silhouette, a single π display, large unlabelled keys
and an accent-coloured equals key, keeping it legible at small dock sizes.
The header and native window icon follow the chosen
skin using the existing Lab palette; recolouring happens in memory from one
shared SVG drawing. The dock and application-menu icon follow the selected
skin too. On startup and skin changes, Marscalc publishes a per-user SVG and
updates only the launcher's `Icon` key, preserving the application identity and
pinned dock entry. The saved skin restores the icon on the next launch.
The SVG filename identifies its contents, allowing Ubuntu to refresh its cached
icon without a calculator restart or a change to the global icon theme.

Generated icons live under `$XDG_DATA_HOME/marscalc/icons`, defaulting to
`~/.local/share/marscalc/icons`. Atomic replacements publish the complete SVG
before changing the launcher; the previous generated icon is removed, and a
lock serialises overlapping windows. With several windows using different skins,
the shared dock icon follows the most recently selected skin. GUI regression
checks use isolated launcher and icon directories.

The header's **settings gear** opens all persistent controls: entry mode, angle
unit, skin, the shared precision slider and custom precision
in bits or digits. Compact header indicators show `INFIX` or `RPN`, `RAD` or
`DEG`, and precision such as `78 dig. / 256 bits`. Entry mode and angle unit are
compact text buttons: clicking toggles the corresponding Settings selector,
reusing its draft preservation, controller updates and preference persistence.
They support keyboard activation, expose descriptive accessible labels, and are
disabled during worker transactions. The function search field,
numeric editors and settings dropdowns, including open
option lists and their hover, selection and focus colours, use the selected skin.
The main surface retains the display and keypad; **Inv**, **Hyp**, **° ′ ″**, **ƒ(x)** and **Stack** sit
directly above the trigonometric keys. Settings are unavailable during an active
calculation, preventing changes from racing its worker transaction.
Close Settings with its **×** button, the cog, an outside click or Escape.
Switching custom precision between bits and digits converts the displayed
value immediately: **256 bits → 78 digits → 256 bits**. It also converts a
pending edit, retaining both representations to avoid rounding drift when
switching back. The working precision changes only when **Apply** is pressed;
changing the unit alone, or applying an unchanged converted value, preserves
the exact bit precision. The slider still applies its selected precision immediately.
The cog still toggles Settings closed after changing any setting, including
the degrees/radians selector. The settings surface leaves the main window
available for pointer input; its nested selectors manage their own input grabs.
`make -j1 test_calculator_gui` checks real cog clicks after changing entry mode,
angles, skin and precision, as well as Escape, outside clicks and the close
button. This optional regression check requires Xvfb and the XTEST runtime
library (`libxtst6`); it uses an isolated display and temporary preferences.
Escape closes an open selector first, then the Settings menu. Calculator
shortcuts yield to popover controls, preserving unfinished input while a menu
is dismissed; the Functions search menu also closes with Escape.

Choose Infix or RPN in Settings. Each mode retains its own unfinished
entry, and switching modes preserves the answer and RPN stack. Enter evaluates
infix input; in RPN it pushes the entry, or duplicates the top operand when the
entry is empty. Binary RPN operations use the next-to-top operand on the left.
A pending entry and the requested RPN operation commit together, so an error
does not leave an unwanted operand on the stack. MS stores the current result;
MR recalls it. AC discards the complete calculation, including MS, both answers,
the stack, Undo, Redo and the replay list. Other actions can be undone and redone;
history traversal restores the calculation at the current selected precision.

In RPN mode, **π**, **e** and **i** immediately push their numerical values
and display the resulting stack value. π and e use the selected working precision.
The RPN keypad uses Dup in place of ans; typed `ans` remains available and retains
the stored answer's precision. A pending entry is pushed beneath the
constant in the same transaction, so pressing π after typing `2` leaves 2 and π on
the stack, with the numerical value of π displayed. One Undo reverses the entire
keypress. Invalid pending input or a full stack preserves the previous values and
the unfinished entry. In Infix mode π and e insert their numerical digits at the
selected precision. Adjacent operands receive an explicit multiplication sign,
so entering `2` then pressing π multiplies 2 by the inserted value rather than
joining their digits. The i key inserts the imaginary unit; ans retains its
reference to the stored answer.
The native controller provides this transaction as `calc_push(calculator, input, pending)`;
an empty pending string pushes only the requested value.

There is one display. It shows the pending input while editing and the complete
answer after evaluation. Typing a number starts a new entry; an Infix operator
continues from the stored answer through `ans`. In RPN mode, **Stack** temporarily
uses this same display to inspect all operands, then restores the previous input
or result. Escape closes stack inspection or discards the pending entry.
**Cancel** overlays the display once a calculation has run for 500 milliseconds, without taking
space from the keypad or changing its button positions. It requests cooperative
cancellation; Escape is available immediately. Remove the pending reveal on
completion or close, and give queued completions priority over the reveal to
avoid flashing a button for finished work. Error messages
appear in the main display when an operation fails. Escape restores its previous
entry or answer; typing starts a fresh entry without treating the diagnostic as mathematics.

Mode, angular convention, exact working precision (including custom values) and skin are restored
between launches. Preferences are replaced atomically in the small per-user file
`$XDG_CONFIG_HOME/marscalc/preferences.conf`, falling back to
`$HOME/.config/marscalc/preferences.conf`. `MARS_CALCULATOR_CONFIG` may specify
an absolute alternative filename. Missing or malformed fields use Infix,
256 bits, Earth and radians; an unavailable skin also falls back to Earth. Preference
changes are saved after a short delay and flushed when the window closes.

The **Inv** toggle immediately above the keypad switches `sin`, `cos` and `tan` to `sin⁻¹`, `cos⁻¹` and
`tan⁻¹`, using `asin`, `acos` and `atan`. It stays selected until pressed again,
including across entry-mode and skin changes. In Infix mode, select Inv and
`sin⁻¹`, then enter `0.5)` and press Enter. In RPN mode, enter `0.5`, select
Inv and press `sin⁻¹`. With RAD selected, both compute π/6 radians, approximately 0.523598775598.
With DEG selected, the result is 30 degrees.
The `1/x` key remains the reciprocal operation.

The neighbouring **Hyp** toggle switches the trig keys to `sinh`, `cosh` and `tanh`.
Select both Inv and Hyp for `sinh⁻¹`, `cosh⁻¹` and `tanh⁻¹`, invoking `asinh`, `acosh`
and `atanh`. Hyperbolic functions are independent of RAD/DEG. Both toggles remain
selected across mode and skin changes until pressed again, and restore with the saved session.
For example, Hyp with `ln(2)` on the sine key gives 0.75; Inv and Hyp with `sinh(1)`
on that key gives 1, in either entry mode.

The **!** key applies factorial: in Infix, enter `5`, press ! and Enter to obtain
120; in RPN, enter `5` and press ! to obtain 120. With no pending RPN entry, !
uses the top operand. It occupies the former Dup key position; empty-entry Enter
continues to duplicate the top operand.

For finite non-integers, including complex arguments, factorial uses `Γ(x + 1)`
at the selected precision. Non-negative integers retain exact factorials within
the existing 1000000 work limit; negative integers remain poles and report an error.

Infix input supports precedence, right-associative powers, parentheses,
implicit multiplication, complex values, postfix percentages and `ans`.
The **EE** key enters a decimal exponent: **1 EE 122 ±** produces the pending
entry `1e-122` in either mode. While editing an exponent, **±** toggles that
exponent's sign without evaluating it or changing stored operands. Other uses
retain ordinary numerical negation. Euler's constant **e** and **exp** remain
separate keys. Every row has six equal-width keys: Copy occupies the last top-row
position, ans (Dup in RPN) sits beside Stack, and EE shares the bottom row with i, e, a/b, !
and Enter. RPN replaces the parentheses with Roll ↓ and Roll ↑, which rotate
the whole stored stack in opposite directions. Stack controls retain pending
entry text and each non-trivial roll has one undo step. Undo uses **Ctrl+Z** instead of a dedicated button;
Redo uses **Ctrl+Shift+Z** or **Ctrl+Y**, and both histories survive reopening.
Choose radians or degrees in Settings for circular functions in both entry modes;
the header shows **RAD** or **DEG**. Forward
trigonometric functions accept that unit; inverse functions, `atan2` and `arg`
return it. Clausen angles also follow the setting. Complex circular arguments
and inverse results scale as a whole. Hyperbolic functions and normalised `sinc`
keep their usual dimensionless definitions. Symbolic variables, matrices,
equations and plotting are excluded.
Exact degree quadrants use native constant values, including zero for
`sin(180)`; circular poles such as `tan(90)` are rejected before an operation
can change the stack or answer.

The **° ′ ″** button switches a real angle to degrees, minutes and seconds in
the same display, then changes its caption to **Dec**. Press **Dec** to return
to decimal in the selected unit. In DEG mode, `12.5` displays as `12°30′00″`;
in RAD mode, `pi/2` displays as `90°00′00″`, and Dec restores the original
decimal radians. It converts the pending entry, or the current answer when
there is no pending entry. An RPN entry is committed
atomically with conversion; invalid or complex inputs preserve the previous
answer and stack. Converting an existing answer does not reevaluate it or
resample `rand()`. Stored values and the complete numeric clipboard value are
preserved. Switching back restores the original stored value without a second
rounded conversion. Editing, Escape or the next calculation restores ordinary
numeric display and the **° ′ ″** caption. This display choice is not saved as a preference.

Applying a function to a DMS result silently returns to decimal first and uses
the stored angle in its original unit. For example, in RAD mode `pi/2` displays
as `90°00′00″`; pressing **sin** then displays the decimal result **1**. This
works from the keypad and the Functions menu in both entry modes. A failed
operation keeps the original value and displays it in decimal with its error.
In Infix mode, unary functions also apply immediately to an ordinary displayed
answer. Functions needing further arguments start a call with `ans` as the first
argument; enter the remaining arguments before evaluating. The native controller
uses `calc_apply_answer(calculator, operation, argument_count)` for zero- and
one-argument answer functions, without parsing displayed digits or DMS text.

DMS formatting uses native arithmetic, with the sign applying to the whole
angle. Seconds round before decomposition and carry through minutes/degrees;
angles are not reduced modulo a full turn. Fractional seconds omit trailing
zeroes. The conversion button derives its fractional-second places from the
stored precision, reserving six decimal guard places for conversion and carries.
`calc_result_dms_text(calculator, places)` requests a specific fractional-second
precision without changing the stored answer or working precision. Both interpret
the value in the selected angular unit, converting radians to degrees before
formatting. Decimal output always retains the original unit and precision.

`dms(degrees,minutes,seconds)` constructs an angle in the selected unit. Degrees
must be a real integer, minutes an integer in [0,60), and seconds a real value
in [0,60). The degree sign applies to all components; use `-dms(0,30,0)` for
minus half a degree. Explicit `degrees(radians)` and `radians(degrees)` conversions
always perform the named conversion, regardless of RAD/DEG mode.

```c
#include "format-t.h"
#include "calc_engine.h"

int main(void)
{
    calc_t *calculator = calc_new();
    bool ok = calc_set_angle_mode(calculator, CALC_DEGREES) && calc_enter(calculator, "asin(0.5)");
    number_t value = calc_result(calculator);
    if (ok)
        ok = fmt_print("DEG asin(0.5): {value:0.000000}\n", FMT(value)) >= 0;
    num_destroy(&value);
    ok = calc_enter(calculator, "dms(12,34,56.789)") && ok;
    string_t *angle = calc_result_dms_text(calculator, 6);
    if (ok)
        ok = angle && fmt_print("DMS: {angle}\n", FMT(angle)) >= 0;
    string_free(angle);
    ok = calc_set_angle_mode(calculator, CALC_RADIANS) && calc_enter(calculator, "dms(30,0,0)") && ok;
    angle = calc_result_dms_text(calculator, 6);
    if (ok)
        ok = angle && fmt_print("RAD as DMS: {angle}\n", FMT(angle)) >= 0;
    string_free(angle);
    value = calc_result(calculator);
    if (ok)
        ok = fmt_print("RAD dms(30,0,0): {value:0.000000000000}\n", FMT(value)) >= 0;
    num_destroy(&value);
    ok = calc_enter(calculator, "pi/2") && ok;
    angle = calc_result_dms_text(calculator, 6);
    if (ok)
        ok = angle && fmt_print("RAD before sin: {angle}\n", FMT(angle)) >= 0;
    string_free(angle);
    ok = calc_apply_answer(calculator, "sin", 1) && ok;
    value = calc_result(calculator);
    if (ok)
        ok = fmt_print("RAD after sin: {value:0.000000}\n", FMT(value)) >= 0;
    num_destroy(&value);
    calc_free(calculator);
    return !ok;
}
```

Output:

```text
DEG asin(0.5): 30.000000
DMS: 12°34′56.789″
RAD as DMS: 30°00′00″
RAD dms(30,0,0): 0.523598775598
RAD before sin: 90°00′00″
RAD after sin: 1.000000
```

The **Functions** menu, labelled **ƒ(x)**, exposes additional functions in both entry modes.
Functions available on the keypad, including all Inv/Hyp combinations and their
aliases, are omitted. The menu derives these exclusions from the same key descriptions
used to construct the keypad. The `dms(degrees,minutes,seconds)` constructor remains
available because it differs from the **° ′ ″** display conversion; `mod` also remains
available because it is a remainder operation rather than a percentage.
Search by function name or mathematical family, select a row to see the
argument order, then press **Use function**. In Infix mode this inserts a call;
finish its arguments and closing parenthesis before evaluating. In RPN mode it
applies the function to the top operands, including a pending entry, in the
displayed order. A three-argument function consumes the oldest of those operands
as its first argument. Variable-argument functions provide an **Arguments**
control; the ordinary keypad remains available.

The current catalogue has 191 names and aliases, indexed by a minimal perfect
hash with no empty name slots. Parser, RPN controller and chooser share that
catalogue; the menu filters it without a second function list in the GUI. All names,
including keypad operations and their aliases, may still be typed
directly, for example `gamma(6)` or `bessel_j(0,2)`. Function names in Infix
input are case-insensitive; the controller's RPN API takes exact lower-case
catalogue names.

| Family | Names |
| --- | --- |
| Angles | `degrees`, `dms`, `radians` |
| Arithmetic | `abs`, `add`, `arg`, `cbrt`, `ceil`, `circ`, `conj`, `cubrt`, `div`, `floor`, `hypot`, `im`, `imag`, `inv`, `ldexp`, `mod`, `mul`, `mul_pow10`, `neg`, `pow`, `pow10`, `rand`, `re`, `real`, `rect`, `remainder`, `root`, `round`, `roundn`, `rounds`, `sgn`, `sign`, `sinc`, `sqr`, `sqrt`, `square`, `step`, `sub`, `tri` |
| Trigonometric | `acos`, `acosec`, `acot`, `acsc`, `arccos`, `arccovercos`, `arccoversin`, `archacovercos`, `archacoversin`, `archavercos`, `archaversin`, `arcsin`, `arctan`, `arcvercos`, `arcversin`, `asec`, `asin`, `atan`, `atan2`, `cos`, `cosec`, `cot`, `covercos`, `coversin`, `csc`, `hacovercos`, `hacoversin`, `havercos`, `haversin`, `sec`, `sin`, `tan`, `vercos`, `versin` |
| Hyperbolic | `acosech`, `acosh`, `acoth`, `acsch`, `asech`, `asinh`, `atanh`, `cosech`, `cosh`, `coth`, `csch`, `sech`, `sinh`, `tanh` |
| Hypergeometric | `appell_f1`, `appell_f2`, `appell_f3`, `appell_f4`, `hypergeometric`, `hypergeometric_pfq`, `lauricella_f` |
| Bessel and Struve | `bessel_i`, `bessel_j`, `bessel_k`, `bessel_y`, `lommel_s`, `struve_h`, `struve_l` |
| Gamma and beta | `beta`, `binomial`, `digamma`, `fact`, `factorial`, `gamma`, `gammainc_lower`, `gammainc_p`, `gammainc_q`, `gammainc_upper`, `gammainv`, `lgamma`, `logbeta`, `polygamma`, `qdigamma`, `tetragamma`, `trigamma` |
| Probability and error functions | `beta_pdf`, `erf`, `erfc`, `erfcinv`, `erfinv`, `logbeta_pdf`, `normal_cdf`, `normal_inv`, `normal_logpdf`, `normal_pdf`, `normal_quantile` |
| Integer and bit operations | `bit_and`, `bit_length`, `bit_not`, `bit_or`, `bit_xor`, `clear_bit`, `fib`, `fibonacci`, `gcd`, `is_prime`, `isqrt`, `lcm`, `modinv`, `next_prime`, `partition`, `powmod`, `prev_prime`, `set_bit`, `shl`, `shr`, `test_bit` |
| Polynomials | `chebyshev_t`, `chebyshev_tn`, `chebyshev_u`, `chebyshev_un`, `hermite`, `hermite_hn` |
| Zeta and polylogarithms | `clausen`, `clausen2`, `dilog`, `harmonic_poly`, `legendre_chi`, `lerch_phi`, `polylog`, `polylog1`, `zatahp`, `zeta`, `zetah`, `zetap` |
| Exponential and logarithmic | `e1`, `ei`, `exp`, `lg`, `li`, `ln`, `log`, `log10` |
| Lambert functions | `lambert_s`, `lambert_w0`, `lambert_wm1`, `lambert_wn`, `productlog`, `xexp` |

`log`, `log10` and `lg` mean base ten; `ln` is the natural logarithm.
`xexp(x)` composes native multiplication and exponentiation, without text conversion,
and shares the selected precision and work control with the Lambert inverse functions.
The normal-distribution shortcuts use mean zero and standard deviation one.
Φ(z) gives cumulative area, and Φ⁻¹(p) finds its z-score through native inverse
erfc, choosing the smaller probability tail to retain precision. The inverse's
endpoints are infinite and therefore follow the calculator's non-finite error behaviour.
Factorial also accepts postfix `!`, including the RPN keyboard shortcut.
`bit_not` complements the operand's significant bits, following MARS's
non-negative integer convention: `bit_not(5)` gives `2`.

Constants use the number module's shared spellings, including `pi`/`π`,
`e`, `i`, `ln2`, `sqrt2`, `phi`/`φ` and `@gamma`/`γ`.
They are evaluated at the selected working precision. `gamma(x)` calls the
gamma function; bare `gamma` denotes the Euler–Mascheroni constant. Numerical
functions retain their native MARS domains, branch conventions and convergence
limits. In particular, q-digamma currently uses the fixed qfloat/qcomplex backend
(about 31–32 significant decimal digits), even at a higher working precision.

Functions with parameter sequences use scalar arguments, so no matrix or
symbolic engine is needed:

- `hypergeometric_pfq(p,q,z,a1,...,ap,b1,...,bq)` gives the upper and lower
  parameter counts first, then the argument and parameter values.
  `hypergeometric_pfq(1,0,0.5,2)` evaluates to `4`.
- `lauricella_f(a,c,b1,x1,b2,x2,...)` takes paired parameters and coordinates.
  `lauricella_f(1,1,1,0.5,1,0.25)` evaluates to `8/3`.

Calls accept up to 64 scalar arguments. Fixed functions include Appell F1/F4
with six arguments and F2/F3 with seven. In RPN, `calc_apply()` selects the
fixed arity; `calc_apply_n()` accepts an explicit count for parameter sequences.
Both commit atomically and preserve operands and undo history on failure.
Integer parameters must be integral and real before conversion. Factorial and
Fibonacci indices are limited to 1000000, Clausen orders to 1–65536 and polygamma
orders to 0–65536. Bit indices and shift magnitudes are limited to 262144;
rounding places to ±262144; significant digits to 1–78913; decimal/binary scaling
exponents to ±1000000. Existing numerical backend work limits still apply.
Infix arguments may include infinity where a native function accepts it;
completed results and RPN stack values must be finite.

This runnable controller example demonstrates special functions and a
three-operand RPN calculation:

```c
#include "format-t.h"
#include "calc_engine.h"

int main(void)
{
    const char *inputs[] = {
        "gamma(6)+binomial(10,3)",
        "appell_f2(-1,2,3,4,5,0.1,0.2)",
        "hypergeometric_pfq(1,0,0.5,2)"
    };
    calc_t *calculator = calc_new();
    bool ok = calculator != NULL;
    for (size_t i = 0; ok && i < sizeof inputs / sizeof *inputs; ++i) {
        ok = calc_enter(calculator, inputs[i]);
        if (ok) {
            number_t value = calc_result(calculator);
            ok = fmt_print("{input} = {value:0.00}\n", FMT(input, inputs[i]), FMT(value)) >= 0;
            num_destroy(&value);
        }
    }
    ok = calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "2") &&
         calc_enter(calculator, "10") && calc_apply(calculator, "powmod", "17") && ok;
    number_t result = calc_result(calculator);
    if (ok)
        ok = fmt_print("RPN powmod: {result}\n", FMT(result)) >= 0;
    num_destroy(&result);
    calc_free(calculator);
    return !ok;
}
```

Output:

```text
gamma(6)+binomial(10,3) = 240.00
appell_f2(-1,2,3,4,5,0.1,0.2) = 0.83
hypergeometric_pfq(1,0,0.5,2) = 4.00
RPN powmod: 4
```

Compile controller examples with `-Iinclude -Itools/mars_calc/include` and link
the calculator core objects with `libmarsnum`; the full tool build provides the
additional file support used by preferences.

The shared precision slider offers the Lab's 53-bit, 106-bit, 192-bit and
successive 64-bit steps up to 6656 bits. Custom precision accepts up to 262144
bits, in bits or decimal digits. Lowering precision also rounds the current
approximate answer and X in RPN, without resampling random values; Undo restores
the preceding values. Raising precision affects future work, including new
operations on retained operands; their earlier rounding is not recovered. The single display
scrolls complete values horizontally without wrapping; Copy transfers the complete result in parseable
calculator syntax. Answers and stack entries use decimal presentation by default.
Exact fractions remain exact internally and use numerator/denominator on the
clipboard. Complex components retain their exact fractions too.

The **%** key and keyboard shortcut toggle percentage display without changing
the stored value. In RPN, `1`, Enter, `2`, **÷**, **%** displays **50%**;
entering `0.355` and pressing **%** displays **35.5%** in either mode. The key
changes to **Dec**; press it again to restore `0.5` or `0.355`. A pending entry
is evaluated once, and in RPN it is pushed once. Toggling an existing answer
never duplicates or rescales a stack operand and does not add undo history.
Functions and arithmetic leave percentage or fraction presentation and return
their result in decimal, using the original native value. Percent and DMS
require real values. Presentation is temporary and is not a saved setting.

Fractions can be entered and calculated in both modes. Type `1/3` in Infix, or
enter the numerator, press **a/b**, then enter the denominator in either mode.
**Ctrl+/** performs the same entry action. The a/b key occupies the former rand
position; **rand** remains available in **ƒ(x)**. In RPN, a/b inserts **⁄** into
the pending entry without executing division; **÷** and the ordinary `/` shortcut
retain their RPN division action. Press Enter to push a complete fraction, or
apply an operation to use it as the pending operand. When an answer is shown,
this key reads **Frac**: press it to display exact fractions, then **Dec** to
restore decimal. **Ctrl+/** continues fraction entry using the stored answer
as its numerator. The three views—percentage, fraction and DMS—are mutually exclusive.

After the first two fraction fields, the key changes to **a b/c**, with a
full-sized **a** and smaller **b/c**. Enter **1 → a/b → 2 → a b/c → 3** for
one and two thirds, **1⅔**. Enter, equals or the next operator completes the
operand; a completed answer restores **Frac**. Frac displays improper ratios
as mixed numbers without changing their exact stored values.

The fraction separator **⁄** groups numerator and denominator before powers
and postfix operations: `2⁄3^2` means `(2/3)^2`. Ordinary `/` retains its usual
division precedence, so `2/3^2` means `2/(3^2)`. Parentheses remain available for
explicit grouping. Pasted single-glyph fractions such as `½`, stacked fractions
such as `¹²⁄₃₅`, and mixed numbers such as `2½`, `2 ½` or `2¹⁄₂` are accepted.
A mixed number requires an integer whole part and a proper fractional part;
write `2+1/3` for an entirely ASCII spelling. Division by zero and incomplete
fractions are rejected without changing existing operands.

Exact rational arithmetic retains reduced fractions internally, within the
native rational-size budget, while displaying decimal answers initially.
**Frac** reveals these fractions explicitly. Decimal input and inexact functions
retain their numerical approximations; fraction presentation does not guess
ratios for values such as π. Integers stay integers. The controller exposes
`calc_result_text()` for the default decimal view and `calc_result_present()`
with `CALC_DECIMAL`, `CALC_FRACTION`, `CALC_PERCENT` or `CALC_DMS` for explicit
presentation. These functions preserve stored precision, values and history.
`calc_value_text()` provides the same decimal policy for other values such as
stack entries. The expression parser still accepts a literal `50%` as the
number `0.5`; the interactive % key changes presentation instead.

```c
#include "format-t.h"
#include "calc_engine.h"

int main(void)
{
    calc_t *calculator = calc_new();
    bool ok = calc_enter(calculator, "1/2+1/3");
    string_t *text = calc_result_present(calculator, CALC_FRACTION);
    if (ok)
        ok = text && fmt_print("Infix: {text}\n", FMT(text)) >= 0;
    string_free(text);
    ok = calc_enter(calculator, "2½+1⁄3") && ok;
    text = calc_result_present(calculator, CALC_FRACTION);
    if (ok)
        ok = text && fmt_print("Mixed: {text}\n", FMT(text)) >= 0;
    string_free(text);
    ok = calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "1⁄3") &&
         calc_apply(calculator, "+", "1⁄6") && ok;
    text = calc_result_present(calculator, CALC_FRACTION);
    if (ok)
        ok = text && fmt_print("RPN: {text}\n", FMT(text)) >= 0;
    string_free(text);
    ok = calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "1/2") && ok;
    text = calc_result_text(calculator);
    if (ok)
        ok = text && fmt_print("Decimal: {text}\n", FMT(text)) >= 0;
    string_free(text);
    text = calc_result_present(calculator, CALC_PERCENT);
    if (ok)
        ok = text && fmt_print("Percent: {text}\n", FMT(text)) >= 0;
    string_free(text);
    text = calc_result_present(calculator, CALC_FRACTION);
    if (ok)
        ok = text && fmt_print("Fraction: {text}\n", FMT(text)) >= 0;
    string_free(text);
    text = calc_result_text(calculator);
    if (ok)
        ok = text && fmt_print("Restored decimal: {text}\n", FMT(text)) >= 0;
    string_free(text);
    ok = calc_enter(calculator, "0.355") && ok;
    text = calc_result_present(calculator, CALC_PERCENT);
    if (ok)
        ok = text && fmt_print("Decimal input as percent: {text}\n", FMT(text)) >= 0;
    string_free(text);
    calc_free(calculator);
    return !ok;
}
```

Output:

```text
Infix: ⅚
Mixed: 2⅚
RPN: ½
Decimal: 0.5
Percent: 50%
Fraction: ½
Restored decimal: 0.5
Decimal input as percent: 35.5%
```

The synchronised README controller example evaluates `1/3+2/3`, then enters
9 and divides by 4 in RPN, followed by inverse sine of 0.5. Its decimal transcript is:

```text
Infix: 1
RPN: 2.25
Inverse sine: 0.523598775598
```

Run `make -j1 test_calculator` for the SQL-backed numeric cases, stateful
regressions and this README example, which runs last. GTK is not needed for
these headless tests. The executable also accepts `--evaluate` followed by
one quoted infix input without opening a window, and `--smoke-test` followed
by a PNG pathname to exercise native widgets on a real or virtual display.
This captures the main window and an additional `.settings.png` image of its
opened settings popover, after verifying every setting and the compact indicators.

Undo and Redo retain sixteen snapshots in total; the stack retains at most 64 operands.
Input is limited to 262144 bytes, allowing full numerical constants at maximum
precision, and nesting to 128 levels. Excessive powers
are rejected; worker calculations have cooperative cancellation, a work budget
and a ten-second deadline. These are execution guards rather than a guarantee
that every numerical backend operation can be interrupted immediately.
The current atomic session file retains the calculation, stack, memory, bounded
Undo/Redo snapshots and unfinished entries between launches. Preferences are saved
separately. There is no calculator database or appended history file. The
replay list provides higher-precision recomputation of those restored values.

## First prototype and decisions still needed

The first prototype should establish desktop usability, the two entry modes,
full-precision results, the shared precision control and faithful skins before
expanding the function catalogue. Validate operand order, precedence, precision
changes, preservation of exact values, undo, mode switching and error recovery
in the native controller. Check keypad and keyboard behaviour in every skin,
including high desktop scaling and long numerical results.

The initial name, repository placement, toolkit, RPN rules and precision behaviour
are now implemented, including session recovery and precision replay. Further
display and keypad refinements remain possible.
