# Benchmarks

MARS includes persistent mathematical benchmarks and focused binaries for symbolic,
integrator-heavy and arithmetic-core paths.

## Persistent mathematical benchmarks

`make bench-db ARGS='sync'` creates or synchronises **bench/benchmarks.db**, a plain
SQLite database beside its maintained schema, **bench/benchmarks.sql**. It survives
`make clean`. Building, installing, launching MARS and reading benchmark status
never create it. Synchronisation preserves additional catalogue cases and applies
the stored history policy.

The benchmark code and `bench/benchmarks.sql` are shared through Git. The generated
`bench/benchmarks.db` and its SQLite sidecars are ignored, so a fresh clone on
another machine starts without timing history and creates its own database on
the first explicit synchronisation or benchmark run. Subsequent Git pulls
preserve that machine's local history. The published Markdown tables remain
shared reference results, labelled with the processor that produced them.

`make bench-db ARGS='run'` measures the full catalogue sequentially. Profiles include
double-backed `number_t` arguments (53 bits), direct `qfloat_t` and `qcomplex_t`
calls (approximately 106 bits), and real and complex `number_t` calculations at
256, 512, 768, 1024, 2048 and 4096 bits. The catalogue covers arithmetic, elementary
and special functions, distributions, polynomials and integer mathematics.
An ordinary `make bench-db ARGS='run'` also builds the optional direct-reference
worker and records independent GMP, MPFR and MPC timings for available equivalents.
Only this explicit comparison build needs their development packages. Use
`run --no-references` for native-only measurements; ordinary builds, tests,
reporting and documentation refreshes still need no external numerical libraries.
Names without a corresponding direct backend API are recorded as unsupported;
so are floating results whose representation has fewer bits than requested.
This prevents a fixed-precision fallback from masquerading as a fast high-precision measurement.

The historical native profile keys `mpfr` and `mpc` are retained for saved selections
and CLI compatibility. They measure MARS's native real and complex implementations;
the separate reference records contain the actual external-library timings.
Each comparison uses the same captured operands, output precision, sample count and
timing mode as its native case. Workers run sequentially. Fresh output initialisation
and the operation are timed; input conversion, result validation and final disposal
are outside the interval on both sides. Fixed double-double source values are captured
completely, including low components, before the reference output is rounded to 106 bits.

Before reference timing, an untimed disposable child checks the native and independent
results. Integers and fractions must agree exactly. Floating results must agree when
rounded to the requested precision, including signed zero. Cold-parent mathematical
caches remain unevaluated by that check. Changing-input mode repeats validation for
every changed input. A mismatch is recorded explicitly; it retains both timings but
does not receive a speed ratio or become an accepted timing baseline.
This is a strict rounding check, not a tolerance-based accuracy test. Approximate
double-double routines may differ in their last bits while satisfying their usual
accuracy tests; those rows still show both timings and the mismatch explicitly.
The run summary counts result mismatches separately from reference failures and
timeouts. Each mismatch keeps its samples and explanatory diagnostic, and still
causes a non-zero run status; documentation refreshes can publish any completed run.
Floating diagnostics quantify the first differing component in units of the last
place at the requested precision. Matched results establish numerical agreement;
their timing ratios must be assessed against the required speed budget separately.

Direct API calls and explicit library compositions are distinguished. For example,
`addmul` and `submul` retain ordinary two-step rounding rather than substituting a
single-rounding fused operation. GMP probable-prime timing passes the repetition parameter 25;
it is not a substitute for `prove_prime`. Missing equivalent APIs or unavailable
comparators are recorded as unsupported rather than timed through MARS itself.
The significant-width `bit_not` comparison composes GMP's signed complement with
reduction modulo the corresponding power of two. This matches MARS's public
semantics, including zero becoming one; an unbounded signed complement alone
would be a different operation. The table labels this reference as a composition.

Catalogue checks follow the public header's arithmetic, elementary and special-function groups,
independently of declaration order. This includes `addmul`, `submul`, `divexact`, `divmod_round`,
`exp2`, `exp10`, `expm1`, `log2` and `log1p`. Each Number entry calls the corresponding public
API; a fixed-precision profile is recorded as unsupported when it has no direct entry point.
The multiply-add and multiply-subtract entries retain their APIs' ordinary rounding rules.

The catalogue includes all 21 selected special-function inverses, with direct
qfloat and qcomplex entry points and real/complex multiprecision profiles.
Their operands lie within the documented selected branches; Hurwitz parameters
remain real and only the target receives the complex perturbation. Forward
composition checks for these exact benchmark operands live in the number
regressions and run outside benchmark timing. A disposable-database test exercises
all 21 operations through double, qfloat, qcomplex and native real/complex multiprecision profiles,
checking result status, precision and retention of every sample. This catalogue
coverage does not imply a measured speed improvement; published comparisons
require matched runs using the same inputs and precision.

Parenthesised qualifiers in the tables describe parameter-specific workloads
of the same public function. The internal keys used by `--operation` filters
and the benchmark database remain separate from these display labels.
The `zatahp` (integer order) workload (`--operation zatahp_integral`) checks the
Hurwitz derivative at fixed integral order -4; its complex profile varies only the offset. It calls the
ordinary `num_zatahp` API, providing a control for integer-order performance.
The `lerch_phi` (negative order) workload (`--operation lerch_phi_negative_order`)
calls `num_lerch_phi` with base operands
`z = 0.3125`, `s = -15` and `a = 0.375`, checking the growth allowance in precision
planning. Its changing-input profile perturbs all three operands, including the order,
so its real samples exercise non-integral orders rather than integer-power shortcuts.
The matching `lerch_phi` (integer order) workload (`--operation lerch_phi_integer_order`)
keeps order -15 real in both backends; its changing-input protocol varies only the argument and offset. This
separately measures the finite rational kernel at changing inputs. Both workloads
call `num_lerch_phi`; its parameters select the appropriate algorithm automatically.
Complex profiles skip operations restricted to real integers. Integer-only APIs
run once with exact operands in the **number / unrestricted integer** (`exact-integer`)
profile; an arbitrary floating precision would be meaningless for those algorithms.
This profile also measures addition, subtraction, multiplication, multiply-add,
multiply-subtract, exact division, negation, absolute value, squaring and positive integer powers. The
**number / unrestricted fraction** (`exact-fraction`) profile measures the same
arithmetic and reciprocals using exact rational operands. These profiles have zero
precision bits in storage because their results are exact, rather than rounded to a
floating-point precision.

Native-word primality uses the documented deterministic witness set. Larger Number
candidates use Baillie–PSW followed by one additional reproducible Miller–Rabin
witness. The GMP comparison calls its probable-prime routine with the repetition
parameter set to 25; this also selects its BPSW-based policy, rather than 25 plain
Miller–Rabin rounds. These timings compare the public calls, including each
library's candidate screening, and do not establish a primality proof.

Appell F2, F3 and F4 complex workloads perturb the parameters and first argument
by 0.125i, retaining a real second argument. This keeps the defining-series bounds
within the admitted range shared by the measured implementations. Saved runs keep
their original operand masks, so these corrected workloads form distinct comparisons.

Integer workloads use a dense 1024-bit dividend, a dense 512-bit divisor and
exponent, and the 521-bit Mersenne prime 2⁵²¹ − 1. The dividend and divisor share
the non-trivial 128-bit GCD 2·(2¹²⁷ − 1), also used by `divexact`. The `divmod_round`
workload selects truncation towards zero explicitly. Bit operations address positions 700 and
701 or shift by 257 bits. Factorisation uses the 1215-bit smooth composite
2⁵¹²·3²⁵⁶·5¹²⁸, exercising large integers without an unbounded prime search.
The `prove_prime` adapter distinguishes a composite decision, a proved prime and an
unknown result. An inconclusive proof is recorded as unsupported, without a completed-proof
timing; invalid inputs and allocation failures still fail the measurement. Probable-prime
screening remains a separate `is_prime` workload.
Factorial and Fibonacci accept native integer indices by API design: the cases
5,000! and F(10,000) produce exact 54233-bit and 6942-bit results. The partition
case is p(5,000). Input parsing and exact-integer result checks are outside timing.
Saved arguments distinguish these workloads from earlier small-input timings.
Integer division uses the dividend's 128-bit common divisor so its result remains
an integer. The fraction operands are the 1024-bit dividend over the 521-bit prime
and the 512-bit divisor over the 1024-bit dividend; canonical reduction precedes
timing. The rational working-size budget is 16384 bits, sufficient for these
operands and their fifth powers. Every measured result is checked to retain the
profile's exact integer or fraction representation.

Arithmetic workloads are authored in `bench/number/bench_number.sql` and merged
into `benchmark_workload`, indexed by operation and backend. Their actual argument
literals are copied into each run and passed to its isolated workers; resuming a
run retains its saved operands. Synchronisation preserves other workloads and
previous observations.

In generated Markdown tables, unrestricted integer and fraction Inputs cells occupy up to 80 character widths,
with each argument starting on a separate line. Other backends retain their 40-character
width and inline argument separators. Values wrap without truncation. Explicit line
breaks also limit their width in readers which discard inline styling. The database
and TSV exports retain the complete, unwrapped operands; terminal grids wrap to
the available terminal width.

Each run retains UTC dates, machine, processor, operating system, compiler, build
flags and content hashes of the linked library and executable. Inputs, precision,
iterations, clock resolution, individual timed samples, median, mean, minimum,
maximum and median absolute deviation are retained. The catalogue is separate
from `tests/tests.db`: numerical correctness remains the responsibility of the
regression suites. A finite benchmark result is not a proof of numerical accuracy.

### History and storage limits

The database defaults to **32 MiB**, **20 recent runs** and a **90-day maximum
age**. Original timing samples are retained for the **newest five runs**. Older
retained runs keep their per-case means, medians, extrema, sample counts, outcomes,
machine/build provenance, comparison values and outlier flags. Runs exceeding
the age or count limit are deleted completely; summaries do not accumulate forever.
These limits apply across the database, rather than separately to each machine.

`make bench-db ARGS='retention'` displays the persisted settings without
modifying storage:

```text
Benchmark retention
  Database cap: 32 MiB
  Recent runs: 20
  Maximum age: 90 days
  Raw samples: newest 5 runs
```

The `retention` command accepts `--max-mib`, `--keep-runs`, `--max-days` and
`--raw-runs` value pairs to save a different policy and apply it immediately.
Settings reside in the singleton `benchmark_retention` table; synchronisation
never resets them. Reducing `--keep-runs` also reduces raw retention when needed,
unless an explicitly supplied `--raw-runs` value contradicts the run limit.
Zero raw runs keeps summaries without original timing batches. Other limits
must be positive; `bench-db help` lists their accepted ranges.

Cleanup runs during catalogue synchronisation and before and after measurements.
Near capacity, older samples are discarded before older summaries, and SQLite
compaction returns freed space to the filesystem. `make bench-db ARGS='prune'`
applies the current policy explicitly without executing mathematics. Settings and
logical deletions are transactional, and the benchmark writer lock excludes
concurrent cleanup. Run identifiers are never recycled after expiry.

An active or explicitly resumed run is protected during measurement. The SQLite
page cap prevents its main database file from exceeding the configured size; if
one run exhausts capacity, measurement stops with prior checkpoints intact.
Temporary transaction journals and compaction files can require additional disk
space. Browsing statistics, refreshing Markdown, ordinary builds and `make clean`
never trigger pruning. Expired runs are no longer available for reporting or
comparison; retained outlier flags are never reset to establish a new baseline.

### Measurement and reporting

Both `run` and `stats` accept `--operation NAME`, `--backend NAME` and `--bits N`.
The catalogue includes the MARS-defined `lambert_S`, `lambert_S_constant_base`,
`lambert_S_finite` and `lambert_S_unit_circle` workloads, reported as `lambert_S`,
`lambert_S (constant base)`, `lambert_S (finite section)` and `lambert_S (unit-circle base)`. The last
workload takes a real phase `x = 0.001` and evaluates the real component of
`lambert_S(-1,exp(2i*x),1,1,-1,1000)`, including construction of the complex
base. It keeps that phase real in every backend and in changing-input runs;
the additional catalogue keys describe workloads, not public functions.
The constant-base workload uses `(-1,1,1,1,-1,1000)` and keeps `q=1` fixed;
its complex profiles perturb only the amplitude and starting coordinate.
Their [definition](expression.md#mars-defined-lambert-sum) and
[recorded timings](number.md#mars-defined-lambert-sum-timings) identify the convention explicitly.
For example, `make bench-db ARGS='stats --operation zeta' | less -R` displays only
zeta measurements from the latest run. Add `--run ID` to inspect a particular saved run;
add `--backend mpc --bits 4096` to select its 4096-bit complex measurements.
The equivalent `run --operation zeta` command measures only that function.
For `run`, `--operation` also accepts comma-separated names, with duplicates measured
once. Each selected operation remains a separate case with its own stored operands.
The top-level `make help` lists every benchmark option. Use `make help bench-db` for
benchmark help alone; it neither builds tools nor opens the database. The executable
also provides its command reference through `make bench-db ARGS='help'`.

Timing uses checked `clock_gettime(CLOCK_MONOTONIC)` calls and records
`clock_getres()`. Integer nanosecond differences avoid subtracting large floating
timestamps. A 100 ms warm-up precedes adaptive calibration towards five milliseconds of
mathematical work per batch, up to 1,048,576 calls. Live result storage stays bounded to 512 values:
larger batches add the checked elapsed times of those chunks, excluding disposal between chunks.
Slow operations require only one call per batch. Warm-up and batches amortise timer and dispatch overhead;
parsing, result checks, disposal and SQL writes are outside timed intervals.
The clock already provides the required monotonic elapsed-time facility; no
replacement timing module or processor cycle-counter assumptions are needed.

`run --mode warm` selects that default warmed protocol. Two additional modes
separate cache effects from calculation speed:

- `--mode cold` measures one call per sample in a child forked from a worker
  which has prepared operands but has never evaluated the operation. Forking,
  parsing, result checks and disposal remain outside the timer. These are cold
  mathematical calls; executable loading and application startup are excluded.
- `--mode changing` measures one call per sample without warm-up. Before sample
  ordinal zero, eligible real parts increase by exactly 1/128; each subsequent
  sample increases them again by 1/128. The stored arguments are the original
  base values. The complex-argument mask identifies eligible operands when
  present; otherwise every operand changes. Number-double, qfloat, qcomplex and
  native real/complex multiprecision
  profiles of non-integer-only operations support this protocol; unrestricted integer and
  fraction profiles remain excluded. Fixed complex profiles retain their imaginary parts.
  Domain failures are recorded.

The complete timing protocol is stored in `benchmark_run.clock`. Cold, changing
and warmed observations never share a timing baseline. Resume restores the saved
mode and operands; an unrecognised protocol cannot be resumed.

Each case has a 15-second subprocess deadline by default. This covers the whole
worker, including warm-up, calibration and every requested sample, rather than
one mathematical call. Expensive high-precision cases can need a larger explicit
`--timeout` value; this does not change timing-outlier thresholds or erase earlier timeouts.
For the complete seven-sample catalogue, use `run --timeout 120` to allow the
4096-bit inverse-zeta workloads to finish. A native case and its independent
reference each receive the configured worker deadline.
Completed cases and
raw samples commit together. `make bench-db ARGS='status'` shows progress;
`make bench-db ARGS='run --resume RUN'` continues pending cases after interruption,
provided the library and executable still match. Timeouts and failures are
retained explicitly. Each run has its own identifier; older history expires under
the stored policy.

Database connections allow up to five seconds for a short-lived SQLite lock to clear.
This waiting happens outside numerical timing intervals. If a lock persists or storage
fails, the command reports the database operation and SQL error, preserves committed
checkpoints and prints the resume command. A storage failure is reported as stopped;
an interrupt signal is reported as interrupted.

Interactive runs use a compact, replacing display with an animated fractional
progress bar, completed/total count, percentage, elapsed time, coloured outcome
counters and the current operation, backend, precision and case deadline.
The spinner and case clock continue while a worker is busy. Failed cases and
timeouts receive permanent diagnostic lines; skipped cases only advance their
counter. Captured output uses occasional plain-text checkpoints, backend/precision
changes and a final summary instead of printing every successful case. Add
`run --verbose` to retain the detailed case-by-case listing. `NO_COLOR=1` disables
colour while retaining terminal updates. Progress follows committed cases and
restores all outcome counts when resuming a saved run.

Browse saved results with `make bench-db ARGS='stats' | less -R`. Compact
timing tables are the default and include an Arguments column beside Operation.
Unsupported cases are hidden by default, including in detailed panels, Markdown
and TSV exports. Add `stats --include-skipped` to include them. Failures,
timeouts and pending calculations remain visible; stored observations are unchanged.
`stats --summary` explicitly selects the same view; `stats --details` adds
timestamps, calibration and failure explanations in detailed panels. Both views group operations by
backend and precision, with double outer borders and bold headings.
Operation names are cyan; PASS is bright green, FAIL and TIMEOUT
are bright red, and SKIPPED is bright yellow. Median times are bold yellow and
means are bold light cyan. All durations in this view are microseconds per call;
retained raw samples keep their original nanosecond values in the database.

Change percentages compare each median with its stored compatible, non-outlier
baseline. Green ▲ means faster, red ▼ means slower, and amber ▬ means within 5%.
This display band does not alter the slowdown-outlier policy. A dagger marks an
outlier; unavailable timings remain dashes. SKIPPED means the backend does not
support that case. A timed batch is a sample within one run, not a separate run.

`stats` selects the latest run, including pending cases while it is running.
Use `stats --run 4` to select an earlier run, `stats --backend qfloat` for a backend,
`stats --bits 256` for a precision, or `stats --operation sin` for one operation.
These filters may be combined. Every view includes the actual operand literals;
`--details` adds timestamps, calibration, clock resolution, dispersion and failure explanations.
Complex operands include their imaginary parts, such as `0.7+0.125i`; integer
orders stay real, for example `2, 0.7+0.125i` for Bessel J. Saved literals and
their imaginary-component mask determine this display, so historical inputs do
not change when the catalogue is edited. Generated Markdown tables show these
same actual inputs in their Inputs column.
Unrestricted fractions use superscript numerator digits and subscript denominator
digits in the terminal grid. Markdown tables use TeX fractions with a horizontal
fraction bar, composed through the TeX module's RPN API. Numerator and denominator
digits wrap independently into rows of at most 80 characters, without rounding
or removing authored signs or leading zeroes. Separate operands start on separate
lines, labelled **Input 1**, **Input 2** and so on when there are several operands.
A math-capable Markdown reader renders the fractions. Formulae are outside
HTML containers so readers such as VS Code recognise their math delimiters; the
embedded preview stylesheet leaves vertical clearance around each fraction. Terminal pagers such as
`less` retain the Unicode display.
Terminals and SQLite do not control individual cell font sizes. The database's
`benchmark_workload.arguments_display` and `benchmark_result.arguments_display`
columns retain the Unicode display alongside the original, parseable `arguments`.
Synchronisation fills existing history without changing measurements or outlier
flags. TSV exports keep the original literal spelling for machine processing.
Catalogue synchronisation applies polynomial API renames to their saved observations
and samples together, preserving timings and outlier flags. If both names already
identify separate histories, neither history is merged or discarded.
The `clausen` benchmark measures the general C API with its explicit order,
currently three; `clausen2` measures the order-two wrapper. These are different
workloads. In MARS Lab input, the one-argument spelling `clausen(x)` instead
aliases `clausen2(x)`; use `Cl(n,x)` to choose an order.

Stored line breaks, tabs and terminal controls are shown as literal hexadecimal
escapes in reports, preserving the original messages in the database.
Operation names and arguments wrap within compact table cells without truncation.
Narrow terminals automatically use wrapped panels; `--summary` still omits diagnostic metadata.
Statistics take a read-only snapshot before writing to the pager, so
paging does not hold a transaction open or delay measurement checkpoints.

`less -R` preserves the terminal colours; `NO_COLOR=1` disables them. Explicit
`stats --format=markdown` and `stats --format=tsv` exports contain no terminal
escapes.

Use `--operation sin`, `--backend qfloat`, `--bits 256`, `--samples 7` or
`--timeout 30` after `run` to restrict or configure a measurement. Fixed backends
retain their actual fixed precision. Multiprecision labels identify requested
working precision, not a guarantee that each underlying algorithm achieves it.
Complex profiles add 0.125i to permitted operands while keeping integer orders real.
`number-double` includes the public number API's dispatch and any documented
internal fallback; it is not advertised as a direct C libm measurement.

Comparisons require matching machine, CPU, system, compiler, build flags,
operation, arguments, backend, precision and timing protocol. A slowdown exceeding both 50% and
500 ns is flagged and retained, and is excluded from the next baseline.
Inspect flagged cases before accepting a performance change; do not change the
threshold to conceal a regression. This conservative flag is a prompt to investigate,
not a statistical proof from one noisy run. Run benchmarks without competing builds.

`make bench-db ARGS='report'` emits Markdown from the latest complete run;
an optional run number selects a specific run. `make bench-db ARGS='update-docs'`
refreshes only the marked sections of this guide and the number, qfloat and
qcomplex guides. It never reruns mathematics or mixes machines. Retained samples,
failed cases and run history remain queryable in SQLite.
Published tables omit operations and precision columns with only unsupported
results. Mixed-support rows retain their timings and use a dash for unsupported
cells; failures and timeouts remain visible. The database and statistics view
retain every outcome for runs within the retention policy.
The default documentation refresh selects a complete catalogue-wide run, so a
later single-function experiment cannot accidentally replace the full catalogue tables.
Its independent-library comparisons include the latest completed observation for
each case from that full run onwards, on the same machine, CPU, system, compiler,
build flags and timing protocol. Each comparison keeps its native and reference
measurements together in their original run. New failures, timeouts and unavailable
references supersede earlier successes; an incomplete run is never selected.
An explicit run number keeps every table within that historical run and permits
publishing a selected partial run.
The additional comparison tables show **MARS time**, **reference-library time**,
the library version, direct/composed method and **MARS/reference** ratio. A ratio
of **0.80×** means MARS takes 80% of the reference time; **1.20×** means 20% longer.
Run numbers and sample counts identify each pair, and a provenance table records
the MARS library, MARS worker and reference worker SHA-256 fingerprints for its
source run. Older observations remain evidence about the builds measured, rather
than a claim about an unmeasured newer build. Cases without measured references
receive an explicit missing-measurements explanation. `update-docs` never invents
measurements or changes historical records or warning flags.
Completion means every selected case has an outcome, not that every operation
succeeded. A run with failures or timeouts returns a non-zero command status but
retains its measurements; its reports show those outcomes explicitly. Review
the failures and recorded timing warnings before refreshing the published tables.

### Historical special-function inverse timings

The run history in this section retains its original backend labels and
implementation descriptions, including MPFR/MPC work in the earlier numerical
implementation. Current production arithmetic is native; the historical `mpfr`
and `mpc` selection keys now name native MARS profiles. The independent library
comparison tables below identify current measurements and their reference libraries.

The gamma-family catalogue includes `gammainv_m1` and `lgammainv_m1` alongside
their principal branches. Regression checks measure all 21 inverse operations
through double, double-double, complex double-double, MPFR and MPC, taking three
cold samples per operation and backend.

The complex double-double gamma, log-gamma and principal-inverse paths now use
guarded 106-bit native kernels. Older short-Lanczos timings below describe a
different accuracy level. The additional work also affects complex beta, which
uses log gamma; the resulting timing flags remain recorded.

Verification runs **367–371** exercised all four gamma inverse branches through
MPFR at 256 and 1024 bits, qfloat and qcomplex at 106 bits, and MPC at 256 bits.
All 20 cases passed with five warmed samples each. A 15-sample MPC repeat
(run **372**) measured principal `gammainv(9.5+0.125i)` at **3.071 ms**, below its
outlier threshold; the earlier flagged **4.034 ms** observation remains recorded.
The qcomplex repeat (run **373**) measured **2.970 ms** and retains its slowdown
flag against the old **38.6 µs** short-Lanczos implementation. That path now
performs the guarded 106-bit calculation and residual checks; it is an accuracy
correction with a measured performance cost, not a speed improvement.

Release verification on **7 December 2026**, runs **374–379**, passed all 24
gamma/log-gamma inverse cases with five warmed samples each: MPFR at 256 and
1024 bits, qfloat and qcomplex at 106 bits, MPC at 256 bits and number-double
at 53 bits. The 1024-bit medians were **34.770 ms** for `gammainv_m1`,
**13.265 ms** for `lgammainv` and **18.966 ms** for `lgammainv_m1`, respectively
**3.34×**, **4.80×** and **4.06×** faster than the matching pre-optimisation
run 356. The qcomplex `gammainv` median was **2.396 ms**; its flag against the
former short-Lanczos baseline remains recorded. No thresholds or baselines were reset.

Measured on 6 December 2026 on the Intel N95, using five warmed samples per
case. Runs **355** and **356** precede native real value/slope callbacks and
progressive real refinement; runs **366** and **365** respectively measure the
same operands and precision afterwards. Small working precisions retain direct
refinement, avoiding staging overhead. Final branch, residual and correction
checks remain in place. These are real MPFR profiles; the table makes no claim
of a corresponding complex speed-up.

| Operation | Bits | Input | Before | After | Speed-up |
| --- | ---: | ---: | ---: | ---: | ---: |
| `gammainv_m1` | 256 | 2 | 10.039 ms | 4.793 ms | 2.09× |
| `lgammainv` | 256 | 1 | 5.908 ms | 2.415 ms | 2.45× |
| `lgammainv_m1` | 256 | 1 | 6.992 ms | 3.022 ms | 2.31× |
| `gammainv_m1` | 1024 | 2 | 116.010 ms | 35.209 ms | 3.29× |
| `lgammainv` | 1024 | 1 | 63.653 ms | 12.757 ms | 4.99× |
| `lgammainv_m1` | 1024 | 1 | 77.083 ms | 19.819 ms | 3.89× |

Measured on 3 December 2026 on the Intel N95, using five cold samples per case.
Runs **338** and **343** compare the same operands and 256-bit backends before
and after sharing the zeta value/derivative calculation, reusing polygamma kernels
and evaluating the complex Gaussian density inverses in closed form.

| Operation | Backend | Before | After | Speed-up |
| --- | --- | ---: | ---: | ---: |
| `zetainv` | Real, 256 bits | 91.113 ms | 18.323 ms | 4.97× |
| `zetainv` | Complex, 256 bits | 244.730 ms | 111.665 ms | 2.19× |
| `invzetah_a` | Real, 256 bits | 12.396 ms | 6.075 ms | 2.04× |
| `invzetah_a` | Complex, 256 bits | 1,634.126 ms | 60.570 ms | 26.98× |
| `tetragammainv` | Complex, 256 bits | 848.103 ms | 68.549 ms | 12.37× |
| `normal_pdfinv` | Complex, 256 bits | 4.901 ms | 0.316 ms | 15.52× |
| `normal_logpdfinv` | Complex, 256 bits | 1.190 ms | 0.349 ms | 3.41× |

The Hurwitz workload recovers the shift at fixed exponent 2; arbitrary exponents
retain the general evaluation path. The Gaussian real kernels are unchanged.
All 36 cases in the final 256-bit run passed without timing-outlier flags.
Matched 106-bit runs **339** and **344** measured `qfloat` inverse zeta at
27.551 → 5.464 ms (**5.04×**), and its Hurwitz shift inverse at
9.129 → 2.237 ms (**4.08×**). For `qcomplex`, the corresponding Hurwitz and
tetragamma inverses measured 787.817 → 39.090 ms (**20.15×**) and
424.773 → 38.779 ms (**10.95×**). These four observations have no timing flags.
Run 344 retained five slowdown flags for other inverse paths. An isolated
15-sample repeat in run **345** measured all five without flags; the earlier
observations remain stored and excluded from baseline statistics.

A subsequent comparison, runs **346** and **348**, measures sharing Hurwitz,
factorial and sinc values with their Newton slopes, and avoiding the gamma-minimum
search for non-negative log-gamma targets. Both runs use five cold samples per
case at 256 bits, with the same inputs and precision guards:

| Operation | Backend | Before | After | Speed-up |
| --- | --- | ---: | ---: | ---: |
| `lgammainv` | Real | 20.089 ms | 7.925 ms | 2.53× |
| `factorialinv` | Real | 16.525 ms | 8.877 ms | 1.86× |
| `invzetah_s` | Complex | 513.753 ms | 312.020 ms | 1.65× |
| `factorialinv` | Complex | 68.509 ms | 46.198 ms | 1.48× |
| `invsinc` | Complex | 5.408 ms | 4.382 ms | 1.23× |

All 36 cases passed in each run. None of the observations in this table has a
timing-outlier flag. Other retained flags are checked separately; they are not
included as evidence of an improvement. An additional 114 inverse cases cover
the gamma minimum, sinc endpoints and different Hurwitz shifts.
Separate before/after repeats with 15 cold samples measured real `lgammainv`
at 17.154 → 8.264 ms (**2.08×**), real `factorialinv` at
16.474 → 7.818 ms (**2.11×**), complex `invzetah_s` at
481.477 → 266.108 ms (**1.81×**) and complex `invsinc` at
5.779 → 3.605 ms (**1.60×**). The flagged real-sinc observation was not
reproducible as a large gain and is omitted from the table.
Run **349** retained two flags on unchanged real inverse E₁ and Gaussian-density
paths. Isolated 15-sample comparisons measured 1.519 → 1.683 ms and
0.349 → 0.427 ms respectively, below the slowdown threshold. The flags remain
stored and excluded from baselines. Hurwitz order-derivative controls at
4096 bits likewise showed no slowdown: approximately 165 → 159 ms cold and
4 ms per warmed call in both builds.

The next refinement reuses the accepted continuation endpoint's derivative,
shares ordinary complex arguments between forward and slope evaluations, and
copies native MPFR iterates without another allocation. Runs **351** and **353**
compare the 256-bit profiles with seven cold samples; run **354** checks all
36 fixed-profile cases at 106 bits. All cases passed. Separate 15-sample
before/after repeats at 256 bits measured:

| Operation | Backend | Before | After | Speed-up |
| --- | --- | ---: | ---: | ---: |
| `zetainv` | Complex | 93.594 ms | 74.661 ms | 1.25× |
| `factorialinv` | Complex | 38.161 ms | 32.483 ms | 1.17× |
| `invzetah_s` | Complex | 238.874 ms | 211.480 ms | 1.13× |
| `trigammainv` | Complex | 45.600 ms | 41.753 ms | 1.09× |

Three timing flags in run 353 and five in run 354 remain recorded. Isolated
before/after repeats did not reproduce a slowdown above the threshold on those
paths. Earlier larger apparent gains are not substituted for these longer
comparisons. An additional 60 continuation cases include conjugate offsets and
the sinc stationary point. They also exposed a pre-existing Clausen failure:
a real anchor in complex storage could be rejected. The ordinary Clausen
dispatcher now handles that storage consistently across orders, with parity
checks at 512 bits.

Independent reference tests check integral Hurwitz orders, boundary cases and
higher precision; inverse tests also cover every fixed and multiprecision backend.
No inverse argument/result cache is introduced, and caller precision and branch
restrictions are preserved. Earlier diagnostic runs, including their failed
attempt and slowdown flags, remain stored within the configured history limits.

The full-catalogue tables below are generated from their recorded observations.

<!-- MARS-BENCHMARKS:BEGIN -->
Benchmark run **390**, 2026-12-26T23:38:05.016Z (UTC).

Machine: Intel(R) N95.

System: Linux 7.0.0-27-generic x86_64.

Compiler: 15.2.0; build flags: gcc -Wall -Wextra -Werror -O2 -fPIC -std=gnu17 -D_GNU_SOURCE -pthread -DHAVE_UNISTRING -I/usr/include/sqlcipher -DSQLITE_HAS_CODEC   -I/usr/include/x86_64-linux-gnu -isystem /usr/include/mit-krb5 -isystem /usr/include/mit-krb5 -I/usr/include/p11-kit-1.

Median per call from 7 timed batches.

Timing method: CLOCK_MONOTONIC; warmup=100ms; target_batch=5ms; max_batch=1048576; storage_chunk=512.

Argument parsing, output validation, disposal and database writes are outside timing.
Timings use spaces for thousands grouping and a decimal point; bit counts are ungrouped.
Inputs show the actual operands, including +0.125i for permitted complex arguments; integer orders remain real.
Parenthesised qualifiers describe parameter-specific workloads of the same public function.
`number-double` includes generic number dispatch; the other fixed profiles call qfloat/qcomplex directly.
Requested multiprecision bits do not guarantee that every algorithm achieves that accuracy.
The historical profile keys `mpfr` and `mpc` identify native MARS real/complex calculations.
Actual external-library timings, when measured, appear separately below.
Operations and precision columns with only unsupported results are omitted; — denotes an unsupported cell.
Failures and timeouts remain visible. † marks a retained slowdown outlier.

### `number-double`

| Operation | Inputs | 53 bits |
|---|---|---:|
| E1 | 2.345678 | 1.3 µs |
| Ei | 2.345678 | 5.0 µs |
| Li | 2.345 | 1.8 µs |
| abs | 0.7 | 11.6 ns |
| acos | 0.7 | 3.5 µs † |
| acosec | 2.345 | 1.3 µs † |
| acosech | 0.7 | 1.0 µs † |
| acosh | 2.345 | 765.5 ns † |
| acot | 0.7 | 1.5 µs † |
| acoth | 2.345 | 1.3 µs † |
| add | 0.7, 0.7 | 28.0 ns |
| add_long | 17, 3 | 258.7 ns |
| addmul | 0.7, 0.7, 0.7 | 46.1 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 27.1 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 433.3 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 743.1 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 324.6 µs |
| arccovercos | 0.5 | 1.7 µs † |
| arccoversin | 0.5 | 1.9 µs † |
| archacovercos | 0.5 | 478.2 ns |
| archacoversin | 0.5 | 465.0 ns |
| archavercos | 0.5 | 1.2 µs † |
| archaversin | 0.5 | 1.1 µs † |
| arcvercos | 0.5 | 3.9 µs † |
| arcversin | 0.5 | 3.8 µs † |
| arg | 0.7 | 276.3 ns |
| asec | 2.345 | 1.5 µs † |
| asech | 0.7 | 1.4 µs † |
| asin | 0.7 | 1.8 µs † |
| asinh | 0.7 | 842.9 ns † |
| atan | 0.7 | 1.2 µs † |
| atan2 | 0.5, -0.75 | 1.3 µs † |
| atanh | 0.7 | 764.4 ns † |
| bessel_I | 2, 0.7 | 1.3 µs |
| bessel_J | 2, 0.7 | 1.4 µs |
| bessel_K | 2, 0.7 | 8.7 µs |
| bessel_Y | 2, 0.7 | 9.2 µs |
| beta | 2.3, 4.5 | 22.5 µs † |
| beta_pdf | 0.5, 2.5, 3.5 | 9.0 µs † |
| binomial | 5, 2 | 1.2 µs † |
| ceil | 0.7 | 34.4 ns |
| chebyshev_Tn | 2, 0.7 | 668.6 ns |
| chebyshev_Un | 2, 0.7 | 762.1 ns |
| circ | 0.7 | 20.3 ns |
| clausen | 3, 0.7 | 7.4 µs |
| clausen2 | 0.7 | 3.2 µs |
| clausen2inv | 0.5 | 38.3 µs |
| conj | 0.7 | 5.3 ns |
| cos | 0.7 | 577.6 ns |
| cosec | 0.7 | 543.2 ns † |
| cosech | 0.7 | 647.5 ns |
| cosh | 0.7 | 508.3 ns |
| cot | 0.7 | 843.4 ns † |
| coth | 0.7 | 911.6 ns † |
| covercos | 0.7 | 543.3 ns |
| coversin | 0.7 | 536.0 ns |
| cubrt | 0.7 | 292.7 ns |
| digamma | 2.345 | 2.5 µs |
| digammainv | 1 | 152.9 µs |
| dilog | 0.7 | 2.9 µs |
| diloginv | 0.5 | 15.7 µs |
| div | 0.7, 0.7 | 26.0 ns |
| erf | 0.7 | 193.8 ns |
| erfc | 0.7 | 219.6 ns |
| erfcinv | 0.5 | 221.5 ns |
| erfinv | 0.5 | 230.4 ns |
| exp | 1.23456789 | 690.8 ns † |
| exp10 | 0.7 | 785.5 ns |
| exp2 | 0.7 | 693.9 ns |
| expm1 | 0.7 | 895.8 ns |
| factorialinv | 2 | 18.6 µs |
| floor | 0.7 | 25.1 ns |
| gamma | 2.345 | 2.8 µs † |
| gammainc_P | 2.3, 1.4 | 5.0 µs |
| gammainc_Q | 2.3, 1.4 | 5.0 µs |
| gammainc_lower | 2.3, 1.4 | 3.6 µs |
| gammainc_upper | 2.3, 1.4 | 6.7 µs |
| gammainv | 9.5 | 21.7 µs |
| gammainv_m1 | 2 | 29.3 µs |
| hacovercos | 0.7 | 577.2 ns |
| hacoversin | 0.7 | 566.9 ns |
| harmonic_poly | 2, 0.7 | 1.0 µs |
| havercos | 0.7 | 691.5 ns |
| haversin | 0.7 | 718.5 ns † |
| hermite_Hn | 2, 0.7 | 723.5 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.8 µs |
| hypot | 0.7, 1.2 | 352.8 ns |
| imag_part | 0.7 | 5.3 ns |
| inv | 0.7 | 25.2 ns |
| invE1 | 0.25 | 26.1 µs |
| invEi | 1 | 22.8 µs |
| invLi | 1 | 28.1 µs |
| invsinc | 0.5 | 11.1 µs |
| invzetah_a | 1, 2 | 193.1 µs |
| invzetah_s | 1, 1.5 | 2.251 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 10.9 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.3 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 70.5 µs |
| lambert_S (unit-circle base) | 0.001 | 3.131 ms |
| lambert_W0 | 0.7 | 4.4 µs |
| lambert_Wm1 | -0.2 | 4.9 µs |
| lambert_Wn | 1, 0.7 | 12.0 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 153.9 µs † |
| ldexp | 1.23456789, 3 | 62.5 ns |
| legendre_chi | 2, 0.7 | 63.8 µs † |
| lerch_phi | 0.3, 2, 1.4 | 16.5 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 21.4 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 23.5 µs |
| lg | 2.345678 | 1.1 µs † |
| lgamma | 2.345 | 1.5 µs † |
| lgammainv | 1 | 20.5 µs |
| lgammainv_m1 | 1 | 30.1 µs |
| ln | 2.345678 | 454.2 ns |
| log | 2.345678 | 465.6 ns |
| log10 | 2.345678 | 1.0 µs † |
| log1p | 0.7 | 1.2 µs |
| log2 | 2.345678 | 1.0 µs |
| logbeta | 2.3, 4.5 | 6.7 µs † |
| logbeta_pdf | 0.5, 2.5, 3.5 | 5.8 µs † |
| lommel_S | 0.5, 0.7, 1.2 | 8.5 µs |
| mul | 0.7, 0.7 | 28.7 ns |
| mul_long | 17, 3 | 214.0 ns |
| mul_pow10 | 1.23456789, 3 | 60.0 ns |
| neg | 0.7 | 10.3 ns |
| normal_cdf | 0.7 | 48.6 ns |
| normal_logpdf | 0.7 | 18.7 ns |
| normal_logpdfinv | -2 | 90.5 ns |
| normal_pdf | 0.7 | 30.1 ns |
| normal_pdfinv | 0.125 | 986.1 ns |
| polygamma | 3, 2.345 | 2.6 µs |
| polylog | 2, 0.7 | 3.1 µs |
| polylog1 | 0.7 | 1.2 µs † |
| polylog1inv | 0.5 | 986.3 ns |
| pow | 1.23456789, 3.5 | 392.8 ns |
| pow10 | 3 | 50.7 ns |
| pow_int | 1.23456789, 3 | 103.2 ns |
| pow_integer | 1.23456789, 3 | 98.3 ns |
| productlog | 0.7 | 4.1 µs |
| qdigamma | 0.5, 2.3 | 8.2 µs |
| real_part | 0.7 | 5.9 ns |
| rect | 0.7 | 20.9 ns |
| root | 1.2345, 3 | 321.1 ns |
| round | 0.7 | 28.4 ns |
| roundn | 1.23456789, 3 | 206.5 ns |
| rounds | 1.23456789, 3 | 388.9 ns |
| sec | 0.7 | 606.7 ns † |
| sech | 0.7 | 572.7 ns † |
| sgn | 0.7 | 18.8 ns |
| sin | 0.567 | 386.9 ns |
| sinc | 0.7 | 2.4 µs |
| sincos | 0.7 | 751.1 ns |
| sinh | 0.7 | 398.7 ns |
| sinhcosh | 0.7 | 600.7 ns |
| sqr | 0.7 | 19.5 ns |
| sqrt | 1.23456789 | 19.0 ns |
| step | 0.7 | 15.7 ns |
| struve_H | 2, 0.7 | 2.3 µs |
| struve_L | 2, 0.7 | 2.5 µs |
| sub | 0.7, 0.7 | 13.0 ns |
| submul | 0.7, 0.7, 0.7 | 44.1 ns |
| tan | 0.7 | 661.2 ns |
| tanh | 0.7 | 689.9 ns † |
| tetragamma | 2.345 | 1.2 µs |
| tetragammainv | -1 | 84.2 µs |
| tri | 0.7 | 83.7 ns |
| trigamma | 2.345 | 1.2 µs |
| trigammainv | 1 | 103.3 µs |
| vercos | 0.7 | 718.3 ns † |
| versin | 0.7 | 692.5 ns † |
| zatahp | 2.3, 1.4 | 25.9 µs |
| zatahp (integer order) | -4, 0.75 | 28.2 µs |
| zeta | 2.345 | 53.5 µs |
| zeta_pair | 2.345 | 73.7 µs |
| zetah | 2.3, 1.4 | 16.1 µs |
| zetainv | 2 | 1.274 ms |
| zetainvn | 0, 1 | 1.956 ms |
| zetap | 2.345 | 68.0 µs |
| zetapinv | -1 | 3.986 ms |

### `qfloat`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678 | 3.1 µs |
| Ei | 2.345678 | 3.5 µs |
| Li | 2.345 | 3.6 µs |
| abs | 0.7 | 2.5 ns |
| acos | 0.7 | 623.3 ns |
| acosec | 2.345 | 587.8 ns |
| acosech | 0.7 | 690.0 ns |
| acosh | 2.345 | 676.8 ns |
| acot | 0.7 | 506.2 ns |
| acoth | 2.345 | 554.4 ns |
| add | 0.7, 0.7 | 7.2 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 75.0 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 515.9 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 1.044 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 333.9 µs |
| arccovercos | 0.5 | 583.1 ns |
| arccoversin | 0.5 | 581.7 ns |
| archacovercos | 0.5 | 24.1 ns |
| archacoversin | 0.5 | 31.9 ns |
| archavercos | 0.5 | 122.4 ns |
| archaversin | 0.5 | 118.0 ns |
| arcvercos | 0.5 | 637.4 ns |
| arcversin | 0.5 | 601.5 ns |
| asec | 2.345 | 598.2 ns |
| asech | 0.7 | 645.0 ns |
| asin | 0.7 | 610.1 ns |
| asinh | 0.7 | 626.0 ns |
| atan | 0.7 | 420.7 ns |
| atan2 | 0.5, -0.75 | 493.8 ns |
| atanh | 0.7 | 501.8 ns |
| bessel_I | 2, 0.7 | 2.7 µs |
| bessel_J | 2, 0.7 | 1.6 µs |
| bessel_K | 2, 0.7 | 13.7 µs |
| bessel_Y | 2, 0.7 | 13.3 µs |
| beta | 2.3, 4.5 | 5.4 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 8.1 µs |
| binomial | 5, 2 | 124.4 ns |
| chebyshev_Tn | 2, 0.7 | 49.0 ns |
| chebyshev_Un | 2, 0.7 | 34.4 ns |
| circ | 0.7 | 15.7 ns |
| clausen | 3, 0.7 | 8.1 µs |
| clausen2 | 0.7 | 2.1 µs |
| clausen2inv | 0.5 | 37.9 µs |
| cos | 0.7 | 499.6 ns |
| cosec | 0.7 | 507.1 ns |
| cosech | 0.7 | 684.7 ns |
| cosh | 0.7 | 668.8 ns |
| cot | 0.7 | 896.0 ns |
| coth | 0.7 | 769.6 ns |
| covercos | 0.7 | 523.7 ns |
| coversin | 0.7 | 472.5 ns |
| cubrt | 0.7 | 1.1 µs |
| digamma | 2.345 | 2.5 µs |
| digammainv | 1 | 175.1 µs |
| dilog | 0.7 | 6.5 µs |
| diloginv | 0.5 | 47.6 µs |
| div | 0.7, 0.7 | 32.0 ns |
| erf | 0.7 | 1.3 µs |
| erfc | 0.7 | 1.5 µs |
| erfcinv | 0.5 | 37.6 ns |
| erfinv | 0.5 | 27.9 ns |
| exp | 1.23456789 | 613.4 ns |
| factorialinv | 2 | 26.5 µs |
| floor | 0.7 | 17.5 ns |
| gamma | 2.345 | 1.6 µs |
| gammainc_P | 2.3, 1.4 | 5.4 µs |
| gammainc_Q | 2.3, 1.4 | 6.3 µs |
| gammainc_lower | 2.3, 1.4 | 6.7 µs |
| gammainc_upper | 2.3, 1.4 | 7.6 µs |
| gammainv | 9.5 | 46.4 µs |
| gammainv_m1 | 2 | 34.8 µs |
| hacovercos | 0.7 | 562.3 ns |
| hacoversin | 0.7 | 522.6 ns |
| harmonic_poly | 2, 0.7 | 73.5 ns |
| havercos | 0.7 | 529.1 ns |
| haversin | 0.7 | 527.3 ns |
| hermite_Hn | 2, 0.7 | 40.6 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.5 µs |
| hypot | 0.7, 1.2 | 125.2 ns |
| invE1 | 0.25 | 36.6 µs |
| invEi | 1 | 27.4 µs |
| invLi | 1 | 47.0 µs |
| invsinc | 0.5 | 13.7 µs |
| invzetah_a | 1, 2 | 193.7 µs |
| invzetah_s | 1, 1.5 | 3.150 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 11.1 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 328.9 ns |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 48.3 µs |
| lambert_S (unit-circle base) | 0.001 | 413.1 µs |
| lambert_W0 | 0.7 | 33.3 µs |
| lambert_Wm1 | -0.2 | 5.2 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 15.6 µs |
| ldexp | 1.23456789, 3 | 11.0 ns |
| legendre_chi | 2, 0.7 | 15.7 µs |
| lerch_phi | 0.3, 2, 1.4 | 6.2 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 18.2 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 19.8 µs |
| lg | 2.345678 | 473.5 ns |
| lgamma | 2.345 | 2.8 µs |
| lgammainv | 1 | 29.9 µs |
| lgammainv_m1 | 1 | 49.4 µs |
| ln | 2.345678 | 471.6 ns |
| log | 2.345678 | 453.9 ns |
| log10 | 2.345678 | 499.4 ns |
| logbeta | 2.3, 4.5 | 10.6 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 7.4 µs |
| lommel_S | 0.5, 0.7, 1.2 | 3.0 µs |
| mul | 0.7, 0.7 | 6.9 ns |
| mul_pow10 | 1.23456789, 3 | 37.2 ns |
| neg | 0.7 | 2.1 ns |
| normal_cdf | 0.7 | 1.3 µs |
| normal_logpdf | 0.7 | 47.0 ns |
| normal_logpdfinv | -2 | 645.5 ns |
| normal_pdf | 0.7 | 633.9 ns |
| normal_pdfinv | 0.125 | 1.9 µs |
| polygamma | 3, 2.345 | 3.0 µs |
| polylog | 2, 0.7 | 5.6 µs |
| polylog1 | 0.7 | 416.8 ns |
| polylog1inv | 0.5 | 1.8 µs |
| pow | 1.23456789, 3.5 | 1.1 µs |
| pow10 | 3 | 21.0 ns |
| pow_int | 1.23456789, 3 | 28.5 ns |
| pow_integer | 1.23456789, 3 | 44.1 ns |
| productlog | 0.7 | 39.8 µs |
| qdigamma | 0.5, 2.3 | 11.8 µs |
| rect | 0.7 | 19.0 ns |
| root | 1.2345, 3 | 1.1 µs |
| round | 0.7 | 44.2 ns |
| roundn | 1.23456789, 3 | 447.5 ns |
| rounds | 1.23456789, 3 | 651.1 ns |
| sec | 0.7 | 544.8 ns |
| sech | 0.7 | 733.8 ns |
| sgn | 0.7 | 7.6 ns |
| sin | 0.567 | 499.9 ns |
| sinc | 0.7 | 542.7 ns |
| sinh | 0.7 | 709.4 ns |
| sqr | 0.7 | 8.4 ns |
| sqrt | 1.23456789 | 52.1 ns |
| step | 0.7 | 7.7 ns |
| struve_H | 2, 0.7 | 5.4 µs |
| struve_L | 2, 0.7 | 5.2 µs |
| sub | 0.7, 0.7 | 7.8 ns |
| tan | 0.7 | 991.2 ns |
| tanh | 0.7 | 779.2 ns |
| tetragamma | 2.345 | 2.3 µs |
| tetragammainv | -1 | 160.3 µs |
| tri | 0.7 | 13.7 ns |
| trigamma | 2.345 | 1.8 µs |
| trigammainv | 1 | 194.9 µs |
| vercos | 0.7 | 535.5 ns |
| versin | 0.7 | 510.2 ns |
| zatahp | 2.3, 1.4 | 87.9 µs |
| zatahp (integer order) | -4, 0.75 | 35.3 µs |
| zeta | 2.345 | 63.7 µs |
| zetah | 2.3, 1.4 | 77.5 µs |
| zetainv | 2 | 1.587 ms |
| zetap | 2.345 | 68.7 µs |
| zetapinv | -1 | 5.321 ms |

### `qcomplex`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678+0.125i | 13.3 µs |
| Ei | 2.345678+0.125i | 13.7 µs |
| Li | 2.345+0.125i | 11.3 µs |
| abs | 0.7+0.125i | 155.8 ns |
| acos | 0.7+0.125i | 1.5 µs |
| acosec | 2.345+0.125i | 1.5 µs |
| acosech | 0.7+0.125i | 1.5 µs |
| acosh | 2.345+0.125i | 1.8 µs |
| acot | 0.7+0.125i | 2.2 µs |
| acoth | 2.345+0.125i | 1.3 µs |
| add | 0.7+0.125i, 0.7+0.125i | 16.7 ns |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 584.7 µs |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 860.8 µs |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 1.164 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 1.038 ms |
| arccovercos | 0.5+0.125i | 1.6 µs |
| arccoversin | 0.5+0.125i | 1.5 µs |
| archacovercos | 0.5+0.125i | 760.0 ns |
| archacoversin | 0.5+0.125i | 739.2 ns |
| archavercos | 0.5+0.125i | 763.0 ns |
| archaversin | 0.5+0.125i | 733.0 ns |
| arcvercos | 0.5+0.125i | 1.5 µs |
| arcversin | 0.5+0.125i | 1.4 µs |
| arg | 0.7+0.125i | 433.1 ns |
| asec | 2.345+0.125i | 1.6 µs |
| asech | 0.7+0.125i | 2.1 µs |
| asin | 0.7+0.125i | 1.5 µs |
| asinh | 0.7+0.125i | 1.6 µs |
| atan | 0.7+0.125i | 2.2 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 2.4 µs |
| atanh | 0.7+0.125i | 1.3 µs |
| bessel_I | 2, 0.7+0.125i | 44.5 µs † |
| bessel_J | 2, 0.7+0.125i | 43.9 µs † |
| bessel_K | 2, 0.7+0.125i | 85.9 µs |
| bessel_Y | 2, 0.7+0.125i | 86.6 µs |
| beta | 2.3+0.125i, 4.5+0.125i | 199.8 µs † |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 191.0 µs † |
| binomial | 5+0.125i, 2+0.125i | 171.4 µs † |
| chebyshev_Tn | 2, 0.7+0.125i | 138.5 ns |
| chebyshev_Un | 2, 0.7+0.125i | 112.8 ns |
| circ | 0.7 | 20.1 ns |
| clausen | 3, 0.7+0.125i | 13.1 µs |
| clausen2 | 0.7+0.125i | 7.4 µs |
| clausen2inv | 0.5+0.125i | 224.4 µs |
| conj | 0.7+0.125i | 4.7 ns |
| cos | 0.7+0.125i | 1.5 µs |
| cosec | 0.7+0.125i | 1.8 µs |
| cosech | 0.7+0.125i | 1.7 µs |
| cosh | 0.7+0.125i | 1.5 µs |
| cot | 0.7+0.125i | 1.7 µs |
| coth | 0.7+0.125i | 1.7 µs |
| covercos | 0.7+0.125i | 1.5 µs |
| coversin | 0.7+0.125i | 1.5 µs |
| cubrt | 0.7+0.125i | 2.9 µs |
| digamma | 2.345+0.125i | 7.4 µs † |
| digammainv | 1+0.125i | 4.635 ms |
| dilog | 0.7+0.125i | 23.7 µs |
| diloginv | 0.5+0.125i | 3.470 ms |
| div | 0.7+0.125i, 0.7+0.125i | 156.7 ns |
| erf | 0.7+0.125i | 20.2 µs |
| erfc | 0.7+0.125i | 20.2 µs |
| erfcinv | 0.5+0.125i | 78.2 µs |
| erfinv | 0.5+0.125i | 87.3 µs |
| exp | 1.23456789+0.125i | 1.7 µs |
| factorialinv | 2+0.125i | 1.418 ms |
| floor | 0.7+0.125i | 39.2 ns |
| gamma | 2.345+0.125i | 76.7 µs † |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 95.6 µs † |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 80.3 µs |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 15.8 µs |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 89.6 µs † |
| gammainv | 9.5+0.125i | 1.113 ms † |
| gammainv_m1 | 2+0.125i | 1.126 ms |
| hacovercos | 0.7+0.125i | 1.5 µs |
| hacoversin | 0.7+0.125i | 1.7 µs |
| harmonic_poly | 2, 0.7+0.125i | 456.9 ns |
| havercos | 0.7+0.125i | 1.7 µs |
| haversin | 0.7+0.125i | 1.7 µs |
| hermite_Hn | 2, 0.7+0.125i | 123.9 ns |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 14.4 µs |
| hypot | 0.7+0.125i, 1.2+0.125i | 418.5 ns |
| imag_part | 0.7+0.125i | 2.7 ns |
| inv | 0.7+0.125i | 76.2 ns |
| invE1 | 0.25+0.125i | 233.9 µs |
| invEi | 1+0.125i | 196.0 µs |
| invLi | 1+0.125i | 181.5 µs |
| invsinc | 0.5+0.125i | 2.538 ms |
| invzetah_a | 1+0.125i, 2 | 20.111 ms |
| invzetah_s | 1+0.125i, 1.5 | 96.437 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 44.6 µs |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 1.0 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 172.0 µs |
| lambert_S (unit-circle base) | 0.001 | 301.7 µs |
| lambert_W0 | 0.7+0.125i | 13.6 µs |
| lambert_Wm1 | -0.2+0.125i | 10.7 µs |
| lambert_Wn | 1, 0.7+0.125i | 10.2 µs |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 68.8 µs |
| ldexp | 1.23456789+0.125i, 3 | 23.4 ns |
| legendre_chi | 2, 0.7+0.125i | 85.9 µs |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 182.6 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 83.3 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 372.6 µs |
| lg | 2.345678+0.125i | 1.2 µs |
| lgamma | 2.345+0.125i | 71.4 µs † |
| lgammainv | 1+0.125i | 1.292 ms |
| lgammainv_m1 | 1+0.125i | 1.098 ms |
| ln | 2.345678+0.125i | 1.0 µs |
| log | 2.345678+0.125i | 1.0 µs |
| log10 | 2.345678+0.125i | 1.1 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 193.3 µs † |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 178.8 µs † |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 133.4 µs |
| mul | 0.7+0.125i, 0.7+0.125i | 45.4 ns |
| neg | 0.7+0.125i | 6.6 ns |
| normal_cdf | 0.7+0.125i | 20.1 µs |
| normal_logpdf | 0.7+0.125i | 76.2 ns |
| normal_logpdfinv | -2+0.125i | 2.4 µs |
| normal_pdf | 0.7+0.125i | 1.5 µs |
| normal_pdfinv | 0.125+0.125i | 3.7 µs |
| polygamma | 3, 2.345+0.125i | 8.2 µs |
| polylog | 2, 0.7+0.125i | 23.7 µs |
| polylog1 | 0.7+0.125i | 1.1 µs |
| polylog1inv | 0.5+0.125i | 5.7 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2.9 µs |
| pow_integer | 1.23456789+0.125i, 3 | 129.4 ns |
| productlog | 0.7+0.125i | 13.7 µs |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 62.1 µs |
| real_part | 0.7+0.125i | 2.6 ns |
| rect | 0.7 | 20.1 ns |
| root | 1.2345+0.125i, 3 | 2.6 µs |
| round | 0.7+0.125i | 80.2 ns |
| roundn | 1.23456789+0.125i, 3 | 636.0 ns |
| rounds | 1.23456789+0.125i, 3 | 1.2 µs |
| sec | 0.7+0.125i | 1.7 µs |
| sech | 0.7+0.125i | 1.7 µs |
| sgn | 0.7 | 12.2 ns |
| sin | 0.567+0.125i | 1.6 µs |
| sinc | 0.7+0.125i | 1.8 µs |
| sinh | 0.7+0.125i | 1.6 µs |
| sqr | 0.7+0.125i | 49.1 ns |
| sqrt | 1.23456789+0.125i | 385.8 ns |
| step | 0.7 | 11.3 ns |
| struve_H | 2, 0.7+0.125i | 61.5 µs |
| struve_L | 2, 0.7+0.125i | 66.3 µs |
| sub | 0.7+0.125i, 0.7+0.125i | 17.0 ns |
| tan | 0.7+0.125i | 1.8 µs |
| tanh | 0.7+0.125i | 1.8 µs |
| tetragamma | 2.345+0.125i | 8.6 µs † |
| tetragammainv | -1+0.125i | 5.422 ms |
| tri | 0.7 | 17.8 ns |
| trigamma | 2.345+0.125i | 6.4 µs † |
| trigammainv | 1+0.125i | 4.964 ms |
| vercos | 0.7+0.125i | 1.6 µs |
| versin | 0.7+0.125i | 1.6 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 209.4 µs |
| zatahp (integer order) | -4, 0.75+0.125i | 102.4 µs |
| zeta | 2.345+0.125i | 131.6 µs |
| zetah | 2.3+0.125i, 1.4+0.125i | 199.1 µs |
| zetainv | 2+0.125i | 53.735 ms |
| zetainvn | 0, 1 | 2.862 ms |
| zetap | 2.345+0.125i | 141.2 µs |
| zetapinv | -1+0.125i | 126.111 ms |

### `mpfr`

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 15.8 µs | 31.6 µs | 63.5 µs | 133.5 µs | 424.1 µs | 1.963 ms |
| Ei | 2.345678 | 15.9 µs | 30.3 µs | 62.2 µs | 104.3 µs | 420.2 µs | 2.079 ms |
| Li | 2.345 | 14.3 µs | 31.7 µs | 64.5 µs | 125.3 µs | 463.2 µs | 1.959 ms |
| abs | 0.7 | 13.2 ns | 14.6 ns | 14.6 ns | 17.8 ns | 22.1 ns | 36.8 ns |
| acos | 0.7 | 6.7 µs | 12.0 µs | 15.3 µs | 20.6 µs | 74.5 µs | 224.3 µs |
| acosec | 2.345 | 4.7 µs | 8.3 µs | 14.1 µs | 21.5 µs | 73.6 µs | 253.2 µs |
| acosech | 0.7 | 2.8 µs | 5.9 µs | 9.9 µs | 14.8 µs | 38.9 µs | 122.6 µs |
| acosh | 2.345 | 3.2 µs | 5.8 µs | 10.4 µs | 14.1 µs | 39.4 µs | 119.1 µs |
| acot | 0.7 | 3.6 µs | 8.2 µs | 11.6 µs | 21.6 µs | 64.3 µs | 230.5 µs |
| acoth | 2.345 | 3.0 µs | 5.0 µs | 9.1 µs | 13.4 µs | 40.0 µs | 155.1 µs |
| add | 0.7, 0.7 | 26.3 ns | 29.2 ns | 31.3 ns | 32.2 ns | 43.2 ns | 56.5 ns |
| add_long | 17, 3 | 243.9 ns | 203.0 ns | 271.1 ns | 277.8 ns | 244.7 ns | 315.7 ns |
| addmul | 0.7, 0.7, 0.7 | 97.1 ns | 164.9 ns | 294.2 ns | 347.5 ns | 813.1 ns | 1.5 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 87.3 µs | 231.9 µs | 406.5 µs | 737.2 µs | 3.216 ms | 13.620 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.292 ms | 2.923 ms | 4.404 ms | 6.952 ms | 18.662 ms | 67.014 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 1.912 ms | 4.315 ms | 6.766 ms | 10.902 ms | 30.908 ms | 122.357 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 873.9 µs | 1.938 ms | 3.124 ms | 4.889 ms | 14.205 ms | 67.346 ms |
| arccovercos | 0.5 | 4.2 µs | 9.1 µs | 12.1 µs | 19.4 µs | 63.9 µs | 234.0 µs |
| arccoversin | 0.5 | 4.1 µs | 9.4 µs | 12.4 µs | 19.1 µs | 63.3 µs | 226.3 µs |
| archacovercos | 0.5 | 519.5 ns | 549.6 ns | 586.2 ns | 575.7 ns | 511.5 ns | 568.4 ns |
| archacoversin | 0.5 | 507.4 ns | 588.4 ns | 573.9 ns | 531.3 ns | 527.3 ns | 559.9 ns |
| archavercos | 0.5 | 1.1 µs | 1.2 µs | 1.4 µs | 1.2 µs | 1.2 µs | 1.3 µs |
| archaversin | 0.5 | 1.2 µs | 1.2 µs | 1.2 µs | 1.2 µs | 1.3 µs | 1.4 µs |
| arcvercos | 0.5 | 14.0 µs † | 11.3 µs | 14.6 µs | 21.8 µs | 68.3 µs | 231.9 µs |
| arcversin | 0.5 | 7.6 µs | 11.8 µs | 14.1 µs | 21.3 µs | 66.8 µs | 231.1 µs |
| arg | 0.7 | 691.5 ns | 297.9 ns | 299.6 ns | 311.9 ns | 295.1 ns | 329.3 ns |
| asec | 2.345 | 30.4 µs † | 10.4 µs | 13.9 µs | 28.9 µs | 68.2 µs | 275.6 µs |
| asech | 0.7 | 13.9 µs † | 6.3 µs | 9.1 µs | 15.4 µs | 37.0 µs | 146.0 µs |
| asin | 0.7 | 5.1 µs | 9.7 µs | 12.7 µs | 23.5 µs | 64.4 µs | 250.7 µs |
| asinh | 0.7 | 2.9 µs | 5.8 µs | 8.9 µs | 15.6 µs | 42.6 µs | 131.6 µs |
| atan | 0.7 | 3.0 µs | 7.9 µs | 9.2 µs | 15.9 µs | 64.8 µs | 218.6 µs |
| atan2 | 0.5, -0.75 | 4.4 µs | 9.1 µs | 12.3 µs | 17.1 µs | 65.7 µs | 252.9 µs |
| atanh | 0.7 | 2.8 µs | 5.2 µs | 9.3 µs | 13.5 µs | 33.8 µs | 118.6 µs |
| bessel_I | 2, 0.7 | 4.5 µs | 12.3 µs | 21.0 µs | 37.2 µs | 153.7 µs | 742.5 µs |
| bessel_J | 2, 0.7 | 4.5 µs | 11.4 µs | 18.8 µs | 41.4 µs | 175.5 µs | 750.4 µs |
| bessel_K | 2, 0.7 | 27.1 µs | 53.0 µs | 85.9 µs | 130.4 µs | 445.9 µs | 1.777 ms |
| bessel_Y | 2, 0.7 | 24.5 µs | 57.6 µs | 90.5 µs | 133.5 µs | 432.9 µs | 1.781 ms |
| beta | 2.3, 4.5 | 88.4 µs | 204.4 µs | 353.1 µs | 605.1 µs | 1.932 ms | 11.907 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 82.6 µs | 159.5 µs | 322.6 µs | 535.2 µs | 1.779 ms | 9.807 ms |
| binomial | 5, 2 | 1.3 µs | 1.3 µs | 1.8 µs | 1.4 µs | 1.5 µs | 1.7 µs |
| ceil | 0.7 | 22.4 ns | 24.9 ns | 26.9 ns | 22.8 ns | 23.4 ns | 22.3 ns |
| chebyshev_Tn | 2, 0.7 | 892.8 ns | 966.1 ns | 1.1 µs | 1.2 µs | 2.1 µs | 4.9 µs |
| chebyshev_Un | 2, 0.7 | 840.0 ns | 975.4 ns | 1.8 µs † | 1.2 µs | 2.0 µs | 4.6 µs |
| circ | 0.7 | 22.4 ns | 22.9 ns | 27.1 ns | 22.7 ns | 21.8 ns | 24.2 ns |
| clausen | 3, 0.7 | 17.2 µs | 38.6 µs | 68.7 µs | 92.3 µs | 359.7 µs | 1.882 ms |
| clausen2 | 0.7 | 18.1 µs | 37.1 µs | 68.4 µs | 120.9 µs | 414.8 µs | 2.412 ms |
| clausen2inv | 0.5 | 103.5 µs | 215.9 µs | 278.6 µs | 577.7 µs | 1.804 ms | 7.819 ms |
| conj | 0.7 | 14.2 ns | 18.8 ns | 19.9 ns | 20.4 ns | 27.1 ns | 39.4 ns |
| cos | 0.7 | 1.9 µs | 4.3 µs | 7.5 µs | 10.9 µs | 37.1 µs | 122.4 µs |
| cosec | 0.7 | 2.3 µs | 5.2 µs | 8.8 µs | 13.0 µs | 39.8 µs | 137.3 µs |
| cosech | 0.7 | 2.3 µs | 5.3 µs | 8.8 µs | 14.4 µs | 38.9 µs | 140.2 µs |
| cosh | 0.7 | 2.0 µs | 4.1 µs | 8.4 µs | 11.8 µs | 36.0 µs | 128.9 µs |
| cot | 0.7 | 3.0 µs | 4.9 µs | 8.9 µs | 14.1 µs | 40.0 µs | 148.7 µs |
| coth | 0.7 | 2.7 µs | 5.1 µs | 9.3 µs | 14.3 µs | 44.7 µs | 153.7 µs |
| covercos | 0.7 | 2.1 µs | 4.1 µs | 8.3 µs | 15.3 µs | 42.4 µs | 143.8 µs |
| coversin | 0.7 | 2.3 µs | 4.2 µs | 7.6 µs | 15.3 µs | 49.5 µs | 142.3 µs |
| cubrt | 0.7 | 655.3 ns | 906.2 ns | 1.2 µs | 1.6 µs | 3.8 µs | 8.9 µs |
| digamma | 2.345 | 28.0 µs | 72.1 µs | 107.0 µs | 199.0 µs | 813.2 µs | 3.704 ms |
| digammainv | 1 | 284.4 µs | 803.1 µs | 1.213 ms | 2.071 ms | 6.429 ms | 20.391 ms |
| dilog | 0.7 | 21.9 µs | 51.8 µs | 97.0 µs | 156.9 µs | 553.4 µs | 2.354 ms |
| diloginv | 0.5 | 91.6 µs | 256.8 µs | 409.8 µs | 512.0 µs | 1.462 ms | 6.125 ms |
| div | 0.7, 0.7 | 47.5 ns | 52.9 ns | 53.8 ns | 53.8 ns | 52.6 ns | 58.7 ns |
| erf | 0.7 | 11.3 µs | 22.9 µs | 52.6 µs | 77.3 µs | 315.7 µs | 1.410 ms |
| erfc | 0.7 | 11.2 µs | 22.4 µs | 49.2 µs | 67.8 µs | 328.2 µs | 1.363 ms |
| erfcinv | 0.5 | 38.8 µs | 82.7 µs | 142.4 µs | 251.3 µs | 877.7 µs | 3.522 ms |
| erfinv | 0.5 | 38.3 µs | 81.3 µs | 142.8 µs | 225.2 µs | 907.8 µs | 3.274 ms |
| exp | 1.23456789 | 2.3 µs | 5.4 µs | 9.1 µs | 17.8 µs | 37.5 µs | 90.8 µs |
| exp10 | 0.7 | 2.6 µs | 5.8 µs | 10.1 µs | 12.0 µs | 40.5 µs | 112.6 µs |
| exp2 | 0.7 | 2.3 µs | 5.3 µs | 10.2 µs | 12.1 µs | 38.9 µs | 99.9 µs |
| expm1 | 0.7 | 1.8 µs | 4.9 µs | 21.2 µs † | 14.9 µs | 43.1 µs | 136.2 µs |
| factorialinv | 2 | 245.9 µs | 490.4 µs | 897.8 µs | 1.276 ms | 4.701 ms | 19.228 ms |
| floor | 0.7 | 37.2 ns | 24.2 ns | 26.6 ns | 24.3 ns | 26.3 ns | 22.4 ns |
| gamma | 2.345 | 33.7 µs | 70.4 µs | 144.4 µs | 197.0 µs | 774.4 µs | 3.521 ms |
| gammainc_P | 2.3, 1.4 | 96.0 µs | 195.0 µs | 382.2 µs | 656.7 µs | 2.110 ms | 8.326 ms |
| gammainc_Q | 2.3, 1.4 | 104.3 µs | 202.3 µs | 353.0 µs | 723.6 µs | 1.892 ms | 8.413 ms |
| gammainc_lower | 2.3, 1.4 | 53.6 µs | 123.7 µs | 195.4 µs | 284.6 µs | 1.252 ms | 4.676 ms |
| gammainc_upper | 2.3, 1.4 | 91.5 µs | 205.4 µs | 345.1 µs | 490.5 µs | 1.860 ms | 8.404 ms |
| gammainv | 9.5 | 235.2 µs | 456.0 µs | 941.6 µs | 1.205 ms | 4.789 ms | 21.565 ms |
| gammainv_m1 | 2 | 265.4 µs | 554.5 µs | 1.101 ms | 1.231 ms | 3.867 ms | 22.325 ms |
| hacovercos | 0.7 | 2.4 µs | 4.1 µs | 8.7 µs | 11.5 µs | 46.3 µs | 137.2 µs |
| hacoversin | 0.7 | 1.9 µs | 3.7 µs | 40.2 µs † | 11.5 µs | 45.0 µs | 136.6 µs |
| harmonic_poly | 2, 0.7 | 1.5 µs | 1.5 µs | 2.4 µs | 2.1 µs | 4.0 µs | 7.6 µs |
| havercos | 0.7 | 1.9 µs | 3.8 µs | 17.0 µs † | 10.5 µs | 47.3 µs | 137.9 µs |
| haversin | 0.7 | 1.7 µs | 3.7 µs | 9.2 µs | 10.4 µs | 45.0 µs | 140.1 µs |
| hermite_Hn | 2, 0.7 | 813.4 ns | 977.7 ns | 1.2 µs | 1.2 µs | 2.3 µs | 4.6 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 18.0 µs | 41.4 µs | 95.6 µs | 143.9 µs | 584.0 µs | 2.644 ms |
| hypot | 0.7, 1.2 | 283.2 ns | 513.3 ns | 742.3 ns | 1.3 µs | 2.8 µs | 6.4 µs |
| imag_part | 0.7 | 5.5 ns | 5.6 ns | 6.3 ns | 6.1 ns | 6.3 ns | 6.4 ns |
| inv | 0.7 | 128.3 ns | 201.4 ns | 353.4 ns | 461.5 ns | 1.5 µs | 4.9 µs |
| invE1 | 0.25 | 70.5 µs | 117.9 µs | 283.7 µs | 328.5 µs | 1.230 ms | 5.029 ms |
| invEi | 1 | 66.4 µs | 104.9 µs | 272.4 µs | 447.7 µs | 1.118 ms | 5.381 ms |
| invLi | 1 | 107.1 µs | 231.8 µs | 301.2 µs | 903.2 µs | 2.152 ms | 9.301 ms |
| invsinc | 0.5 | 22.4 µs | 42.5 µs | 110.9 µs | 86.6 µs | 268.1 µs | 846.5 µs |
| invzetah_a | 1, 2 | 325.5 µs | 910.0 µs | 2.616 ms † | 2.444 ms | 7.663 ms | 20.906 ms |
| invzetah_s | 1, 1.5 | 6.289 ms | 11.448 ms | 23.601 ms | 33.073 ms | 142.934 ms | 1.029 s |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 29.4 µs | 44.6 µs | 69.8 µs | 84.5 µs | 209.8 µs | 755.1 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.5 µs | 1.7 µs | 1.9 µs | 1.9 µs | 1.7 µs | 2.0 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 115.3 µs † | 258.8 µs † | 404.1 µs † | 683.8 µs † | 2.040 ms † | 7.530 ms † |
| lambert_S (unit-circle base) | 0.001 | 10.667 ms † | 25.478 ms † | 58.028 ms † | 77.679 ms † | 229.411 ms † | 662.928 ms † |
| lambert_W0 | 0.7 | 20.4 µs | 37.0 µs | 56.6 µs | 102.3 µs | 227.9 µs | 527.9 µs |
| lambert_Wm1 | -0.2 | 21.3 µs | 41.5 µs | 62.1 µs | 103.4 µs | 257.4 µs | 577.9 µs |
| lambert_Wn | 1, 0.7 | 43.8 µs | 106.2 µs | 121.0 µs | 237.7 µs | 520.7 µs | 1.195 ms |
| lauricella_F | 0.5, 0.3, 2.5 | 664.9 µs | 1.505 ms | 2.739 ms | 4.884 ms | 12.516 ms | 47.358 ms |
| ldexp | 1.23456789, 3 | 46.9 ns | 54.1 ns | 57.5 ns | 57.7 ns | 62.9 ns | 68.5 ns |
| legendre_chi | 2, 0.7 | 117.7 µs † | 244.4 µs † | 473.7 µs † | 722.7 µs † | 2.375 ms † | 10.544 ms † |
| lerch_phi | 0.3, 2, 1.4 | 52.4 µs | 1.7 µs | 1.9 µs | 1.9 µs | 1.8 µs | 1.9 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 24.5 µs | 24.7 µs | 24.5 µs | 24.4 µs | 27.4 µs | 28.2 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 24.2 µs | 24.7 µs | 24.9 µs | 26.0 µs | 33.4 µs | 22.0 µs |
| lg | 2.345678 | 2.5 µs | 4.0 µs | 7.1 µs | 11.5 µs | 36.0 µs | 116.8 µs |
| lgamma | 2.345 | 31.5 µs | 67.5 µs | 126.2 µs | 248.4 µs | 779.8 µs | 3.525 ms |
| lgammainv | 1 | 233.2 µs | 506.5 µs | 1.231 ms | 1.719 ms | 4.992 ms | 19.067 ms |
| lgammainv_m1 | 1 | 243.1 µs | 544.3 µs | 1.116 ms | 1.442 ms | 5.063 ms | 19.473 ms |
| ln | 2.345678 | 2.4 µs | 4.0 µs | 7.8 µs | 10.9 µs | 30.9 µs | 112.4 µs |
| log | 2.345678 | 2.5 µs | 3.6 µs | 8.1 µs | 11.0 µs | 25.2 µs | 117.8 µs |
| log10 | 2.345678 | 2.5 µs | 4.6 µs | 8.4 µs | 25.2 µs | 28.4 µs | 120.5 µs |
| log1p | 0.7 | 2.8 µs | 4.8 µs | 9.0 µs | 13.1 µs | 34.4 µs | 113.3 µs |
| log2 | 2.345678 | 2.7 µs | 3.3 µs | 6.6 µs | 10.6 µs | 35.0 µs | 128.0 µs |
| logbeta | 2.3, 4.5 | 93.0 µs | 192.9 µs | 287.9 µs | 650.8 µs | 1.926 ms | 9.181 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 88.3 µs | 161.1 µs | 295.6 µs | 536.0 µs | 1.891 ms | 9.261 ms |
| lommel_S | 0.5, 0.7, 1.2 | 26.4 µs | 51.2 µs | 98.7 µs | 365.5 µs † | 1.439 ms † | 6.066 ms † |
| mul | 0.7, 0.7 | 72.6 ns | 107.3 ns | 147.2 ns | 236.2 ns | 581.1 ns | 1.4 µs |
| mul_long | 17, 3 | 268.2 ns | 285.8 ns | 273.1 ns | 299.8 ns | 373.8 ns | 224.3 ns |
| mul_pow10 | 1.23456789, 3 | 90.4 ns | 106.4 ns | 112.9 ns | 134.7 ns | 377.3 ns | 182.1 ns |
| neg | 0.7 | 13.2 ns | 15.8 ns | 16.3 ns | 19.6 ns | 119.9 ns | 36.2 ns |
| normal_cdf | 0.7 | 4.4 µs | 12.5 µs | 29.6 µs | 82.5 µs | 297.6 µs | 1.317 ms |
| normal_logpdf | 0.7 | 116.4 ns | 166.8 ns | 227.1 ns | 380.6 ns | 667.3 ns | 1.5 µs |
| normal_logpdfinv | -2 | 284.2 ns | 446.5 ns | 1.1 µs | 1.7 µs | 1.9 µs | 3.7 µs |
| normal_pdf | 0.7 | 2.3 µs | 5.9 µs | 10.3 µs | 15.4 µs | 45.8 µs | 101.0 µs |
| normal_pdfinv | 0.125 | 1.2 µs | 1.4 µs | 1.7 µs | 1.9 µs | 2.9 µs | 4.4 µs |
| polygamma | 3, 2.345 | 43.1 µs | 160.2 µs | 267.8 µs | 471.2 µs | 1.312 ms | 4.874 ms |
| polylog | 2, 0.7 | 26.6 µs | 52.7 µs | 94.7 µs | 189.1 µs | 553.2 µs | 2.425 ms |
| polylog1 | 0.7 | 2.8 µs | 4.9 µs | 8.1 µs | 18.5 µs | 35.5 µs | 133.9 µs |
| polylog1inv | 0.5 | 2.3 µs | 4.4 µs | 6.8 µs | 9.8 µs | 25.4 µs | 52.4 µs |
| pow | 1.23456789, 3.5 | 825.5 ns | 2.6 µs | 3.9 µs | 6.5 µs | 17.1 µs | 48.7 µs |
| pow10 | 3 | 56.7 ns | 57.6 ns | 60.3 ns | 58.4 ns | 60.4 ns | 62.4 ns |
| pow_int | 1.23456789, 3 | 154.7 ns | 320.8 ns | 738.7 ns | 889.8 ns | 1.7 µs | 4.7 µs |
| pow_integer | 1.23456789, 3 | 154.2 ns | 319.0 ns | 625.8 ns | 920.1 ns | 1.7 µs | 4.7 µs |
| productlog | 0.7 | 21.4 µs | 33.7 µs | 53.5 µs | 109.1 µs | 243.2 µs | 512.9 µs |
| qdigamma | 0.5, 2.3 | 425.2 µs | 1.058 ms | 1.957 ms | 3.803 ms | 13.453 ms | 70.449 ms |
| real_part | 0.7 | 16.4 ns | 18.3 ns | 20.1 ns | 20.3 ns | 29.3 ns | 38.2 ns |
| rect | 0.7 | 26.8 ns | 24.5 ns | 24.9 ns | 29.3 ns | 47.4 ns | 25.8 ns |
| root | 1.2345, 3 | 1.2 µs | 1.4 µs | 1.7 µs | 2.2 µs | 4.1 µs | 9.2 µs |
| round | 0.7 | 27.7 ns | 28.4 ns | 30.1 ns | 28.9 ns | 35.3 ns | 29.4 ns |
| roundn | 1.23456789, 3 | 358.0 ns | 422.4 ns | 1.7 µs † | 486.2 ns | 692.0 ns | 948.8 ns |
| rounds | 1.23456789, 3 | 574.8 ns | 691.4 ns | 673.5 ns | 850.6 ns | 1.0 µs | 1.3 µs |
| sec | 0.7 | 2.4 µs | 4.7 µs | 7.1 µs | 10.7 µs | 46.0 µs | 131.4 µs |
| sech | 0.7 | 2.4 µs | 4.6 µs | 7.1 µs | 10.7 µs | 44.6 µs | 131.3 µs |
| sgn | 0.7 | 19.0 ns | 19.4 ns | 24.8 ns | 20.3 ns | 21.1 ns | 20.2 ns |
| sin | 0.567 | 2.0 µs | 4.8 µs | 9.8 µs | 13.1 µs | 43.9 µs | 158.7 µs |
| sinc | 0.7 | 4.2 µs | 6.7 µs | 10.8 µs | 18.1 µs | 49.1 µs | 154.3 µs |
| sincos | 0.7 | 2.3 µs | 4.3 µs | 7.7 µs | 12.6 µs | 41.7 µs | 145.7 µs |
| sinh | 0.7 | 2.0 µs | 4.9 µs | 9.6 µs | 14.3 µs | 41.6 µs | 162.2 µs |
| sinhcosh | 0.7 | 1.9 µs | 4.3 µs | 7.7 µs | 13.7 µs | 42.8 µs | 145.9 µs |
| sqr | 0.7 | 61.7 ns | 105.6 ns | 152.9 ns | 226.6 ns | 599.4 ns | 1.5 µs |
| sqrt | 1.23456789 | 177.4 ns | 354.5 ns | 552.6 ns | 674.0 ns | 1.4 µs | 3.2 µs |
| step | 0.7 | 16.5 ns | 18.3 ns | 20.9 ns | 18.7 ns | 20.3 ns | 52.6 ns |
| struve_H | 2, 0.7 | 12.2 µs | 24.8 µs | 46.8 µs | 77.3 µs | 320.2 µs | 1.261 ms |
| struve_L | 2, 0.7 | 13.2 µs | 25.6 µs | 44.1 µs | 74.7 µs | 323.2 µs | 1.292 ms |
| sub | 0.7, 0.7 | 22.1 ns | 25.0 ns | 27.4 ns | 26.7 ns | 30.7 ns | 35.4 ns |
| submul | 0.7, 0.7, 0.7 | 103.6 ns | 204.9 ns | 324.0 ns | 399.5 ns | 873.4 ns | 1.5 µs |
| tan | 0.7 | 3.4 µs | 5.4 µs | 8.9 µs | 13.4 µs | 64.2 µs | 126.5 µs |
| tanh | 0.7 | 2.7 µs | 5.4 µs | 10.7 µs | 14.7 µs | 44.7 µs | 137.0 µs |
| tetragamma | 2.345 | 33.1 µs | 126.2 µs | 209.8 µs | 351.0 µs | 996.7 µs | 6.302 ms |
| tetragammainv | -1 | 348.3 µs | 831.2 µs | 1.100 ms | 2.186 ms | 6.765 ms | 19.812 ms |
| tri | 0.7 | 126.4 ns | 136.8 ns | 129.6 ns | 131.1 ns | 143.1 ns | 198.6 ns |
| trigamma | 2.345 | 26.9 µs | 98.9 µs | 165.1 µs | 241.4 µs | 678.9 µs | 3.272 ms |
| trigammainv | 1 | 335.8 µs | 1.022 ms | 1.495 ms | 2.271 ms | 5.530 ms | 24.249 ms |
| vercos | 0.7 | 1.7 µs | 3.8 µs | 6.4 µs | 10.3 µs | 40.0 µs | 131.3 µs |
| versin | 0.7 | 1.6 µs | 3.7 µs | 6.2 µs | 11.3 µs | 40.7 µs | 131.7 µs |
| zatahp | 2.3, 1.4 | 62.1 µs | 155.5 µs | 292.9 µs | 333.3 µs | 1.162 ms | 4.817 ms |
| zatahp (integer order) | -4, 0.75 | 54.1 µs | 117.6 µs | 136.7 µs | 209.6 µs | 713.2 µs | 2.636 ms |
| zeta | 2.345 | 163.7 µs | 296.6 µs | 473.9 µs | 709.6 µs | 3.577 ms | 16.252 ms |
| zeta_pair | 2.345 | 253.2 µs | 365.1 µs | 1.981 ms † | 1.286 ms | 4.613 ms | 18.658 ms |
| zetah | 2.3, 1.4 | 40.0 µs | 78.3 µs | 143.6 µs | 197.8 µs | 777.8 µs | 2.306 ms |
| zetainv | 2 | 2.778 ms | 4.206 ms | 9.822 ms | 15.034 ms | 61.006 ms | 274.691 ms |
| zetainvn | 0, 1 | 5.430 ms | 18.014 ms | 37.266 ms | 62.854 ms | 265.872 ms | 1.299 s |
| zetap | 2.345 | 239.1 µs | 389.6 µs | 749.5 µs | 1.127 ms | 4.405 ms | 22.112 ms |
| zetapinv | -1 | 8.452 ms | 17.397 ms | 30.486 ms | 46.391 ms | 177.662 ms | 858.842 ms |

### `mpc`

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 39.4 µs | 92.8 µs | 243.5 µs | 293.2 µs | 938.8 µs | 5.448 ms |
| Ei | 2.345678+0.125i | 36.8 µs | 88.6 µs | 199.0 µs | 296.2 µs | 985.6 µs | 5.835 ms |
| Li | 2.345+0.125i | 50.7 µs | 113.6 µs | 239.0 µs | 391.7 µs | 1.465 ms | 7.611 ms |
| abs | 0.7+0.125i | 342.0 ns | 611.1 ns | 1.1 µs | 1.0 µs | 1.9 µs | 5.5 µs |
| acos | 0.7+0.125i | 13.7 µs | 24.4 µs | 30.5 µs | 49.0 µs | 116.4 µs | 408.1 µs |
| acosec | 2.345+0.125i | 26.5 µs | 45.9 µs | 65.2 µs | 100.4 µs | 259.3 µs | 1.008 ms |
| acosech | 0.7+0.125i | 12.5 µs | 21.4 µs | 28.5 µs | 49.8 µs | 123.1 µs | 459.0 µs |
| acosh | 2.345+0.125i | 10.4 µs | 19.6 µs | 31.2 µs | 47.1 µs | 121.2 µs | 438.7 µs |
| acot | 0.7+0.125i | 9.4 µs | 17.5 µs | 34.8 µs | 42.3 µs | 139.3 µs | 455.2 µs |
| acoth | 2.345+0.125i | 26.5 µs | 40.0 µs | 183.2 µs † | 211.2 µs † | 332.9 µs | 894.0 µs |
| add | 0.7+0.125i, 0.7+0.125i | 122.8 ns | 120.8 ns | 117.0 ns | 151.0 ns | 120.0 ns | 179.9 ns |
| add_long | 17+0.125i, 3 | 331.8 ns | 328.4 ns | 277.3 ns | 666.4 ns | 347.8 ns | 367.2 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 575.5 ns | 581.5 ns | 596.1 ns | 982.0 ns | 1.4 µs | 3.1 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 3.041 ms † | 7.398 ms † | 13.072 ms † | 26.040 ms † | 77.913 ms † | 308.063 ms † |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 5.014 ms | 10.232 ms | 14.106 ms | 23.371 ms | 77.526 ms | 296.105 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 4.788 ms | 10.781 ms | 16.202 ms | 26.547 ms | 88.997 ms | 341.752 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 4.996 ms | 9.918 ms | 15.657 ms | 25.949 ms | 97.467 ms | 439.539 ms |
| arccovercos | 0.5+0.125i | 8.9 µs | 21.3 µs | 25.1 µs | 37.8 µs | 110.8 µs | 361.6 µs |
| arccoversin | 0.5+0.125i | 8.8 µs | 20.8 µs | 22.4 µs | 40.1 µs | 101.3 µs | 374.9 µs |
| archacovercos | 0.5+0.125i | 26.0 µs † | 47.9 µs † | 59.2 µs † | 89.3 µs † | 186.8 µs † | 552.8 µs † |
| archacoversin | 0.5+0.125i | 25.5 µs † | 47.7 µs † | 57.9 µs † | 84.4 µs † | 189.2 µs † | 671.2 µs † |
| archavercos | 0.5+0.125i | 28.0 µs † | 57.3 µs † | 61.6 µs † | 102.8 µs † | 195.3 µs † | 557.3 µs † |
| archaversin | 0.5+0.125i | 26.7 µs † | 68.7 µs † | 63.1 µs † | 85.9 µs † | 196.0 µs † | 592.5 µs † |
| arcvercos | 0.5+0.125i | 12.6 µs | 20.5 µs | 24.9 µs | 44.3 µs | 112.0 µs | 368.4 µs |
| arcversin | 0.5+0.125i | 11.1 µs | 23.6 µs | 24.3 µs | 40.2 µs | 108.0 µs | 378.3 µs |
| arg | 0.7+0.125i | 3.7 µs | 10.9 µs | 11.2 µs | 18.8 µs | 88.4 µs | 286.0 µs |
| asec | 2.345+0.125i | 27.9 µs | 49.5 µs | 61.4 µs | 105.6 µs | 804.2 µs † | 1.235 ms |
| asech | 0.7+0.125i | 11.5 µs | 21.6 µs | 27.6 µs | 40.2 µs | 251.8 µs † | 388.6 µs |
| asin | 0.7+0.125i | 10.5 µs | 22.8 µs | 25.8 µs | 41.5 µs | 390.4 µs † | 389.3 µs |
| asinh | 0.7+0.125i | 18.1 µs | 22.8 µs | 32.8 µs | 51.3 µs | 552.0 µs † | 391.9 µs |
| atan | 0.7+0.125i | 10.5 µs | 14.4 µs | 26.1 µs | 34.9 µs | 139.8 µs | 409.5 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 33.8 µs | 48.3 µs | 67.2 µs | 110.5 µs | 277.5 µs | 766.0 µs |
| atanh | 0.7+0.125i | 8.4 µs | 16.4 µs | 23.3 µs | 37.7 µs | 101.7 µs | 358.5 µs |
| bessel_I | 2, 0.7+0.125i | 58.1 µs | 98.2 µs | 189.9 µs | 202.1 µs | 833.6 µs | 3.377 ms |
| bessel_J | 2, 0.7+0.125i | 57.3 µs | 101.6 µs | 186.8 µs | 213.6 µs | 859.2 µs | 3.522 ms |
| bessel_K | 2, 0.7+0.125i | 154.7 µs | 299.9 µs | 552.4 µs | 942.9 µs | 2.441 ms | 10.073 ms |
| bessel_Y | 2, 0.7+0.125i | 148.7 µs | 311.6 µs | 550.7 µs | 1.091 ms | 3.253 ms | 10.628 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 364.8 µs | 678.3 µs | 1.431 ms | 4.428 ms † | 6.621 ms | 26.562 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 422.7 µs | 786.8 µs | 1.532 ms | 2.192 ms | 5.532 ms | 16.892 ms |
| binomial | 5+0.125i, 2+0.125i | 55.8 µs | 60.4 µs | 75.7 µs | 93.9 µs | 103.9 µs | 135.7 µs |
| ceil | 0.7+0.125i | 61.9 ns | 72.8 ns | 60.2 ns | 63.0 ns | 67.3 ns | 57.5 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.2 µs | 2.6 µs | 2.7 µs | 2.6 µs | 4.3 µs | 6.7 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.1 µs | 2.3 µs | 3.0 µs | 2.8 µs | 4.4 µs | 6.6 µs |
| circ | 0.7 | 104.6 ns | 120.3 ns | 132.0 ns | 131.0 ns | 151.1 ns | 118.9 ns |
| clausen | 3, 0.7+0.125i | 68.5 µs | 147.2 µs | 325.4 µs | 548.8 µs | 3.979 ms | 8.186 ms |
| clausen2 | 0.7+0.125i | 60.9 µs | 117.6 µs | 215.5 µs | 346.9 µs | 1.519 ms | 6.080 ms |
| clausen2inv | 0.5+0.125i | 325.0 µs | 576.7 µs | 1.083 ms | 1.107 ms | 3.709 ms | 14.843 ms |
| conj | 0.7+0.125i | 50.4 ns | 58.2 ns | 59.9 ns | 58.2 ns | 71.6 ns | 84.2 ns |
| cos | 0.7+0.125i | 5.2 µs | 9.4 µs | 15.4 µs | 21.2 µs | 68.3 µs | 188.1 µs |
| cosec | 0.7+0.125i | 6.2 µs | 10.7 µs | 17.0 µs | 22.4 µs | 74.8 µs | 204.8 µs |
| cosech | 0.7+0.125i | 8.1 µs | 11.0 µs | 17.2 µs | 27.6 µs | 70.5 µs | 204.3 µs |
| cosh | 0.7+0.125i | 5.4 µs | 9.7 µs | 15.3 µs | 20.9 µs | 67.0 µs | 183.8 µs |
| cot | 0.7+0.125i | 6.9 µs | 13.4 µs | 19.3 µs | 26.5 µs | 80.5 µs | 214.1 µs |
| coth | 0.7+0.125i | 7.2 µs | 13.0 µs | 20.5 µs | 25.1 µs | 80.4 µs | 228.7 µs |
| covercos | 0.7+0.125i | 5.9 µs | 9.5 µs | 15.9 µs | 22.7 µs | 65.1 µs | 184.3 µs |
| coversin | 0.7+0.125i | 5.0 µs | 10.2 µs | 15.9 µs | 21.7 µs | 66.0 µs | 182.9 µs |
| cubrt | 0.7+0.125i | 30.8 µs | 61.0 µs | 98.7 µs | 143.8 µs | 428.0 µs | 1.296 ms |
| digamma | 2.345+0.125i | 120.1 µs | 329.4 µs | 674.4 µs | 608.1 µs | 2.087 ms | 8.398 ms |
| digammainv | 1+0.125i | 5.538 ms | 7.657 ms | 9.183 ms | 10.702 ms | 20.889 ms | 68.904 ms |
| dilog | 0.7+0.125i | 53.6 µs | 86.7 µs | 183.5 µs | 305.8 µs | 1.149 ms | 4.524 ms |
| diloginv | 0.5+0.125i | 3.640 ms | 4.259 ms | 6.028 ms | 6.129 ms | 14.942 ms | 37.429 ms |
| div | 0.7+0.125i, 0.7+0.125i | 695.3 ns | 795.6 ns | 1.0 µs | 1.2 µs | 5.4 µs † | 15.0 µs † |
| erf | 0.7+0.125i | 39.7 µs | 76.4 µs | 184.8 µs | 251.9 µs | 1.152 ms | 5.036 ms |
| erfc | 0.7+0.125i | 40.6 µs | 77.6 µs | 178.9 µs | 230.0 µs | 1.263 ms | 4.698 ms |
| erfcinv | 0.5+0.125i | 153.7 µs | 354.6 µs | 597.0 µs | 822.7 µs | 2.853 ms | 11.464 ms |
| erfinv | 0.5+0.125i | 155.8 µs | 338.8 µs | 666.1 µs | 781.1 µs | 3.097 ms | 10.964 ms |
| exp | 1.23456789+0.125i | 6.3 µs | 9.8 µs | 16.4 µs | 24.0 µs | 72.4 µs | 148.0 µs |
| exp10 | 0.7+0.125i | 16.0 µs | 44.6 µs † | 44.4 µs | 75.1 µs | 169.0 µs | 573.0 µs |
| exp2 | 0.7+0.125i | 15.5 µs | 32.3 µs | 41.1 µs | 73.2 µs | 172.3 µs | 564.6 µs |
| expm1 | 0.7+0.125i | 6.9 µs | 11.8 µs | 16.3 µs | 25.5 µs | 60.8 µs | 158.3 µs |
| factorialinv | 2+0.125i | 2.080 ms | 2.935 ms | 3.597 ms | 6.567 ms | 20.013 ms | 78.987 ms |
| floor | 0.7+0.125i | 59.1 ns | 63.0 ns | 53.7 ns | 61.2 ns | 60.0 ns | 61.5 ns |
| gamma | 2.345+0.125i | 140.4 µs | 266.8 µs | 382.3 µs | 711.6 µs | 2.222 ms | 9.403 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 336.5 µs | 659.9 µs | 1.011 ms | 2.096 ms | 5.828 ms | 26.843 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 343.5 µs | 638.1 µs | 1.017 ms | 1.758 ms | 5.833 ms | 27.700 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 164.4 µs | 360.0 µs | 543.7 µs | 956.3 µs | 3.552 ms | 31.567 ms † |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 344.0 µs | 754.4 µs | 1.051 ms | 4.943 ms † | 5.719 ms | 23.329 ms |
| gammainv | 9.5+0.125i | 1.927 ms | 3.849 ms | 3.655 ms | 8.306 ms † | 18.673 ms | 78.618 ms † |
| gammainv_m1 | 2+0.125i | 2.002 ms | 4.282 ms | 3.958 ms | 6.809 ms | 19.915 ms | 80.245 ms |
| hacovercos | 0.7+0.125i | 6.0 µs | 11.2 µs | 14.9 µs | 25.1 µs | 62.4 µs | 180.5 µs |
| hacoversin | 0.7+0.125i | 5.4 µs | 9.7 µs | 15.4 µs | 24.1 µs | 63.7 µs | 181.4 µs |
| harmonic_poly | 2, 0.7+0.125i | 5.9 µs | 6.6 µs | 7.2 µs | 8.3 µs | 8.9 µs | 14.0 µs |
| havercos | 0.7+0.125i | 5.4 µs | 9.5 µs | 16.5 µs | 24.4 µs | 61.5 µs | 184.2 µs |
| haversin | 0.7+0.125i | 4.9 µs | 9.8 µs | 15.7 µs | 24.8 µs | 64.1 µs | 181.3 µs |
| hermite_Hn | 2, 0.7+0.125i | 2.1 µs | 2.7 µs | 2.2 µs | 3.0 µs | 4.2 µs | 6.8 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 54.8 µs | 112.7 µs | 149.1 µs | 257.1 µs | 927.4 µs | 3.216 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 1.2 µs | 1.9 µs | 1.6 µs | 2.0 µs | 3.8 µs | 6.7 µs |
| imag_part | 0.7+0.125i | 64.8 ns | 69.7 ns | 63.3 ns | 69.8 ns | 69.7 ns | 64.3 ns |
| inv | 0.7+0.125i | 837.3 ns | 1.1 µs | 1.3 µs | 1.9 µs | 3.9 µs | 9.1 µs |
| invE1 | 0.25+0.125i | 522.2 µs | 1.261 ms | 1.886 ms | 4.024 ms | 17.170 ms | 81.456 ms |
| invEi | 1+0.125i | 383.7 µs | 942.0 µs | 1.392 ms | 2.822 ms | 13.896 ms | 66.291 ms |
| invLi | 1+0.125i | 425.6 µs | 998.0 µs | 1.552 ms | 3.065 ms | 13.157 ms | 67.725 ms |
| invsinc | 0.5+0.125i | 2.870 ms | 4.367 ms | 6.455 ms | 9.562 ms | 23.381 ms | 96.104 ms |
| invzetah_a | 1+0.125i, 2 | 18.231 ms | 26.112 ms | 33.272 ms | 41.612 ms | 85.160 ms | 242.670 ms |
| invzetah_s | 1+0.125i, 1.5 | 84.232 ms | 119.553 ms | 199.971 ms | 277.073 ms | 920.195 ms | timeout |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 190.8 µs | 367.9 µs | 435.0 µs | 733.8 µs | 2.135 ms | 7.221 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 13.0 µs | 9.2 µs | 9.5 µs | 10.2 µs | 10.9 µs | 11.3 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 397.5 µs | 1.130 ms † | 1.592 ms † | 2.671 ms | 8.751 ms † | 30.803 ms † |
| lambert_S (unit-circle base) | 0.001 | 11.871 ms † | 29.809 ms † | 56.379 ms † | 78.336 ms † | 230.154 ms † | 673.397 ms † |
| lambert_W0 | 0.7+0.125i | 42.9 µs | 98.1 µs | 103.4 µs | 199.4 µs | 505.5 µs | 1.196 ms |
| lambert_Wm1 | -0.2+0.125i | 43.6 µs | 108.3 µs | 105.6 µs | 237.8 µs | 534.4 µs | 1.414 ms |
| lambert_Wn | 1, 0.7+0.125i | 68.7 µs | 112.3 µs | 109.7 µs | 250.2 µs | 547.1 µs | 1.834 ms |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 3.808 ms | 5.615 ms | 9.232 ms | 17.288 ms | 63.781 ms | 279.982 ms |
| ldexp | 1.23456789+0.125i, 3 | 607.6 ns | 552.7 ns | 601.4 ns | 563.5 ns | 780.6 ns | 722.8 ns |
| legendre_chi | 2, 0.7+0.125i | 554.7 µs † | 541.0 µs † | 827.0 µs † | 1.387 ms † | 5.710 ms † | 24.102 ms † |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 203.5 µs | 2.0 µs | 2.0 µs | 2.1 µs | 2.2 µs | 2.6 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 55.3 µs | 47.4 µs | 45.3 µs | 47.3 µs | 50.3 µs | 41.9 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 172.8 µs | 245.2 µs † | 333.3 µs † | 590.9 µs † | 3.650 ms † | 2.1 µs |
| lg | 2.345678+0.125i | 12.5 µs | 16.4 µs | 24.5 µs | 42.1 µs | 114.1 µs | 355.1 µs |
| lgamma | 2.345+0.125i | 172.3 µs | 292.9 µs | 394.3 µs | 653.5 µs | 2.678 ms | 9.219 ms |
| lgammainv | 1+0.125i | 2.198 ms | 3.058 ms | 4.090 ms | 6.408 ms | 25.535 ms | 81.662 ms |
| lgammainv_m1 | 1+0.125i | 2.131 ms | 2.769 ms | 3.450 ms | 6.973 ms | 19.664 ms | 84.561 ms |
| ln | 2.345678+0.125i | 11.3 µs | 14.3 µs | 23.7 µs | 37.3 µs | 124.6 µs | 356.1 µs |
| log | 2.345678+0.125i | 10.6 µs | 14.6 µs | 31.3 µs | 32.2 µs | 115.9 µs | 358.4 µs |
| log10 | 2.345678+0.125i | 38.5 µs † | 12.4 µs | 24.7 µs | 46.2 µs | 117.9 µs | 381.9 µs |
| log1p | 0.7+0.125i | 11.6 µs | 20.1 µs | 31.2 µs | 54.7 µs | 120.8 µs | 349.7 µs |
| log2 | 2.345678+0.125i | 8.9 µs | 16.1 µs | 24.5 µs | 37.6 µs | 117.1 µs | 363.0 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 374.0 µs | 712.8 µs | 1.069 ms | 1.549 ms | 5.849 ms | 22.918 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 433.6 µs | 791.7 µs | 1.377 ms | 1.528 ms | 5.348 ms | 16.615 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 227.2 µs | 548.9 µs | 1.353 ms | 1.800 ms † | 7.069 ms † | 26.369 ms † |
| mul | 0.7+0.125i, 0.7+0.125i | 331.4 ns | 410.5 ns | 497.6 ns | 655.4 ns | 1.3 µs | 2.7 µs |
| mul_long | 17+0.125i, 3 | 648.1 ns | 633.8 ns | 502.7 ns | 462.0 ns | 468.0 ns | 503.5 ns |
| mul_pow10 | 1.23456789+0.125i, 3 | 273.8 ns | 318.1 ns | 254.7 ns | 276.2 ns | 325.3 ns | 358.6 ns |
| neg | 0.7+0.125i | 67.7 ns | 58.3 ns | 52.6 ns | 59.0 ns | 65.2 ns | 69.9 ns |
| normal_cdf | 0.7+0.125i | 34.7 µs | 75.7 µs | 166.6 µs | 297.2 µs | 1.067 ms | 4.758 ms |
| normal_logpdf | 0.7+0.125i | 845.6 ns | 961.4 ns | 1.0 µs | 1.3 µs | 2.0 µs | 3.9 µs |
| normal_logpdfinv | -2+0.125i | 1.5 µs | 2.1 µs | 2.2 µs | 3.2 µs | 6.2 µs | 19.3 µs |
| normal_pdf | 0.7+0.125i | 7.4 µs | 12.2 µs | 18.1 µs | 36.3 µs | 88.5 µs | 380.6 µs |
| normal_pdfinv | 0.125+0.125i | 2.8 µs | 4.0 µs | 3.9 µs | 4.9 µs | 8.6 µs | 22.6 µs |
| polygamma | 3, 2.345+0.125i | 241.9 µs | 404.3 µs | 719.0 µs | 968.0 µs | 4.961 ms | 22.406 ms |
| polylog | 2, 0.7+0.125i | 155.0 µs † | 118.8 µs | 163.1 µs | 300.6 µs | 1.159 ms | 4.783 ms |
| polylog1 | 0.7+0.125i | 10.0 µs | 16.9 µs | 24.5 µs | 41.9 µs | 111.5 µs | 408.3 µs |
| polylog1inv | 0.5+0.125i | 5.8 µs | 10.1 µs | 13.4 µs | 19.8 µs | 25.0 µs | 66.6 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 27.3 µs | 31.5 µs | 52.6 µs | 86.3 µs | 196.6 µs | 710.4 µs |
| pow10 | 3 | 76.8 ns | 80.4 ns | 87.2 ns | 78.5 ns | 76.1 ns | 82.6 ns |
| pow_int | 1.23456789+0.125i, 3 | 1.1 µs | 1.2 µs | 1.8 µs | 2.1 µs | 3.9 µs | 10.0 µs |
| pow_integer | 1.23456789+0.125i, 3 | 965.0 ns | 1.3 µs | 1.5 µs | 2.0 µs | 4.1 µs | 9.4 µs |
| productlog | 0.7+0.125i | 44.8 µs | 85.9 µs | 99.8 µs | 202.1 µs | 455.7 µs | 1.211 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 3.042 ms | 6.542 ms | 11.336 ms | 21.600 ms | 78.062 ms | 397.626 ms |
| real_part | 0.7+0.125i | 64.6 ns | 72.1 ns | 66.6 ns | 79.6 ns | 85.0 ns | 87.8 ns |
| rect | 0.7 | 112.1 ns | 112.0 ns | 126.4 ns | 109.3 ns | 134.9 ns | 123.7 ns |
| root | 1.2345+0.125i, 3 | 57.9 µs | 67.3 µs | 114.4 µs | 160.7 µs | 623.2 µs | 1.279 ms |
| round | 0.7+0.125i | 489.9 ns | 65.1 ns | 59.5 ns | 61.0 ns | 69.6 ns | 59.0 ns |
| roundn | 1.23456789+0.125i, 3 | 511.1 ns | 546.8 ns | 531.1 ns | 563.0 ns | 735.0 ns | 952.2 ns |
| rounds | 1.23456789+0.125i, 3 | 1.5 µs | 1.3 µs | 1.1 µs | 1.3 µs | 1.5 µs | 1.6 µs |
| sec | 0.7+0.125i | 6.3 µs | 12.0 µs | 15.9 µs | 22.5 µs | 71.9 µs | 201.3 µs |
| sech | 0.7+0.125i | 8.2 µs | 12.0 µs | 15.2 µs | 23.1 µs | 69.8 µs | 204.2 µs |
| sgn | 0.7 | 98.3 ns | 68.8 ns | 71.7 ns | 69.6 ns | 90.8 ns | 73.8 ns |
| sin | 0.567+0.125i | 6.1 µs | 10.0 µs | 13.8 µs | 21.2 µs | 67.4 µs | 190.6 µs |
| sinc | 0.7+0.125i | 10.1 µs | 15.6 µs | 23.1 µs | 37.8 µs | 112.3 µs | 349.2 µs |
| sincos | 0.7+0.125i | 4.8 µs | 10.0 µs | 14.3 µs | 24.1 µs | 69.6 µs | 181.4 µs |
| sinh | 0.7+0.125i | 4.4 µs | 10.1 µs | 25.3 µs † | 24.8 µs | 68.2 µs | 188.7 µs |
| sinhcosh | 0.7+0.125i | 6.5 µs | 10.1 µs | 14.7 µs | 21.1 µs | 71.5 µs | 188.3 µs |
| sqr | 0.7+0.125i | 351.5 ns | 401.4 ns | 384.5 ns | 519.7 ns | 1.1 µs | 2.9 µs |
| sqrt | 1.23456789+0.125i | 1.1 µs | 5.4 µs † | 2.0 µs | 2.7 µs | 5.5 µs | 13.6 µs |
| step | 0.7 | 124.6 ns | 137.3 ns | 102.1 ns | 95.4 ns | 104.3 ns | 112.3 ns |
| struve_H | 2, 0.7+0.125i | 86.9 µs † | 156.0 µs | 226.9 µs | 294.3 µs | 953.7 µs | 3.944 ms |
| struve_L | 2, 0.7+0.125i | 91.5 µs † | 196.1 µs | 208.5 µs | 291.9 µs | 920.9 µs | 3.890 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 80.0 ns | 115.7 ns | 86.0 ns | 87.1 ns | 84.0 ns | 102.0 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 464.2 ns | 491.3 ns | 659.2 ns | 838.3 ns | 1.5 µs | 3.7 µs |
| tan | 0.7+0.125i | 6.3 µs | 10.1 µs | 15.9 µs | 24.0 µs | 75.8 µs | 192.8 µs |
| tanh | 0.7+0.125i | 6.5 µs | 10.3 µs | 16.3 µs | 24.1 µs | 78.8 µs | 196.4 µs |
| tetragamma | 2.345+0.125i | 160.9 µs | 372.0 µs | 897.5 µs | 1.134 ms | 4.259 ms | 15.605 ms |
| tetragammainv | -1+0.125i | 7.150 ms | 9.750 ms | 10.952 ms | 23.502 ms † | 35.826 ms | 141.832 ms |
| tri | 0.7 | 199.0 ns | 205.1 ns | 214.3 ns | 215.2 ns | 241.7 ns | 282.1 ns |
| trigamma | 2.345+0.125i | 145.4 µs | 336.6 µs | 675.4 µs | 697.7 µs | 2.971 ms | 12.723 ms |
| trigammainv | 1+0.125i | 6.916 ms | 7.477 ms | 9.756 ms | 11.492 ms | 29.452 ms | 80.002 ms |
| vercos | 0.7+0.125i | 5.1 µs | 8.5 µs | 13.9 µs | 22.1 µs | 80.0 µs | 175.9 µs |
| versin | 0.7+0.125i | 5.1 µs | 9.5 µs | 14.3 µs | 24.3 µs | 65.4 µs | 171.5 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 2.790 ms | 7.447 ms † | 14.800 ms † | 33.904 ms † | 181.597 ms † | 1.033 s † |
| zatahp (integer order) | -4, 0.75+0.125i | 1.643 ms | 4.242 ms | 7.890 ms | 16.331 ms † | 74.696 ms † | 483.473 ms † |
| zeta | 2.345+0.125i | 317.2 µs | 469.9 µs | 980.0 µs | 1.918 ms | 7.508 ms | 36.469 ms |
| zeta_pair | 2.345+0.125i | 516.5 µs | 660.0 µs | 1.350 ms | 2.741 ms | 9.562 ms | 45.413 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 2.641 ms | 6.004 ms † | 14.401 ms † | 30.420 ms † | 149.823 ms † | 1.009 s † |
| zetainv | 2+0.125i | 50.693 ms | 60.407 ms | 88.865 ms | 132.982 ms | 401.636 ms | 1.537 s |
| zetainvn | 0, 1 | 6.184 ms | 15.777 ms | 36.273 ms | 61.934 ms | 285.740 ms | 1.277 s |
| zetap | 2.345+0.125i | 536.7 µs | 672.8 µs | 1.375 ms | 2.302 ms | 9.984 ms | 46.936 ms |
| zetapinv | -1+0.125i | 121.765 ms | 143.691 ms | 183.893 ms | 239.014 ms | 692.499 ms | timeout |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 15.9 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 28.5 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 60.9 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 26.6 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 12.1 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 42.8 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 30.8 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 29.8 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 23.3 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 157.9 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 196.3 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 245.8 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 250.2 ns |
| factorial | 5000 | 113.9 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 138.9 µs |
| fibonacci | 10000 | 4.4 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.4 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.3 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 58.6 µs |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 335.5 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.9 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 261.7 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 4.1 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 151.0 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 16.9 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.833 ms |
| partition | 5000 | 19.673 ms † |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 1.8 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 1.8 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 65.5 µs |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.552 ms |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 32.0 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 25.3 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 24.5 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 168.6 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 24.8 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 53.2 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 14.4 ns |

### number / unrestricted fraction

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 22.2 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.5 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.5 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 4.6 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 31.8 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.0 µs |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 26.2 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.8 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.6 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 271.5 ns |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 2.8 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.1 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 390 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue tables above retain run 390. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 5.2 µs | 16.2 µs | 0.321× | 397 | 101/101 | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 12.6 ns | 34.7 ns | 0.364× | 397 | 101/101 | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 1.4 µs † | 3.8 µs | 0.362× † | 397 | 101/101 | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 887.9 ns † | 1.7 µs | 0.526× † | 397 | 101/101 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 27.5 ns | 33.9 ns | 0.811× | 397 | 101/101 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 45.4 ns | 136.1 ns | 0.334× | 397 | 101/101 | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 1.6 µs † | 3.6 µs | 0.438× † | 397 | 101/101 | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 926.5 ns † | 1.6 µs | 0.589× † | 397 | 101/101 | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 1.3 µs † | 3.1 µs | 0.413× † | 397 | 101/101 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 1.3 µs † | 1.3 µs | 0.957× † | 397 | 101/101 | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 877.4 ns † | 1.7 µs | 0.520× † | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 1.6 µs | 2.5 µs | 0.646× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 8.7 µs | 9.3 µs | 0.934× | 397 | 101/101 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 26.8 µs † | 87.8 µs | 0.306× † | 397 | 101/101 | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 29.0 ns | 47.8 ns | 0.606× | 397 | 101/101 | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 6.3 ns | 34.9 ns | 0.180× | 397 | 101/101 | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 523.2 ns | 825.2 ns | 0.634× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 622.4 ns † | 1.5 µs | 0.418× † | 397 | 101/101 | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 577.9 ns | 1.3 µs | 0.444× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 630.8 ns | 1.1 µs | 0.570× | 397 | 101/101 | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 814.7 ns † | 1.5 µs | 0.536× † | 397 | 101/101 | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 896.8 ns † | 1.4 µs | 0.623× † | 397 | 101/101 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 293.6 ns | 506.3 ns | 0.580× | 397 | 101/101 | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 2.4 µs | 22.2 µs | 0.110× | 397 | 101/101 | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 3.3 µs | 15.1 µs | 0.221× | 397 | 101/101 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 28.7 ns | 46.7 ns | 0.614× | 397 | 101/101 | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 234.1 ns | 4.1 µs | 0.056× | 397 | 101/101 | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 235.1 ns | 5.3 µs | 0.044× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 734.1 ns † | 1.0 µs | 0.707× † | 398 | 101/101 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 983.9 ns | 3.2 µs | 0.312× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 888.3 ns | 1.6 µs | 0.568× | 397 | 101/101 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 191.8 ns | 1.1 µs | 0.177× | 398 | 101/101 | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 29.1 ns | 35.1 ns | 0.829× | 397 | 101/101 | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 3.2 µs † | 9.3 µs | 0.342× † | 397 | 101/101 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 166.3 ns | 280.7 ns | 0.592× | 397 | 101/101 | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 20.9 ns | 104.9 ns | 0.199× | 400 | 101/101 | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 1.1 µs † | 3.0 µs | 0.377× † | 397 | 101/101 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 2.0 µs † | 8.6 µs | 0.232× † | 397 | 101/101 | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 597.7 ns | 1.4 µs | 0.423× | 397 | 101/101 | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 574.5 ns | 1.4 µs | 0.399× | 397 | 101/101 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 1.1 µs † | 3.0 µs | 0.368× † | 397 | 101/101 | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 1.2 µs | 1.5 µs | 0.786× | 397 | 101/101 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 1.1 µs | 1.6 µs | 0.670× | 397 | 101/101 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 30.3 ns | 45.7 ns | 0.663× | 397 | 101/101 | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 12.2 ns | 33.2 ns | 0.369× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 401.1 ns | 2.6 µs | 0.154× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 113.0 ns | 292.6 ns | 0.386× | 406 | 101/101 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 136.9 ns | 291.2 ns | 0.470× | 407 | 101/101 | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 30.7 ns | 44.4 ns | 0.693× | 397 | 101/101 | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 588.0 ns | 999.6 ns | 0.588× | 397 | 101/101 | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 570.9 ns † | 1.4 µs | 0.419× † | 397 | 101/101 | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 408.8 ns | 1.0 µs | 0.394× | 397 | 101/101 | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 407.3 ns | 1.2 µs | 0.351× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 22.5 ns | 51.8 ns | 0.435× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 18.9 ns | 47.4 ns | 0.399× | 401 | 101/101 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 16.9 ns | 35.6 ns | 0.475× | 397 | 101/101 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 49.6 ns | 97.3 ns | 0.510× | 397 | 101/101 | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 787.0 ns | 1.4 µs | 0.574× | 397 | 101/101 | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 714.3 ns † | 1.4 µs | 0.517× † | 397 | 101/101 | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 39.2 µs | 70.0 µs | 0.560× | 405 | 7/7 | MPFR 4.2.2; direct |

### qfloat (106 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 106 bits | 3.3 µs | 25.1 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| abs | 0.7 | 106 bits | 2.8 ns | 32.0 ns | 0.087× | 397 | 101/101 | MPFR 4.2.2; direct |
| acos | 0.7 | 106 bits | 661.0 ns | 6.8 µs | 0.097× | 397 | 101/101 | MPFR 4.2.2; direct |
| acosh | 2.345 | 106 bits | 706.1 ns | 3.6 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| add | 0.7, 0.7 | 106 bits | 7.8 ns | 51.1 ns | 0.153× | 397 | 101/101 | MPFR 4.2.2; direct |
| asin | 0.7 | 106 bits | 589.1 ns | 7.7 µs | 0.076× | 397 | 101/101 | MPFR 4.2.2; direct |
| asinh | 0.7 | 106 bits | 841.5 ns | 3.3 µs | 0.253× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan | 0.7 | 106 bits | 465.9 ns | 4.1 µs | 0.114× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 106 bits | 515.3 ns | 5.7 µs | 0.090× | 397 | 101/101 | MPFR 4.2.2; direct |
| atanh | 0.7 | 106 bits | 552.4 ns | 3.2 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_J | 2, 0.7 | 106 bits | 1.4 µs | 7.2 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_Y | 2, 0.7 | 106 bits | 15.1 µs | 15.1 µs | 0.999× | 397 | 101/101 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 106 bits | 5.3 µs | 129.7 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| cos | 0.7 | 106 bits | 507.0 ns | 1.2 µs | 0.438× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosec | 0.7 | 106 bits | 548.3 ns | 1.8 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| cosech | 0.7 | 106 bits | 771.8 ns | 1.8 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| cosh | 0.7 | 106 bits | 722.0 ns | 1.6 µs | 0.454× | 397 | 101/101 | MPFR 4.2.2; direct |
| cot | 0.7 | 106 bits | 1.0 µs | 2.3 µs | 0.444× | 397 | 101/101 | MPFR 4.2.2; direct |
| coth | 0.7 | 106 bits | 823.9 ns | 1.9 µs | 0.431× | 397 | 101/101 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 106 bits | 1.2 µs | 652.2 ns | 1.783× | 397 | 101/101 | MPFR 4.2.2; direct |
| digamma | 2.345 | 106 bits | 2.8 µs | 40.5 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| dilog | 0.7 | 106 bits | 6.5 µs | 25.7 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| div | 0.7, 0.7 | 106 bits | 15.6 ns | 72.0 ns | 0.217× | 397 | 101/101 | MPFR 4.2.2; direct |
| erf | 0.7 | 106 bits | 1.4 µs | 6.9 µs | 0.196× | 397 | 101/101 | MPFR 4.2.2; direct |
| erfc | 0.7 | 106 bits | 1.4 µs | 7.9 µs | 0.175× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 106 bits | 693.2 ns | 1.6 µs | 0.445× | 398 | 101/101 | MPFR 4.2.2; direct |
| floor | 0.7 | 106 bits | 18.0 ns | 32.7 ns | 0.550× | 397 | 101/101 | MPFR 4.2.2; direct |
| gamma | 2.345 | 106 bits | 1.7 µs | 15.7 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| hypot | 0.7, 1.2 | 106 bits | 146.2 ns | 321.3 ns | 0.455× | 397 | 101/101 | MPFR 4.2.2; direct |
| lg | 2.345678 | 106 bits | 518.2 ns | 15.3 µs | 0.034× | 397 | 101/101 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 106 bits | 3.4 µs | 15.9 µs | 0.212× | 397 | 101/101 | MPFR 4.2.2; direct |
| ln | 2.345678 | 106 bits | 491.9 ns | 3.1 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| log | 2.345678 | 106 bits | 490.0 ns | 3.0 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| log10 | 2.345678 | 106 bits | 529.2 ns | 14.7 µs | 0.036× | 397 | 101/101 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 106 bits | 7.9 ns | 53.8 ns | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| neg | 0.7 | 106 bits | 2.5 ns | 32.3 ns | 0.078× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 106 bits | 1.5 µs | 4.8 µs | 0.306× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 106 bits | 29.3 ns | 250.9 ns | 0.117× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 106 bits | 34.8 ns | 241.5 ns | 0.144× | 397 | 101/101 | MPFR 4.2.2; direct |
| round | 0.7 | 106 bits | 45.3 ns | 45.9 ns | 0.987× | 397 | 101/101 | MPFR 4.2.2; direct |
| sec | 0.7 | 106 bits | 499.1 ns | 1.3 µs | 0.372× | 397 | 101/101 | MPFR 4.2.2; direct |
| sech | 0.7 | 106 bits | 745.3 ns | 1.7 µs | 0.427× | 397 | 101/101 | MPFR 4.2.2; direct |
| sin | 0.567 | 106 bits | 500.0 ns | 1.4 µs | 0.356× | 397 | 101/101 | MPFR 4.2.2; direct |
| sinh | 0.7 | 106 bits | 704.1 ns | 1.5 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| sqr | 0.7 | 106 bits | 6.3 ns | 49.9 ns | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| sqrt | 1.23456789 | 106 bits | 50.9 ns | 66.9 ns | 0.762× | 401 | 101/101 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 106 bits | 8.1 ns | 33.7 ns | 0.241× | 397 | 101/101 | MPFR 4.2.2; direct |
| tan | 0.7 | 106 bits | 1.0 µs | 1.8 µs | 0.577× | 397 | 101/101 | MPFR 4.2.2; direct |
| tanh | 0.7 | 106 bits | 755.3 ns | 1.6 µs | — | 397 | 101/101 | MPFR 4.2.2; direct; accuracy mismatch |
| zeta | 2.345 | 106 bits | 63.0 µs | 182.9 µs | 0.344× | 405 | 7/7 | MPFR 4.2.2; direct |

### qcomplex (106 bits) compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 106 bits | 1.8 µs | 27.4 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| acosh | 2.345+0.125i | 106 bits | 2.0 µs | 55.0 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| add | 0.7+0.125i, 0.7+0.125i | 106 bits | 17.6 ns | 84.3 ns | 0.209× | 397 | 101/101 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 106 bits | 1.5 µs | 26.2 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| asinh | 0.7+0.125i | 106 bits | 1.6 µs | 25.0 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| atan | 0.7+0.125i | 106 bits | 2.3 µs | 19.4 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| atanh | 0.7+0.125i | 106 bits | 1.3 µs | 18.2 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| conj | 0.7+0.125i | 106 bits | 4.4 ns | 68.5 ns | 0.064× | 397 | 101/101 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 106 bits | 1.7 µs | 13.3 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| cosh | 0.7+0.125i | 106 bits | 1.7 µs | 4.5 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| div | 0.7+0.125i, 0.7+0.125i | 106 bits | 166.6 ns | 5.0 µs | 0.033× | 397 | 101/101 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 106 bits | 1.9 µs | 6.1 µs | — | 398 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 106 bits | 79.1 ns | 1.2 µs | — | 400 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| lg | 2.345678+0.125i | 106 bits | 1.1 µs | 12.7 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| ln | 2.345678+0.125i | 106 bits | 1.1 µs | 8.8 µs | 0.124× | 397 | 101/101 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 106 bits | 1.1 µs | 8.5 µs | 0.130× | 397 | 101/101 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 106 bits | 1.2 µs | 12.5 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| mul | 0.7+0.125i, 0.7+0.125i | 106 bits | 48.3 ns | 306.6 ns | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| neg | 0.7+0.125i | 106 bits | 7.0 ns | 71.8 ns | 0.097× | 397 | 101/101 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 106 bits | 2.8 µs | 17.8 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| pow_integer | 1.23456789+0.125i, 3 | 106 bits | 118.8 ns | 1.1 µs | 0.104× | 397 | 101/101 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 106 bits | 1.8 µs | 9.0 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| sinh | 0.7+0.125i | 106 bits | 1.8 µs | 5.1 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| sqr | 0.7+0.125i | 106 bits | 54.8 ns | 393.7 ns | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |
| sqrt | 1.23456789+0.125i | 106 bits | 403.1 ns | 636.9 ns | 0.633× | 401 | 101/101 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 106 bits | 17.4 ns | 81.1 ns | 0.214× | 397 | 101/101 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 106 bits | 1.9 µs | 21.0 µs | 0.091× | 397 | 101/101 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 106 bits | 1.9 µs | 26.8 µs | — | 397 | 101/101 | MPC 1.3.1; direct; accuracy mismatch |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 15.0 µs | 46.3 µs | 0.324× | 397 | 101/101 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 33.5 µs | 83.5 µs | 0.401× | 397 | 101/101 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 59.9 µs | 116.2 µs | 0.516× | 397 | 101/101 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 117.6 µs | 185.7 µs | 0.634× | 397 | 101/101 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 410.0 µs | 528.4 µs | 0.776× | 397 | 101/101 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.010 ms | 2.260 ms | 0.890× | 397 | 101/101 | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 14.6 ns | 35.6 ns | 0.410× | 397 | 101/101 | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 15.7 ns | 35.6 ns | 0.439× | 397 | 101/101 | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 14.7 ns | 34.4 ns | 0.428× | 397 | 101/101 | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 16.9 ns | 37.3 ns | 0.452× | 397 | 101/101 | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 19.1 ns | 43.7 ns | 0.437× | 397 | 101/101 | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 32.8 ns | 139.6 ns | 0.235× | 397 | 101/101 | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 6.9 µs | 18.5 µs | 0.374× | 397 | 101/101 | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 11.4 µs | 25.7 µs | 0.444× | 397 | 101/101 | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 14.2 µs | 34.9 µs | 0.409× | 397 | 101/101 | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 22.1 µs | 55.8 µs | 0.396× | 397 | 101/101 | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 67.5 µs | 115.2 µs | 0.586× | 397 | 101/101 | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 219.0 µs | 395.6 µs | 0.554× | 397 | 101/101 | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 3.3 µs | 6.1 µs | 0.543× | 397 | 101/101 | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 5.4 µs | 9.2 µs | 0.593× | 397 | 101/101 | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 9.0 µs | 13.5 µs | 0.664× | 397 | 101/101 | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 14.9 µs | 21.2 µs | 0.702× | 397 | 101/101 | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 35.9 µs | 42.8 µs | 0.840× | 397 | 101/101 | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 124.6 µs | 133.1 µs | 0.936× | 397 | 101/101 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 29.4 ns | 61.7 ns | 0.475× | 397 | 101/101 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 27.4 ns | 61.3 ns | 0.448× | 397 | 101/101 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 29.3 ns | 65.9 ns | 0.445× | 397 | 101/101 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 33.3 ns | 76.0 ns | 0.438× | 397 | 101/101 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 38.9 ns | 97.4 ns | 0.400× | 397 | 101/101 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 58.0 ns | 246.1 ns | 0.236× | 397 | 101/101 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 130.3 ns | 171.7 ns | 0.759× | 397 | 101/101 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 174.8 ns | 198.2 ns | 0.882× | 397 | 101/101 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 265.7 ns | 324.9 ns | 0.818× | 397 | 101/101 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 394.8 ns | 425.6 ns | 0.928× | 397 | 101/101 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 696.3 ns | 1.0 µs | 0.682× | 397 | 101/101 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 1.6 µs | 3.4 µs | 0.473× | 397 | 101/101 | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 4.7 µs | 17.1 µs | 0.272× | 397 | 101/101 | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 9.0 µs | 25.8 µs | 0.349× | 397 | 101/101 | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 13.3 µs | 39.1 µs | 0.340× | 397 | 101/101 | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 18.8 µs | 56.9 µs | 0.330× | 397 | 101/101 | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 62.1 µs | 120.0 µs | 0.517× | 397 | 101/101 | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 229.0 µs | 354.6 µs | 0.646× | 397 | 101/101 | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 3.1 µs | 5.9 µs | 0.533× | 397 | 101/101 | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 5.5 µs | 11.8 µs | 0.470× | 397 | 101/101 | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 9.7 µs | 14.3 µs | 0.676× | 397 | 101/101 | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 14.7 µs | 19.1 µs | 0.770× | 397 | 101/101 | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 36.0 µs | 42.9 µs | 0.840× | 397 | 101/101 | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 125.2 µs | 135.3 µs | 0.925× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 3.5 µs | 13.8 µs | 0.255× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 10.1 µs | 23.9 µs | 0.422× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 11.4 µs | 33.2 µs | 0.344× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 17.3 µs | 49.6 µs | 0.349× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 59.2 µs | 110.3 µs | 0.536× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 217.1 µs | 344.4 µs | 0.630× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 5.0 µs | 15.5 µs | 0.325× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 8.9 µs | 25.7 µs | 0.347× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 14.0 µs | 39.0 µs | 0.360× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 18.2 µs | 49.3 µs | 0.370× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 58.7 µs | 112.0 µs | 0.524× | 397 | 101/101 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 223.0 µs | 353.4 µs | 0.631× | 397 | 101/101 | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 3.0 µs | 6.2 µs | 0.495× | 397 | 101/101 | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 5.2 µs | 9.6 µs | 0.546× | 397 | 101/101 | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 9.5 µs | 13.4 µs | 0.708× | 397 | 101/101 | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 13.6 µs | 18.7 µs | 0.731× | 397 | 101/101 | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 33.5 µs | 42.3 µs | 0.791× | 397 | 101/101 | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 124.3 µs | 131.4 µs | 0.946× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 5.2 µs | 7.1 µs | 0.736× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 12.2 µs | 16.1 µs | 0.758× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 21.1 µs | 26.3 µs | 0.801× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 43.7 µs | 46.5 µs | 0.939× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 152.2 µs | 182.0 µs | 0.836× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 814.7 µs | 930.3 µs | 0.876× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 27.6 µs | 33.6 µs | 0.822× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 52.9 µs | 70.4 µs | 0.750× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 82.4 µs | 121.2 µs | 0.680× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 138.8 µs | 263.9 µs | 0.526× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 423.9 µs | 756.9 µs | 0.560× | 397 | 101/101 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 1.807 ms | 3.966 ms | 0.456× | 397 | 101/101 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 97.3 µs | 123.6 µs | 0.787× | 397 | 101/101 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 187.8 µs | 286.7 µs | 0.655× | 397 | 101/101 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 319.2 µs | 494.7 µs | 0.645× | 397 | 101/101 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 659.4 µs | 814.7 µs | 0.809× | 397 | 101/101 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 1.965 ms | 3.111 ms | 0.632× | 397 | 101/101 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 10.134 ms | 16.730 ms | 0.606× | 397 | 101/101 | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 25.4 ns | 47.9 ns | 0.530× | 397 | 101/101 | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 24.6 ns | 46.2 ns | 0.532× | 397 | 101/101 | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 23.2 ns | 51.2 ns | 0.454× | 397 | 101/101 | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 23.8 ns | 48.4 ns | 0.492× | 397 | 101/101 | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 27.5 ns | 92.0 ns | 0.299× | 397 | 101/101 | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 24.8 ns | 155.2 ns | 0.160× | 397 | 101/101 | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 15.1 ns | 35.6 ns | 0.426× | 397 | 101/101 | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 17.1 ns | 33.8 ns | 0.504× | 397 | 101/101 | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 17.9 ns | 36.2 ns | 0.494× | 397 | 101/101 | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 18.8 ns | 37.6 ns | 0.501× | 397 | 101/101 | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 27.7 ns | 49.2 ns | 0.563× | 397 | 101/101 | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 36.2 ns | 150.2 ns | 0.241× | 397 | 101/101 | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 2.0 µs | 2.6 µs | 0.789× | 397 | 101/101 | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 4.0 µs | 4.8 µs | 0.842× | 397 | 101/101 | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 7.0 µs | 8.4 µs | 0.827× | 397 | 101/101 | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 11.8 µs | 14.0 µs | 0.842× | 397 | 101/101 | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 37.8 µs | 42.2 µs | 0.896× | 397 | 101/101 | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 120.8 µs | 155.8 µs | 0.776× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 2.6 µs | 3.6 µs | 0.731× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 5.1 µs | 6.4 µs | 0.795× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 8.6 µs | 11.1 µs | 0.779× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 13.5 µs | 16.5 µs | 0.819× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 39.2 µs | 48.3 µs | 0.811× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 121.9 µs | 165.1 µs | 0.738× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.5 µs | 3.5 µs | 0.715× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 5.1 µs | 6.5 µs | 0.793× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 8.9 µs | 11.7 µs | 0.756× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 13.5 µs | 17.1 µs | 0.790× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 40.0 µs | 53.6 µs | 0.746× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 155.6 µs | 269.8 µs | 0.577× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 2.4 µs | 3.0 µs | 0.802× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 4.1 µs | 6.1 µs | 0.674× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 7.4 µs | 11.5 µs | 0.641× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 11.8 µs | 16.0 µs | 0.740× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 41.3 µs | 52.0 µs | 0.794× | 397 | 101/101 | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 111.8 µs | 179.8 µs | 0.622× | 397 | 101/101 | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 2.9 µs | 4.1 µs | 0.698× | 397 | 101/101 | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 5.1 µs | 7.1 µs | 0.718× | 397 | 101/101 | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 8.8 µs | 11.5 µs | 0.768× | 397 | 101/101 | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 13.7 µs | 18.0 µs | 0.760× | 397 | 101/101 | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 41.3 µs | 50.4 µs | 0.819× | 397 | 101/101 | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 124.8 µs | 178.1 µs | 0.701× | 397 | 101/101 | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 2.7 µs | 3.7 µs | 0.727× | 397 | 101/101 | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 5.0 µs | 6.9 µs | 0.728× | 397 | 101/101 | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 8.5 µs | 12.2 µs | 0.699× | 397 | 101/101 | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 13.4 µs | 17.5 µs | 0.766× | 397 | 101/101 | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 40.8 µs | 54.6 µs | 0.747× | 397 | 101/101 | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 121.8 µs | 188.4 µs | 0.647× | 397 | 101/101 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 722.1 ns | 910.4 ns | 0.793× | 397 | 101/101 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 880.7 ns | 1.2 µs | 0.727× | 397 | 101/101 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 1.3 µs | 1.6 µs | 0.818× | 397 | 101/101 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.5 µs | 1.9 µs | 0.792× | 397 | 101/101 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 3.1 µs | 3.8 µs | 0.820× | 397 | 101/101 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 7.4 µs | 8.5 µs | 0.869× | 397 | 101/101 | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 28.5 µs | 119.3 µs | 0.239× | 397 | 101/101 | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 76.5 µs | 315.7 µs | 0.242× | 397 | 101/101 | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 130.5 µs | 627.4 µs | 0.208× | 397 | 101/101 | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 213.0 µs | 1.074 ms | 0.198× | 397 | 101/101 | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 665.9 µs | 4.406 ms | 0.151× | 397 | 101/101 | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 2.900 ms | 21.083 ms | 0.138× | 397 | 101/101 | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 28.0 µs | 113.4 µs | 0.247× | 397 | 101/101 | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 49.7 µs | 280.2 µs | 0.177× | 397 | 101/101 | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 93.6 µs | 521.1 µs | 0.180× | 397 | 101/101 | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 152.2 µs | 885.2 µs | 0.172× | 397 | 101/101 | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 502.9 µs | 3.856 ms | 0.130× | 397 | 101/101 | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 2.216 ms | 18.787 ms | 0.118× | 397 | 101/101 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 45.8 ns | 326.7 ns | 0.140× | 397 | 101/101 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 54.1 ns | 545.4 ns | 0.099× | 397 | 101/101 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 48.8 ns | 902.0 ns | 0.054× | 397 | 101/101 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 48.7 ns | 1.3 µs | 0.038× | 397 | 101/101 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 52.9 ns | 3.7 µs | 0.014× | 397 | 101/101 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 61.7 ns | 11.6 µs | 0.005× | 397 | 101/101 | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 12.1 µs | 18.6 µs | 0.648× | 397 | 101/101 | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 23.6 µs | 45.8 µs | 0.516× | 397 | 101/101 | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 39.8 µs | 70.6 µs | 0.563× | 397 | 101/101 | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 74.9 µs | 124.4 µs | 0.602× | 397 | 101/101 | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 323.3 µs | 544.2 µs | 0.594× | 397 | 101/101 | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 1.519 ms | 2.312 ms | 0.657× | 397 | 101/101 | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 11.3 µs | 19.7 µs | 0.572× | 397 | 101/101 | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 23.3 µs | 48.1 µs | 0.484× | 397 | 101/101 | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 43.9 µs | 76.3 µs | 0.575× | 397 | 101/101 | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 76.1 µs | 123.8 µs | 0.615× | 397 | 101/101 | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 318.8 µs | 533.7 µs | 0.597× | 397 | 101/101 | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.546 ms | 2.354 ms | 0.657× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.3 µs | 2.9 µs | 0.809× | 398 | 101/101 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 5.3 µs | 6.4 µs | 0.831× | 398 | 101/101 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 8.0 µs | 10.1 µs | 0.789× | 398 | 101/101 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 14.1 µs | 16.0 µs | 0.881× | 398 | 101/101 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 35.2 µs | 55.6 µs | 0.633× | 398 | 101/101 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 96.2 µs | 192.3 µs | 0.500× | 398 | 101/101 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 2.7 µs | 9.4 µs | 0.284× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 5.5 µs | 17.7 µs | 0.308× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 9.0 µs | 23.5 µs | 0.386× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 18.0 µs | 33.0 µs | 0.545× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 37.4 µs | 103.0 µs | 0.363× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 107.9 µs | 330.1 µs | 0.327× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 2.4 µs | 3.6 µs | 0.675× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 5.5 µs | 7.4 µs | 0.745× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 9.3 µs | 12.4 µs | 0.746× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 13.3 µs | 17.8 µs | 0.748× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 37.1 µs | 59.0 µs | 0.629× | 397 | 101/101 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 106.9 µs | 205.8 µs | 0.520× | 397 | 101/101 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 1.8 µs | 3.2 µs | 0.563× | 398 | 101/101 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 5.0 µs | 5.8 µs | 0.869× | 398 | 101/101 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 8.1 µs | 9.8 µs | 0.820× | 398 | 101/101 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 13.5 µs | 16.1 µs | 0.834× | 398 | 101/101 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 40.4 µs | 50.3 µs | 0.803× | 398 | 101/101 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 125.9 µs | 176.3 µs | 0.715× | 398 | 101/101 | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 21.7 ns | 34.2 ns | 0.636× | 397 | 101/101 | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 24.2 ns | 37.6 ns | 0.645× | 397 | 101/101 | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 24.7 ns | 35.0 ns | 0.704× | 397 | 101/101 | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 32.3 ns | 34.1 ns | 0.949× | 397 | 101/101 | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 24.1 ns | 49.7 ns | 0.485× | 397 | 101/101 | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 23.1 ns | 119.9 ns | 0.193× | 397 | 101/101 | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 32.3 µs | 37.1 µs | 0.870× | 397 | 101/101 | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 70.7 µs | 96.3 µs | 0.734× | 397 | 101/101 | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 120.5 µs | 168.2 µs | 0.717× | 397 | 101/101 | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 196.9 µs | 262.4 µs | 0.750× | 397 | 101/101 | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 801.7 µs | 994.9 µs | 0.806× | 397 | 101/101 | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.498 ms | 5.151 ms | 0.679× | 397 | 101/101 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 299.7 ns | 558.7 ns | 0.536× | 397 | 101/101 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 551.8 ns | 836.0 ns | 0.660× | 397 | 101/101 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 768.4 ns | 1.1 µs | 0.727× | 397 | 101/101 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.0 µs | 1.4 µs | 0.753× | 397 | 101/101 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.3 µs | 3.2 µs | 0.736× | 397 | 101/101 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 5.8 µs | 9.0 µs | 0.643× | 397 | 101/101 | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 143.2 ns | 169.0 ns | 0.847× | 400 | 101/101 | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 220.3 ns | 257.3 ns | 0.856× | 400 | 101/101 | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 336.9 ns | 364.7 ns | 0.924× | 400 | 101/101 | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 516.2 ns | 512.5 ns | 1.007× | 400 | 101/101 | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 1.3 µs | 1.3 µs | 0.960× | 400 | 101/101 | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 4.3 µs | 4.4 µs | 0.986× | 400 | 101/101 | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 2.8 µs | 11.6 µs | 0.238× | 397 | 101/101 | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 4.1 µs | 19.1 µs | 0.216× | 397 | 101/101 | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 6.3 µs | 25.6 µs | 0.245× | 397 | 101/101 | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 10.1 µs | 33.7 µs | 0.299× | 397 | 101/101 | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 28.5 µs | 87.1 µs | 0.327× | 397 | 101/101 | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 114.4 µs | 240.9 µs | 0.475× | 397 | 101/101 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 37.0 µs | 49.2 µs | 0.752× | 397 | 101/101 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 70.3 µs | 97.6 µs | 0.720× | 397 | 101/101 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 112.0 µs | 160.9 µs | 0.696× | 397 | 101/101 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 194.6 µs | 255.1 µs | 0.763× | 397 | 101/101 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 709.5 µs | 1.048 ms | 0.677× | 397 | 101/101 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 3.270 ms | 4.702 ms | 0.696× | 397 | 101/101 | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 2.7 µs | 5.2 µs | 0.515× | 397 | 101/101 | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 3.9 µs | 8.8 µs | 0.443× | 397 | 101/101 | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 6.1 µs | 11.5 µs | 0.529× | 397 | 101/101 | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 9.6 µs | 16.9 µs | 0.568× | 397 | 101/101 | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 27.3 µs | 42.6 µs | 0.641× | 397 | 101/101 | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 111.2 µs | 118.0 µs | 0.942× | 397 | 101/101 | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 3.0 µs | 5.2 µs | 0.579× | 397 | 101/101 | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 4.5 µs | 10.4 µs | 0.433× | 397 | 101/101 | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 6.0 µs | 11.4 µs | 0.529× | 397 | 101/101 | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 9.6 µs | 16.0 µs | 0.600× | 397 | 101/101 | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 26.9 µs | 42.5 µs | 0.632× | 397 | 101/101 | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 111.1 µs | 115.7 µs | 0.961× | 397 | 101/101 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 2.7 µs | 11.7 µs | 0.233× | 397 | 101/101 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 4.3 µs | 19.1 µs | 0.227× | 397 | 101/101 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 6.4 µs | 25.3 µs | 0.254× | 397 | 101/101 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 10.1 µs | 33.5 µs | 0.301× | 397 | 101/101 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 28.2 µs | 87.1 µs | 0.323× | 397 | 101/101 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 111.9 µs | 243.3 µs | 0.460× | 397 | 101/101 | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 3.0 µs | 5.2 µs | 0.581× | 397 | 101/101 | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 4.6 µs | 9.1 µs | 0.503× | 397 | 101/101 | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 9.6 µs | 14.5 µs | 0.662× | 397 | 101/101 | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 12.4 µs | 17.5 µs | 0.707× | 397 | 101/101 | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 35.1 µs | 42.9 µs | 0.817× | 397 | 101/101 | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 112.1 µs | 122.1 µs | 0.918× | 397 | 101/101 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 2.7 µs | 5.3 µs | 0.515× | 397 | 101/101 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 4.2 µs | 9.6 µs | 0.438× | 397 | 101/101 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 8.1 µs | 14.3 µs | 0.568× | 397 | 101/101 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 10.2 µs | 17.0 µs | 0.600× | 397 | 101/101 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 28.3 µs | 43.2 µs | 0.656× | 397 | 101/101 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 112.9 µs | 119.7 µs | 0.944× | 397 | 101/101 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 74.3 ns | 82.8 ns | 0.897× | 397 | 101/101 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 114.4 ns | 147.0 ns | 0.778× | 397 | 101/101 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 158.8 ns | 265.8 ns | 0.598× | 397 | 101/101 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 206.7 ns | 448.2 ns | 0.461× | 397 | 101/101 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 572.5 ns | 972.9 ns | 0.588× | 397 | 101/101 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 1.3 µs | 2.9 µs | 0.463× | 397 | 101/101 | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 14.4 ns | 34.7 ns | 0.415× | 397 | 101/101 | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 21.8 ns | 35.4 ns | 0.616× | 397 | 101/101 | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 16.6 ns | 38.2 ns | 0.434× | 397 | 101/101 | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 16.3 ns | 35.5 ns | 0.459× | 397 | 101/101 | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 19.8 ns | 48.0 ns | 0.412× | 397 | 101/101 | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 33.6 ns | 143.6 ns | 0.234× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 876.8 ns | 9.1 µs | 0.097× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 2.4 µs | 16.1 µs | 0.149× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 3.7 µs | 26.1 µs | 0.141× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 5.8 µs | 35.1 µs | 0.166× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 15.9 µs | 95.9 µs | 0.166× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 50.1 µs | 343.1 µs | 0.146× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 164.6 ns | 311.9 ns | 0.528× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 312.6 ns | 487.9 ns | 0.641× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 530.7 ns | 660.4 ns | 0.804× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 759.5 ns | 1.1 µs | 0.704× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 1.6 µs | 2.7 µs | 0.593× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 4.5 µs | 9.7 µs | 0.465× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 162.2 ns | 322.1 ns | 0.504× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 358.9 ns | 437.5 ns | 0.820× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 540.5 ns | 654.8 ns | 0.825× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 772.8 ns | 885.9 ns | 0.872× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 1.9 µs | 3.2 µs | 0.590× | 397 | 101/101 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 4.4 µs | 9.5 µs | 0.468× | 397 | 101/101 | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 25.2 ns | 45.1 ns | 0.558× | 397 | 101/101 | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 27.6 ns | 47.9 ns | 0.576× | 397 | 101/101 | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 27.1 ns | 51.7 ns | 0.524× | 397 | 101/101 | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 33.5 ns | 49.3 ns | 0.681× | 397 | 101/101 | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 26.6 ns | 56.1 ns | 0.475× | 397 | 101/101 | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 27.7 ns | 155.5 ns | 0.178× | 397 | 101/101 | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 2.2 µs | 2.6 µs | 0.846× | 397 | 101/101 | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 4.7 µs | 5.8 µs | 0.811× | 397 | 101/101 | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 7.8 µs | 9.7 µs | 0.806× | 397 | 101/101 | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 12.2 µs | 13.9 µs | 0.878× | 397 | 101/101 | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 39.6 µs | 42.6 µs | 0.929× | 397 | 101/101 | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 126.0 µs | 183.7 µs | 0.686× | 397 | 101/101 | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 2.2 µs | 3.9 µs | 0.566× | 397 | 101/101 | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 4.5 µs | 6.7 µs | 0.667× | 397 | 101/101 | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 7.9 µs | 11.9 µs | 0.658× | 397 | 101/101 | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 11.6 µs | 16.2 µs | 0.712× | 397 | 101/101 | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 37.5 µs | 50.4 µs | 0.744× | 397 | 101/101 | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 126.4 µs | 203.7 µs | 0.621× | 397 | 101/101 | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 2.1 µs | 3.0 µs | 0.680× | 397 | 101/101 | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 4.9 µs | 6.0 µs | 0.821× | 397 | 101/101 | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 8.1 µs | 10.2 µs | 0.790× | 397 | 101/101 | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 11.7 µs | 14.5 µs | 0.810× | 397 | 101/101 | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 37.6 µs | 42.9 µs | 0.876× | 397 | 101/101 | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 124.9 µs | 181.2 µs | 0.689× | 397 | 101/101 | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 2.1 µs | 3.1 µs | 0.681× | 397 | 101/101 | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 4.8 µs | 6.4 µs | 0.744× | 397 | 101/101 | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 8.1 µs | 11.3 µs | 0.719× | 397 | 101/101 | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 12.5 µs | 14.5 µs | 0.861× | 397 | 101/101 | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 35.9 µs | 54.2 µs | 0.663× | 397 | 101/101 | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 131.2 µs | 198.4 µs | 0.661× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 66.5 ns | 72.3 ns | 0.919× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 102.3 ns | 126.9 ns | 0.806× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 153.1 ns | 201.6 ns | 0.760× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 200.1 ns | 273.4 ns | 0.732× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 588.9 ns | 612.6 ns | 0.961× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.4 µs | 1.9 µs | 0.763× | 397 | 101/101 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 188.6 ns | 257.6 ns | 0.732× | 401 | 101/101 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 336.6 ns | 390.2 ns | 0.863× | 401 | 101/101 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 504.2 ns | 518.7 ns | 0.972× | 401 | 101/101 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 548.8 ns | 657.1 ns | 0.835× | 401 | 101/101 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 1.2 µs | 1.3 µs | 0.874× | 401 | 101/101 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 3.0 µs | 3.1 µs | 0.962× | 401 | 101/101 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 25.4 ns | 40.0 ns | 0.636× | 397 | 101/101 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 22.4 ns | 43.4 ns | 0.516× | 397 | 101/101 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 26.6 ns | 51.4 ns | 0.518× | 397 | 101/101 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 24.6 ns | 52.3 ns | 0.470× | 397 | 101/101 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 31.1 ns | 86.0 ns | 0.362× | 397 | 101/101 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 32.4 ns | 199.4 ns | 0.162× | 397 | 101/101 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 114.7 ns | 182.5 ns | 0.629× | 397 | 101/101 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 174.9 ns | 210.1 ns | 0.832× | 397 | 101/101 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 286.2 ns | 357.6 ns | 0.800× | 397 | 101/101 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 359.1 ns | 395.3 ns | 0.908× | 397 | 101/101 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 707.5 ns | 1.1 µs | 0.660× | 397 | 101/101 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 1.5 µs | 2.9 µs | 0.500× | 397 | 101/101 | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 3.1 µs | 3.8 µs | 0.832× | 397 | 101/101 | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 4.8 µs | 6.9 µs | 0.697× | 397 | 101/101 | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 8.2 µs | 11.3 µs | 0.732× | 397 | 101/101 | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 12.3 µs | 15.6 µs | 0.790× | 397 | 101/101 | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 40.2 µs | 48.7 µs | 0.824× | 397 | 101/101 | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 126.1 µs | 188.9 µs | 0.668× | 397 | 101/101 | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 2.8 µs | 3.3 µs | 0.834× | 397 | 101/101 | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 4.7 µs | 6.0 µs | 0.774× | 397 | 101/101 | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 8.5 µs | 11.2 µs | 0.754× | 397 | 101/101 | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 12.4 µs | 15.4 µs | 0.805× | 397 | 101/101 | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 40.7 µs | 51.9 µs | 0.784× | 397 | 101/101 | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 136.7 µs | 196.9 µs | 0.694× | 397 | 101/101 | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 148.5 µs | 905.6 µs | 0.164× | 405 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 221.5 µs | 3.989 ms | 0.056× | 405 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 444.5 µs | 9.635 ms | 0.046× | 405 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 706.8 µs | 18.814 ms | 0.038× | 405 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 3.013 ms | 112.588 ms | 0.027× | 405 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 14.418 ms | 777.038 ms | 0.019× | 405 | 7/7 | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 14.1 µs | 60.3 µs | 0.233× | 397 | 101/101 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 20.2 µs | 85.1 µs | 0.237× | 397 | 101/101 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 27.0 µs | 112.4 µs | 0.241× | 397 | 101/101 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 41.7 µs | 79.6 µs | 0.524× | 397 | 101/101 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 121.4 µs | 184.3 µs | 0.659× | 397 | 101/101 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 384.8 µs | 491.9 µs | 0.782× | 397 | 101/101 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 11.8 µs | 49.3 µs | 0.240× | 397 | 101/101 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 16.8 µs | 79.9 µs | 0.210× | 397 | 101/101 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 26.3 µs | 91.2 µs | 0.289× | 397 | 101/101 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 41.9 µs | 75.0 µs | 0.559× | 397 | 101/101 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 121.8 µs | 347.2 µs | 0.351× | 397 | 101/101 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 392.7 µs | 458.8 µs | 0.856× | 397 | 101/101 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 119.0 ns | 129.5 ns | 0.919× | 397 | 101/101 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 131.6 ns | 137.7 ns | 0.956× | 397 | 101/101 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 119.0 ns | 196.1 ns | 0.607× | 397 | 101/101 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 109.1 ns | 164.2 ns | 0.664× | 397 | 101/101 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 118.0 ns | 325.5 ns | 0.363× | 397 | 101/101 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 136.2 ns | 563.9 ns | 0.242× | 397 | 101/101 | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 447.1 ns | 551.1 ns | 0.811× | 397 | 101/101 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 560.0 ns | 866.7 ns | 0.646× | 397 | 101/101 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 607.5 ns | 1.3 µs | 0.480× | 397 | 101/101 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 698.5 ns | 1.9 µs | 0.366× | 397 | 101/101 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.4 µs | 3.0 µs | 0.461× | 397 | 101/101 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.8 µs | 5.8 µs | 0.487× | 397 | 101/101 | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 10.9 µs | 61.5 µs | 0.177× | 397 | 101/101 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 19.5 µs | 91.3 µs | 0.214× | 397 | 101/101 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 25.5 µs | 117.4 µs | 0.217× | 397 | 101/101 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 38.9 µs | 159.5 µs | 0.244× | 397 | 101/101 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 116.9 µs | 361.9 µs | 0.323× | 397 | 101/101 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 344.9 µs | 491.2 µs | 0.702× | 397 | 101/101 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 13.1 µs | 48.6 µs | 0.269× | 397 | 101/101 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 22.4 µs | 86.1 µs | 0.260× | 397 | 101/101 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 33.9 µs | 99.4 µs | 0.341× | 397 | 101/101 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 49.7 µs | 142.0 µs | 0.350× | 397 | 101/101 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 131.0 µs | 364.0 µs | 0.360× | 397 | 101/101 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 370.8 µs | 927.1 µs | 0.400× | 397 | 101/101 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 9.9 µs | 44.4 µs | 0.222× | 397 | 101/101 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 16.4 µs | 77.0 µs | 0.213× | 397 | 101/101 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 23.8 µs | 95.4 µs | 0.250× | 397 | 101/101 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 37.3 µs | 135.4 µs | 0.275× | 397 | 101/101 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 110.2 µs | 344.1 µs | 0.320× | 397 | 101/101 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 373.3 µs | 918.8 µs | 0.406× | 397 | 101/101 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 8.3 µs | 44.5 µs | 0.186× | 397 | 101/101 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 16.4 µs | 73.6 µs | 0.223× | 397 | 101/101 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 21.3 µs | 91.0 µs | 0.234× | 397 | 101/101 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 34.5 µs | 138.4 µs | 0.249× | 397 | 101/101 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 120.3 µs | 311.0 µs | 0.387× | 397 | 101/101 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 326.3 µs | 891.5 µs | 0.366× | 397 | 101/101 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 55.8 ns | 73.7 ns | 0.757× | 397 | 101/101 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 57.3 ns | 71.2 ns | 0.804× | 397 | 101/101 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 54.8 ns | 81.2 ns | 0.674× | 397 | 101/101 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 58.7 ns | 90.9 ns | 0.645× | 397 | 101/101 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 67.3 ns | 188.3 ns | 0.357× | 397 | 101/101 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 79.3 ns | 392.7 ns | 0.202× | 397 | 101/101 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 4.8 µs | 15.6 µs | 0.311× | 397 | 101/101 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 9.3 µs | 14.9 µs | 0.623× | 397 | 101/101 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 15.1 µs | 25.6 µs | 0.589× | 397 | 101/101 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 21.8 µs | 36.1 µs | 0.604× | 397 | 101/101 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 62.9 µs | 114.6 µs | 0.549× | 397 | 101/101 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 183.6 µs | 403.9 µs | 0.455× | 397 | 101/101 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 5.4 µs | 8.3 µs | 0.649× | 397 | 101/101 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 9.2 µs | 13.4 µs | 0.689× | 397 | 101/101 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 14.3 µs | 20.9 µs | 0.683× | 397 | 101/101 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 21.1 µs | 87.8 µs | 0.241× | 397 | 101/101 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 64.7 µs | 88.3 µs | 0.733× | 397 | 101/101 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 195.3 µs | 301.3 µs | 0.648× | 397 | 101/101 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 670.6 ns | 6.3 µs | 0.106× | 397 | 101/101 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 762.6 ns | 9.3 µs | 0.082× | 397 | 101/101 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 908.7 ns | 14.6 µs | 0.062× | 397 | 101/101 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.1 µs | 20.0 µs | 0.056× | 397 | 101/101 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 4.8 µs | 44.4 µs | 0.107× | 397 | 101/101 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 11.8 µs † | 120.2 µs | 0.098× † | 397 | 101/101 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 6.4 µs | 9.7 µs | 0.668× | 398 | 101/101 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 9.9 µs | 20.6 µs | 0.480× | 398 | 101/101 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 14.3 µs | 32.9 µs | 0.435× | 398 | 101/101 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 20.7 µs | 51.6 µs | 0.402× | 398 | 101/101 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 51.2 µs | 171.0 µs | 0.299× | 398 | 101/101 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 148.7 µs | 646.6 µs | 0.230× | 398 | 101/101 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 763.0 ns | 1.6 µs | 0.464× | 400 | 101/101 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 1.0 µs | 2.0 µs | 0.505× | 400 | 101/101 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 1.2 µs | 2.3 µs | 0.523× | 400 | 101/101 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 1.5 µs | 2.8 µs | 0.555× | 400 | 101/101 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 2048 bits | 3.3 µs | 5.0 µs | 0.650× | 400 | 101/101 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 4096 bits | 8.6 µs | 10.6 µs | 0.805× | 400 | 101/101 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 8.8 µs | 25.0 µs | 0.351× | 397 | 101/101 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 15.1 µs | 48.2 µs | 0.313× | 397 | 101/101 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 24.8 µs | 57.8 µs | 0.430× | 397 | 101/101 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 42.7 µs | 85.7 µs | 0.498× | 397 | 101/101 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 111.6 µs | 203.4 µs | 0.548× | 397 | 101/101 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 356.2 µs | 638.5 µs | 0.558× | 397 | 101/101 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 8.1 µs | 16.7 µs | 0.485× | 397 | 101/101 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 14.8 µs | 32.0 µs | 0.461× | 397 | 101/101 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 23.1 µs | 41.5 µs | 0.557× | 397 | 101/101 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 40.4 µs | 65.3 µs | 0.619× | 397 | 101/101 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 108.9 µs | 155.0 µs | 0.703× | 397 | 101/101 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 328.3 µs | 413.9 µs | 0.793× | 397 | 101/101 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 7.7 µs | 16.8 µs | 0.462× | 397 | 101/101 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 14.6 µs | 31.9 µs | 0.457× | 397 | 101/101 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 22.9 µs | 38.4 µs | 0.596× | 397 | 101/101 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 35.3 µs | 57.7 µs | 0.613× | 397 | 101/101 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 107.9 µs | 156.4 µs | 0.690× | 397 | 101/101 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 335.1 µs | 420.7 µs | 0.797× | 397 | 101/101 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 9.2 µs | 25.8 µs | 0.356× | 397 | 101/101 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 15.0 µs | 45.0 µs | 0.334× | 397 | 101/101 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 23.4 µs | 54.6 µs | 0.429× | 397 | 101/101 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 37.1 µs | 75.4 µs | 0.492× | 397 | 101/101 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 113.3 µs | 205.7 µs | 0.551× | 397 | 101/101 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 341.4 µs | 549.8 µs | 0.621× | 397 | 101/101 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 318.9 ns | 402.6 ns | 0.792× | 397 | 101/101 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 379.1 ns | 669.1 ns | 0.567× | 397 | 101/101 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 496.3 ns | 1.1 µs | 0.461× | 397 | 101/101 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 577.0 ns | 1.7 µs | 0.343× | 397 | 101/101 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.2 µs | 2.8 µs | 0.431× | 397 | 101/101 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.5 µs | 5.9 µs | 0.425× | 397 | 101/101 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 61.3 ns | 76.2 ns | 0.804× | 397 | 101/101 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 63.9 ns | 72.3 ns | 0.884× | 397 | 101/101 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 49.7 ns | 74.1 ns | 0.670× | 397 | 101/101 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 53.8 ns | 90.6 ns | 0.594× | 397 | 101/101 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 60.7 ns | 191.5 ns | 0.317× | 397 | 101/101 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 68.0 ns | 341.7 ns | 0.199× | 397 | 101/101 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 21.8 µs | 34.7 µs | 0.627× | 397 | 101/101 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 30.7 µs | 61.5 µs | 0.499× | 397 | 101/101 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 51.3 µs | 92.7 µs | 0.554× | 397 | 101/101 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 77.6 µs | 131.8 µs | 0.588× | 397 | 101/101 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 214.5 µs | 407.2 µs | 0.527× | 397 | 101/101 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 618.1 µs | 1.279 ms | 0.483× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 987.1 ns | 1.5 µs | 0.666× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 1.1 µs | 1.9 µs | 0.584× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 1.8 µs | 2.4 µs | 0.764× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 1.8 µs | 3.5 µs | 0.507× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 4.1 µs | 6.5 µs | 0.638× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 8.8 µs | 17.4 µs | 0.504× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 992.2 ns | 1.7 µs | 0.579× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 1.1 µs | 1.9 µs | 0.576× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 1.4 µs | 3.3 µs | 0.437× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 2.1 µs | 3.2 µs | 0.642× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 4.3 µs | 6.5 µs | 0.668× | 397 | 101/101 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 8.9 µs | 17.6 µs | 0.506× | 397 | 101/101 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 4.9 µs | 16.7 µs | 0.293× | 397 | 101/101 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 8.6 µs | 14.0 µs | 0.612× | 397 | 101/101 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 13.9 µs | 23.9 µs | 0.582× | 397 | 101/101 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 24.0 µs | 37.0 µs | 0.651× | 397 | 101/101 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 73.1 µs | 100.5 µs | 0.728× | 397 | 101/101 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 174.2 µs | 367.7 µs | 0.474× | 397 | 101/101 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 5.0 µs | 7.8 µs | 0.637× | 397 | 101/101 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 8.9 µs | 12.6 µs | 0.708× | 397 | 101/101 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 14.1 µs | 20.9 µs | 0.677× | 397 | 101/101 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 22.6 µs | 91.3 µs | 0.247× | 397 | 101/101 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 58.0 µs | 82.0 µs | 0.708× | 397 | 101/101 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 169.7 µs | 303.1 µs | 0.560× | 397 | 101/101 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 305.4 ns | 581.4 ns | 0.525× | 397 | 101/101 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 342.0 ns | 716.1 ns | 0.478× | 397 | 101/101 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 417.3 ns | 941.1 ns | 0.443× | 397 | 101/101 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 511.4 ns | 977.4 ns | 0.523× | 397 | 101/101 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 1.1 µs | 1.7 µs | 0.614× | 397 | 101/101 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 2.2 µs | 4.4 µs | 0.503× | 397 | 101/101 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.2 µs | 1.2 µs | 0.962× | 401 | 101/101 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 1.6 µs | 1.8 µs | 0.912× | 401 | 101/101 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 1.9 µs | 2.3 µs | 0.852× | 401 | 101/101 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 2.3 µs | 3.0 µs | 0.778× | 401 | 101/101 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 4.8 µs | 5.4 µs | 0.899× | 401 | 101/101 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 11.9 µs | 13.0 µs | 0.915× | 401 | 101/101 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 78.8 ns | 83.4 ns | 0.946× | 397 | 101/101 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 80.5 ns | 93.3 ns | 0.863× | 397 | 101/101 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 83.6 ns | 100.5 ns | 0.831× | 397 | 101/101 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 92.2 ns | 136.6 ns | 0.675× | 397 | 101/101 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 87.1 ns | 250.5 ns | 0.348× | 397 | 101/101 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 100.7 ns | 540.0 ns | 0.186× | 397 | 101/101 | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 429.0 ns | 517.6 ns | 0.829× | 397 | 101/101 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 453.2 ns | 823.4 ns | 0.550× | 397 | 101/101 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 676.8 ns | 1.2 µs | 0.554× | 397 | 101/101 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 800.8 ns | 2.0 µs | 0.394× | 397 | 101/101 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.7 µs | 3.1 µs | 0.534× | 397 | 101/101 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.0 µs | 6.4 µs | 0.465× | 397 | 101/101 | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 5.9 µs | 11.5 µs | 0.518× | 397 | 101/101 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 10.4 µs | 18.8 µs | 0.552× | 397 | 101/101 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 15.8 µs | 28.5 µs | 0.553× | 397 | 101/101 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 24.8 µs | 45.4 µs | 0.545× | 397 | 101/101 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 66.1 µs | 118.8 µs | 0.556× | 397 | 101/101 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 194.0 µs | 439.3 µs | 0.442× | 397 | 101/101 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 6.3 µs | 25.8 µs | 0.242× | 397 | 101/101 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 10.4 µs | 17.7 µs | 0.586× | 397 | 101/101 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 16.0 µs | 70.7 µs | 0.227× | 397 | 101/101 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 25.4 µs | 41.1 µs | 0.618× | 397 | 101/101 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 68.8 µs | 99.9 µs | 0.689× | 397 | 101/101 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 208.8 µs | 349.3 µs | 0.598× | 397 | 101/101 | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 16.4 ns | 35.9 ns | 0.457× | 397 | 101/101 | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 37.4 ns | 54.9 ns | 0.682× | 397 | 101/101 | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 56.3 ns | 65.3 ns | 0.863× | 397 | 101/101 | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 22.5 ns | 34.4 ns | 0.654× | 397 | 101/101 | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 39.4 ns | 58.5 ns | 0.673× | 397 | 101/101 | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 28.8 ns | 38.4 ns | 0.749× | 397 | 101/101 | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 28.8 ns | 46.0 ns | 0.626× | 397 | 101/101 | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 153.4 ns | 168.5 ns | 0.911× | 397 | 101/101 | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 162.6 ns | 182.7 ns | 0.890× | 397 | 101/101 | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 215.9 ns | 333.2 ns | 0.648× | 397 | 101/101 | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 270.0 ns | 268.2 ns | 1.007× | 397 | 101/101 | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 119.5 µs | 132.1 µs | 0.905× | 397 | 101/101 | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 4.1 µs | 5.6 µs | 0.730× | 397 | 101/101 | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.3 µs | 3.0 µs | 0.741× | 397 | 101/101 | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.9 µs | 3.4 µs | 0.870× | 398 | 101/101 | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 53.1 µs | 472.6 µs | 0.112× | 397 | 101/101 | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.6 µs | 3.2 µs | 0.804× | 397 | 101/101 | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 233.1 ns | 232.4 ns | 1.003× | 397 | 101/101 | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 142.9 ns | 181.4 ns | 0.788× | 397 | 101/101 | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 16.3 ns | 36.6 ns | 0.445× | 397 | 101/101 | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 4.312 ms | 4.923 ms | 0.876× | 408 | 101/101 | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.0 µs | 2.8 µs | 0.713× | 397 | 101/101 | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 1.9 µs | 2.7 µs | 0.711× | 397 | 101/101 | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 67.9 µs | 118.9 µs | 0.571× | 397 | 101/101 | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 27.4 ns | 47.0 ns | 0.583× | 397 | 101/101 | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 25.9 ns | 43.1 ns | 0.602× | 397 | 101/101 | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 161.5 ns | 219.1 ns | 0.737× | 397 | 101/101 | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 24.8 ns | 56.3 ns | 0.441× | 397 | 101/101 | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 57.7 ns | 63.5 ns | 0.908× | 397 | 101/101 | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 22.9 ns | 109.6 ns | 0.209× | 397 | 101/101 | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.0 µs | 4.2 µs | 0.711× | 397 | 101/101 | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.3 µs | 4.7 µs | 0.709× | 397 | 101/101 | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 4.5 µs | 6.4 µs | 0.715× | 397 | 101/101 | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 28.2 ns | 99.7 ns | 0.283× | 400 | 101/101 | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.3 µs | 2.7 µs | 0.866× | 397 | 101/101 | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 23.6 ns | 101.1 ns | 0.234× | 397 | 101/101 | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.9 µs | 3.7 µs | 0.776× | 397 | 101/101 | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.8 µs | 3.6 µs | 0.792× | 397 | 101/101 | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 255.5 ns | 369.5 ns | 0.691× | 397 | 101/101 | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.8 µs | 4.1 µs | 0.698× | 397 | 101/101 | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.3 µs | 4.6 µs | 0.700× | 397 | 101/101 | GMP 6.3.0; composition |

### Comparison run provenance

Each row above uses both timings from its stated run. Source fingerprints identify the builds measured; older observations remain historical evidence, not a claim about unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 397 | 2026-12-27T01:13:18.368Z | `a5126f7651dfec644b146de90f44cf169065fce74fe0d4d312b20c0b97e52590` | `d4b3ccc2e29ca244c7c272bdcdf2b5a7e61ea77454ff821784f9d8accb895e77` | `ccb874fb51b11092a36a888471e9ced4c433dbd5285e975181674b1ad0163b8a` |
| 398 | 2026-12-27T01:45:16.003Z | `a61092785df9c05fdc6e3bad9aa5ef57350c3e7f1fbd3ffc703f098cca21c2d6` | `6435d2fa7c7f688bae966e5627ceda97f2f43c892236b630484df85a0f4bf74e` | `58ee2691a3e7cbd491e0b2c795177bcf01e51ecf8c97cb11c07f56162dfb3758` |
| 400 | 2026-12-27T02:18:59.703Z | `f9504a10c2cf93e5893e7ab2f24f7a35e283f50f5e332783e9398642cb07b699` | `6f4a6cf53ce265c76c1aaf26b66572cfe889dc196ad3c1dffe4718f33f998cf9` | `b53d3793447039052ce152af531154baef281d7712d1e08bb2e47746c05b23fc` |
| 401 | 2026-12-27T02:19:40.367Z | `f9504a10c2cf93e5893e7ab2f24f7a35e283f50f5e332783e9398642cb07b699` | `6f4a6cf53ce265c76c1aaf26b66572cfe889dc196ad3c1dffe4718f33f998cf9` | `b53d3793447039052ce152af531154baef281d7712d1e08bb2e47746c05b23fc` |
| 405 | 2026-12-27T02:36:15.295Z | `05c7e1fb8bb242ad7ee6fc13c77471235ad616e09d9318e09990ea39e7781915` | `7379008bbcf3874bba8204dd1c4c9e75c71b16e19831bdc0927118504bb8ae19` | `9095669541ddef84335948d26fd98fa004a392cca48721a2e656ad1cb9101eb5` |
| 406 | 2026-12-27T02:52:05.723Z | `05c7e1fb8bb242ad7ee6fc13c77471235ad616e09d9318e09990ea39e7781915` | `7379008bbcf3874bba8204dd1c4c9e75c71b16e19831bdc0927118504bb8ae19` | `9095669541ddef84335948d26fd98fa004a392cca48721a2e656ad1cb9101eb5` |
| 407 | 2026-12-27T02:58:34.510Z | `05c7e1fb8bb242ad7ee6fc13c77471235ad616e09d9318e09990ea39e7781915` | `7379008bbcf3874bba8204dd1c4c9e75c71b16e19831bdc0927118504bb8ae19` | `9095669541ddef84335948d26fd98fa004a392cca48721a2e656ad1cb9101eb5` |
| 408 | 2026-12-27T03:03:34.220Z | `05c7e1fb8bb242ad7ee6fc13c77471235ad616e09d9318e09990ea39e7781915` | `7379008bbcf3874bba8204dd1c4c9e75c71b16e19831bdc0927118504bb8ae19` | `9095669541ddef84335948d26fd98fa004a392cca48721a2e656ad1cb9101eb5` |

<!-- MARS-BENCHMARKS:END -->

The sample results in this document were collected on an
`Intel(R) Core(TM) i7-4510U CPU @ 2.00GHz` laptop, with `4` logical CPUs
(`2` cores, `2` threads per core). Treat them as illustrative rather than as a
strict cross-machine baseline.

## Running Benchmarks

From the repository root:

```sh
make bench_integrator
make bench_matrix_expr
make bench_number_maths
make bench_number_scope
make bench_qfloat_gamma_maths
make bench_qcomplex_maths
```

As with the test suites, prefer running benchmarks sequentially for now. The
current codebase and build products are not yet fully thread-safe for
overlapping runs.

The focused binaries below remain available for specialist workloads. Their
terminal output is independent of the persistent catalogue. Use `make bench-db`
for retained results and database-derived documentation tables.

## Expression Parser Benchmark

`bench/expression/bench_expr_parse.c` measures the public parser, including
construction and disposal of the resulting expression. It reports seven-sample
median, minimum and maximum nanoseconds per parse for ASCII calls, Unicode
aliases, non-function expressions and function-power notation. Run variants
sequentially on the same machine; allocator state, processor frequency and
other workloads can affect the measurements.

The following README example builds the benchmark without running timings,
then verifies that every workload parses:

```sh
make -j1 build/release/bench/expression/bench_expr_parse
build/release/bench/expression/bench_expr_parse --check
```

Output after the build messages:

```text
parser benchmark: 24 inputs verified
```

Omitting `--check` measures the workloads with 1,000 iterations per sample;
an optional positive integer selects the iteration count instead.

## Output Units

Current benchmark output reports robust per-call timing estimates rather than a
single average:

- plain-text scalar benches print the sample median, MAD, and a bootstrap 95%
  confidence interval
- markdown tables print the median in a compact display unit, keeping `1dp` in
  the base unit and promoting to the next unit with `3dp` once the value
  reaches `1000`

## Integrator Benchmark

`bench_integrator` measures symbolic fast paths in the adaptive integrator.

It reports:

- matched symbolic shortcut families
- nearby fallback cases that look similar but miss the exact matcher path
- average time per integral call
- interval count used on the warmup run

Sample output:

```text
iters=10

Matched shortcut families
affine_exp             intervals=1    avg_µs=   218.240 avg_ms=     0.218
affine_square          intervals=1    avg_µs=   233.723 avg_ms=     0.234
affine_quartic         intervals=1    avg_µs=    61.877 avg_ms=     0.062
affine_times_exp       intervals=1    avg_µs=    77.678 avg_ms=     0.078
affine_cube_exp        intervals=1    avg_µs=    87.244 avg_ms=     0.087
affine_times_sin       intervals=1    avg_µs=    82.199 avg_ms=     0.082
affine_cube_sin        intervals=1    avg_µs=   106.263 avg_ms=     0.106
affine_times_sinh      intervals=1    avg_µs=   147.103 avg_ms=     0.147
affine_cube_sinh       intervals=1    avg_µs=   123.834 avg_ms=     0.124

Near misses (generic path)
near_miss_square       intervals=1    avg_µs=  1647.171 avg_ms=     1.647
near_miss_quartic      intervals=1    avg_µs= 17767.062 avg_ms=    17.767
near_miss_exp          intervals=2    avg_µs= 49084.036 avg_ms=    49.084
near_miss_sin          intervals=2    avg_µs= 40497.935 avg_ms=    40.498
near_miss_sinh         intervals=2    avg_µs= 32043.325 avg_ms=    32.043
```

The useful comparison is usually “matched case versus near miss,” since that
shows how much work the symbolic shortcut is saving.

## Symbolic Matrix Benchmark

`bench_matrix_expr` measures dense symbolic `MAT_TYPE_EXPR` linear algebra on
representative exact cases.

It currently covers:

- dense symbolic solve on `3x3` and `6x6` systems
- dense symbolic inverse on `4x4` and `6x6` systems

Sample output:

```text
iters=3

Symbolic expr solve
solve_dense3x3_rhs2      avg_µs=  6000.421 avg_ms=     6.000
solve_dense6x6_rhs2      avg_µs=566623.682 avg_ms=   566.624

Symbolic expr inverse
inverse_dense4x4         avg_µs= 40635.324 avg_ms=    40.635
inverse_dense6x6         avg_µs=876341.423 avg_ms=   876.341
```

These numbers are intended as a rough baseline for the current
fraction-free symbolic elimination path rather than as a strict performance
contract.

## Numeric Benchmarks

### `number`

Available benchmark target:

```sh
make bench_number_maths
```

There is also a scope-focused benchmark target:

```sh
make bench_number_scope
```

This benchmark exercises the generic `number_t` API, including:

- elementary functions such as `exp`, `ln`, `lg`, `sqrt`, `sin`, `cos`, `atan`,
  `sinh`, `tanh`, and `pow`
- paired output functions such as `sincos` and `sinhcosh`
- special functions such as `gamma`, `lgamma`, `digamma`, `trigamma`,
  `tetragamma`, `erf`, `erfc`, `gammainv`, `lambert_W0`, `lambert_Wm1`,
  `beta`, `logbeta`, `binomial`, `normal_pdf`, `normal_cdf`, `Ei`, and `E1`
- named constants such as `pi`, `e`, and Euler-Mascheroni

Because `number_t` accepts exact integer and rational inputs as well as
floating-point values, this benchmark is useful for measuring the combined cost
of generic promotion, backend dispatch, and the underlying maths
implementation.

The scope benchmark focuses specifically on temporary-lifetime management. It
compares:

- fully manual ownership with explicit `num_destroy(...)`
- broad whole-scope temporary accumulation
- the preferred pattern of scoped short-lived intermediates plus an ordinary
  owned rolling result

Current sample timings on the benchmark machine for that scope benchmark:

```text
real chain               manual= 129.082 ms  scoped= 125.772 ms  ratio= 1.026x
real scoped+roll         manual= 129.082 ms  scoped= 110.554 ms  ratio= 1.168x
complex chain            manual= 221.584 ms  scoped= 225.807 ms  ratio= 0.981x
complex scoped+roll      manual= 221.584 ms  scoped= 198.489 ms  ratio= 1.116x
```

Use `MARS_BENCH_FORMAT=md` with benchmark binaries when you want docs-ready
tables instead of the ordinary line-by-line terminal output.

### `qfloat`

Available benchmark target:

```sh
make bench_qfloat_gamma_maths
```

This benchmark currently covers a broader `qfloat` maths slice:

- `qf_exp(1)` and `qf_log(10)`
- `qf_erf(0.5)` and `qf_erfc(0.5)`
- `qf_gamma`, `qf_lgamma`, `qf_digamma`, `qf_trigamma`, and `qf_tetragamma`
- `qf_gammainv`
- `qf_lambert_W0` and `qf_lambert_Wm1`
- `qf_Ei` and `qf_E1`
- `qf_beta` and `qf_logbeta`

Current sample timings with `MARS_BENCH_SCALE=5` on the benchmark machine:

```text
exp_1                 bits=256  avg_µs=   1.370 avg_ms=     0.001
log_10                bits=256  avg_µs=   2.471 avg_ms=     0.002
gamma_2_3             bits=256  avg_µs=   1.246 avg_ms=     0.001
lgamma_2_3            bits=256  avg_µs=   3.797 avg_ms=     0.004
gammainv_9_5          bits=256  avg_µs=  82.548 avg_ms=     0.083
lambert_Wm1_-0_1      bits=256  avg_µs=  58.889 avg_ms=     0.059
logbeta_2_3_4_5       bits=256  avg_µs=  17.206 avg_ms=     0.017
```

One implementation note matters here: on the current x86_64 machine, `qfloat`
release tests stay correct under `-O2` and `-O2 -flto`, but `-march=native
-mtune=native` caused `Ei`/`E1` regressions. Because of that, the user-facing
`qfloat` release targets are built with a safer release profile than the
project-wide native-tuned default.

### `qcomplex`

Available benchmark target:

```sh
make bench_qcomplex_maths
```

This benchmark covers a representative complex-valued slice:

- `qc_exp(1+i)` and `qc_log(1+i)`
- `qc_erf(0.5+0.5i)` and `qc_erfc(0.5+0.5i)`
- complex gamma-family calls including `qc_gamma`, `qc_lgamma`, `qc_digamma`,
  `qc_trigamma`, and `qc_tetragamma`
- real and genuinely complex `qc_gammainv` cases
- `qc_productlog` and `qc_lambert_Wm1`
- `qc_Ei`, `qc_E1`, `qc_beta`, and `qc_logbeta`

Current sample timings on the benchmark machine:

```text
exp_1_plus_1i                avg_µs=     2.513 avg_ms=     0.003
log_1_plus_1i                avg_µs=     3.503 avg_ms=     0.004
erf_0_5_plus_0_5i            avg_µs=     6.665 avg_ms=     0.007
erfc_0_5_plus_0_5i           avg_µs=     6.299 avg_ms=     0.006
gamma_1_5_plus_0_7i          avg_µs=     9.753 avg_ms=     0.010
lgamma_1_5_plus_0_7i         avg_µs=     8.058 avg_ms=     0.008
digamma_2_plus_1i            avg_µs=     9.108 avg_ms=     0.009
trigamma_2_plus_0_5i         avg_µs=     2.895 avg_ms=     0.003
tetragamma_2_plus_0_5i       avg_µs=     3.598 avg_ms=     0.004
gammainv_gamma_2_5           avg_µs=    55.586 avg_ms=     0.056
gammainv_gamma_2_5_0_3i      avg_µs=   145.943 avg_ms=     0.146
productlog_1_plus_1i         avg_µs=    19.744 avg_ms=     0.020
lambert_Wm1_-0_2_-0_1i       avg_µs=    19.262 avg_ms=     0.019
ei_1_plus_1i                 avg_µs=    29.968 avg_ms=     0.030
e1_1_plus_1i                 avg_µs=    30.136 avg_ms=     0.030
beta_1_5_0_5__2_-0_3         avg_µs=    26.146 avg_ms=     0.026
logbeta_1_5_0_5__2_-0_3      avg_µs=    24.514 avg_ms=     0.025
```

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

/* Keep benchmark fraction digits readable without wrapping math in raw HTML. */
body td > .katex:has(.mfrac) {
    display: inline-block;
    font-size: 1em;
    margin: 0.6em 0;
}
</style>
