# Marscalc — Mars Desktop Calculator

Marscalc is a native desktop scientific calculator built with GTK 4 and the
`libmarscalc` calculator support library. It offers Infix and Reverse Polish Notation (RPN),
adjustable multiprecision arithmetic, real and complex numbers, exact fractions
and the same fourteen skins as MARS Lab. Close it normally and reopen to continue
with the same calculation, stack, memory and unfinished entry.

[![Marscalc in Infix mode with the Earth skin, showing the result 14](images/marscalc/infix-earth.png)](images/marscalc/infix-earth.png)

The screenshots show the current native application with isolated settings.
The main views contain the actual calculated results; the menu images are
framed to the visible popover. Click an image to inspect its original resolution.

## Build, launch and install

On Ubuntu, install the development files with `sudo apt install libgtk-4-dev`.
GTK 4.12 or newer is required for building; an up-to-date executable can be
installed using the runtime libraries alone. The other MARS prerequisites are
described in [Building](building.md).

From the project root:

| Command | Result |
| --- | --- |
| `make marscalc` | Builds `tools/mars_calc/build/release/marscalc`. |
| `make calculator-run` | Builds and opens the calculator directly from the project. |
| `make install-marscalc PREFIX="$HOME/.local"` | Installs the calculator, shared skin assets, application launcher and dock icon for your account. |
| `sudo make install-marscalc` | Installs system-wide under the default `/usr/local` prefix. |
| `make uninstall-marscalc PREFIX="$HOME/.local"` | Removes the per-user installation. |

After installation, open **Mars Desktop Calculator** from Applications and pin
it to the dock if desired. Normal launches bring the existing calculator window
forward. An explicit `MARS_CALCULATOR_CONFIG` profile permits a separate instance.
The installed copy needs updating after a rebuild;
the project copy launched by `make calculator-run` needs no installation.
Close and reopen a running calculator to load application or stylesheet changes.

## Entering numbers and expressions

There is one display. It shows your entry while you type and the answer after
evaluation. Use either the keypad or the keyboard. You can enter parentheses,
function calls, complex numbers and scientific notation directly.

**0–9**, the decimal point and **±** form a brighter number-entry block with
larger, heavier labels. Its background uses the selected skin's secondary accent;
constants and function buttons keep their own styling.

[![The Saturn skin with a distinct number-entry block and the expanded scientific shortcuts](images/marscalc/numeric-saturn.png)](images/marscalc/numeric-saturn.png)

To enter **1 × 10⁻¹²²** using the keypad, press **1**, **EE**, **1**, **2**, **2**,
then **±**. The editable display shows **`1e-122`**. Press **Enter** or **=** to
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
parentheses control grouping. For example, `2+3*4` gives **14**.

After an answer, typing a number starts a new entry. Pressing an arithmetic
operator continues from the stored answer. Unary functions can operate directly
on a displayed answer; functions with further arguments start a call using
`ans` as the first argument.

The **π** and **e** buttons insert their numerical digits at the selected
precision. The **i** button enters the imaginary unit; **ans** refers to the
stored answer. Adjacent numeric operands receive an explicit multiplication
operator when a constant button is used.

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

[![RPN mode in the Neptune skin, displaying one half as 50 percent](images/marscalc/rpn-neptune.png)](images/marscalc/rpn-neptune.png)

**Stack** temporarily shows the operands in the same display, with **X** at the
bottom, **Y** above it, then **Z** and **T**. Deeper levels use **R5**, **R6**, and
so on; the deepest operand appears first. Stack view uses smaller text and a
permanent vertical scrollbar, initially positioned at **X**. Scroll upwards to
inspect earlier operands. Press Stack again to return to the entry or answer
at the normal font size. **Swap** exchanges the top two operands;
**Drop** removes the top one. RPN replaces **(** and **)** with **Roll ↓** and
**Roll ↑**, and replaces **ans** with **Dup**. Roll ↓ moves the top operand to
the bottom of the whole stack; Roll ↑ reverses that rotation. Dup duplicates
the top stored operand. These stack controls preserve an unfinished entry;
press Enter first to put that entry on the stack. In RPN, π, e and i immediately push their
numerical values. Changing modes preserves the existing answer and stack, and
each mode retains its unfinished entry.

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
Expanding the display leaves less space for shortcut rows. Functions move back
into **ƒ(x)** whenever their buttons are hidden; aliases follow the same rule.
The nth-root button reads **ⁿ√x** in Infix and **ˣ√y** in RPN, where Y is the
radicand and X is the root order. For example, **27 → Enter → 3 → ˣ√y** gives **3**.

The next four shortcuts provide **φ** (golden ratio), **γ**
(Euler–Mascheroni), **G** (Catalan) and **ζ(3)** (Apéry). Each inserts a numerical
value at the selected precision. They form one compact group with **π**, **e**
and **i**, using the same button size as the rest of the keypad.
The same constants remain available through
**ƒ(x)** when their buttons are hidden. They are calculated natively; no fixed
decimal strings limit their precision.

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
real intervals, Lambert W can return a complex value.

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

The keypad and chooser share the catalogue's static perfect hash. Generated
membership bits include aliases and every Inv/Hyp combination; chooser rows use
direct catalogue indices. Neither route constructs a runtime hash table.
After changing `tools/mars_calc/data/functions.txt` or `keypad.txt`, run
`make -j1 regenerate-calculator-functions` to update both maintained C tables.

[![The themed function menu in Neptune, searching for binomial and showing two arguments](images/marscalc/functions-neptune.png)](images/marscalc/functions-neptune.png)

The catalogue includes integer and bit operations, gamma and beta functions,
probability and error functions, Bessel and Struve functions, polynomials,
Lambert functions, zeta and polylogarithms, and hypergeometric functions.

The executable embeds the calculator subset from `libmarscalc.a`, including basic
file routines for preferences and skin assets. The subset contains number,
qfloat, qcomplex, formatting, string, array, dictionary, diagnostic and computation
support. It excludes the symbolic engine, matrices, equations, integration,
almanac, jurisdiction and database modules. GTK supplies the desktop interface;
the calculator does not link the full MARS library or require SQLCipher.
`libmarscalc.a` and `libmarscalc.so` are the static and shared forms of this same
support library. The desktop application uses the static form.
You can also type a supported function call directly in the display. The
worked examples below include factorial, a binomial coefficient and a complex
magnitude.

### Selected special-function inverses

The ƒ(x) menu includes `zetainv`, `digammainv`, `trigammainv`, `tetragammainv`,
`invE1`, `invEi`, `invLi`, `diloginv`, `polylog1inv`, `lgammainv`,
`factorialinv`, `normal_pdfinv`, `normal_logpdfinv`, `invsinc`, `clausen2inv`
and `zetapinv`. The two Hurwitz operations are `invzetah_s(target, shift)` and
`invzetah_a(target, exponent)`. They are available in Infix input and through
RPN function application, and remain replayable when precision changes.

Each selects an explicit branch; see the [inverse branch table](number.md#selected-special-function-inverses).
For example, `factorialinv(120)` returns 5, `invsinc(0)` returns 1 and
`normal_pdfinv(normal_pdf(-2))` returns the non-negative root 2.
The normal-density inverse differs from `normal_inv`, which converts cumulative
probability into a standard-normal quantile. Invalid real targets and unresolved
complex continuations report an operation failure.

## Percentages and fractions

The **%** key changes how a value is displayed. It does not divide or otherwise
change the stored number. One half displays as **50%**, and **0.355** displays
as **35.5%**. While percentage display is active, the key reads **Dec**;
press it to restore decimal display. The keyboard's percent key performs the
same display action. A pasted expression containing a percentage literal is
parsed as a number instead: pasted `50%` has the value **0.5**.

Answers and stack entries use decimals by default. Exact rational values remain
exact internally. While entering a number, **a/b** inserts the fraction separator;
you can also use ordinary division. When an answer is displayed, the same key
reads **Frac**. Press it to show an exact fraction, then **Dec** to restore its
decimal presentation. For example, evaluating `1/2+1/3` and pressing Frac shows
**⅚**. For an approximate value, Frac tries continued fractions and repeating
groups that continue through the selected precision. It accepts only convincing
matches within one final displayed decimal digit. Real and imaginary components
are considered separately; unsuitable components stay decimal.

An inferred fraction's reduced denominator can have at most **two-thirds of the
selected significant-digit count**, rounded down. Power-of-ten-style denominators
from **10000** upwards are rejected, including their large reduced decimal forms.
These limits govern approximation; explicitly
stored exact fractions retain their existing exact presentation. Reconstruction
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

To calculate inverse sine in degrees, select DEG, evaluate **0.5**, turn on
**Inv**, and press **sin⁻¹**. The answer is approximately **30 degrees**;
the display retains the selected precision, including any final-digit rounding.

The **° ′ ″** button converts a real angle to degrees, minutes and seconds for
display. In DEG, **12.5** displays as **12°30′00″**. In RAD, it first converts
the angle to degrees: **pi/2** displays as **90°00′00″**.

[![The Mars skin displaying 12.5 degrees as 12 degrees, 30 minutes and zero seconds](images/marscalc/angles-mars.png)](images/marscalc/angles-mars.png)

The button becomes **Dec** while DMS is shown. Press it again to restore the
original decimal value in its original unit. Applying a function also restores
decimal presentation: in RAD, sine of the displayed 90-degree angle above gives
**1**, using the original radians. Percentage, fraction and DMS views are
mutually exclusive and do not change stored precision.

The DMS button shares the number module's `num_to_dms()` renderer. This keeps its
carry and sign rules consistent with library formatting. It adds no quantity,
jurisdiction or database dependency to `libmarscalc` or the calculator executable.

## Worked examples

These examples are exercised by the calculator's README tests. Results marked
**≈** are rounded to twelve decimal places; the other strings are the displayed
answers or explicitly selected presentations.

| Mode or setting | Input and action | Result |
| --- | --- | --- |
| Infix | `2+3*4`, Enter | `14` |
| Infix | `5!`, Enter | `120` |
| RPN | `1`, Enter, `2`, Enter, `3`, Enter, Roll ↓ | `2`; stack `[3, 1, 2]`, bottom to top |
| RPN | `1`, Enter, `2`, Enter, `3`, Enter, Roll ↑ | `1`; stack `[2, 3, 1]`, bottom to top |
| Infix | `0.5!`, Enter | `≈0.886226925453` |
| Infix | `binomial(5,2)`, Enter | `10` |
| Infix | `abs(3+4i)`, Enter | `5` |
| Infix | `sgn(3+4i)`, Enter | `0.6 + 0.8i` |
| Infix | `pow10(0.5)`, Enter | `≈3.162277660168` |
| RPN, with the 10ˣ shortcut visible | `i*pi/ln(10)`, Enter, 10ˣ | `≈-1` |
| Infix | `gamma(5)`, Enter | `24` |
| Infix | `gammainv(24)`, Enter | `5` |
| Either | Type `1.0e-122`, Enter | `1e-122` |
| Either | 1, EE, 122, ± | Editable entry: `1e-122` |
| RPN | 1, Enter, 2, ÷ | `0.5` |
| RPN | Continue the preceding example with % | `50%` |
| RPN | Press the same key, now labelled Dec | `0.5` |
| RPN, with the root shortcut visible | 27, Enter, 3, ˣ√y | `3` |
| RPN | 4, Enter, 2, B | `0.05` |
| RPN | Continue the preceding beta example with Frac | `¹⁄₂₀` |
| RPN | Press the same key, now labelled Dec | `0.05` |
| RPN | 7, Enter, 8, B, Frac | `¹⁄₂₄₀₂₄` |
| Infix, pasted literal | Paste `50%`, Enter | `0.5` |
| Either | Enter `0.355`, then % | `35.5%` |
| Infix | `1/2+1/3`, Enter, Frac | `⅚` |
| Infix, DEG | `0.5`, Enter, Inv, sin⁻¹ | `≈30` |
| DEG | `12.5`, Enter, ° ′ ″ | `12°30′00″` |
| RAD | `pi/2`, Enter, ° ′ ″ | `90°00′00″` |
| RAD | Continue the preceding example with sin | `1` |
| Infix | `normal_pdf(0)`, Enter | `≈0.398942280401` |
| Infix | `normal_cdf(1)`, Enter | `≈0.841344746069` |
| Infix | `normal_cdf(0)`, Enter | `0.5` |
| Infix | `normal_inv(0.5)`, Enter | `0` |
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
the precision slider and custom precision. Press the cog again, **×**, Escape,
or click elsewhere in the calculator to close it. Escape dismisses an open
dropdown before closing Settings itself.

[![Settings in the Mars skin, showing 256 bits as 78 digits](images/marscalc/settings-mars.png)](images/marscalc/settings-mars.png)

The default precision is **256 bits**, shown as **78 digits**. As in Mars Lab,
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
For a custom value, choose bits
or digits, enter the precision and press **Apply**. Switching units converts
the pending value immediately: **256 bits → 78 digits → 256 bits**. Merely
switching units, or applying the unchanged converted value, preserves the
original bit precision.
Entering a custom digit count preserves that count in the header and output:
for example, **24 digits** selects **79 bits** and still displays **24 digits**.

Calculations and approximate stored values retain **32 extra guard bits**, about
ten decimal digits beyond the selected precision. The header and result display
show your selection; decimal, percentage and DMS output hide the extra working
digits. For example, **320 bits / 97 digits** uses **352 bits** internally.
Stack values, memory, Undo and saved sessions retain those guard bits. Copy keeps
the complete stored value so copying and pasting can preserve the extra precision.
Exact integers and fractions remain exact.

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
| DEG | 45, sin, cos, tan, atan, acos, asin | `45` |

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
calculation at the currently selected precision. A typed numeric
literal is rounded in the entry without pushing it onto the stack; unfinished
expressions are left for Enter to evaluate at the selected precision.

The replay list retains the digits originally entered, placeholders for named
constants such as π, e and γ, and each operation's original DEG/RAD convention.
Infix is translated to the same RPN replay language as keypad operations, so a
session may mix entry modes freely. `ans` and Dup reuse recorded values. **=**
commits a completed Infix calculation and its answer; unfinished input remains
a draft and does not become replay instructions.
For example, enter **2, √x** at 53 bits, then select **2304 bits**: the square root
is recalculated and displayed at **694 significant decimal digits**. The same
works after closing and reopening. Lowering precision preserves the sources for
a later increase. Random draws stay fixed, and older saved values without
recorded sources retain only their original accuracy.

Replay runs in a cancellable worker. A failed or cancelled precision change
keeps the preceding selection and values. This is an internal numerical record;
Marscalc remains a non-programmable calculator. **AC** starts a new calculation
and discards the complete old replay list, stack, MS and Undo.
Exact integers and rational values retain their native exact representation
within the limits of `libmarscalc`;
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

Taller windows normally expand the keypad buttons to use the available space.
Click the small diagonal grip, rounded to fit flush into the display's bottom-right
corner and blending into its background, to give that space to the display instead,
especially when inspecting the stack. Every keypad row remains visible.
Click the grip again to restore the compact display and expanding buttons.
Long entries and answers scroll vertically when needed; their precision is unchanged.
The compact keypad uses six equal-width columns; expanded layouts add
matching rows or columns. Infix keeps ans at the right of the modifier row;
RPN groups its stack controls along the top. EE stays on the bottom row.
**Ctrl+Z** provides Undo.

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
| MS | Stores the current answer in memory. |
| MR | Recalls memory. |
| AC | Starts a fresh calculation: clears both answers, the RPN stack, MS, Undo and the replay list. |
| Copy | Copies the complete value in parseable calculator syntax, retaining exact fractions and complex components. |
| Ctrl+C | Copies selected text; with no selection, performs the same complete-entry or exact-value copy as Copy. |
| Stack | Toggles RPN stack inspection in the single display. |
| Expand display / Restore compact display | Toggles whether spare window height enlarges the display or keypad. |
| Enter | Evaluates Infix input, or pushes/duplicates an RPN operand. |
| Ctrl+/ | Enters a fraction separator. |
| Escape | Closes a menu or stack view, dismisses an error to restore the preceding entry or answer, discards a pending entry, or cancels a running calculation. |

**Cancel** appears inside the display only after a calculation has run for
half a second. Quick operations finish without flashing the button; **Escape**
can cancel immediately, even before it appears. Completion or closing the window
removes the pending reveal, so it cannot appear over a later result.
It overlays the display without moving or resizing the keypad when Enter
is pressed. Cancellation is cooperative. Errors preserve the previous committed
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

Changes are autosaved after a short idle interval; normal closing flushes the
latest complete state. This includes the answer, complete RPN stack, memory register,
up to sixteen Undo snapshots, unfinished entries in both modes, Inv/Hyp,
percentage/fraction/DMS presentation, stack inspection and display expansion.
An unfinished entry is restored with its cursor and selection; it is not
evaluated merely by reopening the calculator. Saved numeric values retain their
original precision and exact fractions. Sources and named constant identities
are saved alongside the cached values, so raising precision after reopening
can recompute them. A saved random sample stays the same. **AC** also clears MS
and Undo in the saved calculation; they cannot reappear on the next launch.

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
there is no accumulating calculation-history database. Replay instructions are
stored once and discarded instructions are compacted while preserving live values
and the sixteen Undo snapshots. The list is capped at 65536 instructions and
64 MiB; reaching a limit reports failure and keeps the previous calculation.
Records are checksummed,
versioned and capped at 256 MiB. Cached numbers use lossless hexadecimal numeric
records rather than displayed decimals; typed source digits remain text. If
saving on close fails, the window stays open and
reports the problem. Closing during a calculation cancels that work and retains
the last committed values and pending entry. Diagnostics are not restored as
mathematical input.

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
compare with fresh execution. Independent stack/MS/Undo sequences also reload
their RPN code periodically. Persistence tests inject failed writes and process
exits around save boundaries, covering initial saves, replacement and AC.

Missing settings use Infix, radians, 256 bits, the Earth skin and a 640 × 720 window.

The coloured dock icon and per-user launcher override use `$XDG_DATA_HOME`,
defaulting to `~/.local/share`. The current SVG occupies the calculator's stable
`icons/hicolor/scalable/apps/org.mars.marscalc.svg` path. Generated icons are
replaced rather than accumulated as a skin history. No test database is created by building,
installing or launching the calculator.

## Tests and screenshot regeneration

Run `make -j1 test_calculator` for the native controller tests and README examples.
Run `make -j1 test_calculator_gui` for real pointer/keyboard checks, including
settings dismissal, session restoration, Enter and Undo after reopening, failed-save
recovery, desktop icon notifications and stable dock icon identity across skin changes.
GUI checks and screenshot generation require Xvfb and the XTEST runtime library; on Ubuntu, install them
with `sudo apt install xvfb libxtst6`. Run test targets sequentially.

`make -j1 memtest_calculator` runs the controller tests under Valgrind.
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
chooser, icon and default font map. Worker transactions release their local
MPFR caches; window teardown unregisters its display-wide styles, and final
GTK shutdown releases the main thread's default Pango font map.

Keypad action kinds and worker jobs use direct dispatch tables. Keyboard shortcuts,
operators and special Infix forms use static perfect hashes with no empty slots;
these tables live in C source and require no runtime construction. GUI checks cover
the keyboard actions, modifier/focus guards and ordinary text entry alongside the keypad.
They also check header toggles, retained mode drafts, stack registers and scrolling,
display expansion, equal key sizes, Enter's corner position across responsive layouts,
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

`make -j1 calculator-screenshots` regenerates the nine PNGs in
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
```

Set `CALC_SCREENSHOT_DIR` to write a separate screenshot set. The calculator's
[design notes](design-notes/desktop-calculator.md) cover architecture and native
controller details; [MARS Lab](mars-lab.md) provides the broader symbolic and
graphical mathematics workspace.
