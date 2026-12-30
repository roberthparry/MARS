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
Benchmark run **419**, 2026-12-30T02:46:55.911Z (UTC).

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
| Ei | 2.345678 | 4.9 µs |
| Li | 2.345 | 1.3 µs |
| abs | 0.7 | 10.0 ns |
| acos | 0.7 | 1.2 µs |
| acosec | 2.345 | 1.4 µs |
| acosech | 0.7 | 873.2 ns |
| acosh | 2.345 | 842.3 ns |
| acot | 0.7 | 1.2 µs |
| acoth | 2.345 | 1.2 µs |
| add | 0.7, 0.7 | 27.8 ns |
| add_long | 17, 3 | 206.4 ns |
| addmul | 0.7, 0.7, 0.7 | 46.2 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 28.7 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 409.2 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 617.0 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 268.2 µs |
| arccovercos | 0.5 | 1.5 µs |
| arccoversin | 0.5 | 1.3 µs |
| archacovercos | 0.5 | 470.7 ns |
| archacoversin | 0.5 | 500.7 ns |
| archavercos | 0.5 | 1.2 µs |
| archaversin | 0.5 | 1.4 µs |
| arcvercos | 0.5 | 1.5 µs |
| arcversin | 0.5 | 1.4 µs |
| arg | 0.7 | 237.9 ns |
| asec | 2.345 | 1.4 µs |
| asech | 0.7 | 1.3 µs |
| asin | 0.7 | 1.2 µs |
| asinh | 0.7 | 766.9 ns |
| atan | 0.7 | 1.1 µs |
| atan2 | 0.5, -0.75 | 1.1 µs |
| atanh | 0.7 | 777.9 ns |
| bessel_I | 2, 0.7 | 1.2 µs |
| bessel_J | 2, 0.7 | 1.2 µs |
| bessel_K | 2, 0.7 | 7.8 µs |
| bessel_Y | 2, 0.7 | 7.5 µs |
| beta | 2.3, 4.5 | 23.8 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 8.0 µs |
| binomial | 5, 2 | 1.1 µs |
| ceil | 0.7 | 27.9 ns |
| chebyshev_Tn | 2, 0.7 | 667.3 ns |
| chebyshev_Un | 2, 0.7 | 655.8 ns |
| circ | 0.7 | 21.9 ns |
| clausen | 3, 0.7 | 6.7 µs |
| clausen2 | 0.7 | 3.0 µs |
| clausen2inv | 0.5 | 29.2 µs |
| conj | 0.7 | 6.2 ns |
| cos | 0.7 | 501.4 ns |
| cosec | 0.7 | 568.3 ns |
| cosech | 0.7 | 592.5 ns |
| cosh | 0.7 | 428.1 ns |
| cot | 0.7 | 754.3 ns |
| coth | 0.7 | 780.5 ns |
| covercos | 0.7 | 505.6 ns |
| coversin | 0.7 | 499.0 ns |
| cubrt | 0.7 | 251.0 ns |
| digamma | 2.345 | 2.0 µs |
| digammainv | 1 | 91.3 µs |
| dilog | 0.7 | 2.7 µs |
| diloginv | 0.5 | 14.7 µs |
| div | 0.7, 0.7 | 25.2 ns |
| erf | 0.7 | 199.5 ns |
| erfc | 0.7 | 206.1 ns |
| erfcinv | 0.5 | 223.0 ns |
| erfinv | 0.5 | 217.0 ns |
| exp | 1.23456789 | 712.6 ns |
| exp10 | 0.7 | 816.1 ns |
| exp2 | 0.7 | 784.5 ns |
| expm1 | 0.7 | 174.4 ns |
| factorialinv | 2 | 16.9 µs |
| floor | 0.7 | 25.3 ns |
| gamma | 2.345 | 2.9 µs |
| gammainc_P | 2.3, 1.4 | 5.0 µs |
| gammainc_Q | 2.3, 1.4 | 5.4 µs |
| gammainc_lower | 2.3, 1.4 | 3.5 µs |
| gammainc_upper | 2.3, 1.4 | 5.7 µs |
| gammainv | 9.5 | 19.6 µs |
| gammainv_m1 | 2 | 26.0 µs |
| hacovercos | 0.7 | 541.1 ns |
| hacoversin | 0.7 | 491.1 ns |
| harmonic_poly | 2, 0.7 | 1.1 µs |
| havercos | 0.7 | 597.6 ns |
| haversin | 0.7 | 613.0 ns |
| hermite_Hn | 2, 0.7 | 658.7 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.2 µs |
| hypot | 0.7, 1.2 | 150.8 ns |
| imag_part | 0.7 | 5.3 ns |
| inv | 0.7 | 20.6 ns |
| invE1 | 0.25 | 25.1 µs |
| invEi | 1 | 22.1 µs |
| invLi | 1 | 30.3 µs |
| invsinc | 0.5 | 11.4 µs |
| invzetah_a | 1, 2 | 172.5 µs |
| invzetah_s | 1, 1.5 | 1.773 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 9.5 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.2 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 69.5 µs |
| lambert_S (unit-circle base) | 0.001 | 2.910 ms |
| lambert_W0 | 0.7 | 4.4 µs |
| lambert_Wm1 | -0.2 | 4.1 µs |
| lambert_Wn | 1, 0.7 | 11.8 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 177.4 µs |
| ldexp | 1.23456789, 3 | 64.3 ns |
| legendre_chi | 2, 0.7 | 59.7 µs |
| lerch_phi | 0.3, 2, 1.4 | 15.6 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 20.9 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 19.8 µs |
| lg | 2.345678 | 997.6 ns |
| lgamma | 2.345 | 1.6 µs |
| lgammainv | 1 | 20.6 µs |
| lgammainv_m1 | 1 | 25.4 µs |
| ln | 2.345678 | 485.5 ns |
| log | 2.345678 | 445.5 ns |
| log10 | 2.345678 | 928.0 ns |
| log1p | 0.7 | 1.1 µs |
| log2 | 2.345678 | 1.0 µs |
| logbeta | 2.3, 4.5 | 6.7 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 6.1 µs |
| lommel_S | 0.5, 0.7, 1.2 | 8.3 µs |
| mul | 0.7, 0.7 | 30.7 ns |
| mul_long | 17, 3 | 231.6 ns |
| mul_pow10 | 1.23456789, 3 | 83.3 ns |
| neg | 0.7 | 12.0 ns |
| normal_cdf | 0.7 | 48.3 ns |
| normal_logpdf | 0.7 | 18.6 ns |
| normal_logpdfinv | -2 | 94.5 ns |
| normal_pdf | 0.7 | 33.8 ns |
| normal_pdfinv | 0.125 | 941.3 ns |
| polygamma | 3, 2.345 | 2.6 µs |
| polylog | 2, 0.7 | 2.8 µs |
| polylog1 | 0.7 | 1.0 µs |
| polylog1inv | 0.5 | 233.3 ns |
| pow | 1.23456789, 3.5 | 377.2 ns |
| pow10 | 3 | 50.3 ns |
| pow_int | 1.23456789, 3 | 113.4 ns |
| pow_integer | 1.23456789, 3 | 107.5 ns |
| productlog | 0.7 | 3.9 µs |
| qdigamma | 0.5, 2.3 | 7.3 µs |
| real_part | 0.7 | 6.5 ns |
| rect | 0.7 | 22.0 ns |
| root | 1.2345, 3 | 384.8 ns |
| round | 0.7 | 29.6 ns |
| roundn | 1.23456789, 3 | 211.4 ns |
| rounds | 1.23456789, 3 | 430.3 ns |
| sec | 0.7 | 554.3 ns |
| sech | 0.7 | 538.4 ns |
| sgn | 0.7 | 18.7 ns |
| sin | 0.567 | 405.3 ns |
| sinc | 0.7 | 2.0 µs |
| sincos | 0.7 | 659.2 ns |
| sinh | 0.7 | 395.5 ns |
| sinhcosh | 0.7 | 664.7 ns |
| sqr | 0.7 | 23.6 ns |
| sqrt | 1.23456789 | 19.2 ns |
| step | 0.7 | 16.1 ns |
| struve_H | 2, 0.7 | 2.6 µs |
| struve_L | 2, 0.7 | 2.5 µs |
| sub | 0.7, 0.7 | 13.6 ns |
| submul | 0.7, 0.7, 0.7 | 56.5 ns |
| tan | 0.7 | 642.1 ns |
| tanh | 0.7 | 617.6 ns |
| tetragamma | 2.345 | 1.2 µs |
| tetragammainv | -1 | 77.0 µs |
| tri | 0.7 | 89.0 ns |
| trigamma | 2.345 | 1.1 µs |
| trigammainv | 1 | 97.8 µs |
| vercos | 0.7 | 590.9 ns |
| versin | 0.7 | 608.5 ns |
| zatahp | 2.3, 1.4 | 23.3 µs |
| zatahp (integer order) | -4, 0.75 | 22.6 µs |
| zeta | 2.345 | 45.0 µs |
| zeta_pair | 2.345 | 65.3 µs |
| zetah | 2.3, 1.4 | 15.7 µs |
| zetainv | 2 | 1.131 ms |
| zetainvn | 0, 1 | 2.164 ms |
| zetap | 2.345 | 64.2 µs |
| zetapinv | -1 | 3.743 ms |

### `qfloat`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678 | 3.3 µs |
| Ei | 2.345678 | 3.1 µs |
| Li | 2.345 | 3.1 µs |
| abs | 0.7 | 2.7 ns |
| acos | 0.7 | 606.7 ns |
| acosec | 2.345 | 587.6 ns |
| acosech | 0.7 | 688.8 ns |
| acosh | 2.345 | 622.2 ns |
| acot | 0.7 | 499.9 ns |
| acoth | 2.345 | 543.3 ns |
| add | 0.7, 0.7 | 7.5 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 80.5 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 527.6 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 829.5 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 318.3 µs |
| arccovercos | 0.5 | 611.1 ns |
| arccoversin | 0.5 | 569.0 ns |
| archacovercos | 0.5 | 27.8 ns |
| archacoversin | 0.5 | 26.2 ns |
| archavercos | 0.5 | 132.1 ns |
| archaversin | 0.5 | 135.2 ns |
| arcvercos | 0.5 | 585.6 ns |
| arcversin | 0.5 | 609.3 ns |
| asec | 2.345 | 660.6 ns |
| asech | 0.7 | 657.5 ns |
| asin | 0.7 | 604.4 ns |
| asinh | 0.7 | 624.4 ns |
| atan | 0.7 | 415.8 ns |
| atan2 | 0.5, -0.75 | 475.2 ns |
| atanh | 0.7 | 537.8 ns |
| bessel_I | 2, 0.7 | 2.5 µs |
| bessel_J | 2, 0.7 | 1.4 µs |
| bessel_K | 2, 0.7 | 13.5 µs |
| bessel_Y | 2, 0.7 | 14.2 µs |
| beta | 2.3, 4.5 | 4.9 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 7.8 µs |
| binomial | 5, 2 | 132.2 ns |
| chebyshev_Tn | 2, 0.7 | 37.3 ns |
| chebyshev_Un | 2, 0.7 | 37.8 ns |
| circ | 0.7 | 15.9 ns |
| clausen | 3, 0.7 | 8.0 µs |
| clausen2 | 0.7 | 2.2 µs |
| clausen2inv | 0.5 | 39.7 µs |
| cos | 0.7 | 475.1 ns |
| cosec | 0.7 | 471.8 ns |
| cosech | 0.7 | 714.1 ns |
| cosh | 0.7 | 690.7 ns |
| cot | 0.7 | 970.0 ns |
| coth | 0.7 | 774.3 ns |
| covercos | 0.7 | 498.2 ns |
| coversin | 0.7 | 542.9 ns |
| cubrt | 0.7 | 1.2 µs |
| digamma | 2.345 | 2.8 µs |
| digammainv | 1 | 170.0 µs |
| dilog | 0.7 | 5.9 µs |
| diloginv | 0.5 | 42.8 µs |
| div | 0.7, 0.7 | 14.5 ns |
| erf | 0.7 | 1.3 µs |
| erfc | 0.7 | 1.4 µs |
| erfcinv | 0.5 | 38.8 ns |
| erfinv | 0.5 | 28.8 ns |
| exp | 1.23456789 | 599.7 ns |
| factorialinv | 2 | 22.5 µs |
| floor | 0.7 | 16.4 ns |
| gamma | 2.345 | 1.6 µs |
| gammainc_P | 2.3, 1.4 | 6.0 µs |
| gammainc_Q | 2.3, 1.4 | 5.6 µs |
| gammainc_lower | 2.3, 1.4 | 7.7 µs |
| gammainc_upper | 2.3, 1.4 | 7.5 µs |
| gammainv | 9.5 | 43.4 µs |
| gammainv_m1 | 2 | 33.1 µs |
| hacovercos | 0.7 | 533.5 ns |
| hacoversin | 0.7 | 481.5 ns |
| harmonic_poly | 2, 0.7 | 77.4 ns |
| havercos | 0.7 | 548.3 ns |
| haversin | 0.7 | 487.8 ns |
| hermite_Hn | 2, 0.7 | 44.3 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.4 µs |
| hypot | 0.7, 1.2 | 137.4 ns |
| invE1 | 0.25 | 34.7 µs |
| invEi | 1 | 30.4 µs |
| invLi | 1 | 52.4 µs |
| invsinc | 0.5 | 13.8 µs |
| invzetah_a | 1, 2 | 236.0 µs |
| invzetah_s | 1, 1.5 | 4.092 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 13.6 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 304.5 ns |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 49.5 µs |
| lambert_S (unit-circle base) | 0.001 | 326.1 µs |
| lambert_W0 | 0.7 | 33.0 µs |
| lambert_Wm1 | -0.2 | 5.2 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 15.6 µs |
| ldexp | 1.23456789, 3 | 12.0 ns |
| legendre_chi | 2, 0.7 | 13.3 µs |
| lerch_phi | 0.3, 2, 1.4 | 5.7 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 18.4 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 19.6 µs |
| lg | 2.345678 | 483.1 ns |
| lgamma | 2.345 | 3.1 µs |
| lgammainv | 1 | 31.1 µs |
| lgammainv_m1 | 1 | 36.7 µs |
| ln | 2.345678 | 467.4 ns |
| log | 2.345678 | 474.8 ns |
| log10 | 2.345678 | 512.4 ns |
| logbeta | 2.3, 4.5 | 10.5 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 7.0 µs |
| lommel_S | 0.5, 0.7, 1.2 | 2.9 µs |
| mul | 0.7, 0.7 | 7.3 ns |
| mul_pow10 | 1.23456789, 3 | 40.6 ns |
| neg | 0.7 | 2.1 ns |
| normal_cdf | 0.7 | 1.3 µs |
| normal_logpdf | 0.7 | 32.6 ns |
| normal_logpdfinv | -2 | 683.5 ns |
| normal_pdf | 0.7 | 658.5 ns |
| normal_pdfinv | 0.125 | 2.1 µs |
| polygamma | 3, 2.345 | 3.3 µs |
| polylog | 2, 0.7 | 5.8 µs |
| polylog1 | 0.7 | 470.7 ns |
| polylog1inv | 0.5 | 1.8 µs |
| pow | 1.23456789, 3.5 | 1.2 µs |
| pow10 | 3 | 22.9 ns |
| pow_int | 1.23456789, 3 | 32.1 ns |
| pow_integer | 1.23456789, 3 | 35.0 ns |
| productlog | 0.7 | 34.8 µs |
| qdigamma | 0.5, 2.3 | 11.5 µs |
| rect | 0.7 | 17.5 ns |
| root | 1.2345, 3 | 1.2 µs |
| round | 0.7 | 46.5 ns |
| roundn | 1.23456789, 3 | 417.9 ns |
| rounds | 1.23456789, 3 | 577.1 ns |
| sec | 0.7 | 501.0 ns |
| sech | 0.7 | 680.0 ns |
| sgn | 0.7 | 6.7 ns |
| sin | 0.567 | 511.0 ns |
| sinc | 0.7 | 585.6 ns |
| sinh | 0.7 | 700.0 ns |
| sqr | 0.7 | 6.4 ns |
| sqrt | 1.23456789 | 50.5 ns |
| step | 0.7 | 7.5 ns |
| struve_H | 2, 0.7 | 5.0 µs |
| struve_L | 2, 0.7 | 5.3 µs |
| sub | 0.7, 0.7 | 8.3 ns |
| tan | 0.7 | 1.0 µs |
| tanh | 0.7 | 730.2 ns |
| tetragamma | 2.345 | 2.2 µs |
| tetragammainv | -1 | 141.1 µs |
| tri | 0.7 | 14.6 ns |
| trigamma | 2.345 | 1.9 µs |
| trigammainv | 1 | 181.6 µs |
| vercos | 0.7 | 492.0 ns |
| versin | 0.7 | 511.7 ns |
| zatahp | 2.3, 1.4 | 83.8 µs |
| zatahp (integer order) | -4, 0.75 | 34.2 µs |
| zeta | 2.345 | 59.3 µs |
| zetah | 2.3, 1.4 | 70.3 µs |
| zetainv | 2 | 1.504 ms |
| zetap | 2.345 | 66.7 µs |
| zetapinv | -1 | 5.195 ms |

### `qcomplex`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678+0.125i | 12.8 µs |
| Ei | 2.345678+0.125i | 12.6 µs |
| Li | 2.345+0.125i | 11.6 µs |
| abs | 0.7+0.125i | 136.2 ns |
| acos | 0.7+0.125i | 1.6 µs |
| acosec | 2.345+0.125i | 1.6 µs |
| acosech | 0.7+0.125i | 1.6 µs |
| acosh | 2.345+0.125i | 2.0 µs |
| acot | 0.7+0.125i | 2.2 µs |
| acoth | 2.345+0.125i | 1.4 µs |
| add | 0.7+0.125i, 0.7+0.125i | 18.9 ns |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 470.8 µs |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 781.6 µs |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 946.5 µs |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 1.066 ms |
| arccovercos | 0.5+0.125i | 1.6 µs |
| arccoversin | 0.5+0.125i | 1.6 µs |
| archacovercos | 0.5+0.125i | 774.4 ns |
| archacoversin | 0.5+0.125i | 854.2 ns |
| archavercos | 0.5+0.125i | 824.8 ns |
| archaversin | 0.5+0.125i | 788.1 ns |
| arcvercos | 0.5+0.125i | 1.6 µs |
| arcversin | 0.5+0.125i | 1.5 µs |
| arg | 0.7+0.125i | 470.4 ns |
| asec | 2.345+0.125i | 1.5 µs |
| asech | 0.7+0.125i | 1.8 µs |
| asin | 0.7+0.125i | 1.5 µs |
| asinh | 0.7+0.125i | 1.5 µs |
| atan | 0.7+0.125i | 2.2 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 2.3 µs |
| atanh | 0.7+0.125i | 1.3 µs |
| bessel_I | 2, 0.7+0.125i | 41.4 µs |
| bessel_J | 2, 0.7+0.125i | 41.2 µs |
| bessel_K | 2, 0.7+0.125i | 80.4 µs |
| bessel_Y | 2, 0.7+0.125i | 84.7 µs |
| beta | 2.3+0.125i, 4.5+0.125i | 211.2 µs |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 196.2 µs |
| binomial | 5+0.125i, 2+0.125i | 177.1 µs |
| chebyshev_Tn | 2, 0.7+0.125i | 128.5 ns |
| chebyshev_Un | 2, 0.7+0.125i | 117.8 ns |
| circ | 0.7 | 21.3 ns |
| clausen | 3, 0.7+0.125i | 13.4 µs |
| clausen2 | 0.7+0.125i | 8.3 µs |
| clausen2inv | 0.5+0.125i | 196.6 µs |
| conj | 0.7+0.125i | 4.4 ns |
| cos | 0.7+0.125i | 1.6 µs |
| cosec | 0.7+0.125i | 1.7 µs |
| cosech | 0.7+0.125i | 1.8 µs |
| cosh | 0.7+0.125i | 1.7 µs |
| cot | 0.7+0.125i | 1.7 µs |
| coth | 0.7+0.125i | 1.9 µs |
| covercos | 0.7+0.125i | 1.7 µs |
| coversin | 0.7+0.125i | 1.6 µs |
| cubrt | 0.7+0.125i | 2.6 µs |
| digamma | 2.345+0.125i | 6.8 µs † |
| digammainv | 1+0.125i | 4.459 ms |
| dilog | 0.7+0.125i | 23.9 µs |
| diloginv | 0.5+0.125i | 3.577 ms |
| div | 0.7+0.125i, 0.7+0.125i | 137.7 ns |
| erf | 0.7+0.125i | 20.7 µs |
| erfc | 0.7+0.125i | 22.8 µs |
| erfcinv | 0.5+0.125i | 83.5 µs |
| erfinv | 0.5+0.125i | 86.0 µs |
| exp | 1.23456789+0.125i | 1.6 µs |
| factorialinv | 2+0.125i | 1.249 ms |
| floor | 0.7+0.125i | 42.3 ns |
| gamma | 2.345+0.125i | 71.6 µs † |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 91.1 µs |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 93.5 µs |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 18.1 µs |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 97.4 µs |
| gammainv | 9.5+0.125i | 1.331 ms † |
| gammainv_m1 | 2+0.125i | 1.178 ms |
| hacovercos | 0.7+0.125i | 1.7 µs |
| hacoversin | 0.7+0.125i | 1.9 µs |
| harmonic_poly | 2, 0.7+0.125i | 216.9 ns |
| havercos | 0.7+0.125i | 1.7 µs |
| haversin | 0.7+0.125i | 1.7 µs |
| hermite_Hn | 2, 0.7+0.125i | 120.8 ns |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 14.2 µs |
| hypot | 0.7+0.125i, 1.2+0.125i | 423.2 ns |
| imag_part | 0.7+0.125i | 2.9 ns |
| inv | 0.7+0.125i | 86.0 ns |
| invE1 | 0.25+0.125i | 251.8 µs |
| invEi | 1+0.125i | 160.2 µs |
| invLi | 1+0.125i | 179.4 µs |
| invsinc | 0.5+0.125i | 2.648 ms |
| invzetah_a | 1+0.125i, 2 | 19.781 ms |
| invzetah_s | 1+0.125i, 1.5 | 71.922 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 45.6 µs |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 1.0 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 170.7 µs |
| lambert_S (unit-circle base) | 0.001 | 372.0 µs |
| lambert_W0 | 0.7+0.125i | 14.3 µs |
| lambert_Wm1 | -0.2+0.125i | 10.9 µs |
| lambert_Wn | 1, 0.7+0.125i | 11.0 µs |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 75.7 µs |
| ldexp | 1.23456789+0.125i, 3 | 22.2 ns |
| legendre_chi | 2, 0.7+0.125i | 90.2 µs |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 201.6 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 85.3 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 362.0 µs |
| lg | 2.345678+0.125i | 1.1 µs |
| lgamma | 2.345+0.125i | 68.9 µs † |
| lgammainv | 1+0.125i | 1.401 ms |
| lgammainv_m1 | 1+0.125i | 1.233 ms |
| ln | 2.345678+0.125i | 935.1 ns |
| log | 2.345678+0.125i | 1.2 µs |
| log10 | 2.345678+0.125i | 1.1 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 193.5 µs |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 176.2 µs |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 157.3 µs |
| mul | 0.7+0.125i, 0.7+0.125i | 56.5 ns |
| neg | 0.7+0.125i | 5.8 ns |
| normal_cdf | 0.7+0.125i | 18.9 µs |
| normal_logpdf | 0.7+0.125i | 85.1 ns |
| normal_logpdfinv | -2+0.125i | 2.9 µs |
| normal_pdf | 0.7+0.125i | 1.6 µs |
| normal_pdfinv | 0.125+0.125i | 3.9 µs |
| polygamma | 3, 2.345+0.125i | 7.9 µs |
| polylog | 2, 0.7+0.125i | 23.5 µs |
| polylog1 | 0.7+0.125i | 1.1 µs |
| polylog1inv | 0.5+0.125i | 6.0 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 3.2 µs |
| pow_integer | 1.23456789+0.125i, 3 | 123.9 ns |
| productlog | 0.7+0.125i | 15.3 µs |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 64.1 µs |
| real_part | 0.7+0.125i | 2.7 ns |
| rect | 0.7 | 24.4 ns |
| root | 1.2345+0.125i, 3 | 2.4 µs |
| round | 0.7+0.125i | 100.2 ns |
| roundn | 1.23456789+0.125i, 3 | 615.0 ns |
| rounds | 1.23456789+0.125i, 3 | 1.1 µs |
| sec | 0.7+0.125i | 1.9 µs |
| sech | 0.7+0.125i | 1.7 µs |
| sgn | 0.7 | 12.6 ns |
| sin | 0.567+0.125i | 1.6 µs |
| sinc | 0.7+0.125i | 1.9 µs |
| sinh | 0.7+0.125i | 1.5 µs |
| sqr | 0.7+0.125i | 49.1 ns |
| sqrt | 1.23456789+0.125i | 378.7 ns |
| step | 0.7 | 11.1 ns |
| struve_H | 2, 0.7+0.125i | 60.0 µs |
| struve_L | 2, 0.7+0.125i | 72.8 µs |
| sub | 0.7+0.125i, 0.7+0.125i | 16.5 ns |
| tan | 0.7+0.125i | 1.8 µs |
| tanh | 0.7+0.125i | 1.8 µs |
| tetragamma | 2.345+0.125i | 6.9 µs † |
| tetragammainv | -1+0.125i | 5.442 ms |
| tri | 0.7 | 19.5 ns |
| trigamma | 2.345+0.125i | 6.2 µs † |
| trigammainv | 1+0.125i | 4.925 ms |
| vercos | 0.7+0.125i | 1.6 µs |
| versin | 0.7+0.125i | 1.6 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 192.7 µs |
| zatahp (integer order) | -4, 0.75+0.125i | 103.7 µs |
| zeta | 2.345+0.125i | 112.0 µs |
| zetah | 2.3+0.125i, 1.4+0.125i | 185.8 µs |
| zetainv | 2+0.125i | 36.951 ms |
| zetainvn | 0, 1 | 2.554 ms |
| zetap | 2.345+0.125i | 132.2 µs |
| zetapinv | -1+0.125i | 120.860 ms |

### `mpfr`

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 14.6 µs | 30.7 µs | 73.5 µs | 108.3 µs | 415.1 µs | 1.938 ms |
| Ei | 2.345678 | 12.7 µs | 30.9 µs | 64.5 µs | 98.0 µs | 405.3 µs | 2.705 ms |
| Li | 2.345 | 14.4 µs | 32.2 µs | 63.4 µs | 105.3 µs | 416.1 µs | 1.776 ms |
| abs | 0.7 | 12.7 ns | 14.1 ns | 15.2 ns | 16.8 ns | 19.2 ns | 31.2 ns |
| acos | 0.7 | 6.2 µs | 10.9 µs | 14.1 µs | 20.4 µs | 64.7 µs | 229.1 µs |
| acosec | 2.345 | 4.9 µs | 8.0 µs | 12.9 µs | 23.6 µs | 74.3 µs | 344.4 µs |
| acosech | 0.7 | 2.9 µs | 5.4 µs | 8.7 µs | 16.2 µs | 41.9 µs | 163.4 µs |
| acosh | 2.345 | 2.7 µs | 5.4 µs | 9.1 µs | 14.4 µs | 34.5 µs | 115.1 µs |
| acot | 0.7 | 4.0 µs | 7.9 µs | 14.0 µs | 17.5 µs | 59.0 µs | 203.5 µs |
| acoth | 2.345 | 2.9 µs | 5.0 µs | 11.8 µs | 13.8 µs | 39.2 µs | 118.3 µs |
| add | 0.7, 0.7 | 27.2 ns | 28.6 ns | 39.8 ns | 39.0 ns | 48.5 ns | 58.7 ns |
| add_long | 17, 3 | 225.6 ns | 223.2 ns | 261.9 ns | 315.0 ns | 215.6 ns | 303.7 ns |
| addmul | 0.7, 0.7, 0.7 | 118.5 ns | 182.0 ns | 318.2 ns | 395.5 ns | 651.8 ns | 1.5 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 95.0 µs | 208.6 µs | 400.8 µs | 633.6 µs | 2.755 ms | 13.161 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.196 ms | 2.654 ms | 3.901 ms | 5.774 ms | 16.162 ms | 63.215 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 2.058 ms | 3.792 ms | 8.139 ms | 12.220 ms | 31.217 ms | 117.706 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 980.6 µs | 1.779 ms | 3.208 ms | 4.512 ms | 16.573 ms | 69.931 ms |
| arccovercos | 0.5 | 4.4 µs | 8.2 µs | 11.4 µs | 20.2 µs | 69.1 µs | 243.5 µs |
| arccoversin | 0.5 | 4.3 µs | 8.3 µs | 10.3 µs | 17.9 µs | 72.2 µs | 209.2 µs |
| archacovercos | 0.5 | 537.9 ns | 673.8 ns | 575.4 ns | 507.4 ns | 749.3 ns | 501.6 ns |
| archacoversin | 0.5 | 496.3 ns | 645.7 ns | 532.9 ns | 525.3 ns | 448.1 ns | 528.1 ns |
| archavercos | 0.5 | 1.3 µs | 1.3 µs | 1.6 µs | 1.4 µs | 1.5 µs | 1.6 µs |
| archaversin | 0.5 | 1.3 µs | 1.6 µs | 1.4 µs | 1.6 µs | 1.3 µs | 1.3 µs |
| arcvercos | 0.5 | 7.0 µs | 11.4 µs | 13.6 µs | 22.5 µs | 64.5 µs | 255.3 µs |
| arcversin | 0.5 | 6.5 µs | 9.1 µs | 14.6 µs | 22.4 µs | 69.0 µs | 260.0 µs |
| arg | 0.7 | 301.4 ns | 314.5 ns | 361.9 ns | 342.9 ns | 319.5 ns | 271.1 ns |
| asec | 2.345 | 6.1 µs | 9.2 µs | 20.7 µs | 24.6 µs | 62.0 µs | 233.9 µs |
| asech | 0.7 | 3.5 µs | 5.7 µs | 9.2 µs | 17.5 µs | 36.0 µs | 130.1 µs |
| asin | 0.7 | 4.4 µs | 8.0 µs | 12.6 µs | 18.6 µs | 60.2 µs | 210.0 µs |
| asinh | 0.7 | 3.0 µs | 5.8 µs | 11.2 µs | 12.9 µs | 36.4 µs | 105.8 µs |
| atan | 0.7 | 3.7 µs | 7.9 µs | 18.1 µs † | 13.7 µs | 54.9 µs | 208.2 µs |
| atan2 | 0.5, -0.75 | 4.6 µs | 8.2 µs | 13.8 µs | 16.7 µs | 68.7 µs | 459.4 µs † |
| atanh | 0.7 | 2.9 µs | 5.0 µs | 10.1 µs | 17.1 µs | 35.3 µs | 116.4 µs |
| bessel_I | 2, 0.7 | 4.6 µs | 11.6 µs | 21.0 µs | 41.1 µs | 170.8 µs | 1.069 ms † |
| bessel_J | 2, 0.7 | 4.6 µs | 11.9 µs | 25.9 µs | 40.4 µs | 158.6 µs | 804.7 µs |
| bessel_K | 2, 0.7 | 24.1 µs | 53.0 µs | 86.8 µs | 142.1 µs | 444.7 µs | 1.873 ms |
| bessel_Y | 2, 0.7 | 25.1 µs | 53.6 µs | 84.6 µs | 148.7 µs | 470.7 µs | 1.910 ms |
| beta | 2.3, 4.5 | 87.4 µs | 193.9 µs | 431.3 µs | 591.7 µs | 1.975 ms | 11.483 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 81.2 µs | 168.5 µs | 348.6 µs | 541.0 µs | 1.673 ms | 10.854 ms |
| binomial | 5, 2 | 1.5 µs | 1.5 µs | 1.4 µs | 1.6 µs | 1.4 µs | 1.6 µs |
| ceil | 0.7 | 25.6 ns | 26.8 ns | 24.2 ns | 26.9 ns | 27.2 ns | 24.2 ns |
| chebyshev_Tn | 2, 0.7 | 786.3 ns | 1.0 µs | 1.5 µs † | 1.2 µs | 2.2 µs | 4.4 µs |
| chebyshev_Un | 2, 0.7 | 792.3 ns | 945.6 ns | 1.2 µs | 1.4 µs | 2.7 µs | 4.3 µs |
| circ | 0.7 | 24.5 ns | 23.9 ns | 25.7 ns | 24.9 ns | 27.7 ns | 29.9 ns |
| clausen | 3, 0.7 | 16.3 µs | 32.3 µs | 58.4 µs | 103.6 µs | 406.7 µs | 1.821 ms |
| clausen2 | 0.7 | 18.2 µs | 35.5 µs | 67.9 µs | 119.6 µs | 459.1 µs | 2.096 ms |
| clausen2inv | 0.5 | 110.6 µs | 227.1 µs | 243.5 µs | 552.8 µs | 1.788 ms | 8.362 ms |
| conj | 0.7 | 15.2 ns | 18.1 ns | 17.6 ns | 21.6 ns | 26.7 ns | 38.4 ns |
| cos | 0.7 | 2.0 µs | 4.0 µs | 7.6 µs | 12.0 µs | 46.7 µs | 126.7 µs |
| cosec | 0.7 | 2.4 µs | 4.8 µs | 8.3 µs | 13.4 µs | 38.9 µs | 145.6 µs |
| cosech | 0.7 | 2.3 µs | 5.4 µs | 9.7 µs | 14.6 µs | 39.5 µs | 138.7 µs |
| cosh | 0.7 | 2.1 µs | 4.2 µs | 7.8 µs | 12.3 µs | 34.9 µs | 136.0 µs |
| cot | 0.7 | 2.5 µs | 5.1 µs | 8.2 µs | 15.9 µs | 40.5 µs | 145.4 µs |
| coth | 0.7 | 2.6 µs | 5.1 µs | 9.3 µs | 13.9 µs | 43.3 µs | 134.3 µs |
| covercos | 0.7 | 2.1 µs | 3.6 µs | 7.0 µs | 12.1 µs | 50.3 µs | 131.3 µs |
| coversin | 0.7 | 2.8 µs | 3.9 µs | 7.0 µs | 11.5 µs | 43.0 µs | 128.3 µs |
| cubrt | 0.7 | 828.9 ns | 955.6 ns | 1.3 µs | 1.5 µs | 3.1 µs | 8.1 µs |
| digamma | 2.345 | 28.9 µs | 66.7 µs | 117.1 µs | 219.8 µs | 737.1 µs | 3.161 ms |
| digammainv | 1 | 306.7 µs | 826.3 µs | 1.173 ms | 1.895 ms | 6.014 ms | 21.240 ms |
| dilog | 0.7 | 24.9 µs | 55.4 µs | 93.1 µs | 166.7 µs | 583.6 µs | 2.956 ms |
| diloginv | 0.5 | 80.3 µs | 173.3 µs | 336.4 µs | 431.9 µs | 1.594 ms | 7.242 ms |
| div | 0.7, 0.7 | 47.5 ns | 43.6 ns | 54.1 ns | 50.3 ns | 61.2 ns | 64.7 ns |
| erf | 0.7 | 13.9 µs | 23.2 µs | 40.6 µs | 79.2 µs | 326.0 µs | 1.440 ms |
| erfc | 0.7 | 13.2 µs | 20.0 µs | 41.7 µs | 76.0 µs | 320.4 µs | 1.462 ms |
| erfcinv | 0.5 | 47.1 µs | 85.4 µs | 114.7 µs | 237.9 µs | 948.2 µs | 3.650 ms |
| erfinv | 0.5 | 38.3 µs | 86.8 µs | 118.8 µs | 233.8 µs | 845.7 µs | 3.371 ms |
| exp | 1.23456789 | 2.4 µs | 5.6 µs | 8.0 µs | 13.6 µs | 38.7 µs | 104.6 µs |
| exp10 | 0.7 | 2.5 µs | 5.4 µs | 10.6 µs | 14.7 µs | 34.6 µs | 109.0 µs |
| exp2 | 0.7 | 2.2 µs | 5.9 µs | 8.4 µs | 14.1 µs | 36.0 µs | 93.3 µs |
| expm1 | 0.7 | 1.9 µs | 4.6 µs | 7.8 µs | 14.0 µs | 41.6 µs | 140.7 µs |
| factorialinv | 2 | 226.1 µs | 428.2 µs | 860.0 µs | 1.258 ms | 3.826 ms | 19.515 ms |
| floor | 0.7 | 22.8 ns | 23.8 ns | 23.1 ns | 25.9 ns | 24.3 ns | 26.5 ns |
| gamma | 2.345 | 36.2 µs | 62.3 µs | 116.4 µs | 203.3 µs | 754.7 µs | 3.577 ms |
| gammainc_P | 2.3, 1.4 | 89.3 µs | 183.1 µs | 308.8 µs | 543.6 µs | 1.923 ms | 8.980 ms |
| gammainc_Q | 2.3, 1.4 | 84.9 µs | 166.3 µs | 305.3 µs | 517.9 µs | 1.841 ms | 8.504 ms |
| gammainc_lower | 2.3, 1.4 | 55.4 µs | 108.0 µs | 161.4 µs | 336.7 µs | 1.075 ms | 4.953 ms |
| gammainc_upper | 2.3, 1.4 | 88.0 µs | 167.0 µs | 311.6 µs | 537.6 µs | 2.214 ms | 8.958 ms |
| gammainv | 9.5 | 246.8 µs | 450.4 µs | 905.7 µs | 1.398 ms | 4.615 ms | 23.062 ms |
| gammainv_m1 | 2 | 246.3 µs | 476.2 µs | 955.7 µs | 1.440 ms | 4.653 ms | 17.684 ms |
| hacovercos | 0.7 | 2.2 µs | 4.4 µs | 7.2 µs | 14.2 µs | 42.8 µs | 135.8 µs |
| hacoversin | 0.7 | 2.3 µs | 4.3 µs | 7.0 µs | 13.6 µs | 42.9 µs | 136.0 µs |
| harmonic_poly | 2, 0.7 | 1.5 µs | 1.6 µs | 1.8 µs | 2.5 µs | 4.0 µs | 7.4 µs |
| havercos | 0.7 | 1.8 µs | 3.5 µs | 7.0 µs | 11.0 µs | 43.5 µs | 136.5 µs |
| haversin | 0.7 | 1.9 µs | 3.6 µs | 7.6 µs | 11.7 µs | 48.3 µs | 137.2 µs |
| hermite_Hn | 2, 0.7 | 803.6 ns | 979.6 ns | 1.0 µs | 1.2 µs | 2.5 µs | 4.4 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 20.1 µs | 45.7 µs | 70.4 µs | 127.3 µs | 562.1 µs | 2.705 ms |
| hypot | 0.7, 1.2 | 276.2 ns | 550.7 ns | 758.0 ns | 1.1 µs | 2.5 µs | 6.2 µs |
| imag_part | 0.7 | 5.7 ns | 6.4 ns | 6.1 ns | 5.7 ns | 6.7 ns | 6.2 ns |
| inv | 0.7 | 149.0 ns | 227.6 ns | 331.4 ns | 487.5 ns | 1.5 µs | 4.6 µs |
| invE1 | 0.25 | 71.4 µs | 140.4 µs | 247.3 µs | 335.9 µs | 1.125 ms | 4.861 ms |
| invEi | 1 | 67.7 µs | 130.0 µs | 242.0 µs | 298.8 µs | 1.380 ms | 4.490 ms |
| invLi | 1 | 114.8 µs | 220.8 µs | 294.5 µs | 561.8 µs | 2.463 ms | 9.069 ms |
| invsinc | 0.5 | 27.9 µs | 41.4 µs | 70.5 µs | 83.9 µs | 378.9 µs † | 727.8 µs |
| invzetah_a | 1, 2 | 390.4 µs | 856.6 µs | 1.367 ms | 2.441 ms | 7.093 ms | 25.289 ms |
| invzetah_s | 1, 1.5 | 5.835 ms | 9.297 ms | 10.294 ms | 18.909 ms | 70.656 ms | 299.003 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 33.1 µs | 49.1 µs | 63.4 µs | 68.9 µs | 245.1 µs | 777.6 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.8 µs | 1.6 µs | 1.6 µs | 1.9 µs | 2.0 µs | 1.9 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 111.5 µs | 283.6 µs | 458.7 µs | 580.1 µs | 1.782 ms | 5.986 ms |
| lambert_S (unit-circle base) | 0.001 | 13.824 ms | 22.591 ms | 52.466 ms | 69.505 ms | 210.550 ms | 690.205 ms |
| lambert_W0 | 0.7 | 21.7 µs | 35.6 µs | 50.0 µs | 108.1 µs | 218.7 µs | 600.6 µs |
| lambert_Wm1 | -0.2 | 21.1 µs | 39.2 µs | 53.9 µs | 95.0 µs | 261.8 µs | 640.1 µs |
| lambert_Wn | 1, 0.7 | 41.8 µs | 96.3 µs | 112.4 µs | 209.5 µs | 527.6 µs | 1.293 ms |
| lauricella_F | 0.5, 0.3, 2.5 | 656.0 µs | 1.319 ms | 2.365 ms | 4.200 ms | 12.482 ms | 54.206 ms |
| ldexp | 1.23456789, 3 | 60.7 ns | 50.0 ns | 50.5 ns | 57.1 ns | 65.2 ns | 74.6 ns |
| legendre_chi | 2, 0.7 | 136.7 µs | 219.3 µs | 411.4 µs | 651.2 µs | 2.125 ms | 10.737 ms |
| lerch_phi | 0.3, 2, 1.4 | 60.9 µs | 1.5 µs | 1.5 µs | 1.8 µs | 1.7 µs | 1.8 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 22.1 µs | 33.8 µs † | 22.2 µs | 21.8 µs | 24.7 µs | 25.0 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 25.4 µs | 20.3 µs | 21.7 µs | 21.2 µs | 31.3 µs | 24.4 µs |
| lg | 2.345678 | 2.5 µs | 5.0 µs | 6.4 µs | 9.5 µs | 34.4 µs | 131.4 µs |
| lgamma | 2.345 | 33.1 µs | 69.1 µs | 133.4 µs | 205.7 µs | 803.4 µs | 3.540 ms |
| lgammainv | 1 | 216.8 µs | 482.8 µs | 934.1 µs | 1.640 ms | 4.078 ms | 16.651 ms |
| lgammainv_m1 | 1 | 241.4 µs | 495.4 µs | 904.4 µs | 1.378 ms | 5.221 ms | 19.257 ms |
| ln | 2.345678 | 2.5 µs | 3.6 µs | 6.1 µs | 10.6 µs | 29.6 µs | 123.0 µs |
| log | 2.345678 | 2.3 µs | 3.9 µs | 6.2 µs | 10.0 µs | 30.2 µs | 120.7 µs |
| log10 | 2.345678 | 2.6 µs | 4.1 µs | 6.4 µs | 9.8 µs | 31.6 µs | 123.7 µs |
| log1p | 0.7 | 2.8 µs | 4.8 µs | 10.3 µs | 12.1 µs | 37.7 µs | 112.3 µs |
| log2 | 2.345678 | 2.4 µs | 4.0 µs | 6.4 µs | 9.7 µs | 33.7 µs | 118.3 µs |
| logbeta | 2.3, 4.5 | 97.6 µs | 193.2 µs | 378.2 µs | 507.8 µs | 2.205 ms | 10.401 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 72.9 µs | 181.5 µs | 269.6 µs | 503.6 µs | 2.263 ms | 9.668 ms |
| lommel_S | 0.5, 0.7, 1.2 | 28.2 µs | 58.8 µs | 94.1 µs | 400.6 µs | 1.678 ms | 6.707 ms |
| mul | 0.7, 0.7 | 68.3 ns | 102.7 ns | 150.6 ns | 234.3 ns | 549.4 ns | 1.5 µs |
| mul_long | 17, 3 | 254.7 ns | 238.2 ns | 229.3 ns | 228.6 ns | 237.0 ns | 254.6 ns |
| mul_pow10 | 1.23456789, 3 | 110.0 ns | 104.8 ns | 100.9 ns | 109.2 ns | 135.2 ns | 202.2 ns |
| neg | 0.7 | 12.5 ns | 15.2 ns | 15.0 ns | 18.3 ns | 19.3 ns | 30.6 ns |
| normal_cdf | 0.7 | 4.4 µs | 11.2 µs | 28.5 µs | 72.9 µs | 275.6 µs | 1.364 ms |
| normal_logpdf | 0.7 | 123.4 ns | 170.1 ns | 212.7 ns | 287.0 ns | 709.2 ns | 1.5 µs |
| normal_logpdfinv | -2 | 340.5 ns | 469.0 ns | 986.8 ns | 1.1 µs | 1.9 µs | 3.8 µs |
| normal_pdf | 0.7 | 2.8 µs | 5.9 µs | 9.6 µs | 13.6 µs | 49.6 µs | 94.8 µs |
| normal_pdfinv | 0.125 | 1.1 µs | 1.5 µs | 1.5 µs | 1.6 µs | 2.6 µs | 4.8 µs |
| polygamma | 3, 2.345 | 44.9 µs | 161.4 µs | 254.5 µs | 404.0 µs | 1.428 ms | 5.392 ms |
| polylog | 2, 0.7 | 25.1 µs | 49.3 µs | 85.3 µs | 141.1 µs | 579.6 µs | 2.463 ms |
| polylog1 | 0.7 | 2.8 µs | 4.4 µs | 8.8 µs | 12.2 µs | 37.6 µs | 117.6 µs |
| polylog1inv | 0.5 | 2.5 µs | 4.4 µs | 6.1 µs | 9.3 µs | 24.8 µs | 46.1 µs |
| pow | 1.23456789, 3.5 | 748.9 ns | 2.1 µs | 3.3 µs | 5.2 µs | 15.8 µs | 46.1 µs |
| pow10 | 3 | 56.4 ns | 53.2 ns | 53.6 ns | 52.2 ns | 65.6 ns | 58.1 ns |
| pow_int | 1.23456789, 3 | 171.1 ns | 321.8 ns | 582.0 ns | 754.0 ns | 1.6 µs | 4.1 µs |
| pow_integer | 1.23456789, 3 | 159.7 ns | 301.3 ns | 578.1 ns | 748.2 ns | 1.7 µs | 4.1 µs |
| productlog | 0.7 | 23.6 µs | 37.5 µs | 50.8 µs | 94.9 µs | 205.5 µs | 535.0 µs |
| qdigamma | 0.5, 2.3 | 452.3 µs | 938.2 µs | 1.955 ms | 2.897 ms | 11.877 ms | 62.292 ms |
| real_part | 0.7 | 15.5 ns | 24.4 ns | 18.0 ns | 22.2 ns | 28.4 ns | 36.6 ns |
| rect | 0.7 | 25.3 ns | 25.1 ns | 23.6 ns | 28.2 ns | 28.5 ns | 24.6 ns |
| root | 1.2345, 3 | 1.2 µs | 1.6 µs | 1.5 µs | 2.2 µs | 4.1 µs | 9.1 µs |
| round | 0.7 | 27.5 ns | 27.3 ns | 32.0 ns | 26.3 ns | 32.1 ns | 25.9 ns |
| roundn | 1.23456789, 3 | 327.7 ns | 338.4 ns | 446.0 ns | 395.8 ns | 539.2 ns | 770.4 ns |
| rounds | 1.23456789, 3 | 583.3 ns | 610.2 ns | 615.9 ns | 591.5 ns | 1.0 µs | 1.2 µs |
| sec | 0.7 | 2.2 µs | 4.1 µs | 6.8 µs | 13.6 µs | 43.6 µs | 125.3 µs |
| sech | 0.7 | 2.3 µs | 3.9 µs | 7.0 µs | 13.6 µs | 43.7 µs | 124.5 µs |
| sgn | 0.7 | 20.3 ns | 22.3 ns | 22.2 ns | 19.1 ns | 17.9 ns | 22.0 ns |
| sin | 0.567 | 2.1 µs | 4.5 µs | 7.3 µs | 12.7 µs | 45.5 µs | 137.0 µs |
| sinc | 0.7 | 3.7 µs | 6.3 µs | 9.6 µs | 15.9 µs | 44.8 µs | 137.0 µs |
| sincos | 0.7 | 2.1 µs | 4.1 µs | 7.1 µs | 16.0 µs | 39.5 µs | 147.2 µs |
| sinh | 0.7 | 2.1 µs | 5.3 µs | 7.8 µs | 14.9 µs | 36.8 µs | 123.5 µs |
| sinhcosh | 0.7 | 2.0 µs | 4.1 µs | 7.2 µs | 14.9 µs | 38.9 µs | 139.5 µs |
| sqr | 0.7 | 76.0 ns | 93.8 ns | 144.2 ns | 206.2 ns | 510.0 ns | 1.3 µs |
| sqrt | 1.23456789 | 182.0 ns | 383.1 ns | 487.6 ns | 565.8 ns | 1.4 µs | 2.7 µs |
| step | 0.7 | 16.2 ns | 17.5 ns | 18.0 ns | 18.9 ns | 21.9 ns | 21.4 ns |
| struve_H | 2, 0.7 | 12.0 µs | 23.5 µs | 45.2 µs | 76.4 µs | 319.8 µs | 1.286 ms |
| struve_L | 2, 0.7 | 11.2 µs | 24.0 µs | 46.1 µs | 74.3 µs | 307.7 µs | 1.342 ms |
| sub | 0.7, 0.7 | 23.9 ns | 24.6 ns | 24.8 ns | 28.1 ns | 30.4 ns | 39.6 ns |
| submul | 0.7, 0.7, 0.7 | 114.4 ns | 170.6 ns | 308.6 ns | 360.9 ns | 752.5 ns | 1.7 µs |
| tan | 0.7 | 2.7 µs | 4.8 µs | 8.1 µs | 18.2 µs | 43.8 µs | 132.9 µs |
| tanh | 0.7 | 2.5 µs | 5.0 µs | 8.5 µs | 17.8 µs | 38.6 µs | 121.1 µs |
| tetragamma | 2.345 | 35.6 µs | 122.0 µs | 182.5 µs | 330.6 µs | 1.002 ms | 3.954 ms |
| tetragammainv | -1 | 288.1 µs | 728.7 µs | 1.118 ms | 2.570 ms | 5.195 ms | 20.290 ms |
| tri | 0.7 | 105.9 ns | 118.6 ns | 116.7 ns | 138.1 ns | 138.0 ns | 177.8 ns |
| trigamma | 2.345 | 28.8 µs | 89.1 µs | 155.9 µs | 254.4 µs | 730.9 µs | 3.547 ms |
| trigammainv | 1 | 358.4 µs | 902.7 µs | 1.279 ms | 2.462 ms | 6.547 ms | 26.749 ms |
| vercos | 0.7 | 1.8 µs | 3.5 µs | 6.2 µs | 10.9 µs | 39.9 µs | 143.7 µs |
| versin | 0.7 | 1.7 µs | 3.4 µs | 7.4 µs | 10.4 µs | 62.3 µs † | 129.1 µs |
| zatahp | 2.3, 1.4 | 67.4 µs | 135.5 µs | 217.0 µs | 322.0 µs | 1.218 ms | 6.407 ms |
| zatahp (integer order) | -4, 0.75 | 53.3 µs | 104.7 µs | 152.3 µs | 256.2 µs | 673.3 µs | 2.537 ms |
| zeta | 2.345 | 164.8 µs | 243.4 µs | 546.6 µs | 971.9 µs | 3.773 ms | 14.817 ms |
| zeta_pair | 2.345 | 248.3 µs | 311.8 µs | 849.2 µs | 1.229 ms | 4.929 ms | 18.907 ms |
| zetah | 2.3, 1.4 | 40.0 µs | 73.1 µs | 149.3 µs | 166.5 µs | 552.0 µs | 2.498 ms |
| zetainv | 2 | 2.771 ms | 4.502 ms | 10.220 ms | 14.508 ms | 68.254 ms | 263.107 ms |
| zetainvn | 0, 1 | 5.952 ms | 16.004 ms | 34.690 ms | 60.365 ms | 268.834 ms | 1.244 s |
| zetap | 2.345 | 242.0 µs | 390.6 µs | 631.6 µs | 1.057 ms | 4.964 ms | 17.668 ms |
| zetapinv | -1 | 8.185 ms | 16.764 ms | 32.970 ms | 45.072 ms | 191.686 ms | 840.503 ms |

### `mpc`

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits |
|---|---|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 41.7 µs | 79.7 µs | 149.4 µs | 273.7 µs | 1.063 ms | 4.463 ms |
| Ei | 2.345678+0.125i | 39.0 µs | 82.9 µs | 157.0 µs | 272.4 µs | 875.7 µs | 4.393 ms |
| Li | 2.345+0.125i | 55.4 µs | 103.1 µs | 204.7 µs | 392.7 µs | 1.344 ms | 6.537 ms |
| abs | 0.7+0.125i | 367.7 ns | 569.7 ns | 795.3 ns | 850.3 ns | 2.1 µs | 4.5 µs |
| acos | 0.7+0.125i | 13.6 µs | 22.4 µs | 28.1 µs | 41.9 µs | 109.8 µs | 388.1 µs |
| acosec | 2.345+0.125i | 26.9 µs | 38.3 µs | 60.5 µs | 87.6 µs | 292.8 µs | 967.9 µs |
| acosech | 0.7+0.125i | 13.0 µs | 19.0 µs | 31.1 µs | 41.6 µs | 116.5 µs | 452.6 µs |
| acosh | 2.345+0.125i | 11.4 µs | 17.5 µs | 28.7 µs | 43.2 µs | 102.0 µs | 413.0 µs |
| acot | 0.7+0.125i | 11.1 µs | 15.6 µs | 24.3 µs | 35.8 µs | 110.4 µs | 412.4 µs |
| acoth | 2.345+0.125i | 27.2 µs | 34.1 µs | 51.8 µs | 83.0 µs | 200.6 µs | 931.8 µs |
| add | 0.7+0.125i, 0.7+0.125i | 102.6 ns | 116.6 ns | 114.0 ns | 112.8 ns | 102.3 ns | 153.6 ns |
| add_long | 17+0.125i, 3 | 332.4 ns | 306.6 ns | 335.8 ns | 418.4 ns | 330.7 ns | 303.7 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 468.7 ns | 512.1 ns | 551.0 ns | 830.2 ns | 1.2 µs | 2.9 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 3.263 ms | 6.815 ms | 14.006 ms | 18.370 ms | 71.175 ms | 298.587 ms |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 4.626 ms | 9.023 ms | 16.841 ms | 22.770 ms | 74.844 ms | 339.089 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 4.828 ms | 9.408 ms | 14.580 ms | 25.810 ms | 92.219 ms | 336.007 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 4.739 ms | 8.992 ms | 17.419 ms | 24.838 ms | 101.715 ms | 438.141 ms |
| arccovercos | 0.5+0.125i | 10.6 µs | 18.4 µs | 22.6 µs | 34.8 µs | 111.2 µs | 396.5 µs |
| arccoversin | 0.5+0.125i | 9.1 µs | 15.7 µs | 25.0 µs | 37.3 µs | 100.7 µs | 394.5 µs |
| archacovercos | 0.5+0.125i | 27.5 µs | 40.0 µs | 52.3 µs | 78.5 µs | 183.7 µs | 588.4 µs |
| archacoversin | 0.5+0.125i | 27.4 µs | 38.2 µs | 55.6 µs | 89.8 µs | 181.2 µs | 586.1 µs |
| archavercos | 0.5+0.125i | 29.6 µs | 44.1 µs | 61.6 µs | 95.9 µs | 195.7 µs | 564.8 µs |
| archaversin | 0.5+0.125i | 30.2 µs | 41.3 µs | 59.4 µs | 81.4 µs | 186.8 µs | 600.0 µs |
| arcvercos | 0.5+0.125i | 10.9 µs | 20.3 µs | 25.7 µs | 43.6 µs | 113.9 µs | 387.1 µs |
| arcversin | 0.5+0.125i | 13.7 µs | 17.5 µs | 23.1 µs | 35.1 µs | 103.5 µs | 400.9 µs |
| arg | 0.7+0.125i | 3.5 µs | 8.0 µs | 12.6 µs | 16.5 µs | 66.0 µs | 232.0 µs |
| asec | 2.345+0.125i | 26.9 µs | 45.7 µs | 90.4 µs | 108.9 µs | 257.4 µs | 1.021 ms |
| asech | 0.7+0.125i | 11.2 µs | 20.0 µs | 24.6 µs | 40.7 µs | 103.9 µs | 381.2 µs |
| asin | 0.7+0.125i | 9.9 µs | 22.2 µs | 28.2 µs | 40.7 µs | 117.5 µs | 413.6 µs |
| asinh | 0.7+0.125i | 11.0 µs | 23.2 µs | 31.7 µs | 51.3 µs | 142.8 µs | 405.4 µs |
| atan | 0.7+0.125i | 11.1 µs | 18.4 µs | 24.7 µs | 37.7 µs | 110.5 µs | 446.5 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 34.7 µs | 50.1 µs | 74.1 µs | 98.1 µs | 274.5 µs | 798.8 µs |
| atanh | 0.7+0.125i | 9.0 µs | 17.7 µs | 21.5 µs | 32.6 µs | 104.9 µs | 388.9 µs |
| bessel_I | 2, 0.7+0.125i | 59.8 µs | 122.2 µs | 184.2 µs | 259.4 µs | 863.0 µs | 3.562 ms |
| bessel_J | 2, 0.7+0.125i | 58.6 µs | 149.7 µs † | 163.9 µs | 345.1 µs | 854.3 µs | 3.806 ms |
| bessel_K | 2, 0.7+0.125i | 158.9 µs | 331.7 µs | 480.1 µs | 1.020 ms | 2.723 ms | 10.629 ms |
| bessel_Y | 2, 0.7+0.125i | 175.4 µs | 347.2 µs | 466.5 µs | 963.2 µs | 2.741 ms | 10.622 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 408.1 µs | 671.5 µs | 1.084 ms | 1.919 ms | 6.056 ms | 24.358 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 448.1 µs | 786.9 µs | 1.115 ms | 1.858 ms | 4.722 ms | 18.502 ms |
| binomial | 5+0.125i, 2+0.125i | 59.2 µs | 55.2 µs | 62.8 µs | 66.5 µs | 91.7 µs | 157.1 µs |
| ceil | 0.7+0.125i | 61.6 ns | 62.4 ns | 55.6 ns | 61.3 ns | 65.1 ns | 60.9 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.3 µs | 2.5 µs | 2.7 µs | 2.3 µs | 4.0 µs | 6.6 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.4 µs | 2.4 µs | 2.4 µs | 2.5 µs | 4.9 µs | 6.9 µs |
| circ | 0.7 | 104.9 ns | 120.3 ns | 105.8 ns | 108.4 ns | 111.4 ns | 126.8 ns |
| clausen | 3, 0.7+0.125i | 74.3 µs | 161.7 µs | 300.5 µs | 520.7 µs | 1.817 ms | 9.189 ms |
| clausen2 | 0.7+0.125i | 53.8 µs | 111.1 µs | 208.6 µs | 336.0 µs | 1.415 ms | 6.523 ms |
| clausen2inv | 0.5+0.125i | 344.3 µs | 564.9 µs | 1.015 ms | 1.095 ms | 3.521 ms | 14.488 ms |
| conj | 0.7+0.125i | 56.9 ns | 60.4 ns | 62.2 ns | 59.5 ns | 64.7 ns | 76.6 ns |
| cos | 0.7+0.125i | 5.1 µs | 9.3 µs | 14.3 µs | 21.7 µs | 62.8 µs | 214.0 µs |
| cosec | 0.7+0.125i | 6.5 µs | 11.3 µs | 16.4 µs | 24.1 µs | 64.3 µs | 210.7 µs |
| cosech | 0.7+0.125i | 6.1 µs | 12.1 µs | 15.9 µs | 22.9 µs | 69.3 µs | 220.5 µs |
| cosh | 0.7+0.125i | 5.5 µs | 9.6 µs | 14.9 µs | 23.7 µs | 71.4 µs | 208.6 µs |
| cot | 0.7+0.125i | 10.0 µs | 12.7 µs | 17.9 µs | 29.3 µs | 73.4 µs | 232.8 µs |
| coth | 0.7+0.125i | 7.8 µs | 12.1 µs | 18.7 µs | 27.6 µs | 82.5 µs | 225.3 µs |
| covercos | 0.7+0.125i | 5.1 µs | 9.5 µs | 15.2 µs | 21.7 µs | 61.3 µs | 187.4 µs |
| coversin | 0.7+0.125i | 5.0 µs | 10.0 µs | 14.6 µs | 22.1 µs | 67.8 µs | 187.0 µs |
| cubrt | 0.7+0.125i | 29.3 µs | 59.1 µs | 89.6 µs | 131.1 µs | 357.3 µs | 1.391 ms |
| digamma | 2.345+0.125i | 144.5 µs | 314.9 µs | 632.4 µs | 617.4 µs | 2.164 ms | 7.754 ms |
| digammainv | 1+0.125i | 5.427 ms | 7.434 ms | 8.572 ms | 9.650 ms | 20.465 ms | 56.978 ms |
| dilog | 0.7+0.125i | 52.1 µs | 112.6 µs | 178.1 µs | 278.9 µs | 840.6 µs | 4.782 ms |
| diloginv | 0.5+0.125i | 3.432 ms | 4.560 ms | 5.939 ms | 6.361 ms | 12.378 ms | 36.565 ms |
| div | 0.7+0.125i, 0.7+0.125i | 744.1 ns | 775.2 ns | 964.4 ns | 1.2 µs | 4.8 µs | 12.0 µs † |
| erf | 0.7+0.125i | 42.9 µs | 84.8 µs | 184.9 µs | 270.8 µs | 990.0 µs | 4.487 ms |
| erfc | 0.7+0.125i | 44.9 µs | 88.1 µs | 185.2 µs | 297.1 µs | 1.043 ms | 4.845 ms |
| erfcinv | 0.5+0.125i | 168.5 µs | 347.6 µs | 671.6 µs | 775.8 µs | 2.362 ms | 10.172 ms |
| erfinv | 0.5+0.125i | 154.9 µs | 362.1 µs | 657.9 µs | 770.8 µs | 2.321 ms | 10.498 ms |
| exp | 1.23456789+0.125i | 7.8 µs | 10.4 µs | 14.6 µs | 54.1 µs † | 56.5 µs | 137.5 µs |
| exp10 | 0.7+0.125i | 15.9 µs | 26.6 µs | 41.0 µs | 69.8 µs | 187.0 µs | 579.6 µs |
| exp2 | 0.7+0.125i | 17.6 µs | 23.7 µs | 36.4 µs | 62.1 µs | 172.2 µs | 482.8 µs |
| expm1 | 0.7+0.125i | 7.4 µs | 10.5 µs | 14.6 µs | 23.2 µs | 60.2 µs | 146.1 µs |
| factorialinv | 2+0.125i | 2.197 ms | 2.923 ms | 3.579 ms | 5.690 ms | 19.273 ms | 69.033 ms |
| floor | 0.7+0.125i | 55.3 ns | 68.3 ns | 66.4 ns | 58.7 ns | 66.2 ns | 73.8 ns |
| gamma | 2.345+0.125i | 134.1 µs | 217.3 µs | 382.2 µs | 516.0 µs | 2.327 ms | 10.833 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 388.1 µs | 585.1 µs | 885.9 µs | 1.522 ms | 5.724 ms | 24.678 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 315.3 µs | 652.1 µs | 997.1 µs | 1.647 ms | 6.134 ms | 24.707 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 152.3 µs | 297.3 µs | 550.8 µs | 915.3 µs | 3.590 ms | 36.349 ms |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 324.1 µs | 552.9 µs | 1.013 ms | 1.930 ms | 5.714 ms | 29.013 ms |
| gammainv | 9.5+0.125i | 1.800 ms | 2.978 ms | 3.331 ms | 5.213 ms | 17.750 ms | 80.633 ms |
| gammainv_m1 | 2+0.125i | 2.211 ms | 2.842 ms | 3.789 ms | 5.464 ms | 20.259 ms | 81.293 ms |
| hacovercos | 0.7+0.125i | 5.8 µs | 9.0 µs | 13.8 µs | 21.8 µs | 59.4 µs | 200.1 µs |
| hacoversin | 0.7+0.125i | 5.9 µs | 8.5 µs | 17.0 µs | 23.5 µs | 58.8 µs | 167.8 µs |
| harmonic_poly | 2, 0.7+0.125i | 5.5 µs | 5.2 µs | 6.8 µs | 6.5 µs | 7.9 µs | 11.6 µs |
| havercos | 0.7+0.125i | 5.9 µs | 11.0 µs | 17.8 µs | 21.1 µs | 74.1 µs | 199.0 µs |
| haversin | 0.7+0.125i | 6.5 µs | 10.5 µs | 15.9 µs | 21.1 µs | 77.4 µs | 168.7 µs |
| hermite_Hn | 2, 0.7+0.125i | 2.6 µs | 2.2 µs | 2.4 µs | 2.5 µs | 3.8 µs | 6.2 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 45.1 µs | 78.6 µs | 142.6 µs | 233.4 µs | 896.5 µs | 3.152 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 1.1 µs | 1.4 µs | 1.6 µs | 1.9 µs | 3.5 µs | 6.4 µs |
| imag_part | 0.7+0.125i | 67.9 ns | 64.9 ns | 61.2 ns | 65.3 ns | 58.2 ns | 86.3 ns |
| inv | 0.7+0.125i | 965.9 ns | 1.0 µs | 1.3 µs | 1.7 µs | 3.3 µs | 9.7 µs |
| invE1 | 0.25+0.125i | 481.7 µs | 1.200 ms | 1.952 ms | 3.656 ms | 14.702 ms | 80.830 ms |
| invEi | 1+0.125i | 350.0 µs | 905.1 µs | 1.637 ms | 2.979 ms | 13.142 ms | 62.947 ms |
| invLi | 1+0.125i | 408.5 µs | 1.017 ms | 1.526 ms | 3.084 ms | 13.645 ms | 64.919 ms |
| invsinc | 0.5+0.125i | 2.612 ms | 4.257 ms | 6.152 ms | 10.752 ms | 28.909 ms | 96.580 ms |
| invzetah_a | 1+0.125i, 2 | 16.164 ms | 22.306 ms | 29.034 ms | 38.985 ms | 81.659 ms | 231.881 ms |
| invzetah_s | 1+0.125i, 1.5 | 67.483 ms | 67.533 ms | 99.478 ms | 114.954 ms | 256.916 ms | 963.792 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 182.6 µs | 320.1 µs | 504.4 µs | 647.5 µs | 1.962 ms | 7.278 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 9.4 µs | 10.4 µs | 9.4 µs | 9.9 µs | 10.1 µs | 12.1 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 393.0 µs | 1.004 ms | 1.643 ms | 2.421 ms | 8.658 ms | 27.634 ms |
| lambert_S (unit-circle base) | 0.001 | 11.621 ms | 26.442 ms | 57.253 ms | 70.918 ms | 215.820 ms | 732.951 ms |
| lambert_W0 | 0.7+0.125i | 40.9 µs | 87.4 µs | 106.3 µs | 188.7 µs | 451.6 µs | 1.075 ms |
| lambert_Wm1 | -0.2+0.125i | 41.1 µs | 95.0 µs | 116.2 µs | 225.0 µs | 461.8 µs | 1.235 ms |
| lambert_Wn | 1, 0.7+0.125i | 54.8 µs | 100.9 µs | 125.7 µs | 227.0 µs | 571.5 µs | 1.333 ms |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 2.608 ms | 4.425 ms | 9.526 ms | 17.172 ms | 61.217 ms | 249.174 ms |
| ldexp | 1.23456789+0.125i, 3 | 472.4 ns | 494.3 ns | 520.5 ns | 505.8 ns | 594.4 ns | 665.1 ns |
| legendre_chi | 2, 0.7+0.125i | 257.5 µs | 475.8 µs | 869.9 µs | 1.261 ms | 4.949 ms | 26.033 ms |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 149.2 µs | 1.9 µs | 2.1 µs | 2.1 µs | 2.1 µs | 2.1 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 42.9 µs | 37.8 µs | 42.4 µs | 42.2 µs | 47.2 µs | 48.3 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 115.5 µs | 216.5 µs | 345.5 µs | 537.2 µs | 4.183 ms | 2.2 µs |
| lg | 2.345678+0.125i | 10.3 µs | 14.3 µs | 25.4 µs | 38.3 µs | 115.4 µs | 344.0 µs |
| lgamma | 2.345+0.125i | 117.8 µs | 203.2 µs | 518.5 µs | 620.6 µs | 2.120 ms | 9.548 ms |
| lgammainv | 1+0.125i | 1.780 ms | 2.822 ms | 4.606 ms | 5.949 ms | 21.396 ms | 79.390 ms |
| lgammainv_m1 | 1+0.125i | 1.776 ms | 2.775 ms | 4.287 ms | 6.386 ms | 20.440 ms | 79.072 ms |
| ln | 2.345678+0.125i | 8.3 µs | 13.8 µs | 37.5 µs † | 36.9 µs | 119.7 µs | 356.7 µs |
| log | 2.345678+0.125i | 9.4 µs | 13.8 µs | 27.4 µs | 38.4 µs | 113.5 µs | 342.2 µs |
| log10 | 2.345678+0.125i | 10.9 µs | 14.5 µs | 27.5 µs | 38.3 µs | 116.9 µs | 358.6 µs |
| log1p | 0.7+0.125i | 13.0 µs | 17.6 µs | 31.8 µs | 50.4 µs | 123.5 µs | 338.8 µs |
| log2 | 2.345678+0.125i | 8.4 µs | 14.2 µs | 23.6 µs | 41.5 µs | 120.3 µs | 376.4 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 353.0 µs | 641.3 µs | 1.331 ms | 1.872 ms | 6.241 ms | 21.563 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 507.3 µs | 793.3 µs | 1.421 ms | 2.217 ms | 5.535 ms | 16.975 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 230.7 µs | 518.9 µs | 1.115 ms | 1.550 ms | 7.174 ms | 27.242 ms |
| mul | 0.7+0.125i, 0.7+0.125i | 324.6 ns | 409.7 ns | 554.3 ns | 665.6 ns | 1.2 µs | 2.7 µs |
| mul_long | 17+0.125i, 3 | 499.6 ns | 484.9 ns | 377.6 ns | 431.1 ns | 458.9 ns | 463.5 ns |
| mul_pow10 | 1.23456789+0.125i, 3 | 242.7 ns | 244.8 ns | 261.1 ns | 288.4 ns | 294.4 ns | 360.3 ns |
| neg | 0.7+0.125i | 48.8 ns | 60.6 ns | 56.1 ns | 55.5 ns | 71.2 ns | 69.9 ns |
| normal_cdf | 0.7+0.125i | 41.3 µs | 77.9 µs | 162.4 µs | 278.0 µs | 1.012 ms | 4.366 ms |
| normal_logpdf | 0.7+0.125i | 959.7 ns | 961.3 ns | 1.1 µs | 1.1 µs | 2.0 µs | 3.3 µs |
| normal_logpdfinv | -2+0.125i | 1.5 µs | 2.1 µs | 2.3 µs | 2.8 µs | 5.9 µs | 13.3 µs |
| normal_pdf | 0.7+0.125i | 7.1 µs | 11.1 µs | 18.8 µs | 31.3 µs | 87.4 µs | 229.1 µs |
| normal_pdfinv | 0.125+0.125i | 2.5 µs | 3.4 µs | 3.6 µs | 4.5 µs | 8.4 µs | 16.2 µs |
| polygamma | 3, 2.345+0.125i | 186.8 µs | 364.0 µs | 741.9 µs | 851.1 µs | 4.999 ms | 20.718 ms |
| polylog | 2, 0.7+0.125i | 66.5 µs | 122.1 µs | 172.5 µs | 292.8 µs | 1.141 ms | 4.353 ms |
| polylog1 | 0.7+0.125i | 11.0 µs | 19.3 µs | 26.3 µs | 39.0 µs | 120.0 µs | 364.7 µs |
| polylog1inv | 0.5+0.125i | 7.0 µs | 9.8 µs | 12.5 µs | 17.9 µs | 27.5 µs | 53.3 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 20.4 µs | 36.0 µs | 52.2 µs | 78.9 µs | 247.3 µs | 663.5 µs |
| pow10 | 3 | 88.8 ns | 79.2 ns | 80.2 ns | 73.6 ns | 91.4 ns | 80.6 ns |
| pow_int | 1.23456789+0.125i, 3 | 1.0 µs | 1.2 µs | 1.6 µs | 1.9 µs | 4.5 µs | 9.4 µs |
| pow_integer | 1.23456789+0.125i, 3 | 910.2 ns | 1.1 µs | 1.4 µs | 1.8 µs | 4.6 µs | 9.4 µs |
| productlog | 0.7+0.125i | 40.0 µs | 77.9 µs | 97.8 µs | 195.8 µs | 502.4 µs | 1.170 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 2.857 ms | 7.107 ms | 11.852 ms | 20.491 ms | 89.571 ms | 395.431 ms |
| real_part | 0.7+0.125i | 82.8 ns | 64.0 ns | 66.7 ns | 72.2 ns | 81.3 ns | 99.2 ns |
| rect | 0.7 | 108.9 ns | 97.4 ns | 105.8 ns | 123.7 ns | 120.3 ns | 120.5 ns |
| root | 1.2345+0.125i, 3 | 41.1 µs | 59.4 µs | 109.3 µs | 179.9 µs | 530.7 µs | 1.368 ms |
| round | 0.7+0.125i | 60.3 ns | 59.1 ns | 59.0 ns | 69.5 ns | 73.5 ns | 68.8 ns |
| roundn | 1.23456789+0.125i, 3 | 434.9 ns | 434.2 ns | 514.5 ns | 525.5 ns | 707.8 ns | 981.2 ns |
| rounds | 1.23456789+0.125i, 3 | 1.2 µs | 1.4 µs | 1.4 µs | 1.1 µs | 1.4 µs | 1.7 µs |
| sec | 0.7+0.125i | 6.1 µs | 9.9 µs | 17.7 µs | 27.0 µs | 73.4 µs | 206.5 µs |
| sech | 0.7+0.125i | 6.2 µs | 12.0 µs | 18.2 µs | 22.1 µs | 63.2 µs | 196.2 µs |
| sgn | 0.7 | 61.0 ns | 73.7 ns | 62.0 ns | 55.3 ns | 63.6 ns | 66.1 ns |
| sin | 0.567+0.125i | 5.1 µs | 9.0 µs | 14.4 µs | 22.8 µs | 59.2 µs | 182.1 µs |
| sinc | 0.7+0.125i | 9.1 µs | 17.0 µs | 21.5 µs | 38.1 µs | 111.1 µs | 307.6 µs |
| sincos | 0.7+0.125i | 5.2 µs | 10.7 µs | 13.3 µs | 21.8 µs | 63.2 µs | 181.2 µs |
| sinh | 0.7+0.125i | 5.0 µs | 10.3 µs | 15.4 µs | 20.8 µs | 61.7 µs | 190.4 µs |
| sinhcosh | 0.7+0.125i | 5.4 µs | 9.2 µs | 14.5 µs | 23.0 µs | 66.3 µs | 198.1 µs |
| sqr | 0.7+0.125i | 299.2 ns | 324.3 ns | 419.2 ns | 474.3 ns | 918.9 ns | 2.1 µs |
| sqrt | 1.23456789+0.125i | 1.3 µs | 2.0 µs | 1.7 µs | 2.5 µs | 5.8 µs | 14.0 µs |
| step | 0.7 | 112.2 ns | 99.1 ns | 100.6 ns | 102.0 ns | 114.1 ns | 107.0 ns |
| struve_H | 2, 0.7+0.125i | 113.9 µs | 119.7 µs | 196.6 µs | 274.7 µs | 1.130 ms | 4.362 ms |
| struve_L | 2, 0.7+0.125i | 101.6 µs | 125.3 µs | 202.1 µs | 290.9 µs | 1.130 ms | 5.107 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 80.9 ns | 79.6 ns | 88.1 ns | 93.8 ns | 101.6 ns | 109.5 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 514.7 ns | 527.7 ns | 553.0 ns | 786.1 ns | 1.3 µs | 3.4 µs |
| tan | 0.7+0.125i | 8.8 µs | 10.6 µs | 16.1 µs | 24.6 µs | 74.6 µs | 216.2 µs |
| tanh | 0.7+0.125i | 7.6 µs | 11.6 µs | 16.7 µs | 23.6 µs | 69.4 µs | 188.1 µs |
| tetragamma | 2.345+0.125i | 184.3 µs | 395.1 µs | 883.2 µs | 882.9 µs | 4.245 ms | 15.358 ms |
| tetragammainv | -1+0.125i | 8.287 ms | 8.444 ms | 10.439 ms | 12.609 ms | 35.456 ms | 103.860 ms |
| tri | 0.7 | 241.2 ns | 206.4 ns | 202.8 ns | 207.5 ns | 242.8 ns | 307.3 ns |
| trigamma | 2.345+0.125i | 141.5 µs | 374.1 µs | 617.4 µs | 678.3 µs | 2.821 ms | 11.449 ms |
| trigammainv | 1+0.125i | 6.514 ms | 8.223 ms | 11.179 ms | 13.656 ms | 24.798 ms | 80.488 ms |
| vercos | 0.7+0.125i | 5.3 µs | 9.1 µs | 13.9 µs | 24.9 µs | 64.6 µs | 188.2 µs |
| versin | 0.7+0.125i | 5.4 µs | 9.1 µs | 13.9 µs | 22.7 µs | 62.9 µs | 181.7 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 2.637 ms | 7.185 ms | 17.042 ms | 26.357 ms | 177.886 ms | 996.469 ms |
| zatahp (integer order) | -4, 0.75+0.125i | 1.357 ms | 3.628 ms | 7.580 ms | 15.371 ms | 80.890 ms | 455.550 ms |
| zeta | 2.345+0.125i | 309.0 µs | 403.2 µs | 969.4 µs | 1.758 ms | 7.631 ms | 36.293 ms |
| zeta_pair | 2.345+0.125i | 503.7 µs | 735.7 µs | 1.516 ms | 2.348 ms | 10.606 ms | 43.385 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 2.502 ms | 6.255 ms | 13.287 ms | 28.321 ms | 150.687 ms | 870.220 ms |
| zetainv | 2+0.125i | 36.108 ms | 42.083 ms | 60.536 ms | 80.855 ms | 220.417 ms | 839.597 ms |
| zetainvn | 0, 1 | 6.195 ms | 16.659 ms | 35.420 ms | 63.607 ms | 262.698 ms | 1.345 s |
| zetap | 2.345+0.125i | 483.4 µs | 667.4 µs | 1.330 ms | 2.405 ms | 9.867 ms | 47.864 ms |
| zetapinv | -1+0.125i | 106.003 ms | 116.650 ms | 158.397 ms | 184.140 ms | 396.010 ms | 1.431 s |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 16.3 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 42.1 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 65.9 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 29.0 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 14.6 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 50.6 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 30.4 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 36.4 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 27.8 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 198.0 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 141.8 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 258.8 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 230.7 ns |
| factorial | 5000 | 105.7 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 155.6 µs |
| fibonacci | 10000 | 3.7 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.3 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.7 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 58.2 µs |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 317.0 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.7 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 298.3 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 3.8 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 154.6 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 16.7 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.770 ms |
| partition | 5000 | 21.089 ms † |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 1.9 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 1.9 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 70.6 µs |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.828 ms |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 23.6 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 37.1 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 27.5 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 181.2 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 40.7 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 58.8 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 17.4 ns |

### number / unrestricted fraction

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 23.1 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.0 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.0 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 4.5 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 31.6 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 5.7 µs † |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 31.9 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.6 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.6 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 276.2 ns |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.0 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.1 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 419 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue tables above retain run 419. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 4.9 µs | 15.9 µs | 0.306× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 10.0 ns | 27.7 ns | 0.362× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 1.2 µs | 3.3 µs | 0.367× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 842.3 ns | 1.5 µs | 0.550× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 27.8 ns | 33.5 ns | 0.830× | 419 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 46.2 ns | 89.9 ns | 0.514× | 419 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 1.2 µs | 3.2 µs | 0.385× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 766.9 ns | 1.4 µs | 0.531× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 1.1 µs | 2.5 µs | 0.450× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 1.1 µs | 1.2 µs | 0.907× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 777.9 ns | 1.5 µs | 0.525× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 1.2 µs | 1.9 µs | 0.650× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 7.5 µs | 8.4 µs | 0.896× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 23.8 µs | 81.1 µs | 0.294× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 27.9 ns | 42.4 ns | 0.658× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 6.2 ns | 33.4 ns | 0.186× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 501.4 ns | 721.8 ns | 0.695× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 568.3 ns | 1.4 µs | 0.421× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 592.5 ns | 1.3 µs | 0.441× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 428.1 ns | 994.3 ns | 0.431× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 754.3 ns | 1.5 µs | 0.507× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 780.5 ns | 1.4 µs | 0.571× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 251.0 ns | 451.0 ns | 0.557× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 2.0 µs | 18.8 µs | 0.106× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 2.7 µs | 12.4 µs | 0.220× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 25.2 ns | 39.9 ns | 0.633× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 199.5 ns | 3.7 µs | 0.054× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 206.1 ns | 4.5 µs | 0.046× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 712.6 ns | 1.0 µs | 0.688× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 816.1 ns | 3.0 µs | 0.276× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 784.5 ns | 1.3 µs | 0.588× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 174.4 ns | 1.0 µs | 0.168× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 25.3 ns | 29.2 ns | 0.865× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 2.9 µs | 7.9 µs | 0.373× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 150.8 ns | 256.6 ns | 0.588× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 20.6 ns | 98.6 ns | 0.209× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 997.6 ns | 2.7 µs | 0.371× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 1.6 µs | 8.5 µs | 0.186× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 485.5 ns | 1.4 µs | 0.342× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 445.5 ns | 1.2 µs | 0.367× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 928.0 ns | 2.6 µs | 0.357× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 1.1 µs | 1.3 µs | 0.784× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 1.0 µs | 1.3 µs | 0.791× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 30.7 ns | 42.2 ns | 0.728× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 12.0 ns | 29.9 ns | 0.401× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 377.2 ns | 2.5 µs | 0.149× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 113.4 ns | 233.5 ns | 0.486× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 107.5 ns | 215.2 ns | 0.499× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 29.6 ns | 43.3 ns | 0.685× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 554.3 ns | 953.4 ns | 0.581× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 538.4 ns | 1.3 µs | 0.401× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 405.3 ns | 979.4 ns | 0.414× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 395.5 ns | 1.0 µs | 0.378× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 23.6 ns | 42.0 ns | 0.560× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 19.2 ns | 48.4 ns | 0.397× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 13.6 ns | 33.7 ns | 0.404× | 419 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 56.5 ns | 85.5 ns | 0.660× | 419 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 642.1 ns | 1.2 µs | 0.519× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 617.6 ns | 1.2 µs | 0.505× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 45.0 µs | 74.8 µs | 0.601× | 419 | 7/7 | MPFR 4.2.2; direct |

### qfloat (106 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 106 bits | 3.1 µs | 27.5 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| abs | 0.7 | 106 bits | 2.7 ns | 30.6 ns | 0.088× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 106 bits | 606.7 ns | 6.3 µs | 0.096× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 106 bits | 622.2 ns | 3.2 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| add | 0.7, 0.7 | 106 bits | 7.5 ns | 37.5 ns | 0.200× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 106 bits | 604.4 ns | 5.6 µs | 0.109× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 106 bits | 624.4 ns | 2.9 µs | 0.217× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 106 bits | 415.8 ns | 3.7 µs | 0.113× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 106 bits | 475.2 ns | 5.2 µs | 0.091× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 106 bits | 537.8 ns | 3.1 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_J | 2, 0.7 | 106 bits | 1.4 µs | 6.7 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_Y | 2, 0.7 | 106 bits | 14.2 µs | 14.3 µs | 0.994× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 106 bits | 4.9 µs | 120.2 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cos | 0.7 | 106 bits | 475.1 ns | 1.1 µs | 0.420× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 106 bits | 471.8 ns | 1.8 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosech | 0.7 | 106 bits | 714.1 ns | 1.7 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosh | 0.7 | 106 bits | 690.7 ns | 1.4 µs | 0.483× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 106 bits | 970.0 ns | 2.2 µs | 0.450× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 106 bits | 774.3 ns | 1.9 µs | 0.415× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 106 bits | 1.2 µs | 610.4 ns | 1.944× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 106 bits | 2.8 µs | 37.9 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| dilog | 0.7 | 106 bits | 5.9 µs | 24.6 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| div | 0.7, 0.7 | 106 bits | 14.5 ns | 64.8 ns | 0.224× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 106 bits | 1.3 µs | 6.7 µs | 0.188× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 106 bits | 1.4 µs | 7.6 µs | 0.183× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 106 bits | 599.7 ns | 1.4 µs | 0.422× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 106 bits | 16.4 ns | 34.8 ns | 0.472× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 106 bits | 1.6 µs | 14.6 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| hypot | 0.7, 1.2 | 106 bits | 137.4 ns | 323.8 ns | 0.424× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 106 bits | 483.1 ns | 14.6 µs | 0.033× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 106 bits | 3.1 µs | 15.6 µs | 0.199× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 106 bits | 467.4 ns | 2.9 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log | 2.345678 | 106 bits | 474.8 ns | 2.5 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log10 | 2.345678 | 106 bits | 512.4 ns | 13.3 µs | 0.039× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 106 bits | 7.3 ns | 53.6 ns | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| neg | 0.7 | 106 bits | 2.1 ns | 34.3 ns | 0.062× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 106 bits | 1.2 µs | 4.9 µs | 0.237× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 106 bits | 32.1 ns | 236.0 ns | 0.136× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 106 bits | 35.0 ns | 254.3 ns | 0.138× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 106 bits | 46.5 ns | 40.3 ns | 1.153× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 106 bits | 501.0 ns | 1.4 µs | 0.355× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 106 bits | 680.0 ns | 1.8 µs | 0.374× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 106 bits | 511.0 ns | 1.4 µs | 0.358× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 106 bits | 700.0 ns | 1.4 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqr | 0.7 | 106 bits | 6.4 ns | 47.4 ns | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqrt | 1.23456789 | 106 bits | 50.5 ns | 71.3 ns | 0.708× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 106 bits | 8.3 ns | 36.1 ns | 0.230× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 106 bits | 1.0 µs | 1.9 µs | 0.547× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 106 bits | 730.2 ns | 1.5 µs | — | 419 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| zeta | 2.345 | 106 bits | 59.3 µs | 196.2 µs | 0.302× | 419 | 7/7 | MPFR 4.2.2; direct |

### qcomplex (106 bits) compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 106 bits | 1.6 µs | 27.6 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| acosh | 2.345+0.125i | 106 bits | 2.0 µs | 54.1 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| add | 0.7+0.125i, 0.7+0.125i | 106 bits | 18.9 ns | 81.7 ns | 0.231× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 106 bits | 1.5 µs | 25.2 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| asinh | 0.7+0.125i | 106 bits | 1.5 µs | 24.5 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| atan | 0.7+0.125i | 106 bits | 2.2 µs | 20.7 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| atanh | 0.7+0.125i | 106 bits | 1.3 µs | 17.6 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| conj | 0.7+0.125i | 106 bits | 4.4 ns | 72.3 ns | 0.061× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 106 bits | 1.6 µs | 14.2 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| cosh | 0.7+0.125i | 106 bits | 1.7 µs | 4.2 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| div | 0.7+0.125i, 0.7+0.125i | 106 bits | 137.7 ns | 4.9 µs | 0.028× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 106 bits | 1.6 µs | 5.1 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 106 bits | 86.0 ns | 1.2 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| lg | 2.345678+0.125i | 106 bits | 1.1 µs | 12.6 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| ln | 2.345678+0.125i | 106 bits | 935.1 ns | 8.0 µs | 0.117× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 106 bits | 1.2 µs | 8.0 µs | 0.151× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 106 bits | 1.1 µs | 12.1 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| mul | 0.7+0.125i, 0.7+0.125i | 106 bits | 56.5 ns | 306.1 ns | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| neg | 0.7+0.125i | 106 bits | 5.8 ns | 66.3 ns | 0.087× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 106 bits | 3.2 µs | 19.9 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| pow_integer | 1.23456789+0.125i, 3 | 106 bits | 123.9 ns | 1.2 µs | 0.107× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 106 bits | 1.6 µs | 9.1 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sinh | 0.7+0.125i | 106 bits | 1.5 µs | 4.2 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sqr | 0.7+0.125i | 106 bits | 49.1 ns | 337.5 ns | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sqrt | 1.23456789+0.125i | 106 bits | 378.7 ns | 617.9 ns | 0.613× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 106 bits | 16.5 ns | 78.4 ns | 0.210× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 106 bits | 1.8 µs | 18.9 µs | 0.097× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 106 bits | 1.8 µs | 25.0 µs | — | 419 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 12.7 µs | 38.9 µs | 0.327× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 30.9 µs | 79.3 µs | 0.390× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 64.5 µs | 121.6 µs | 0.530× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 98.0 µs | 172.6 µs | 0.568× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 405.3 µs | 537.8 µs | 0.754× | 419 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.705 ms | 2.895 ms | 0.934× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 12.7 ns | 30.8 ns | 0.412× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 14.1 ns | 33.7 ns | 0.419× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 15.2 ns | 35.2 ns | 0.431× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 16.8 ns | 37.8 ns | 0.443× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 19.2 ns | 55.8 ns | 0.345× | 419 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 31.2 ns | 161.3 ns | 0.194× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 6.2 µs | 17.0 µs | 0.366× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 10.9 µs | 26.5 µs | 0.409× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 14.1 µs | 36.6 µs | 0.386× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 20.4 µs | 52.8 µs | 0.386× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 64.7 µs | 110.9 µs | 0.583× | 419 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 229.1 µs | 332.1 µs | 0.690× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 2.7 µs | 5.2 µs | 0.511× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 5.4 µs | 9.5 µs | 0.567× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 9.1 µs | 14.3 µs | 0.637× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 14.4 µs | 17.9 µs | 0.803× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 34.5 µs | 44.5 µs | 0.776× | 419 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 115.1 µs | 144.4 µs | 0.797× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 27.2 ns | 66.0 ns | 0.412× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 28.6 ns | 67.5 ns | 0.423× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 39.8 ns | 73.5 ns | 0.542× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 39.0 ns | 84.8 ns | 0.459× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 48.5 ns | 117.9 ns | 0.411× | 419 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 58.7 ns | 229.8 ns | 0.255× | 419 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 118.5 ns | 154.4 ns | 0.767× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 182.0 ns | 206.0 ns | 0.884× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 318.2 ns | 370.8 ns | 0.858× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 395.5 ns | 419.9 ns | 0.942× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 651.8 ns | 1.1 µs | 0.592× | 419 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 1.5 µs | 2.9 µs | 0.501× | 419 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 4.4 µs | 17.6 µs | 0.252× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 8.0 µs | 26.9 µs | 0.299× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 12.6 µs | 34.8 µs | 0.363× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 18.6 µs | 58.7 µs | 0.317× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 60.2 µs | 111.4 µs | 0.540× | 419 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 210.0 µs | 361.8 µs | 0.580× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 3.0 µs | 5.7 µs | 0.527× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 5.8 µs | 9.1 µs | 0.635× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 11.2 µs | 24.3 µs † | 0.462× † | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 12.9 µs | 17.4 µs | 0.743× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 36.4 µs | 43.9 µs | 0.828× | 419 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 105.8 µs | 109.5 µs | 0.966× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 3.7 µs | 14.2 µs | 0.258× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 7.9 µs | 21.7 µs | 0.365× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 18.1 µs † | 51.3 µs | 0.352× † | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 13.7 µs | 42.5 µs | 0.323× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 54.9 µs | 108.1 µs | 0.508× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 208.2 µs | 329.5 µs | 0.632× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 4.6 µs | 15.4 µs | 0.301× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 8.2 µs | 26.5 µs | 0.309× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 13.8 µs | 44.2 µs | 0.313× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 16.7 µs | 46.5 µs | 0.359× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 68.7 µs | 114.5 µs | 0.599× | 419 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 459.4 µs † | 411.5 µs | 1.116× † | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 2.9 µs | 5.8 µs | 0.493× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 5.0 µs | 9.7 µs | 0.517× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 10.1 µs | 13.9 µs | 0.724× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 17.1 µs | 20.2 µs | 0.846× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 35.3 µs | 47.8 µs | 0.739× | 419 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 116.4 µs | 118.1 µs | 0.986× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 4.6 µs | 6.6 µs | 0.701× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 11.9 µs | 17.1 µs | 0.698× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 25.9 µs | 32.2 µs | 0.803× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 40.4 µs | 52.8 µs | 0.766× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 158.6 µs | 188.8 µs | 0.840× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 804.7 µs | 1.024 ms | 0.786× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 25.1 µs | 30.9 µs | 0.811× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 53.6 µs | 75.5 µs | 0.709× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 84.6 µs | 139.6 µs | 0.606× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 148.7 µs | 217.6 µs | 0.683× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 470.7 µs | 798.0 µs | 0.590× | 419 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 1.910 ms | 3.731 ms | 0.512× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 87.4 µs | 119.5 µs | 0.731× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 193.9 µs | 294.8 µs | 0.658× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 431.3 µs | 750.9 µs | 0.574× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 591.7 µs | 899.3 µs | 0.658× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 1.975 ms | 3.242 ms | 0.609× | 419 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 11.483 ms | 14.892 ms | 0.771× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 25.6 ns | 46.8 ns | 0.548× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 26.8 ns | 49.6 ns | 0.540× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 24.2 ns | 56.7 ns | 0.426× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 26.9 ns | 46.6 ns | 0.578× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 27.2 ns | 58.3 ns | 0.467× | 419 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 24.2 ns | 134.8 ns | 0.179× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 15.2 ns | 33.5 ns | 0.454× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 18.1 ns | 34.4 ns | 0.527× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 17.6 ns | 34.6 ns | 0.509× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 21.6 ns | 42.0 ns | 0.515× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 26.7 ns | 44.5 ns | 0.601× | 419 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 38.4 ns | 143.5 ns | 0.267× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 2.0 µs | 2.4 µs | 0.822× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 4.0 µs | 5.0 µs | 0.805× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 7.6 µs | 8.1 µs | 0.936× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 12.0 µs | 14.0 µs | 0.862× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 46.7 µs | 42.2 µs | 1.108× | 419 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 126.7 µs | 174.0 µs | 0.728× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 2.4 µs | 3.3 µs | 0.733× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 4.8 µs | 6.1 µs | 0.790× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 8.3 µs | 12.2 µs | 0.679× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 13.4 µs | 17.6 µs | 0.760× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 38.9 µs | 48.7 µs | 0.798× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 145.6 µs | 195.4 µs | 0.745× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.3 µs | 3.5 µs | 0.652× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 5.4 µs | 6.4 µs | 0.845× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 9.7 µs | 10.0 µs | 0.969× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 14.6 µs | 18.7 µs | 0.780× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 39.5 µs | 51.0 µs | 0.775× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 138.7 µs | 212.0 µs | 0.654× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 2.1 µs | 2.9 µs | 0.730× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 4.2 µs | 5.8 µs | 0.724× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 7.8 µs | 10.4 µs | 0.749× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 12.3 µs | 18.2 µs | 0.677× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 34.9 µs | 53.3 µs | 0.656× | 419 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 136.0 µs | 197.4 µs | 0.689× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 2.5 µs | 3.9 µs | 0.636× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 5.1 µs | 7.1 µs | 0.718× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 8.2 µs | 12.4 µs | 0.660× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 15.9 µs | 19.9 µs | 0.802× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 40.5 µs | 50.5 µs | 0.802× | 419 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 145.4 µs | 191.2 µs | 0.760× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 2.6 µs | 3.6 µs | 0.724× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 5.1 µs | 6.3 µs | 0.813× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 9.3 µs | 13.3 µs | 0.702× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 13.9 µs | 18.4 µs | 0.758× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 43.3 µs | 61.6 µs | 0.702× | 419 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 134.3 µs | 219.8 µs | 0.611× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 828.9 ns | 1.1 µs | 0.758× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 955.6 ns | 1.1 µs | 0.885× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 1.3 µs | 1.4 µs | 0.933× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.5 µs | 2.0 µs | 0.790× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 3.1 µs | 4.0 µs | 0.762× | 419 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 8.1 µs | 9.5 µs | 0.854× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 28.9 µs | 113.0 µs | 0.256× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 66.7 µs | 284.3 µs | 0.235× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 117.1 µs | 587.0 µs | 0.199× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 219.8 µs | 1.057 ms | 0.208× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 737.1 µs | 4.627 ms | 0.159× | 419 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 3.161 ms | 25.389 ms | 0.125× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 24.9 µs | 111.4 µs | 0.223× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 55.4 µs | 266.5 µs | 0.208× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 93.1 µs | 487.7 µs | 0.191× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 166.7 µs | 972.8 µs | 0.171× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 583.6 µs | 4.718 ms | 0.124× | 419 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 2.956 ms | 21.106 ms | 0.140× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 47.5 ns | 293.0 ns | 0.162× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 43.6 ns | 509.8 ns | 0.085× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 54.1 ns | 1.1 µs | 0.050× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 50.3 ns | 1.3 µs | 0.038× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 61.2 ns | 4.3 µs | 0.014× | 419 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 64.7 ns | 10.4 µs | 0.006× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 13.9 µs | 18.3 µs | 0.762× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 23.2 µs | 42.1 µs | 0.552× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 40.6 µs | 71.7 µs | 0.566× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 79.2 µs | 114.4 µs | 0.693× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 326.0 µs | 553.1 µs | 0.589× | 419 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 1.440 ms | 2.001 ms | 0.720× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 13.2 µs | 27.8 µs † | 0.476× † | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 20.0 µs | 48.0 µs | 0.416× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 41.7 µs | 87.2 µs | 0.478× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 76.0 µs | 140.0 µs | 0.543× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 320.4 µs | 570.0 µs | 0.562× | 419 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.462 ms | 2.139 ms | 0.683× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.4 µs | 3.1 µs | 0.771× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 5.6 µs | 5.6 µs | 0.997× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 8.0 µs | 10.0 µs | 0.800× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 13.6 µs | 16.8 µs | 0.811× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 38.7 µs | 61.7 µs | 0.628× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 104.6 µs | 200.2 µs | 0.522× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 2.5 µs | 9.1 µs | 0.279× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 5.4 µs | 17.6 µs | 0.306× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 10.6 µs | 24.5 µs | 0.433× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 14.7 µs | 37.1 µs | 0.396× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 34.6 µs | 92.4 µs | 0.375× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 109.0 µs | 315.9 µs | 0.345× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 2.2 µs | 3.1 µs | 0.713× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 5.9 µs | 6.2 µs | 0.958× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 8.4 µs | 12.3 µs | 0.683× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 14.1 µs | 18.1 µs | 0.781× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 36.0 µs | 51.1 µs | 0.705× | 419 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 93.3 µs | 183.4 µs | 0.509× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 1.9 µs | 2.8 µs | 0.677× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 4.6 µs | 6.3 µs | 0.731× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 7.8 µs | 10.1 µs | 0.775× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 14.0 µs | 16.3 µs | 0.857× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 41.6 µs | 50.0 µs | 0.833× | 419 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 140.7 µs | 181.2 µs | 0.776× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 22.8 ns | 34.5 ns | 0.661× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 23.8 ns | 36.5 ns | 0.651× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 23.1 ns | 41.7 ns | 0.555× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 25.9 ns | 33.1 ns | 0.783× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 24.3 ns | 49.2 ns | 0.495× | 419 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 26.5 ns | 124.8 ns | 0.212× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 36.2 µs | 43.4 µs | 0.833× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 62.3 µs | 98.3 µs | 0.633× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 116.4 µs | 171.0 µs | 0.681× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 203.3 µs | 297.6 µs | 0.683× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 754.7 µs | 1.176 ms | 0.642× | 419 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.577 ms | 5.132 ms | 0.697× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 276.2 ns | 593.5 ns | 0.465× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 550.7 ns | 801.4 ns | 0.687× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 758.0 ns | 1.0 µs | 0.725× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.1 µs | 1.5 µs | 0.740× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.5 µs | 3.1 µs | 0.816× | 419 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 6.2 µs | 9.9 µs | 0.631× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 149.0 ns | 176.2 ns | 0.846× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 227.6 ns | 235.4 ns | 0.967× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 331.4 ns | 392.4 ns | 0.845× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 487.5 ns | 522.7 ns | 0.933× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 1.5 µs | 1.5 µs | 0.966× | 419 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 4.6 µs | 4.6 µs | 1.016× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 2.5 µs | 10.9 µs | 0.232× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 5.0 µs | 21.9 µs | 0.228× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 6.4 µs | 26.4 µs | 0.241× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 9.5 µs | 33.0 µs | 0.289× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 34.4 µs | 116.9 µs | 0.294× | 419 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 131.4 µs | 227.7 µs | 0.577× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 33.1 µs | 35.3 µs | 0.937× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 69.1 µs | 93.9 µs | 0.736× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 133.4 µs | 202.6 µs | 0.659× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 205.7 µs | 278.1 µs | 0.740× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 803.4 µs | 919.8 µs | 0.873× | 419 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 3.540 ms | 4.852 ms | 0.730× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 2.5 µs | 4.5 µs | 0.549× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 3.6 µs | 8.9 µs | 0.408× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 6.1 µs | 11.4 µs | 0.531× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 10.6 µs | 18.3 µs | 0.576× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 29.6 µs | 47.1 µs | 0.628× | 419 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 123.0 µs | 126.6 µs | 0.972× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 2.3 µs | 4.8 µs | 0.478× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 3.9 µs | 8.0 µs | 0.483× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 6.2 µs | 12.2 µs | 0.511× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 10.0 µs | 17.4 µs | 0.575× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 30.2 µs | 46.0 µs | 0.657× | 419 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 120.7 µs | 117.6 µs | 1.027× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 2.6 µs | 11.0 µs | 0.234× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 4.1 µs | 18.0 µs | 0.227× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 6.4 µs | 31.7 µs | 0.201× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 9.8 µs | 34.2 µs | 0.288× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 31.6 µs | 92.1 µs | 0.343× | 419 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 123.7 µs | 242.8 µs | 0.509× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 2.8 µs | 5.6 µs | 0.487× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 4.8 µs | 9.0 µs | 0.533× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 10.3 µs | 11.8 µs | 0.873× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 12.1 µs | 21.0 µs | 0.578× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 37.7 µs | 48.2 µs | 0.782× | 419 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 112.3 µs | 127.1 µs | 0.884× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 2.4 µs | 5.1 µs | 0.470× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 4.0 µs | 8.7 µs | 0.464× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 6.4 µs | 13.6 µs | 0.471× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 9.7 µs | 16.9 µs | 0.573× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 33.7 µs | 45.4 µs | 0.743× | 419 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 118.3 µs | 128.0 µs | 0.924× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 68.3 ns | 93.3 ns | 0.732× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 102.7 ns | 145.4 ns | 0.706× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 150.6 ns | 245.6 ns | 0.613× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 234.3 ns | 310.4 ns | 0.755× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 549.4 ns | 957.6 ns | 0.574× | 419 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 1.5 µs | 3.0 µs | 0.486× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 12.5 ns | 37.8 ns | 0.332× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 15.2 ns | 34.4 ns | 0.442× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 15.0 ns | 32.9 ns | 0.457× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 18.3 ns | 40.6 ns | 0.451× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 19.3 ns | 47.5 ns | 0.407× | 419 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 30.6 ns | 144.0 ns | 0.212× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 748.9 ns | 7.8 µs | 0.096× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 2.1 µs | 15.4 µs | 0.138× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 3.3 µs | 27.8 µs | 0.117× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 5.2 µs | 31.3 µs | 0.167× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 15.8 µs | 101.0 µs | 0.156× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 46.1 µs | 302.4 µs | 0.153× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 171.1 ns | 314.8 ns | 0.543× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 321.8 ns | 464.9 ns | 0.692× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 582.0 ns | 705.7 ns | 0.825× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 754.0 ns | 867.0 ns | 0.870× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 1.6 µs | 2.6 µs | 0.624× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 4.1 µs | 7.8 µs | 0.522× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 159.7 ns | 292.0 ns | 0.547× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 301.3 ns | 425.6 ns | 0.708× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 578.1 ns | 739.5 ns | 0.782× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 748.2 ns | 868.7 ns | 0.861× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 1.7 µs | 3.0 µs | 0.584× | 419 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 4.1 µs | 8.0 µs | 0.511× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 27.5 ns | 46.2 ns | 0.596× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 27.3 ns | 43.2 ns | 0.633× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 32.0 ns | 71.2 ns | 0.449× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 26.3 ns | 49.7 ns | 0.530× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 32.1 ns | 65.8 ns | 0.488× | 419 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 25.9 ns | 149.6 ns | 0.173× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 2.2 µs | 2.7 µs | 0.788× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 4.1 µs | 5.9 µs | 0.692× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 6.8 µs | 8.8 µs | 0.768× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 13.6 µs | 13.8 µs | 0.983× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 43.6 µs | 48.5 µs | 0.900× | 419 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 125.3 µs | 172.6 µs | 0.726× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 2.3 µs | 3.5 µs | 0.650× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 3.9 µs | 7.0 µs | 0.557× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 7.0 µs | 11.1 µs | 0.626× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 13.6 µs | 15.4 µs | 0.880× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 43.7 µs | 58.0 µs | 0.754× | 419 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 124.5 µs | 212.7 µs | 0.585× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 2.1 µs | 3.0 µs | 0.685× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 4.5 µs | 6.5 µs | 0.690× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 7.3 µs | 10.9 µs | 0.667× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 12.7 µs | 17.7 µs | 0.719× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 45.5 µs | 48.8 µs | 0.932× | 419 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 137.0 µs | 160.1 µs | 0.856× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 2.1 µs | 3.2 µs | 0.648× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 5.3 µs | 6.0 µs | 0.876× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 7.8 µs | 11.4 µs | 0.680× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 14.9 µs | 15.6 µs | 0.957× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 36.8 µs | 51.3 µs | 0.718× | 419 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 123.5 µs | 202.7 µs | 0.609× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 76.0 ns | 70.3 ns | 1.082× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 93.8 ns | 114.9 ns | 0.816× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 144.2 ns | 186.3 ns | 0.774× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 206.2 ns | 295.1 ns | 0.699× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 510.0 ns | 675.9 ns | 0.755× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.3 µs | 1.9 µs | 0.708× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 182.0 ns | 257.9 ns | 0.706× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 383.1 ns | 465.6 ns | 0.823× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 487.6 ns | 530.5 ns | 0.919× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 565.8 ns | 695.1 ns | 0.814× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 1.4 µs | 1.5 µs | 0.930× | 419 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 2.7 µs | 2.9 µs | 0.932× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 23.9 ns | 39.8 ns | 0.600× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 24.6 ns | 43.9 ns | 0.561× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 24.8 ns | 43.9 ns | 0.565× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 28.1 ns | 63.7 ns | 0.440× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 30.4 ns | 76.9 ns | 0.395× | 419 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 39.6 ns | 221.2 ns | 0.179× | 419 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 114.4 ns | 161.9 ns | 0.707× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 170.6 ns | 207.6 ns | 0.822× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 308.6 ns | 390.7 ns | 0.790× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 360.9 ns | 504.3 ns | 0.716× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 752.5 ns | 1.1 µs | 0.679× | 419 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 1.7 µs | 3.1 µs | 0.533× | 419 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 2.7 µs | 3.7 µs | 0.731× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 4.8 µs | 6.8 µs | 0.703× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 8.1 µs | 10.4 µs | 0.776× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 18.2 µs | 24.1 µs | 0.755× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 43.8 µs | 52.9 µs | 0.828× | 419 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 132.9 µs | 166.4 µs | 0.799× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 2.5 µs | 3.0 µs | 0.846× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 5.0 µs | 6.6 µs | 0.756× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 8.5 µs | 11.0 µs | 0.778× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 17.8 µs | 19.3 µs | 0.919× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 38.6 µs | 47.1 µs | 0.818× | 419 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 121.1 µs | 171.0 µs | 0.708× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 164.8 µs | 974.1 µs | 0.169× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 243.4 µs | 3.946 ms | 0.062× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 546.6 µs | 12.161 ms | 0.045× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 971.9 µs | 22.358 ms | 0.043× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 3.773 ms | 130.463 ms | 0.029× | 419 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 14.817 ms | 786.056 ms | 0.019× | 419 | 7/7 | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 13.6 µs | 65.5 µs | 0.208× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 22.4 µs | 90.6 µs | 0.248× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 28.1 µs | 116.4 µs | 0.241× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 41.9 µs | 83.2 µs | 0.504× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 109.8 µs | 208.3 µs | 0.527× | 419 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 388.1 µs | 470.8 µs | 0.824× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 11.4 µs | 53.8 µs | 0.212× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 17.5 µs | 73.7 µs | 0.237× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 28.7 µs | 96.3 µs | 0.298× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 43.2 µs | 66.8 µs | 0.647× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 102.0 µs | 302.4 µs | 0.337× | 419 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 413.0 µs | 419.0 µs | 0.986× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 102.6 ns | 140.2 ns | 0.732× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 116.6 ns | 159.0 ns | 0.733× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 114.0 ns | 148.3 ns | 0.769× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 112.8 ns | 166.1 ns | 0.679× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 102.3 ns | 326.2 ns | 0.314× | 419 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 153.6 ns | 596.0 ns | 0.258× | 419 | 7/7 | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 468.7 ns | 551.1 ns | 0.851× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 512.1 ns | 866.3 ns | 0.591× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 551.0 ns | 1.3 µs | 0.422× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 830.2 ns | 1.9 µs | 0.427× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.2 µs | 2.7 µs | 0.439× | 419 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.9 µs | 7.0 µs | 0.409× | 419 | 7/7 | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 9.9 µs | 73.7 µs | 0.134× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 22.2 µs | 98.2 µs | 0.226× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 28.2 µs | 124.2 µs | 0.227× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 40.7 µs | 166.3 µs | 0.245× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 117.5 µs | 365.7 µs | 0.321× | 419 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 413.6 µs | 568.9 µs | 0.727× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 11.0 µs | 43.6 µs | 0.251× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 23.2 µs | 88.4 µs | 0.262× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 31.7 µs | 101.5 µs | 0.312× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 51.3 µs | 149.4 µs | 0.343× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 142.8 µs | 489.0 µs | 0.292× | 419 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 405.4 µs | 1.103 ms | 0.368× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 11.1 µs | 48.2 µs | 0.229× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 18.4 µs | 85.2 µs | 0.216× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 24.7 µs | 93.6 µs | 0.264× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 37.7 µs | 134.7 µs | 0.280× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 110.5 µs | 401.8 µs | 0.275× | 419 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 446.5 µs | 1.062 ms | 0.420× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 9.0 µs | 45.7 µs | 0.196× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 17.7 µs | 73.2 µs | 0.242× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 21.5 µs | 112.3 µs | 0.192× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 32.6 µs | 134.5 µs | 0.242× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 104.9 µs | 323.7 µs | 0.324× | 419 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 388.9 µs | 993.2 µs | 0.392× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 56.9 ns | 89.1 ns | 0.639× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 60.4 ns | 73.6 ns | 0.822× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 62.2 ns | 74.7 ns | 0.833× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 59.5 ns | 92.4 ns | 0.644× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 64.7 ns | 187.1 ns | 0.346× | 419 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 76.6 ns | 384.2 ns | 0.199× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 5.1 µs | 18.8 µs | 0.270× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 9.3 µs | 15.4 µs | 0.607× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 14.3 µs | 25.1 µs | 0.569× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 21.7 µs | 35.6 µs | 0.610× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 62.8 µs | 104.5 µs | 0.601× | 419 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 214.0 µs | 438.6 µs | 0.488× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 5.5 µs | 8.2 µs | 0.670× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 9.6 µs | 14.0 µs | 0.686× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 14.9 µs | 22.5 µs | 0.662× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 23.7 µs | 86.1 µs | 0.276× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 71.4 µs | 84.1 µs | 0.848× | 419 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 208.6 µs | 328.8 µs | 0.634× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 744.1 ns | 5.9 µs | 0.126× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 775.2 ns | 10.2 µs | 0.076× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 964.4 ns | 15.7 µs | 0.061× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.2 µs | 21.7 µs | 0.055× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 4.8 µs | 42.6 µs | 0.113× | 419 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 12.0 µs † | 114.5 µs | 0.105× † | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 7.8 µs | 11.2 µs | 0.698× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 10.4 µs | 23.1 µs | 0.452× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 14.6 µs | 34.4 µs | 0.424× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 54.1 µs † | 79.1 µs | 0.684× † | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 56.5 µs | 176.4 µs | 0.320× | 419 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 137.5 µs | 708.9 µs | 0.194× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 965.9 ns | 1.8 µs | 0.535× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 1.0 µs | 2.1 µs | 0.474× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 1.3 µs | 2.5 µs | 0.522× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 1.7 µs | 3.0 µs | 0.567× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 2048 bits | 3.3 µs | 4.9 µs | 0.681× | 419 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 4096 bits | 9.7 µs | 12.7 µs | 0.765× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 10.3 µs | 25.1 µs | 0.408× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 14.3 µs | 40.6 µs | 0.353× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 25.4 µs | 60.5 µs | 0.420× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 38.3 µs | 81.2 µs | 0.472× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 115.4 µs | 211.4 µs | 0.546× | 419 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 344.0 µs | 868.5 µs | 0.396× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 8.3 µs | 18.0 µs | 0.462× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 13.8 µs | 31.4 µs | 0.439× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 37.5 µs † | 48.8 µs | 0.769× † | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 36.9 µs | 60.4 µs | 0.611× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 119.7 µs | 164.7 µs | 0.727× | 419 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 356.7 µs | 435.1 µs | 0.820× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 9.4 µs | 16.6 µs | 0.570× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 13.8 µs | 31.1 µs | 0.446× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 27.4 µs | 43.6 µs | 0.629× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 38.4 µs | 60.8 µs | 0.631× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 113.5 µs | 165.7 µs | 0.685× | 419 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 342.2 µs | 411.1 µs | 0.833× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 10.9 µs | 32.1 µs | 0.339× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 14.5 µs | 43.9 µs | 0.330× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 27.5 µs | 61.1 µs | 0.450× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 38.3 µs | 86.5 µs | 0.443× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 116.9 µs | 203.6 µs | 0.574× | 419 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 358.6 µs | 548.8 µs | 0.653× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 324.6 ns | 424.1 ns | 0.765× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 409.7 ns | 675.1 ns | 0.607× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 554.3 ns | 1.1 µs | 0.491× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 665.6 ns | 1.9 µs | 0.356× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.2 µs | 3.1 µs | 0.377× | 419 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.7 µs | 6.9 µs | 0.387× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 48.8 ns | 70.7 ns | 0.690× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 60.6 ns | 73.2 ns | 0.827× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 56.1 ns | 77.6 ns | 0.722× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 55.5 ns | 108.2 ns | 0.513× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 71.2 ns | 207.6 ns | 0.343× | 419 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 69.9 ns | 342.7 ns | 0.204× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 20.4 µs | 38.9 µs | 0.525× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 36.0 µs | 64.2 µs | 0.561× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 52.2 µs | 98.4 µs | 0.531× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 78.9 µs | 159.2 µs | 0.496× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 247.3 µs | 524.7 µs | 0.471× | 419 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 663.5 µs | 1.459 ms | 0.455× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 1.0 µs | 1.7 µs | 0.630× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 1.2 µs | 2.1 µs | 0.546× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 1.6 µs | 2.8 µs | 0.562× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 1.9 µs | 3.2 µs | 0.607× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 4.5 µs | 6.9 µs | 0.651× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 9.4 µs | 18.5 µs | 0.507× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 910.2 ns | 1.4 µs | 0.673× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 1.1 µs | 1.8 µs | 0.592× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 1.4 µs | 2.4 µs | 0.588× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 1.8 µs | 3.5 µs | 0.522× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 4.6 µs | 6.8 µs | 0.673× | 419 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 9.4 µs | 18.7 µs | 0.504× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 5.1 µs | 16.7 µs | 0.306× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 9.0 µs | 16.4 µs | 0.550× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 14.4 µs | 23.4 µs | 0.615× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 22.8 µs | 33.7 µs | 0.676× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 59.2 µs | 118.1 µs | 0.501× | 419 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 182.1 µs | 380.9 µs | 0.478× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 5.0 µs | 8.3 µs | 0.598× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 10.3 µs | 12.5 µs | 0.829× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 15.4 µs | 20.8 µs | 0.738× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 20.8 µs | 95.8 µs | 0.217× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 61.7 µs | 88.6 µs | 0.696× | 419 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 190.4 µs | 303.7 µs | 0.627× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 299.2 ns | 593.1 ns | 0.505× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 324.3 ns | 717.4 ns | 0.452× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 419.2 ns | 864.9 ns | 0.485× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 474.3 ns | 944.9 ns | 0.502× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 918.9 ns | 2.0 µs | 0.469× | 419 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 2.1 µs | 4.5 µs | 0.469× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.3 µs | 1.3 µs | 1.051× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 2.0 µs | 2.3 µs | 0.874× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 1.7 µs | 2.2 µs | 0.757× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 2.5 µs | 3.2 µs | 0.772× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 5.8 µs | 6.3 µs | 0.911× | 419 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 14.0 µs | 14.0 µs | 0.995× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 80.9 ns | 86.2 ns | 0.939× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 79.6 ns | 102.6 ns | 0.776× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 88.1 ns | 108.1 ns | 0.815× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 93.8 ns | 135.6 ns | 0.692× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 101.6 ns | 281.5 ns | 0.361× | 419 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 109.5 ns | 482.4 ns | 0.227× | 419 | 7/7 | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 514.7 ns | 606.7 ns | 0.848× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 527.7 ns | 798.0 ns | 0.661× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 553.0 ns | 1.2 µs | 0.449× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 786.1 ns | 1.9 µs | 0.406× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.3 µs | 3.0 µs | 0.447× | 419 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.4 µs | 6.8 µs | 0.491× | 419 | 7/7 | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 8.8 µs | 16.4 µs | 0.537× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 10.6 µs | 21.8 µs | 0.487× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 16.1 µs | 28.7 µs | 0.560× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 24.6 µs | 43.5 µs | 0.567× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 74.6 µs | 131.0 µs | 0.569× | 419 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 216.2 µs | 423.6 µs | 0.511× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 7.6 µs | 31.8 µs | 0.238× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 11.6 µs | 21.0 µs | 0.551× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 16.7 µs | 67.1 µs | 0.249× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 23.6 µs | 35.8 µs | 0.660× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 69.4 µs | 106.6 µs | 0.651× | 419 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 188.1 µs | 327.6 µs | 0.574× | 419 | 7/7 | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 16.3 ns | 34.6 ns | 0.471× | 419 | 7/7 | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 42.1 ns | 58.0 ns | 0.726× | 419 | 7/7 | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 65.9 ns | 65.7 ns | 1.003× | 419 | 7/7 | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 29.0 ns | 32.1 ns | 0.903× | 419 | 7/7 | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 50.6 ns | 72.2 ns | 0.702× | 419 | 7/7 | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 30.4 ns | 36.5 ns | 0.832× | 419 | 7/7 | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 36.4 ns | 37.2 ns | 0.980× | 419 | 7/7 | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 198.0 ns | 194.8 ns | 1.016× | 419 | 7/7 | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 141.8 ns | 235.8 ns | 0.601× | 419 | 7/7 | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 258.8 ns | 238.6 ns | 1.084× | 419 | 7/7 | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 230.7 ns | 264.4 ns | 0.873× | 419 | 7/7 | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 105.7 µs | 123.6 µs | 0.855× | 419 | 7/7 | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 3.7 µs | 5.5 µs | 0.681× | 419 | 7/7 | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.3 µs | 2.7 µs | 0.829× | 419 | 7/7 | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.7 µs | 3.4 µs | 0.804× | 419 | 7/7 | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 58.2 µs | 488.7 µs | 0.119× | 419 | 7/7 | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.7 µs | 3.4 µs | 0.789× | 419 | 7/7 | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 298.3 ns | 253.6 ns | 1.176× | 419 | 7/7 | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 154.6 ns | 193.9 ns | 0.797× | 419 | 7/7 | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 16.7 ns | 36.8 ns | 0.453× | 419 | 7/7 | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.770 ms | 4.037 ms | 0.934× | 419 | 7/7 | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 1.9 µs | 2.4 µs | 0.814× | 419 | 7/7 | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 1.9 µs | 2.9 µs | 0.647× | 419 | 7/7 | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 70.6 µs | 123.7 µs | 0.570× | 419 | 7/7 | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 37.1 ns | 47.2 ns | 0.785× | 419 | 7/7 | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 27.5 ns | 51.1 ns | 0.538× | 419 | 7/7 | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 181.2 ns | 231.9 ns | 0.781× | 419 | 7/7 | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 40.7 ns | 53.7 ns | 0.757× | 419 | 7/7 | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 58.8 ns | 85.1 ns | 0.690× | 419 | 7/7 | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 23.1 ns | 100.6 ns | 0.230× | 419 | 7/7 | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.0 µs | 4.3 µs | 0.683× | 419 | 7/7 | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.0 µs | 4.5 µs | 0.676× | 419 | 7/7 | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 4.5 µs | 6.1 µs | 0.745× | 419 | 7/7 | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 31.6 ns | 119.7 ns | 0.264× | 419 | 7/7 | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 5.7 µs † | 2.4 µs | 2.345× † | 419 | 7/7 | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 31.9 ns | 118.5 ns | 0.269× | 419 | 7/7 | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.6 µs | 3.5 µs | 0.732× | 419 | 7/7 | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.6 µs | 3.3 µs | 0.805× | 419 | 7/7 | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 276.2 ns | 406.0 ns | 0.680× | 419 | 7/7 | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.0 µs | 4.4 µs | 0.680× | 419 | 7/7 | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.1 µs | 4.9 µs | 0.637× | 419 | 7/7 | GMP 6.3.0; composition |

### Comparison run provenance

Each row above uses both timings from its stated run. Source fingerprints identify the builds measured; older observations remain historical evidence, not a claim about unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 419 | 2026-12-30T02:46:55.911Z | `314d5e700336b91c87b38529ca3b543270a9e06593cc2145aafa4c657dfef34c` | `e919559748412b9151f2c2c89b0d9a444edef9df950d358e227c1279a351b4fe` | `a854143d5cae91e2d611662b4e93e335e9226c471d28bfe2309338efb2c100f8` |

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
