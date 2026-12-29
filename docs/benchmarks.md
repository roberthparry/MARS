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

The permanent native summary and direct-reference summary appear after terminal updates have
finished, so clearing the progress display cannot erase comparison outcomes. Native `FAIL`
and `TIMEOUT` counters describe native workers only. Reference result mismatches, failures
or timeouts also cause a non-zero exit, with a separate diagnostic giving the native and
reference error counts. Slowdown outlier warnings alone do not cause a non-zero exit.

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
Benchmark run **410**, 2026-12-28T17:25:06.433Z (UTC).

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
| E1 | 2.345678 | 1.2 µs |
| Ei | 2.345678 | 4.4 µs |
| Li | 2.345 | 1.6 µs |
| abs | 0.7 | 10.3 ns |
| acos | 0.7 | 1.2 µs |
| acosec | 2.345 | 1.2 µs |
| acosech | 0.7 | 836.5 ns |
| acosh | 2.345 | 776.7 ns |
| acot | 0.7 | 1.1 µs |
| acoth | 2.345 | 1.1 µs |
| add | 0.7, 0.7 | 24.0 ns |
| add_long | 17, 3 | 213.2 ns |
| addmul | 0.7, 0.7, 0.7 | 46.8 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 26.8 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 382.3 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 624.4 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 312.9 µs |
| arccovercos | 0.5 | 1.3 µs |
| arccoversin | 0.5 | 1.2 µs |
| archacovercos | 0.5 | 491.0 ns |
| archacoversin | 0.5 | 469.5 ns |
| archavercos | 0.5 | 1.1 µs |
| archaversin | 0.5 | 975.8 ns |
| arcvercos | 0.5 | 1.3 µs |
| arcversin | 0.5 | 1.2 µs |
| arg | 0.7 | 280.8 ns |
| asec | 2.345 | 1.5 µs |
| asech | 0.7 | 1.6 µs |
| asin | 0.7 | 1.4 µs |
| asinh | 0.7 | 740.0 ns |
| atan | 0.7 | 1.0 µs |
| atan2 | 0.5, -0.75 | 1.0 µs |
| atanh | 0.7 | 753.9 ns |
| bessel_I | 2, 0.7 | 1.1 µs |
| bessel_J | 2, 0.7 | 1.3 µs |
| bessel_K | 2, 0.7 | 7.2 µs |
| bessel_Y | 2, 0.7 | 8.2 µs |
| beta | 2.3, 4.5 | 22.7 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 7.4 µs |
| binomial | 5, 2 | 1.0 µs |
| ceil | 0.7 | 23.9 ns |
| chebyshev_Tn | 2, 0.7 | 651.9 ns |
| chebyshev_Un | 2, 0.7 | 629.7 ns |
| circ | 0.7 | 20.5 ns |
| clausen | 3, 0.7 | 6.5 µs |
| clausen2 | 0.7 | 3.0 µs |
| clausen2inv | 0.5 | 32.3 µs |
| conj | 0.7 | 5.5 ns |
| cos | 0.7 | 472.3 ns |
| cosec | 0.7 | 515.3 ns |
| cosech | 0.7 | 559.8 ns |
| cosh | 0.7 | 456.8 ns |
| cot | 0.7 | 773.1 ns |
| coth | 0.7 | 718.9 ns |
| covercos | 0.7 | 500.5 ns |
| coversin | 0.7 | 430.1 ns |
| cubrt | 0.7 | 234.2 ns |
| digamma | 2.345 | 2.0 µs |
| digammainv | 1 | 91.6 µs |
| dilog | 0.7 | 2.7 µs |
| diloginv | 0.5 | 14.8 µs |
| div | 0.7, 0.7 | 25.3 ns |
| erf | 0.7 | 202.4 ns |
| erfc | 0.7 | 201.1 ns |
| erfcinv | 0.5 | 218.3 ns |
| erfinv | 0.5 | 208.9 ns |
| exp | 1.23456789 | 675.4 ns |
| exp10 | 0.7 | 801.6 ns |
| exp2 | 0.7 | 708.9 ns |
| expm1 | 0.7 | 194.3 ns |
| factorialinv | 2 | 18.2 µs |
| floor | 0.7 | 23.9 ns |
| gamma | 2.345 | 2.9 µs |
| gammainc_P | 2.3, 1.4 | 4.8 µs |
| gammainc_Q | 2.3, 1.4 | 5.0 µs |
| gammainc_lower | 2.3, 1.4 | 3.2 µs |
| gammainc_upper | 2.3, 1.4 | 5.4 µs |
| gammainv | 9.5 | 20.4 µs |
| gammainv_m1 | 2 | 24.7 µs |
| hacovercos | 0.7 | 532.7 ns |
| hacoversin | 0.7 | 539.0 ns |
| harmonic_poly | 2, 0.7 | 876.5 ns |
| havercos | 0.7 | 635.1 ns |
| haversin | 0.7 | 617.7 ns |
| hermite_Hn | 2, 0.7 | 689.7 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.1 µs |
| hypot | 0.7, 1.2 | 144.9 ns |
| imag_part | 0.7 | 5.7 ns |
| inv | 0.7 | 17.8 ns |
| invE1 | 0.25 | 23.0 µs |
| invEi | 1 | 20.5 µs |
| invLi | 1 | 27.8 µs |
| invsinc | 0.5 | 10.3 µs |
| invzetah_a | 1, 2 | 156.6 µs |
| invzetah_s | 1, 1.5 | 2.101 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 9.0 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.1 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 61.0 µs |
| lambert_S (unit-circle base) | 0.001 | 3.128 ms |
| lambert_W0 | 0.7 | 3.9 µs |
| lambert_Wm1 | -0.2 | 4.1 µs |
| lambert_Wn | 1, 0.7 | 11.4 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 158.3 µs |
| ldexp | 1.23456789, 3 | 57.5 ns |
| legendre_chi | 2, 0.7 | 57.9 µs |
| lerch_phi | 0.3, 2, 1.4 | 16.7 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 19.5 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 18.8 µs |
| lg | 2.345678 | 1.0 µs |
| lgamma | 2.345 | 1.7 µs |
| lgammainv | 1 | 21.6 µs |
| lgammainv_m1 | 1 | 26.6 µs |
| ln | 2.345678 | 473.9 ns |
| log | 2.345678 | 494.7 ns |
| log10 | 2.345678 | 1.2 µs |
| log1p | 0.7 | 931.1 ns |
| log2 | 2.345678 | 931.9 ns |
| logbeta | 2.3, 4.5 | 6.8 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 6.0 µs |
| lommel_S | 0.5, 0.7, 1.2 | 7.9 µs |
| mul | 0.7, 0.7 | 27.3 ns |
| mul_long | 17, 3 | 220.5 ns |
| mul_pow10 | 1.23456789, 3 | 64.5 ns |
| neg | 0.7 | 10.7 ns |
| normal_cdf | 0.7 | 55.8 ns |
| normal_logpdf | 0.7 | 18.5 ns |
| normal_logpdfinv | -2 | 94.2 ns |
| normal_pdf | 0.7 | 32.8 ns |
| normal_pdfinv | 0.125 | 972.3 ns |
| polygamma | 3, 2.345 | 2.6 µs |
| polylog | 2, 0.7 | 2.9 µs |
| polylog1 | 0.7 | 1.0 µs |
| polylog1inv | 0.5 | 229.7 ns |
| pow | 1.23456789, 3.5 | 428.1 ns |
| pow10 | 3 | 57.4 ns |
| pow_int | 1.23456789, 3 | 105.3 ns |
| pow_integer | 1.23456789, 3 | 102.8 ns |
| productlog | 0.7 | 3.9 µs |
| qdigamma | 0.5, 2.3 | 7.3 µs |
| real_part | 0.7 | 5.9 ns |
| rect | 0.7 | 21.4 ns |
| root | 1.2345, 3 | 330.9 ns |
| round | 0.7 | 30.0 ns |
| roundn | 1.23456789, 3 | 205.1 ns |
| rounds | 1.23456789, 3 | 416.3 ns |
| sec | 0.7 | 551.1 ns |
| sech | 0.7 | 551.4 ns |
| sgn | 0.7 | 17.8 ns |
| sin | 0.567 | 386.8 ns |
| sinc | 0.7 | 2.1 µs |
| sincos | 0.7 | 677.1 ns |
| sinh | 0.7 | 383.1 ns |
| sinhcosh | 0.7 | 627.1 ns |
| sqr | 0.7 | 20.1 ns |
| sqrt | 1.23456789 | 18.0 ns |
| step | 0.7 | 14.8 ns |
| struve_H | 2, 0.7 | 2.3 µs |
| struve_L | 2, 0.7 | 2.3 µs |
| sub | 0.7, 0.7 | 13.1 ns |
| submul | 0.7, 0.7, 0.7 | 49.6 ns |
| tan | 0.7 | 562.2 ns |
| tanh | 0.7 | 589.9 ns |
| tetragamma | 2.345 | 1.1 µs |
| tetragammainv | -1 | 76.4 µs |
| tri | 0.7 | 80.2 ns |
| trigamma | 2.345 | 1.0 µs |
| trigammainv | 1 | 95.1 µs |
| vercos | 0.7 | 546.1 ns |
| versin | 0.7 | 550.6 ns |
| zatahp | 2.3, 1.4 | 22.0 µs |
| zatahp (integer order) | -4, 0.75 | 22.6 µs |
| zeta | 2.345 | 40.6 µs |
| zeta_pair | 2.345 | 69.3 µs |
| zetah | 2.3, 1.4 | 17.1 µs |
| zetainv | 2 | 1.281 ms |
| zetainvn | 0, 1 | 2.304 ms |
| zetap | 2.345 | 63.2 µs |
| zetapinv | -1 | 3.757 ms |

### `qfloat`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678 | 3.0 µs |
| Ei | 2.345678 | 2.9 µs |
| Li | 2.345 | 3.0 µs |
| abs | 0.7 | 3.1 ns |
| acos | 0.7 | 538.4 ns |
| acosec | 2.345 | 580.1 ns |
| acosech | 0.7 | 606.5 ns |
| acosh | 2.345 | 605.1 ns |
| acot | 0.7 | 519.0 ns |
| acoth | 2.345 | 498.2 ns |
| add | 0.7, 0.7 | 7.5 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 86.1 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 450.9 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 946.1 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 315.5 µs |
| arccovercos | 0.5 | 693.2 ns |
| arccoversin | 0.5 | 568.7 ns |
| archacovercos | 0.5 | 22.9 ns |
| archacoversin | 0.5 | 23.6 ns |
| archavercos | 0.5 | 129.9 ns |
| archaversin | 0.5 | 119.7 ns |
| arcvercos | 0.5 | 581.3 ns |
| arcversin | 0.5 | 651.9 ns |
| asec | 2.345 | 658.9 ns |
| asech | 0.7 | 589.2 ns |
| asin | 0.7 | 557.4 ns |
| asinh | 0.7 | 616.8 ns |
| atan | 0.7 | 408.2 ns |
| atan2 | 0.5, -0.75 | 447.3 ns |
| atanh | 0.7 | 500.9 ns |
| bessel_I | 2, 0.7 | 2.3 µs |
| bessel_J | 2, 0.7 | 1.3 µs |
| bessel_K | 2, 0.7 | 13.3 µs |
| bessel_Y | 2, 0.7 | 13.3 µs |
| beta | 2.3, 4.5 | 4.7 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 10.1 µs |
| binomial | 5, 2 | 123.9 ns |
| chebyshev_Tn | 2, 0.7 | 37.5 ns |
| chebyshev_Un | 2, 0.7 | 34.8 ns |
| circ | 0.7 | 17.3 ns |
| clausen | 3, 0.7 | 7.7 µs |
| clausen2 | 0.7 | 2.1 µs |
| clausen2inv | 0.5 | 46.2 µs |
| cos | 0.7 | 527.6 ns |
| cosec | 0.7 | 626.9 ns |
| cosech | 0.7 | 763.6 ns |
| cosh | 0.7 | 723.9 ns |
| cot | 0.7 | 1.0 µs |
| coth | 0.7 | 724.8 ns |
| covercos | 0.7 | 533.6 ns |
| coversin | 0.7 | 524.4 ns |
| cubrt | 0.7 | 1.3 µs |
| digamma | 2.345 | 2.5 µs |
| digammainv | 1 | 180.8 µs |
| dilog | 0.7 | 6.4 µs |
| diloginv | 0.5 | 40.8 µs |
| div | 0.7, 0.7 | 15.8 ns |
| erf | 0.7 | 1.2 µs |
| erfc | 0.7 | 1.2 µs |
| erfcinv | 0.5 | 37.6 ns |
| erfinv | 0.5 | 28.4 ns |
| exp | 1.23456789 | 640.7 ns |
| factorialinv | 2 | 24.6 µs |
| floor | 0.7 | 19.1 ns |
| gamma | 2.345 | 1.5 µs |
| gammainc_P | 2.3, 1.4 | 5.9 µs |
| gammainc_Q | 2.3, 1.4 | 5.5 µs |
| gammainc_lower | 2.3, 1.4 | 7.3 µs |
| gammainc_upper | 2.3, 1.4 | 7.1 µs |
| gammainv | 9.5 | 43.8 µs |
| gammainv_m1 | 2 | 35.9 µs |
| hacovercos | 0.7 | 497.9 ns |
| hacoversin | 0.7 | 480.0 ns |
| harmonic_poly | 2, 0.7 | 78.1 ns |
| havercos | 0.7 | 495.5 ns |
| haversin | 0.7 | 609.9 ns |
| hermite_Hn | 2, 0.7 | 41.9 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.3 µs |
| hypot | 0.7, 1.2 | 128.1 ns |
| invE1 | 0.25 | 34.0 µs |
| invEi | 1 | 29.7 µs |
| invLi | 1 | 52.5 µs |
| invsinc | 0.5 | 17.7 µs |
| invzetah_a | 1, 2 | 238.4 µs |
| invzetah_s | 1, 1.5 | 3.175 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 12.4 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 325.1 ns |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 47.2 µs |
| lambert_S (unit-circle base) | 0.001 | 339.1 µs |
| lambert_W0 | 0.7 | 34.4 µs |
| lambert_Wm1 | -0.2 | 5.5 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 15.9 µs |
| ldexp | 1.23456789, 3 | 11.4 ns |
| legendre_chi | 2, 0.7 | 13.4 µs |
| lerch_phi | 0.3, 2, 1.4 | 5.7 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 19.7 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 19.5 µs |
| lg | 2.345678 | 493.2 ns |
| lgamma | 2.345 | 3.1 µs |
| lgammainv | 1 | 30.3 µs |
| lgammainv_m1 | 1 | 35.4 µs |
| ln | 2.345678 | 451.4 ns |
| log | 2.345678 | 458.6 ns |
| log10 | 2.345678 | 570.1 ns |
| logbeta | 2.3, 4.5 | 9.0 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 7.3 µs |
| lommel_S | 0.5, 0.7, 1.2 | 2.8 µs |
| mul | 0.7, 0.7 | 7.9 ns |
| mul_pow10 | 1.23456789, 3 | 38.1 ns |
| neg | 0.7 | 2.3 ns |
| normal_cdf | 0.7 | 1.3 µs |
| normal_logpdf | 0.7 | 37.0 ns |
| normal_logpdfinv | -2 | 667.5 ns |
| normal_pdf | 0.7 | 653.1 ns |
| normal_pdfinv | 0.125 | 2.2 µs |
| polygamma | 3, 2.345 | 3.2 µs |
| polylog | 2, 0.7 | 6.2 µs |
| polylog1 | 0.7 | 462.2 ns |
| polylog1inv | 0.5 | 1.9 µs |
| pow | 1.23456789, 3.5 | 1.1 µs |
| pow10 | 3 | 22.2 ns |
| pow_int | 1.23456789, 3 | 32.1 ns |
| pow_integer | 1.23456789, 3 | 37.3 ns |
| productlog | 0.7 | 37.4 µs |
| qdigamma | 0.5, 2.3 | 11.5 µs |
| rect | 0.7 | 16.3 ns |
| root | 1.2345, 3 | 1.1 µs |
| round | 0.7 | 42.7 ns |
| roundn | 1.23456789, 3 | 455.4 ns |
| rounds | 1.23456789, 3 | 645.4 ns |
| sec | 0.7 | 509.7 ns |
| sech | 0.7 | 734.9 ns |
| sgn | 0.7 | 7.5 ns |
| sin | 0.567 | 516.3 ns |
| sinc | 0.7 | 543.6 ns |
| sinh | 0.7 | 729.2 ns |
| sqr | 0.7 | 6.6 ns |
| sqrt | 1.23456789 | 50.6 ns |
| step | 0.7 | 8.1 ns |
| struve_H | 2, 0.7 | 6.9 µs |
| struve_L | 2, 0.7 | 4.7 µs |
| sub | 0.7, 0.7 | 7.9 ns |
| tan | 0.7 | 902.5 ns |
| tanh | 0.7 | 749.5 ns |
| tetragamma | 2.345 | 2.3 µs |
| tetragammainv | -1 | 148.7 µs |
| tri | 0.7 | 15.1 ns |
| trigamma | 2.345 | 2.2 µs |
| trigammainv | 1 | 233.9 µs |
| vercos | 0.7 | 509.0 ns |
| versin | 0.7 | 531.0 ns |
| zatahp | 2.3, 1.4 | 87.8 µs |
| zatahp (integer order) | -4, 0.75 | 35.5 µs |
| zeta | 2.345 | 65.7 µs |
| zetah | 2.3, 1.4 | 89.0 µs |
| zetainv | 2 | 1.490 ms |
| zetap | 2.345 | 68.2 µs |
| zetapinv | -1 | 5.435 ms |

### `qcomplex`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678+0.125i | 13.5 µs |
| Ei | 2.345678+0.125i | 12.9 µs |
| Li | 2.345+0.125i | 11.1 µs |
| abs | 0.7+0.125i | 149.1 ns |
| acos | 0.7+0.125i | 1.5 µs |
| acosec | 2.345+0.125i | 1.6 µs |
| acosech | 0.7+0.125i | 1.6 µs |
| acosh | 2.345+0.125i | 2.0 µs |
| acot | 0.7+0.125i | 2.5 µs |
| acoth | 2.345+0.125i | 1.3 µs |
| add | 0.7+0.125i, 0.7+0.125i | 18.7 ns |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 455.0 µs |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 844.3 µs |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 932.6 µs |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 1.058 ms |
| arccovercos | 0.5+0.125i | 1.6 µs |
| arccoversin | 0.5+0.125i | 1.6 µs |
| archacovercos | 0.5+0.125i | 771.4 ns |
| archacoversin | 0.5+0.125i | 759.8 ns |
| archavercos | 0.5+0.125i | 755.7 ns |
| archaversin | 0.5+0.125i | 767.0 ns |
| arcvercos | 0.5+0.125i | 1.6 µs |
| arcversin | 0.5+0.125i | 1.7 µs |
| arg | 0.7+0.125i | 504.3 ns |
| asec | 2.345+0.125i | 1.7 µs |
| asech | 0.7+0.125i | 2.2 µs |
| asin | 0.7+0.125i | 1.5 µs |
| asinh | 0.7+0.125i | 1.4 µs |
| atan | 0.7+0.125i | 2.3 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 2.4 µs |
| atanh | 0.7+0.125i | 1.2 µs |
| bessel_I | 2, 0.7+0.125i | 42.4 µs |
| bessel_J | 2, 0.7+0.125i | 39.9 µs |
| bessel_K | 2, 0.7+0.125i | 90.4 µs |
| bessel_Y | 2, 0.7+0.125i | 89.7 µs |
| beta | 2.3+0.125i, 4.5+0.125i | 203.6 µs |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 197.0 µs |
| binomial | 5+0.125i, 2+0.125i | 135.1 µs |
| chebyshev_Tn | 2, 0.7+0.125i | 116.8 ns |
| chebyshev_Un | 2, 0.7+0.125i | 122.0 ns |
| circ | 0.7 | 22.2 ns |
| clausen | 3, 0.7+0.125i | 14.2 µs |
| clausen2 | 0.7+0.125i | 7.1 µs |
| clausen2inv | 0.5+0.125i | 210.2 µs |
| conj | 0.7+0.125i | 4.7 ns |
| cos | 0.7+0.125i | 1.6 µs |
| cosec | 0.7+0.125i | 1.7 µs |
| cosech | 0.7+0.125i | 2.1 µs |
| cosh | 0.7+0.125i | 1.7 µs |
| cot | 0.7+0.125i | 1.9 µs |
| coth | 0.7+0.125i | 2.4 µs |
| covercos | 0.7+0.125i | 1.4 µs |
| coversin | 0.7+0.125i | 1.4 µs |
| cubrt | 0.7+0.125i | 2.9 µs |
| digamma | 2.345+0.125i | 6.3 µs † |
| digammainv | 1+0.125i | 4.578 ms |
| dilog | 0.7+0.125i | 23.7 µs |
| diloginv | 0.5+0.125i | 4.124 ms |
| div | 0.7+0.125i, 0.7+0.125i | 140.7 ns |
| erf | 0.7+0.125i | 22.9 µs |
| erfc | 0.7+0.125i | 21.3 µs |
| erfcinv | 0.5+0.125i | 90.8 µs |
| erfinv | 0.5+0.125i | 93.4 µs |
| exp | 1.23456789+0.125i | 1.7 µs |
| factorialinv | 2+0.125i | 1.333 ms |
| floor | 0.7+0.125i | 41.9 ns |
| gamma | 2.345+0.125i | 77.0 µs † |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 97.6 µs |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 95.2 µs |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 17.5 µs |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 93.7 µs |
| gammainv | 9.5+0.125i | 1.161 ms † |
| gammainv_m1 | 2+0.125i | 1.204 ms |
| hacovercos | 0.7+0.125i | 1.7 µs |
| hacoversin | 0.7+0.125i | 1.7 µs |
| harmonic_poly | 2, 0.7+0.125i | 198.8 ns |
| havercos | 0.7+0.125i | 2.0 µs |
| haversin | 0.7+0.125i | 1.7 µs |
| hermite_Hn | 2, 0.7+0.125i | 125.1 ns |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 12.6 µs |
| hypot | 0.7+0.125i, 1.2+0.125i | 416.7 ns |
| imag_part | 0.7+0.125i | 3.3 ns |
| inv | 0.7+0.125i | 79.8 ns |
| invE1 | 0.25+0.125i | 238.8 µs |
| invEi | 1+0.125i | 172.1 µs |
| invLi | 1+0.125i | 179.7 µs |
| invsinc | 0.5+0.125i | 2.605 ms |
| invzetah_a | 1+0.125i, 2 | 21.274 ms |
| invzetah_s | 1+0.125i, 1.5 | 77.133 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 45.7 µs |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 1.0 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 171.2 µs |
| lambert_S (unit-circle base) | 0.001 | 369.2 µs |
| lambert_W0 | 0.7+0.125i | 15.2 µs |
| lambert_Wm1 | -0.2+0.125i | 11.9 µs |
| lambert_Wn | 1, 0.7+0.125i | 11.0 µs |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 75.3 µs |
| ldexp | 1.23456789+0.125i, 3 | 24.6 ns |
| legendre_chi | 2, 0.7+0.125i | 96.7 µs |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 213.2 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 91.9 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 383.2 µs |
| lg | 2.345678+0.125i | 1.1 µs |
| lgamma | 2.345+0.125i | 71.7 µs † |
| lgammainv | 1+0.125i | 1.576 ms |
| lgammainv_m1 | 1+0.125i | 1.289 ms |
| ln | 2.345678+0.125i | 1.0 µs |
| log | 2.345678+0.125i | 1.2 µs |
| log10 | 2.345678+0.125i | 1.1 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 225.0 µs |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 195.6 µs |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 164.8 µs |
| mul | 0.7+0.125i, 0.7+0.125i | 58.9 ns |
| neg | 0.7+0.125i | 6.7 ns |
| normal_cdf | 0.7+0.125i | 19.7 µs |
| normal_logpdf | 0.7+0.125i | 81.8 ns |
| normal_logpdfinv | -2+0.125i | 2.6 µs |
| normal_pdf | 0.7+0.125i | 2.1 µs |
| normal_pdfinv | 0.125+0.125i | 4.0 µs |
| polygamma | 3, 2.345+0.125i | 8.8 µs |
| polylog | 2, 0.7+0.125i | 25.8 µs |
| polylog1 | 0.7+0.125i | 1.2 µs |
| polylog1inv | 0.5+0.125i | 5.5 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2.6 µs |
| pow_integer | 1.23456789+0.125i, 3 | 127.4 ns |
| productlog | 0.7+0.125i | 15.0 µs |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 60.4 µs |
| real_part | 0.7+0.125i | 2.9 ns |
| rect | 0.7 | 20.8 ns |
| root | 1.2345+0.125i, 3 | 2.8 µs |
| round | 0.7+0.125i | 93.6 ns |
| roundn | 1.23456789+0.125i, 3 | 642.3 ns |
| rounds | 1.23456789+0.125i, 3 | 1.2 µs |
| sec | 0.7+0.125i | 1.8 µs |
| sech | 0.7+0.125i | 1.8 µs |
| sgn | 0.7 | 13.3 ns |
| sin | 0.567+0.125i | 1.6 µs |
| sinc | 0.7+0.125i | 1.9 µs |
| sinh | 0.7+0.125i | 1.8 µs |
| sqr | 0.7+0.125i | 50.5 ns |
| sqrt | 1.23456789+0.125i | 412.1 ns |
| step | 0.7 | 12.3 ns |
| struve_H | 2, 0.7+0.125i | 66.5 µs |
| struve_L | 2, 0.7+0.125i | 67.8 µs |
| sub | 0.7+0.125i, 0.7+0.125i | 17.7 ns |
| tan | 0.7+0.125i | 1.8 µs |
| tanh | 0.7+0.125i | 2.1 µs |
| tetragamma | 2.345+0.125i | 7.6 µs † |
| tetragammainv | -1+0.125i | 5.956 ms |
| tri | 0.7 | 20.4 ns |
| trigamma | 2.345+0.125i | 5.0 µs † |
| trigammainv | 1+0.125i | 5.395 ms |
| vercos | 0.7+0.125i | 1.8 µs |
| versin | 0.7+0.125i | 1.7 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 227.7 µs |
| zatahp (integer order) | -4, 0.75+0.125i | 104.4 µs |
| zeta | 2.345+0.125i | 133.1 µs |
| zetah | 2.3+0.125i, 1.4+0.125i | 203.3 µs |
| zetainv | 2+0.125i | 40.549 ms |
| zetainvn | 0, 1 | 2.849 ms |
| zetap | 2.345+0.125i | 151.8 µs |
| zetapinv | -1+0.125i | 131.670 ms |

### `mpfr`

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 14.1 µs | 34.0 µs | 57.1 µs | 113.3 µs | 431.7 µs | 1.955 ms |
| Ei | 2.345678 | 14.0 µs | 30.0 µs | 59.6 µs | 83.6 µs | 442.2 µs | 2.009 ms |
| Li | 2.345 | 15.2 µs | 32.2 µs | 79.0 µs | 112.1 µs | 423.1 µs | 1.848 ms |
| abs | 0.7 | 13.8 ns | 13.8 ns | 15.3 ns | 16.1 ns | 25.6 ns | 33.1 ns |
| acos | 0.7 | 8.1 µs | 10.3 µs | 15.9 µs | 20.4 µs | 68.8 µs | 227.5 µs |
| acosec | 2.345 | 4.8 µs | 8.0 µs | 17.4 µs | 22.5 µs | 65.3 µs | 284.0 µs |
| acosech | 0.7 | 2.8 µs | 5.6 µs | 9.0 µs | 15.1 µs | 39.0 µs | 115.9 µs |
| acosh | 2.345 | 2.9 µs | 7.2 µs | 11.4 µs | 14.3 µs | 40.7 µs | 124.7 µs |
| acot | 0.7 | 3.3 µs | 7.3 µs | 11.1 µs | 17.1 µs | 62.4 µs | 212.6 µs |
| acoth | 2.345 | 2.7 µs | 5.1 µs | 10.0 µs | 15.8 µs | 35.2 µs | 126.0 µs |
| add | 0.7, 0.7 | 30.7 ns | 29.1 ns | 31.2 ns | 42.9 ns | 38.7 ns | 51.6 ns |
| add_long | 17, 3 | 222.8 ns | 227.5 ns | 255.4 ns | 248.3 ns | 271.2 ns | 242.5 ns |
| addmul | 0.7, 0.7, 0.7 | 127.9 ns | 172.2 ns | 279.0 ns | 388.7 ns | 946.6 ns | 1.5 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 87.3 µs | 203.9 µs | 385.7 µs | 685.9 µs | 2.766 ms | 12.781 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.253 ms | 2.587 ms | 4.421 ms | 7.811 ms | 17.594 ms | 65.207 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 1.942 ms | 4.042 ms | 6.607 ms | 10.211 ms | 25.457 ms | 123.429 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 828.9 µs | 1.789 ms | 3.183 ms | 4.355 ms | 15.182 ms | 63.199 ms |
| arccovercos | 0.5 | 4.1 µs | 8.4 µs | 11.8 µs | 16.7 µs | 65.9 µs | 217.3 µs |
| arccoversin | 0.5 | 3.9 µs | 9.0 µs | 11.0 µs | 16.8 µs | 66.2 µs | 219.3 µs |
| archacovercos | 0.5 | 481.9 ns | 556.5 ns | 556.2 ns | 541.6 ns | 538.4 ns | 590.7 ns |
| archacoversin | 0.5 | 603.0 ns | 486.6 ns | 547.9 ns | 503.1 ns | 570.6 ns | 569.1 ns |
| archavercos | 0.5 | 1.1 µs | 1.3 µs | 1.2 µs | 1.4 µs | 1.4 µs | 1.4 µs |
| archaversin | 0.5 | 1.2 µs | 1.2 µs | 1.3 µs | 1.7 µs | 1.3 µs | 1.5 µs |
| arcvercos | 0.5 | 5.9 µs | 10.3 µs | 13.7 µs | 24.1 µs | 86.6 µs | 230.5 µs |
| arcversin | 0.5 | 6.0 µs | 11.1 µs | 13.8 µs | 21.3 µs | 72.3 µs | 220.2 µs |
| arg | 0.7 | 331.4 ns | 292.5 ns | 285.2 ns | 325.6 ns | 281.0 ns | 310.6 ns |
| asec | 2.345 | 5.4 µs | 8.7 µs | 15.8 µs | 22.2 µs | 68.2 µs | 275.0 µs |
| asech | 0.7 | 3.9 µs | 5.7 µs | 9.7 µs | 15.4 µs | 38.9 µs | 132.3 µs |
| asin | 0.7 | 4.5 µs | 8.7 µs | 11.9 µs | 19.4 µs | 62.1 µs | 219.2 µs |
| asinh | 0.7 | 3.5 µs | 5.8 µs | 8.9 µs | 14.2 µs | 37.1 µs | 130.7 µs |
| atan | 0.7 | 3.2 µs | 7.8 µs | 11.5 µs | 17.8 µs | 63.1 µs | 191.6 µs |
| atan2 | 0.5, -0.75 | 4.7 µs | 8.2 µs | 11.5 µs | 16.3 µs | 62.0 µs | 210.5 µs |
| atanh | 0.7 | 3.0 µs | 5.4 µs | 8.4 µs | 14.3 µs | 34.6 µs | 129.3 µs |
| bessel_I | 2, 0.7 | 4.3 µs | 12.1 µs | 22.4 µs | 41.1 µs | 157.8 µs | 711.8 µs |
| bessel_J | 2, 0.7 | 4.6 µs | 10.9 µs | 23.3 µs | 37.6 µs | 156.2 µs | 902.0 µs |
| bessel_K | 2, 0.7 | 24.6 µs | 49.0 µs | 87.8 µs | 134.5 µs | 469.0 µs | 1.973 ms |
| bessel_Y | 2, 0.7 | 24.5 µs | 49.3 µs | 95.3 µs | 128.4 µs | 533.2 µs | 2.040 ms |
| beta | 2.3, 4.5 | 89.8 µs | 215.5 µs | 333.3 µs | 595.7 µs | 2.034 ms | 11.581 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 89.3 µs | 156.1 µs | 305.5 µs | 489.0 µs | 2.080 ms | 8.356 ms |
| binomial | 5, 2 | 1.4 µs | 1.6 µs | 1.5 µs | 1.5 µs | 1.6 µs | 1.6 µs |
| ceil | 0.7 | 23.6 ns | 23.6 ns | 25.8 ns | 23.8 ns | 27.8 ns | 25.6 ns |
| chebyshev_Tn | 2, 0.7 | 773.5 ns | 1.0 µs | 992.3 ns | 1.2 µs | 2.2 µs | 4.5 µs |
| chebyshev_Un | 2, 0.7 | 776.5 ns | 797.4 ns | 1.0 µs | 1.3 µs | 2.1 µs | 4.4 µs |
| circ | 0.7 | 25.5 ns | 26.9 ns | 41.6 ns | 24.0 ns | 26.3 ns | 22.8 ns |
| clausen | 3, 0.7 | 16.3 µs | 31.5 µs | 58.6 µs | 97.0 µs | 351.1 µs | 1.903 ms |
| clausen2 | 0.7 | 17.4 µs | 40.5 µs | 63.6 µs | 117.1 µs | 392.4 µs | 2.384 ms |
| clausen2inv | 0.5 | 110.3 µs | 196.1 µs | 258.4 µs | 501.3 µs | 1.518 ms | 7.291 ms |
| conj | 0.7 | 14.4 ns | 16.0 ns | 16.3 ns | 20.8 ns | 21.6 ns | 37.6 ns |
| cos | 0.7 | 2.0 µs | 4.5 µs | 7.0 µs | 11.1 µs | 37.9 µs | 125.4 µs |
| cosec | 0.7 | 2.4 µs | 4.9 µs | 8.7 µs | 13.4 µs | 39.4 µs | 134.8 µs |
| cosech | 0.7 | 2.7 µs | 4.9 µs | 8.7 µs | 13.0 µs | 38.7 µs | 132.2 µs |
| cosh | 0.7 | 1.8 µs | 3.6 µs | 6.6 µs | 11.7 µs | 40.6 µs | 127.2 µs |
| cot | 0.7 | 2.6 µs | 6.3 µs | 8.6 µs | 13.1 µs | 40.2 µs | 133.0 µs |
| coth | 0.7 | 2.5 µs | 5.5 µs | 9.6 µs | 12.9 µs | 38.5 µs | 133.2 µs |
| covercos | 0.7 | 2.2 µs | 3.7 µs | 8.3 µs | 12.8 µs | 39.7 µs | 131.6 µs |
| coversin | 0.7 | 2.2 µs | 3.8 µs | 6.9 µs | 12.6 µs | 39.6 µs | 122.7 µs |
| cubrt | 0.7 | 681.2 ns | 829.8 ns | 1.1 µs | 1.7 µs | 3.9 µs | 9.5 µs |
| digamma | 2.345 | 27.4 µs | 78.2 µs | 125.8 µs | 224.2 µs | 691.4 µs | 2.999 ms |
| digammainv | 1 | 331.1 µs | 769.1 µs | 1.025 ms | 1.839 ms | 6.273 ms | 21.497 ms |
| dilog | 0.7 | 26.2 µs | 51.5 µs | 90.3 µs | 166.9 µs | 532.9 µs | 2.487 ms |
| diloginv | 0.5 | 86.6 µs | 186.7 µs | 356.5 µs | 430.9 µs | 1.643 ms | 6.168 ms |
| div | 0.7, 0.7 | 48.0 ns | 52.5 ns | 58.9 ns | 50.3 ns | 54.0 ns | 57.5 ns |
| erf | 0.7 | 11.2 µs | 21.8 µs | 41.0 µs | 75.2 µs | 328.4 µs | 1.591 ms |
| erfc | 0.7 | 10.3 µs | 21.3 µs | 41.3 µs | 81.8 µs | 283.5 µs | 1.499 ms |
| erfcinv | 0.5 | 35.2 µs | 82.6 µs | 115.3 µs | 235.0 µs | 2.190 ms † | 3.741 ms |
| erfinv | 0.5 | 40.2 µs | 75.7 µs | 133.8 µs | 218.5 µs | 1.103 ms | 3.949 ms |
| exp | 1.23456789 | 2.4 µs | 5.0 µs | 7.3 µs | 12.0 µs | 42.6 µs | 98.1 µs |
| exp10 | 0.7 | 2.6 µs | 5.5 µs | 8.9 µs | 12.0 µs | 34.1 µs | 108.8 µs |
| exp2 | 0.7 | 2.4 µs | 5.6 µs | 8.2 µs | 16.2 µs | 38.5 µs | 106.1 µs |
| expm1 | 0.7 | 1.7 µs | 5.4 µs | 7.7 µs | 14.0 µs | 44.0 µs | 139.5 µs |
| factorialinv | 2 | 202.6 µs | 453.7 µs | 800.3 µs | 1.223 ms | 4.086 ms | 18.748 ms |
| floor | 0.7 | 27.3 ns | 23.4 ns | 21.4 ns | 26.9 ns | 24.1 ns | 24.1 ns |
| gamma | 2.345 | 29.1 µs | 71.6 µs | 133.2 µs | 187.1 µs | 787.5 µs | 3.305 ms |
| gammainc_P | 2.3, 1.4 | 88.8 µs | 201.4 µs | 307.9 µs | 488.6 µs | 2.022 ms | 9.892 ms |
| gammainc_Q | 2.3, 1.4 | 84.1 µs | 176.4 µs | 327.2 µs | 526.2 µs | 1.999 ms | 15.961 ms † |
| gammainc_lower | 2.3, 1.4 | 61.2 µs | 106.4 µs | 191.9 µs | 280.3 µs | 1.098 ms | 5.481 ms |
| gammainc_upper | 2.3, 1.4 | 100.7 µs | 180.4 µs | 306.4 µs | 526.1 µs | 2.225 ms | 9.520 ms |
| gammainv | 9.5 | 223.4 µs | 447.4 µs | 951.5 µs | 1.414 ms | 5.861 ms | 22.190 ms |
| gammainv_m1 | 2 | 274.5 µs | 574.4 µs | 1.040 ms | 1.362 ms | 6.215 ms † | 22.692 ms |
| hacovercos | 0.7 | 2.4 µs | 5.2 µs | 7.0 µs | 13.5 µs | 46.5 µs | 138.9 µs |
| hacoversin | 0.7 | 2.4 µs | 4.2 µs | 7.6 µs | 14.7 µs | 50.7 µs | 139.3 µs |
| harmonic_poly | 2, 0.7 | 1.4 µs | 1.5 µs | 2.0 µs | 2.3 µs | 4.1 µs | 7.7 µs |
| havercos | 0.7 | 1.6 µs | 3.8 µs | 6.8 µs | 11.0 µs | 42.6 µs | 159.2 µs |
| haversin | 0.7 | 1.8 µs | 3.6 µs | 6.2 µs | 10.4 µs | 58.1 µs | 155.2 µs |
| hermite_Hn | 2, 0.7 | 798.0 ns | 853.6 ns | 1.0 µs | 1.3 µs | 3.2 µs | 7.9 µs † |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 18.3 µs | 44.6 µs | 82.6 µs | 139.9 µs | 801.1 µs | 3.177 ms |
| hypot | 0.7, 1.2 | 296.3 ns | 529.9 ns | 791.6 ns | 1.0 µs | 2.4 µs | 7.2 µs |
| imag_part | 0.7 | 7.4 ns | 6.4 ns | 6.5 ns | 6.0 ns | 6.0 ns | 6.6 ns |
| inv | 0.7 | 130.1 ns | 233.2 ns | 345.8 ns | 452.4 ns | 1.3 µs | 5.4 µs |
| invE1 | 0.25 | 81.3 µs | 138.5 µs | 274.9 µs | 341.8 µs | 1.116 ms | 5.168 ms |
| invEi | 1 | 60.1 µs | 116.3 µs | 287.7 µs | 342.6 µs | 1.093 ms | 4.899 ms |
| invLi | 1 | 98.6 µs | 200.9 µs | 274.9 µs | 621.1 µs | 1.984 ms | 9.061 ms |
| invsinc | 0.5 | 28.8 µs | 39.2 µs | 64.8 µs | 82.0 µs | 246.7 µs | 1.050 ms |
| invzetah_a | 1, 2 | 336.7 µs | 946.2 µs | 1.295 ms | 2.197 ms | 6.330 ms | 35.477 ms |
| invzetah_s | 1, 1.5 | 5.824 ms | 9.074 ms | 10.882 ms | 19.361 ms | 72.150 ms | 332.424 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 33.7 µs | 41.1 µs | 66.0 µs | 96.2 µs | 261.4 µs | 707.6 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.6 µs | 1.7 µs | 1.5 µs | 1.7 µs | 1.6 µs | 1.5 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 132.5 µs | 241.0 µs | 437.4 µs | 567.1 µs | 2.194 ms | 7.036 ms |
| lambert_S (unit-circle base) | 0.001 | 9.348 ms | 26.448 ms | 54.693 ms | 66.847 ms | 227.865 ms | 757.343 ms |
| lambert_W0 | 0.7 | 20.0 µs | 33.6 µs | 49.4 µs | 98.0 µs | 228.7 µs | 598.3 µs |
| lambert_Wm1 | -0.2 | 25.6 µs | 41.2 µs | 61.9 µs | 96.4 µs | 247.0 µs | 632.1 µs |
| lambert_Wn | 1, 0.7 | 41.6 µs | 97.9 µs | 107.0 µs | 237.1 µs | 454.0 µs | 1.523 ms |
| lauricella_F | 0.5, 0.3, 2.5 | 754.6 µs | 1.616 ms | 2.777 ms | 4.472 ms | 11.852 ms | 51.184 ms |
| ldexp | 1.23456789, 3 | 45.8 ns | 52.4 ns | 49.3 ns | 62.5 ns | 73.6 ns | 70.3 ns |
| legendre_chi | 2, 0.7 | 137.0 µs | 245.9 µs | 418.4 µs | 627.7 µs | 2.529 ms | 10.802 ms |
| lerch_phi | 0.3, 2, 1.4 | 54.7 µs | 1.7 µs | 1.5 µs | 1.7 µs | 1.7 µs | 2.2 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 21.2 µs | 20.3 µs | 22.6 µs | 21.6 µs | 24.6 µs | 23.9 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 20.8 µs | 22.2 µs | 20.7 µs | 21.7 µs | 22.3 µs | 26.5 µs |
| lg | 2.345678 | 2.6 µs | 4.3 µs | 6.6 µs | 10.5 µs | 28.7 µs | 117.5 µs |
| lgamma | 2.345 | 27.6 µs | 73.0 µs | 137.0 µs | 196.9 µs | 697.9 µs | 4.279 ms |
| lgammainv | 1 | 266.2 µs | 557.0 µs | 1.103 ms | 1.257 ms | 4.429 ms | 22.238 ms |
| lgammainv_m1 | 1 | 270.2 µs | 488.7 µs | 1.041 ms | 1.321 ms | 4.635 ms | 19.306 ms |
| ln | 2.345678 | 2.8 µs | 3.6 µs | 7.3 µs | 11.1 µs | 27.4 µs | 122.5 µs |
| log | 2.345678 | 2.4 µs | 4.1 µs | 6.0 µs | 10.1 µs | 25.2 µs | 123.9 µs |
| log10 | 2.345678 | 2.5 µs | 3.8 µs | 5.5 µs | 11.4 µs | 32.8 µs | 128.6 µs |
| log1p | 0.7 | 2.8 µs | 5.1 µs | 7.9 µs | 12.3 µs | 35.0 µs | 121.2 µs |
| log2 | 2.345678 | 2.7 µs | 3.8 µs | 6.4 µs | 10.2 µs | 31.5 µs | 121.1 µs |
| logbeta | 2.3, 4.5 | 85.6 µs | 177.4 µs | 359.1 µs | 615.0 µs | 2.265 ms | 12.016 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 80.1 µs | 160.7 µs | 276.8 µs | 568.8 µs | 1.612 ms | 9.642 ms |
| lommel_S | 0.5, 0.7, 1.2 | 24.2 µs | 50.9 µs | 99.0 µs | 329.5 µs | 1.388 ms | 6.338 ms |
| mul | 0.7, 0.7 | 69.5 ns | 125.7 ns | 150.2 ns | 207.5 ns | 709.1 ns | 1.8 µs |
| mul_long | 17, 3 | 212.0 ns | 215.1 ns | 247.0 ns | 229.2 ns | 201.7 ns | 268.1 ns |
| mul_pow10 | 1.23456789, 3 | 111.4 ns | 100.7 ns | 100.1 ns | 108.6 ns | 133.8 ns | 239.8 ns |
| neg | 0.7 | 17.0 ns | 13.9 ns | 14.9 ns | 16.8 ns | 20.8 ns | 41.2 ns |
| normal_cdf | 0.7 | 4.6 µs | 11.9 µs | 27.2 µs | 74.0 µs | 247.3 µs | 1.341 ms |
| normal_logpdf | 0.7 | 123.0 ns | 163.0 ns | 212.9 ns | 315.5 ns | 633.6 ns | 1.7 µs |
| normal_logpdfinv | -2 | 302.5 ns | 494.1 ns | 931.3 ns | 1.2 µs | 1.8 µs | 3.1 µs |
| normal_pdf | 0.7 | 2.6 µs | 5.2 µs | 9.1 µs | 15.8 µs | 38.3 µs | 104.3 µs |
| normal_pdfinv | 0.125 | 1.1 µs | 1.3 µs | 1.5 µs | 1.9 µs | 2.2 µs | 5.4 µs |
| polygamma | 3, 2.345 | 46.1 µs | 183.4 µs | 258.0 µs | 393.8 µs | 1.260 ms | 4.513 ms |
| polylog | 2, 0.7 | 25.8 µs | 46.0 µs | 101.1 µs | 160.2 µs | 598.1 µs | 2.472 ms |
| polylog1 | 0.7 | 2.5 µs | 5.0 µs | 8.3 µs | 14.1 µs | 37.2 µs | 134.2 µs |
| polylog1inv | 0.5 | 2.5 µs | 4.1 µs | 5.9 µs | 8.6 µs | 20.3 µs | 54.6 µs |
| pow | 1.23456789, 3.5 | 815.4 ns | 2.1 µs | 3.2 µs | 6.1 µs | 13.5 µs | 46.8 µs |
| pow10 | 3 | 54.5 ns | 54.4 ns | 61.9 ns | 62.9 ns | 75.1 ns | 76.6 ns |
| pow_int | 1.23456789, 3 | 153.5 ns | 352.3 ns | 498.2 ns | 784.5 ns | 1.6 µs | 4.8 µs |
| pow_integer | 1.23456789, 3 | 161.1 ns | 270.0 ns | 500.1 ns | 839.7 ns | 1.8 µs | 5.5 µs |
| productlog | 0.7 | 21.2 µs | 34.6 µs | 47.2 µs | 100.1 µs | 217.1 µs | 640.8 µs |
| qdigamma | 0.5, 2.3 | 430.9 µs | 884.4 µs | 1.744 ms | 3.013 ms | 11.608 ms | 73.754 ms |
| real_part | 0.7 | 15.9 ns | 15.2 ns | 17.9 ns | 20.7 ns | 24.4 ns | 45.2 ns |
| rect | 0.7 | 23.7 ns | 24.5 ns | 23.7 ns | 26.9 ns | 29.4 ns | 25.6 ns |
| root | 1.2345, 3 | 1.1 µs | 1.2 µs | 1.7 µs | 2.1 µs | 3.8 µs | 9.6 µs |
| round | 0.7 | 28.2 ns | 26.1 ns | 27.1 ns | 27.1 ns | 30.6 ns | 33.7 ns |
| roundn | 1.23456789, 3 | 318.3 ns | 341.6 ns | 395.0 ns | 446.5 ns | 595.4 ns | 931.8 ns |
| rounds | 1.23456789, 3 | 579.4 ns | 722.2 ns | 627.3 ns | 717.5 ns | 922.2 ns | 1.4 µs |
| sec | 0.7 | 2.2 µs | 3.9 µs | 7.1 µs | 12.8 µs | 37.2 µs | 140.1 µs |
| sech | 0.7 | 2.3 µs | 4.4 µs | 7.6 µs | 16.0 µs | 37.1 µs | 139.7 µs |
| sgn | 0.7 | 22.0 ns | 21.8 ns | 19.3 ns | 19.7 ns | 20.7 ns | 20.6 ns |
| sin | 0.567 | 1.8 µs | 4.6 µs | 8.3 µs | 11.8 µs | 40.1 µs | 149.6 µs |
| sinc | 0.7 | 4.1 µs | 9.8 µs | 10.6 µs | 14.4 µs | 47.2 µs | 159.5 µs |
| sincos | 0.7 | 2.0 µs | 16.6 µs † | 7.9 µs | 13.0 µs | 40.8 µs | 133.1 µs |
| sinh | 0.7 | 1.9 µs | 11.7 µs † | 8.4 µs | 13.4 µs | 35.7 µs | 178.5 µs |
| sinhcosh | 0.7 | 1.9 µs | 4.9 µs | 7.2 µs | 12.1 µs | 47.8 µs | 145.1 µs |
| sqr | 0.7 | 60.7 ns | 102.6 ns | 153.9 ns | 217.6 ns | 611.5 ns | 1.8 µs |
| sqrt | 1.23456789 | 218.5 ns | 398.0 ns | 511.3 ns | 588.0 ns | 1.2 µs | 2.5 µs |
| step | 0.7 | 21.1 ns | 21.8 ns | 17.6 ns | 17.6 ns | 18.2 ns | 17.7 ns |
| struve_H | 2, 0.7 | 11.1 µs | 32.0 µs | 47.9 µs | 73.2 µs | 319.9 µs | 1.270 ms |
| struve_L | 2, 0.7 | 10.6 µs | 30.0 µs | 49.7 µs | 72.4 µs | 309.9 µs | 1.427 ms |
| sub | 0.7, 0.7 | 26.4 ns | 22.9 ns | 26.3 ns | 28.1 ns | 34.1 ns | 43.6 ns |
| submul | 0.7, 0.7, 0.7 | 119.3 ns | 208.4 ns | 281.9 ns | 394.3 ns | 827.1 ns | 1.8 µs |
| tan | 0.7 | 2.7 µs | 5.0 µs | 8.2 µs | 13.0 µs | 44.8 µs | 133.9 µs |
| tanh | 0.7 | 2.8 µs | 4.8 µs | 8.0 µs | 12.1 µs | 43.7 µs | 139.1 µs |
| tetragamma | 2.345 | 36.6 µs | 126.9 µs | 205.8 µs | 318.1 µs | 967.5 µs | 4.177 ms |
| tetragammainv | -1 | 301.8 µs | 634.1 µs | 1.132 ms | 1.895 ms | 5.611 ms | 20.305 ms |
| tri | 0.7 | 120.2 ns | 103.5 ns | 114.9 ns | 128.7 ns | 141.9 ns | 193.8 ns |
| trigamma | 2.345 | 34.7 µs | 87.0 µs | 169.1 µs | 253.4 µs | 817.3 µs | 3.353 ms |
| trigammainv | 1 | 377.6 µs | 911.2 µs | 1.484 ms | 2.565 ms | 6.249 ms | 24.421 ms |
| vercos | 0.7 | 1.5 µs | 3.5 µs | 6.2 µs | 11.0 µs | 42.0 µs | 137.9 µs |
| versin | 0.7 | 1.9 µs | 3.5 µs | 6.3 µs | 13.3 µs | 40.8 µs | 131.0 µs |
| zatahp | 2.3, 1.4 | 60.5 µs | 157.6 µs | 241.4 µs | 429.1 µs | 1.160 ms | 4.979 ms |
| zatahp (integer order) | -4, 0.75 | 48.6 µs | 99.9 µs | 154.5 µs | 278.3 µs | 637.5 µs | 2.598 ms |
| zeta | 2.345 | 178.6 µs | 238.1 µs | 460.5 µs | 742.7 µs | 3.597 ms | 17.387 ms |
| zeta_pair | 2.345 | 231.7 µs | 333.8 µs | 675.8 µs | 1.137 ms | 5.350 ms | 21.317 ms |
| zetah | 2.3, 1.4 | 35.3 µs | 69.6 µs | 115.0 µs | 162.1 µs | 571.8 µs | 2.280 ms |
| zetainv | 2 | 2.967 ms | 4.628 ms | 9.280 ms | 13.108 ms | 57.799 ms | 261.799 ms |
| zetainvn | 0, 1 | 6.031 ms | 18.531 ms | 34.889 ms | 57.607 ms | 286.716 ms | 1.218 s |
| zetap | 2.345 | 273.7 µs | 439.9 µs | 681.6 µs | 1.144 ms | 4.538 ms | 19.361 ms |
| zetapinv | -1 | 7.683 ms | 17.933 ms | 26.792 ms | 46.005 ms | 178.237 ms | 870.209 ms |

### `mpc`

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 37.6 µs | 77.4 µs | 196.7 µs | 310.7 µs | 976.8 µs | 3.973 ms |
| Ei | 2.345678+0.125i | 38.5 µs | 80.9 µs | 153.1 µs | 277.8 µs | 959.9 µs | 4.085 ms |
| Li | 2.345+0.125i | 51.0 µs | 102.8 µs | 199.7 µs | 350.8 µs | 1.318 ms | 6.522 ms |
| abs | 0.7+0.125i | 404.8 ns | 642.7 ns | 715.0 ns | 940.7 ns | 2.1 µs | 4.5 µs |
| acos | 0.7+0.125i | 12.0 µs | 21.6 µs | 27.5 µs | 47.1 µs | 127.4 µs | 368.4 µs |
| acosec | 2.345+0.125i | 22.6 µs | 37.7 µs | 66.5 µs | 99.2 µs | 255.2 µs | 968.7 µs |
| acosech | 0.7+0.125i | 12.5 µs | 17.9 µs | 27.8 µs | 46.3 µs | 126.9 µs | 402.9 µs |
| acosh | 2.345+0.125i | 12.4 µs | 18.3 µs | 30.9 µs | 46.3 µs | 115.0 µs | 460.4 µs |
| acot | 0.7+0.125i | 10.3 µs | 15.8 µs | 26.5 µs | 40.9 µs | 107.4 µs | 578.8 µs |
| acoth | 2.345+0.125i | 23.2 µs | 40.1 µs | 54.3 µs | 100.3 µs | 222.9 µs | 896.7 µs |
| add | 0.7+0.125i, 0.7+0.125i | 109.6 ns | 102.9 ns | 101.6 ns | 107.5 ns | 114.8 ns | 136.6 ns |
| add_long | 17+0.125i, 3 | 307.1 ns | 298.1 ns | 296.0 ns | 334.7 ns | 325.1 ns | 305.1 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 446.7 ns | 484.6 ns | 608.6 ns | 784.3 ns | 1.3 µs | 2.8 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 3.209 ms | 7.034 ms | 11.990 ms | 22.311 ms | 70.782 ms | 319.097 ms |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 4.468 ms | 8.962 ms | 14.995 ms | 25.736 ms | 79.158 ms | 324.797 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 6.212 ms | 8.970 ms | 16.531 ms | 27.230 ms | 88.354 ms | 341.558 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 5.188 ms | 12.968 ms | 15.622 ms | 27.320 ms | 105.357 ms | 427.759 ms |
| arccovercos | 0.5+0.125i | 9.4 µs | 16.8 µs | 24.2 µs | 37.6 µs | 111.9 µs | 347.5 µs |
| arccoversin | 0.5+0.125i | 9.2 µs | 15.2 µs | 22.8 µs | 34.7 µs | 102.8 µs | 352.4 µs |
| archacovercos | 0.5+0.125i | 23.8 µs | 36.8 µs | 57.5 µs | 87.8 µs | 197.4 µs | 513.5 µs |
| archacoversin | 0.5+0.125i | 23.5 µs | 36.9 µs | 56.5 µs | 78.1 µs | 189.2 µs | 514.0 µs |
| archavercos | 0.5+0.125i | 29.0 µs | 43.4 µs | 63.5 µs | 86.5 µs | 197.6 µs | 555.7 µs |
| archaversin | 0.5+0.125i | 29.5 µs | 43.0 µs | 64.7 µs | 88.5 µs | 195.0 µs | 570.1 µs |
| arcvercos | 0.5+0.125i | 13.1 µs | 18.3 µs | 26.6 µs | 39.0 µs | 120.0 µs | 331.5 µs |
| arcversin | 0.5+0.125i | 12.0 µs | 18.7 µs | 24.2 µs | 41.1 µs | 114.1 µs | 360.6 µs |
| arg | 0.7+0.125i | 3.5 µs | 7.7 µs | 11.7 µs | 19.2 µs | 66.0 µs | 200.9 µs |
| asec | 2.345+0.125i | 32.5 µs | 43.1 µs | 65.4 µs | 107.1 µs | 269.6 µs | 974.3 µs |
| asech | 0.7+0.125i | 12.9 µs | 18.1 µs | 30.2 µs | 42.1 µs | 98.7 µs | 328.2 µs |
| asin | 0.7+0.125i | 9.7 µs | 17.7 µs | 27.3 µs | 44.8 µs | 109.9 µs | 389.7 µs |
| asinh | 0.7+0.125i | 12.6 µs | 23.2 µs | 39.0 µs | 53.8 µs | 142.2 µs | 407.6 µs |
| atan | 0.7+0.125i | 9.6 µs | 15.9 µs | 29.7 µs | 40.4 µs | 107.2 µs | 376.5 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 34.0 µs | 46.9 µs | 66.1 µs | 98.3 µs | 206.7 µs | 737.2 µs |
| atanh | 0.7+0.125i | 7.8 µs | 16.2 µs | 20.1 µs | 36.8 µs | 113.3 µs | 327.3 µs |
| bessel_I | 2, 0.7+0.125i | 55.2 µs | 93.7 µs | 159.9 µs | 252.4 µs | 849.1 µs | 3.217 ms |
| bessel_J | 2, 0.7+0.125i | 51.9 µs | 98.4 µs | 161.4 µs | 253.4 µs | 854.4 µs | 3.370 ms |
| bessel_K | 2, 0.7+0.125i | 141.0 µs | 280.9 µs | 419.0 µs | 855.4 µs | 2.662 ms | 10.107 ms |
| bessel_Y | 2, 0.7+0.125i | 160.7 µs | 297.7 µs | 504.8 µs | 855.4 µs | 2.904 ms | 10.172 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 373.9 µs | 687.3 µs | 1.143 ms | 1.710 ms | 6.029 ms | 21.544 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 506.1 µs | 686.9 µs | 1.195 ms | 1.875 ms | 5.401 ms | 17.811 ms |
| binomial | 5+0.125i, 2+0.125i | 52.4 µs | 79.5 µs | 60.3 µs | 67.8 µs | 88.0 µs | 134.8 µs |
| ceil | 0.7+0.125i | 64.0 ns | 57.2 ns | 59.0 ns | 58.5 ns | 58.7 ns | 60.3 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.0 µs | 2.4 µs | 2.8 µs | 2.8 µs | 3.9 µs | 6.9 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.0 µs | 2.2 µs | 2.4 µs | 2.7 µs | 4.2 µs | 6.9 µs |
| circ | 0.7 | 102.5 ns | 118.0 ns | 107.7 ns | 121.6 ns | 112.2 ns | 135.6 ns |
| clausen | 3, 0.7+0.125i | 76.0 µs | 148.0 µs | 300.6 µs | 582.7 µs | 1.967 ms | 8.524 ms |
| clausen2 | 0.7+0.125i | 67.6 µs | 119.9 µs | 191.3 µs | 313.3 µs | 1.493 ms | 6.430 ms |
| clausen2inv | 0.5+0.125i | 323.2 µs | 486.0 µs | 1.036 ms | 1.239 ms | 3.638 ms | 14.191 ms |
| conj | 0.7+0.125i | 54.5 ns | 52.3 ns | 60.4 ns | 68.7 ns | 64.2 ns | 84.6 ns |
| cos | 0.7+0.125i | 5.8 µs | 8.4 µs | 15.1 µs | 20.4 µs | 63.9 µs | 190.6 µs |
| cosec | 0.7+0.125i | 5.9 µs | 11.7 µs | 15.9 µs | 23.7 µs | 67.1 µs | 197.1 µs |
| cosech | 0.7+0.125i | 6.7 µs | 10.2 µs | 15.7 µs | 23.7 µs | 67.6 µs | 190.9 µs |
| cosh | 0.7+0.125i | 4.6 µs | 8.8 µs | 14.0 µs | 19.5 µs | 64.6 µs | 189.9 µs |
| cot | 0.7+0.125i | 7.1 µs | 11.1 µs | 16.9 µs | 31.2 µs | 76.1 µs | 192.2 µs |
| coth | 0.7+0.125i | 6.6 µs | 10.9 µs | 17.8 µs | 26.2 µs | 74.7 µs | 196.4 µs |
| covercos | 0.7+0.125i | 5.8 µs | 10.1 µs | 15.3 µs | 21.8 µs | 64.2 µs | 182.0 µs |
| coversin | 0.7+0.125i | 5.8 µs | 8.9 µs | 15.2 µs | 21.6 µs | 70.6 µs | 167.3 µs |
| cubrt | 0.7+0.125i | 36.4 µs | 49.6 µs | 86.8 µs | 112.0 µs | 407.8 µs | 1.357 ms |
| digamma | 2.345+0.125i | 145.0 µs | 314.8 µs | 721.4 µs | 535.4 µs | 2.066 ms | 7.664 ms |
| digammainv | 1+0.125i | 5.209 ms | 8.235 ms | 9.762 ms | 9.322 ms | 21.566 ms | 54.867 ms |
| dilog | 0.7+0.125i | 52.7 µs | 99.5 µs | 193.0 µs | 264.2 µs | 871.0 µs | 4.550 ms |
| diloginv | 0.5+0.125i | 3.386 ms | 4.111 ms | 5.204 ms | 6.523 ms | 13.346 ms | 45.754 ms |
| div | 0.7+0.125i, 0.7+0.125i | 631.1 ns | 738.8 ns | 894.2 ns | 1.1 µs | 4.9 µs | 14.1 µs † |
| erf | 0.7+0.125i | 37.6 µs | 76.3 µs | 181.6 µs | 292.3 µs | 846.9 µs | 4.606 ms |
| erfc | 0.7+0.125i | 37.4 µs | 84.7 µs | 161.3 µs | 255.8 µs | 856.7 µs | 4.656 ms |
| erfcinv | 0.5+0.125i | 179.9 µs | 458.8 µs | 509.6 µs | 710.8 µs | 2.277 ms | 11.323 ms |
| erfinv | 0.5+0.125i | 217.0 µs | 315.7 µs | 579.2 µs | 707.8 µs | 2.354 ms | 11.408 ms |
| exp | 1.23456789+0.125i | 6.0 µs | 9.4 µs | 15.2 µs | 21.3 µs | 61.5 µs | 147.0 µs |
| exp10 | 0.7+0.125i | 14.8 µs | 26.7 µs | 38.3 µs | 61.1 µs | 148.5 µs | 553.8 µs |
| exp2 | 0.7+0.125i | 17.7 µs | 20.9 µs | 37.9 µs | 66.4 µs | 166.6 µs | 503.0 µs |
| expm1 | 0.7+0.125i | 8.7 µs | 10.8 µs | 16.0 µs | 22.1 µs | 61.0 µs | 147.5 µs |
| factorialinv | 2+0.125i | 2.292 ms | 2.740 ms | 3.872 ms | 6.351 ms | 20.142 ms | 72.895 ms |
| floor | 0.7+0.125i | 57.5 ns | 56.9 ns | 65.6 ns | 59.0 ns | 56.9 ns | 56.6 ns |
| gamma | 2.345+0.125i | 128.7 µs | 217.5 µs | 362.5 µs | 775.4 µs | 2.275 ms | 8.719 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 301.7 µs | 562.6 µs | 1.055 ms | 1.656 ms | 6.293 ms | 25.944 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 287.2 µs | 558.7 µs | 1.046 ms | 1.625 ms | 6.183 ms | 25.512 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 164.7 µs | 309.9 µs | 543.6 µs | 945.2 µs | 3.763 ms | 31.323 ms |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 317.4 µs | 566.6 µs | 960.6 µs | 1.768 ms | 5.941 ms | 26.134 ms |
| gammainv | 9.5+0.125i | 1.754 ms | 2.430 ms | 3.354 ms | 7.000 ms | 19.787 ms | 94.555 ms |
| gammainv_m1 | 2+0.125i | 2.137 ms | 2.693 ms | 3.983 ms | 6.480 ms | 20.505 ms | 87.600 ms |
| hacovercos | 0.7+0.125i | 4.7 µs | 8.6 µs | 15.0 µs | 24.0 µs | 63.2 µs | 211.1 µs |
| hacoversin | 0.7+0.125i | 6.1 µs | 8.4 µs | 15.8 µs | 24.1 µs | 62.9 µs | 220.7 µs |
| harmonic_poly | 2, 0.7+0.125i | 5.1 µs | 5.3 µs | 5.5 µs | 6.2 µs | 8.4 µs | 12.3 µs |
| havercos | 0.7+0.125i | 6.9 µs | 8.7 µs | 15.0 µs | 22.8 µs | 65.4 µs | 176.5 µs |
| haversin | 0.7+0.125i | 5.6 µs | 8.5 µs | 14.0 µs | 22.8 µs | 63.2 µs | 183.2 µs |
| hermite_Hn | 2, 0.7+0.125i | 2.3 µs | 2.1 µs | 2.6 µs | 2.7 µs | 4.0 µs | 6.7 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 48.3 µs | 92.4 µs | 214.3 µs † | 241.9 µs | 886.7 µs | 3.464 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 1.2 µs | 1.4 µs | 1.7 µs | 2.0 µs | 3.3 µs | 6.9 µs |
| imag_part | 0.7+0.125i | 72.0 ns | 81.5 ns | 69.4 ns | 68.4 ns | 64.3 ns | 63.6 ns |
| inv | 0.7+0.125i | 776.6 ns | 1.2 µs | 1.3 µs | 1.7 µs | 3.8 µs | 9.8 µs |
| invE1 | 0.25+0.125i | 575.5 µs | 1.057 ms | 1.889 ms | 3.880 ms | 17.186 ms | 77.537 ms |
| invEi | 1+0.125i | 360.7 µs | 703.5 µs | 1.513 ms | 2.857 ms | 12.898 ms | 58.837 ms |
| invLi | 1+0.125i | 432.8 µs | 914.2 µs | 1.634 ms | 3.610 ms | 15.859 ms | 70.372 ms |
| invsinc | 0.5+0.125i | 3.374 ms | 3.784 ms | 5.393 ms | 10.639 ms | 23.082 ms | 88.879 ms |
| invzetah_a | 1+0.125i, 2 | 18.792 ms | 23.117 ms | 35.665 ms | 33.488 ms | 78.100 ms | 240.586 ms |
| invzetah_s | 1+0.125i, 1.5 | 65.051 ms | 72.913 ms | 88.442 ms | 118.901 ms | 260.086 ms | 930.114 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 192.5 µs | 277.4 µs | 508.9 µs | 733.0 µs | 2.088 ms | 6.924 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 9.6 µs | 9.1 µs | 9.0 µs | 9.3 µs | 11.0 µs | 11.2 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 404.6 µs | 912.0 µs | 1.543 ms | 2.497 ms | 7.797 ms | 27.877 ms |
| lambert_S (unit-circle base) | 0.001 | 13.122 ms | 25.026 ms | 57.084 ms | 79.500 ms | 211.515 ms | 696.390 ms |
| lambert_W0 | 0.7+0.125i | 41.7 µs | 89.5 µs | 110.2 µs | 203.1 µs | 430.7 µs | 1.169 ms |
| lambert_Wm1 | -0.2+0.125i | 50.3 µs | 91.8 µs | 110.3 µs | 209.4 µs | 457.2 µs | 1.203 ms |
| lambert_Wn | 1, 0.7+0.125i | 48.1 µs | 105.4 µs | 120.9 µs | 250.4 µs | 477.6 µs | 1.234 ms |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 2.496 ms | 4.961 ms | 8.964 ms | 15.708 ms | 55.835 ms | 237.930 ms |
| ldexp | 1.23456789+0.125i, 3 | 509.4 ns | 493.5 ns | 501.2 ns | 459.9 ns | 539.9 ns | 638.2 ns |
| legendre_chi | 2, 0.7+0.125i | 299.6 µs | 563.2 µs | 900.1 µs | 1.407 ms | 4.378 ms | 22.686 ms |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 190.8 µs | 1.8 µs | 2.4 µs | 1.7 µs | 2.0 µs | 2.5 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 47.5 µs | 40.0 µs | 47.3 µs | 43.9 µs | 46.1 µs | 45.8 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 124.6 µs | 215.9 µs | 367.5 µs | 477.6 µs | 4.117 ms | 2.0 µs |
| lg | 2.345678+0.125i | 10.8 µs | 14.4 µs | 24.5 µs | 42.5 µs | 122.0 µs | 359.7 µs |
| lgamma | 2.345+0.125i | 139.4 µs | 224.5 µs | 383.3 µs | 658.0 µs | 2.089 ms | 9.114 ms |
| lgammainv | 1+0.125i | 2.622 ms | 3.058 ms | 3.834 ms | 6.029 ms | 19.601 ms | 79.683 ms |
| lgammainv_m1 | 1+0.125i | 2.120 ms | 2.473 ms | 3.516 ms | 6.515 ms | 18.721 ms | 76.150 ms |
| ln | 2.345678+0.125i | 7.5 µs | 13.0 µs | 23.2 µs | 43.6 µs | 113.5 µs | 352.2 µs |
| log | 2.345678+0.125i | 8.2 µs | 14.3 µs | 23.5 µs | 40.0 µs | 116.3 µs | 348.4 µs |
| log10 | 2.345678+0.125i | 10.2 µs | 14.4 µs | 24.7 µs | 41.8 µs | 112.7 µs | 377.1 µs |
| log1p | 0.7+0.125i | 9.6 µs | 17.8 µs | 30.6 µs | 49.7 µs | 117.9 µs | 349.5 µs |
| log2 | 2.345678+0.125i | 8.7 µs | 14.8 µs | 25.1 µs | 43.6 µs | 117.9 µs | 360.7 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 464.2 µs | 726.0 µs | 1.042 ms | 1.805 ms | 6.171 ms | 22.342 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 422.0 µs | 703.8 µs | 1.279 ms | 1.840 ms | 4.968 ms | 16.170 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 251.0 µs | 557.3 µs | 1.015 ms | 1.752 ms | 6.341 ms | 27.771 ms |
| mul | 0.7+0.125i, 0.7+0.125i | 297.8 ns | 399.6 ns | 469.2 ns | 622.6 ns | 1.3 µs | 2.8 µs |
| mul_long | 17+0.125i, 3 | 416.3 ns | 476.3 ns | 424.6 ns | 475.5 ns | 435.7 ns | 426.6 ns |
| mul_pow10 | 1.23456789+0.125i, 3 | 267.6 ns | 265.3 ns | 251.9 ns | 284.2 ns | 300.5 ns | 361.8 ns |
| neg | 0.7+0.125i | 51.2 ns | 57.3 ns | 53.5 ns | 59.4 ns | 64.1 ns | 68.8 ns |
| normal_cdf | 0.7+0.125i | 36.3 µs | 76.1 µs | 174.7 µs | 287.4 µs | 1.083 ms | 4.559 ms |
| normal_logpdf | 0.7+0.125i | 810.6 ns | 946.6 ns | 1.1 µs | 1.2 µs | 2.2 µs | 3.6 µs |
| normal_logpdfinv | -2+0.125i | 1.5 µs | 2.0 µs | 2.4 µs | 3.3 µs | 6.7 µs | 13.9 µs |
| normal_pdf | 0.7+0.125i | 7.2 µs | 12.6 µs | 23.3 µs | 33.6 µs | 91.3 µs | 218.9 µs |
| normal_pdfinv | 0.125+0.125i | 2.7 µs | 3.3 µs | 5.0 µs | 5.1 µs | 8.7 µs | 18.6 µs |
| polygamma | 3, 2.345+0.125i | 162.5 µs | 372.5 µs | 741.9 µs | 835.3 µs | 4.805 ms | 20.976 ms |
| polylog | 2, 0.7+0.125i | 50.5 µs | 97.9 µs | 168.7 µs | 266.7 µs | 999.4 µs | 4.009 ms |
| polylog1 | 0.7+0.125i | 9.0 µs | 15.7 µs | 24.5 µs | 34.2 µs | 123.2 µs | 353.5 µs |
| polylog1inv | 0.5+0.125i | 6.1 µs | 9.5 µs | 14.3 µs | 18.8 µs | 24.1 µs | 53.2 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 20.3 µs | 32.7 µs | 50.6 µs | 93.5 µs | 226.7 µs | 723.2 µs |
| pow10 | 3 | 77.7 ns | 71.6 ns | 78.3 ns | 76.7 ns | 69.0 ns | 71.5 ns |
| pow_int | 1.23456789+0.125i, 3 | 997.4 ns | 1.2 µs | 1.3 µs | 1.7 µs | 4.4 µs | 8.8 µs |
| pow_integer | 1.23456789+0.125i, 3 | 909.0 ns | 1.1 µs | 1.6 µs | 1.9 µs | 3.7 µs | 10.2 µs |
| productlog | 0.7+0.125i | 38.0 µs | 102.0 µs | 108.8 µs | 179.2 µs | 464.6 µs | 1.119 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 2.851 ms | 6.360 ms | 12.208 ms | 19.223 ms | 85.562 ms | 372.978 ms |
| real_part | 0.7+0.125i | 70.6 ns | 64.4 ns | 70.5 ns | 73.8 ns | 73.0 ns | 88.7 ns |
| rect | 0.7 | 100.9 ns | 110.7 ns | 122.5 ns | 118.5 ns | 122.1 ns | 115.3 ns |
| root | 1.2345+0.125i, 3 | 36.9 µs | 56.5 µs | 104.3 µs | 157.0 µs | 445.4 µs | 1.634 ms |
| round | 0.7+0.125i | 57.5 ns | 67.9 ns | 62.0 ns | 66.4 ns | 63.4 ns | 75.2 ns |
| roundn | 1.23456789+0.125i, 3 | 381.4 ns | 500.2 ns | 495.8 ns | 487.2 ns | 698.0 ns | 999.1 ns |
| rounds | 1.23456789+0.125i, 3 | 1.0 µs | 1.1 µs | 1.2 µs | 1.1 µs | 1.4 µs | 1.7 µs |
| sec | 0.7+0.125i | 5.8 µs | 11.5 µs | 16.4 µs | 25.3 µs | 66.9 µs | 193.3 µs |
| sech | 0.7+0.125i | 5.7 µs | 10.7 µs | 16.2 µs | 21.0 µs | 68.4 µs | 189.1 µs |
| sgn | 0.7 | 53.4 ns | 59.1 ns | 66.8 ns | 61.1 ns | 65.9 ns | 60.2 ns |
| sin | 0.567+0.125i | 5.1 µs | 9.3 µs | 14.5 µs | 21.9 µs | 64.2 µs | 186.6 µs |
| sinc | 0.7+0.125i | 8.7 µs | 14.9 µs | 24.1 µs | 35.9 µs | 114.2 µs | 335.8 µs |
| sincos | 0.7+0.125i | 5.5 µs | 9.8 µs | 16.1 µs | 25.2 µs | 78.7 µs | 234.4 µs |
| sinh | 0.7+0.125i | 4.7 µs | 9.8 µs | 15.3 µs | 20.2 µs | 67.0 µs | 231.8 µs |
| sinhcosh | 0.7+0.125i | 5.1 µs | 9.8 µs | 15.7 µs | 22.7 µs | 63.2 µs | 214.6 µs |
| sqr | 0.7+0.125i | 299.9 ns | 337.0 ns | 425.8 ns | 513.0 ns | 912.8 ns | 2.2 µs |
| sqrt | 1.23456789+0.125i | 1.2 µs | 1.7 µs | 2.1 µs | 2.8 µs | 5.2 µs | 13.5 µs |
| step | 0.7 | 96.6 ns | 105.2 ns | 99.6 ns | 104.1 ns | 106.2 ns | 129.1 ns |
| struve_H | 2, 0.7+0.125i | 84.6 µs | 116.2 µs | 201.3 µs | 268.5 µs | 1.016 ms | 3.711 ms |
| struve_L | 2, 0.7+0.125i | 87.9 µs | 126.7 µs | 192.9 µs | 290.2 µs | 968.5 µs | 4.219 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 82.8 ns | 110.0 ns | 90.8 ns | 90.0 ns | 105.1 ns | 112.0 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 425.1 ns | 520.2 ns | 644.0 ns | 855.7 ns | 1.3 µs | 3.1 µs |
| tan | 0.7+0.125i | 6.5 µs | 11.2 µs | 17.9 µs | 28.9 µs | 70.5 µs | 169.6 µs |
| tanh | 0.7+0.125i | 7.8 µs | 13.3 µs | 15.3 µs | 22.9 µs | 68.7 µs | 156.8 µs |
| tetragamma | 2.345+0.125i | 160.9 µs | 405.4 µs | 808.7 µs | 912.6 µs | 3.886 ms | 16.154 ms |
| tetragammainv | -1+0.125i | 6.618 ms | 10.048 ms | 11.180 ms | 13.121 ms | 30.191 ms | 110.126 ms |
| tri | 0.7 | 205.1 ns | 201.9 ns | 220.4 ns | 192.4 ns | 233.5 ns | 269.3 ns |
| trigamma | 2.345+0.125i | 140.6 µs | 313.3 µs | 694.5 µs | 648.7 µs | 2.603 ms | 10.584 ms |
| trigammainv | 1+0.125i | 6.288 ms | 7.559 ms | 10.171 ms | 10.663 ms | 23.502 ms | 74.562 ms |
| vercos | 0.7+0.125i | 5.8 µs | 8.7 µs | 18.2 µs | 20.7 µs | 57.5 µs | 175.2 µs |
| versin | 0.7+0.125i | 5.6 µs | 8.8 µs | 15.7 µs | 20.8 µs | 64.3 µs | 186.5 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 2.605 ms | 7.113 ms | 16.278 ms | 39.479 ms | 170.679 ms | 942.221 ms |
| zatahp (integer order) | -4, 0.75+0.125i | 1.708 ms | 4.240 ms | 8.073 ms | 16.174 ms | 71.711 ms | 464.959 ms |
| zeta | 2.345+0.125i | 297.1 µs | 459.1 µs | 1.033 ms | 1.619 ms | 7.328 ms | 38.204 ms |
| zeta_pair | 2.345+0.125i | 485.4 µs | 726.0 µs | 1.427 ms | 2.267 ms | 9.709 ms | 47.353 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 2.324 ms | 6.648 ms | 14.716 ms | 29.394 ms | 149.363 ms | 940.974 ms |
| zetainv | 2+0.125i | 31.992 ms | 43.169 ms | 63.932 ms | 76.351 ms | 206.132 ms | 904.531 ms |
| zetainvn | 0, 1 | 6.053 ms | 17.023 ms | 36.027 ms | 61.343 ms | 291.606 ms | 1.322 s |
| zetap | 2.345+0.125i | 463.2 µs | 757.2 µs | 1.471 ms | 2.646 ms | 9.097 ms | 48.978 ms |
| zetapinv | -1+0.125i | 92.799 ms | 123.307 ms | 162.535 ms | 186.596 ms | 418.054 ms | 1.342 s |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 16.8 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 39.1 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 66.5 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 25.7 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 11.9 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 39.9 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 36.6 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 29.8 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 29.3 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 169.4 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 151.0 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 219.1 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 257.0 ns |
| factorial | 5000 | 118.5 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 163.0 µs |
| fibonacci | 10000 | 4.1 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.0 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.8 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 60.8 µs |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 289.4 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.5 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 218.8 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 3.3 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 150.2 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 19.9 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 4.548 ms |
| partition | 5000 | 20.807 ms † |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.1 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.0 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 63.8 µs |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.735 ms |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 23.7 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 32.1 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 27.1 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 175.1 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 29.4 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 57.8 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 16.9 ns |

### number / unrestricted fraction

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 25.0 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.1 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.2 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 5.1 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 29.6 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 2.3 µs |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 33.6 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.9 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.9 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 277.1 ns |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 2.9 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.9 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 410 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue tables above retain run 410. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 4.4 µs | 14.2 µs | 0.310× | 410 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 10.3 ns | 27.1 ns | 0.379× | 410 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 1.2 µs | 3.2 µs | 0.360× | 410 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 776.7 ns | 1.4 µs | 0.558× | 410 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 24.0 ns | 30.1 ns | 0.797× | 410 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 46.8 ns | 93.7 ns | 0.499× | 410 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 1.4 µs | 2.9 µs | 0.472× | 410 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 740.0 ns | 1.4 µs | 0.525× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 1.0 µs | 2.5 µs | 0.414× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 1.0 µs | 1.1 µs | 0.880× | 410 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 753.9 ns | 1.4 µs | 0.524× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 1.3 µs | 1.9 µs | 0.674× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 8.2 µs | 9.8 µs | 0.836× | 410 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 22.7 µs | 71.5 µs | 0.318× | 410 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 23.9 ns | 43.5 ns | 0.549× | 410 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 5.5 ns | 29.8 ns | 0.183× | 410 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 472.3 ns | 703.3 ns | 0.672× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 515.3 ns | 1.1 µs | 0.480× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 559.8 ns | 1.3 µs | 0.438× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 456.8 ns | 1.0 µs | 0.437× | 410 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 773.1 ns | 1.5 µs | 0.525× | 410 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 718.9 ns | 1.3 µs | 0.561× | 410 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 285.2 ns | 442.0 ns | 0.645× | 411 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 2.0 µs | 17.8 µs | 0.110× | 410 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 2.7 µs | 12.8 µs | 0.211× | 410 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 25.3 ns | 41.0 ns | 0.618× | 410 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 202.4 ns | 3.4 µs | 0.060× | 410 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 201.1 ns | 4.2 µs | 0.048× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 675.4 ns | 958.7 ns | 0.705× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 801.6 ns | 2.7 µs | 0.298× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 708.9 ns | 1.4 µs | 0.514× | 410 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 194.3 ns | 984.0 ns | 0.197× | 410 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 23.9 ns | 32.5 ns | 0.735× | 410 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 2.9 µs | 8.0 µs | 0.365× | 410 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 144.9 ns | 274.1 ns | 0.529× | 410 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 17.8 ns | 75.4 ns | 0.236× | 410 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 1.0 µs | 2.7 µs | 0.377× | 410 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 1.7 µs | 7.2 µs | 0.231× | 410 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 473.9 ns | 1.2 µs | 0.384× | 410 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 494.7 ns | 1.3 µs | 0.370× | 410 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 1.2 µs | 2.5 µs | 0.472× | 410 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 931.1 ns | 1.2 µs | 0.777× | 410 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 931.9 ns | 1.3 µs | 0.707× | 410 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 27.3 ns | 44.6 ns | 0.613× | 410 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 10.7 ns | 30.8 ns | 0.347× | 410 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 481.0 ns | 4.5 µs † | 0.108× † | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 159.0 ns | 348.9 ns | 0.456× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 179.1 ns | 345.0 ns | 0.519× | 412 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 30.0 ns | 42.8 ns | 0.701× | 410 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 551.1 ns | 980.8 ns | 0.562× | 410 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 551.4 ns | 1.3 µs | 0.424× | 410 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 386.8 ns | 1.0 µs | 0.379× | 410 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 383.1 ns | 1.0 µs | 0.377× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 20.1 ns | 41.2 ns | 0.488× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 21.1 ns | 61.3 ns | 0.345× | 411 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 13.1 ns | 29.6 ns | 0.442× | 410 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 49.6 ns | 77.0 ns | 0.644× | 410 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 562.2 ns | 1.2 µs | 0.482× | 410 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 589.9 ns | 1.3 µs | 0.444× | 410 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 40.6 µs | 83.0 µs | 0.489× | 410 | 7/7 | MPFR 4.2.2; direct |

### qfloat (106 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 106 bits | 2.9 µs | 21.5 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| abs | 0.7 | 106 bits | 3.1 ns | 29.7 ns | 0.104× | 410 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 106 bits | 538.4 ns | 5.6 µs | 0.097× | 410 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 106 bits | 605.1 ns | 2.8 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| add | 0.7, 0.7 | 106 bits | 7.5 ns | 37.8 ns | 0.198× | 410 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 106 bits | 557.4 ns | 5.7 µs | 0.098× | 410 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 106 bits | 616.8 ns | 2.9 µs | 0.211× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 106 bits | 408.2 ns | 3.6 µs | 0.114× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 106 bits | 447.3 ns | 4.9 µs | 0.091× | 410 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 106 bits | 500.9 ns | 2.9 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_J | 2, 0.7 | 106 bits | 1.3 µs | 6.5 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_Y | 2, 0.7 | 106 bits | 13.3 µs | 13.5 µs | 0.987× | 410 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 106 bits | 4.7 µs | 129.5 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cos | 0.7 | 106 bits | 527.6 ns | 1.3 µs | 0.403× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 106 bits | 626.9 ns | 1.5 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosech | 0.7 | 106 bits | 763.6 ns | 1.9 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosh | 0.7 | 106 bits | 723.9 ns | 1.6 µs | 0.449× | 410 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 106 bits | 1.0 µs | 2.3 µs | 0.443× | 410 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 106 bits | 724.8 ns | 1.8 µs | 0.394× | 410 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 106 bits | 1.3 µs | 600.8 ns | 2.116× | 411 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 106 bits | 2.5 µs | 40.9 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| dilog | 0.7 | 106 bits | 6.4 µs | 25.3 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| div | 0.7, 0.7 | 106 bits | 15.8 ns | 66.0 ns | 0.239× | 410 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 106 bits | 1.2 µs | 6.5 µs | 0.185× | 410 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 106 bits | 1.2 µs | 7.7 µs | 0.150× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 106 bits | 640.7 ns | 1.5 µs | 0.423× | 410 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 106 bits | 19.1 ns | 30.6 ns | 0.623× | 410 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 106 bits | 1.5 µs | 15.0 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| hypot | 0.7, 1.2 | 106 bits | 128.1 ns | 276.4 ns | 0.464× | 410 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 106 bits | 493.2 ns | 16.5 µs | 0.030× | 410 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 106 bits | 3.1 µs | 14.9 µs | 0.210× | 410 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 106 bits | 451.4 ns | 3.1 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log | 2.345678 | 106 bits | 458.6 ns | 3.5 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log10 | 2.345678 | 106 bits | 570.1 ns | 14.4 µs | 0.040× | 410 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 106 bits | 7.9 ns | 52.1 ns | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| neg | 0.7 | 106 bits | 2.3 ns | 32.5 ns | 0.070× | 410 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 106 bits | 1.8 µs † | 5.7 µs | 0.315× † | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 106 bits | 47.4 ns | 316.8 ns | 0.150× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 106 bits | 47.0 ns | 1.1 µs † | 0.044× † | 412 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 106 bits | 42.7 ns | 42.3 ns | 1.009× | 410 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 106 bits | 509.7 ns | 1.3 µs | 0.401× | 410 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 106 bits | 734.9 ns | 1.8 µs | 0.399× | 410 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 106 bits | 516.3 ns | 1.4 µs | 0.362× | 410 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 106 bits | 729.2 ns | 1.7 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqr | 0.7 | 106 bits | 6.6 ns | 52.6 ns | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqrt | 1.23456789 | 106 bits | 52.0 ns | 78.7 ns | 0.660× | 411 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 106 bits | 7.9 ns | 32.9 ns | 0.241× | 410 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 106 bits | 902.5 ns | 1.9 µs | 0.475× | 410 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 106 bits | 749.5 ns | 1.6 µs | — | 410 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| zeta | 2.345 | 106 bits | 65.7 µs | 206.9 µs | 0.317× | 410 | 7/7 | MPFR 4.2.2; direct |

### qcomplex (106 bits) compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 106 bits | 1.5 µs | 29.6 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| acosh | 2.345+0.125i | 106 bits | 2.0 µs | 58.6 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| add | 0.7+0.125i, 0.7+0.125i | 106 bits | 18.7 ns | 82.0 ns | 0.228× | 410 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 106 bits | 1.5 µs | 27.5 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| asinh | 0.7+0.125i | 106 bits | 1.4 µs | 24.4 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| atan | 0.7+0.125i | 106 bits | 2.3 µs | 19.7 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| atanh | 0.7+0.125i | 106 bits | 1.2 µs | 19.4 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| conj | 0.7+0.125i | 106 bits | 4.7 ns | 70.3 ns | 0.067× | 410 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 106 bits | 1.6 µs | 13.3 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| cosh | 0.7+0.125i | 106 bits | 1.7 µs | 4.7 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| div | 0.7+0.125i, 0.7+0.125i | 106 bits | 140.7 ns | 5.1 µs | 0.028× | 410 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 106 bits | 1.7 µs | 5.1 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 106 bits | 79.8 ns | 1.1 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| lg | 2.345678+0.125i | 106 bits | 1.1 µs | 11.8 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| ln | 2.345678+0.125i | 106 bits | 1.0 µs | 8.1 µs | 0.124× | 410 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 106 bits | 1.2 µs | 8.5 µs | 0.147× | 410 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 106 bits | 1.1 µs | 14.2 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| mul | 0.7+0.125i, 0.7+0.125i | 106 bits | 58.9 ns | 343.5 ns | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| neg | 0.7+0.125i | 106 bits | 6.7 ns | 67.6 ns | 0.100× | 410 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 106 bits | 4.3 µs † | 29.2 µs | — | 412 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| pow_integer | 1.23456789+0.125i, 3 | 106 bits | 189.9 ns | 1.6 µs | 0.119× | 412 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 106 bits | 1.6 µs | 8.6 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sinh | 0.7+0.125i | 106 bits | 1.8 µs | 4.7 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sqr | 0.7+0.125i | 106 bits | 50.5 ns | 361.6 ns | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sqrt | 1.23456789+0.125i | 106 bits | 486.3 ns | 757.2 ns | 0.642× | 411 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 106 bits | 17.7 ns | 76.8 ns | 0.231× | 410 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 106 bits | 1.8 µs | 21.4 µs | 0.084× | 410 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 106 bits | 2.1 µs | 26.1 µs | — | 410 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 14.0 µs | 42.7 µs | 0.327× | 410 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 30.0 µs | 88.9 µs | 0.338× | 410 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 59.6 µs | 135.4 µs | 0.440× | 410 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 83.6 µs | 171.5 µs | 0.487× | 410 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 442.2 µs | 558.2 µs | 0.792× | 410 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.009 ms | 2.240 ms | 0.897× | 410 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 13.8 ns | 35.3 ns | 0.392× | 410 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 13.8 ns | 32.4 ns | 0.427× | 410 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 15.3 ns | 42.5 ns | 0.360× | 410 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 16.1 ns | 35.0 ns | 0.460× | 410 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 25.6 ns | 47.0 ns | 0.545× | 410 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 33.1 ns | 126.5 ns | 0.261× | 410 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 8.1 µs | 20.3 µs | 0.398× | 410 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 10.3 µs | 25.0 µs | 0.412× | 410 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 15.9 µs | 52.1 µs | 0.306× | 410 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 20.4 µs | 54.8 µs | 0.371× | 410 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 68.8 µs | 109.9 µs | 0.626× | 410 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 227.5 µs | 388.7 µs | 0.585× | 410 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 2.9 µs | 5.3 µs | 0.546× | 410 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 7.2 µs | 12.8 µs | 0.559× | 410 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 11.4 µs | 15.6 µs | 0.733× | 410 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 14.3 µs | 18.7 µs | 0.764× | 410 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 40.7 µs | 41.5 µs | 0.982× | 410 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 124.7 µs | 127.8 µs | 0.976× | 410 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 30.7 ns | 57.5 ns | 0.535× | 410 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 29.1 ns | 60.1 ns | 0.484× | 410 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 31.2 ns | 72.5 ns | 0.431× | 410 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 42.9 ns | 79.8 ns | 0.538× | 410 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 38.7 ns | 99.8 ns | 0.388× | 410 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 51.6 ns | 234.6 ns | 0.220× | 410 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 127.9 ns | 161.4 ns | 0.792× | 410 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 172.2 ns | 188.9 ns | 0.912× | 410 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 279.0 ns | 329.4 ns | 0.847× | 410 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 388.7 ns | 433.3 ns | 0.897× | 410 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 946.6 ns | 1.0 µs | 0.912× | 410 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 1.5 µs | 4.1 µs | 0.361× | 410 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 4.5 µs | 22.9 µs | 0.199× | 410 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 8.7 µs | 30.2 µs | 0.287× | 410 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 11.9 µs | 36.2 µs | 0.328× | 410 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 19.4 µs | 58.2 µs | 0.334× | 410 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 62.1 µs | 128.3 µs | 0.484× | 410 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 219.2 µs | 340.2 µs | 0.644× | 410 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 3.5 µs | 5.7 µs | 0.621× | 410 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 5.8 µs | 9.7 µs | 0.596× | 410 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 8.9 µs | 13.7 µs | 0.649× | 410 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 14.2 µs | 18.6 µs | 0.764× | 410 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 37.1 µs | 46.2 µs | 0.804× | 410 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 130.7 µs | 115.7 µs | 1.129× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 3.2 µs | 13.2 µs | 0.246× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 7.8 µs | 23.0 µs | 0.338× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 11.5 µs | 34.2 µs | 0.335× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 17.8 µs | 50.3 µs | 0.354× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 63.1 µs | 108.7 µs | 0.581× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 191.6 µs | 355.7 µs | 0.539× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 4.7 µs | 15.3 µs | 0.304× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 8.2 µs | 23.7 µs | 0.346× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 11.5 µs | 32.3 µs | 0.356× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 16.3 µs | 48.8 µs | 0.334× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 62.0 µs | 114.1 µs | 0.544× | 410 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 210.5 µs | 312.6 µs | 0.673× | 410 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 3.0 µs | 5.4 µs | 0.550× | 410 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 5.4 µs | 10.7 µs | 0.510× | 410 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 8.4 µs | 13.5 µs | 0.620× | 410 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 14.3 µs | 20.3 µs | 0.702× | 410 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 34.6 µs | 44.2 µs | 0.782× | 410 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 129.3 µs | 131.8 µs | 0.981× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 4.6 µs | 7.7 µs | 0.599× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 10.9 µs | 15.4 µs | 0.707× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 23.3 µs | 29.8 µs | 0.783× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 37.6 µs | 48.2 µs | 0.781× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 156.2 µs | 191.7 µs | 0.814× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 902.0 µs | 888.9 µs | 1.015× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 24.5 µs | 30.9 µs | 0.792× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 49.3 µs | 65.7 µs | 0.750× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 95.3 µs | 137.0 µs | 0.696× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 128.4 µs | 199.0 µs | 0.645× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 533.2 µs | 959.2 µs | 0.556× | 410 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 2.040 ms | 3.387 ms | 0.602× | 410 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 89.8 µs | 124.9 µs | 0.720× | 410 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 215.5 µs | 262.7 µs | 0.820× | 410 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 333.3 µs | 545.8 µs | 0.611× | 410 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 595.7 µs | 889.5 µs | 0.670× | 410 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 2.034 ms | 3.431 ms | 0.593× | 410 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 11.581 ms | 15.454 ms | 0.749× | 410 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 23.6 ns | 51.8 ns | 0.455× | 410 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 23.6 ns | 53.2 ns | 0.444× | 410 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 25.8 ns | 48.0 ns | 0.537× | 410 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 23.8 ns | 49.9 ns | 0.477× | 410 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 27.8 ns | 61.1 ns | 0.455× | 410 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 25.6 ns | 150.8 ns | 0.170× | 410 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 14.4 ns | 34.7 ns | 0.414× | 410 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 16.0 ns | 32.3 ns | 0.497× | 410 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 16.3 ns | 35.9 ns | 0.454× | 410 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 20.8 ns | 34.9 ns | 0.596× | 410 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 21.6 ns | 46.5 ns | 0.465× | 410 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 37.6 ns | 140.0 ns | 0.268× | 410 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 2.0 µs | 2.4 µs | 0.822× | 410 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 4.5 µs | 5.3 µs | 0.847× | 410 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 7.0 µs | 8.7 µs | 0.809× | 410 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 11.1 µs | 12.4 µs | 0.896× | 410 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 37.9 µs | 41.7 µs | 0.908× | 410 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 125.4 µs | 172.4 µs | 0.727× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 2.4 µs | 3.6 µs | 0.668× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 4.9 µs | 6.3 µs | 0.772× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 8.7 µs | 10.9 µs | 0.794× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 13.4 µs | 16.6 µs | 0.810× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 39.4 µs | 47.5 µs | 0.829× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 134.8 µs | 181.1 µs | 0.744× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.7 µs | 3.1 µs | 0.866× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 4.9 µs | 6.5 µs | 0.758× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 8.7 µs | 11.8 µs | 0.738× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 13.0 µs | 18.2 µs | 0.714× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 38.7 µs | 52.6 µs | 0.736× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 132.2 µs | 205.9 µs | 0.642× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 1.8 µs | 2.6 µs | 0.704× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 3.6 µs | 6.8 µs | 0.534× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 6.6 µs | 11.6 µs | 0.565× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 11.7 µs | 16.1 µs | 0.724× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 40.6 µs | 53.2 µs | 0.764× | 410 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 127.2 µs | 210.0 µs | 0.606× | 410 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 2.6 µs | 4.1 µs | 0.646× | 410 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 6.3 µs | 6.3 µs | 0.988× | 410 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 8.6 µs | 10.4 µs | 0.827× | 410 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 13.1 µs | 17.9 µs | 0.729× | 410 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 40.2 µs | 47.0 µs | 0.855× | 410 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 133.0 µs | 209.8 µs | 0.634× | 410 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 2.5 µs | 3.5 µs | 0.727× | 410 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 5.5 µs | 7.4 µs | 0.746× | 410 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 9.6 µs | 12.8 µs | 0.750× | 410 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 12.9 µs | 17.2 µs | 0.749× | 410 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 38.5 µs | 49.5 µs | 0.778× | 410 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 133.2 µs | 196.5 µs | 0.678× | 410 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 746.8 ns | 1.0 µs | 0.747× | 411 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 920.3 ns | 1.2 µs | 0.789× | 411 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 1.4 µs | 1.6 µs | 0.889× | 411 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.7 µs | 2.7 µs | 0.635× | 411 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 3.3 µs | 4.2 µs | 0.794× | 411 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 8.1 µs | 9.1 µs | 0.894× | 411 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 27.4 µs | 110.1 µs | 0.249× | 410 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 78.2 µs | 321.3 µs | 0.243× | 410 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 125.8 µs | 661.3 µs | 0.190× | 410 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 224.2 µs | 1.078 ms | 0.208× | 410 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 691.4 µs | 3.820 ms | 0.181× | 410 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 2.999 ms | 21.342 ms | 0.141× | 410 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 26.2 µs | 113.5 µs | 0.231× | 410 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 51.5 µs | 251.1 µs | 0.205× | 410 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 90.3 µs | 510.4 µs | 0.177× | 410 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 166.9 µs | 938.5 µs | 0.178× | 410 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 532.9 µs | 3.878 ms | 0.137× | 410 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 2.487 ms | 20.418 ms | 0.122× | 410 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 48.0 ns | 326.4 ns | 0.147× | 410 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 52.5 ns | 553.1 ns | 0.095× | 410 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 58.9 ns | 743.1 ns | 0.079× | 410 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 50.3 ns | 1.2 µs | 0.043× | 410 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 54.0 ns | 3.9 µs | 0.014× | 410 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 57.5 ns | 12.3 µs | 0.005× | 410 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 11.2 µs | 17.4 µs | 0.640× | 410 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 21.8 µs | 41.6 µs | 0.524× | 410 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 41.0 µs | 71.5 µs | 0.574× | 410 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 75.2 µs | 122.5 µs | 0.614× | 410 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 328.4 µs | 535.5 µs | 0.613× | 410 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 1.591 ms | 2.430 ms | 0.655× | 410 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 10.3 µs | 17.6 µs | 0.585× | 410 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 21.3 µs | 45.9 µs | 0.464× | 410 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 41.3 µs | 73.2 µs | 0.564× | 410 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 81.8 µs | 134.6 µs | 0.608× | 410 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 283.5 µs | 539.9 µs | 0.525× | 410 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.499 ms | 2.317 ms | 0.647× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.4 µs | 2.6 µs | 0.935× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 5.0 µs | 5.9 µs | 0.846× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 7.3 µs | 11.3 µs | 0.645× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 12.0 µs | 14.9 µs | 0.802× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 42.6 µs | 60.1 µs | 0.710× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 98.1 µs | 210.1 µs | 0.467× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 2.6 µs | 9.0 µs | 0.286× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 5.5 µs | 15.2 µs | 0.361× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 8.9 µs | 23.2 µs | 0.385× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 12.0 µs | 32.5 µs | 0.368× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 34.1 µs | 145.7 µs | 0.234× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 108.8 µs | 344.9 µs | 0.315× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 2.4 µs | 3.5 µs | 0.684× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 5.6 µs | 7.0 µs | 0.805× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 8.2 µs | 13.1 µs | 0.630× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 16.2 µs | 17.0 µs | 0.956× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 38.5 µs | 55.6 µs | 0.693× | 410 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 106.1 µs | 211.5 µs | 0.502× | 410 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 1.7 µs | 2.8 µs | 0.627× | 410 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 5.4 µs | 5.5 µs | 0.980× | 410 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 7.7 µs | 11.2 µs | 0.688× | 410 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 14.0 µs | 13.4 µs | 1.046× | 410 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 44.0 µs | 49.9 µs | 0.881× | 410 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 139.5 µs | 197.8 µs | 0.705× | 410 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 27.3 ns | 30.6 ns | 0.892× | 410 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 23.4 ns | 38.0 ns | 0.616× | 410 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 21.4 ns | 39.9 ns | 0.537× | 410 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 26.9 ns | 35.7 ns | 0.753× | 410 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 24.1 ns | 49.0 ns | 0.491× | 410 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 24.1 ns | 129.4 ns | 0.186× | 410 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 29.1 µs | 35.2 µs | 0.825× | 410 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 71.6 µs | 103.9 µs | 0.689× | 410 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 133.2 µs | 158.1 µs | 0.843× | 410 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 187.1 µs | 260.3 µs | 0.719× | 410 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 787.5 µs | 1.003 ms | 0.785× | 410 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.305 ms | 4.901 ms | 0.674× | 410 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 296.3 ns | 576.3 ns | 0.514× | 410 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 529.9 ns | 857.2 ns | 0.618× | 410 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 791.6 ns | 1.1 µs | 0.693× | 410 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.0 µs | 1.4 µs | 0.711× | 410 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.4 µs | 3.7 µs | 0.646× | 410 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 7.2 µs | 9.6 µs | 0.753× | 410 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 130.1 ns | 186.1 ns | 0.699× | 410 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 233.2 ns | 260.2 ns | 0.896× | 410 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 345.8 ns | 364.1 ns | 0.950× | 410 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 452.4 ns | 470.5 ns | 0.961× | 410 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 1.3 µs | 1.3 µs | 1.017× | 410 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 5.4 µs | 5.1 µs | 1.055× | 410 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 2.6 µs | 10.9 µs | 0.236× | 410 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 4.3 µs | 16.6 µs | 0.258× | 410 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 6.6 µs | 25.0 µs | 0.264× | 410 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 10.5 µs | 36.6 µs | 0.286× | 410 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 28.7 µs | 83.5 µs | 0.344× | 410 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 117.5 µs | 242.1 µs | 0.485× | 410 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 27.6 µs | 42.9 µs | 0.643× | 410 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 73.0 µs | 84.2 µs | 0.867× | 410 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 137.0 µs | 167.2 µs | 0.820× | 410 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 196.9 µs | 295.6 µs | 0.666× | 410 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 697.9 µs | 1.079 ms | 0.647× | 410 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 4.279 ms | 5.212 ms | 0.821× | 410 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 2.8 µs | 4.6 µs | 0.616× | 410 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 3.6 µs | 9.3 µs | 0.391× | 410 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 7.3 µs | 11.1 µs | 0.663× | 410 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 11.1 µs | 16.7 µs | 0.663× | 410 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 27.4 µs | 44.2 µs | 0.619× | 410 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 122.5 µs | 112.0 µs | 1.093× | 410 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 2.4 µs | 4.8 µs | 0.500× | 410 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 4.1 µs | 8.0 µs | 0.514× | 410 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 6.0 µs | 10.2 µs | 0.589× | 410 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 10.1 µs | 18.5 µs | 0.549× | 410 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 25.2 µs | 40.5 µs | 0.623× | 410 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 123.9 µs | 122.5 µs | 1.011× | 410 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 2.5 µs | 11.1 µs | 0.227× | 410 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 3.8 µs | 17.7 µs | 0.213× | 410 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 5.5 µs | 25.0 µs | 0.222× | 410 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 11.4 µs | 33.2 µs | 0.342× | 410 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 32.8 µs | 85.2 µs | 0.385× | 410 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 128.6 µs | 240.9 µs | 0.534× | 410 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 2.8 µs | 5.2 µs | 0.536× | 410 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 5.1 µs | 8.2 µs | 0.618× | 410 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 7.9 µs | 12.2 µs | 0.652× | 410 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 12.3 µs | 16.6 µs | 0.745× | 410 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 35.0 µs | 46.8 µs | 0.749× | 410 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 121.2 µs | 124.7 µs | 0.972× | 410 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 2.7 µs | 5.0 µs | 0.530× | 410 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 3.8 µs | 10.2 µs | 0.379× | 410 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 6.4 µs | 14.0 µs | 0.458× | 410 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 10.2 µs | 19.1 µs | 0.534× | 410 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 31.5 µs | 42.6 µs | 0.739× | 410 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 121.1 µs | 140.5 µs | 0.862× | 410 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 69.5 ns | 79.7 ns | 0.872× | 410 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 125.7 ns | 130.5 ns | 0.964× | 410 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 150.2 ns | 246.0 ns | 0.610× | 410 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 207.5 ns | 324.5 ns | 0.639× | 410 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 709.1 ns | 936.7 ns | 0.757× | 410 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 1.8 µs | 2.9 µs | 0.614× | 410 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 17.0 ns | 32.6 ns | 0.521× | 410 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 13.9 ns | 31.8 ns | 0.438× | 410 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 14.9 ns | 34.1 ns | 0.437× | 410 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 16.8 ns | 35.1 ns | 0.479× | 410 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 20.8 ns | 45.9 ns | 0.453× | 410 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 41.2 ns | 147.2 ns | 0.280× | 410 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 1.4 µs † | 17.7 µs † | 0.077× † | 412 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 2.8 µs | 31.0 µs † | 0.090× † | 412 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 3.8 µs | 26.9 µs | 0.140× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 5.3 µs | 38.8 µs | 0.137× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 16.5 µs | 104.9 µs | 0.157× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 42.8 µs | 318.4 µs | 0.134× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 228.0 ns | 553.9 ns | 0.412× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 641.4 ns | 726.7 ns | 0.883× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 476.9 ns | 775.8 ns | 0.615× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 779.1 ns | 890.4 ns | 0.875× | 418 | 21/21 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 2.6 µs † | 5.4 µs † | 0.479× † | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 4.5 µs | 10.6 µs | 0.425× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 203.1 ns | 336.6 ns | 0.603× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 429.5 ns | 664.6 ns | 0.646× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 566.8 ns | 744.8 ns | 0.761× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 855.0 ns | 1.1 µs | 0.769× | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 1.9 µs | 5.0 µs † | 0.386× † | 412 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 7.9 µs | 9.6 µs | 0.830× | 412 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 28.2 ns | 49.3 ns | 0.571× | 410 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 26.1 ns | 44.6 ns | 0.586× | 410 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 27.1 ns | 53.6 ns | 0.506× | 410 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 27.1 ns | 50.5 ns | 0.538× | 410 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 30.6 ns | 55.2 ns | 0.555× | 410 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 33.7 ns | 161.8 ns | 0.208× | 410 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 2.2 µs | 3.3 µs | 0.645× | 410 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 3.9 µs | 5.0 µs | 0.775× | 410 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 7.1 µs | 10.2 µs | 0.694× | 410 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 12.8 µs | 15.6 µs | 0.824× | 410 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 37.2 µs | 45.6 µs | 0.816× | 410 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 140.1 µs | 197.9 µs | 0.708× | 410 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 2.3 µs | 3.7 µs | 0.607× | 410 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 4.4 µs | 6.9 µs | 0.646× | 410 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 7.6 µs | 12.4 µs | 0.611× | 410 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 16.0 µs | 20.1 µs | 0.798× | 410 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 37.1 µs | 53.3 µs | 0.697× | 410 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 139.7 µs | 214.4 µs | 0.652× | 410 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 1.8 µs | 2.8 µs | 0.649× | 410 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 4.6 µs | 6.3 µs | 0.722× | 410 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 8.3 µs | 9.7 µs | 0.857× | 410 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 11.8 µs | 15.0 µs | 0.787× | 410 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 40.1 µs | 46.5 µs | 0.863× | 410 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 149.6 µs | 195.9 µs | 0.764× | 410 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 1.9 µs | 2.8 µs | 0.673× | 410 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 11.7 µs † | 13.7 µs † | 0.854× † | 410 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 8.4 µs | 11.3 µs | 0.742× | 410 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 13.4 µs | 15.5 µs | 0.864× | 410 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 35.7 µs | 64.0 µs | 0.557× | 410 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 178.5 µs | 205.6 µs | 0.868× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 60.7 ns | 72.2 ns | 0.840× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 102.6 ns | 129.2 ns | 0.794× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 153.9 ns | 191.7 ns | 0.803× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 217.6 ns | 275.1 ns | 0.791× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 611.5 ns | 596.4 ns | 1.025× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.8 µs | 2.4 µs | 0.746× | 410 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 198.3 ns | 328.6 ns | 0.603× | 411 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 443.2 ns | 539.5 ns | 0.822× | 411 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 835.8 ns | 899.5 ns | 0.929× | 411 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 580.2 ns | 885.0 ns | 0.656× | 411 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 1.3 µs | 1.3 µs | 0.965× | 416 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 3.0 µs | 3.4 µs | 0.874× | 411 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 26.4 ns | 45.8 ns | 0.575× | 410 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 22.9 ns | 47.9 ns | 0.478× | 410 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 26.3 ns | 48.5 ns | 0.542× | 410 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 28.1 ns | 55.8 ns | 0.504× | 410 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 34.1 ns | 90.8 ns | 0.375× | 410 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 43.6 ns | 218.8 ns | 0.199× | 410 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 119.3 ns | 147.6 ns | 0.808× | 410 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 208.4 ns | 249.9 ns | 0.834× | 410 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 281.9 ns | 330.9 ns | 0.852× | 410 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 394.3 ns | 458.2 ns | 0.860× | 410 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 827.1 ns | 1.1 µs | 0.722× | 410 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 1.8 µs | 3.6 µs | 0.487× | 410 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 2.7 µs | 4.0 µs | 0.693× | 410 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 5.0 µs | 8.4 µs | 0.603× | 410 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 8.2 µs | 11.2 µs | 0.739× | 410 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 13.0 µs | 17.4 µs | 0.750× | 410 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 44.8 µs | 53.2 µs | 0.842× | 410 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 133.9 µs | 187.4 µs | 0.715× | 410 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 2.8 µs | 3.2 µs | 0.867× | 410 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 4.8 µs | 6.2 µs | 0.780× | 410 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 8.0 µs | 11.1 µs | 0.718× | 410 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 12.1 µs | 14.6 µs | 0.826× | 410 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 43.7 µs | 55.3 µs | 0.791× | 410 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 139.1 µs | 204.9 µs | 0.679× | 410 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 178.6 µs | 874.7 µs | 0.204× | 410 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 238.1 µs | 3.863 ms | 0.062× | 410 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 460.5 µs | 9.984 ms | 0.046× | 410 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 742.7 µs | 20.331 ms | 0.037× | 410 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 3.597 ms | 122.422 ms | 0.029× | 410 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 17.387 ms | 861.180 ms | 0.020× | 410 | 7/7 | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 12.0 µs | 64.5 µs | 0.186× | 410 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 21.6 µs | 85.4 µs | 0.253× | 410 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 27.5 µs | 125.8 µs | 0.218× | 410 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 47.1 µs | 90.1 µs | 0.523× | 410 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 127.4 µs | 176.5 µs | 0.722× | 410 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 368.4 µs | 505.9 µs | 0.728× | 410 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 12.4 µs | 48.8 µs | 0.253× | 410 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 18.3 µs | 76.2 µs | 0.240× | 410 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 30.9 µs | 98.2 µs | 0.315× | 410 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 46.3 µs | 70.2 µs | 0.659× | 410 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 115.0 µs | 302.8 µs | 0.380× | 410 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 460.4 µs | 420.4 µs | 1.095× | 410 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 109.6 ns | 134.3 ns | 0.816× | 410 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 102.9 ns | 137.5 ns | 0.748× | 410 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 101.6 ns | 138.4 ns | 0.734× | 410 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 107.5 ns | 176.5 ns | 0.609× | 410 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 114.8 ns | 320.0 ns | 0.359× | 410 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 136.6 ns | 605.1 ns | 0.226× | 410 | 7/7 | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 446.7 ns | 554.4 ns | 0.806× | 410 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 484.6 ns | 788.2 ns | 0.615× | 410 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 608.6 ns | 1.3 µs | 0.467× | 410 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 784.3 ns | 2.0 µs | 0.383× | 410 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.3 µs | 2.9 µs | 0.462× | 410 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.8 µs | 6.1 µs | 0.460× | 410 | 7/7 | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 9.7 µs | 56.1 µs | 0.173× | 410 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 17.7 µs | 86.9 µs | 0.204× | 410 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 27.3 µs | 113.7 µs | 0.240× | 410 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 44.8 µs | 180.5 µs | 0.248× | 410 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 109.9 µs | 346.8 µs | 0.317× | 410 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 389.7 µs | 543.4 µs | 0.717× | 410 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 12.6 µs | 57.2 µs | 0.221× | 410 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 23.2 µs | 79.1 µs | 0.294× | 410 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 39.0 µs | 144.3 µs | 0.270× | 410 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 53.8 µs | 151.5 µs | 0.355× | 410 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 142.2 µs | 421.6 µs | 0.337× | 410 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 407.6 µs | 987.1 µs | 0.413× | 410 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 9.6 µs | 51.4 µs | 0.188× | 410 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 15.9 µs | 71.8 µs | 0.222× | 410 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 29.7 µs | 99.4 µs | 0.298× | 410 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 40.4 µs | 152.0 µs | 0.266× | 410 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 107.2 µs | 282.4 µs | 0.380× | 410 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 376.5 µs | 965.6 µs | 0.390× | 410 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 7.8 µs | 45.4 µs | 0.173× | 410 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 16.2 µs | 74.0 µs | 0.218× | 410 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 20.1 µs | 98.0 µs | 0.205× | 410 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 36.8 µs | 155.1 µs | 0.237× | 410 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 113.3 µs | 329.3 µs | 0.344× | 410 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 327.3 µs | 889.1 µs | 0.368× | 410 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 54.5 ns | 70.2 ns | 0.776× | 410 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 52.3 ns | 84.6 ns | 0.619× | 410 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 60.4 ns | 84.5 ns | 0.714× | 410 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 68.7 ns | 119.3 ns | 0.576× | 410 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 64.2 ns | 187.9 ns | 0.342× | 410 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 84.6 ns | 363.1 ns | 0.233× | 410 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 5.8 µs | 16.0 µs | 0.364× | 410 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 8.4 µs | 14.6 µs | 0.574× | 410 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 15.1 µs | 22.7 µs | 0.663× | 410 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 20.4 µs | 39.7 µs | 0.515× | 410 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 63.9 µs | 116.1 µs | 0.551× | 410 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 190.6 µs | 401.2 µs | 0.475× | 410 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 4.6 µs | 7.5 µs | 0.616× | 410 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 8.8 µs | 15.1 µs | 0.588× | 410 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 14.0 µs | 22.3 µs | 0.628× | 410 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 19.5 µs | 80.4 µs | 0.242× | 410 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 64.6 µs | 95.4 µs | 0.677× | 410 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 189.9 µs | 304.0 µs | 0.625× | 410 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 631.1 ns | 7.4 µs | 0.085× | 410 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 738.8 ns | 9.0 µs | 0.082× | 410 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 894.2 ns | 14.6 µs | 0.061× | 410 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.1 µs | 18.7 µs | 0.059× | 410 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 4.9 µs | 45.6 µs | 0.107× | 410 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 14.1 µs † | 122.9 µs | 0.115× † | 410 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 6.0 µs | 8.7 µs | 0.691× | 410 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 9.4 µs | 19.4 µs | 0.485× | 410 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 15.2 µs | 35.3 µs | 0.430× | 410 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 21.3 µs | 58.3 µs | 0.365× | 410 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 61.5 µs | 163.0 µs | 0.378× | 410 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 147.0 µs | 655.3 µs | 0.224× | 410 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 776.6 ns | 1.9 µs | 0.402× | 410 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 1.2 µs | 2.2 µs | 0.540× | 410 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 1.3 µs | 2.6 µs | 0.484× | 410 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 1.7 µs | 3.0 µs | 0.576× | 410 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 2048 bits | 3.8 µs | 5.3 µs | 0.719× | 410 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 4096 bits | 9.8 µs | 13.2 µs | 0.741× | 410 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 10.8 µs | 27.3 µs | 0.397× | 410 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 14.4 µs | 43.5 µs | 0.331× | 410 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 24.5 µs | 62.3 µs | 0.394× | 410 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 42.5 µs | 87.0 µs | 0.488× | 410 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 122.0 µs | 230.7 µs | 0.529× | 410 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 359.7 µs | 584.3 µs | 0.616× | 410 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 7.5 µs | 16.1 µs | 0.465× | 410 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 13.0 µs | 31.8 µs | 0.410× | 410 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 23.2 µs | 40.8 µs | 0.568× | 410 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 43.6 µs | 62.0 µs | 0.702× | 410 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 113.5 µs | 160.2 µs | 0.708× | 410 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 352.2 µs | 421.9 µs | 0.835× | 410 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 8.2 µs | 17.9 µs | 0.461× | 410 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 14.3 µs | 32.0 µs | 0.447× | 410 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 23.5 µs | 42.8 µs | 0.548× | 410 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 40.0 µs | 63.2 µs | 0.633× | 410 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 116.3 µs | 159.2 µs | 0.731× | 410 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 348.4 µs | 452.0 µs | 0.771× | 410 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 10.2 µs | 27.5 µs | 0.372× | 410 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 14.4 µs | 50.4 µs | 0.286× | 410 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 24.7 µs | 59.0 µs | 0.418× | 410 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 41.8 µs | 80.5 µs | 0.519× | 410 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 112.7 µs | 199.9 µs | 0.564× | 410 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 377.1 µs | 570.5 µs | 0.661× | 410 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 297.8 ns | 381.9 ns | 0.780× | 410 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 399.6 ns | 727.5 ns | 0.549× | 410 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 469.2 ns | 1.1 µs | 0.413× | 410 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 622.6 ns | 2.0 µs | 0.318× | 410 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.3 µs | 3.0 µs | 0.418× | 410 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.8 µs | 5.9 µs | 0.468× | 410 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 51.2 ns | 74.9 ns | 0.684× | 410 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 57.3 ns | 79.7 ns | 0.720× | 410 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 53.5 ns | 76.3 ns | 0.701× | 410 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 59.4 ns | 100.0 ns | 0.594× | 410 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 64.1 ns | 186.1 ns | 0.344× | 410 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 68.8 ns | 397.3 ns | 0.173× | 410 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 28.1 µs | 52.9 µs † | 0.530× † | 412 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 37.6 µs | 80.1 µs | 0.469× | 412 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 62.9 µs | 122.8 µs | 0.512× | 412 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 76.6 µs | 136.4 µs | 0.562× | 412 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 201.0 µs | 419.8 µs | 0.479× | 412 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 767.8 µs | 1.675 ms | 0.458× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 1.4 µs | 1.4 µs | 0.943× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 1.3 µs | 2.2 µs | 0.572× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 1.8 µs | 2.6 µs | 0.689× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 2.4 µs | 3.5 µs | 0.681× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 4.6 µs | 7.2 µs | 0.641× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 11.3 µs | 21.4 µs | 0.530× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 1.1 µs | 1.5 µs | 0.719× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 1.3 µs | 2.3 µs | 0.584× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 1.3 µs | 3.3 µs | 0.405× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 1.8 µs | 3.1 µs | 0.581× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 4.5 µs | 8.4 µs | 0.544× | 412 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 10.8 µs | 22.0 µs | 0.489× | 412 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 5.1 µs | 17.5 µs | 0.294× | 410 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 9.3 µs | 15.0 µs | 0.623× | 410 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 14.5 µs | 23.9 µs | 0.605× | 410 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 21.9 µs | 35.5 µs | 0.615× | 410 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 64.2 µs | 117.3 µs | 0.547× | 410 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 186.6 µs | 379.2 µs | 0.492× | 410 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 4.7 µs | 7.8 µs | 0.610× | 410 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 9.8 µs | 13.9 µs | 0.701× | 410 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 15.3 µs | 21.4 µs | 0.715× | 410 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 20.2 µs | 80.8 µs | 0.250× | 410 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 67.0 µs | 87.3 µs | 0.768× | 410 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 231.8 µs | 350.2 µs | 0.662× | 410 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 299.9 ns | 597.6 ns | 0.502× | 410 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 337.0 ns | 785.0 ns | 0.429× | 410 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 425.8 ns | 1.1 µs | 0.403× | 410 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 513.0 ns | 1.0 µs | 0.494× | 410 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 912.8 ns | 1.8 µs | 0.503× | 410 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 2.2 µs | 4.1 µs | 0.532× | 410 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.2 µs | 1.4 µs | 0.879× | 411 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 2.0 µs | 1.8 µs | 1.109× | 411 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 2.2 µs | 2.5 µs | 0.890× | 411 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 2.5 µs | 3.5 µs | 0.717× | 411 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 5.7 µs | 6.8 µs | 0.844× | 411 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 15.8 µs | 17.8 µs | 0.886× | 417 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 82.8 ns | 89.3 ns | 0.927× | 410 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 110.0 ns | 122.6 ns | 0.897× | 410 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 90.8 ns | 105.5 ns | 0.861× | 410 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 90.0 ns | 123.4 ns | 0.729× | 410 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 105.1 ns | 223.5 ns | 0.470× | 410 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 112.0 ns | 508.8 ns | 0.220× | 410 | 7/7 | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 425.1 ns | 628.1 ns | 0.677× | 410 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 520.2 ns | 861.1 ns | 0.604× | 410 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 644.0 ns | 1.2 µs | 0.524× | 410 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 855.7 ns | 1.9 µs | 0.449× | 410 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.3 µs | 3.1 µs | 0.420× | 410 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.1 µs | 6.2 µs | 0.502× | 410 | 7/7 | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 6.5 µs | 12.3 µs | 0.533× | 410 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 11.2 µs | 22.9 µs | 0.490× | 410 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 17.9 µs | 26.2 µs | 0.682× | 410 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 28.9 µs | 48.2 µs | 0.600× | 410 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 70.5 µs | 121.9 µs | 0.578× | 410 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 169.6 µs | 348.9 µs | 0.486× | 410 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 7.8 µs | 35.4 µs | 0.219× | 410 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 13.3 µs | 20.1 µs | 0.660× | 410 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 15.3 µs | 74.3 µs | 0.205× | 410 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 22.9 µs | 37.5 µs | 0.612× | 410 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 68.7 µs | 100.2 µs | 0.686× | 410 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 156.8 µs | 315.1 µs | 0.497× | 410 | 7/7 | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 16.8 ns | 35.7 ns | 0.470× | 410 | 7/7 | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 39.1 ns | 54.6 ns | 0.716× | 410 | 7/7 | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 66.5 ns | 66.6 ns | 0.997× | 410 | 7/7 | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 25.7 ns | 35.4 ns | 0.726× | 410 | 7/7 | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 39.9 ns | 61.7 ns | 0.646× | 410 | 7/7 | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 36.6 ns | 37.6 ns | 0.974× | 410 | 7/7 | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 29.8 ns | 47.0 ns | 0.634× | 410 | 7/7 | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 169.4 ns | 200.1 ns | 0.847× | 410 | 7/7 | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 151.0 ns | 178.0 ns | 0.849× | 410 | 7/7 | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 219.1 ns | 259.1 ns | 0.845× | 410 | 7/7 | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 257.0 ns | 259.3 ns | 0.991× | 410 | 7/7 | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 118.5 µs | 125.4 µs | 0.944× | 410 | 7/7 | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 4.1 µs | 5.3 µs | 0.768× | 410 | 7/7 | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.0 µs | 2.8 µs | 0.732× | 410 | 7/7 | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.8 µs | 3.4 µs | 0.820× | 410 | 7/7 | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 60.8 µs | 477.5 µs | 0.127× | 410 | 7/7 | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.5 µs | 3.2 µs | 0.768× | 410 | 7/7 | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 218.8 ns | 234.3 ns | 0.934× | 410 | 7/7 | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 150.2 ns | 192.3 ns | 0.781× | 410 | 7/7 | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 19.9 ns | 39.8 ns | 0.499× | 410 | 7/7 | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 4.548 ms | 4.199 ms | 1.083× | 410 | 7/7 | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.3 µs | 3.3 µs | 0.695× | 412 | 7/7 | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.3 µs | 4.6 µs † | 0.505× † | 412 | 7/7 | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 63.8 µs | 129.2 µs | 0.494× | 410 | 7/7 | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 32.1 ns | 47.1 ns | 0.682× | 410 | 7/7 | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 27.1 ns | 50.6 ns | 0.535× | 410 | 7/7 | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 175.1 ns | 240.3 ns | 0.729× | 410 | 7/7 | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 29.4 ns | 54.8 ns | 0.536× | 410 | 7/7 | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 57.8 ns | 69.1 ns | 0.836× | 410 | 7/7 | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 25.0 ns | 98.7 ns | 0.253× | 410 | 7/7 | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.1 µs | 4.5 µs | 0.680× | 410 | 7/7 | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.2 µs | 5.3 µs | 0.609× | 410 | 7/7 | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 5.1 µs | 5.7 µs | 0.882× | 410 | 7/7 | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 29.6 ns | 99.0 ns | 0.299× | 410 | 7/7 | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.3 µs | 2.7 µs | 0.825× | 410 | 7/7 | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 33.6 ns | 164.2 ns | 0.205× | 410 | 7/7 | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 3.7 µs | 5.0 µs | 0.748× | 412 | 7/7 | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 3.7 µs | 7.0 µs † | 0.520× † | 412 | 7/7 | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 277.1 ns | 399.6 ns | 0.693× | 410 | 7/7 | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.9 µs | 4.2 µs | 0.682× | 410 | 7/7 | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.9 µs | 4.5 µs | 0.849× | 410 | 7/7 | GMP 6.3.0; composition |

### Comparison run provenance

Each row above uses both timings from its stated run. Source fingerprints identify the builds measured; older observations remain historical evidence, not a claim about unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 410 | 2026-12-28T17:25:06.433Z | `dfd5d1c56ac1abe3efb03bc4e491e1e607e878176df90effb59df0ca30c19c9c` | `fe5ebe013d00f41b6f53c6e9d93dbce1e142660edc2ab66abdd6b6b67c371e2f` | `61c26fea7b037f8dca5903aeb3c41905e8e36d987ef4ef5adec682920057626a` |
| 411 | 2026-12-29T17:47:10.206Z | `314d5e700336b91c87b38529ca3b543270a9e06593cc2145aafa4c657dfef34c` | `e919559748412b9151f2c2c89b0d9a444edef9df950d358e227c1279a351b4fe` | `a854143d5cae91e2d611662b4e93e335e9226c471d28bfe2309338efb2c100f8` |
| 412 | 2026-12-29T17:48:04.515Z | `314d5e700336b91c87b38529ca3b543270a9e06593cc2145aafa4c657dfef34c` | `e919559748412b9151f2c2c89b0d9a444edef9df950d358e227c1279a351b4fe` | `a854143d5cae91e2d611662b4e93e335e9226c471d28bfe2309338efb2c100f8` |
| 416 | 2026-12-29T18:02:29.184Z | `314d5e700336b91c87b38529ca3b543270a9e06593cc2145aafa4c657dfef34c` | `e919559748412b9151f2c2c89b0d9a444edef9df950d358e227c1279a351b4fe` | `a854143d5cae91e2d611662b4e93e335e9226c471d28bfe2309338efb2c100f8` |
| 417 | 2026-12-29T18:02:37.563Z | `314d5e700336b91c87b38529ca3b543270a9e06593cc2145aafa4c657dfef34c` | `e919559748412b9151f2c2c89b0d9a444edef9df950d358e227c1279a351b4fe` | `a854143d5cae91e2d611662b4e93e335e9226c471d28bfe2309338efb2c100f8` |
| 418 | 2026-12-29T21:28:35.220Z | `314d5e700336b91c87b38529ca3b543270a9e06593cc2145aafa4c657dfef34c` | `e919559748412b9151f2c2c89b0d9a444edef9df950d358e227c1279a351b4fe` | `a854143d5cae91e2d611662b4e93e335e9226c471d28bfe2309338efb2c100f8` |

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
