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
single-rounding fused operation. GMP probable-prime timing uses 25 repetitions;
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
all 21 operations through double, qfloat, qcomplex, MPFR and MPC measurements,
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

Probable-prime timing comparisons currently use Number's 32 fixed Miller–Rabin witnesses
and GMP's probable-prime routine with its repetition parameter set to 25. The policies
differ: that GMP parameter does not mean 25 plain Miller–Rabin rounds. These timings
compare the public calls and must not be interpreted as equal witness-count measurements.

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
  present; otherwise every operand changes. Number-double, qfloat, qcomplex, MPFR and MPC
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
qcomplex guides, using that same stored run. It never reruns mathematics or
mixes machines. Retained samples, failed cases and run history remain queryable in SQLite.
Published tables omit operations and precision columns with only unsupported
results. Mixed-support rows retain their timings and use a dash for unsupported
cells; failures and timeouts remain visible. The database and statistics view
retain every outcome for runs within the retention policy.
The default documentation refresh selects a complete catalogue-wide run, so a
later single-function experiment cannot accidentally replace the full tables.
An explicit run number permits publishing a selected partial run.
The additional comparison tables show **MARS time**, **reference-library time**,
the library version, direct/composed method and **MARS/reference** ratio. A ratio
of **0.80×** means MARS takes 80% of the reference time; **1.20×** means 20% longer.
They use only matched observations from that same run and include the reference
worker's SHA-256. Older runs without those observations receive an explicit
missing-measurements explanation. `update-docs` never runs mathematics or fills
historical gaps with measurements from another build.
Completion means every selected case has an outcome, not that every operation
succeeded. A run with failures or timeouts returns a non-zero command status but
retains its measurements; its reports show those outcomes explicitly. Review
the failures and recorded timing warnings before refreshing the published tables.

### Special-function inverse timings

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
Benchmark run **389**, 2026-12-26T00:21:44.391Z (UTC).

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
| E1 | 2.345678 | 2.6 µs |
| Ei | 2.345678 | 8.8 µs † |
| Li | 2.345 | 2.9 µs |
| abs | 0.7 | 15.1 ns |
| acos | 0.7 | 6.3 µs † |
| acosec | 2.345 | 2.8 µs † |
| acosech | 0.7 | 5.8 µs † |
| acosh | 2.345 | 2.2 µs † |
| acot | 0.7 | 1.8 µs † |
| acoth | 2.345 | 1.7 µs † |
| add | 0.7, 0.7 | 63.3 ns |
| add_long | 17, 3 | 410.6 ns |
| addmul | 0.7, 0.7, 0.7 | 243.7 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 34.6 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 531.5 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 887.9 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 428.7 µs † |
| arccovercos | 0.5 | 3.7 µs † |
| arccoversin | 0.5 | 3.4 µs † |
| archacovercos | 0.5 | 1.5 µs † |
| archacoversin | 0.5 | 1.7 µs † |
| archavercos | 0.5 | 2.5 µs † |
| archaversin | 0.5 | 2.7 µs † |
| arcvercos | 0.5 | 6.1 µs † |
| arcversin | 0.5 | 6.1 µs † |
| arg | 0.7 | 1.2 µs † |
| asec | 2.345 | 4.0 µs † |
| asech | 0.7 | 2.2 µs † |
| asin | 0.7 | 2.5 µs † |
| asinh | 0.7 | 2.3 µs † |
| atan | 0.7 | 2.6 µs † |
| atan2 | 0.5, -0.75 | 17.5 µs † |
| atanh | 0.7 | 6.7 µs † |
| bessel_I | 2, 0.7 | 2.7 µs |
| bessel_J | 2, 0.7 | 3.0 µs † |
| bessel_K | 2, 0.7 | 20.8 µs † |
| bessel_Y | 2, 0.7 | 15.4 µs |
| beta | 2.3, 4.5 | 44.8 µs † |
| beta_pdf | 0.5, 2.5, 3.5 | 14.1 µs † |
| binomial | 5, 2 | 12.0 µs † |
| ceil | 0.7 | 58.1 ns |
| chebyshev_Tn | 2, 0.7 | 1.1 µs |
| chebyshev_Un | 2, 0.7 | 1.2 µs |
| circ | 0.7 | 29.0 ns |
| clausen | 3, 0.7 | 10.7 µs |
| clausen2 | 0.7 | 6.5 µs † |
| clausen2inv | 0.5 | 63.5 µs |
| conj | 0.7 | 8.5 ns |
| cos | 0.7 | 621.1 ns |
| cosec | 0.7 | 1.3 µs † |
| cosech | 0.7 | 865.4 ns |
| cosh | 0.7 | 781.9 ns |
| cot | 0.7 | 1.4 µs † |
| coth | 0.7 | 2.6 µs † |
| covercos | 0.7 | 2.7 µs † |
| coversin | 0.7 | 2.4 µs † |
| cubrt | 0.7 | 379.5 ns |
| digamma | 2.345 | 3.3 µs |
| digammainv | 1 | 144.6 µs |
| dilog | 0.7 | 6.3 µs † |
| diloginv | 0.5 | 23.7 µs |
| div | 0.7, 0.7 | 71.6 ns |
| erf | 0.7 | 6.7 µs † |
| erfc | 0.7 | 6.8 µs † |
| erfcinv | 0.5 | 347.5 ns |
| erfinv | 0.5 | 345.3 ns |
| exp | 1.23456789 | 1.2 µs † |
| exp10 | 0.7 | 1.3 µs |
| exp2 | 0.7 | 1.2 µs |
| expm1 | 0.7 | 1.4 µs † |
| factorialinv | 2 | 29.2 µs |
| floor | 0.7 | 54.3 ns |
| gamma | 2.345 | 4.9 µs † |
| gammainc_P | 2.3, 1.4 | 9.8 µs † |
| gammainc_Q | 2.3, 1.4 | 9.4 µs † |
| gammainc_lower | 2.3, 1.4 | 6.3 µs † |
| gammainc_upper | 2.3, 1.4 | 9.9 µs |
| gammainv | 9.5 | 35.1 µs |
| gammainv_m1 | 2 | 48.7 µs † |
| hacovercos | 0.7 | 2.4 µs † |
| hacoversin | 0.7 | 2.2 µs † |
| harmonic_poly | 2, 0.7 | 3.6 µs † |
| havercos | 0.7 | 2.1 µs † |
| haversin | 0.7 | 1.8 µs † |
| hermite_Hn | 2, 0.7 | 1.1 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 7.3 µs † |
| hypot | 0.7, 1.2 | 253.7 ns |
| imag_part | 0.7 | 6.7 ns |
| inv | 0.7 | 335.0 ns |
| invE1 | 0.25 | 36.3 µs |
| invEi | 1 | 34.9 µs |
| invLi | 1 | 44.7 µs |
| invsinc | 0.5 | 14.6 µs |
| invzetah_a | 1, 2 | 234.9 µs |
| invzetah_s | 1, 1.5 | 2.673 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 10.0 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.9 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 100.3 µs |
| lambert_S (unit-circle base) | 0.001 | 4.728 ms |
| lambert_W0 | 0.7 | 6.5 µs |
| lambert_Wm1 | -0.2 | 6.6 µs |
| lambert_Wn | 1, 0.7 | 17.1 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 215.5 µs † |
| ldexp | 1.23456789, 3 | 186.6 ns |
| legendre_chi | 2, 0.7 | 110.4 µs † |
| lerch_phi | 0.3, 2, 1.4 | 120.7 µs † |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 32.7 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 32.2 µs |
| lg | 2.345678 | 1.8 µs † |
| lgamma | 2.345 | 2.5 µs † |
| lgammainv | 1 | 34.5 µs |
| lgammainv_m1 | 1 | 53.3 µs † |
| ln | 2.345678 | 1.9 µs † |
| log | 2.345678 | 1.4 µs † |
| log10 | 2.345678 | 2.2 µs † |
| log1p | 0.7 | 2.1 µs |
| log2 | 2.345678 | 2.1 µs |
| logbeta | 2.3, 4.5 | 35.2 µs † |
| logbeta_pdf | 0.5, 2.5, 3.5 | 19.0 µs † |
| lommel_S | 0.5, 0.7, 1.2 | 54.5 µs † |
| mul | 0.7, 0.7 | 305.3 ns |
| mul_long | 17, 3 | 405.9 ns |
| mul_pow10 | 1.23456789, 3 | 107.3 ns |
| neg | 0.7 | 37.7 ns |
| normal_cdf | 0.7 | 79.8 ns |
| normal_logpdf | 0.7 | 23.0 ns |
| normal_logpdfinv | -2 | 115.7 ns |
| normal_pdf | 0.7 | 37.0 ns |
| normal_pdfinv | 0.125 | 2.1 µs |
| polygamma | 3, 2.345 | 3.1 µs |
| polylog | 2, 0.7 | 5.6 µs |
| polylog1 | 0.7 | 1.6 µs † |
| polylog1inv | 0.5 | 1.4 µs |
| pow | 1.23456789, 3.5 | 4.2 µs † |
| pow10 | 3 | 144.6 ns |
| pow_int | 1.23456789, 3 | 1.8 µs † |
| pow_integer | 1.23456789, 3 | 2.7 µs |
| productlog | 0.7 | 7.1 µs |
| qdigamma | 0.5, 2.3 | 9.7 µs |
| real_part | 0.7 | 9.9 ns |
| rect | 0.7 | 32.6 ns |
| root | 1.2345, 3 | 496.8 ns |
| round | 0.7 | 51.6 ns |
| roundn | 1.23456789, 3 | 297.6 ns |
| rounds | 1.23456789, 3 | 590.7 ns |
| sec | 0.7 | 729.1 ns † |
| sech | 0.7 | 856.9 ns † |
| sgn | 0.7 | 27.6 ns |
| sin | 0.567 | 885.7 ns † |
| sinc | 0.7 | 4.3 µs |
| sincos | 0.7 | 832.5 ns |
| sinh | 0.7 | 1.1 µs † |
| sinhcosh | 0.7 | 2.3 µs † |
| sqr | 0.7 | 537.5 ns |
| sqrt | 1.23456789 | 36.7 ns |
| step | 0.7 | 19.6 ns |
| struve_H | 2, 0.7 | 3.7 µs |
| struve_L | 2, 0.7 | 3.4 µs |
| sub | 0.7, 0.7 | 54.9 ns |
| submul | 0.7, 0.7, 0.7 | 137.3 ns |
| tan | 0.7 | 1.3 µs |
| tanh | 0.7 | 1.3 µs † |
| tetragamma | 2.345 | 1.4 µs |
| tetragammainv | -1 | 103.1 µs |
| tri | 0.7 | 164.6 ns |
| trigamma | 2.345 | 1.3 µs |
| trigammainv | 1 | 111.1 µs |
| vercos | 0.7 | 1.4 µs † |
| versin | 0.7 | 1.3 µs † |
| zatahp | 2.3, 1.4 | 28.3 µs |
| zatahp (integer order) | -4, 0.75 | 28.3 µs |
| zeta | 2.345 | 56.9 µs |
| zeta_pair | 2.345 | 108.4 µs † |
| zetah | 2.3, 1.4 | 20.2 µs |
| zetainv | 2 | 1.350 ms |
| zetainvn | 0, 1 | 2.735 ms |
| zetap | 2.345 | 96.7 µs |
| zetapinv | -1 | 4.660 ms |

### `qfloat`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678 | 3.9 µs |
| Ei | 2.345678 | 5.1 µs |
| Li | 2.345 | 3.5 µs |
| abs | 0.7 | 3.7 ns |
| acos | 0.7 | 745.3 ns |
| acosec | 2.345 | 856.1 ns |
| acosech | 0.7 | 941.8 ns |
| acosh | 2.345 | 892.8 ns |
| acot | 0.7 | 616.7 ns |
| acoth | 2.345 | 721.7 ns |
| add | 0.7, 0.7 | 10.3 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 113.1 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 687.0 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 2.414 ms † |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 430.3 µs |
| arccovercos | 0.5 | 851.7 ns |
| arccoversin | 0.5 | 685.9 ns |
| archacovercos | 0.5 | 31.5 ns |
| archacoversin | 0.5 | 28.5 ns |
| archavercos | 0.5 | 158.0 ns |
| archaversin | 0.5 | 145.6 ns |
| arcvercos | 0.5 | 608.4 ns |
| arcversin | 0.5 | 689.4 ns |
| asec | 2.345 | 718.3 ns |
| asech | 0.7 | 690.1 ns |
| asin | 0.7 | 655.5 ns |
| asinh | 0.7 | 709.4 ns |
| atan | 0.7 | 486.1 ns |
| atan2 | 0.5, -0.75 | 632.7 ns |
| atanh | 0.7 | 558.4 ns |
| bessel_I | 2, 0.7 | 3.8 µs |
| bessel_J | 2, 0.7 | 1.7 µs |
| bessel_K | 2, 0.7 | 19.9 µs |
| bessel_Y | 2, 0.7 | 22.6 µs |
| beta | 2.3, 4.5 | 5.3 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 9.3 µs |
| binomial | 5, 2 | 147.1 ns |
| chebyshev_Tn | 2, 0.7 | 58.1 ns |
| chebyshev_Un | 2, 0.7 | 46.7 ns |
| circ | 0.7 | 21.2 ns |
| clausen | 3, 0.7 | 12.9 µs |
| clausen2 | 0.7 | 2.7 µs |
| clausen2inv | 0.5 | 58.3 µs |
| cos | 0.7 | 570.8 ns |
| cosec | 0.7 | 585.0 ns |
| cosech | 0.7 | 805.5 ns |
| cosh | 0.7 | 877.6 ns |
| cot | 0.7 | 1.1 µs |
| coth | 0.7 | 1.1 µs |
| covercos | 0.7 | 592.9 ns |
| coversin | 0.7 | 595.8 ns |
| cubrt | 0.7 | 1.3 µs |
| digamma | 2.345 | 3.5 µs |
| digammainv | 1 | 258.1 µs |
| dilog | 0.7 | 7.8 µs |
| diloginv | 0.5 | 64.5 µs |
| div | 0.7, 0.7 | 22.3 ns |
| erf | 0.7 | 1.8 µs |
| erfc | 0.7 | 1.7 µs |
| erfcinv | 0.5 | 58.0 ns |
| erfinv | 0.5 | 40.6 ns |
| exp | 1.23456789 | 918.5 ns |
| factorialinv | 2 | 42.3 µs |
| floor | 0.7 | 25.3 ns |
| gamma | 2.345 | 2.2 µs |
| gammainc_P | 2.3, 1.4 | 7.5 µs |
| gammainc_Q | 2.3, 1.4 | 10.0 µs |
| gammainc_lower | 2.3, 1.4 | 9.8 µs |
| gammainc_upper | 2.3, 1.4 | 9.6 µs |
| gammainv | 9.5 | 62.6 µs |
| gammainv_m1 | 2 | 49.5 µs |
| hacovercos | 0.7 | 582.1 ns |
| hacoversin | 0.7 | 664.0 ns |
| harmonic_poly | 2, 0.7 | 115.2 ns |
| havercos | 0.7 | 620.3 ns |
| haversin | 0.7 | 561.1 ns |
| hermite_Hn | 2, 0.7 | 48.6 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 4.6 µs |
| hypot | 0.7, 1.2 | 158.8 ns |
| invE1 | 0.25 | 56.7 µs † |
| invEi | 1 | 40.2 µs |
| invLi | 1 | 82.1 µs |
| invsinc | 0.5 | 17.6 µs |
| invzetah_a | 1, 2 | 231.6 µs |
| invzetah_s | 1, 1.5 | 6.148 ms † |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 18.7 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 380.3 ns |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 68.6 µs |
| lambert_S (unit-circle base) | 0.001 | 469.2 µs |
| lambert_W0 | 0.7 | 39.9 µs |
| lambert_Wm1 | -0.2 | 7.8 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 16.8 µs |
| ldexp | 1.23456789, 3 | 13.9 ns |
| legendre_chi | 2, 0.7 | 19.6 µs |
| lerch_phi | 0.3, 2, 1.4 | 8.9 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 21.6 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 25.7 µs |
| lg | 2.345678 | 607.7 ns |
| lgamma | 2.345 | 3.7 µs |
| lgammainv | 1 | 38.0 µs |
| lgammainv_m1 | 1 | 49.5 µs |
| ln | 2.345678 | 540.7 ns |
| log | 2.345678 | 645.3 ns |
| log10 | 2.345678 | 647.4 ns |
| logbeta | 2.3, 4.5 | 13.7 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 8.2 µs |
| lommel_S | 0.5, 0.7, 1.2 | 3.4 µs |
| mul | 0.7, 0.7 | 8.8 ns |
| mul_pow10 | 1.23456789, 3 | 46.7 ns |
| neg | 0.7 | 4.1 ns |
| normal_cdf | 0.7 | 1.5 µs |
| normal_logpdf | 0.7 | 52.4 ns |
| normal_logpdfinv | -2 | 977.4 ns |
| normal_pdf | 0.7 | 808.7 ns |
| normal_pdfinv | 0.125 | 3.0 µs |
| polygamma | 3, 2.345 | 8.6 µs † |
| polylog | 2, 0.7 | 7.5 µs |
| polylog1 | 0.7 | 656.2 ns |
| polylog1inv | 0.5 | 2.8 µs |
| pow | 1.23456789, 3.5 | 1.3 µs |
| pow10 | 3 | 27.5 ns |
| pow_int | 1.23456789, 3 | 32.1 ns |
| pow_integer | 1.23456789, 3 | 39.8 ns |
| productlog | 0.7 | 47.1 µs |
| qdigamma | 0.5, 2.3 | 15.9 µs |
| rect | 0.7 | 26.6 ns |
| root | 1.2345, 3 | 1.3 µs |
| round | 0.7 | 55.5 ns |
| roundn | 1.23456789, 3 | 640.3 ns |
| rounds | 1.23456789, 3 | 822.4 ns |
| sec | 0.7 | 623.7 ns |
| sech | 0.7 | 1.1 µs |
| sgn | 0.7 | 9.0 ns |
| sin | 0.567 | 674.3 ns |
| sinc | 0.7 | 596.3 ns |
| sinh | 0.7 | 875.5 ns |
| sqr | 0.7 | 7.2 ns |
| sqrt | 1.23456789 | 59.6 ns |
| step | 0.7 | 9.7 ns |
| struve_H | 2, 0.7 | 5.9 µs |
| struve_L | 2, 0.7 | 6.6 µs |
| sub | 0.7, 0.7 | 9.4 ns |
| tan | 0.7 | 1.2 µs |
| tanh | 0.7 | 944.0 ns |
| tetragamma | 2.345 | 2.5 µs |
| tetragammainv | -1 | 188.9 µs |
| tri | 0.7 | 20.1 ns |
| trigamma | 2.345 | 2.4 µs |
| trigammainv | 1 | 271.4 µs |
| vercos | 0.7 | 633.7 ns |
| versin | 0.7 | 671.4 ns |
| zatahp | 2.3, 1.4 | 102.6 µs |
| zatahp (integer order) | -4, 0.75 | 43.0 µs |
| zeta | 2.345 | 78.5 µs |
| zetah | 2.3, 1.4 | 108.8 µs |
| zetainv | 2 | 2.326 ms |
| zetap | 2.345 | 76.4 µs |
| zetapinv | -1 | 5.759 ms |

### `qcomplex`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678+0.125i | 14.9 µs |
| Ei | 2.345678+0.125i | 18.6 µs |
| Li | 2.345+0.125i | 14.8 µs |
| abs | 0.7+0.125i | 158.1 ns |
| acos | 0.7+0.125i | 2.0 µs |
| acosec | 2.345+0.125i | 2.3 µs † |
| acosech | 0.7+0.125i | 2.0 µs |
| acosh | 2.345+0.125i | 2.6 µs |
| acot | 0.7+0.125i | 2.8 µs |
| acoth | 2.345+0.125i | 1.8 µs |
| add | 0.7+0.125i, 0.7+0.125i | 21.1 ns |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 1.527 ms † |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 1.109 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 1.253 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 1.618 ms |
| arccovercos | 0.5+0.125i | 2.3 µs |
| arccoversin | 0.5+0.125i | 1.8 µs |
| archacovercos | 0.5+0.125i | 945.2 ns |
| archacoversin | 0.5+0.125i | 1.1 µs |
| archavercos | 0.5+0.125i | 1.2 µs |
| archaversin | 0.5+0.125i | 992.5 ns |
| arcvercos | 0.5+0.125i | 1.9 µs |
| arcversin | 0.5+0.125i | 1.9 µs |
| arg | 0.7+0.125i | 757.6 ns |
| asec | 2.345+0.125i | 1.5 µs |
| asech | 0.7+0.125i | 2.8 µs |
| asin | 0.7+0.125i | 2.2 µs |
| asinh | 0.7+0.125i | 2.0 µs |
| atan | 0.7+0.125i | 6.1 µs † |
| atan2 | 0.5+0.125i, -0.75+0.125i | 2.5 µs |
| atanh | 0.7+0.125i | 1.6 µs |
| bessel_I | 2, 0.7+0.125i | 53.2 µs † |
| bessel_J | 2, 0.7+0.125i | 55.9 µs † |
| bessel_K | 2, 0.7+0.125i | 92.8 µs |
| bessel_Y | 2, 0.7+0.125i | 128.4 µs |
| beta | 2.3+0.125i, 4.5+0.125i | 235.8 µs † |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 307.9 µs † |
| binomial | 5+0.125i, 2+0.125i | 167.3 µs † |
| chebyshev_Tn | 2, 0.7+0.125i | 136.2 ns |
| chebyshev_Un | 2, 0.7+0.125i | 167.0 ns |
| circ | 0.7 | 31.3 ns |
| clausen | 3, 0.7+0.125i | 16.3 µs |
| clausen2 | 0.7+0.125i | 10.9 µs |
| clausen2inv | 0.5+0.125i | 313.7 µs |
| conj | 0.7+0.125i | 5.2 ns |
| cos | 0.7+0.125i | 2.1 µs |
| cosec | 0.7+0.125i | 2.3 µs |
| cosech | 0.7+0.125i | 2.3 µs |
| cosh | 0.7+0.125i | 2.2 µs |
| cot | 0.7+0.125i | 2.1 µs |
| coth | 0.7+0.125i | 2.2 µs |
| covercos | 0.7+0.125i | 2.2 µs |
| coversin | 0.7+0.125i | 2.1 µs |
| cubrt | 0.7+0.125i | 3.5 µs |
| digamma | 2.345+0.125i | 7.8 µs † |
| digammainv | 1+0.125i | 6.387 ms |
| dilog | 0.7+0.125i | 31.3 µs |
| diloginv | 0.5+0.125i | 5.811 ms |
| div | 0.7+0.125i, 0.7+0.125i | 252.4 ns |
| erf | 0.7+0.125i | 21.9 µs |
| erfc | 0.7+0.125i | 22.9 µs |
| erfcinv | 0.5+0.125i | 115.8 µs |
| erfinv | 0.5+0.125i | 110.4 µs |
| exp | 1.23456789+0.125i | 2.2 µs |
| factorialinv | 2+0.125i | 1.265 ms |
| floor | 0.7+0.125i | 45.2 ns |
| gamma | 2.345+0.125i | 116.1 µs † |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 109.6 µs † |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 105.0 µs † |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 18.2 µs |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 124.6 µs † |
| gammainv | 9.5+0.125i | 1.607 ms † |
| gammainv_m1 | 2+0.125i | 1.416 ms |
| hacovercos | 0.7+0.125i | 1.7 µs |
| hacoversin | 0.7+0.125i | 1.9 µs |
| harmonic_poly | 2, 0.7+0.125i | 273.4 ns |
| havercos | 0.7+0.125i | 2.0 µs |
| haversin | 0.7+0.125i | 1.8 µs |
| hermite_Hn | 2, 0.7+0.125i | 174.1 ns |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 17.7 µs |
| hypot | 0.7+0.125i, 1.2+0.125i | 537.0 ns |
| imag_part | 0.7+0.125i | 3.5 ns |
| inv | 0.7+0.125i | 102.7 ns |
| invE1 | 0.25+0.125i | 301.7 µs |
| invEi | 1+0.125i | 231.3 µs |
| invLi | 1+0.125i | 224.2 µs |
| invsinc | 0.5+0.125i | 3.396 ms |
| invzetah_a | 1+0.125i, 2 | 26.556 ms |
| invzetah_s | 1+0.125i, 1.5 | 147.460 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 64.1 µs |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 1.3 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 276.9 µs † |
| lambert_S (unit-circle base) | 0.001 | 457.0 µs |
| lambert_W0 | 0.7+0.125i | 19.5 µs |
| lambert_Wm1 | -0.2+0.125i | 14.3 µs |
| lambert_Wn | 1, 0.7+0.125i | 15.8 µs |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 82.1 µs |
| ldexp | 1.23456789+0.125i, 3 | 31.4 ns |
| legendre_chi | 2, 0.7+0.125i | 120.2 µs |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 241.1 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 130.8 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 488.6 µs |
| lg | 2.345678+0.125i | 1.3 µs |
| lgamma | 2.345+0.125i | 81.1 µs † |
| lgammainv | 1+0.125i | 1.410 ms |
| lgammainv_m1 | 1+0.125i | 1.363 ms |
| ln | 2.345678+0.125i | 1.3 µs |
| log | 2.345678+0.125i | 1.3 µs |
| log10 | 2.345678+0.125i | 1.6 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 293.3 µs † |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 266.4 µs † |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 292.2 µs † |
| mul | 0.7+0.125i, 0.7+0.125i | 50.0 ns |
| neg | 0.7+0.125i | 6.9 ns |
| normal_cdf | 0.7+0.125i | 22.5 µs |
| normal_logpdf | 0.7+0.125i | 147.2 ns |
| normal_logpdfinv | -2+0.125i | 3.5 µs |
| normal_pdf | 0.7+0.125i | 2.2 µs |
| normal_pdfinv | 0.125+0.125i | 5.0 µs |
| polygamma | 3, 2.345+0.125i | 12.5 µs |
| polylog | 2, 0.7+0.125i | 32.8 µs |
| polylog1 | 0.7+0.125i | 1.7 µs |
| polylog1inv | 0.5+0.125i | 9.2 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 3.1 µs |
| pow_integer | 1.23456789+0.125i, 3 | 185.8 ns |
| productlog | 0.7+0.125i | 20.9 µs |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 77.2 µs |
| real_part | 0.7+0.125i | 3.9 ns |
| rect | 0.7 | 26.6 ns |
| root | 1.2345+0.125i, 3 | 3.0 µs |
| round | 0.7+0.125i | 94.2 ns |
| roundn | 1.23456789+0.125i, 3 | 798.7 ns |
| rounds | 1.23456789+0.125i, 3 | 1.6 µs |
| sec | 0.7+0.125i | 2.0 µs |
| sech | 0.7+0.125i | 2.5 µs |
| sgn | 0.7 | 16.5 ns |
| sin | 0.567+0.125i | 1.9 µs |
| sinc | 0.7+0.125i | 2.0 µs |
| sinh | 0.7+0.125i | 2.4 µs |
| sqr | 0.7+0.125i | 61.1 ns |
| sqrt | 1.23456789+0.125i | 422.5 ns |
| step | 0.7 | 13.2 ns |
| struve_H | 2, 0.7+0.125i | 102.7 µs † |
| struve_L | 2, 0.7+0.125i | 90.3 µs |
| sub | 0.7+0.125i, 0.7+0.125i | 26.2 ns |
| tan | 0.7+0.125i | 2.3 µs |
| tanh | 0.7+0.125i | 2.6 µs |
| tetragamma | 2.345+0.125i | 14.8 µs † |
| tetragammainv | -1+0.125i | 6.080 ms |
| tri | 0.7 | 22.3 ns |
| trigamma | 2.345+0.125i | 7.7 µs † |
| trigammainv | 1+0.125i | 5.822 ms |
| vercos | 0.7+0.125i | 2.1 µs |
| versin | 0.7+0.125i | 2.0 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 239.9 µs |
| zatahp (integer order) | -4, 0.75+0.125i | 155.7 µs |
| zeta | 2.345+0.125i | 176.4 µs |
| zetah | 2.3+0.125i, 1.4+0.125i | 247.8 µs |
| zetainv | 2+0.125i | 71.059 ms |
| zetainvn | 0, 1 | 4.260 ms |
| zetap | 2.345+0.125i | 192.5 µs |
| zetapinv | -1+0.125i | 178.777 ms |

### `mpfr`

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 20.1 µs | 40.5 µs | 88.7 µs | 136.2 µs | 473.1 µs | 2.818 ms |
| Ei | 2.345678 | 16.2 µs | 44.1 µs | 94.0 µs | 131.9 µs | 470.2 µs | 2.054 ms |
| Li | 2.345 | 26.0 µs | 60.3 µs | 109.3 µs | 115.7 µs | 546.6 µs | 1.874 ms |
| abs | 0.7 | 62.5 ns | 110.4 ns | 66.1 ns | 60.8 ns | 81.0 ns | 171.7 ns |
| acos | 0.7 | 7.7 µs | 17.1 µs | 28.1 µs | 21.9 µs | 77.6 µs | 327.3 µs |
| acosec | 2.345 | 5.6 µs | 14.5 µs | 33.0 µs | 23.0 µs | 83.5 µs | 352.2 µs |
| acosech | 0.7 | 5.9 µs | 13.8 µs | 23.6 µs † | 21.7 µs | 50.5 µs | 130.0 µs |
| acosh | 2.345 | 4.7 µs | 9.4 µs | 18.1 µs | 17.0 µs | 66.4 µs | 126.4 µs |
| acot | 0.7 | 4.6 µs | 10.5 µs | 23.2 µs | 18.5 µs | 65.6 µs | 196.8 µs |
| acoth | 2.345 | 4.5 µs | 9.0 µs | 19.4 µs | 16.0 µs | 59.4 µs | 118.7 µs |
| add | 0.7, 0.7 | 137.8 ns | 141.2 ns | 149.0 ns | 119.9 ns | 149.4 ns | 283.6 ns |
| add_long | 17, 3 | 311.3 ns | 316.4 ns | 381.3 ns | 311.8 ns | 374.1 ns | 290.5 ns |
| addmul | 0.7, 0.7, 0.7 | 207.7 ns | 287.4 ns | 422.2 ns | 631.5 ns | 1.2 µs | 2.6 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 100.2 µs | 255.1 µs | 535.8 µs | 767.9 µs | 3.551 ms | 15.274 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.518 ms | 2.654 ms | 6.379 ms | 7.172 ms | 24.117 ms | 73.774 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 2.294 ms | 5.021 ms | 7.175 ms | 10.882 ms | 29.635 ms | 135.360 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 1.086 ms | 2.209 ms | 3.976 ms | 5.164 ms | 16.204 ms | 62.691 ms |
| arccovercos | 0.5 | 5.7 µs | 11.5 µs | 26.1 µs | 22.2 µs | 71.8 µs | 221.2 µs |
| arccoversin | 0.5 | 6.3 µs | 11.9 µs | 23.7 µs | 28.0 µs | 75.5 µs | 260.9 µs |
| archacovercos | 0.5 | 1.1 µs | 1.5 µs | 1.3 µs | 1.6 µs | 1.3 µs | 1.2 µs |
| archacoversin | 0.5 | 1.5 µs | 1.5 µs | 1.4 µs | 1.7 µs | 1.2 µs | 1.2 µs |
| archavercos | 0.5 | 2.2 µs | 2.4 µs | 2.0 µs | 2.3 µs | 2.1 µs | 2.2 µs |
| archaversin | 0.5 | 2.4 µs | 2.3 µs | 2.6 µs | 2.1 µs | 2.0 µs | 2.3 µs |
| arcvercos | 0.5 | 12.2 µs † | 15.6 µs | 24.3 µs | 23.7 µs | 82.4 µs | 226.8 µs |
| arcversin | 0.5 | 7.6 µs | 16.0 µs | 22.1 µs | 26.5 µs | 72.4 µs | 241.5 µs |
| arg | 0.7 | 781.3 ns | 1.0 µs | 859.8 ns | 763.4 ns | 1.0 µs | 1.0 µs |
| asec | 2.345 | 6.9 µs | 14.9 µs | 24.6 µs | 22.7 µs | 74.1 µs | 297.7 µs |
| asech | 0.7 | 4.5 µs | 12.7 µs | 20.3 µs | 14.5 µs | 52.1 µs | 137.6 µs |
| asin | 0.7 | 6.3 µs | 10.5 µs | 25.6 µs | 23.3 µs | 70.6 µs | 235.1 µs |
| asinh | 0.7 | 4.9 µs | 10.2 µs | 17.1 µs | 20.7 µs | 53.6 µs | 114.4 µs |
| atan | 0.7 | 4.1 µs | 10.2 µs | 17.0 µs | 15.4 µs | 69.2 µs | 207.4 µs |
| atan2 | 0.5, -0.75 | 5.6 µs | 15.5 µs | 23.1 µs | 25.3 µs | 64.8 µs | 212.6 µs |
| atanh | 0.7 | 5.5 µs | 9.7 µs | 19.3 µs | 12.9 µs | 47.0 µs | 152.7 µs |
| bessel_I | 2, 0.7 | 15.5 µs | 28.6 µs | 48.0 µs | 78.2 µs | 566.5 µs † | 1.405 ms |
| bessel_J | 2, 0.7 | 14.9 µs † | 27.6 µs † | 48.7 µs † | 67.2 µs † | 428.2 µs † | 1.395 ms † |
| bessel_K | 2, 0.7 | 43.5 µs | 77.9 µs | 158.1 µs | 197.0 µs | 890.6 µs | 4.588 ms |
| bessel_Y | 2, 0.7 | 37.3 µs | 107.2 µs | 179.6 µs | 205.0 µs | 861.7 µs | 3.256 ms |
| beta | 2.3, 4.5 | 118.1 µs | 235.6 µs | 432.0 µs | 581.7 µs | 2.710 ms | 10.998 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 122.8 µs | 251.7 µs | 386.8 µs | 1.493 ms † | 2.666 ms | 10.037 ms |
| binomial | 5, 2 | 3.6 µs | 3.5 µs | 3.2 µs | 3.8 µs | 2.6 µs | 2.9 µs |
| ceil | 0.7 | 52.3 ns | 47.3 ns | 51.2 ns | 40.6 ns | 41.9 ns | 41.0 ns |
| chebyshev_Tn | 2, 0.7 | 1.9 µs † | 1.3 µs | 1.5 µs | 1.4 µs | 2.9 µs | 4.7 µs |
| chebyshev_Un | 2, 0.7 | 1.2 µs | 1.2 µs | 1.2 µs | 1.4 µs | 2.2 µs | 4.7 µs |
| circ | 0.7 | 29.2 ns | 29.7 ns | 35.4 ns | 24.3 ns | 26.3 ns | 25.4 ns |
| clausen | 3, 0.7 | 21.3 µs | 46.2 µs | 68.2 µs | 97.3 µs | 388.6 µs | 1.919 ms |
| clausen2 | 0.7 | 26.6 µs | 52.8 µs | 96.1 µs | 139.4 µs | 503.0 µs | 2.290 ms |
| clausen2inv | 0.5 | 153.6 µs | 287.5 µs | 333.8 µs | 693.8 µs | 1.987 ms | 7.406 ms |
| conj | 0.7 | 54.1 ns | 70.1 ns | 72.6 ns | 53.7 ns | 91.8 ns | 168.4 ns |
| cos | 0.7 | 3.3 µs | 5.4 µs | 10.2 µs | 13.5 µs | 62.3 µs † | 161.4 µs |
| cosec | 0.7 | 2.7 µs | 6.3 µs | 13.6 µs | 15.0 µs | 69.1 µs | 154.6 µs |
| cosech | 0.7 | 2.9 µs | 6.3 µs | 12.2 µs | 18.2 µs | 64.3 µs | 212.2 µs |
| cosh | 0.7 | 3.7 µs | 6.6 µs | 10.2 µs | 17.9 µs | 71.0 µs | 165.5 µs |
| cot | 0.7 | 4.5 µs | 7.5 µs | 12.6 µs | 15.0 µs | 64.1 µs | 159.5 µs |
| coth | 0.7 | 5.6 µs | 6.8 µs | 24.3 µs † | 16.3 µs | 63.2 µs | 171.9 µs |
| covercos | 0.7 | 3.5 µs | 6.1 µs | 10.4 µs | 11.3 µs | 67.8 µs | 203.3 µs |
| coversin | 0.7 | 2.9 µs | 5.9 µs | 9.7 µs | 13.6 µs | 65.5 µs | 184.9 µs |
| cubrt | 0.7 | 1.0 µs | 1.1 µs | 2.0 µs | 1.6 µs | 3.5 µs | 9.4 µs |
| digamma | 2.345 | 31.2 µs | 99.2 µs | 173.6 µs | 244.2 µs | 666.2 µs | 2.837 ms |
| digammainv | 1 | 419.5 µs | 910.7 µs | 1.492 ms | 2.051 ms | 5.942 ms | 23.490 ms |
| dilog | 0.7 | 33.4 µs | 66.6 µs | 151.8 µs | 166.6 µs | 630.4 µs | 2.573 ms |
| diloginv | 0.5 | 127.9 µs | 226.9 µs | 448.4 µs | 479.5 µs | 1.793 ms | 6.208 ms |
| div | 0.7, 0.7 | 83.5 ns | 81.7 ns | 77.4 ns | 68.7 ns | 103.5 ns | 74.4 ns |
| erf | 0.7 | 12.0 µs | 29.4 µs | 45.5 µs | 77.4 µs | 502.0 µs | 1.950 ms |
| erfc | 0.7 | 12.9 µs | 25.8 µs | 53.3 µs | 80.9 µs | 549.7 µs | 1.918 ms |
| erfcinv | 0.5 | 51.5 µs | 108.5 µs | 167.3 µs | 251.5 µs | 990.6 µs | 5.617 ms |
| erfinv | 0.5 | 51.2 µs | 81.6 µs | 143.0 µs | 254.4 µs | 1.193 ms | 4.942 ms |
| exp | 1.23456789 | 2.9 µs | 7.6 µs | 9.0 µs | 16.8 µs | 47.2 µs | 103.2 µs |
| exp10 | 0.7 | 3.5 µs | 16.2 µs | 22.8 µs | 37.9 µs | 82.3 µs | 244.7 µs |
| exp2 | 0.7 | 3.7 µs | 12.0 µs | 27.6 µs | 41.4 µs | 83.3 µs | 245.5 µs |
| expm1 | 0.7 | 3.6 µs | 5.6 µs | 9.5 µs | 16.0 µs | 59.8 µs | 175.3 µs |
| factorialinv | 2 | 368.6 µs | 552.7 µs | 1.292 ms | 1.835 ms | 4.769 ms | 21.315 ms |
| floor | 0.7 | 45.3 ns | 41.7 ns | 102.2 ns | 43.6 ns | 39.5 ns | 55.0 ns |
| gamma | 2.345 | 37.5 µs | 76.2 µs | 163.1 µs | 269.8 µs | 931.3 µs | 3.736 ms |
| gammainc_P | 2.3, 1.4 | 119.5 µs | 196.8 µs | 491.3 µs | 541.5 µs | 2.562 ms | 8.489 ms |
| gammainc_Q | 2.3, 1.4 | 102.5 µs | 206.9 µs | 447.8 µs | 584.4 µs | 2.544 ms | 9.022 ms |
| gammainc_lower | 2.3, 1.4 | 62.4 µs | 144.1 µs | 263.0 µs | 394.8 µs | 1.148 ms | 5.132 ms |
| gammainc_upper | 2.3, 1.4 | 97.7 µs | 219.2 µs | 375.7 µs | 474.1 µs | 2.269 ms | 9.113 ms |
| gammainv | 9.5 | 282.1 µs | 563.2 µs | 1.120 ms | 1.187 ms | 5.603 ms | 21.376 ms |
| gammainv_m1 | 2 | 389.6 µs | 514.5 µs | 1.263 ms | 1.442 ms | 5.154 ms | 21.882 ms |
| hacovercos | 0.7 | 3.3 µs | 5.6 µs | 11.3 µs | 15.4 µs | 59.7 µs | 161.8 µs |
| hacoversin | 0.7 | 3.6 µs | 5.9 µs | 10.3 µs | 12.4 µs | 59.7 µs | 158.7 µs |
| harmonic_poly | 2, 0.7 | 3.9 µs | 2.8 µs | 4.7 µs | 3.6 µs | 14.7 µs † | 9.1 µs |
| havercos | 0.7 | 3.0 µs | 4.0 µs | 8.6 µs | 14.3 µs | 59.6 µs | 226.4 µs |
| haversin | 0.7 | 3.2 µs | 5.3 µs | 9.9 µs | 11.9 µs | 62.2 µs | 161.9 µs |
| hermite_Hn | 2, 0.7 | 1.2 µs | 1.4 µs | 1.5 µs | 1.5 µs | 2.5 µs | 5.4 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 28.0 µs | 58.7 µs | 102.3 µs | 146.5 µs | 583.0 µs | 2.636 ms |
| hypot | 0.7, 1.2 | 327.5 ns | 761.9 ns | 845.0 ns | 1.3 µs | 2.9 µs | 7.4 µs |
| imag_part | 0.7 | 8.8 ns | 7.4 ns | 6.7 ns | 7.7 ns | 7.5 ns | 7.4 ns |
| inv | 0.7 | 501.0 ns | 475.5 ns | 701.0 ns | 825.9 ns | 1.7 µs | 5.1 µs |
| invE1 | 0.25 | 110.2 µs | 160.5 µs | 436.3 µs | 425.8 µs | 1.257 ms | 4.990 ms |
| invEi | 1 | 79.4 µs | 151.6 µs | 396.2 µs | 353.7 µs | 1.325 ms | 5.091 ms |
| invLi | 1 | 146.3 µs | 261.9 µs | 520.8 µs † | 729.2 µs | 2.223 ms | 9.147 ms |
| invsinc | 0.5 | 39.1 µs | 53.6 µs | 103.9 µs | 94.8 µs | 394.7 µs | 938.5 µs |
| invzetah_a | 1, 2 | 455.6 µs | 1.206 ms | 2.265 ms † | 3.065 ms | 8.485 ms | 28.596 ms |
| invzetah_s | 1, 1.5 | 11.313 ms | 20.671 ms | 40.684 ms | 58.144 ms | 254.593 ms | 1.165 s |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 46.5 µs | 57.8 µs | 71.2 µs | 87.1 µs | 277.7 µs | 860.4 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 2.1 µs | 2.0 µs | 1.8 µs | 1.8 µs | 1.9 µs | 2.1 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 159.1 µs † | 342.9 µs † | 509.2 µs † | 724.6 µs † | 1.930 ms † | 7.002 ms † |
| lambert_S (unit-circle base) | 0.001 | 14.990 ms † | 31.355 ms † | 56.796 ms † | 83.619 ms † | 247.002 ms † | 723.863 ms † |
| lambert_W0 | 0.7 | 30.7 µs | 49.1 µs | 59.3 µs | 99.2 µs | 284.1 µs | 728.5 µs |
| lambert_Wm1 | -0.2 | 34.0 µs | 53.9 µs | 67.6 µs | 110.6 µs | 324.1 µs | 768.7 µs |
| lambert_Wn | 1, 0.7 | 61.5 µs | 130.6 µs | 143.6 µs | 302.5 µs | 627.9 µs | 3.217 ms † |
| lauricella_F | 0.5, 0.3, 2.5 | 842.9 µs | 1.949 ms | 2.676 ms | 4.434 ms | 15.212 ms | 50.411 ms |
| ldexp | 1.23456789, 3 | 71.7 ns | 240.7 ns | 73.6 ns | 107.9 ns | 122.5 ns | 244.3 ns |
| legendre_chi | 2, 0.7 | 184.5 µs † | 413.6 µs † | 531.6 µs † | 752.6 µs † | 2.598 ms † | 10.934 ms † |
| lerch_phi | 0.3, 2, 1.4 | 53.1 µs | 3.6 µs | 2.5 µs | 2.5 µs | 2.2 µs | 2.8 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 33.9 µs | 24.9 µs | 25.0 µs | 22.5 µs | 25.3 µs | 25.2 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 32.5 µs | 37.1 µs | 25.9 µs | 26.1 µs | 35.0 µs | 27.8 µs |
| lg | 2.345678 | 4.3 µs | 9.3 µs | 16.8 µs | 22.1 µs | 44.5 µs | 132.3 µs |
| lgamma | 2.345 | 44.5 µs † | 97.8 µs | 157.9 µs | 195.2 µs | 929.8 µs | 4.359 ms |
| lgammainv | 1 | 299.7 µs | 760.4 µs | 1.051 ms | 1.725 ms | 4.633 ms | 24.345 ms |
| lgammainv_m1 | 1 | 357.6 µs | 643.6 µs | 1.180 ms | 1.569 ms | 4.781 ms | 21.791 ms |
| ln | 2.345678 | 4.5 µs | 9.9 µs | 20.6 µs | 18.8 µs | 47.0 µs | 149.1 µs |
| log | 2.345678 | 3.6 µs | 8.6 µs | 19.6 µs † | 21.3 µs | 47.5 µs | 136.4 µs |
| log10 | 2.345678 | 4.1 µs | 10.3 µs | 22.0 µs | 19.9 µs | 54.7 µs | 147.5 µs |
| log1p | 0.7 | 3.9 µs | 10.5 µs | 18.0 µs | 16.2 µs | 53.7 µs | 132.6 µs |
| log2 | 2.345678 | 3.9 µs | 11.2 µs | 18.0 µs | 19.1 µs | 53.1 µs | 144.7 µs |
| logbeta | 2.3, 4.5 | 494.2 µs † | 269.7 µs | 411.7 µs | 725.4 µs | 2.279 ms | 12.793 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 124.7 µs | 245.3 µs | 332.7 µs | 1.196 ms † | 2.327 ms | 10.173 ms |
| lommel_S | 0.5, 0.7, 1.2 | 27.7 µs | 70.7 µs | 102.1 µs | 378.9 µs † | 1.690 ms † | 7.441 ms † |
| mul | 0.7, 0.7 | 114.6 ns | 155.7 ns | 247.4 ns | 334.1 ns | 1.1 µs | 2.7 µs |
| mul_long | 17, 3 | 380.1 ns | 277.0 ns | 290.9 ns | 360.4 ns | 318.1 ns | 370.1 ns |
| mul_pow10 | 1.23456789, 3 | 156.0 ns | 140.9 ns | 180.5 ns | 164.3 ns | 185.0 ns | 291.5 ns |
| neg | 0.7 | 69.1 ns | 69.2 ns | 74.8 ns | 79.2 ns | 95.1 ns | 181.1 ns |
| normal_cdf | 0.7 | 5.4 µs | 13.7 µs | 31.5 µs | 71.3 µs | 526.0 µs | 2.128 ms |
| normal_logpdf | 0.7 | 189.3 ns | 253.9 ns | 297.2 ns | 321.8 ns | 741.4 ns | 2.0 µs |
| normal_logpdfinv | -2 | 406.8 ns | 700.0 ns | 1.7 µs | 1.8 µs | 2.9 µs | 4.9 µs |
| normal_pdf | 0.7 | 4.3 µs | 7.4 µs | 10.2 µs | 15.6 µs | 46.5 µs | 117.7 µs |
| normal_pdfinv | 0.125 | 1.9 µs | 2.0 µs | 2.4 µs | 2.5 µs | 3.7 µs | 6.4 µs |
| polygamma | 3, 2.345 | 53.0 µs | 756.4 µs † | 351.6 µs | 538.8 µs | 1.399 ms | 6.374 ms |
| polylog | 2, 0.7 | 42.2 µs | 90.5 µs | 165.1 µs | 185.4 µs | 579.6 µs | 2.706 ms |
| polylog1 | 0.7 | 5.0 µs | 7.4 µs | 22.8 µs | 16.5 µs | 47.7 µs | 132.6 µs |
| polylog1inv | 0.5 | 3.5 µs | 4.3 µs | 8.1 µs | 8.9 µs | 23.3 µs | 48.3 µs |
| pow | 1.23456789, 3.5 | 6.7 µs | 8.1 µs | 10.1 µs | 8.9 µs | 13.4 µs | 34.4 µs |
| pow10 | 3 | 64.3 ns | 82.4 ns | 63.8 ns | 162.0 ns | 68.1 ns | 64.5 ns |
| pow_int | 1.23456789, 3 | 2.0 µs † | 1.9 µs † | 2.5 µs † | 4.3 µs † | 6.0 µs † | 12.8 µs † |
| pow_integer | 1.23456789, 3 | 3.3 µs | 4.7 µs | 4.8 µs | 4.5 µs | 8.3 µs | 14.8 µs |
| productlog | 0.7 | 24.1 µs | 44.3 µs | 57.5 µs | 134.1 µs | 247.4 µs | 541.5 µs |
| qdigamma | 0.5, 2.3 | 587.2 µs | 1.213 ms | 1.995 ms | 2.780 ms | 13.330 ms | 76.914 ms |
| real_part | 0.7 | 71.1 ns | 65.2 ns | 54.7 ns | 54.8 ns | 80.7 ns | 206.7 ns |
| rect | 0.7 | 28.2 ns | 49.7 ns | 31.4 ns | 33.4 ns | 28.8 ns | 26.8 ns |
| root | 1.2345, 3 | 1.7 µs | 1.9 µs | 1.8 µs | 2.2 µs | 7.8 µs † | 11.1 µs |
| round | 0.7 | 50.6 ns | 57.4 ns | 42.5 ns | 41.7 ns | 44.4 ns | 49.0 ns |
| roundn | 1.23456789, 3 | 388.8 ns | 504.3 ns | 588.3 ns | 559.1 ns | 676.1 ns | 1.1 µs |
| rounds | 1.23456789, 3 | 677.1 ns | 946.4 ns | 958.9 ns | 785.2 ns | 1.2 µs | 1.7 µs |
| sec | 0.7 | 3.9 µs | 5.5 µs | 10.1 µs | 13.4 µs | 67.2 µs † | 184.8 µs |
| sech | 0.7 | 4.0 µs | 6.8 µs | 8.0 µs | 13.7 µs | 71.1 µs | 176.0 µs |
| sgn | 0.7 | 30.3 ns | 24.4 ns | 21.5 ns | 27.6 ns | 20.8 ns | 22.0 ns |
| sin | 0.567 | 2.4 µs | 5.9 µs | 9.7 µs | 17.5 µs | 68.9 µs | 183.3 µs |
| sinc | 0.7 | 5.3 µs | 9.0 µs | 12.5 µs | 18.3 µs | 65.7 µs | 182.0 µs |
| sincos | 0.7 | 2.6 µs | 5.0 µs | 8.0 µs | 12.8 µs | 65.1 µs | 175.0 µs |
| sinh | 0.7 | 2.6 µs | 6.9 µs | 9.7 µs | 17.7 µs | 63.4 µs | 183.8 µs |
| sinhcosh | 0.7 | 2.9 µs | 5.8 µs | 8.7 µs | 12.8 µs | 67.3 µs | 152.2 µs |
| sqr | 0.7 | 113.8 ns | 153.5 ns | 212.5 ns | 322.9 ns | 725.9 ns | 1.7 µs |
| sqrt | 1.23456789 | 241.3 ns | 419.8 ns | 784.3 ns | 805.8 ns | 1.7 µs | 3.5 µs |
| step | 0.7 | 20.3 ns | 25.0 ns | 25.2 ns | 23.8 ns | 21.1 ns | 19.2 ns |
| struve_H | 2, 0.7 | 18.2 µs | 31.8 µs | 44.8 µs | 88.6 µs | 343.2 µs | 1.959 ms |
| struve_L | 2, 0.7 | 16.4 µs | 31.8 µs | 44.2 µs | 92.3 µs | 340.3 µs | 1.323 ms |
| sub | 0.7, 0.7 | 91.0 ns | 82.1 ns | 86.3 ns | 85.7 ns | 87.9 ns | 132.0 ns |
| submul | 0.7, 0.7, 0.7 | 202.2 ns | 314.7 ns | 354.2 ns | 416.9 ns | 1.4 µs | 2.5 µs |
| tan | 0.7 | 3.7 µs | 7.7 µs | 9.7 µs | 15.6 µs | 60.8 µs | 180.4 µs |
| tanh | 0.7 | 4.1 µs | 9.5 µs † | 9.0 µs | 17.1 µs | 65.8 µs | 169.3 µs |
| tetragamma | 2.345 | 84.1 µs † | 171.2 µs | 221.2 µs | 337.3 µs | 1.091 ms | 4.566 ms |
| tetragammainv | -1 | 407.3 µs | 887.9 µs | 1.295 ms | 3.037 ms | 6.426 ms | 21.614 ms |
| tri | 0.7 | 138.6 ns | 149.8 ns | 180.2 ns | 157.1 ns | 198.9 ns | 342.4 ns |
| trigamma | 2.345 | 36.1 µs | 114.7 µs | 206.9 µs | 321.2 µs | 891.4 µs | 3.556 ms |
| trigammainv | 1 | 586.5 µs | 919.2 µs | 1.799 ms | 2.330 ms | 7.366 ms | 28.455 ms |
| vercos | 0.7 | 2.9 µs | 5.0 µs | 8.4 µs | 12.6 µs | 64.8 µs | 152.4 µs |
| versin | 0.7 | 2.8 µs | 4.3 µs | 8.3 µs | 12.4 µs | 82.5 µs | 160.5 µs |
| zatahp | 2.3, 1.4 | 86.5 µs | 207.3 µs | 283.8 µs | 342.5 µs | 1.314 ms | 4.745 ms |
| zatahp (integer order) | -4, 0.75 | 81.1 µs | 159.8 µs | 182.6 µs | 223.5 µs | 914.4 µs | 3.629 ms |
| zeta | 2.345 | 208.5 µs | 248.5 µs | 502.2 µs | 928.3 µs | 4.445 ms | 18.815 ms |
| zeta_pair | 2.345 | 362.6 µs | 497.9 µs | 809.8 µs | 1.349 ms | 4.483 ms | 24.485 ms |
| zetah | 2.3, 1.4 | 46.2 µs | 92.4 µs | 116.2 µs | 165.4 µs | 733.2 µs | 2.772 ms |
| zetainv | 2 | 3.125 ms | 5.377 ms | 10.143 ms | 16.016 ms | 67.825 ms | 319.451 ms |
| zetainvn | 0, 1 | 6.379 ms | 23.420 ms | 44.475 ms | 65.791 ms | 288.542 ms | 1.470 s |
| zetap | 2.345 | 329.8 µs | 401.7 µs | 747.8 µs | 1.203 ms | 4.853 ms | 22.100 ms |
| zetapinv | -1 | 9.326 ms | 22.384 ms | 30.753 ms | 58.470 ms | 190.552 ms | 986.338 ms |

### `mpc`

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 47.1 µs | 96.1 µs | 200.7 µs | 299.0 µs | 1.011 ms | 4.652 ms |
| Ei | 2.345678+0.125i | 47.2 µs | 98.6 µs | 202.8 µs | 306.2 µs | 1.037 ms | 5.052 ms |
| Li | 2.345+0.125i | 62.1 µs | 136.7 µs | 308.3 µs | 387.6 µs | 1.479 ms | 6.736 ms |
| abs | 0.7+0.125i | 379.8 ns | 1.1 µs | 1.3 µs | 1.7 µs | 2.4 µs | 4.9 µs |
| acos | 0.7+0.125i | 14.3 µs | 26.8 µs | 49.9 µs | 51.7 µs | 138.0 µs | 414.7 µs |
| acosec | 2.345+0.125i | 28.8 µs | 62.7 µs | 136.9 µs | 122.2 µs | 288.4 µs | 1.015 ms |
| acosech | 0.7+0.125i | 15.0 µs | 28.6 µs | 54.5 µs | 55.1 µs | 171.1 µs | 459.4 µs |
| acosh | 2.345+0.125i | 33.6 µs | 71.7 µs | 119.8 µs | 128.5 µs † | 330.5 µs | 1.076 ms † |
| acot | 0.7+0.125i | 13.8 µs | 23.4 µs | 46.5 µs | 245.2 µs † | 124.0 µs | 505.1 µs |
| acoth | 2.345+0.125i | 28.3 µs | 62.2 µs | 133.4 µs † | 127.9 µs | 350.5 µs | 1.021 ms |
| add | 0.7+0.125i, 0.7+0.125i | 564.6 ns | 553.7 ns | 511.2 ns | 503.8 ns | 569.8 ns | 866.0 ns |
| add_long | 17+0.125i, 3 | 493.8 ns | 439.4 ns | 465.0 ns | 430.9 ns | 422.1 ns | 370.6 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1.5 µs | 1.6 µs | 1.9 µs | 1.9 µs | 2.5 µs | 4.7 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 3.223 ms † | 7.152 ms † | 14.773 ms † | 27.746 ms † | 73.785 ms † | 334.921 ms † |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 5.617 ms | 10.107 ms | 17.621 ms | 34.090 ms | 78.709 ms | 345.943 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 6.419 ms | 10.566 ms | 19.711 ms | 27.749 ms | 87.687 ms | 392.727 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 4.572 ms | 10.043 ms | 18.758 ms | 27.819 ms | 113.317 ms | 506.560 ms |
| arccovercos | 0.5+0.125i | 13.9 µs | 24.1 µs | 44.3 µs | 43.8 µs | 149.9 µs | 413.9 µs |
| arccoversin | 0.5+0.125i | 12.8 µs | 26.9 µs | 55.3 µs | 44.7 µs | 133.5 µs | 414.2 µs |
| archacovercos | 0.5+0.125i | 26.4 µs † | 50.8 µs † | 94.6 µs † | 87.3 µs † | 189.6 µs † | 630.1 µs † |
| archacoversin | 0.5+0.125i | 34.7 µs † | 47.2 µs † | 67.6 µs † | 89.9 µs † | 210.4 µs † | 623.0 µs † |
| archavercos | 0.5+0.125i | 41.1 µs † | 59.9 µs † | 78.0 µs † | 99.2 µs † | 226.0 µs † | 654.6 µs † |
| archaversin | 0.5+0.125i | 32.7 µs † | 55.8 µs † | 88.2 µs † | 120.5 µs † | 222.9 µs † | 641.0 µs † |
| arcvercos | 0.5+0.125i | 15.8 µs | 22.9 µs | 38.7 µs | 58.0 µs | 139.4 µs | 394.0 µs |
| arcversin | 0.5+0.125i | 14.3 µs | 26.0 µs | 45.5 µs | 43.2 µs | 175.7 µs | 431.3 µs |
| arg | 0.7+0.125i | 4.2 µs | 9.8 µs | 21.2 µs | 18.7 µs | 89.3 µs | 243.1 µs |
| asec | 2.345+0.125i | 39.4 µs | 61.8 µs | 145.4 µs | 118.0 µs | 340.4 µs | 1.122 ms |
| asech | 0.7+0.125i | 13.3 µs | 21.6 µs | 37.0 µs | 45.8 µs | 145.1 µs | 420.7 µs |
| asin | 0.7+0.125i | 13.9 µs | 26.2 µs | 42.4 µs | 40.0 µs | 153.6 µs | 423.1 µs |
| asinh | 0.7+0.125i | 13.0 µs | 31.1 µs | 63.0 µs | 51.3 µs | 186.6 µs | 469.3 µs |
| atan | 0.7+0.125i | 11.5 µs | 27.5 µs | 52.5 µs | 42.9 µs | 127.1 µs | 474.6 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 33.9 µs | 66.4 µs | 103.6 µs | 121.6 µs | 272.2 µs | 858.5 µs |
| atanh | 0.7+0.125i | 11.4 µs | 27.7 µs | 41.0 µs | 41.3 µs | 155.6 µs | 415.3 µs |
| bessel_I | 2, 0.7+0.125i | 89.6 µs | 132.6 µs | 180.2 µs | 239.5 µs | 1.907 ms † | 4.150 ms |
| bessel_J | 2, 0.7+0.125i | 68.6 µs | 110.8 µs | 177.7 µs | 270.1 µs | 1.024 ms | 4.312 ms |
| bessel_K | 2, 0.7+0.125i | 176.9 µs | 297.1 µs | 578.4 µs | 1.146 ms | 2.758 ms | 13.721 ms |
| bessel_Y | 2, 0.7+0.125i | 174.8 µs | 380.8 µs | 581.0 µs | 912.0 µs | 2.817 ms | 11.711 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 348.9 µs | 781.2 µs | 1.246 ms | 1.658 ms | 7.329 ms | 25.990 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 445.3 µs | 950.2 µs | 1.303 ms | 1.993 ms | 6.854 ms | 23.116 ms |
| binomial | 5+0.125i, 2+0.125i | 91.3 µs | 84.8 µs | 91.2 µs | 110.5 µs | 152.7 µs | 171.6 µs |
| ceil | 0.7+0.125i | 98.0 ns | 87.6 ns | 102.6 ns | 85.5 ns | 97.6 ns | 71.6 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.5 µs | 2.7 µs | 2.7 µs | 3.1 µs | 4.4 µs | 6.5 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.8 µs | 2.8 µs | 2.8 µs | 3.3 µs | 5.7 µs | 6.8 µs |
| circ | 0.7 | 136.9 ns | 136.5 ns | 125.7 ns | 142.5 ns | 173.5 ns | 129.6 ns |
| clausen | 3, 0.7+0.125i | 73.2 µs | 160.4 µs | 325.4 µs | 543.2 µs | 2.757 ms | 9.604 ms |
| clausen2 | 0.7+0.125i | 55.6 µs | 128.8 µs | 267.3 µs | 344.5 µs | 1.552 ms | 6.374 ms |
| clausen2inv | 0.5+0.125i | 348.9 µs | 725.0 µs | 1.106 ms | 1.262 ms | 3.731 ms | 16.745 ms |
| conj | 0.7+0.125i | 218.1 ns | 178.8 ns | 248.5 ns | 219.0 ns | 356.5 ns | 341.0 ns |
| cos | 0.7+0.125i | 7.0 µs | 9.6 µs | 15.4 µs | 23.0 µs | 75.0 µs | 195.6 µs |
| cosec | 0.7+0.125i | 6.6 µs | 14.5 µs | 17.5 µs | 25.9 µs | 96.3 µs | 224.5 µs |
| cosech | 0.7+0.125i | 7.2 µs | 14.2 µs | 18.0 µs | 30.5 µs | 98.8 µs | 239.9 µs |
| cosh | 0.7+0.125i | 6.0 µs | 30.6 µs † | 15.2 µs | 23.9 µs | 100.3 µs | 209.1 µs |
| cot | 0.7+0.125i | 10.0 µs | 16.5 µs | 20.1 µs | 35.0 µs | 104.9 µs | 265.3 µs |
| coth | 0.7+0.125i | 9.0 µs | 16.6 µs | 19.5 µs | 124.4 µs † | 100.2 µs | 276.8 µs |
| covercos | 0.7+0.125i | 5.8 µs | 12.5 µs | 15.9 µs | 21.4 µs | 88.4 µs | 204.5 µs |
| coversin | 0.7+0.125i | 7.0 µs | 12.0 µs | 19.1 µs | 24.4 µs | 90.4 µs | 228.2 µs |
| cubrt | 0.7+0.125i | 35.1 µs | 84.2 µs | 120.6 µs | 182.3 µs | 632.9 µs | 1.516 ms |
| digamma | 2.345+0.125i | 182.0 µs | 361.4 µs | 629.2 µs | 615.0 µs | 2.387 ms | 8.063 ms |
| digammainv | 1+0.125i | 5.765 ms | 8.607 ms | 8.747 ms | 9.944 ms | 20.280 ms | 57.310 ms |
| dilog | 0.7+0.125i | 60.0 µs | 132.9 µs | 283.1 µs | 351.3 µs | 1.245 ms | 4.835 ms |
| diloginv | 0.5+0.125i | 4.296 ms | 5.967 ms | 6.271 ms | 7.157 ms | 16.082 ms | 42.639 ms |
| div | 0.7+0.125i, 0.7+0.125i | 1.6 µs | 1.8 µs | 1.7 µs | 2.1 µs | 3.3 µs | 5.7 µs |
| erf | 0.7+0.125i | 41.8 µs | 93.2 µs | 211.7 µs | 375.1 µs | 1.085 ms | 5.035 ms |
| erfc | 0.7+0.125i | 42.7 µs | 91.3 µs | 178.4 µs | 402.0 µs | 1.227 ms | 5.309 ms |
| erfcinv | 0.5+0.125i | 176.8 µs | 391.7 µs | 553.2 µs | 907.4 µs | 2.641 ms | 11.524 ms |
| erfinv | 0.5+0.125i | 179.5 µs | 378.4 µs | 562.3 µs | 758.0 µs | 2.648 ms | 12.372 ms |
| exp | 1.23456789+0.125i | 7.1 µs | 9.5 µs | 16.6 µs | 23.6 µs | 70.5 µs | 149.9 µs |
| exp10 | 0.7+0.125i | 18.1 µs | 25.7 µs | 51.1 µs | 72.1 µs | 204.2 µs | 535.1 µs |
| exp2 | 0.7+0.125i | 18.0 µs | 26.7 µs | 50.6 µs | 80.1 µs | 224.7 µs | 558.8 µs |
| expm1 | 0.7+0.125i | 17.6 µs † | 11.7 µs | 19.8 µs | 29.4 µs | 68.3 µs | 167.7 µs |
| factorialinv | 2+0.125i | 2.030 ms | 3.038 ms | 4.609 ms | 7.738 ms | 25.649 ms | 85.395 ms |
| floor | 0.7+0.125i | 95.7 ns | 79.5 ns | 95.6 ns | 73.1 ns | 100.6 ns | 92.5 ns |
| gamma | 2.345+0.125i | 165.4 µs | 260.6 µs | 579.2 µs | 693.9 µs | 2.310 ms | 9.729 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 380.6 µs | 676.6 µs | 1.269 ms | 1.835 ms | 6.340 ms | 24.843 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 335.4 µs | 751.7 µs | 1.072 ms | 1.566 ms | 5.743 ms | 25.386 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 192.3 µs | 407.4 µs | 682.3 µs | 863.6 µs | 4.155 ms | 33.826 ms † |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 416.1 µs | 873.7 µs | 1.167 ms | 1.736 ms | 7.208 ms | 27.375 ms |
| gammainv | 9.5+0.125i | 1.924 ms | 3.114 ms | 3.490 ms | 8.256 ms † | 17.076 ms | 93.276 ms † |
| gammainv_m1 | 2+0.125i | 2.364 ms | 3.587 ms | 3.633 ms | 6.501 ms | 20.771 ms | 97.325 ms |
| hacovercos | 0.7+0.125i | 7.4 µs | 11.3 µs | 17.5 µs | 28.9 µs | 81.2 µs | 221.0 µs |
| hacoversin | 0.7+0.125i | 6.2 µs | 13.8 µs | 17.7 µs | 26.7 µs | 82.2 µs | 233.3 µs |
| harmonic_poly | 2, 0.7+0.125i | 7.8 µs | 7.3 µs | 10.6 µs | 10.0 µs | 10.8 µs | 15.3 µs |
| havercos | 0.7+0.125i | 8.3 µs | 10.9 µs | 17.8 µs | 26.9 µs | 82.4 µs | 230.7 µs |
| haversin | 0.7+0.125i | 7.3 µs | 11.5 µs | 16.9 µs | 23.3 µs | 80.2 µs | 242.2 µs |
| hermite_Hn | 2, 0.7+0.125i | 2.9 µs | 2.4 µs | 2.6 µs | 3.7 µs | 4.2 µs | 7.4 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 59.1 µs | 90.8 µs | 174.4 µs | 237.9 µs | 873.8 µs | 4.231 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 2.1 µs | 2.4 µs | 2.4 µs | 2.8 µs | 4.3 µs | 8.8 µs |
| imag_part | 0.7+0.125i | 104.6 ns | 85.5 ns | 94.5 ns | 107.5 ns | 89.7 ns | 101.9 ns |
| inv | 0.7+0.125i | 2.4 µs † | 2.8 µs † | 2.5 µs | 3.7 µs † | 6.2 µs | 14.1 µs |
| invE1 | 0.25+0.125i | 572.4 µs | 1.235 ms | 2.478 ms | 4.313 ms | 17.214 ms | 89.078 ms |
| invEi | 1+0.125i | 442.7 µs | 1.063 ms | 1.997 ms | 3.437 ms | 13.506 ms | 66.974 ms |
| invLi | 1+0.125i | 510.2 µs | 889.9 µs | 1.900 ms | 3.666 ms | 14.404 ms | 79.548 ms |
| invsinc | 0.5+0.125i | 3.927 ms | 3.759 ms | 6.363 ms | 11.287 ms | 34.179 ms | 147.924 ms |
| invzetah_a | 1+0.125i, 2 | 22.326 ms | 29.295 ms | 41.829 ms | 45.002 ms | 91.230 ms | 251.663 ms |
| invzetah_s | 1+0.125i, 1.5 | 107.232 ms | 148.881 ms | 229.064 ms | 365.736 ms | 1.142 s | 5.097 s |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 224.3 µs | 312.3 µs | 497.6 µs | 949.7 µs | 2.535 ms | 7.778 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 11.9 µs | 12.6 µs | 10.8 µs | 14.9 µs | 12.6 µs | 12.6 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 438.8 µs | 946.8 µs † | 1.736 ms † | 2.834 ms | 9.794 ms † | 34.596 ms † |
| lambert_S (unit-circle base) | 0.001 | 13.815 ms † | 25.584 ms † | 66.380 ms † | 82.291 ms † | 223.523 ms † | 683.683 ms † |
| lambert_W0 | 0.7+0.125i | 46.7 µs | 92.2 µs | 105.8 µs | 216.1 µs | 499.2 µs | 1.632 ms |
| lambert_Wm1 | -0.2+0.125i | 53.2 µs | 98.2 µs | 112.6 µs | 268.1 µs | 532.1 µs | 2.196 ms † |
| lambert_Wn | 1, 0.7+0.125i | 52.9 µs | 105.3 µs | 122.3 µs | 278.0 µs | 554.5 µs | 2.739 ms † |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 2.702 ms | 7.979 ms | 10.210 ms | 16.422 ms | 59.687 ms | 293.655 ms |
| ldexp | 1.23456789+0.125i, 3 | 1.1 µs | 770.8 ns | 655.4 ns | 974.5 ns | 878.6 ns | 1.1 µs † |
| legendre_chi | 2, 0.7+0.125i | 327.9 µs † | 592.1 µs † | 1.098 ms † | 1.330 ms † | 5.280 ms † | 30.926 ms † |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 185.0 µs | 2.6 µs | 3.2 µs | 2.9 µs | 3.0 µs | 4.1 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 48.6 µs | 46.3 µs | 45.0 µs | 53.3 µs | 47.4 µs | 51.8 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 132.1 µs | 301.5 µs † | 353.5 µs † | 546.0 µs † | 4.284 ms † | 4.1 µs |
| lg | 2.345678+0.125i | 11.2 µs | 22.8 µs | 44.8 µs | 46.0 µs | 161.4 µs | 490.5 µs |
| lgamma | 2.345+0.125i | 153.3 µs | 225.3 µs | 399.4 µs | 640.9 µs | 2.204 ms | 8.358 ms |
| lgammainv | 1+0.125i | 2.231 ms | 3.080 ms | 4.128 ms | 6.365 ms | 20.839 ms | 86.195 ms |
| lgammainv_m1 | 1+0.125i | 2.048 ms | 2.868 ms | 4.842 ms | 6.048 ms | 23.259 ms | 89.589 ms |
| ln | 2.345678+0.125i | 11.5 µs | 27.6 µs | 45.4 µs | 42.4 µs | 131.9 µs | 476.8 µs |
| log | 2.345678+0.125i | 10.6 µs | 22.6 µs | 52.0 µs | 41.7 µs | 120.6 µs | 479.8 µs |
| log10 | 2.345678+0.125i | 11.9 µs | 23.0 µs | 53.7 µs | 45.3 µs | 125.0 µs | 448.7 µs |
| log1p | 0.7+0.125i | 24.9 µs † | 35.1 µs | 53.2 µs | 52.1 µs | 158.7 µs | 443.4 µs |
| log2 | 2.345678+0.125i | 12.2 µs | 29.9 µs | 45.1 µs | 48.5 µs | 122.6 µs | 458.7 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 399.0 µs | 706.7 µs | 1.206 ms | 1.590 ms | 5.968 ms | 24.995 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 1.301 ms † | 825.9 µs | 1.275 ms | 1.777 ms | 6.422 ms | 17.340 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 469.9 µs † | 804.7 µs † | 1.414 ms | 2.022 ms † | 7.515 ms † | 30.303 ms † |
| mul | 0.7+0.125i, 0.7+0.125i | 1.1 µs | 1.3 µs | 1.5 µs | 1.4 µs | 2.2 µs | 4.0 µs |
| mul_long | 17+0.125i, 3 | 544.5 ns | 607.8 ns | 553.7 ns | 554.4 ns | 729.7 ns | 1.0 µs † |
| mul_pow10 | 1.23456789+0.125i, 3 | 288.3 ns | 302.4 ns | 290.8 ns | 422.1 ns | 481.2 ns | 707.4 ns |
| neg | 0.7+0.125i | 229.6 ns | 216.2 ns | 221.8 ns | 234.7 ns | 350.3 ns | 479.2 ns |
| normal_cdf | 0.7+0.125i | 36.8 µs | 90.3 µs | 182.7 µs | 279.1 µs | 1.112 ms | 4.726 ms |
| normal_logpdf | 0.7+0.125i | 1.4 µs | 1.3 µs | 2.0 µs | 2.0 µs | 3.3 µs | 4.2 µs |
| normal_logpdfinv | -2+0.125i | 3.0 µs | 2.9 µs | 3.3 µs | 4.2 µs | 9.6 µs | 15.1 µs |
| normal_pdf | 0.7+0.125i | 12.7 µs | 13.4 µs | 24.6 µs | 36.8 µs | 110.0 µs | 289.9 µs |
| normal_pdfinv | 0.125+0.125i | 4.2 µs | 4.0 µs | 5.0 µs | 7.2 µs | 10.9 µs | 24.1 µs |
| polygamma | 3, 2.345+0.125i | 179.5 µs | 457.9 µs | 793.9 µs | 868.7 µs | 5.253 ms | 27.920 ms |
| polylog | 2, 0.7+0.125i | 73.4 µs | 138.0 µs | 260.0 µs | 384.3 µs | 1.275 ms | 5.544 ms |
| polylog1 | 0.7+0.125i | 10.4 µs | 24.1 µs | 40.8 µs | 47.8 µs | 137.7 µs | 501.2 µs |
| polylog1inv | 0.5+0.125i | 8.0 µs | 14.3 µs | 19.2 µs | 22.1 µs | 24.6 µs | 73.8 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 74.8 µs † | 142.2 µs † | 698.2 µs † | 216.2 µs † | 445.7 µs | 1.714 ms |
| pow10 | 3 | 101.7 ns | 96.9 ns | 78.0 ns | 89.9 ns | 113.7 ns | 97.1 ns |
| pow_int | 1.23456789+0.125i, 3 | 8.9 µs † | 9.3 µs | 10.7 µs | 10.6 µs | 18.0 µs | 32.6 µs |
| pow_integer | 1.23456789+0.125i, 3 | 12.2 µs | 11.1 µs | 10.9 µs | 13.0 µs | 21.1 µs | 33.9 µs |
| productlog | 0.7+0.125i | 42.4 µs | 92.9 µs | 110.3 µs | 211.2 µs | 3.270 ms † | 1.379 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 6.243 ms | 10.153 ms | 19.044 ms | 26.971 ms | 86.089 ms | 391.576 ms |
| real_part | 0.7+0.125i | 109.2 ns | 94.1 ns | 90.3 ns | 92.6 ns | 139.6 ns | 210.2 ns |
| rect | 0.7 | 110.0 ns | 145.5 ns | 124.6 ns | 131.5 ns | 170.4 ns | 141.1 ns |
| root | 1.2345+0.125i, 3 | 43.9 µs | 91.5 µs | 185.2 µs | 202.3 µs | 545.6 µs | 1.512 ms |
| round | 0.7+0.125i | 102.4 ns | 100.0 ns | 82.7 ns | 86.0 ns | 83.6 ns | 84.6 ns |
| roundn | 1.23456789+0.125i, 3 | 450.7 ns | 506.8 ns | 553.1 ns | 632.3 ns | 795.1 ns | 1.2 µs |
| rounds | 1.23456789+0.125i, 3 | 1.1 µs | 1.4 µs | 1.3 µs | 1.6 µs | 1.7 µs | 2.1 µs |
| sec | 0.7+0.125i | 7.0 µs | 11.5 µs | 18.2 µs | 25.8 µs | 90.5 µs | 247.9 µs |
| sech | 0.7+0.125i | 6.9 µs | 13.2 µs | 18.0 µs | 29.8 µs | 89.0 µs | 239.6 µs |
| sgn | 0.7 | 86.0 ns | 71.8 ns | 66.0 ns | 82.0 ns | 93.5 ns | 67.5 ns |
| sin | 0.567+0.125i | 7.2 µs | 16.4 µs | 16.0 µs | 25.9 µs | 85.9 µs | 210.3 µs |
| sinc | 0.7+0.125i | 25.2 µs † | 20.9 µs | 26.6 µs | 41.6 µs | 193.7 µs | 342.8 µs |
| sincos | 0.7+0.125i | 6.7 µs | 9.5 µs | 16.1 µs | 27.2 µs | 100.1 µs | 216.3 µs |
| sinh | 0.7+0.125i | 6.6 µs | 9.1 µs | 16.0 µs | 22.8 µs | 100.7 µs | 226.3 µs |
| sinhcosh | 0.7+0.125i | 7.3 µs | 10.9 µs | 16.5 µs | 24.1 µs | 85.1 µs | 211.3 µs |
| sqr | 0.7+0.125i | 993.3 ns | 1.5 µs | 1.3 µs | 1.3 µs | 2.2 µs | 7.9 µs † |
| sqrt | 1.23456789+0.125i | 1.4 µs | 1.9 µs | 3.2 µs | 3.1 µs | 6.9 µs | 13.8 µs |
| step | 0.7 | 105.5 ns | 113.5 ns | 119.5 ns | 109.4 ns | 122.5 ns | 154.8 ns |
| struve_H | 2, 0.7+0.125i | 105.4 µs † | 148.2 µs | 220.2 µs | 322.4 µs | 1.433 ms | 4.021 ms |
| struve_L | 2, 0.7+0.125i | 111.9 µs † | 167.9 µs | 231.7 µs | 337.5 µs | 1.292 ms | 4.046 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 457.9 ns | 491.3 ns | 462.5 ns | 466.8 ns | 479.2 ns | 514.1 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1.5 µs | 1.6 µs | 1.8 µs | 2.0 µs | 2.5 µs | 5.4 µs |
| tan | 0.7+0.125i | 7.2 µs | 12.0 µs | 21.2 µs | 24.7 µs | 95.6 µs | 235.3 µs |
| tanh | 0.7+0.125i | 7.4 µs | 11.7 µs | 20.5 µs | 31.3 µs | 113.7 µs | 248.1 µs |
| tetragamma | 2.345+0.125i | 184.5 µs | 401.3 µs | 806.7 µs | 1.098 ms | 5.174 ms | 16.087 ms |
| tetragammainv | -1+0.125i | 7.915 ms | 12.760 ms | 11.048 ms | 13.291 ms | 32.942 ms | 109.504 ms |
| tri | 0.7 | 226.8 ns | 419.1 ns | 229.2 ns | 234.0 ns | 391.3 ns | 494.0 ns |
| trigamma | 2.345+0.125i | 155.0 µs | 564.5 µs | 718.1 µs | 874.2 µs | 2.894 ms | 11.323 ms |
| trigammainv | 1+0.125i | 6.459 ms | 11.030 ms | 11.879 ms | 11.963 ms | 25.605 ms | 77.387 ms |
| vercos | 0.7+0.125i | 6.1 µs | 23.8 µs † | 19.1 µs | 26.7 µs | 87.9 µs | 311.4 µs |
| versin | 0.7+0.125i | 6.3 µs | 11.1 µs | 18.9 µs | 26.8 µs | 103.9 µs | 210.0 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 2.955 ms | 11.092 ms † | 22.533 ms † | 32.101 ms † | 198.948 ms † | 1.167 s † |
| zatahp (integer order) | -4, 0.75+0.125i | 5.236 ms † | 6.259 ms | 15.784 ms † | 19.130 ms † | 106.767 ms † | 525.925 ms † |
| zeta | 2.345+0.125i | 320.2 µs | 528.9 µs | 995.8 µs | 1.938 ms | 10.115 ms | 43.704 ms |
| zeta_pair | 2.345+0.125i | 561.3 µs | 768.6 µs | 1.469 ms | 2.459 ms | 13.512 ms | 57.732 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 2.620 ms | 7.904 ms † | 22.512 ms † | 32.396 ms † | 212.695 ms † | 1.034 s † |
| zetainv | 2+0.125i | 60.065 ms | 69.963 ms | 98.830 ms | 140.472 ms | 369.485 ms | 1.495 s |
| zetainvn | 0, 1 | 6.438 ms | 22.154 ms | 44.627 ms | 72.696 ms | 326.207 ms | 1.505 s |
| zetap | 2.345+0.125i | 656.2 µs | 832.8 µs | 1.751 ms | 2.640 ms | 11.290 ms | 58.329 ms |
| zetapinv | -1+0.125i | 120.493 ms | 161.514 ms | 194.665 ms | 281.611 ms | 798.488 ms | 3.214 s |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 36.0 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 41.2 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 113.5 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 42.3 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 12.7 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 70.0 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 66.2 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 46.6 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 40.2 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 672.7 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 162.6 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 381.3 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 319.3 ns |
| factorial | 5000 | 167.8 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 270.2 µs † |
| fibonacci | 10000 | 4.7 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.0 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.4 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 7.327 ms † |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 374.3 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.8 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 246.7 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 3.0 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 237.9 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 39.1 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 63.490 ms † |
| partition | 5000 | 21.866 ms † |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.1 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.2 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 190.5 µs † |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 43.470 ms † |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 43.8 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 86.5 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 59.3 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 367.7 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 42.1 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 135.7 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 28.6 ns |

### number / unrestricted fraction

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 42.7 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.5 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 4.2 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 4.8 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 58.9 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 2.4 µs |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 42.7 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 3.6 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 3.2 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 7.2 µs † |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.3 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.5 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within this run. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

Reference worker SHA-256: `baec11c6f0e3178cb7744d1204c0dfee57655cfb2cae566cf8bb19870078af0e`.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Reference |
|---|---|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 8.8 µs † | 22.4 µs † | 0.391× † | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 15.1 ns | 48.9 ns | 0.308× | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 6.3 µs † | 5.5 µs | 1.132× † | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 2.2 µs † | 2.3 µs | 0.928× † | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 63.3 ns | 56.4 ns | 1.122× | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 243.7 ns | 119.9 ns | 2.032× | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 2.5 µs † | 4.9 µs | 0.511× † | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 2.3 µs † | 3.0 µs † | 0.765× † | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 2.6 µs † | 6.1 µs † | 0.427× † | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 17.5 µs † | 4.2 µs † | 4.181× † | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 6.7 µs † | 5.4 µs † | 1.244× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 3.0 µs † | 3.1 µs | 0.957× † | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 15.4 µs | 15.0 µs | 1.024× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 44.8 µs † | 129.8 µs | 0.345× † | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 58.1 ns | 154.7 ns | 0.375× | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 8.5 ns | 57.1 ns | 0.148× | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 621.1 ns | 1.5 µs † | 0.411× † | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 1.3 µs † | 1.8 µs | 0.724× † | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 865.4 ns | 2.1 µs † | 0.422× † | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 781.9 ns | 1.8 µs † | 0.437× † | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 1.4 µs † | 2.4 µs † | 0.583× † | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 2.6 µs † | 2.1 µs | 1.234× † | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 379.5 ns | 732.8 ns | 0.518× | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 3.3 µs | 27.4 µs | 0.120× | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 6.3 µs † | 19.6 µs | 0.324× † | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 71.6 ns | 55.7 ns | 1.285× | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 6.7 µs † | 6.0 µs † | 1.105× † | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 6.8 µs † | 7.8 µs † | 0.881× † | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 1.2 µs † | 2.0 µs † | 0.598× † | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 1.3 µs | 4.3 µs | 0.315× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 1.2 µs | 2.1 µs | 0.592× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 1.4 µs † | 1.7 µs | 0.844× † | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 54.3 ns | 48.6 ns | 1.119× | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 4.9 µs † | 11.2 µs | 0.434× † | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 253.7 ns | 454.8 ns | 0.558× | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 335.0 ns | 150.1 ns | 2.232× | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 1.8 µs † | 3.3 µs | 0.562× † | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 2.5 µs † | 14.4 µs † | 0.176× † | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 1.9 µs † | 1.8 µs | 1.049× † | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 1.4 µs † | 2.0 µs † | 0.722× † | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 2.2 µs † | 5.2 µs † | 0.412× † | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 2.1 µs | 2.1 µs | 0.990× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 2.1 µs | 2.3 µs | 0.912× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 305.3 ns | 66.9 ns | 4.562× | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 37.7 ns | 41.4 ns | 0.910× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 4.2 µs † | 6.8 µs † | 0.609× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 1.8 µs † | 256.1 ns | 7.202× † | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 2.7 µs | 322.3 ns | 8.245× | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 51.6 ns | 73.1 ns | 0.706× | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 729.1 ns † | 1.3 µs | 0.562× † | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 856.9 ns † | 1.9 µs | 0.454× † | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 885.7 ns † | 3.2 µs † | 0.278× † | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 1.1 µs † | 1.4 µs | 0.810× † | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 537.5 ns | 163.9 ns | 3.280× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 36.7 ns | 65.0 ns | 0.565× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 54.9 ns | 38.6 ns | 1.422× | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 137.3 ns | 113.7 ns | 1.208× | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 1.3 µs | 1.9 µs | 0.674× | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 1.3 µs † | 1.8 µs | 0.712× † | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 56.9 µs | 106.5 µs | 0.534× | MPFR 4.2.2; direct |

### qfloat (106 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Reference |
|---|---|---:|---:|---:|---:|---|
| Ei | 2.345678 | 106 bits | 5.1 µs | 100.2 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| abs | 0.7 | 106 bits | 3.7 ns | 46.2 ns | 0.080× | MPFR 4.2.2; direct |
| acos | 0.7 | 106 bits | 745.3 ns | 8.7 µs | 0.086× | MPFR 4.2.2; direct |
| acosh | 2.345 | 106 bits | 892.8 ns | 4.4 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| add | 0.7, 0.7 | 106 bits | 10.3 ns | 56.1 ns | 0.184× | MPFR 4.2.2; direct |
| asin | 0.7 | 106 bits | 655.5 ns | 7.0 µs | 0.094× | MPFR 4.2.2; direct |
| asinh | 0.7 | 106 bits | 709.4 ns | 3.2 µs | 0.220× | MPFR 4.2.2; direct |
| atan | 0.7 | 106 bits | 486.1 ns | 4.7 µs | 0.104× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 106 bits | 632.7 ns | 7.0 µs | 0.091× | MPFR 4.2.2; direct |
| atanh | 0.7 | 106 bits | 558.4 ns | 4.1 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_J | 2, 0.7 | 106 bits | 1.7 µs | 8.9 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_Y | 2, 0.7 | 106 bits | 22.6 µs | 19.9 µs | 1.138× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 106 bits | 5.3 µs | 207.9 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| cos | 0.7 | 106 bits | 570.8 ns | 1.2 µs | 0.462× | MPFR 4.2.2; direct |
| cosec | 0.7 | 106 bits | 585.0 ns | 2.6 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| cosech | 0.7 | 106 bits | 805.5 ns | 2.4 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| cosh | 0.7 | 106 bits | 877.6 ns | 2.0 µs | 0.430× | MPFR 4.2.2; direct |
| cot | 0.7 | 106 bits | 1.1 µs | 2.5 µs | 0.424× | MPFR 4.2.2; direct |
| coth | 0.7 | 106 bits | 1.1 µs | 2.3 µs | 0.470× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 106 bits | 1.3 µs | 934.1 ns | 1.438× | MPFR 4.2.2; direct |
| digamma | 2.345 | 106 bits | 3.5 µs | 50.3 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| dilog | 0.7 | 106 bits | 7.8 µs | 32.4 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| div | 0.7, 0.7 | 106 bits | 22.3 ns | 83.0 ns | 0.268× | MPFR 4.2.2; direct |
| erf | 0.7 | 106 bits | 1.8 µs | 7.3 µs | 0.246× | MPFR 4.2.2; direct |
| erfc | 0.7 | 106 bits | 1.7 µs | 9.8 µs | 0.175× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 106 bits | 918.5 ns | 2.5 µs | 0.365× | MPFR 4.2.2; direct |
| floor | 0.7 | 106 bits | 25.3 ns | 47.3 ns | 0.534× | MPFR 4.2.2; direct |
| gamma | 2.345 | 106 bits | 2.2 µs | 21.5 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| hypot | 0.7, 1.2 | 106 bits | 158.8 ns | 431.9 ns | 0.368× | MPFR 4.2.2; direct |
| lg | 2.345678 | 106 bits | 607.7 ns | 16.3 µs | 0.037× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 106 bits | 3.7 µs | 18.3 µs | 0.201× | MPFR 4.2.2; direct |
| ln | 2.345678 | 106 bits | 540.7 ns | 2.9 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| log | 2.345678 | 106 bits | 645.3 ns | 3.2 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| log10 | 2.345678 | 106 bits | 647.4 ns | 17.3 µs | 0.037× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 106 bits | 8.8 ns | 54.0 ns | — | MPFR 4.2.2; direct; accuracy mismatch |
| neg | 0.7 | 106 bits | 4.1 ns | 48.4 ns | 0.086× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 106 bits | 1.3 µs | 7.9 µs † | 0.168× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 106 bits | 32.1 ns | 309.1 ns | 0.104× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 106 bits | 39.8 ns | 371.3 ns | 0.107× | MPFR 4.2.2; direct |
| round | 0.7 | 106 bits | 55.5 ns | 55.1 ns | 1.008× | MPFR 4.2.2; direct |
| sec | 0.7 | 106 bits | 623.7 ns | 1.6 µs | 0.395× | MPFR 4.2.2; direct |
| sech | 0.7 | 106 bits | 1.1 µs | 2.8 µs † | 0.378× † | MPFR 4.2.2; direct |
| sin | 0.567 | 106 bits | 674.3 ns | 1.6 µs | 0.417× | MPFR 4.2.2; direct |
| sinh | 0.7 | 106 bits | 875.5 ns | 1.7 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| sqr | 0.7 | 106 bits | 7.2 ns | 54.4 ns | — | MPFR 4.2.2; direct; accuracy mismatch |
| sqrt | 1.23456789 | 106 bits | 59.6 ns | 96.4 ns | 0.618× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 106 bits | 9.4 ns | 46.9 ns | 0.201× | MPFR 4.2.2; direct |
| tan | 0.7 | 106 bits | 1.2 µs | 2.3 µs | 0.528× | MPFR 4.2.2; direct |
| tanh | 0.7 | 106 bits | 944.0 ns | 2.1 µs | — | MPFR 4.2.2; direct; accuracy mismatch |
| zeta | 2.345 | 106 bits | 78.5 µs | 295.7 µs | 0.266× | MPFR 4.2.2; direct |

### qcomplex (106 bits) compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Reference |
|---|---|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 106 bits | 2.0 µs | 33.5 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| acosh | 2.345+0.125i | 106 bits | 2.6 µs | 71.5 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| add | 0.7+0.125i, 0.7+0.125i | 106 bits | 21.1 ns | 125.1 ns | 0.168× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 106 bits | 2.2 µs | 41.5 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| asinh | 0.7+0.125i | 106 bits | 2.0 µs | 84.5 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| atan | 0.7+0.125i | 106 bits | 6.1 µs † | 27.2 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| atanh | 0.7+0.125i | 106 bits | 1.6 µs | 24.3 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| conj | 0.7+0.125i | 106 bits | 5.2 ns | 87.8 ns | 0.059× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 106 bits | 2.1 µs | 18.2 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| cosh | 0.7+0.125i | 106 bits | 2.2 µs | 6.6 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| div | 0.7+0.125i, 0.7+0.125i | 106 bits | 252.4 ns | 5.1 µs | 0.050× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 106 bits | 2.2 µs | 7.5 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 106 bits | 102.7 ns | 1.2 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| lg | 2.345678+0.125i | 106 bits | 1.3 µs | 12.3 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| ln | 2.345678+0.125i | 106 bits | 1.3 µs | 9.4 µs | 0.134× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 106 bits | 1.3 µs | 10.6 µs | 0.120× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 106 bits | 1.6 µs | 16.8 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| mul | 0.7+0.125i, 0.7+0.125i | 106 bits | 50.0 ns | 496.3 ns | — | MPC 1.3.1; direct; accuracy mismatch |
| neg | 0.7+0.125i | 106 bits | 6.9 ns | 79.6 ns | 0.087× | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 106 bits | 3.1 µs | 19.9 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| pow_integer | 1.23456789+0.125i, 3 | 106 bits | 185.8 ns | 1.3 µs | 0.146× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 106 bits | 1.9 µs | 11.4 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| sinh | 0.7+0.125i | 106 bits | 2.4 µs | 6.1 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| sqr | 0.7+0.125i | 106 bits | 61.1 ns | 394.9 ns | — | MPC 1.3.1; direct; accuracy mismatch |
| sqrt | 1.23456789+0.125i | 106 bits | 422.5 ns | 953.0 ns | 0.443× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 106 bits | 26.2 ns | 84.0 ns | 0.312× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 106 bits | 2.3 µs | 20.9 µs | 0.111× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 106 bits | 2.6 µs | 36.5 µs | — | MPC 1.3.1; direct; accuracy mismatch |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Reference |
|---|---|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 16.2 µs | 57.0 µs | 0.284× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 44.1 µs | 89.3 µs | 0.494× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 94.0 µs | 162.5 µs | 0.579× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 131.9 µs | 196.2 µs | 0.672× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 470.2 µs | 593.1 µs | 0.793× | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.054 ms | 2.386 ms | 0.861× | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 62.5 ns | 43.9 ns | 1.424× | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 110.4 ns | 55.0 ns | 2.008× | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 66.1 ns | 47.6 ns | 1.391× | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 60.8 ns | 52.1 ns | 1.168× | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 81.0 ns | 51.8 ns | 1.564× | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 171.7 ns | 193.1 ns | 0.889× | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 7.7 µs | 22.5 µs | 0.341× | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 17.1 µs | 29.8 µs | 0.573× | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 28.1 µs | 43.8 µs | 0.641× | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 21.9 µs | 72.5 µs | 0.302× | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 77.6 µs | 129.2 µs | 0.601× | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 327.3 µs | 424.7 µs | 0.771× | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 4.7 µs | 7.7 µs | 0.612× | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 9.4 µs | 13.5 µs | 0.691× | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 18.1 µs | 15.8 µs | 1.147× | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 17.0 µs | 20.2 µs | 0.840× | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 66.4 µs | 48.6 µs | 1.365× | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 126.4 µs | 133.7 µs | 0.946× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 137.8 ns | 90.5 ns | 1.523× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 141.2 ns | 91.7 ns | 1.541× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 149.0 ns | 94.1 ns | 1.584× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 119.9 ns | 78.3 ns | 1.530× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 149.4 ns | 134.0 ns | 1.116× | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 283.6 ns | 283.7 ns | 1.000× | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 207.7 ns | 154.7 ns | 1.343× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 287.4 ns | 282.1 ns | 1.019× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 422.2 ns | 355.5 ns | 1.188× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 631.5 ns | 598.4 ns | 1.055× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 1.2 µs | 1.4 µs | 0.862× | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 2.6 µs | 3.4 µs | 0.755× | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 6.3 µs | 24.4 µs | 0.259× | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 10.5 µs | 29.6 µs | 0.354× | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 25.6 µs | 50.5 µs | 0.506× | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 23.3 µs | 67.5 µs | 0.346× | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 70.6 µs | 143.5 µs | 0.492× | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 235.1 µs | 339.6 µs | 0.692× | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 4.9 µs | 6.3 µs | 0.787× | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 10.2 µs | 13.8 µs | 0.740× | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 17.1 µs | 17.5 µs | 0.975× | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 20.7 µs | 23.8 µs | 0.868× | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 53.6 µs | 48.4 µs | 1.107× | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 114.4 µs | 116.7 µs | 0.981× | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 4.1 µs | 17.8 µs | 0.232× | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 10.2 µs | 30.3 µs | 0.336× | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 17.0 µs | 35.8 µs | 0.476× | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 15.4 µs | 55.7 µs | 0.276× | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 69.2 µs | 133.8 µs | 0.517× | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 207.4 µs | 400.5 µs | 0.518× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 5.6 µs | 18.1 µs | 0.308× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 15.5 µs | 32.9 µs | 0.472× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 23.1 µs | 46.9 µs | 0.493× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 25.3 µs | 59.9 µs | 0.422× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 64.8 µs | 123.3 µs | 0.526× | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 212.6 µs | 373.0 µs | 0.570× | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 5.5 µs | 6.7 µs | 0.815× | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 9.7 µs | 13.2 µs | 0.735× | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 19.3 µs | 17.9 µs | 1.080× | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 12.9 µs | 20.4 µs | 0.631× | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 47.0 µs | 50.9 µs | 0.923× | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 152.7 µs | 134.7 µs | 1.134× | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 14.9 µs † | 8.8 µs | 1.686× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 27.6 µs † | 17.4 µs | 1.586× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 48.7 µs † | 30.7 µs | 1.583× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 67.2 µs † | 53.9 µs | 1.246× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 428.2 µs † | 201.0 µs | 2.130× † | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 1.395 ms † | 1.010 ms | 1.382× † | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 37.3 µs | 53.8 µs | 0.694× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 107.2 µs | 93.8 µs | 1.143× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 179.6 µs | 183.9 µs | 0.977× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 205.0 µs | 221.6 µs | 0.925× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 861.7 µs | 931.0 µs | 0.926× | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 3.256 ms | 4.067 ms | 0.801× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 118.1 µs | 134.0 µs | 0.882× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 235.6 µs | 324.0 µs | 0.727× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 432.0 µs | 577.4 µs | 0.748× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 581.7 µs | 888.7 µs | 0.655× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 2.710 ms | 3.728 ms | 0.727× | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 10.998 ms | 17.045 ms | 0.645× | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 52.3 ns | 60.7 ns | 0.861× | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 47.3 ns | 55.2 ns | 0.857× | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 51.2 ns | 53.2 ns | 0.962× | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 40.6 ns | 52.5 ns | 0.773× | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 41.9 ns | 60.1 ns | 0.697× | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 41.0 ns | 154.7 ns | 0.265× | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 54.1 ns | 42.8 ns | 1.265× | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 70.1 ns | 46.5 ns | 1.507× | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 72.6 ns | 50.6 ns | 1.434× | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 53.7 ns | 41.6 ns | 1.291× | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 91.8 ns | 50.8 ns | 1.809× | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 168.4 ns | 143.4 ns | 1.174× | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 3.3 µs | 3.6 µs | 0.923× | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 5.4 µs | 5.7 µs | 0.943× | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 10.2 µs | 12.2 µs | 0.837× | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 13.5 µs | 16.5 µs | 0.823× | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 62.3 µs † | 50.4 µs | 1.237× † | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 161.4 µs | 169.3 µs | 0.953× | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 2.7 µs | 4.5 µs | 0.612× | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 6.3 µs | 9.6 µs | 0.660× | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 13.6 µs | 14.7 µs | 0.922× | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 15.0 µs | 21.4 µs | 0.699× | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 69.1 µs | 47.8 µs | 1.445× | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 154.6 µs | 255.5 µs | 0.605× | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.9 µs | 4.7 µs | 0.614× | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 6.3 µs | 10.0 µs | 0.632× | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 12.2 µs | 14.9 µs | 0.817× | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 18.2 µs | 20.1 µs | 0.907× | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 64.3 µs | 57.2 µs | 1.124× | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 212.2 µs | 201.4 µs | 1.054× | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 3.7 µs | 3.6 µs | 1.024× | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 6.6 µs | 7.7 µs | 0.856× | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 10.2 µs | 12.4 µs | 0.827× | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 17.9 µs | 19.0 µs | 0.942× | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 71.0 µs | 54.6 µs | 1.302× | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 165.5 µs | 345.7 µs † | 0.479× † | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 4.5 µs | 5.4 µs | 0.845× | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 7.5 µs | 10.0 µs | 0.754× | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 12.6 µs | 15.7 µs | 0.800× | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 15.0 µs | 17.3 µs | 0.863× | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 64.1 µs | 74.5 µs † | 0.861× † | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 159.5 µs | 199.5 µs | 0.800× | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 5.6 µs | 5.2 µs | 1.091× | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 6.8 µs | 8.8 µs | 0.775× | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 24.3 µs † | 16.2 µs | 1.499× † | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 16.3 µs | 22.9 µs | 0.712× | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 63.2 µs | 57.9 µs | 1.091× | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 171.9 µs | 219.4 µs | 0.784× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 1.0 µs | 963.9 ns | 1.056× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 1.1 µs | 1.5 µs | 0.748× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 2.0 µs | 2.5 µs | 0.783× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.6 µs | 2.1 µs | 0.764× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 3.5 µs | 4.5 µs | 0.773× | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 9.4 µs | 9.1 µs | 1.041× | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 31.2 µs | 120.5 µs | 0.258× | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 99.2 µs | 389.2 µs | 0.255× | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 173.6 µs | 824.4 µs | 0.211× | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 244.2 µs | 997.9 µs | 0.245× | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 666.2 µs | 5.106 ms | 0.130× | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 2.837 ms | 26.180 ms | 0.108× | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 33.4 µs | 227.9 µs † | 0.147× † | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 66.6 µs | 301.7 µs | 0.221× | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 151.8 µs | 608.3 µs | 0.250× | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 166.6 µs | 1.065 ms | 0.156× | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 630.4 µs | 3.821 ms | 0.165× | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 2.573 ms | 22.152 ms | 0.116× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 83.5 ns | 354.9 ns | 0.235× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 81.7 ns | 688.2 ns | 0.119× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 77.4 ns | 1.0 µs | 0.074× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 68.7 ns | 1.3 µs | 0.051× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 103.5 ns | 4.7 µs | 0.022× | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 74.4 ns | 12.8 µs | 0.006× | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 12.0 µs | 22.5 µs | 0.533× | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 29.4 µs | 69.6 µs | 0.422× | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 45.5 µs | 83.4 µs | 0.545× | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 77.4 µs | 116.9 µs | 0.662× | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 502.0 µs | 637.2 µs | 0.788× | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 1.950 ms | 2.338 ms | 0.834× | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 12.9 µs | 20.7 µs | 0.626× | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 25.8 µs | 46.7 µs | 0.552× | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 53.3 µs | 94.3 µs | 0.566× | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 80.9 µs | 148.6 µs | 0.544× | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 549.7 µs | 465.5 µs | 1.181× | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.918 ms | 3.012 ms | 0.637× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.9 µs | 3.6 µs | 0.810× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 7.6 µs | 8.1 µs | 0.934× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 9.0 µs | 11.5 µs | 0.782× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 16.8 µs | 16.9 µs | 0.995× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 47.2 µs | 49.5 µs | 0.952× | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 103.2 µs | 211.6 µs | 0.488× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 3.5 µs | 13.1 µs | 0.265× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 16.2 µs | 22.6 µs | 0.714× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 22.8 µs | 30.9 µs | 0.739× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 37.9 µs | 38.9 µs | 0.974× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 82.3 µs | 93.6 µs | 0.879× | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 244.7 µs | 344.6 µs | 0.710× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 3.7 µs | 12.4 µs † | 0.298× † | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 12.0 µs | 7.8 µs | 1.543× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 27.6 µs | 17.2 µs | 1.607× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 41.4 µs | 19.4 µs | 2.137× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 83.3 µs | 58.8 µs | 1.417× | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 245.5 µs | 208.6 µs | 1.177× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 3.6 µs | 3.7 µs | 0.979× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 5.6 µs | 7.5 µs | 0.752× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 9.5 µs | 13.5 µs | 0.703× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 16.0 µs | 15.6 µs | 1.025× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 59.8 µs | 65.9 µs | 0.908× | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 175.3 µs | 184.6 µs | 0.950× | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 45.3 ns | 42.8 ns | 1.060× | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 41.7 ns | 49.6 ns | 0.840× | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 102.2 ns | 45.8 ns | 2.234× | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 43.6 ns | 45.1 ns | 0.966× | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 39.5 ns | 60.7 ns | 0.651× | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 55.0 ns | 182.6 ns | 0.301× | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 37.5 µs | 53.1 µs | 0.706× | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 76.2 µs | 111.0 µs | 0.687× | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 163.1 µs | 187.8 µs | 0.869× | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 269.8 µs | 324.2 µs | 0.832× | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 931.3 µs | 1.241 ms | 0.751× | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.736 ms | 5.265 ms | 0.710× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 327.5 ns | 753.0 ns | 0.435× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 761.9 ns | 1.8 µs † | 0.413× † | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 845.0 ns | 1.2 µs | 0.696× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.3 µs | 1.4 µs | 0.897× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.9 µs | 3.6 µs | 0.822× | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 7.4 µs | 10.5 µs | 0.708× | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 501.0 ns | 218.9 ns | 2.289× | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 475.5 ns | 290.8 ns | 1.635× | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 701.0 ns | 483.8 ns | 1.449× | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 825.9 ns | 600.2 ns | 1.376× | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 1.7 µs | 1.5 µs | 1.162× | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 5.1 µs | 4.8 µs | 1.061× | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 4.3 µs | 15.2 µs | 0.283× | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 9.3 µs | 20.1 µs | 0.461× | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 16.8 µs | 28.5 µs | 0.589× | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 22.1 µs | 34.1 µs | 0.649× | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 44.5 µs | 95.8 µs | 0.465× | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 132.3 µs | 283.7 µs | 0.467× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 44.5 µs † | 53.2 µs | 0.836× † | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 97.8 µs | 118.5 µs | 0.825× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 157.9 µs | 174.8 µs | 0.903× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 195.2 µs | 267.4 µs | 0.730× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 929.8 µs | 1.234 ms | 0.753× | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 4.359 ms | 5.119 ms | 0.852× | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 4.5 µs | 5.5 µs | 0.818× | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 9.9 µs | 9.0 µs | 1.105× | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 20.6 µs | 16.1 µs | 1.280× | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 18.8 µs | 21.5 µs | 0.872× | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 47.0 µs | 49.2 µs | 0.955× | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 149.1 µs | 132.7 µs | 1.124× | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 3.6 µs | 7.7 µs | 0.467× | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 8.6 µs | 10.4 µs | 0.823× | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 19.6 µs † | 15.4 µs | 1.273× † | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 21.3 µs | 20.9 µs | 1.023× | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 47.5 µs | 50.8 µs | 0.934× | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 136.4 µs | 162.0 µs | 0.842× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 4.1 µs | 13.9 µs | 0.296× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 10.3 µs | 22.8 µs | 0.454× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 22.0 µs | 41.7 µs | 0.529× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 19.9 µs | 47.2 µs | 0.422× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 54.7 µs | 109.1 µs | 0.501× | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 147.5 µs | 297.4 µs | 0.496× | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 3.9 µs | 5.9 µs | 0.661× | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 10.5 µs | 10.2 µs | 1.035× | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 18.0 µs | 12.1 µs | 1.490× | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 16.2 µs | 21.6 µs | 0.749× | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 53.7 µs | 46.9 µs | 1.144× | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 132.6 µs | 147.2 µs | 0.901× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 3.9 µs | 9.2 µs | 0.430× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 11.2 µs | 11.8 µs | 0.949× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 18.0 µs | 12.7 µs | 1.412× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 19.1 µs | 22.0 µs | 0.871× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 53.1 µs | 43.9 µs | 1.208× | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 144.7 µs | 145.1 µs | 0.998× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 114.6 ns | 113.6 ns | 1.009× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 155.7 ns | 211.2 ns | 0.737× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 247.4 ns | 279.8 ns | 0.884× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 334.1 ns | 354.2 ns | 0.943× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 1.1 µs | 1.2 µs | 0.943× | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 2.7 µs | 3.0 µs | 0.895× | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 69.1 ns | 93.2 ns | 0.742× | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 69.2 ns | 49.8 ns | 1.390× | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 74.8 ns | 44.0 ns | 1.699× | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 79.2 ns | 47.9 ns | 1.652× | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 95.1 ns | 54.9 ns | 1.733× | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 181.1 ns | 153.1 ns | 1.183× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 6.7 µs | 11.3 µs | 0.590× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 8.1 µs | 21.5 µs | 0.376× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 10.1 µs | 29.5 µs | 0.343× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 8.9 µs | 45.8 µs | 0.194× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 13.4 µs | 126.5 µs | 0.106× | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 34.4 µs | 310.9 µs | 0.111× | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 2.0 µs † | 328.3 ns | 6.129× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 1.9 µs † | 575.3 ns | 3.282× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 2.5 µs † | 892.0 ns | 2.776× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 4.3 µs † | 1.1 µs | 3.813× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 6.0 µs † | 3.4 µs | 1.789× † | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 12.8 µs † | 8.8 µs | 1.458× † | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 3.3 µs | 365.4 ns | 9.087× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 4.7 µs | 441.5 ns | 10.647× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 4.8 µs | 673.0 ns | 7.156× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 4.5 µs | 885.1 ns | 5.072× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 8.3 µs | 3.2 µs | 2.581× | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 14.8 µs | 8.5 µs | 1.735× | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 50.6 ns | 53.2 ns | 0.952× | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 57.4 ns | 52.5 ns | 1.093× | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 42.5 ns | 57.3 ns | 0.741× | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 41.7 ns | 56.2 ns | 0.742× | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 44.4 ns | 70.8 ns | 0.628× | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 49.0 ns | 176.2 ns | 0.278× | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 3.9 µs | 3.8 µs | 1.011× | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 5.5 µs | 5.6 µs | 0.970× | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 10.1 µs | 11.6 µs | 0.874× | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 13.4 µs | 15.2 µs | 0.883× | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 67.2 µs † | 53.0 µs | 1.267× † | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 184.8 µs | 216.0 µs | 0.856× | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 4.0 µs | 4.5 µs | 0.903× | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 6.8 µs | 7.3 µs | 0.931× | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 8.0 µs | 10.8 µs | 0.746× | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 13.7 µs | 18.2 µs | 0.750× | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 71.1 µs | 65.4 µs | 1.087× | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 176.0 µs | 230.1 µs | 0.765× | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 2.4 µs | 4.1 µs | 0.572× | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 5.9 µs | 6.4 µs | 0.917× | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 9.7 µs | 10.3 µs | 0.945× | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 17.5 µs | 19.0 µs | 0.924× | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 68.9 µs | 55.5 µs | 1.242× | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 183.3 µs | 208.4 µs | 0.879× | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 2.6 µs | 3.8 µs | 0.672× | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 6.9 µs | 7.4 µs | 0.943× | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 9.7 µs | 11.3 µs | 0.854× | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 17.7 µs | 16.5 µs | 1.077× | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 63.4 µs | 61.5 µs | 1.031× | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 183.8 µs | 213.0 µs | 0.863× | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 113.8 ns | 87.8 ns | 1.296× | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 153.5 ns | 137.3 ns | 1.118× | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 212.5 ns | 231.6 ns | 0.918× | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 322.9 ns | 373.3 ns | 0.865× | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 725.9 ns | 683.2 ns | 1.062× | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.7 µs | 2.7 µs | 0.629× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 241.3 ns | 368.2 ns | 0.655× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 419.8 ns | 467.0 ns | 0.899× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 784.3 ns | 572.2 ns | 1.371× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 805.8 ns | 2.6 µs † | 0.308× † | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 1.7 µs | 2.0 µs | 0.855× | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 3.5 µs | 3.6 µs | 0.959× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 91.0 ns | 52.8 ns | 1.726× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 82.1 ns | 61.5 ns | 1.335× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 86.3 ns | 56.6 ns | 1.524× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 85.7 ns | 59.4 ns | 1.442× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 87.9 ns | 91.0 ns | 0.967× | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 132.0 ns | 199.2 ns | 0.663× | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 202.2 ns | 193.7 ns | 1.044× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 314.7 ns | 306.2 ns | 1.028× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 354.2 ns | 377.5 ns | 0.938× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 416.9 ns | 423.6 ns | 0.984× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 1.4 µs | 1.0 µs | 1.350× | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 2.5 µs | 3.3 µs | 0.747× | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 3.7 µs | 4.3 µs | 0.856× | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 7.7 µs | 9.1 µs | 0.848× | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 9.7 µs | 10.8 µs | 0.901× | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 15.6 µs | 16.4 µs | 0.950× | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 60.8 µs | 63.4 µs | 0.960× | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 180.4 µs | 197.4 µs | 0.914× | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 4.1 µs | 4.2 µs | 0.958× | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 9.5 µs † | 8.7 µs | 1.088× † | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 9.0 µs | 13.4 µs | 0.677× | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 17.1 µs | 15.2 µs | 1.122× | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 65.8 µs | 60.0 µs | 1.097× | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 169.3 µs | 216.5 µs | 0.782× | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 208.5 µs | 1.213 ms | 0.172× | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 248.5 µs | 4.209 ms | 0.059× | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 502.2 µs | 12.546 ms | 0.040× | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 928.3 µs | 24.307 ms | 0.038× | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 4.445 ms | 141.566 ms | 0.031× | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 18.815 ms | 948.465 ms | 0.020× | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Reference |
|---|---|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 14.3 µs | 66.8 µs | 0.214× | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 26.8 µs | 108.4 µs | 0.247× | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 49.9 µs | 150.0 µs | 0.333× | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 51.7 µs | 278.7 µs † | 0.185× † | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 138.0 µs | 212.1 µs | 0.651× | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 414.7 µs | 561.1 µs | 0.739× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 33.6 µs | 56.5 µs | 0.593× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 71.7 µs | 81.5 µs | 0.880× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 119.8 µs | 117.6 µs | 1.019× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 128.5 µs † | 78.5 µs | 1.637× † | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 330.5 µs | 340.3 µs | 0.971× | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 1.076 ms † | 602.5 µs | 1.786× † | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 564.6 ns | 134.2 ns | 4.208× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 553.7 ns | 171.9 ns | 3.220× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 511.2 ns | 166.1 ns | 3.077× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 503.8 ns | 188.2 ns | 2.677× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 569.8 ns | 334.1 ns | 1.706× | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 866.0 ns | 614.0 ns | 1.410× | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 1.5 µs | 601.5 ns | 2.528× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 1.6 µs | 894.0 ns | 1.785× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 1.9 µs | 1.7 µs | 1.165× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.9 µs | 2.5 µs | 0.754× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 2.5 µs | 3.0 µs | 0.829× | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 4.7 µs | 7.6 µs | 0.615× | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 13.9 µs | 69.4 µs | 0.200× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 26.2 µs | 78.8 µs | 0.333× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 42.4 µs | 154.7 µs | 0.274× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 40.0 µs | 169.2 µs | 0.237× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 153.6 µs | 428.7 µs | 0.358× | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 423.1 µs | 610.8 µs | 0.693× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 13.0 µs | 47.8 µs | 0.273× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 31.1 µs | 86.4 µs | 0.360× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 63.0 µs | 107.6 µs | 0.586× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 51.3 µs | 139.9 µs | 0.366× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 186.6 µs | 375.1 µs | 0.497× | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 469.3 µs | 1.147 ms | 0.409× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 11.5 µs | 42.8 µs | 0.268× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 27.5 µs | 87.6 µs | 0.314× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 52.5 µs | 107.3 µs | 0.490× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 42.9 µs | 162.6 µs | 0.264× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 127.1 µs | 353.6 µs | 0.359× | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 474.6 µs | 1.113 ms | 0.427× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 11.4 µs | 48.0 µs | 0.238× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 27.7 µs | 100.2 µs | 0.277× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 41.0 µs | 103.7 µs | 0.396× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 41.3 µs | 185.9 µs | 0.222× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 155.6 µs | 323.1 µs | 0.482× | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 415.3 µs | 1.058 ms | 0.392× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 218.1 ns | 90.0 ns | 2.423× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 178.8 ns | 74.1 ns | 2.413× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 248.5 ns | 79.7 ns | 3.118× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 219.0 ns | 120.4 ns | 1.819× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 356.5 ns | 174.9 ns | 2.039× | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 341.0 ns | 417.0 ns | 0.818× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 7.0 µs | 19.1 µs | 0.364× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 9.6 µs | 15.9 µs | 0.606× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 15.4 µs | 35.7 µs | 0.433× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 23.0 µs | 36.9 µs | 0.623× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 75.0 µs | 127.2 µs | 0.590× | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 195.6 µs | 365.1 µs | 0.536× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 6.0 µs | 8.8 µs | 0.686× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 30.6 µs † | 65.1 µs † | 0.471× † | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 15.2 µs | 22.5 µs | 0.676× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 23.9 µs | 94.4 µs | 0.253× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 100.3 µs | 98.1 µs | 1.023× | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 209.1 µs | 309.7 µs | 0.675× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 1.6 µs | 7.5 µs | 0.210× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 1.8 µs | 11.8 µs | 0.153× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 1.7 µs | 19.1 µs | 0.090× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 2.1 µs | 21.3 µs | 0.098× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 3.3 µs | 47.2 µs | 0.071× | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 5.7 µs | 130.2 µs | 0.044× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 7.1 µs | 10.0 µs | 0.709× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 9.5 µs | 25.5 µs | 0.373× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 16.6 µs | 36.5 µs | 0.456× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 23.6 µs | 68.7 µs | 0.344× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 70.5 µs | 177.1 µs | 0.398× | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 149.9 µs | 728.8 µs | 0.206× | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 2.4 µs † | 2.0 µs | 1.188× † | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 2.8 µs † | 2.6 µs | 1.082× † | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 2.5 µs | 2.3 µs | 1.072× | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 3.7 µs † | 3.7 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 2048 bits | 6.2 µs | 5.8 µs | — | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 4096 bits | 14.1 µs | 13.5 µs | 1.046× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 11.2 µs | 29.2 µs | 0.383× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 22.8 µs | 45.4 µs | 0.502× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 44.8 µs | 57.9 µs | 0.773× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 46.0 µs | 112.2 µs | 0.410× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 161.4 µs | 205.3 µs | 0.786× | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 490.5 µs | 576.9 µs | 0.850× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 11.5 µs | 20.1 µs | 0.569× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 27.6 µs | 29.8 µs | 0.927× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 45.4 µs | 41.0 µs | 1.108× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 42.4 µs | 63.1 µs | 0.671× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 131.9 µs | 162.9 µs | 0.810× | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 476.8 µs | 502.4 µs | 0.949× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 10.6 µs | 21.5 µs | 0.492× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 22.6 µs | 31.7 µs | 0.713× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 52.0 µs | 40.3 µs | 1.289× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 41.7 µs | 63.0 µs | 0.662× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 120.6 µs | 154.5 µs | 0.780× | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 479.8 µs | 498.8 µs | 0.962× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 11.9 µs | 42.9 µs | 0.278× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 23.0 µs | 45.9 µs | 0.501× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 53.7 µs | 57.1 µs | 0.941× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 45.3 µs | 85.2 µs | 0.532× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 125.0 µs | 304.3 µs | 0.411× | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 448.7 µs | 595.8 µs | 0.753× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 1.1 µs | 463.9 ns | 2.450× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 1.3 µs | 647.9 ns | 2.057× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 1.5 µs | 1.1 µs | 1.335× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.4 µs | 2.2 µs | 0.615× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 2.2 µs | 2.9 µs | 0.764× | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 4.0 µs | 8.2 µs | 0.492× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 229.6 ns | 78.8 ns | 2.913× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 216.2 ns | 82.0 ns | 2.637× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 221.8 ns | 82.0 ns | 2.707× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 234.7 ns | 92.2 ns | 2.545× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 350.3 ns | 187.2 ns | 1.872× | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 479.2 ns | 366.5 ns | 1.308× | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 74.8 µs † | 36.5 µs | 2.052× † | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 142.2 µs † | 71.3 µs | 1.995× † | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 698.2 µs † | 92.9 µs | 7.516× † | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 216.2 µs † | 159.2 µs | 1.359× † | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 445.7 µs | 411.5 µs | 1.083× | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 1.714 ms | 1.593 ms | 1.076× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 8.9 µs † | 1.9 µs | 4.788× † | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 9.3 µs | 2.2 µs | 4.247× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 10.7 µs | 2.7 µs | 3.971× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 10.6 µs | 4.0 µs | 2.685× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 18.0 µs | 6.8 µs | 2.657× | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 32.6 µs | 23.4 µs | 1.395× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 12.2 µs | 1.7 µs | 7.063× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 11.1 µs | 2.2 µs | 5.055× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 10.9 µs | 2.8 µs | 3.946× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 13.0 µs | 3.8 µs | 3.406× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 21.1 µs | 7.9 µs | 2.664× | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 33.9 µs | 20.3 µs | 1.670× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 7.2 µs | 21.0 µs | 0.344× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 16.4 µs | 15.3 µs | 1.068× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 16.0 µs | 26.8 µs | 0.598× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 25.9 µs | 40.7 µs | 0.637× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 85.9 µs | 111.4 µs | 0.771× | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 210.3 µs | 435.3 µs | 0.483× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 6.6 µs | 8.4 µs | 0.788× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 9.1 µs | 13.5 µs | 0.671× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 16.0 µs | 22.7 µs | 0.706× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 22.8 µs | 114.5 µs | 0.199× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 100.7 µs | 88.9 µs | 1.132× | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 226.3 µs | 309.2 µs | 0.732× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 993.3 ns | 734.3 ns | 1.353× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 1.5 µs | 1.0 µs | 1.488× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 1.3 µs | 1.2 µs | 1.068× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 1.3 µs | 1.0 µs | 1.296× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 2.2 µs | 2.6 µs | 0.842× | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 7.9 µs † | 4.1 µs | 1.908× † | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.4 µs | 1.6 µs | 0.882× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 1.9 µs | 1.8 µs | 1.054× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 3.2 µs | 3.1 µs | 1.013× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 3.1 µs | 3.6 µs | 0.844× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 6.9 µs | 8.0 µs | 0.863× | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 13.8 µs | 14.8 µs | 0.934× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 457.9 ns | 118.2 ns | 3.874× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 491.3 ns | 108.5 ns | 4.527× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 462.5 ns | 110.1 ns | 4.201× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 466.8 ns | 168.7 ns | 2.768× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 479.2 ns | 273.9 ns | 1.750× | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 514.1 ns | 606.2 ns | 0.848× | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 1.5 µs | 698.4 ns | 2.093× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 1.6 µs | 994.3 ns | 1.651× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 1.8 µs | 1.4 µs | 1.325× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 2.0 µs | 2.0 µs | 1.012× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 2.5 µs | 3.9 µs | 0.656× | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 5.4 µs | 7.2 µs | 0.751× | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 7.2 µs | 14.4 µs | 0.498× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 12.0 µs | 21.3 µs | 0.566× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 21.2 µs | 36.7 µs | 0.578× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 24.7 µs | 44.1 µs | 0.559× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 95.6 µs | 155.1 µs | 0.616× | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 235.3 µs | 521.8 µs | 0.451× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 7.4 µs | 29.3 µs | 0.253× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 11.7 µs | 22.5 µs | 0.522× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 20.5 µs | 66.5 µs | 0.308× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 31.3 µs | 51.0 µs | 0.613× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 113.7 µs | 100.3 µs | 1.134× | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 248.1 µs | 310.8 µs | 0.798× | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Reference |
|---|---|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 36.0 ns | 40.4 ns | 0.891× | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 41.2 ns | 64.8 ns | 0.635× | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 113.5 ns | 81.7 ns | 1.390× | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 42.3 ns | 40.6 ns | 1.041× | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 70.0 ns | 77.9 ns | 0.898× | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 66.2 ns | 49.0 ns | 1.352× | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 46.6 ns | 44.7 ns | 1.042× | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 672.7 ns | 193.1 ns | 3.484× | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 162.6 ns | 201.9 ns | 0.806× | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 381.3 ns | 276.4 ns | 1.380× | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 319.3 ns | 314.4 ns | 1.015× | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 167.8 µs | 140.9 µs | 1.191× | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 4.7 µs | 5.5 µs | 0.862× | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.0 µs | 3.6 µs | 0.560× | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.4 µs | 3.2 µs | 1.050× | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 7.327 ms † | 514.8 µs | 14.232× † | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.8 µs | 3.4 µs | 0.831× | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 246.7 ns | 249.6 ns | 0.988× | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 237.9 ns | 204.1 ns | 1.165× | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 39.1 ns | 45.1 ns | 0.867× | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 63.490 ms † | 4.664 ms | 13.614× † | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.1 µs | 2.7 µs | 0.771× | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.2 µs | 3.0 µs | 0.745× | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 190.5 µs † | 118.0 µs | 1.615× † | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 86.5 ns | 47.1 ns | 1.839× | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 59.3 ns | 43.7 ns | 1.356× | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 367.7 ns | 318.0 ns | 1.156× | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 42.1 ns | 58.9 ns | 0.715× | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 135.7 ns | 85.4 ns | 1.590× | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Reference |
|---|---|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 42.7 ns | 122.5 ns | 0.348× | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.5 µs | 4.7 µs | 0.753× | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 4.2 µs | 5.7 µs | 0.738× | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 4.8 µs | 6.7 µs | 0.714× | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 58.9 ns | 109.1 ns | 0.540× | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.4 µs | 2.9 µs | 0.842× | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 42.7 ns | 136.5 ns | 0.313× | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 3.6 µs | 3.4 µs | 1.048× | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 3.2 µs | 3.5 µs | 0.923× | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 7.2 µs † | 641.4 ns | 11.249× † | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.3 µs | 4.5 µs | 0.732× | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.5 µs | 5.3 µs | 0.661× | GMP 6.3.0; composition |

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
