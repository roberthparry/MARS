# Benchmarks

MARS includes persistent mathematical benchmarks and focused binaries for symbolic,
integrator-heavy and arithmetic-core paths.

## Appell high-precision update

The four complex Appell rows formerly above 500 ms at 8192 bits spent most of their
time in wide recurrence arithmetic. A new bounded path evaluates a small
rational centre with exact word factors, then applies a directional correction
from the complete original binary inputs. A 256-bit central difference and
Cauchy bounds cover derivative approximation, input capture and the omitted
Taylor terms. The existing defining-series tail and final coordinate endpoint
checks remain in place. No numerical answers are cached.

The path applies from 1024 through 8192 bits when the nearby rational
coordinates have common denominator at most 256, parameter one-norms at most
four, lower real parts at least 3/2 and an admitted analytic argument
neighbourhood. Other inputs retain the original evaluator. The four 8192-bit
prototype outputs matched the preceding implementation completely. All **49 F1/FD
and 93 F2–F4 fixtures** passed, including independent widened MPC comparisons at
8192 bits, last-place input variations, tiny components and all four host
rounding modes. The F1/FD sweep passed **5,464 assertions**. The independent
reference retains its defining series and uses exact GMP polynomial products
for large convolutions; four direct-versus-packed cross-checks also passed.

Runs **629–630** refresh all seven precision columns with **31 timed batches**,
on CPU **3**, without external reference timings:

| Appell function | Previous complex, 8192 bits | Updated complex, 8192 bits | Updated real, 8192 bits |
|---|---:|---:|---:|
| F1 | 617.223 ms | 52.192 ms | 20.839 ms |
| F2 | 530.360 ms | 86.075 ms | 29.829 ms |
| F3 | 776.878 ms | 114.250 ms | 39.146 ms |
| F4 | 709.022 ms | 92.150 ms | 22.388 ms |

The complex cases improve by **6.2–11.8 times**; F3 remains above 100 ms.
The 256-bit complex F3 observation was flagged at **11.312 ms**. A separate
31-sample repeat in run **631** took **4.581 ms**, without a flag; this uses the
ordinary low-precision evaluator.
Run **632** repeated 8192 bits at **114.250 ms**, compared with **111.822 ms** in
run 630. The two confirmation cells replace their corresponding table entries.
Original observations remain stored; flagged timings stay excluded from baselines.

Full regressions passed **13,831 Number, 1,798 Calculator, 1,793 Expression,
341 Matrix and 234 Equation cases**, followed by **37 benchmark-tool checks**,
**17 Lab value cases** and all **294 documentation examples**. Compliance and
native numerical boundary checks passed. The flagged matrix F2 Jordan case
took 673 ms, compared with 679 ms in the preceding full run; its original
109 ms baseline and warning remain intact. Other inherited timing warnings
were reviewed against the preceding records. No memory-tool tests were run.

The history audit retained all **181,772 starting raw results** and **50,000
earlier published results**; the final database contains **250,613 raw results**.
Case identities, selections, existing fixtures and timing counters were preserved.
Compaction retained an identical SQL dump and passed integrity and foreign-key
checks. Git LFS stores the complete database. The benchmark audit also retains
every original run, result, raw sample, reference sample and timing flag.

FLINT's documented [complex hypergeometric API](https://flintlib.org/doc/acb_hypgeom/index.html)
provides one-variable functions; these Appell rows have no direct FLINT timing
comparison. Independent MPC defining-series checks remain separate from the
native implementation.

## Large indexed zeta at 100 digits

The missing numerical result at ordinal **500000** came from the former height
limit of 65536. Its published ordinate is approximately **319387.219309230**;
the [Odlyzko table](https://www-users.cse.umn.edu/~odlyzko/zeta_tables/)
gives an uncertainty at most 4×10⁻⁹. The finite height budget is now 1048576.

Global endpoint counts still establish the ordinal. Once they isolate exactly
one zero, bounded Hardy-Z signs narrow the bracket without repeating the full
argument count. High contours use a short Riemann–Siegel expansion with four
correction orders and the Arias de Reyna remainder bound. Cauchy sampling bounds
the entire correction function at its removable half-integer points; ambiguous
term boundaries retain the Euler–Maclaurin fallback. This follows the same
asymptotic approach used by [FLINT](https://flintlib.org/doc/acb_dirichlet.html),
while the implementation and final numerical digits remain native.

The multiprecision worker retains its analytic tail bounds and independently
widened agreement checks. Larger heights use shorter finite sums, and factor
indices grow only through the endpoint actually requested.

Initial cold C API controls at **100 digits / 332 bits**, using the unchanged
ten-second and ten-million-work-unit limits:

| Implementation stage | Outcome | Complete call time |
|---|---|---:|
| Previous height limit | ERANGE | Below 1 ms |
| Expanded Euler–Maclaurin with Hardy-Z narrowing | Finite | 9.765 s |
| Riemann–Siegel contour probes and native refinement | Finite | 2.282 s |

A final cold repeat took **2.403 s without CPU affinity**, or **5.096 s pinned
to CPU 3**. Both completed with 653 work units under the same desktop limits.

Independent MPC samples across 18 contour disks passed **1,606 assertions**,
including the new height boundary, correction-function removable points,
term-boundary fallback and all four host rounding modes. Global counts and
continuous theta phases passed **339 assertions**. High-height reference sums
select their endpoint and correction budget explicitly and reject non-finite
comparisons. Ten high-zero fixtures passed **89 assertions**, including both
332-bit and 352-bit results and lower conjugates. Independent forward values
and derivatives passed **291 assertions** at 256 bits, through height 1048576,
and another **23 assertions** at 512 bits. Shared-certificate checks passed
52 assertions; Riemann–Siegel selection and factor-prefix lifetime checks also passed.

Full regressions passed **13,831 Number, 1,798 Calculator, 1,793 Expression,
341 Matrix and 234 Equation cases**. All **17 Lab value cases** passed across
the full group and the focused constant-binding check. The 100-digit variable
and constant binding fixtures include an additional widened scalar evaluation;
their complete times were 5.41 s and 7.70 s. The Lab's existing 30-second
deadline has not changed. After reloading the existing service, its live
Protobuf endpoint returned the 100-digit constant-binding result in **5.315 s**
(reported calculation time **3.720 s**). The Expression and Function cards
retain the symbolic argument and the supplied constant declaration.
Compliance and native numerical boundary checks passed. Both focused zeta
README transcripts and all **294 documentation examples** passed after the
ordinary checks.

The history audit retained all **155,515 pre-existing raw test results**, runs,
case identities, saved selections and timing flags. The final database contains
181,772 raw results. Timing counters did not decrease; the original JSON
preferences are unchanged, with nine additional enabled regression cases.
Compaction preserved an identical SQL dump, and integrity and foreign-key
checks passed. No memory-tool tests were run.

Timing warnings were reviewed and retained. Three paired cold controls on
CPU 3 gave median current/prior times of **140/145 ms** for ordinal two and
**137/141 ms** for ordinal three. Three isolated numeric matrix TeX checks
took **0.785–0.921 ms**, compared with the flagged full-suite observation
of 333 ms. Isolated cold 4096-bit inverse-dilogarithm fixtures took 401–476 ms,
against 144 ms in the warmed full suite; this path does not use the changed
zeta kernels. Group timings also reflect the additional high-index cases.
No threshold or baseline was reset, and flagged values remain excluded from
baseline statistics.

## Indexed zeta at calculator precision

The 320-bit calculator request with target zero and ordinal **1000** previously
failed immediately at the ordinal limit of 512. Forward work also limited heights
to 1024, below the requested zero at approximately 1419.42248. These limits were
separate from the earlier contour slowdown at ordinal 175 and from the index-one
warm timings in the tables below.

The current contour probes retain centre uncertainty separately and use
derivative-integral and quadratic Taylor enclosures for the finite
Euler–Maclaurin expression. The original uniform analytic tail is still added.
Zero targets at ordinals 64 and above now use global Riemann–von Mangoldt counts.
A continuous horizontal argument of zeta and a Stirling log-gamma expansion with
an explicit remainder establish the count at each proposed height. An asymptotic
estimate only proposes a bracket: endpoint counts must isolate exactly the
requested ordinal before arbitrary-precision refinement. No Riemann hypothesis
assumption is used. Nonzero targets retain complete rectangle counts and the
earlier ordinal-dependent initial-height proposal with its conservative fallback.

Ordinals must fit a positive C `int`; finite heights are bounded by 1048576.
The logarithm table and paired-work scratch cover that same range, while the
word-grid optimisation retains its original height restriction. Native contour
scratch grows with the actual endpoint and coarse zero brackets use 64 bounded
cache slots. Numerical result digits are recomputed on every call. Unresolved
boundaries and exhausted computation budgets still fail without guessing.

Focused cold-process checks passed at **320 displayed bits / 352 working bits**
within the original ten-second and ten-million-work-unit limits:

| Entry mode | Target | Ordinal | Complete regression time |
|---|---:|---:|---:|
| RPN | 0 | 175 | 67.0 ms |
| RPN | 0 | 1000 | 229.5 ms |
| Infix | 0 | 1000 | 191.2 ms |
| RPN | 0 | 10000 | 1.01 s |
| RPN | 0 | 30000 | 2.73 s |
| Infix | 0 | 30000 | 2.68 s |

The ordinal-30000 request also passes in a fresh process with the existing
implementation. Its height agrees with [Odlyzko's published 30000th
ordinate](https://www-users.cse.umn.edu/~odlyzko/zeta_tables/zeros1),
25755.348274561 (table uncertainty at most 3×10⁻⁹). Independent MPC residuals
verify the finer returned digits. The installed executable and numerical
library matched the build used for that confirmation. Replacing those files does not reload a
running calculator; fully quit and reopen it to use an updated library.
The new RPN and infix regressions retain the ordinary desktop limits.
A temporary comparison restoring only the former 8192 logarithm-index bound
rejects this request with `EOVERFLOW` in 1.91 s. The existing enlarged table
already covers the request; this confirmation adds regression coverage without
another change to the numerical implementation.

These fixture times include an additional high-precision forward residual check
outside the calculator's controlled operation. The previous ordinal-175 RPN and
infix checks took 3.23 s and 3.05 s after the earlier contour improvement.
The [published 1000th zero height](https://numberdb.org/Zeros_of_the_Riemann_zeta_function?entry=1)
is approximately 1419.4224809459956864659890380799166. Persistent regressions also
check the lower conjugate, the former boundary at 513, and both 320-bit and
352-bit API results. Independent MPC samples inside nine contour disks passed
**723 assertions**, covering all four host rounding modes, high imaginary parts,
nonzero target uncertainty and the removable pole. Another **255 assertions**
check continuous theta phases, global counts and rejection of a boundary near
the 1000th zero in every host rounding mode. Independent MPC forward residuals
also check the high zero results with the root's rounding step propagated
through its local derivative; seven high-zero fixtures passed **37 assertions**.
The preceding full regressions passed **13,824 Number, 1,794
Calculator, 1,792 Expression, 341 Matrix and 234 Equation cases**. Further
independent forward checks passed **179 assertions**, including heights 20000
and 65536, and shared-certificate checks passed 52 assertions. Compliance and
native numerical boundary checks passed. All **294 README examples passed**
after the ordinary tests. All original raw results, runs, case identities,
selections and timing flags were preserved; timing counters did not decrease.
Final compaction retained an identical SQL dump and passed integrity and
foreign-key checks. No memory-tool tests were run.

The ordinal-30000 confirmation adds three focused Number cases, and the updated
full Calculator suite passes **1,796 cases**. Its recorded timing flags were
reviewed against the preceding run and retained; no threshold or baseline was
reset. All **35 Number and Calculator documentation examples passed** after
the ordinary tests. Original raw results, runs, case identities, selections and
timing flags were retained. Database integrity and foreign-key checks passed,
and compaction preserved an identical SQL dump.

In the preceding contour sweep, recorded timing flags were reviewed against
its pre-change results. The fifteenth
and fiftieth zero regressions fell from 2.63/6.09 s to 0.46/1.18 s, and two flagged
zeta rejection checks fell from 4.05/0.71 s to 0.74/0.14 s. The unchanged calculator
guide check remained near its previous 38 ms despite its older, much lower
baseline. Those observations and flags are retained; no timing threshold or
baseline was reset.

The current timing warnings were also investigated with three isolated repeats
and a temporary comparison build using the previous scratch and logarithm-table
sizes. On CPU 3, current/prior cold retained-zeta checks took **4.754/4.856 s**
for the negative source and **1.628/1.633 s** for the positive source. Repeating
the negative check within the same process took **108.6/108.3 ms** respectively.
Unrelated gamma checks also varied against the preceding full run. These
observations distinguish cache state and machine variation from a change caused
by the new sizes; all recorded outlier flags remain excluded from baseline
statistics. The former ordinal-513 rejection now performs a successful root
calculation, so its timing flag records an intentional change in workload.

The latest index-one warm controls passed in run **628**, with 31 samples per case
at 8192 bits and no timing flags: **62.136 ms real and 52.766 ms complex**.
The preceding run 627 recorded 60.352 ms and 48.628 ms respectively. Their
matching complete-catalogue cells and source fingerprints are updated below.

## Real zeta confirmation

The earlier real zeta rows are superseded by the optimised measurements below.
Runs **624–625** confirm all four functions at all seven precisions, with **31
samples per case**, warm calls and CPU 3 affinity. All **56 cases passed without
timing flags**, using the same library and worker builds as the preceding sweep.
These runs confirm the existing numerical optimisations.

| Operation | Earlier real, 8192 bits (ms) | Confirmed real (ms) | Confirmed complex profile (ms) |
|---|---:|---:|---:|
| `zetainv` | 1169.000 | 32.847 | 73.521 |
| `zetainvn` | 5260.000 | 44.614 | 47.712 |
| `zetap` | 130.970 | 9.344 | 21.279 |
| `zetapinv` | 2354.000 | 106.499 | 141.952 |

The real timings improve by approximately 36, 118, 14 and 22 times respectively.
Real inverse zeta-derivative remains above 100 ms at 8192 bits. Full precision
columns and actual operand literals appear in the complete catalogue below;
complex perturbations differ from the real operands where specified there.
The indexed zero workload `zetainvn(0,1)` returns a complex zero and uses the
same indexed solver in both profiles.

## Uncompared functions above 100 ms

This sweep starts from warm-call cells above 100 ms in the published catalogue that
have no matching independent-library comparison for their profile and precision.
The older full catalogue includes workloads absent from the retained filtered-run
history, so both sources are inspected. Fresh measurements first distinguish remaining
costs from older timings already improved by shared kernels. The same operands, CPU 3
affinity, precision and timing protocol are retained; each numerical change still
requires its existing accuracy, branch, remainder and rounding checks.

Baseline run **616** refreshed 76 real and complex 8192-bit cases with seven samples
on CPU 3; all passed. Forty-one remained above 100 ms. Final runs **620–621** passed
all **532 cases** across 38 operations, both profiles and all seven precisions.
The complete tables below contain those measurements, with the three longer
confirmations described below replacing their matching cells.
The later zeta confirmations in **624–625** also replace their matching cells.

| Operation | Profile | Before at 8192 bits (ms) | After (ms) |
|---|---|---:|---:|
| `appell_F1` | Complex | 1707.983 | 617.223 |
| `appell_F2` | Complex | 1801.585 | 530.360 |
| `appell_F3` | Complex | 1968.867 | 776.878 |
| `appell_F4` | Complex | 2526.043 | 709.022 |
| `lauricella_F` | Complex | 1465.725 | 505.037 |
| `qdigamma` | Real | 365.110 | 91.075 |
| `qdigamma` | Complex | 2116.899 | 466.186 |
| `invE1` | Complex | 405.099 | 69.227 |
| `invEi` | Complex | 377.635 | 58.052 |
| `invLi` | Complex | 347.240 | 66.945 |
| `trigammainv` | Real | 121.976 | 85.908 |
| `lambert_S_unit_circle` | Real | 2025.560 | 157.104 |
| `lambert_S_unit_circle` | Complex | 2243.807 | 158.372 |

Appell and Lauricella shorten late recurrence states while propagating their actual
arithmetic errors. Q-digamma exchanges an absolutely convergent double sum when
`abs(q^z) < abs(q)` and scales contribution precision to the smaller output
coordinate. Inverse Ei/E1/Li and real inverse polygamma use precision ladders that
include the surplus bits. The finite Lambert path propagates the stored base's
small squared-norm defect separately from its Cartesian powers. Tail bounds,
branch checks, residual enclosures and final rounding checks remain required.
Development checkpoints **617–619** and all source fingerprints remain recorded.

The matrix recorded three slowdown flags: real inverse sinc and inverse zeta at
8192 bits, and complex inverse tetragamma at 768 bits. The 31-sample confirmations
in **622–623** passed without flags at 2.626, 39.506 and 11.557 ms respectively.
The original flagged observations remain stored and excluded from baselines.
Unchanged controls also varied between runs; these measurements qualify the
recorded workloads, rather than imposing a universal execution-time limit.

Numerical validation passed 13,815 Number, 341 Matrix, 1,792 Expression and 234
Equation cases. Native reference suites passed 4,494 Appell/Lauricella, 4,718
Appell-family and 1,272 q-digamma assertions. Independent rational finite sums
checked both Lambert coordinates at 4096 and 8192 bits; six new inverse-integral
fixtures checked full-precision forward composition. Two pre-existing native
fixtures were corrected to verify supported Appell inputs and the complex
q-digamma base-one limit. The mixed-source q-digamma reference policy now follows
the established greatest-stored-precision rule. Original inputs and case identities
were retained. All 120 tools checks passed across the ordinary run and isolated
host-access retries for listener and key-store fixtures. Compliance and native
numerical-boundary checks passed. The Appell README timing returned to about
1.5 ms on repeat; its earlier 6.9 ms flagged observation remains recorded.
All 294 README examples passed after the ordinary tests. Original raw results,
timing flags, case identities and selection rules were preserved; history limits,
baseline thresholds and aggregate statistics were not reset. Final compaction
retained an identical SQL dump and passed integrity and foreign-key checks.

After the Appell update in runs **629–630**, thirty-two refreshed 8192-bit cells
still exceed 100 ms. The remaining cases are listed below; exceeding this
threshold is distinct from a statistical timing flag.

<details>
<summary>Remaining 8192-bit cases above 100 ms</summary>

| Operation | Profile | Warm median (ms) |
|---|---|---:|
| `lauricella_F` | Complex | 505.037 |
| `qdigamma` | Complex | 466.186 |
| `invzetah_a` | Complex | 462.379 |
| `gammainv_m1` | Complex | 341.961 |
| `lgammainv` | Complex | 327.278 |
| `lgammainv_m1` | Complex | 325.716 |
| `lommel_S` | Complex | 315.530 |
| `gammainv` | Complex | 302.136 |
| `factorialinv` | Complex | 291.512 |
| `tetragammainv` | Complex | 262.156 |
| `invsinc` | Complex | 224.851 |
| `trigammainv` | Complex | 205.542 |
| `legendre_chi` | Complex | 204.939 |
| `diloginv` | Complex | 178.930 |
| `gammainc_lower` | Complex | 177.451 |
| `lambert_S_unit_circle` | Complex | 158.372 |
| `lambert_S_unit_circle` | Real | 157.104 |
| `digammainv` | Complex | 148.273 |
| `invzetah_s` | Complex | 145.407 |
| `zetapinv` | Complex | 141.952 |
| `lauricella_F` | Real | 139.135 |
| `gammainc_Q` | Complex | 137.130 |
| `struve_H` | Complex | 131.750 |
| `beta` | Complex | 126.328 |
| `logbeta` | Complex | 123.138 |
| `gammainc_P` | Complex | 122.929 |
| `gammainc_upper` | Complex | 122.215 |
| `gammainv` | Real | 119.211 |
| `struve_L` | Complex | 118.530 |
| `lambert_S_finite` | Complex | 115.415 |
| `appell_F3` | Complex | 114.250 |
| `zetapinv` | Real | 106.499 |

</details>

## Complex zeta and inverse work

The preceding **8192-bit complex warm-call** confirmation is run **607**, with 31 samples
on the Intel N95 pinned to CPU 3.

| Operation | Warm median (ms) |
|---|---:|
| `digammainv` | 164.458 |
| `trigammainv` | 176.577 |
| `tetragammainv` | 256.974 |
| `zetainv` | 72.504 |
| `zetainvn` | 45.427 |

All **63 cases** in runs **607–613** passed at 256 through 8192 bits, each with 31
samples and no timing flags. These include all three differentiated inverses,
digamma, trigamma, tetragamma, order-three polygamma and both zeta inverses.

The Cartesian polygamma optimisations previously stopped at 8192 working bits,
excluding the surplus precision of an 8192-bit result. Their tuned window now extends
through 16384 working bits. A shorter reciprocal prefix balances sixteen-factor
blocks against contribution-scaled Horner work at each Newton correction. The actual
contribution-count bounds, arithmetic radii, explicit tail bounds, final residual and
independently wider rounding agreement remain required. Run **604** measured
`tetragammainv` at 864.841 ms before these changes; intermediate runs **605** and
**606** recorded 363.278 ms and 203.767 ms. The longer 31-sample confirmation above
is retained as the published result.

Validation passed 13,809 Number, 341 Matrix, 1,792 Expression and 234 Equation cases,
including six complete 8192-bit differentiated-inverse conjugate checks, plus the
compliance checks. Twelve independent MPC forward fixtures passed at 2048 and 8192
bits, covering orders zero through three, order sixteen and a negative-real input.
The two new inverse targets matched separately widened inverse roundings and MPC
forward residuals at 1024 bits, including all host rounding directions. The optional
8192-bit legacy inverse-oracle comparison was stopped for cost; it is not claimed
as a completed check. An earlier fixture-inventory read hit a concurrent import lock
and passed when rerun after the writer finished.
All 294 README examples subsequently passed after the numerical checks. Their settings
preparation required the desktop key-store access used by the existing harness.

Existing timing flags remain recorded. Previously flagged real-Gamma cases were
faster than the preceding build; the borrowed-owner check remained within ordinary
run-to-run variation. No timing baseline or threshold was reset.
The test runner expired 16,293 older raw results under its existing detail-retention
limit during verification. Those records were restored from the pre-run backup for
this review snapshot, retaining their original timings and flags. Retention settings
and aggregate timing statistics were left unchanged.

First-use and changing-input costs use separate three-sample protocols in runs
**614** and **615**, also at 8192 bits on CPU 3. All ten cases passed without timing flags.

| Operation | Cold median (s) | Changing median (s) |
|---|---:|---:|
| `digammainv` | 0.539 | 0.146 |
| `trigammainv` | 0.579 | 0.174 |
| `tetragammainv` | 0.606 | 0.238 |
| `zetainv` | 3.927 | 2.523 |
| `zetainvn` | 4.214 | 2.841 |

<details>
<summary>Preceding zeta checkpoint and validation</summary>

The preceding **8192-bit complex warm-call** confirmation is run **589**, with 31 samples
on the Intel N95 pinned to CPU 3. The preceding verified implementation is run **518**,
with seven samples on the same CPU and timing protocol.

| Operation | Before (ms) | After (ms) |
|---|---:|---:|
| `zetainv` | 2831.967 | 63.579 |
| `zetainvn` | 3707.975 | 39.673 |
| `zetap` | 53.222 | 17.254 |
| `zetapinv` | 3901.764 | 123.681 |

All 28 complex cases in runs **589–595** passed at 256 through 8192 bits with 31
samples and no timing flags. The 768-bit real-zeta warning in run **583** reproduced
at 246.9 µs: short Horner stages favoured the fused product-sum over separate word
division and addition. The measured crossover retains that fused path below 1024
stage bits. Run **588** then recorded 126.3 µs and matched MPFR without a timing flag.
Real-zeta runs **588** and **598–603** matched MPFR at all seven precisions; none flagged
a slowdown. Earlier warnings remain recorded rather than becoming accepted baselines.

Validation passed 13,800 Number, 341 Matrix, 1,792 Expression, 234 Equation and 120
checks-tool cases. After the final Horner crossover change, all 12 selected Riemann
precision cases and the compliance checks passed, followed by all 294 README examples.

First-use and changing-input costs remain materially larger. The following **8192-bit**
medians use three samples, also pinned to CPU 3. Cold observations compare run **554**
with run **596**; the changing-input column is run **597**. Changing indexed inputs
retain their exact integer ordinal.

| Operation | Cold before (s) | Cold after (s) | Changing after (s) |
|---|---:|---:|---:|
| `zetainv` | 11.189 | 3.225 | 2.483 |
| `zetainvn` | 11.790 | 3.288 | 2.532 |
| `zetap` | 8.348 | 1.109 | 0.490 |
| `zetapinv` | 12.918 | 3.964 | 3.440 |

</details>

The full catalogue below preserves the published run **458** snapshot. The configured
128-run retention policy expired that database anchor during run **586**, after which
the automatic documentation command could no longer select a full run. Final filtered
observations were merged into the existing rows without removing operations or precision
columns. Their reference pairs and source fingerprints are included below; retained local
history was backed up before the remaining batches. A fresh full run is required before
the automatic refresh command can select a full-run anchor again.

[FLINT's algorithm notes](https://flintlib.org/doc/algorithms/special-functions/zeta.html)
describe Euler–Maclaurin summation for moderate complex arguments, shared derivative
expansions, sieved Riemann power sums and magnitude-dependent working precision.
Riemann–Siegel is reserved for much larger imaginary arguments.

MARS now retains bounded immutable power and exponent-polynomial generations, while
recomputing each finite sum, endpoint-dependent tail and inverse correction. Cartesian
Hurwitz tails share contribution-scaled Horner evaluation with Riemann zeta. Positive
real-part coefficient construction shares a coupled quadratic value/derivative recurrence.
Inverse refinement uses guarded native work and a wider corrected predictor; original
target captures, branch checks and final rounding agreement remain required. These
optimisations add no FLINT or other reference-library dependency to production builds.

The tables were refreshed throughout the work, with the final filtered observations merged below. Measurements
are warm-call timings; retained coefficient work does not imply equivalent first-call
speedups. Earlier observations and slowdown flags remain in the benchmark history.

<details>
<summary>Earlier optimisation checkpoints and validation</summary>

The following **8192-bit complex warm-call** observations compare the first optimisation
stage on the Intel N95, pinned to CPU 3. Baseline run **509** used three samples
from checkout `e0f337c6`; run **518** used seven samples. The trigamma inverse confirmation
is run **531**, with 31 samples. These are MARS timings; the FLINT discussion concerns algorithms.

| Operation | Before (ms) | After (ms) |
|---|---:|---:|
| `zeta` | 209.288 | 32.307 |
| `zetap` | 291.455 | 53.222 |
| `zeta_pair` | 275.564 | 60.774 |
| `zetah` | 169.424 | 48.234 |
| `zatahp` | 400.187 | 78.215 |
| `zatahp` (integer order) | 160.683 | 47.788 |
| `zetainv` | 3451.514 | 2831.967 |
| `zetainvn` | 6146.509 | 3707.975 |
| `zetapinv` | 5959.595 | 3901.764 |
| `trigammainv` | 817.291 | 769.668 |

All 70 cases in runs **518–524** passed. Runs **525–531** confirmed trigamma inversion
at all seven precisions with 31 samples; neither slowdown flag from runs **519** and
**522** reproduced. The original observations and flags remain recorded. The numerical
archive checkpoint recorded immediately after these timing batches has SHA-256
`ab28cfddc5f2f5f9131295a0a7e88ec607ab42f5cc9615e8b668471163946ea1`.

Validation passed 13,798 Number, 341 Matrix, 1,792 Expression, 234 Equation and 119
checks-tool cases, followed by all 294 README examples. Real zeta comparisons in runs
**532–538** matched MPFR at the requested precision across all seven bit budgets.

The subsequent inverse profile exposed two avoidable costs. Exact real germ coordinates
could discard their intended short floating precision and invoke a full-default-precision
real solve. Short continuation work also displaced final-stage coefficients from the
two-slot polynomial and four-slot power caches. Explicit germ captures and bounded indexed
coefficient sets address these costs while retaining every residual and rounding check.
The power and polynomial caches each cap retained significands at 64 MiB; metadata and
active caller references are additional. Complete answers are recomputed on every call.
Exploratory run **539** passed all four 8192-bit workloads: `zetainv` 391.463 ms,
`zetainvn` 207.707 ms, `zetap` 51.276 ms and `zetapinv` 1592.570 ms. This run used
ordinary CPU affinity; subsequent confirmations used the baseline's CPU 3 affinity.
Precision-partitioned sets and correction-driven indexed refinement then passed all 28
workloads in runs **540–546**, pinned to CPU 3, with no new timing flags. At 8192 bits,
run **540** recorded 147.886 ms for `zetainv`, 139.350 ms for `zetainvn`, 57.011 ms
for `zetap` and 268.177 ms for `zetapinv`, before the exact-word Horner change.
Exact word-square division in Horner evaluation subsequently passed all 28 warm workloads
in runs **547–553**, again without new timing flags. Run **547** measured 78.737 ms,
52.143 ms, 23.862 ms and 161.544 ms respectively. Cold and changing-input observations
use separate timing protocols and are not substituted into these warm-call comparisons.
Changing indexed-inverse measurements vary the target alone, retaining the exact integer
ordinal. Run **555** exposed the earlier invalid-ordinal perturbation; its failed observation
is retained, and an isolated regression checks both native and fixed-complex workers.
Cold run **554**, before the finite-coefficient cost selection, recorded 11.189 s for
`zetainv`, 11.790 s for `zetainvn`, 8.348 s for `zetap` and 12.918 s for `zetapinv`.
Its first-use setup recovered exact Bernoulli numerators beyond the requested finite
precision. The shared coefficient selector now estimates that recovery cost and uses
the existing enclosed finite formula when appropriate, preserving both paths' original
rounding checks and every explicit exact-coefficient API.
Adjacent wider zeta checks also share guarded, word-rounded coefficient generations,
avoiding wholesale reconstruction at twice the precision just to add verification guards.
With that change, 13,800 Number, 341 Matrix, 1,792 Expression and 234 Equation cases passed.
Independent stored Stirling fixtures and a numerical Gamma inverse probe also passed.
The additional legacy Gamma runner stopped at its obsolete complex-input rejection;
a separate allocation-failure diagnostic remains recorded outside the numerical-only
verification. Its fixture repairs and memory-test investigation remain separate work.

</details>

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
256, 512, 768, 1024, 2048, 4096 and 8192 bits. The catalogue covers arithmetic, elementary
and special functions, distributions, polynomials and integer mathematics.
An ordinary `make bench-db ARGS='run'` also builds the optional direct-reference
worker and records independent GMP, MPFR and MPC timings for available equivalents.
Only this explicit comparison build needs their development packages. Use
`run --no-references` for native-only measurements; ordinary builds, tests,
reporting and documentation refreshes still need no external numerical libraries.
Names without a corresponding direct backend API are recorded as unsupported;
so are floating results whose representation has fewer bits than requested.
This prevents a fixed-precision fallback from masquerading as a fast high-precision measurement.

Use `make -j1 bench-db ARGS='run --bits 8192 --timeout 120'` to measure only the
8192-bit real and complex profiles, including their MPFR/MPC comparisons.
Unrestricted integer and fraction profiles continue to use exact operands rather
than a floating-point precision; selecting 8192 bits does not resize those GMP workloads.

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
later single-function experiment cannot accidentally remove the other catalogue rows.
Within that coverage, timing cells and independent-library comparisons include the latest completed observation for
each case from that full run onwards, on the same machine, CPU, system, compiler,
build flags and timing protocol. Each comparison keeps its native and reference
measurements together in their original run. New failures, timeouts and unavailable
references supersede earlier successes; an incomplete run is never selected. Native timing cells additionally
require the same saved operands and complex-argument mask, so a changed workload cannot replace an older one.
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
Benchmark run **458**, 2026-12-31T16:27:32.809Z (UTC).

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

Catalogue coverage comes from the full run above. Each timing cell uses the newest completed observation for the identical operands, profile and precision in the same machine, CPU, system, compiler, build flags and timing protocol. New failures and timeouts replace earlier successes; retained outlier flags are preserved. Filtered confirmations may have different sample counts, recorded with their run in the benchmark database. Explicit run reports remain historical.

### `number-double`

| Operation | Inputs | 53 bits |
|---|---|---:|
| E1 | 2.345678 | 1.3 µs |
| Ei | 2.345678 | 4.8 µs |
| Li | 2.345 | 1.6 µs |
| abs | 0.7 | 11.7 ns |
| acos | 0.7 | 1.2 µs |
| acosec | 2.345 | 1.4 µs |
| acosech | 0.7 | 970.1 ns |
| acosh | 2.345 | 859.9 ns |
| acot | 0.7 | 1.3 µs |
| acoth | 2.345 | 1.3 µs |
| add | 0.7, 0.7 | 25.5 ns |
| add_long | 17, 3 | 223.2 ns |
| addmul | 0.7, 0.7, 0.7 | 45.4 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 31.0 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 459.5 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 688.3 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 290.2 µs |
| arccovercos | 0.5 | 1.4 µs |
| arccoversin | 0.5 | 1.4 µs |
| archacovercos | 0.5 | 529.3 ns |
| archacoversin | 0.5 | 527.8 ns |
| archavercos | 0.5 | 1.3 µs |
| archaversin | 0.5 | 1.3 µs |
| arcvercos | 0.5 | 1.4 µs |
| arcversin | 0.5 | 1.4 µs |
| arg | 0.7 | 280.3 ns |
| asec | 2.345 | 1.4 µs |
| asech | 0.7 | 1.5 µs |
| asin | 0.7 | 1.2 µs |
| asinh | 0.7 | 827.5 ns |
| atan | 0.7 | 1.2 µs |
| atan2 | 0.5, -0.75 | 1.2 µs |
| atanh | 0.7 | 943.9 ns |
| bessel_I | 2, 0.7 | 1.3 µs |
| bessel_J | 2, 0.7 | 1.5 µs |
| bessel_K | 2, 0.7 | 8.2 µs |
| bessel_Y | 2, 0.7 | 10.4 µs |
| beta | 2.3, 4.5 | 33.2 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 8.2 µs |
| binomial | 5, 2 | 1.3 µs |
| ceil | 0.7 | 27.1 ns |
| chebyshev_Tn | 2, 0.7 | 882.5 ns |
| chebyshev_Un | 2, 0.7 | 717.0 ns |
| circ | 0.7 | 20.9 ns |
| clausen | 3, 0.7 | 7.1 µs |
| clausen2 | 0.7 | 3.3 µs |
| clausen2inv | 0.5 | 37.3 µs |
| conj | 0.7 | 6.1 ns |
| cos | 0.7 | 493.3 ns |
| cosec | 0.7 | 591.9 ns |
| cosech | 0.7 | 601.7 ns |
| cosh | 0.7 | 490.7 ns |
| cot | 0.7 | 845.2 ns |
| coth | 0.7 | 829.1 ns |
| covercos | 0.7 | 547.6 ns |
| coversin | 0.7 | 561.5 ns |
| cubrt | 0.7 | 256.6 ns |
| digamma | 2.345 | 2.2 µs |
| digammainv | 1 | 95.4 µs |
| dilog | 0.7 | 3.1 µs |
| diloginv | 0.5 | 16.0 µs |
| div | 0.7, 0.7 | 28.4 ns |
| erf | 0.7 | 220.0 ns |
| erfc | 0.7 | 224.7 ns |
| erfcinv | 0.5 | 244.7 ns |
| erfinv | 0.5 | 243.0 ns |
| exp | 1.23456789 | 714.2 ns |
| exp10 | 0.7 | 965.9 ns |
| exp2 | 0.7 | 906.5 ns |
| expm1 | 0.7 | 211.1 ns |
| factorialinv | 2 | 20.7 µs |
| floor | 0.7 | 30.9 ns |
| gamma | 2.345 | 3.7 µs |
| gammainc_P | 2.3, 1.4 | 6.3 µs |
| gammainc_Q | 2.3, 1.4 | 6.2 µs |
| gammainc_lower | 2.3, 1.4 | 4.1 µs |
| gammainc_upper | 2.3, 1.4 | 6.8 µs |
| gammainv | 9.5 | 22.7 µs |
| gammainv_m1 | 2 | 31.3 µs |
| hacovercos | 0.7 | 638.5 ns |
| hacoversin | 0.7 | 595.5 ns |
| harmonic_poly | 2, 0.7 | 1.2 µs |
| havercos | 0.7 | 685.7 ns |
| haversin | 0.7 | 683.8 ns |
| hermite_Hn | 2, 0.7 | 804.6 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 4.0 µs |
| hypot | 0.7, 1.2 | 170.3 ns |
| imag_part | 0.7 | 6.2 ns |
| inv | 0.7 | 24.6 ns |
| invE1 | 0.25 | 30.8 µs |
| invEi | 1 | 23.1 µs |
| invLi | 1 | 35.9 µs |
| invsinc | 0.5 | 11.9 µs |
| invzetah_a | 1, 2 | 230.2 µs |
| invzetah_s | 1, 1.5 | 2.319 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 10.1 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.4 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 66.5 µs |
| lambert_S (unit-circle base) | 0.001 | 3.316 ms |
| lambert_W0 | 0.7 | 4.2 µs |
| lambert_Wm1 | -0.2 | 4.4 µs |
| lambert_Wn | 1, 0.7 | 12.9 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 199.2 µs |
| ldexp | 1.23456789, 3 | 78.5 ns |
| legendre_chi | 2, 0.7 | 73.5 µs |
| lerch_phi | 0.3, 2, 1.4 | 21.5 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 26.1 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 32.8 µs |
| lg | 2.345678 | 1.1 µs |
| lgamma | 2.345 | 2.2 µs |
| lgammainv | 1 | 23.6 µs |
| lgammainv_m1 | 1 | 30.2 µs |
| ln | 2.345678 | 531.4 ns |
| log | 2.345678 | 586.3 ns |
| log10 | 2.345678 | 1.2 µs |
| log1p | 0.7 | 1.4 µs |
| log2 | 2.345678 | 1.3 µs |
| logbeta | 2.3, 4.5 | 10.8 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 8.3 µs |
| lommel_S | 0.5, 0.7, 1.2 | 11.1 µs |
| mul | 0.7, 0.7 | 38.0 ns |
| mul_long | 17, 3 | 282.0 ns |
| mul_pow10 | 1.23456789, 3 | 81.5 ns |
| neg | 0.7 | 15.0 ns |
| normal_cdf | 0.7 | 69.2 ns |
| normal_logpdf | 0.7 | 20.7 ns |
| normal_logpdfinv | -2 | 99.8 ns |
| normal_pdf | 0.7 | 36.5 ns |
| normal_pdfinv | 0.125 | 1.2 µs |
| polygamma | 3, 2.345 | 2.9 µs |
| polylog | 2, 0.7 | 3.1 µs |
| polylog1 | 0.7 | 1.2 µs |
| polylog1inv | 0.5 | 264.4 ns |
| pow | 1.23456789, 3.5 | 510.2 ns |
| pow10 | 3 | 59.4 ns |
| pow_int | 1.23456789, 3 | 145.6 ns |
| pow_integer | 1.23456789, 3 | 127.9 ns |
| productlog | 0.7 | 4.6 µs |
| qdigamma | 0.5, 2.3 | 8.4 µs |
| real_part | 0.7 | 7.3 ns |
| rect | 0.7 | 26.4 ns |
| root | 1.2345, 3 | 439.9 ns |
| round | 0.7 | 38.4 ns |
| roundn | 1.23456789, 3 | 252.8 ns |
| rounds | 1.23456789, 3 | 423.6 ns |
| sec | 0.7 | 624.1 ns |
| sech | 0.7 | 650.1 ns |
| sgn | 0.7 | 20.8 ns |
| sin | 0.567 | 480.5 ns |
| sinc | 0.7 | 3.3 µs |
| sincos | 0.7 | 720.5 ns |
| sinh | 0.7 | 436.6 ns |
| sinhcosh | 0.7 | 741.8 ns |
| sqr | 0.7 | 21.1 ns |
| sqrt | 1.23456789 | 21.4 ns |
| step | 0.7 | 18.5 ns |
| struve_H | 2, 0.7 | 3.1 µs |
| struve_L | 2, 0.7 | 3.3 µs |
| sub | 0.7, 0.7 | 16.4 ns |
| submul | 0.7, 0.7, 0.7 | 52.0 ns |
| tan | 0.7 | 1.1 µs |
| tanh | 0.7 | 640.3 ns |
| tetragamma | 2.345 | 1.4 µs |
| tetragammainv | -1 | 88.0 µs |
| tri | 0.7 | 108.7 ns |
| trigamma | 2.345 | 1.2 µs |
| trigammainv | 1 | 111.3 µs |
| vercos | 0.7 | 714.9 ns |
| versin | 0.7 | 658.7 ns |
| zatahp | 2.3, 1.4 | 26.6 µs |
| zatahp (integer order) | -4, 0.75 | 32.7 µs |
| zeta | 2.345 | 58.0 µs |
| zeta_pair | 2.345 | 106.3 µs |
| zetah | 2.3, 1.4 | 19.1 µs |
| zetainv | 2 | 1.231 ms |
| zetainvn | 0, 1 | 2.341 ms |
| zetap | 2.345 | 77.7 µs |
| zetapinv | -1 | 4.423 ms |

### `qfloat`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678 | 3.7 µs |
| Ei | 2.345678 | 3.1 µs |
| Li | 2.345 | 3.1 µs |
| abs | 0.7 | 3.0 ns |
| acos | 0.7 | 716.1 ns |
| acosec | 2.345 | 695.5 ns |
| acosech | 0.7 | 712.7 ns |
| acosh | 2.345 | 739.1 ns |
| acot | 0.7 | 549.0 ns |
| acoth | 2.345 | 732.1 ns |
| add | 0.7, 0.7 | 8.2 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 85.5 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 548.8 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 922.5 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 350.9 µs |
| arccovercos | 0.5 | 685.1 ns |
| arccoversin | 0.5 | 827.5 ns |
| archacovercos | 0.5 | 26.6 ns |
| archacoversin | 0.5 | 28.2 ns |
| archavercos | 0.5 | 159.2 ns |
| archaversin | 0.5 | 157.2 ns |
| arcvercos | 0.5 | 723.3 ns |
| arcversin | 0.5 | 806.3 ns |
| asec | 2.345 | 816.7 ns |
| asech | 0.7 | 913.2 ns |
| asin | 0.7 | 801.7 ns |
| asinh | 0.7 | 683.8 ns |
| atan | 0.7 | 457.4 ns |
| atan2 | 0.5, -0.75 | 609.1 ns |
| atanh | 0.7 | 646.3 ns |
| bessel_I | 2, 0.7 | 3.7 µs |
| bessel_J | 2, 0.7 | 1.5 µs |
| bessel_K | 2, 0.7 | 14.5 µs |
| bessel_Y | 2, 0.7 | 16.1 µs |
| beta | 2.3, 4.5 | 5.3 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 10.1 µs |
| binomial | 5, 2 | 157.3 ns |
| chebyshev_Tn | 2, 0.7 | 45.9 ns |
| chebyshev_Un | 2, 0.7 | 44.1 ns |
| circ | 0.7 | 19.0 ns |
| clausen | 3, 0.7 | 9.6 µs |
| clausen2 | 0.7 | 2.7 µs |
| clausen2inv | 0.5 | 55.4 µs |
| cos | 0.7 | 599.0 ns |
| cosec | 0.7 | 635.2 ns |
| cosech | 0.7 | 863.4 ns |
| cosh | 0.7 | 873.0 ns |
| cot | 0.7 | 1.1 µs |
| coth | 0.7 | 782.8 ns |
| covercos | 0.7 | 594.4 ns |
| coversin | 0.7 | 634.7 ns |
| cubrt | 0.7 | 324.1 ns |
| digamma | 2.345 | 3.4 µs |
| digammainv | 1 | 200.3 µs |
| dilog | 0.7 | 7.0 µs |
| diloginv | 0.5 | 53.3 µs |
| div | 0.7, 0.7 | 17.9 ns |
| erf | 0.7 | 1.3 µs |
| erfc | 0.7 | 1.6 µs |
| erfcinv | 0.5 | 45.5 ns |
| erfinv | 0.5 | 34.5 ns |
| exp | 1.23456789 | 827.8 ns |
| factorialinv | 2 | 36.6 µs |
| floor | 0.7 | 20.0 ns |
| gamma | 2.345 | 2.0 µs |
| gammainc_P | 2.3, 1.4 | 7.2 µs |
| gammainc_Q | 2.3, 1.4 | 7.3 µs |
| gammainc_lower | 2.3, 1.4 | 9.2 µs |
| gammainc_upper | 2.3, 1.4 | 9.1 µs |
| gammainv | 9.5 | 56.9 µs |
| gammainv_m1 | 2 | 41.0 µs |
| hacovercos | 0.7 | 582.7 ns |
| hacoversin | 0.7 | 652.8 ns |
| harmonic_poly | 2, 0.7 | 119.8 ns |
| havercos | 0.7 | 616.4 ns |
| haversin | 0.7 | 630.9 ns |
| hermite_Hn | 2, 0.7 | 47.8 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 4.1 µs |
| hypot | 0.7, 1.2 | 155.3 ns |
| invE1 | 0.25 | 36.7 µs |
| invEi | 1 | 34.7 µs |
| invLi | 1 | 69.2 µs |
| invsinc | 0.5 | 18.9 µs |
| invzetah_a | 1, 2 | 247.7 µs |
| invzetah_s | 1, 1.5 | 4.677 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 14.4 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 382.8 ns |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 58.5 µs |
| lambert_S (unit-circle base) | 0.001 | 409.8 µs |
| lambert_W0 | 0.7 | 43.9 µs |
| lambert_Wm1 | -0.2 | 6.2 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 16.4 µs |
| ldexp | 1.23456789, 3 | 12.9 ns |
| legendre_chi | 2, 0.7 | 16.1 µs |
| lerch_phi | 0.3, 2, 1.4 | 6.3 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 21.3 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 20.7 µs |
| lg | 2.345678 | 643.1 ns |
| lgamma | 2.345 | 3.7 µs |
| lgammainv | 1 | 28.7 µs |
| lgammainv_m1 | 1 | 41.1 µs |
| ln | 2.345678 | 521.7 ns |
| log | 2.345678 | 522.0 ns |
| log10 | 2.345678 | 508.5 ns |
| logbeta | 2.3, 4.5 | 11.0 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 8.3 µs |
| lommel_S | 0.5, 0.7, 1.2 | 3.2 µs |
| mul | 0.7, 0.7 | 9.2 ns |
| mul_pow10 | 1.23456789, 3 | 41.6 ns |
| neg | 0.7 | 2.4 ns |
| normal_cdf | 0.7 | 1.5 µs |
| normal_logpdf | 0.7 | 40.8 ns |
| normal_logpdfinv | -2 | 740.0 ns |
| normal_pdf | 0.7 | 726.7 ns |
| normal_pdfinv | 0.125 | 2.1 µs |
| polygamma | 3, 2.345 | 3.1 µs |
| polylog | 2, 0.7 | 6.5 µs |
| polylog1 | 0.7 | 532.6 ns |
| polylog1inv | 0.5 | 2.0 µs |
| pow | 1.23456789, 3.5 | 1.2 µs |
| pow10 | 3 | 24.0 ns |
| pow_int | 1.23456789, 3 | 32.2 ns |
| pow_integer | 1.23456789, 3 | 43.6 ns |
| productlog | 0.7 | 44.2 µs |
| qdigamma | 0.5, 2.3 | 13.9 µs |
| rect | 0.7 | 20.7 ns |
| root | 1.2345, 3 | 374.8 ns |
| round | 0.7 | 56.2 ns |
| roundn | 1.23456789, 3 | 518.2 ns |
| rounds | 1.23456789, 3 | 792.9 ns |
| sec | 0.7 | 525.1 ns |
| sech | 0.7 | 803.0 ns |
| sgn | 0.7 | 8.2 ns |
| sin | 0.567 | 560.3 ns |
| sinc | 0.7 | 604.3 ns |
| sinh | 0.7 | 1.0 µs |
| sqr | 0.7 | 9.0 ns |
| sqrt | 1.23456789 | 62.1 ns |
| step | 0.7 | 9.4 ns |
| struve_H | 2, 0.7 | 7.6 µs |
| struve_L | 2, 0.7 | 6.4 µs |
| sub | 0.7, 0.7 | 9.1 ns |
| tan | 0.7 | 1.4 µs |
| tanh | 0.7 | 764.0 ns |
| tetragamma | 2.345 | 2.6 µs |
| tetragammainv | -1 | 153.9 µs |
| tri | 0.7 | 16.6 ns |
| trigamma | 2.345 | 2.3 µs |
| trigammainv | 1 | 230.3 µs |
| vercos | 0.7 | 581.9 ns |
| versin | 0.7 | 603.9 ns |
| zatahp | 2.3, 1.4 | 89.6 µs |
| zatahp (integer order) | -4, 0.75 | 38.4 µs |
| zeta | 2.345 | 69.1 µs |
| zetah | 2.3, 1.4 | 87.0 µs |
| zetainv | 2 | 1.677 ms |
| zetap | 2.345 | 72.4 µs |
| zetapinv | -1 | 8.200 ms |

### `qcomplex`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678+0.125i | 15.8 µs |
| Ei | 2.345678+0.125i | 15.2 µs |
| Li | 2.345+0.125i | 13.0 µs |
| abs | 0.7+0.125i | 160.5 ns |
| acos | 0.7+0.125i | 1.6 µs |
| acosec | 2.345+0.125i | 2.0 µs |
| acosech | 0.7+0.125i | 1.9 µs |
| acosh | 2.345+0.125i | 2.4 µs |
| acot | 0.7+0.125i | 2.7 µs |
| acoth | 2.345+0.125i | 1.6 µs |
| add | 0.7+0.125i, 0.7+0.125i | 20.3 ns |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 563.3 µs |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 930.2 µs |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 932.4 µs |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 1.126 ms |
| arccovercos | 0.5+0.125i | 1.6 µs |
| arccoversin | 0.5+0.125i | 1.6 µs |
| archacovercos | 0.5+0.125i | 778.7 ns |
| archacoversin | 0.5+0.125i | 781.0 ns |
| archavercos | 0.5+0.125i | 815.6 ns |
| archaversin | 0.5+0.125i | 815.3 ns |
| arcvercos | 0.5+0.125i | 2.2 µs |
| arcversin | 0.5+0.125i | 1.8 µs |
| arg | 0.7+0.125i | 746.5 ns |
| asec | 2.345+0.125i | 2.1 µs |
| asech | 0.7+0.125i | 2.5 µs |
| asin | 0.7+0.125i | 1.9 µs |
| asinh | 0.7+0.125i | 1.9 µs |
| atan | 0.7+0.125i | 2.6 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 2.7 µs |
| atanh | 0.7+0.125i | 1.6 µs |
| bessel_I | 2, 0.7+0.125i | 53.1 µs |
| bessel_J | 2, 0.7+0.125i | 52.7 µs |
| bessel_K | 2, 0.7+0.125i | 104.9 µs |
| bessel_Y | 2, 0.7+0.125i | 107.1 µs |
| beta | 2.3+0.125i, 4.5+0.125i | 247.6 µs |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 241.4 µs |
| binomial | 5+0.125i, 2+0.125i | 171.5 µs |
| chebyshev_Tn | 2, 0.7+0.125i | 135.8 ns |
| chebyshev_Un | 2, 0.7+0.125i | 142.1 ns |
| circ | 0.7 | 27.5 ns |
| clausen | 3, 0.7+0.125i | 13.0 µs |
| clausen2 | 0.7+0.125i | 7.9 µs |
| clausen2inv | 0.5+0.125i | 225.7 µs |
| conj | 0.7+0.125i | 4.5 ns |
| cos | 0.7+0.125i | 1.8 µs |
| cosec | 0.7+0.125i | 1.8 µs |
| cosech | 0.7+0.125i | 1.8 µs |
| cosh | 0.7+0.125i | 1.7 µs |
| cot | 0.7+0.125i | 1.9 µs |
| coth | 0.7+0.125i | 1.9 µs |
| covercos | 0.7+0.125i | 1.7 µs |
| coversin | 0.7+0.125i | 1.8 µs |
| cubrt | 0.7+0.125i | 2.9 µs |
| digamma | 2.345+0.125i | 6.6 µs † |
| digammainv | 1+0.125i | 6.382 ms |
| dilog | 0.7+0.125i | 24.3 µs |
| diloginv | 0.5+0.125i | 4.206 ms |
| div | 0.7+0.125i, 0.7+0.125i | 161.8 ns |
| erf | 0.7+0.125i | 26.9 µs |
| erfc | 0.7+0.125i | 21.8 µs |
| erfcinv | 0.5+0.125i | 90.7 µs |
| erfinv | 0.5+0.125i | 96.6 µs |
| exp | 1.23456789+0.125i | 1.7 µs |
| factorialinv | 2+0.125i | 1.364 ms |
| floor | 0.7+0.125i | 42.5 ns |
| gamma | 2.345+0.125i | 77.3 µs |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 100.5 µs |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 96.6 µs |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 19.3 µs |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 108.3 µs |
| gammainv | 9.5+0.125i | 1.272 ms † |
| gammainv_m1 | 2+0.125i | 1.291 ms |
| hacovercos | 0.7+0.125i | 1.8 µs |
| hacoversin | 0.7+0.125i | 1.8 µs |
| harmonic_poly | 2, 0.7+0.125i | 189.0 ns |
| havercos | 0.7+0.125i | 1.8 µs |
| haversin | 0.7+0.125i | 1.9 µs |
| hermite_Hn | 2, 0.7+0.125i | 122.2 ns |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 16.6 µs |
| hypot | 0.7+0.125i, 1.2+0.125i | 522.5 ns |
| imag_part | 0.7+0.125i | 3.3 ns |
| inv | 0.7+0.125i | 91.7 ns |
| invE1 | 0.25+0.125i | 331.8 µs |
| invEi | 1+0.125i | 247.8 µs |
| invLi | 1+0.125i | 234.7 µs |
| invsinc | 0.5+0.125i | 3.391 ms |
| invzetah_a | 1+0.125i, 2 | 24.624 ms |
| invzetah_s | 1+0.125i, 1.5 | 58.123 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 67.9 µs |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 1.1 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 185.3 µs |
| lambert_S (unit-circle base) | 0.001 | 397.4 µs |
| lambert_W0 | 0.7+0.125i | 16.9 µs |
| lambert_Wm1 | -0.2+0.125i | 11.2 µs |
| lambert_Wn | 1, 0.7+0.125i | 12.1 µs |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 74.7 µs |
| ldexp | 1.23456789+0.125i, 3 | 25.1 ns |
| legendre_chi | 2, 0.7+0.125i | 94.9 µs |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 232.0 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 101.6 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 445.8 µs |
| lg | 2.345678+0.125i | 1.2 µs |
| lgamma | 2.345+0.125i | 73.0 µs |
| lgammainv | 1+0.125i | 1.392 ms |
| lgammainv_m1 | 1+0.125i | 1.295 ms |
| ln | 2.345678+0.125i | 1.4 µs |
| log | 2.345678+0.125i | 1.2 µs |
| log10 | 2.345678+0.125i | 1.2 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 224.6 µs |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 191.5 µs |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 146.8 µs |
| mul | 0.7+0.125i, 0.7+0.125i | 50.9 ns |
| neg | 0.7+0.125i | 6.8 ns |
| normal_cdf | 0.7+0.125i | 28.1 µs |
| normal_logpdf | 0.7+0.125i | 98.1 ns |
| normal_logpdfinv | -2+0.125i | 3.3 µs |
| normal_pdf | 0.7+0.125i | 1.8 µs |
| normal_pdfinv | 0.125+0.125i | 5.2 µs |
| polygamma | 3, 2.345+0.125i | 9.0 µs |
| polylog | 2, 0.7+0.125i | 26.4 µs |
| polylog1 | 0.7+0.125i | 1.5 µs |
| polylog1inv | 0.5+0.125i | 7.1 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4.0 µs |
| pow_integer | 1.23456789+0.125i, 3 | 138.7 ns |
| productlog | 0.7+0.125i | 15.7 µs |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 70.3 µs |
| real_part | 0.7+0.125i | 3.2 ns |
| rect | 0.7 | 26.3 ns |
| root | 1.2345+0.125i, 3 | 3.6 µs |
| round | 0.7+0.125i | 107.8 ns |
| roundn | 1.23456789+0.125i, 3 | 747.8 ns |
| rounds | 1.23456789+0.125i, 3 | 1.7 µs |
| sec | 0.7+0.125i | 2.0 µs |
| sech | 0.7+0.125i | 2.0 µs |
| sgn | 0.7 | 14.2 ns |
| sin | 0.567+0.125i | 1.9 µs |
| sinc | 0.7+0.125i | 2.3 µs |
| sinh | 0.7+0.125i | 2.4 µs |
| sqr | 0.7+0.125i | 61.1 ns |
| sqrt | 1.23456789+0.125i | 496.3 ns |
| step | 0.7 | 15.4 ns |
| struve_H | 2, 0.7+0.125i | 79.2 µs |
| struve_L | 2, 0.7+0.125i | 78.9 µs |
| sub | 0.7+0.125i, 0.7+0.125i | 22.8 ns |
| tan | 0.7+0.125i | 2.0 µs |
| tanh | 0.7+0.125i | 2.2 µs |
| tetragamma | 2.345+0.125i | 9.4 µs |
| tetragammainv | -1+0.125i | 6.480 ms |
| tri | 0.7 | 23.2 ns |
| trigamma | 2.345+0.125i | 5.9 µs |
| trigammainv | 1+0.125i | 7.073 ms |
| vercos | 0.7+0.125i | 1.8 µs |
| versin | 0.7+0.125i | 2.0 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 235.5 µs |
| zatahp (integer order) | -4, 0.75+0.125i | 112.4 µs |
| zeta | 2.345+0.125i | 152.2 µs |
| zetah | 2.3+0.125i, 1.4+0.125i | 235.5 µs |
| zetainv | 2+0.125i | 41.365 ms |
| zetainvn | 0, 1 | 3.045 ms |
| zetap | 2.345+0.125i | 156.1 µs |
| zetapinv | -1+0.125i | 145.697 ms |

### Floating point real

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits | 8192 bits |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 16.6 µs | 39.7 µs | 79.0 µs | 133.0 µs | 453.2 µs | 2.362 ms | 11.737 ms |
| Ei | 2.345678 | 15.6 µs | 36.7 µs | 63.9 µs | 126.2 µs | 467.3 µs | 2.329 ms | 9.896 ms |
| Li | 2.345 | 17.3 µs | 39.1 µs | 80.8 µs | 134.7 µs | 442.8 µs | 2.297 ms | 10.953 ms |
| abs | 0.7 | 17.8 ns | 17.2 ns | 20.6 ns | 19.9 ns | 21.5 ns | 44.7 ns | 79.9 ns |
| acos | 0.7 | 7.9 µs | 13.4 µs | 18.5 µs | 28.4 µs | 72.5 µs | 261.2 µs | 1.060 ms |
| acosec | 2.345 | 5.8 µs | 9.8 µs | 15.9 µs | 26.1 µs | 73.3 µs | 231.9 µs | 1.016 ms |
| acosech | 0.7 | 3.8 µs | 8.0 µs | 11.1 µs | 18.4 µs | 40.2 µs | 142.0 µs | 480.8 µs |
| acosh | 2.345 | 3.3 µs | 6.8 µs | 12.7 µs | 17.6 µs | 41.1 µs | 134.8 µs | 462.9 µs |
| acot | 0.7 | 4.1 µs | 10.4 µs | 12.7 µs | 20.5 µs | 71.7 µs | 235.0 µs | 993.0 µs |
| acoth | 2.345 | 3.9 µs | 6.8 µs | 14.4 µs | 12.3 µs | 40.7 µs | 141.5 µs | 464.9 µs |
| add | 0.7, 0.7 | 38.1 ns | 29.7 ns | 36.0 ns | 34.4 ns | 43.5 ns | 70.4 ns | 122.3 ns |
| add_long | 17, 3 | 281.8 ns | 254.2 ns | 263.9 ns | 606.5 ns | 355.5 ns | 262.2 ns | 262.8 ns |
| addmul | 0.7, 0.7, 0.7 | 127.6 ns | 199.4 ns | 306.2 ns | 493.7 ns | 1.0 µs | 1.7 µs | 4.4 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 94.8 µs | 210.1 µs | 377.8 µs | 857.3 µs | 1.856 ms | 6.109 ms | 20.839 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.419 ms | 2.389 ms | 3.988 ms | 3.449 ms | 5.183 ms | 10.779 ms | 29.829 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 2.015 ms | 3.588 ms | 6.316 ms | 5.151 ms | 7.907 ms | 14.877 ms | 39.146 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 883.8 µs | 1.871 ms | 2.988 ms | 2.359 ms | 4.010 ms | 8.080 ms | 22.388 ms |
| arccovercos | 0.5 | 5.0 µs | 10.2 µs | 12.2 µs | 21.4 µs | 73.1 µs | 260.1 µs | 1.039 ms |
| arccoversin | 0.5 | 5.0 µs | 10.9 µs | 12.2 µs | 20.4 µs | 69.9 µs | 194.2 µs | 1.025 ms |
| archacovercos | 0.5 | 633.1 ns | 608.1 ns | 565.2 ns | 590.5 ns | 564.0 ns | 571.7 ns | 614.2 ns |
| archacoversin | 0.5 | 630.9 ns | 634.8 ns | 589.0 ns | 611.5 ns | 541.7 ns | 558.1 ns | 652.8 ns |
| archavercos | 0.5 | 1.5 µs | 1.5 µs | 1.5 µs | 1.5 µs | 1.4 µs | 1.5 µs | 2.1 µs |
| archaversin | 0.5 | 1.6 µs | 1.7 µs | 1.5 µs | 1.6 µs | 1.4 µs | 1.5 µs | 1.8 µs |
| arcvercos | 0.5 | 9.2 µs | 13.5 µs | 14.8 µs | 22.4 µs | 70.8 µs | 242.9 µs | 981.3 µs |
| arcversin | 0.5 | 6.4 µs | 12.8 µs | 15.1 µs | 23.4 µs | 83.8 µs | 237.4 µs | 1.013 ms |
| arg | 0.7 | 378.8 ns | 338.2 ns | 337.3 ns | 371.2 ns | 351.6 ns | 309.6 ns | 374.6 ns |
| asec | 2.345 | 9.0 µs | 10.9 µs | 16.4 µs | 26.4 µs | 73.1 µs | 241.9 µs | 994.0 µs |
| asech | 0.7 | 4.6 µs | 7.2 µs | 10.5 µs | 19.7 µs | 39.8 µs | 175.6 µs | 488.5 µs |
| asin | 0.7 | 6.8 µs | 10.3 µs | 13.8 µs | 19.9 µs | 68.8 µs | 223.8 µs | 997.6 µs |
| asinh | 0.7 | 5.1 µs † | 6.5 µs | 10.8 µs | 17.2 µs | 39.4 µs | 125.8 µs | 444.7 µs |
| atan | 0.7 | 6.0 µs † | 9.0 µs | 12.7 µs | 19.7 µs | 58.4 µs | 207.9 µs | 989.6 µs |
| atan2 | 0.5, -0.75 | 5.8 µs | 10.9 µs | 13.7 µs | 20.4 µs | 67.6 µs | 224.7 µs | 996.7 µs |
| atanh | 0.7 | 3.0 µs | 6.1 µs | 8.4 µs | 16.8 µs | 37.5 µs | 122.9 µs | 434.8 µs |
| bessel_I | 2, 0.7 | 4.8 µs | 13.1 µs | 23.2 µs | 48.7 µs | 169.1 µs | 929.7 µs | 4.391 ms |
| bessel_J | 2, 0.7 | 5.2 µs | 14.5 µs | 24.2 µs | 48.8 µs | 174.1 µs | 891.0 µs | 4.518 ms |
| bessel_K | 2, 0.7 | 26.0 µs | 61.1 µs | 90.8 µs | 159.1 µs | 498.2 µs | 1.998 ms | 10.347 ms |
| bessel_Y | 2, 0.7 | 32.4 µs | 60.2 µs | 93.1 µs | 165.8 µs | 491.1 µs | 2.037 ms | 9.926 ms |
| beta | 2.3, 4.5 | 112.8 µs | 242.9 µs | 398.8 µs | 661.5 µs | 2.467 ms | 11.560 ms | 64.288 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 94.9 µs | 198.0 µs | 320.7 µs | 561.6 µs | 1.965 ms | 10.560 ms | 59.969 ms |
| binomial | 5, 2 | 1.6 µs | 1.7 µs | 1.6 µs | 1.8 µs | 1.6 µs | 1.6 µs | 1.8 µs |
| ceil | 0.7 | 27.9 ns | 28.4 ns | 25.5 ns | 32.0 ns | 27.6 ns | 26.5 ns | 25.8 ns |
| chebyshev_Tn | 2, 0.7 | 922.3 ns | 1.1 µs | 1.1 µs | 1.4 µs | 2.2 µs | 4.2 µs | 9.5 µs |
| chebyshev_Un | 2, 0.7 | 994.6 ns | 1.1 µs | 1.1 µs | 1.7 µs | 2.2 µs | 4.5 µs | 9.3 µs |
| circ | 0.7 | 27.9 ns | 45.0 ns | 24.4 ns | 30.5 ns | 31.2 ns | 25.0 ns | 23.8 ns |
| clausen | 3, 0.7 | 18.1 µs | 39.2 µs | 60.3 µs | 91.7 µs | 454.9 µs | 1.863 ms | 9.456 ms |
| clausen2 | 0.7 | 20.4 µs | 43.7 µs | 67.8 µs | 115.5 µs | 432.7 µs | 2.305 ms | 12.850 ms |
| clausen2inv | 0.5 | 125.2 µs | 240.0 µs | 312.4 µs | 617.5 µs | 1.691 ms | 8.299 ms | 35.675 ms |
| conj | 0.7 | 17.0 ns | 19.8 ns | 22.0 ns | 22.4 ns | 26.5 ns | 37.5 ns | 70.7 ns |
| cos | 0.7 | 2.1 µs | 4.3 µs | 8.1 µs | 13.5 µs | 40.9 µs | 124.6 µs | 404.3 µs |
| cosec | 0.7 | 2.6 µs | 4.8 µs | 9.4 µs | 15.7 µs | 43.0 µs | 158.8 µs | 450.0 µs |
| cosech | 0.7 | 2.7 µs | 5.4 µs | 10.5 µs | 16.2 µs | 42.2 µs | 151.3 µs | 444.8 µs |
| cosh | 0.7 | 2.0 µs | 4.3 µs | 7.9 µs | 13.6 µs | 39.3 µs | 132.1 µs | 431.4 µs |
| cot | 0.7 | 2.6 µs | 6.1 µs | 10.1 µs | 16.8 µs | 42.6 µs | 147.1 µs | 449.9 µs |
| coth | 0.7 | 2.8 µs | 6.0 µs | 9.9 µs | 15.7 µs | 41.2 µs | 153.6 µs | 459.6 µs |
| covercos | 0.7 | 2.8 µs | 4.6 µs | 8.8 µs | 13.7 µs | 42.9 µs | 151.1 µs | 456.9 µs |
| coversin | 0.7 | 2.2 µs | 4.8 µs | 8.7 µs | 14.2 µs | 42.2 µs | 157.6 µs | 462.6 µs |
| cubrt | 0.7 | 687.9 ns | 1.2 µs | 1.4 µs | 1.7 µs | 3.2 µs | 9.3 µs | 22.5 µs |
| digamma | 2.345 | 29.3 µs | 78.9 µs | 142.0 µs | 241.5 µs | 806.9 µs | 3.220 ms | 16.119 ms |
| digammainv | 1 | 325.9 µs | 747.9 µs | 1.380 ms | 1.331 ms | 4.678 ms | 16.879 ms | 79.953 ms |
| dilog | 0.7 | 28.8 µs | 64.7 µs | 109.2 µs | 175.3 µs | 619.9 µs | 2.496 ms | 18.397 ms |
| diloginv | 0.5 | 91.2 µs | 206.9 µs | 477.5 µs | 426.3 µs | 1.655 ms | 7.149 ms | 35.895 ms |
| div | 0.7, 0.7 | 49.8 ns | 59.8 ns | 59.2 ns | 60.7 ns | 61.1 ns | 61.8 ns | 77.8 ns |
| erf | 0.7 | 11.5 µs | 23.8 µs | 45.7 µs | 94.1 µs | 396.6 µs | 1.546 ms | 9.746 ms |
| erfc | 0.7 | 12.2 µs | 22.7 µs | 47.0 µs | 82.0 µs | 296.7 µs | 1.580 ms | 10.857 ms |
| erfcinv | 0.5 | 45.3 µs | 83.8 µs | 137.5 µs | 249.5 µs | 882.7 µs | 3.829 ms | 23.901 ms |
| erfinv | 0.5 | 46.3 µs | 81.7 µs | 135.2 µs | 248.3 µs | 859.5 µs | 4.024 ms | 18.602 ms |
| exp | 1.23456789 | 2.4 µs | 5.4 µs | 9.3 µs | 14.4 µs | 31.9 µs | 99.6 µs | 431.3 µs |
| exp10 | 0.7 | 2.6 µs | 5.9 µs | 9.6 µs | 15.9 µs | 45.8 µs | 115.1 µs | 443.7 µs |
| exp2 | 0.7 | 2.6 µs | 5.9 µs | 8.9 µs | 15.3 µs | 43.6 µs | 98.7 µs | 433.5 µs |
| expm1 | 0.7 | 2.1 µs | 5.7 µs | 8.9 µs | 14.4 µs | 49.9 µs | 142.4 µs | 538.2 µs |
| factorialinv | 2 | 253.0 µs | 542.4 µs | 1.241 ms | 1.170 ms | 4.522 ms | 19.544 ms | 96.933 ms |
| floor | 0.7 | 25.1 ns | 25.3 ns | 27.0 ns | 29.9 ns | 24.8 ns | 24.8 ns | 26.8 ns |
| gamma | 2.345 | 34.9 µs | 72.0 µs | 139.0 µs | 255.3 µs | 734.7 µs | 3.879 ms | 22.131 ms |
| gammainc_P | 2.3, 1.4 | 96.1 µs | 197.9 µs | 332.2 µs | 528.2 µs | 2.140 ms | 8.419 ms | 44.941 ms |
| gammainc_Q | 2.3, 1.4 | 108.3 µs | 197.0 µs | 340.0 µs | 532.6 µs | 1.662 ms | 8.117 ms | 44.602 ms |
| gammainc_lower | 2.3, 1.4 | 58.8 µs | 117.3 µs | 171.8 µs | 307.0 µs | 1.030 ms | 5.103 ms | 24.185 ms |
| gammainc_upper | 2.3, 1.4 | 106.6 µs | 198.8 µs | 317.0 µs | 517.3 µs | 1.785 ms | 8.600 ms | 43.821 ms |
| gammainv | 9.5 | 272.3 µs | 481.8 µs | 876.8 µs | 1.354 ms | 4.565 ms | 18.575 ms | 119.211 ms |
| gammainv_m1 | 2 | 290.2 µs | 515.5 µs | 966.1 µs | 1.320 ms | 4.503 ms | 20.900 ms | 88.288 ms |
| hacovercos | 0.7 | 2.4 µs | 4.9 µs | 7.3 µs | 12.6 µs | 46.8 µs | 151.4 µs | 507.3 µs |
| hacoversin | 0.7 | 2.3 µs | 4.5 µs | 7.4 µs | 12.7 µs | 48.6 µs | 151.4 µs | 504.5 µs |
| harmonic_poly | 2, 0.7 | 2.0 µs | 1.8 µs | 1.9 µs | 2.5 µs | 4.3 µs | 8.3 µs | 21.9 µs |
| havercos | 0.7 | 1.8 µs | 3.7 µs | 6.7 µs | 11.6 µs | 49.2 µs | 149.2 µs | 493.2 µs |
| haversin | 0.7 | 1.8 µs | 3.6 µs | 6.8 µs | 11.6 µs | 49.3 µs | 153.1 µs | 518.1 µs |
| hermite_Hn | 2, 0.7 | 852.7 ns | 938.4 ns | 1.1 µs | 1.3 µs | 2.5 µs | 4.9 µs | 10.6 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 21.4 µs | 43.1 µs | 86.3 µs | 150.3 µs | 625.2 µs | 3.025 ms | 36.946 ms |
| hypot | 0.7, 1.2 | 317.3 ns | 555.2 ns | 851.1 ns | 1.1 µs | 2.8 µs | 6.5 µs | 21.2 µs |
| imag_part | 0.7 | 6.1 ns | 5.9 ns | 6.6 ns | 6.3 ns | 6.8 ns | 6.7 ns | 6.5 ns |
| inv | 0.7 | 148.6 ns | 224.8 ns | 322.4 ns | 508.1 ns | 1.6 µs | 4.9 µs | 14.1 µs |
| invE1 | 0.25 | 78.1 µs | 154.5 µs | 273.3 µs | 354.5 µs | 1.185 ms | 5.270 ms | 20.276 ms |
| invEi | 1 | 72.5 µs | 138.3 µs | 264.4 µs | 331.9 µs | 1.190 ms | 5.013 ms | 19.382 ms |
| invLi | 1 | 128.6 µs | 232.7 µs | 280.7 µs | 642.7 µs | 1.993 ms | 9.495 ms | 38.196 ms |
| invsinc | 0.5 | 30.3 µs | 44.8 µs | 81.5 µs | 83.3 µs | 248.5 µs | 810.5 µs | 2.626 ms |
| invzetah_a | 1, 2 | 458.0 µs | 872.8 µs | 1.395 ms | 1.838 ms | 5.431 ms | 19.620 ms | 80.490 ms |
| invzetah_s | 1, 1.5 | 696.6 µs | 1.173 ms | 1.683 ms | 4.629 ms | 5.550 ms | 13.439 ms | 34.503 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 36.3 µs | 52.5 µs | 63.0 µs | 85.8 µs | 264.6 µs | 861.6 µs | 2.192 ms |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.8 µs | 1.9 µs | 1.7 µs | 1.8 µs | 2.7 µs | 2.0 µs | 1.8 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 136.1 µs | 266.5 µs | 381.6 µs | 1.416 ms | 1.830 ms | 7.167 ms | 25.584 ms |
| lambert_S (unit-circle base) | 0.001 | 4.850 ms | 6.583 ms | 7.153 ms | 12.951 ms | 22.176 ms | 56.536 ms | 157.104 ms |
| lambert_W0 | 0.7 | 24.1 µs | 40.7 µs | 56.6 µs | 99.7 µs | 258.5 µs | 609.5 µs | 1.789 ms |
| lambert_Wm1 | -0.2 | 25.1 µs | 45.2 µs | 57.4 µs | 104.3 µs | 253.1 µs | 748.6 µs | 1.946 ms |
| lambert_Wn | 1, 0.7 | 49.6 µs | 111.8 µs | 122.0 µs | 241.3 µs | 520.8 µs | 1.217 ms | 3.751 ms |
| lauricella_F | 0.5, 0.3, 2.5 | 717.5 µs | 1.643 ms | 2.498 ms | 3.981 ms | 9.445 ms | 33.990 ms | 139.135 ms |
| ldexp | 1.23456789, 3 | 64.8 ns | 62.1 ns | 63.1 ns | 55.4 ns | 62.3 ns | 76.0 ns | 106.1 ns |
| legendre_chi | 2, 0.7 | 135.8 µs | 265.6 µs | 413.0 µs | 767.7 µs | 2.245 ms | 9.119 ms | 55.307 ms |
| lerch_phi | 0.3, 2, 1.4 | 51.4 µs | 1.8 µs | 1.9 µs | 1.7 µs | 2.4 µs | 2.0 µs | 2.0 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 21.8 µs | 22.8 µs | 31.4 µs | 22.9 µs | 31.3 µs | 28.0 µs | 23.0 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 21.4 µs | 26.3 µs | 25.5 µs | 31.0 µs | 31.5 µs | 21.4 µs | 35.0 µs |
| lg | 2.345678 | 2.8 µs | 4.5 µs | 8.0 µs | 11.7 µs | 29.3 µs | 107.8 µs | 460.7 µs |
| lgamma | 2.345 | 47.7 µs † | 78.7 µs | 125.7 µs | 195.5 µs | 683.1 µs | 4.145 ms | 20.497 ms |
| lgammainv | 1 | 276.3 µs | 549.4 µs | 992.6 µs | 1.249 ms | 4.296 ms | 19.635 ms | 92.394 ms |
| lgammainv_m1 | 1 | 277.7 µs | 550.6 µs | 1.002 ms | 1.448 ms | 5.150 ms | 18.738 ms | 97.686 ms |
| ln | 2.345678 | 3.2 µs | 3.8 µs | 6.7 µs | 10.1 µs | 28.4 µs | 121.9 µs | 415.3 µs |
| log | 2.345678 | 3.2 µs | 4.1 µs | 6.6 µs | 10.7 µs | 29.7 µs | 125.9 µs | 446.2 µs |
| log10 | 2.345678 | 3.4 µs | 4.3 µs | 6.7 µs | 11.4 µs | 30.8 µs | 126.7 µs | 484.0 µs |
| log1p | 0.7 | 3.6 µs | 6.0 µs | 9.4 µs | 17.4 µs | 43.7 µs | 124.9 µs | 450.5 µs |
| log2 | 2.345678 | 3.1 µs | 4.6 µs | 6.7 µs | 13.2 µs | 32.2 µs | 128.2 µs | 449.3 µs |
| logbeta | 2.3, 4.5 | 109.3 µs | 213.1 µs | 346.0 µs | 577.2 µs | 3.322 ms | 11.541 ms | 55.082 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 98.5 µs | 188.0 µs | 330.8 µs | 563.9 µs | 2.095 ms | 9.514 ms | 65.532 ms |
| lommel_S | 0.5, 0.7, 1.2 | 26.4 µs | 58.2 µs | 101.8 µs | 322.7 µs | 1.980 ms | 7.244 ms | 33.956 ms |
| mul | 0.7, 0.7 | 78.7 ns | 144.0 ns | 164.2 ns | 255.1 ns | 597.7 ns | 1.4 µs | 3.8 µs |
| mul_long | 17, 3 | 250.1 ns | 378.3 ns | 237.7 ns | 283.4 ns | 249.3 ns | 247.7 ns | 250.4 ns |
| mul_pow10 | 1.23456789, 3 | 104.7 ns | 136.3 ns | 115.6 ns | 131.8 ns | 154.1 ns | 192.8 ns | 317.1 ns |
| neg | 0.7 | 15.1 ns | 21.9 ns | 21.3 ns | 18.4 ns | 27.0 ns | 39.5 ns | 72.0 ns |
| normal_cdf | 0.7 | 4.9 µs | 22.1 µs | 30.0 µs | 74.0 µs | 309.9 µs | 1.526 ms | 9.437 ms |
| normal_logpdf | 0.7 | 145.3 ns | 233.6 ns | 257.9 ns | 469.4 ns | 763.2 ns | 1.6 µs | 3.9 µs |
| normal_logpdfinv | -2 | 309.0 ns | 491.7 ns | 1.2 µs | 1.7 µs | 2.0 µs | 3.8 µs | 10.2 µs |
| normal_pdf | 0.7 | 2.4 µs | 6.4 µs | 10.7 µs | 19.0 µs | 48.3 µs | 107.9 µs | 387.8 µs |
| normal_pdfinv | 0.125 | 1.2 µs | 1.7 µs | 2.1 µs | 2.2 µs | 2.9 µs | 4.8 µs | 11.9 µs |
| polygamma | 3, 2.345 | 43.9 µs | 200.2 µs | 312.6 µs | 477.3 µs | 1.618 ms | 5.181 ms | 28.993 ms |
| polylog | 2, 0.7 | 27.9 µs | 54.2 µs | 113.5 µs | 176.8 µs | 638.9 µs | 2.607 ms | 12.995 ms |
| polylog1 | 0.7 | 2.7 µs | 5.0 µs | 7.9 µs | 15.5 µs | 40.2 µs | 124.4 µs | 440.4 µs |
| polylog1inv | 0.5 | 2.5 µs | 4.6 µs | 6.4 µs | 10.0 µs | 24.9 µs | 59.0 µs | 136.4 µs |
| pow | 1.23456789, 3.5 | 871.0 ns | 2.4 µs | 3.7 µs | 6.8 µs | 14.2 µs | 59.0 µs | 141.1 µs |
| pow10 | 3 | 60.3 ns | 55.7 ns | 62.7 ns | 65.0 ns | 63.2 ns | 59.2 ns | 55.4 ns |
| pow_int | 1.23456789, 3 | 225.6 ns | 411.3 ns | 540.3 ns | 921.5 ns | 1.9 µs | 5.3 µs | 13.4 µs |
| pow_integer | 1.23456789, 3 | 196.1 ns | 389.6 ns | 560.9 ns | 944.0 ns | 1.9 µs | 5.0 µs | 13.2 µs |
| productlog | 0.7 | 25.0 µs | 45.3 µs | 58.2 µs | 124.2 µs | 258.2 µs | 640.6 µs | 1.693 ms |
| qdigamma | 0.5, 2.3 | 224.8 µs | 505.6 µs | 842.4 µs | 3.651 ms | 5.938 ms | 18.900 ms | 91.075 ms |
| real_part | 0.7 | 17.8 ns | 20.0 ns | 21.5 ns | 25.2 ns | 32.9 ns | 41.1 ns | 85.2 ns |
| rect | 0.7 | 27.5 ns | 28.1 ns | 24.9 ns | 25.1 ns | 27.0 ns | 26.8 ns | 25.6 ns |
| root | 1.2345, 3 | 1.3 µs | 1.6 µs | 1.8 µs | 2.3 µs | 4.3 µs | 10.6 µs | 25.2 µs |
| round | 0.7 | 31.0 ns | 31.4 ns | 31.8 ns | 31.5 ns | 31.1 ns | 31.6 ns | 29.5 ns |
| roundn | 1.23456789, 3 | 376.8 ns | 435.9 ns | 435.3 ns | 484.5 ns | 664.9 ns | 1.1 µs | 1.4 µs |
| rounds | 1.23456789, 3 | 659.4 ns | 747.3 ns | 718.6 ns | 825.6 ns | 911.9 ns | 1.5 µs | 1.9 µs |
| sec | 0.7 | 3.0 µs | 4.6 µs | 8.0 µs | 15.5 µs | 42.3 µs | 146.6 µs | 413.5 µs |
| sech | 0.7 | 3.1 µs | 4.3 µs | 10.9 µs | 14.5 µs | 40.8 µs | 143.6 µs | 435.9 µs |
| sgn | 0.7 | 22.0 ns | 20.7 ns | 21.4 ns | 65.5 ns | 20.3 ns | 21.9 ns | 19.8 ns |
| sin | 0.567 | 2.2 µs | 4.7 µs | 9.7 µs | 17.7 µs | 40.3 µs | 151.1 µs | 457.0 µs |
| sinc | 0.7 | 4.4 µs | 6.8 µs | 12.3 µs | 21.9 µs | 46.1 µs | 135.5 µs | 537.1 µs |
| sincos | 0.7 | 2.5 µs | 4.4 µs | 8.9 µs | 17.4 µs | 42.6 µs | 133.8 µs | 458.6 µs |
| sinh | 0.7 | 2.3 µs | 5.1 µs | 10.2 µs | 19.0 µs | 33.9 µs | 108.3 µs | 449.0 µs |
| sinhcosh | 0.7 | 2.5 µs | 4.4 µs | 8.5 µs | 18.5 µs | 41.9 µs | 142.1 µs | 471.9 µs |
| sqr | 0.7 | 70.5 ns | 104.7 ns | 174.4 ns | 228.4 ns | 558.6 ns | 1.4 µs | 4.2 µs |
| sqrt | 1.23456789 | 243.5 ns | 373.1 ns | 531.6 ns | 661.1 ns | 1.3 µs | 3.3 µs | 9.7 µs |
| step | 0.7 | 22.4 ns | 18.2 ns | 19.6 ns | 23.7 ns | 19.4 ns | 19.5 ns | 19.0 ns |
| struve_H | 2, 0.7 | 12.1 µs | 27.1 µs | 42.7 µs | 89.0 µs | 1.433 ms | 1.507 ms | 6.017 ms |
| struve_L | 2, 0.7 | 14.5 µs | 28.4 µs | 45.1 µs | 83.9 µs | 324.7 µs | 1.490 ms | 6.265 ms |
| sub | 0.7, 0.7 | 27.3 ns | 26.9 ns | 27.8 ns | 33.4 ns | 34.9 ns | 35.1 ns | 47.2 ns |
| submul | 0.7, 0.7, 0.7 | 127.9 ns | 209.5 ns | 302.8 ns | 404.5 ns | 754.3 ns | 1.6 µs | 4.0 µs |
| tan | 0.7 | 3.0 µs | 5.9 µs | 9.1 µs | 13.8 µs | 47.6 µs | 137.7 µs | 483.6 µs |
| tanh | 0.7 | 3.3 µs | 6.3 µs | 9.0 µs | 13.8 µs | 46.6 µs | 132.9 µs | 611.6 µs |
| tetragamma | 2.345 | 38.9 µs | 125.1 µs | 215.4 µs | 306.1 µs | 1.085 ms | 4.134 ms | 21.920 ms |
| tetragammainv | -1 | 251.2 µs | 739.3 µs | 989.0 µs | 1.797 ms | 4.343 ms | 15.707 ms | 81.971 ms |
| tri | 0.7 | 127.4 ns | 117.7 ns | 126.7 ns | 125.1 ns | 145.0 ns | 198.6 ns | 315.7 ns |
| trigamma | 2.345 | 35.6 µs | 93.6 µs | 205.3 µs | 245.1 µs | 805.7 µs | 3.625 ms | 19.754 ms |
| trigammainv | 1 | 392.2 µs | 853.4 µs | 1.224 ms | 2.052 ms | 5.352 ms | 18.930 ms | 85.908 ms |
| vercos | 0.7 | 2.2 µs | 3.6 µs | 7.8 µs | 11.4 µs | 44.4 µs | 198.9 µs | 450.5 µs |
| versin | 0.7 | 2.2 µs | 3.8 µs | 10.2 µs | 11.7 µs | 56.0 µs | 214.0 µs | 442.7 µs |
| zatahp | 2.3, 1.4 | 86.9 µs | 147.5 µs | 269.4 µs | 384.1 µs | 1.223 ms | 6.019 ms | 26.507 ms |
| zatahp (integer order) | -4, 0.75 | 65.7 µs | 121.1 µs | 151.9 µs | 320.1 µs | 678.9 µs | 3.431 ms | 17.877 ms |
| zeta | 2.345 | 78.9 µs | 90.4 µs | 126.3 µs | 207.2 µs | 606.0 µs | 1.934 ms | 4.856 ms |
| zeta_pair | 2.345 | 212.5 µs | 180.2 µs | 273.1 µs | 419.5 µs | 1.200 ms | 3.496 ms | 9.148 ms |
| zetah | 2.3, 1.4 | 59.3 µs | 98.2 µs | 150.5 µs | 239.0 µs | 634.4 µs | 3.023 ms | 12.413 ms |
| zetainv | 2 | 1.458 ms | 1.725 ms | 2.180 ms | 3.122 ms | 8.521 ms | 12.681 ms | 32.847 ms |
| zetainvn | 0, 1 | 1.303 ms | 1.243 ms | 2.286 ms | 2.634 ms | 6.777 ms | 17.733 ms | 62.136 ms |
| zetap | 2.345 | 165.5 µs | 136.8 µs | 254.1 µs | 352.7 µs | 969.6 µs | 2.760 ms | 9.344 ms |
| zetapinv | -1 | 6.600 ms | 6.653 ms | 9.011 ms | 10.308 ms | 18.868 ms | 33.587 ms | 106.499 ms |

### Floating point complex

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits | 8192 bits |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 39.3 µs | 87.1 µs | 179.3 µs | 307.7 µs | 1.022 ms | 6.424 ms | 23.704 ms |
| Ei | 2.345678+0.125i | 39.8 µs | 85.1 µs | 173.8 µs | 292.7 µs | 989.8 µs | 4.184 ms | 21.160 ms |
| Li | 2.345+0.125i | 55.5 µs | 110.5 µs | 226.8 µs | 404.0 µs | 1.462 ms | 9.382 ms | 37.384 ms |
| abs | 0.7+0.125i | 375.5 ns | 560.5 ns | 796.9 ns | 1.1 µs | 2.1 µs | 5.0 µs | 14.7 µs |
| acos | 0.7+0.125i | 13.5 µs | 22.4 µs | 43.4 µs † | 62.3 µs | 121.4 µs | 381.5 µs | 1.453 ms |
| acosec | 2.345+0.125i | 24.5 µs | 41.8 µs | 76.0 µs | 112.3 µs | 270.1 µs | 911.3 µs | 3.108 ms |
| acosech | 0.7+0.125i | 13.8 µs | 20.8 µs | 39.3 µs | 52.9 µs | 130.5 µs | 440.7 µs | 1.390 ms |
| acosh | 2.345+0.125i | 11.9 µs | 19.0 µs | 28.8 µs | 50.6 µs | 125.2 µs | 429.9 µs | 1.317 ms |
| acot | 0.7+0.125i | 10.4 µs | 17.2 µs | 27.9 µs | 44.5 µs | 115.5 µs | 417.6 µs | 1.314 ms |
| acoth | 2.345+0.125i | 24.8 µs | 37.7 µs | 56.6 µs | 111.6 µs | 254.4 µs | 823.7 µs | 2.726 ms |
| add | 0.7+0.125i, 0.7+0.125i | 106.4 ns | 124.4 ns | 132.7 ns | 130.2 ns | 133.8 ns | 150.9 ns | 190.0 ns |
| add_long | 17+0.125i, 3 | 342.6 ns | 324.8 ns | 325.4 ns | 442.3 ns | 324.9 ns | 388.1 ns | 310.0 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 452.0 ns | 658.9 ns | 824.9 ns | 907.0 ns | 1.4 µs | 3.1 µs | 10.5 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 2.646 ms | 5.479 ms | 11.182 ms | 7.160 ms | 9.634 ms | 18.660 ms | 52.192 ms |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 4.080 ms | 8.010 ms | 13.633 ms | 12.387 ms | 15.939 ms | 30.549 ms | 86.075 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 4.581 ms | 9.152 ms | 14.284 ms | 12.296 ms | 16.631 ms | 35.283 ms | 114.250 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 4.010 ms | 8.498 ms | 15.495 ms | 11.378 ms | 16.494 ms | 32.588 ms | 92.150 ms |
| arccovercos | 0.5+0.125i | 9.9 µs | 21.2 µs | 29.3 µs | 48.2 µs | 112.4 µs | 456.4 µs | 1.407 ms |
| arccoversin | 0.5+0.125i | 9.8 µs | 17.7 µs | 26.9 µs | 36.0 µs | 95.3 µs | 409.7 µs | 1.760 ms |
| archacovercos | 0.5+0.125i | 24.8 µs | 42.7 µs | 69.7 µs | 86.1 µs | 187.8 µs | 666.6 µs | 2.483 ms |
| archacoversin | 0.5+0.125i | 25.6 µs | 41.6 µs | 64.4 µs | 113.4 µs | 186.3 µs | 622.2 µs | 2.390 ms |
| archavercos | 0.5+0.125i | 30.9 µs | 50.5 µs | 62.2 µs | 106.3 µs | 204.4 µs | 615.1 µs | 1.533 ms |
| archaversin | 0.5+0.125i | 31.2 µs | 46.6 µs | 64.0 µs | 83.8 µs | 198.3 µs | 620.9 µs | 1.686 ms |
| arcvercos | 0.5+0.125i | 14.5 µs | 19.5 µs | 27.1 µs | 48.2 µs | 116.9 µs | 401.3 µs | 1.424 ms |
| arcversin | 0.5+0.125i | 11.1 µs | 18.5 µs | 27.9 µs | 54.9 µs | 104.6 µs | 402.5 µs | 1.299 ms |
| arg | 0.7+0.125i | 5.6 µs | 8.6 µs | 10.1 µs | 23.9 µs | 65.7 µs | 272.9 µs | 891.4 µs |
| asec | 2.345+0.125i | 31.8 µs | 44.5 µs | 65.4 µs | 111.4 µs | 282.2 µs | 1.253 ms | 2.933 ms |
| asech | 0.7+0.125i | 12.7 µs | 18.8 µs | 27.8 µs | 40.9 µs | 108.9 µs | 529.9 µs | 1.340 ms |
| asin | 0.7+0.125i | 11.5 µs | 25.3 µs | 26.2 µs | 42.0 µs | 115.6 µs | 437.6 µs | 1.377 ms |
| asinh | 0.7+0.125i | 13.4 µs | 24.9 µs | 39.4 µs | 58.8 µs | 121.9 µs | 469.5 µs | 1.446 ms |
| atan | 0.7+0.125i | 10.3 µs | 24.0 µs † | 29.0 µs | 42.1 µs | 108.0 µs | 479.1 µs | 1.716 ms |
| atan2 | 0.5+0.125i, -0.75+0.125i | 33.3 µs | 59.0 µs | 100.8 µs | 95.6 µs | 255.5 µs | 861.0 µs | 3.210 ms |
| atanh | 0.7+0.125i | 8.3 µs | 19.6 µs | 34.5 µs | 39.0 µs | 106.0 µs | 466.3 µs | 1.505 ms |
| bessel_I | 2, 0.7+0.125i | 57.7 µs | 118.1 µs | 171.5 µs | 269.9 µs | 1.014 ms | 3.894 ms | 88.824 ms |
| bessel_J | 2, 0.7+0.125i | 59.3 µs | 116.9 µs | 166.2 µs | 355.4 µs | 899.5 µs | 3.919 ms | 97.907 ms |
| bessel_K | 2, 0.7+0.125i | 192.1 µs | 360.9 µs | 520.2 µs | 878.4 µs | 2.668 ms | 11.255 ms | 57.032 ms |
| bessel_Y | 2, 0.7+0.125i | 169.7 µs | 340.1 µs | 541.7 µs | 827.4 µs | 2.767 ms | 11.454 ms | 57.196 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 368.8 µs | 957.6 µs | 1.176 ms | 1.942 ms | 6.138 ms | 25.471 ms | 126.328 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 487.0 µs | 861.9 µs | 1.346 ms | 2.131 ms | 5.252 ms | 20.364 ms | 83.967 ms |
| binomial | 5+0.125i, 2+0.125i | 62.4 µs | 72.2 µs | 68.2 µs | 81.3 µs | 94.3 µs | 183.1 µs | 360.7 µs |
| ceil | 0.7+0.125i | 66.7 ns | 68.1 ns | 75.0 ns | 66.1 ns | 102.7 ns | 68.5 ns | 65.8 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.2 µs | 2.8 µs | 2.7 µs | 3.0 µs | 4.7 µs | 7.4 µs | 14.7 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.6 µs | 2.7 µs | 2.3 µs | 3.3 µs | 5.7 µs | 7.7 µs | 14.6 µs |
| circ | 0.7 | 120.3 ns | 121.2 ns | 114.4 ns | 124.7 ns | 138.6 ns | 130.0 ns | 138.1 ns |
| clausen | 3, 0.7+0.125i | 74.7 µs | 173.4 µs | 302.4 µs | 643.7 µs | 2.677 ms | 9.830 ms | 53.606 ms |
| clausen2 | 0.7+0.125i | 59.1 µs | 132.4 µs | 228.1 µs | 322.0 µs | 1.557 ms | 6.640 ms | 30.738 ms |
| clausen2inv | 0.5+0.125i | 378.5 µs | 671.1 µs | 1.178 ms | 1.473 ms | 3.762 ms | 12.775 ms | 83.607 ms |
| conj | 0.7+0.125i | 66.1 ns | 65.6 ns | 67.0 ns | 65.6 ns | 72.4 ns | 87.0 ns | 125.6 ns |
| cos | 0.7+0.125i | 5.8 µs | 8.6 µs | 17.1 µs | 23.2 µs | 74.4 µs | 188.5 µs | 641.1 µs |
| cosec | 0.7+0.125i | 7.4 µs | 11.2 µs | 19.3 µs | 27.6 µs | 74.3 µs | 202.6 µs | 661.0 µs |
| cosech | 0.7+0.125i | 7.8 µs | 11.2 µs | 18.3 µs | 34.5 µs | 76.3 µs | 206.9 µs | 636.8 µs |
| cosh | 0.7+0.125i | 6.0 µs | 10.0 µs | 17.3 µs | 21.9 µs | 67.2 µs | 190.7 µs | 665.0 µs |
| cot | 0.7+0.125i | 8.2 µs | 12.3 µs | 21.4 µs | 28.2 µs | 74.3 µs | 248.3 µs | 710.2 µs |
| coth | 0.7+0.125i | 8.4 µs | 12.7 µs | 20.6 µs | 25.6 µs | 66.4 µs | 237.2 µs | 581.2 µs |
| covercos | 0.7+0.125i | 6.0 µs | 10.1 µs | 17.0 µs | 26.6 µs | 72.7 µs | 202.6 µs | 633.9 µs |
| coversin | 0.7+0.125i | 5.9 µs | 11.6 µs | 16.3 µs | 25.3 µs | 85.7 µs | 202.6 µs | 631.6 µs |
| cubrt | 0.7+0.125i | 35.7 µs | 57.6 µs | 101.1 µs | 153.8 µs | 483.9 µs | 1.445 ms | 4.925 ms |
| digamma | 2.345+0.125i | 167.9 µs | 280.8 µs | 595.7 µs | 547.5 µs | 1.583 ms | 5.938 ms | 29.822 ms |
| digammainv | 1+0.125i | 6.010 ms | 7.936 ms | 8.590 ms | 9.855 ms | 14.827 ms | 44.482 ms | 148.273 ms |
| dilog | 0.7+0.125i | 56.3 µs | 99.3 µs | 195.2 µs | 304.5 µs | 1.246 ms | 5.461 ms | 20.803 ms |
| diloginv | 0.5+0.125i | 2.252 ms | 2.800 ms | 3.417 ms | 4.055 ms | 8.106 ms | 32.520 ms | 178.930 ms |
| div | 0.7+0.125i, 0.7+0.125i | 725.0 ns | 805.9 ns | 778.9 ns | 1.3 µs | 5.3 µs | 14.1 µs † | 52.2 µs |
| erf | 0.7+0.125i | 41.4 µs | 78.7 µs | 197.3 µs | 354.0 µs | 1.114 ms | 5.025 ms | 25.066 ms |
| erfc | 0.7+0.125i | 40.9 µs | 77.8 µs | 197.5 µs | 331.5 µs | 1.157 ms | 4.976 ms | 22.615 ms |
| erfcinv | 0.5+0.125i | 170.2 µs | 332.0 µs | 645.7 µs | 737.5 µs | 2.804 ms | 12.741 ms | 49.345 ms |
| erfinv | 0.5+0.125i | 164.4 µs | 328.8 µs | 658.3 µs | 741.7 µs | 2.720 ms | 12.515 ms | 49.075 ms |
| exp | 1.23456789+0.125i | 6.6 µs | 9.1 µs | 17.7 µs | 20.7 µs | 64.3 µs | 169.7 µs | 502.1 µs |
| exp10 | 0.7+0.125i | 17.4 µs | 25.5 µs | 47.2 µs | 66.9 µs | 189.6 µs | 568.5 µs | 1.644 ms |
| exp2 | 0.7+0.125i | 16.2 µs | 25.1 µs | 43.1 µs | 63.5 µs | 200.2 µs | 568.1 µs | 1.764 ms |
| expm1 | 0.7+0.125i | 6.8 µs | 10.6 µs | 16.3 µs | 21.9 µs | 66.8 µs | 163.4 µs | 468.3 µs |
| factorialinv | 2+0.125i | 1.859 ms | 3.023 ms | 3.800 ms | 5.812 ms | 16.132 ms | 63.299 ms | 291.512 ms |
| floor | 0.7+0.125i | 60.2 ns | 58.2 ns | 64.5 ns | 56.1 ns | 66.2 ns | 76.7 ns | 57.3 ns |
| gamma | 2.345+0.125i | 140.1 µs | 246.8 µs | 432.9 µs | 655.4 µs | 2.602 ms | 9.980 ms | 49.570 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 334.8 µs | 681.5 µs | 1.021 ms | 1.703 ms | 7.235 ms | 32.389 ms | 122.929 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 438.0 µs | 671.6 µs | 1.038 ms | 1.870 ms | 5.811 ms | 25.022 ms | 137.130 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 309.4 µs | 338.7 µs | 560.8 µs | 1.293 ms | 3.528 ms | 32.557 ms | 177.451 ms |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 316.1 µs | 662.8 µs | 1.067 ms | 1.674 ms | 5.892 ms | 26.258 ms | 122.215 ms |
| gammainv | 9.5+0.125i | 1.812 ms | 2.797 ms | 3.738 ms | 5.337 ms | 16.128 ms | 66.573 ms | 302.136 ms |
| gammainv_m1 | 2+0.125i | 1.912 ms | 2.752 ms | 3.294 ms | 5.166 ms | 15.321 ms | 59.597 ms | 341.961 ms |
| hacovercos | 0.7+0.125i | 5.1 µs | 9.8 µs | 14.9 µs | 22.1 µs | 72.4 µs | 210.8 µs | 834.6 µs |
| hacoversin | 0.7+0.125i | 5.2 µs | 10.0 µs | 17.7 µs | 21.7 µs | 73.0 µs | 216.2 µs | 585.5 µs |
| harmonic_poly | 2, 0.7+0.125i | 6.2 µs | 6.4 µs | 6.8 µs | 8.1 µs | 10.4 µs | 15.7 µs | 27.5 µs |
| havercos | 0.7+0.125i | 5.6 µs | 10.3 µs | 13.1 µs | 25.8 µs | 71.5 µs | 177.9 µs | 813.6 µs |
| haversin | 0.7+0.125i | 5.5 µs | 10.2 µs | 15.1 µs | 23.9 µs | 71.1 µs | 161.5 µs | 645.4 µs |
| hermite_Hn | 2, 0.7+0.125i | 4.2 µs | 3.2 µs | 3.1 µs | 2.7 µs | 4.7 µs | 7.3 µs | 13.8 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 77.0 µs | 76.0 µs | 171.3 µs | 244.9 µs | 941.2 µs | 3.542 ms | 98.660 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 1.6 µs | 2.1 µs | 1.9 µs | 1.9 µs | 3.7 µs | 7.8 µs | 33.6 µs |
| imag_part | 0.7+0.125i | 67.2 ns | 68.2 ns | 73.9 ns | 72.9 ns | 72.8 ns | 73.1 ns | 67.0 ns |
| inv | 0.7+0.125i | 958.7 ns | 1.1 µs | 1.5 µs | 1.9 µs | 4.0 µs | 10.2 µs | 30.8 µs |
| invE1 | 0.25+0.125i | 306.4 µs | 553.5 µs | 668.6 µs | 1.006 ms | 3.250 ms | 18.626 ms | 69.227 ms |
| invEi | 1+0.125i | 248.0 µs | 479.9 µs | 664.3 µs | 992.3 µs | 3.072 ms | 13.711 ms | 58.052 ms |
| invLi | 1+0.125i | 260.9 µs | 522.1 µs | 671.3 µs | 1.038 ms | 3.273 ms | 12.986 ms | 66.945 ms |
| invsinc | 0.5+0.125i | 1.544 ms | 2.532 ms | 3.185 ms | 5.199 ms | 14.237 ms | 47.666 ms | 224.851 ms |
| invzetah_a | 1+0.125i, 2 | 9.819 ms | 15.317 ms | 18.228 ms | 19.711 ms | 36.304 ms | 104.575 ms | 462.379 ms |
| invzetah_s | 1+0.125i, 1.5 | 9.227 ms | 10.761 ms | 10.507 ms | 14.039 ms | 23.236 ms | 58.710 ms | 145.407 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 175.5 µs | 297.7 µs | 567.3 µs | 770.3 µs | 1.872 ms | 6.521 ms | 25.997 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 8.0 µs | 9.6 µs | 9.9 µs | 11.4 µs | 9.6 µs | 10.3 µs | 11.4 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 599.5 µs | 1.036 ms | 1.589 ms | 2.569 ms | 8.834 ms | 29.458 ms | 115.415 ms |
| lambert_S (unit-circle base) | 0.001 | 4.742 ms | 6.374 ms | 8.117 ms | 11.189 ms | 24.304 ms | 56.502 ms | 158.372 ms |
| lambert_W0 | 0.7+0.125i | 42.5 µs | 115.7 µs | 103.3 µs | 217.7 µs | 487.2 µs | 1.194 ms | 3.598 ms |
| lambert_Wm1 | -0.2+0.125i | 40.3 µs | 110.3 µs | 123.4 µs | 243.1 µs | 489.4 µs | 1.299 ms | 4.737 ms |
| lambert_Wn | 1, 0.7+0.125i | 48.2 µs | 141.2 µs | 131.8 µs | 254.2 µs | 524.6 µs | 1.449 ms | 5.823 ms |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 2.386 ms | 5.522 ms | 9.361 ms | 10.817 ms | 41.358 ms | 123.335 ms | 505.037 ms |
| ldexp | 1.23456789+0.125i, 3 | 540.6 ns | 521.0 ns | 612.4 ns | 575.5 ns | 671.9 ns | 796.1 ns | 1.1 µs |
| legendre_chi | 2, 0.7+0.125i | 365.6 µs | 547.4 µs | 814.4 µs | 1.263 ms | 5.160 ms | 27.973 ms | 204.939 ms |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 162.4 µs | 2.0 µs | 1.9 µs | 2.0 µs | 2.4 µs | 2.2 µs | 5.1 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 42.6 µs | 44.4 µs | 44.3 µs | 43.1 µs | 49.4 µs | 43.7 µs | 67.8 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 170.0 µs | 2.0 µs | 1.9 µs | 2.0 µs | 1.9 µs | 2.2 µs | 3.0 µs |
| lg | 2.345678+0.125i | 9.5 µs | 15.4 µs | 25.3 µs | 45.5 µs | 136.3 µs | 494.2 µs | 1.254 ms |
| lgamma | 2.345+0.125i | 147.9 µs | 235.4 µs | 383.2 µs | 675.1 µs | 2.466 ms | 10.104 ms | 42.906 ms |
| lgammainv | 1+0.125i | 2.540 ms | 2.871 ms | 3.506 ms | 5.187 ms | 18.390 ms | 67.991 ms | 327.278 ms |
| lgammainv_m1 | 1+0.125i | 2.202 ms | 2.880 ms | 3.499 ms | 5.459 ms | 18.504 ms | 61.158 ms | 325.716 ms |
| ln | 2.345678+0.125i | 10.6 µs | 13.8 µs | 30.3 µs | 43.1 µs | 125.8 µs | 407.9 µs | 1.186 ms |
| log | 2.345678+0.125i | 10.1 µs | 17.3 µs | 23.5 µs | 44.4 µs | 124.8 µs | 417.8 µs | 1.198 ms |
| log10 | 2.345678+0.125i | 8.9 µs | 17.7 µs | 26.1 µs | 36.0 µs | 124.4 µs | 412.8 µs | 1.243 ms |
| log1p | 0.7+0.125i | 12.2 µs | 26.2 µs | 31.6 µs | 60.5 µs | 132.3 µs | 416.6 µs | 1.419 ms |
| log2 | 2.345678+0.125i | 10.9 µs | 15.9 µs | 26.5 µs | 48.3 µs | 128.2 µs | 419.4 µs | 1.635 ms |
| logbeta | 2.3+0.125i, 4.5+0.125i | 500.4 µs | 722.6 µs | 1.096 ms | 1.594 ms | 6.247 ms | 23.358 ms | 123.138 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 515.9 µs | 886.2 µs | 1.211 ms | 2.010 ms | 5.487 ms | 19.319 ms | 82.688 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 291.4 µs | 523.4 µs | 967.9 µs | 1.705 ms | 7.242 ms | 28.262 ms | 315.530 ms |
| mul | 0.7+0.125i, 0.7+0.125i | 361.8 ns | 440.4 ns | 496.3 ns | 685.6 ns | 1.4 µs | 3.0 µs | 14.7 µs † |
| mul_long | 17+0.125i, 3 | 507.9 ns | 438.8 ns | 490.2 ns | 480.8 ns | 459.9 ns | 505.2 ns | 497.6 ns |
| mul_pow10 | 1.23456789+0.125i, 3 | 291.6 ns | 260.6 ns | 269.6 ns | 294.2 ns | 348.0 ns | 424.0 ns | 568.0 ns |
| neg | 0.7+0.125i | 70.7 ns | 55.1 ns | 61.5 ns | 69.4 ns | 66.9 ns | 79.5 ns | 128.8 ns |
| normal_cdf | 0.7+0.125i | 53.1 µs | 80.3 µs | 209.5 µs | 349.8 µs | 1.078 ms | 5.526 ms | 25.738 ms |
| normal_logpdf | 0.7+0.125i | 849.8 ns | 912.3 ns | 1.1 µs | 1.3 µs | 2.1 µs | 3.7 µs | 11.7 µs |
| normal_logpdfinv | -2+0.125i | 1.5 µs | 2.6 µs | 2.6 µs | 3.5 µs | 5.8 µs | 16.1 µs | 46.2 µs |
| normal_pdf | 0.7+0.125i | 7.6 µs | 16.4 µs | 21.0 µs | 35.2 µs | 98.7 µs | 266.6 µs | 2.041 ms |
| normal_pdfinv | 0.125+0.125i | 2.8 µs | 3.8 µs | 4.7 µs | 5.3 µs | 9.2 µs | 19.3 µs | 53.2 µs |
| polygamma | 3, 2.345+0.125i | 149.6 µs | 360.9 µs | 711.3 µs | 928.2 µs | 2.798 ms | 10.717 ms | 60.247 ms |
| polylog | 2, 0.7+0.125i | 51.9 µs | 109.5 µs | 176.9 µs | 300.5 µs | 1.081 ms | 4.843 ms | 22.443 ms |
| polylog1 | 0.7+0.125i | 9.7 µs | 16.4 µs | 25.8 µs | 38.3 µs | 116.7 µs | 400.9 µs | 1.249 ms |
| polylog1inv | 0.5+0.125i | 6.3 µs | 10.2 µs | 15.4 µs | 19.3 µs | 27.3 µs | 63.6 µs | 189.7 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 21.5 µs | 33.9 µs | 55.2 µs | 102.0 µs | 215.6 µs | 788.5 µs | 2.194 ms |
| pow10 | 3 | 85.8 ns | 84.5 ns | 80.3 ns | 87.0 ns | 85.4 ns | 85.3 ns | 80.7 ns |
| pow_int | 1.23456789+0.125i, 3 | 1.0 µs | 1.2 µs | 1.5 µs | 2.1 µs | 4.8 µs | 10.9 µs | 31.4 µs |
| pow_integer | 1.23456789+0.125i, 3 | 962.7 ns | 1.6 µs | 1.5 µs | 2.1 µs | 4.6 µs | 10.3 µs | 30.7 µs |
| productlog | 0.7+0.125i | 39.9 µs | 93.0 µs | 107.1 µs | 226.9 µs | 520.8 µs | 1.759 ms | 3.720 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 2.033 ms | 3.957 ms | 7.139 ms | 10.426 ms | 31.402 ms | 97.455 ms | 466.186 ms |
| real_part | 0.7+0.125i | 76.5 ns | 70.3 ns | 70.0 ns | 81.8 ns | 88.2 ns | 97.4 ns | 175.2 ns |
| rect | 0.7 | 124.9 ns | 105.7 ns | 103.6 ns | 122.6 ns | 128.4 ns | 137.5 ns | 166.3 ns |
| root | 1.2345+0.125i, 3 | 44.3 µs | 62.6 µs | 104.2 µs | 191.4 µs | 494.2 µs | 1.506 ms | 5.048 ms |
| round | 0.7+0.125i | 59.7 ns | 62.1 ns | 63.2 ns | 69.5 ns | 76.8 ns | 68.5 ns | 72.2 ns |
| roundn | 1.23456789+0.125i, 3 | 445.6 ns | 464.1 ns | 485.9 ns | 581.2 ns | 858.2 ns | 1.1 µs | 1.8 µs |
| rounds | 1.23456789+0.125i, 3 | 1.1 µs | 1.2 µs | 1.1 µs | 1.3 µs | 1.6 µs | 1.9 µs | 2.8 µs |
| sec | 0.7+0.125i | 6.7 µs | 10.4 µs | 17.4 µs | 27.5 µs | 77.2 µs | 213.8 µs | 663.5 µs |
| sech | 0.7+0.125i | 6.4 µs | 11.2 µs | 14.8 µs | 28.8 µs | 76.9 µs | 218.5 µs | 576.4 µs |
| sgn | 0.7 | 64.5 ns | 61.6 ns | 71.4 ns | 69.7 ns | 68.5 ns | 67.5 ns | 66.9 ns |
| sin | 0.567+0.125i | 5.4 µs | 9.6 µs | 17.6 µs | 25.6 µs | 70.6 µs | 231.3 µs | 608.0 µs |
| sinc | 0.7+0.125i | 8.8 µs | 16.6 µs | 28.3 µs | 39.9 µs | 115.7 µs | 425.7 µs | 2.279 ms |
| sincos | 0.7+0.125i | 5.8 µs | 10.1 µs | 18.1 µs | 28.3 µs | 70.6 µs | 228.7 µs | 627.0 µs |
| sinh | 0.7+0.125i | 5.7 µs | 9.8 µs | 18.3 µs | 24.6 µs | 70.6 µs | 234.0 µs | 608.6 µs |
| sinhcosh | 0.7+0.125i | 5.9 µs | 9.7 µs | 18.3 µs | 27.0 µs | 73.7 µs | 264.2 µs | 647.4 µs |
| sqr | 0.7+0.125i | 322.6 ns | 424.0 ns | 448.8 ns | 438.7 ns | 1.2 µs | 2.0 µs | 5.9 µs |
| sqrt | 1.23456789+0.125i | 1.3 µs | 1.5 µs | 2.2 µs | 2.6 µs | 6.1 µs | 14.2 µs | 42.2 µs |
| step | 0.7 | 115.8 ns | 115.3 ns | 109.8 ns | 118.3 ns | 114.0 ns | 156.4 ns | 115.1 ns |
| struve_H | 2, 0.7+0.125i | 81.2 µs | 130.8 µs | 199.7 µs | 289.3 µs | 1.054 ms | 3.702 ms | 131.750 ms |
| struve_L | 2, 0.7+0.125i | 85.7 µs | 134.6 µs | 200.2 µs | 327.4 µs | 1.057 ms | 3.733 ms | 118.530 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 89.6 ns | 117.2 ns | 119.3 ns | 101.0 ns | 98.8 ns | 123.7 ns | 115.6 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 495.8 ns | 550.2 ns | 763.1 ns | 750.3 ns | 1.3 µs | 3.8 µs | 15.9 µs |
| tan | 0.7+0.125i | 7.3 µs | 12.9 µs | 20.7 µs | 24.6 µs | 80.5 µs | 282.2 µs | 812.4 µs |
| tanh | 0.7+0.125i | 7.4 µs | 15.4 µs | 20.5 µs | 27.4 µs | 88.3 µs | 206.9 µs | 794.0 µs |
| tetragamma | 2.345+0.125i | 159.9 µs | 375.9 µs | 778.4 µs | 1.006 ms | 2.261 ms | 8.468 ms | 61.065 ms |
| tetragammainv | -1+0.125i | 6.868 ms | 9.304 ms | 11.557 ms | 14.075 ms | 22.240 ms | 55.539 ms | 262.156 ms |
| tri | 0.7 | 223.8 ns | 228.2 ns | 198.5 ns | 219.7 ns | 252.1 ns | 304.3 ns | 497.9 ns |
| trigamma | 2.345+0.125i | 138.5 µs | 332.9 µs | 641.2 µs | 772.1 µs | 2.119 ms | 7.528 ms | 34.858 ms |
| trigammainv | 1+0.125i | 6.374 ms | 8.889 ms | 11.005 ms | 10.184 ms | 22.106 ms | 47.478 ms | 205.542 ms |
| vercos | 0.7+0.125i | 5.9 µs | 13.6 µs | 17.0 µs | 23.3 µs | 67.7 µs | 181.0 µs | 627.1 µs |
| versin | 0.7+0.125i | 5.7 µs | 12.3 µs | 16.7 µs | 21.3 µs | 67.9 µs | 194.5 µs | 579.5 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 570.7 µs | 723.3 µs | 1.197 ms | 1.784 ms | 6.462 ms | 18.943 ms | 78.215 ms |
| zatahp (integer order) | -4, 0.75+0.125i | 348.7 µs | 454.2 µs | 574.7 µs | 1.267 ms | 3.179 ms | 9.571 ms | 47.788 ms |
| zeta | 2.345+0.125i | 259.7 µs | 221.2 µs | 326.3 µs | 520.4 µs | 1.660 ms | 6.076 ms | 32.307 ms |
| zeta_pair | 2.345+0.125i | 350.9 µs | 384.5 µs | 735.7 µs | 680.4 µs | 2.895 ms | 7.389 ms | 21.286 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 178.3 µs | 282.8 µs | 457.8 µs | 789.8 µs | 2.758 ms | 9.879 ms | 48.234 ms |
| zetainv | 2+0.125i | 12.672 ms | 12.030 ms | 14.742 ms | 14.353 ms | 20.715 ms | 32.862 ms | 73.521 ms |
| zetainvn | 0, 1 | 1.415 ms | 1.402 ms | 2.499 ms | 2.864 ms | 6.732 ms | 17.333 ms | 52.766 ms |
| zetap | 2.345+0.125i | 366.5 µs | 297.8 µs | 450.1 µs | 727.7 µs | 2.278 ms | 6.404 ms | 21.279 ms |
| zetapinv | -1+0.125i | 32.441 ms | 34.458 ms | 36.459 ms | 34.054 ms | 55.612 ms | 73.372 ms | 141.952 ms |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 19.6 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 29.4 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 60.4 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 26.6 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 14.0 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 48.7 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 34.9 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 35.5 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 32.9 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 163.8 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 174.3 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 226.9 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 229.8 ns |
| factorial | 5000 | 117.5 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 199.6 µs |
| fibonacci | 10000 | 3.4 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.6 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.5 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 63.9 µs |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 371.7 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.0 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 237.4 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 3.8 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 157.4 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 17.6 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.895 ms |
| partition | 5000 | 21.286 ms † |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.2 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 1.9 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 67.8 µs |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.913 ms |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 23.9 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 37.8 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 25.9 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 185.4 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 27.7 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 60.1 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 15.4 ns |

### number / unrestricted fraction

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 23.9 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.2 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.5 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 4.6 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 34.4 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 2.3 µs |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 25.2 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.9 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 2.7 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 309.9 ns |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.2 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.1 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 458 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue coverage above comes from run 458, with compatible later timing updates. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 4.8 µs | 14.6 µs | 0.330× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 11.7 ns | 31.1 ns | 0.378× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 1.2 µs | 3.6 µs | 0.343× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 859.9 ns | 1.6 µs | 0.534× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 25.5 ns | 34.2 ns | 0.745× | 458 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 45.4 ns | 88.8 ns | 0.511× | 458 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 1.2 µs | 3.3 µs | 0.382× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 827.5 ns | 1.6 µs | 0.511× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 1.2 µs | 2.8 µs | 0.420× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 1.2 µs | 1.3 µs | 0.862× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 943.9 ns | 1.7 µs | 0.553× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 1.5 µs | 2.3 µs | 0.636× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 10.4 µs | 11.0 µs | 0.944× | 467 | 31/31 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 33.2 µs | 85.6 µs | 0.388× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 27.1 ns | 56.9 ns | 0.476× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 6.1 ns | 33.0 ns | 0.185× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 493.3 ns | 818.9 ns | 0.602× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 591.9 ns | 1.3 µs | 0.471× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 601.7 ns | 1.4 µs | 0.425× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 490.7 ns | 1.2 µs | 0.409× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 845.2 ns | 1.6 µs | 0.545× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 829.1 ns | 1.6 µs | 0.531× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 256.6 ns | 440.7 ns | 0.582× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 2.2 µs | 20.4 µs | 0.109× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 3.1 µs | 14.1 µs | 0.217× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 28.4 ns | 45.8 ns | 0.619× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 220.0 ns | 4.0 µs | 0.055× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 224.7 ns | 4.7 µs | 0.048× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 714.2 ns | 1.2 µs | 0.606× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 965.9 ns | 3.4 µs | 0.284× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 906.5 ns | 1.9 µs | 0.488× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 211.1 ns | 1.3 µs | 0.161× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 30.9 ns | 38.3 ns | 0.807× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 3.7 µs | 9.0 µs | 0.417× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 170.3 ns | 298.6 ns | 0.570× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 24.6 ns | 103.0 ns | 0.239× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 1.1 µs | 3.2 µs | 0.347× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 2.2 µs | 9.4 µs | 0.230× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 531.4 ns | 1.6 µs | 0.336× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 586.3 ns | 1.5 µs | 0.393× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 1.2 µs | 3.1 µs | 0.381× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 1.4 µs | 1.6 µs | 0.831× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 1.3 µs | 1.9 µs | 0.677× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 38.0 ns | 56.6 ns | 0.673× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 15.0 ns | 38.7 ns | 0.387× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 510.2 ns | 3.1 µs | 0.165× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 145.6 ns | 314.1 ns | 0.464× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 127.9 ns | 279.2 ns | 0.458× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 38.4 ns | 55.4 ns | 0.693× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 624.1 ns | 1.2 µs | 0.528× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 650.1 ns | 1.4 µs | 0.468× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 480.5 ns | 1.2 µs | 0.385× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 436.6 ns | 1.3 µs | 0.330× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 21.1 ns | 48.7 ns | 0.434× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 21.4 ns | 55.9 ns | 0.382× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 16.4 ns | 40.7 ns | 0.404× | 458 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 52.0 ns | 127.9 ns | 0.407× | 458 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 1.1 µs | 1.5 µs | 0.742× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 640.3 ns | 1.2 µs | 0.513× | 458 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 58.0 µs | 104.6 µs | 0.555× | 482 | 7/7 | MPFR 4.2.2; direct |

### qfloat (106 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 106 bits | 3.1 µs | 24.2 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| abs | 0.7 | 106 bits | 3.0 ns | 46.9 ns | 0.064× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 106 bits | 716.1 ns | 7.7 µs | 0.092× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 106 bits | 739.1 ns | 3.6 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| add | 0.7, 0.7 | 106 bits | 8.2 ns | 43.8 ns | 0.188× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 106 bits | 801.7 ns | 15.8 µs † | 0.051× † | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 106 bits | 683.8 ns | 3.4 µs | 0.202× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 106 bits | 457.4 ns | 4.7 µs | 0.098× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 106 bits | 609.1 ns | 7.4 µs | 0.083× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 106 bits | 646.3 ns | 3.8 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_J | 2, 0.7 | 106 bits | 1.5 µs | 7.5 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_Y | 2, 0.7 | 106 bits | 16.1 µs | 19.1 µs | 0.843× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 106 bits | 5.3 µs | 158.7 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cos | 0.7 | 106 bits | 599.0 ns | 1.3 µs | 0.472× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 106 bits | 635.2 ns | 2.1 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosech | 0.7 | 106 bits | 863.4 ns | 2.2 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosh | 0.7 | 106 bits | 873.0 ns | 1.9 µs | 0.463× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 106 bits | 1.1 µs | 2.6 µs | 0.430× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 106 bits | 782.8 ns | 2.3 µs | 0.333× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 106 bits | 324.1 ns | 739.5 ns | 0.438× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 106 bits | 3.4 µs | 43.2 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| dilog | 0.7 | 106 bits | 7.0 µs | 28.4 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| div | 0.7, 0.7 | 106 bits | 17.9 ns | 80.7 ns | 0.221× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 106 bits | 1.3 µs | 7.8 µs | 0.170× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 106 bits | 1.6 µs | 9.2 µs | 0.170× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 106 bits | 827.8 ns | 1.8 µs | 0.458× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 106 bits | 20.0 ns | 42.0 ns | 0.476× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 106 bits | 2.0 µs | 18.1 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| hypot | 0.7, 1.2 | 106 bits | 155.3 ns | 346.0 ns | 0.449× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 106 bits | 643.1 ns | 16.3 µs | 0.039× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 106 bits | 3.7 µs | 17.6 µs | 0.207× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 106 bits | 521.7 ns | 3.7 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log | 2.345678 | 106 bits | 522.0 ns | 3.1 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log10 | 2.345678 | 106 bits | 508.5 ns | 16.7 µs | 0.030× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 106 bits | 9.2 ns | 53.5 ns | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| neg | 0.7 | 106 bits | 2.4 ns | 34.8 ns | 0.069× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 106 bits | 1.2 µs | 5.4 µs | 0.223× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 106 bits | 32.2 ns | 286.3 ns | 0.113× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 106 bits | 43.6 ns | 316.7 ns | 0.138× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 106 bits | 56.2 ns | 56.4 ns | 0.997× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 106 bits | 525.1 ns | 1.4 µs | 0.382× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 106 bits | 803.0 ns | 1.8 µs | 0.435× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 106 bits | 560.3 ns | 1.5 µs | 0.375× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 106 bits | 1.0 µs | 4.1 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqr | 0.7 | 106 bits | 9.0 ns | 66.4 ns | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqrt | 1.23456789 | 106 bits | 62.1 ns | 89.6 ns | 0.693× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 106 bits | 9.1 ns | 42.8 ns | 0.213× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 106 bits | 1.4 µs | 6.9 µs † | 0.198× † | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 106 bits | 764.0 ns | 2.0 µs | — | 458 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| zeta | 2.345 | 106 bits | 69.1 µs | 238.5 µs | 0.290× | 483 | 7/7 | MPFR 4.2.2; direct |

### qcomplex (106 bits) compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 106 bits | 1.6 µs | 31.9 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| acosh | 2.345+0.125i | 106 bits | 2.4 µs | 66.7 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| add | 0.7+0.125i, 0.7+0.125i | 106 bits | 20.3 ns | 99.8 ns | 0.204× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 106 bits | 1.9 µs | 33.0 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| asinh | 0.7+0.125i | 106 bits | 1.9 µs | 30.0 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| atan | 0.7+0.125i | 106 bits | 2.6 µs | 23.0 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| atanh | 0.7+0.125i | 106 bits | 1.6 µs | 22.4 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| conj | 0.7+0.125i | 106 bits | 4.5 ns | 76.7 ns | 0.059× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 106 bits | 1.8 µs | 14.9 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| cosh | 0.7+0.125i | 106 bits | 1.7 µs | 4.9 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| div | 0.7+0.125i, 0.7+0.125i | 106 bits | 161.8 ns | 6.2 µs | 0.026× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 106 bits | 1.7 µs | 5.5 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 106 bits | 91.7 ns | 1.5 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| lg | 2.345678+0.125i | 106 bits | 1.2 µs | 13.1 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| ln | 2.345678+0.125i | 106 bits | 1.4 µs | 9.6 µs | 0.146× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 106 bits | 1.2 µs | 9.6 µs | 0.127× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 106 bits | 1.2 µs | 14.0 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| mul | 0.7+0.125i, 0.7+0.125i | 106 bits | 50.9 ns | 339.6 ns | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| neg | 0.7+0.125i | 106 bits | 6.8 ns | 84.0 ns | 0.081× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 106 bits | 4.0 µs | 25.5 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| pow_integer | 1.23456789+0.125i, 3 | 106 bits | 138.7 ns | 1.5 µs | 0.095× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 106 bits | 1.9 µs | 9.9 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sinh | 0.7+0.125i | 106 bits | 2.4 µs | 4.7 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sqr | 0.7+0.125i | 106 bits | 61.1 ns | 497.9 ns | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sqrt | 1.23456789+0.125i | 106 bits | 496.3 ns | 906.4 ns | 0.548× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 106 bits | 22.8 ns | 97.4 ns | 0.234× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 106 bits | 2.0 µs | 25.9 µs | 0.079× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 106 bits | 2.2 µs | 40.6 µs | — | 458 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 15.6 µs | 52.4 µs | 0.297× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 36.7 µs | 95.3 µs | 0.385× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 63.9 µs | 148.3 µs | 0.431× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 126.2 µs | 221.8 µs | 0.569× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 467.3 µs | 630.5 µs | 0.741× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.329 ms | 2.636 ms | 0.884× | 458 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 8192 bits | 9.896 ms | 11.064 ms | 0.894× | 466 | 31/31 | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 17.8 ns | 44.0 ns | 0.404× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 17.2 ns | 42.9 ns | 0.400× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 20.6 ns | 48.5 ns | 0.425× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 19.9 ns | 44.0 ns | 0.453× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 21.5 ns | 48.1 ns | 0.446× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 44.7 ns | 161.1 ns | 0.277× | 458 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 8192 bits | 79.9 ns | 395.5 ns | 0.202× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 7.9 µs | 21.4 µs | 0.368× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 13.4 µs | 30.6 µs | 0.440× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 18.5 µs | 41.5 µs | 0.447× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 28.4 µs | 74.6 µs | 0.381× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 72.5 µs | 128.7 µs | 0.564× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 261.2 µs | 399.5 µs | 0.654× | 458 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 8192 bits | 1.060 ms | 1.239 ms | 0.855× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 3.3 µs | 7.8 µs | 0.427× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 6.8 µs | 10.9 µs | 0.622× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 12.7 µs | 17.9 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 17.6 µs | 24.9 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 41.1 µs | 53.6 µs | 0.766× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 134.8 µs | 152.4 µs | 0.885× | 458 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 8192 bits | 462.9 µs | 488.7 µs | 0.947× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 38.1 ns | 81.4 ns | 0.468× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 29.7 ns | 69.3 ns | 0.428× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 36.0 ns | 86.2 ns | 0.417× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 34.4 ns | 77.8 ns | 0.443× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 43.5 ns | 113.7 ns | 0.383× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 70.4 ns | 278.5 ns | 0.253× | 458 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 8192 bits | 122.3 ns | 593.7 ns | 0.206× | 458 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 127.6 ns | 173.9 ns | 0.734× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 199.4 ns | 225.6 ns | 0.884× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 306.2 ns | 377.6 ns | 0.811× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 493.7 ns | 495.5 ns | 0.996× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 1.0 µs | 1.4 µs | 0.719× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 1.7 µs | 3.4 µs | 0.506× | 458 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 8192 bits | 4.4 µs | 10.1 µs | 0.433× | 458 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 6.8 µs | 20.1 µs | 0.335× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 10.3 µs | 33.1 µs | 0.312× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 13.8 µs | 45.8 µs | 0.301× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 19.9 µs | 67.3 µs | 0.296× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 68.8 µs | 131.5 µs | 0.523× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 223.8 µs | 351.7 µs | 0.636× | 458 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 8192 bits | 997.6 µs | 1.202 ms | 0.830× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 5.1 µs † | 12.2 µs † | 0.413× † | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 6.5 µs | 11.5 µs | 0.563× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 10.8 µs | 16.0 µs | 0.679× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 17.2 µs | 23.3 µs | 0.738× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 39.4 µs | 46.8 µs | 0.842× | 465 | 31/31 | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 125.8 µs | 189.7 µs | 0.663× | 458 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 8192 bits | 444.7 µs | 462.3 µs | 0.962× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 6.0 µs † | 18.2 µs | 0.328× † | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 9.0 µs | 29.3 µs | 0.308× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 12.7 µs | 36.9 µs | 0.344× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 19.7 µs | 55.2 µs | 0.356× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 58.4 µs | 131.8 µs | 0.443× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 207.9 µs | 340.6 µs | 0.611× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 8192 bits | 989.6 µs | 1.210 ms | 0.818× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 5.8 µs | 18.3 µs | 0.319× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 10.9 µs | 30.7 µs | 0.353× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 13.7 µs | 36.7 µs | 0.374× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 20.4 µs | 58.3 µs | 0.350× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 67.6 µs | 126.2 µs | 0.535× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 224.7 µs | 320.4 µs | 0.701× | 458 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 8192 bits | 996.7 µs | 1.245 ms | 0.800× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 3.0 µs | 6.2 µs | 0.480× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 6.1 µs | 10.9 µs | 0.562× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 8.4 µs | 15.1 µs | 0.560× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 16.8 µs | 22.5 µs | 0.745× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 37.5 µs | 46.9 µs | 0.799× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 122.9 µs | 138.9 µs | 0.884× | 458 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 8192 bits | 434.8 µs | 445.9 µs | 0.975× | 466 | 31/31 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 5.2 µs | 8.2 µs | 0.627× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 14.5 µs | 19.2 µs | 0.757× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 24.2 µs | 31.9 µs | 0.759× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 48.8 µs | 61.7 µs | 0.791× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 174.1 µs | 251.6 µs | 0.692× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 891.0 µs | 992.0 µs | 0.898× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 8192 bits | 4.518 ms | 5.165 ms | 0.875× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 32.4 µs | 53.2 µs † | 0.610× † | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 60.2 µs | 87.5 µs | 0.688× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 93.1 µs | 138.8 µs | 0.671× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 165.8 µs | 248.0 µs | 0.668× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 491.1 µs | 1.163 ms | 0.422× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 2.037 ms | 3.952 ms | 0.515× | 458 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 8192 bits | 9.926 ms | 19.320 ms | 0.514× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 152.6 µs † | 156.3 µs | 0.976× † | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 222.8 µs | 335.7 µs | 0.664× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 392.3 µs | 553.7 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 749.8 µs | 972.1 µs | 0.771× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 2.232 ms | 3.351 ms | 0.666× | 465 | 31/31 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 10.857 ms | 17.229 ms | 0.630× | 458 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 8192 bits | 67.150 ms | 85.282 ms | 0.787× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 27.9 ns | 55.9 ns | 0.499× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 28.4 ns | 55.7 ns | 0.510× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 25.5 ns | 53.6 ns | 0.477× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 32.0 ns | 65.7 ns | 0.488× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 27.6 ns | 60.9 ns | 0.453× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 26.5 ns | 146.9 ns | 0.181× | 458 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 8192 bits | 25.8 ns | 323.0 ns | 0.080× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 17.0 ns | 36.5 ns | 0.467× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 19.8 ns | 41.1 ns | 0.482× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 22.0 ns | 44.8 ns | 0.491× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 22.4 ns | 54.1 ns | 0.415× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 26.5 ns | 63.6 ns | 0.416× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 37.5 ns | 142.1 ns | 0.264× | 458 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 8192 bits | 70.7 ns | 320.8 ns | 0.220× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 2.1 µs | 2.6 µs | 0.812× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 4.3 µs | 5.2 µs | 0.827× | 462 | 31/31 | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 8.1 µs | 10.1 µs | 0.800× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 13.5 µs | 15.5 µs | 0.869× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 40.9 µs | 46.7 µs | 0.875× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 124.6 µs | 181.1 µs | 0.688× | 458 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 8192 bits | 404.3 µs | 707.2 µs | 0.572× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 2.6 µs | 3.8 µs | 0.676× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 4.8 µs | 7.0 µs | 0.679× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 9.4 µs | 12.4 µs | 0.761× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 15.7 µs | 19.4 µs | 0.809× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 43.0 µs | 54.3 µs | 0.793× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 158.8 µs | 211.8 µs | 0.750× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 8192 bits | 450.0 µs | 731.4 µs | 0.615× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.7 µs | 4.1 µs | 0.661× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 5.4 µs | 7.2 µs | 0.743× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 10.5 µs | 13.3 µs | 0.790× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 16.2 µs | 46.2 µs † | 0.350× † | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 42.2 µs | 56.1 µs | 0.752× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 151.3 µs | 227.1 µs | 0.666× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 8192 bits | 444.8 µs | 664.5 µs | 0.669× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 2.0 µs | 3.3 µs | 0.593× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 4.3 µs | 7.4 µs | 0.583× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 7.9 µs | 12.0 µs | 0.660× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 13.6 µs | 21.0 µs | 0.648× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 39.3 µs | 56.4 µs | 0.697× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 132.1 µs | 210.8 µs | 0.627× | 458 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 8192 bits | 431.4 µs | 653.7 µs | 0.660× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 2.6 µs | 4.1 µs | 0.643× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 6.1 µs | 8.4 µs | 0.728× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 10.1 µs | 14.2 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 16.8 µs | 21.2 µs | 0.793× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 42.6 µs | 55.9 µs | 0.762× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 147.1 µs | 226.4 µs | 0.650× | 458 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 8192 bits | 449.9 µs | 750.7 µs | 0.599× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 2.8 µs | 4.1 µs | 0.677× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 6.0 µs | 8.1 µs | 0.745× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 9.9 µs | 14.0 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 15.7 µs | 20.8 µs | 0.756× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 41.2 µs | 56.3 µs | 0.731× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 153.6 µs | 239.8 µs | 0.640× | 458 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 8192 bits | 459.6 µs | 690.1 µs | 0.666× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 687.9 ns | 906.1 ns | 0.759× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 1.2 µs | 1.4 µs | 0.881× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 1.4 µs | 1.8 µs | 0.781× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.7 µs | 2.2 µs | 0.787× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 3.2 µs | 3.8 µs | 0.821× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 9.3 µs | 10.3 µs | 0.903× | 458 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 8192 bits | 22.5 µs | 25.5 µs | 0.882× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 29.3 µs | 122.7 µs | 0.239× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 78.9 µs | 332.8 µs | 0.237× | 474 | 31/31 | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 142.0 µs | 687.4 µs | 0.207× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 241.5 µs | 1.035 ms | 0.233× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 806.9 µs | 5.614 ms | 0.144× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 3.220 ms | 21.442 ms | 0.150× | 458 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 8192 bits | 16.119 ms | 128.445 ms | 0.125× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 28.8 µs | 121.2 µs | 0.238× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 64.7 µs | 368.8 µs | 0.175× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 109.2 µs | 636.4 µs | 0.172× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 175.3 µs | 1.015 ms | 0.173× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 619.9 µs | 5.040 ms | 0.123× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 2.496 ms | 21.399 ms | 0.117× | 458 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 8192 bits | 18.397 ms | 148.760 ms | 0.124× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 49.8 ns | 326.2 ns | 0.153× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 59.8 ns | 669.4 ns | 0.089× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 59.2 ns | 883.2 ns | 0.067× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 60.7 ns | 1.4 µs | 0.045× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 61.1 ns | 3.5 µs | 0.018× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 61.8 ns | 11.6 µs | 0.005× | 458 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 8192 bits | 77.8 ns | 36.5 µs | 0.002× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 11.5 µs | 18.6 µs | 0.618× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 23.8 µs | 55.8 µs | 0.427× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 45.7 µs | 85.4 µs | 0.535× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 94.1 µs | 114.2 µs | 0.825× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 396.6 µs | 499.9 µs | 0.793× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 1.546 ms | 2.281 ms | 0.678× | 458 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 8192 bits | 9.746 ms | 10.523 ms | 0.926× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 12.2 µs | 23.1 µs | 0.527× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 22.7 µs | 46.6 µs | 0.488× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 47.0 µs | 82.5 µs | 0.570× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 82.0 µs | 133.5 µs | 0.614× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 296.7 µs | 580.2 µs | 0.511× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.580 ms | 2.551 ms | 0.620× | 458 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 8192 bits | 10.857 ms | 11.843 ms | 0.917× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.4 µs | 3.1 µs | 0.782× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 5.4 µs | 6.7 µs | 0.809× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 9.3 µs | 11.4 µs | 0.822× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 14.4 µs | 17.7 µs | 0.816× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 31.9 µs | 70.1 µs | 0.455× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 99.6 µs | 204.9 µs | 0.486× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 8192 bits | 431.3 µs | 852.2 µs | 0.506× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 2.6 µs | 9.5 µs | 0.275× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 5.9 µs | 17.6 µs | 0.332× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 9.6 µs | 26.5 µs | 0.363× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 15.9 µs | 37.2 µs | 0.427× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 45.8 µs | 119.5 µs | 0.383× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 115.1 µs | 321.4 µs | 0.358× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 8192 bits | 443.7 µs | 1.271 ms | 0.349× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 2.6 µs | 4.0 µs | 0.650× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 5.9 µs | 7.6 µs | 0.772× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 8.9 µs | 12.1 µs | 0.737× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 15.3 µs | 18.9 µs | 0.810× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 43.6 µs | 55.9 µs | 0.780× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 98.7 µs | 210.8 µs | 0.468× | 458 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 8192 bits | 433.5 µs | 812.7 µs | 0.533× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 2.1 µs | 3.1 µs | 0.685× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 5.7 µs | 6.3 µs | 0.901× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 8.9 µs | 10.7 µs | 0.825× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 14.4 µs | 17.3 µs | 0.831× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 49.9 µs | 53.1 µs | 0.940× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 142.4 µs | 183.5 µs | 0.776× | 458 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 8192 bits | 538.2 µs | 737.9 µs | 0.729× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 25.1 ns | 35.4 ns | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 25.3 ns | 37.6 ns | 0.672× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 27.0 ns | 38.0 ns | 0.711× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 29.9 ns | 43.2 ns | 0.691× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 24.8 ns | 43.4 ns | 0.571× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 24.8 ns | 126.6 ns | 0.196× | 458 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 8192 bits | 26.8 ns | 336.9 ns | 0.080× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 34.9 µs | 39.7 µs | 0.877× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 72.0 µs | 102.4 µs | 0.703× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 139.0 µs | 198.1 µs | 0.702× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 255.3 µs | 312.8 µs | 0.816× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 734.7 µs | 1.021 ms | 0.720× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.879 ms | 5.395 ms | 0.719× | 458 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 8192 bits | 22.131 ms | 28.153 ms | 0.786× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 317.3 ns | 627.5 ns | 0.506× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 555.2 ns | 848.3 ns | 0.654× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 851.1 ns | 1.3 µs | 0.674× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.1 µs | 1.6 µs | 0.723× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.8 µs | 3.6 µs | 0.799× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 6.5 µs | 11.0 µs | 0.592× | 458 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 8192 bits | 21.2 µs | 32.2 µs | 0.658× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 148.6 ns | 224.2 ns | 0.663× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 224.8 ns | 268.5 ns | 0.837× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 322.4 ns | 375.0 ns | 0.860× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 508.1 ns | 544.2 ns | 0.934× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 1.6 µs | 1.6 µs | 0.981× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 4.9 µs | 5.0 µs | 0.980× | 458 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 8192 bits | 14.1 µs | 16.1 µs | 0.874× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 2.8 µs | 12.6 µs | 0.223× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 4.5 µs | 22.1 µs | 0.203× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 8.0 µs | 29.1 µs | 0.276× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 11.7 µs | 42.2 µs | 0.277× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 29.3 µs | 94.0 µs | 0.311× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 107.8 µs | 317.2 µs | 0.340× | 458 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 8192 bits | 460.7 µs | 852.3 µs | 0.540× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 47.7 µs † | 152.3 µs † | 0.313× † | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 78.7 µs | 112.2 µs | 0.701× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 125.7 µs | 193.2 µs | 0.651× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 195.5 µs | 291.4 µs | 0.671× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 683.1 µs | 1.064 ms | 0.642× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 4.145 ms | 5.050 ms | 0.821× | 458 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 8192 bits | 20.497 ms | 25.777 ms | 0.795× | 466 | 31/31 | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 3.2 µs | 6.2 µs | 0.516× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 3.8 µs | 8.0 µs | 0.477× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 6.7 µs | 13.1 µs | 0.514× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 10.1 µs | 18.5 µs | 0.547× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 28.4 µs | 46.0 µs | 0.616× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 121.9 µs | 129.3 µs | 0.943× | 458 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 8192 bits | 415.3 µs | 481.6 µs | 0.862× | 466 | 31/31 | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 3.2 µs | 6.1 µs | 0.516× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 4.1 µs | 9.0 µs | 0.461× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 6.6 µs | 12.4 µs | 0.528× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 10.7 µs | 18.5 µs | 0.577× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 29.7 µs | 48.1 µs | 0.617× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 125.9 µs | 133.8 µs | 0.941× | 458 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 8192 bits | 446.2 µs | 454.0 µs | 0.983× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 3.4 µs | 14.6 µs | 0.230× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 4.3 µs | 22.7 µs | 0.190× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 6.7 µs | 27.5 µs | 0.243× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 11.4 µs | 40.3 µs | 0.283× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 30.8 µs | 115.1 µs | 0.267× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 126.7 µs | 273.9 µs | 0.463× | 458 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 8192 bits | 484.0 µs | 962.0 µs | 0.503× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 3.6 µs | 6.5 µs | 0.556× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 6.0 µs | 11.1 µs | 0.536× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 9.4 µs | 17.2 µs | 0.546× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 17.4 µs | 22.4 µs | 0.774× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 43.7 µs | 53.0 µs | 0.823× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 124.9 µs | 132.6 µs | 0.942× | 458 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 8192 bits | 450.5 µs | 468.3 µs | 0.962× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 3.1 µs | 6.1 µs | 0.515× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 4.6 µs | 11.5 µs | 0.401× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 6.7 µs | 13.9 µs | 0.479× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 13.2 µs | 22.1 µs | 0.600× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 32.2 µs | 50.5 µs | 0.638× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 128.2 µs | 176.8 µs | 0.725× | 458 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 8192 bits | 449.3 µs | 489.2 µs | 0.918× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 78.7 ns | 85.7 ns | 0.918× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 144.0 ns | 196.7 ns | 0.732× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 164.2 ns | 266.3 ns | 0.617× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 255.1 ns | 398.8 ns | 0.640× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 597.7 ns | 1.1 µs | 0.541× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 1.4 µs | 3.2 µs | 0.449× | 458 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 8192 bits | 3.8 µs | 9.6 µs | 0.403× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 15.1 ns | 38.9 ns | 0.389× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 21.9 ns | 45.9 ns | 0.477× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 21.3 ns | 34.7 ns | 0.612× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 18.4 ns | 35.3 ns | 0.520× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 27.0 ns | 52.1 ns | 0.519× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 39.5 ns | 155.3 ns | 0.255× | 458 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 8192 bits | 72.0 ns | 342.7 ns | 0.210× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 871.0 ns | 9.5 µs | 0.091× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 2.4 µs | 16.1 µs | 0.148× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 3.7 µs | 27.0 µs | 0.137× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 6.8 µs | 42.0 µs | 0.162× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 14.2 µs | 110.1 µs | 0.129× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 59.0 µs | 335.3 µs | 0.176× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 8192 bits | 141.1 µs | 1.126 ms | 0.125× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 225.6 ns | 327.0 ns | 0.690× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 411.3 ns | 788.6 ns | 0.522× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 540.3 ns | 693.5 ns | 0.779× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 921.5 ns | 1.0 µs | 0.891× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 1.9 µs | 3.1 µs | 0.629× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 5.3 µs | 9.7 µs | 0.543× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 8192 bits | 13.4 µs | 24.0 µs | 0.560× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 196.1 ns | 386.1 ns | 0.508× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 389.6 ns | 604.8 ns | 0.644× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 560.9 ns | 727.3 ns | 0.771× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 944.0 ns | 1.1 µs | 0.870× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 1.9 µs | 3.2 µs | 0.594× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 5.0 µs | 7.5 µs | 0.669× | 458 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 8192 bits | 13.2 µs | 25.7 µs | 0.512× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 31.0 ns | 68.7 ns | 0.452× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 31.4 ns | 58.5 ns | 0.536× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 31.8 ns | 66.6 ns | 0.478× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 31.5 ns | 58.7 ns | 0.536× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 31.1 ns | 67.5 ns | 0.461× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 31.6 ns | 173.4 ns | 0.182× | 458 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 8192 bits | 29.5 ns | 341.1 ns | 0.087× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 3.0 µs | 3.4 µs | 0.874× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 4.6 µs | 5.3 µs | 0.853× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 8.0 µs | 14.2 µs † | 0.563× † | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 15.5 µs | 17.1 µs | 0.908× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 42.3 µs | 50.2 µs | 0.842× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 146.6 µs | 212.1 µs | 0.691× | 458 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 8192 bits | 413.5 µs | 721.9 µs | 0.573× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 3.1 µs | 4.2 µs | 0.740× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 4.3 µs | 6.7 µs | 0.648× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 10.9 µs | 12.3 µs | 0.887× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 14.5 µs | 25.4 µs | 0.572× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 40.8 µs | 58.5 µs | 0.698× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 143.6 µs | 233.7 µs | 0.614× | 458 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 8192 bits | 435.9 µs | 593.8 µs | 0.734× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 2.2 µs | 3.4 µs | 0.647× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 4.7 µs | 6.4 µs | 0.732× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 9.7 µs | 12.3 µs | 0.787× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 17.7 µs | 21.3 µs | 0.832× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 40.3 µs | 45.3 µs | 0.890× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 151.1 µs | 197.9 µs | 0.763× | 458 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 8192 bits | 457.0 µs | 722.0 µs | 0.633× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 2.3 µs | 3.5 µs | 0.650× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 5.1 µs | 6.7 µs | 0.763× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 10.2 µs | 13.6 µs | 0.751× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 19.0 µs | 26.3 µs † | 0.720× † | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 33.9 µs | 49.5 µs | 0.684× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 108.3 µs | 194.6 µs | 0.557× | 458 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 8192 bits | 449.0 µs | 644.3 µs | 0.697× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 70.5 ns | 90.1 ns | 0.782× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 104.7 ns | 131.3 ns | 0.797× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 174.4 ns | 226.5 ns | 0.770× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 228.4 ns | 293.0 ns | 0.780× | 464 | 31/31 | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 558.6 ns | 600.4 ns | 0.930× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.4 µs | 2.0 µs | 0.701× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 8192 bits | 4.2 µs | 5.7 µs | 0.727× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 243.5 ns | 326.8 ns | 0.745× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 373.1 ns | 432.2 ns | 0.863× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 531.6 ns | 585.0 ns | 0.909× | 463 | 31/31 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 661.1 ns | 916.8 ns | 0.721× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 1.3 µs | 1.5 µs | 0.906× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 3.3 µs | 3.5 µs | 0.947× | 458 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 8192 bits | 9.7 µs | 10.9 µs | 0.884× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 27.3 ns | 48.3 ns | 0.564× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 26.9 ns | 64.0 ns | 0.420× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 27.8 ns | 53.3 ns | 0.522× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 33.4 ns | 78.2 ns | 0.428× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 34.9 ns | 114.2 ns | 0.306× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 35.1 ns | 216.4 ns | 0.162× | 458 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 8192 bits | 47.2 ns | 457.4 ns | 0.103× | 458 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 127.9 ns | 184.2 ns | 0.695× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 209.5 ns | 258.9 ns | 0.809× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 302.8 ns | 377.9 ns | 0.801× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 404.5 ns | 465.4 ns | 0.869× | 464 | 31/31 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 754.3 ns | 1.3 µs | 0.565× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 1.6 µs | 3.2 µs | 0.491× | 458 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 8192 bits | 4.0 µs | 10.9 µs | 0.369× | 458 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 3.0 µs | 4.2 µs | 0.709× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 5.9 µs | 8.0 µs | 0.732× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 9.1 µs | 11.8 µs | 0.773× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 13.8 µs | 16.5 µs | 0.838× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 47.6 µs | 57.9 µs | 0.823× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 137.7 µs | 246.2 µs | 0.559× | 458 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 8192 bits | 483.6 µs | 780.0 µs | 0.620× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 3.3 µs | 3.6 µs | 0.915× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 6.3 µs | 6.8 µs | 0.927× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 9.0 µs | 12.3 µs | 0.735× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 13.8 µs | 16.2 µs | 0.855× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 46.6 µs | 59.2 µs | 0.788× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 132.9 µs | 213.7 µs | 0.622× | 458 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 8192 bits | 611.6 µs | 659.1 µs | 0.928× | 458 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 78.9 µs | 948.3 µs | 0.083× | 598 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 90.4 µs | 4.070 ms | 0.022× | 599 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 126.3 µs | 8.928 ms | 0.014× | 588 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 207.2 µs | 21.261 ms | 0.010× | 600 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 606.0 µs | 132.855 ms | 0.005× | 601 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 1.934 ms | 867.349 ms | 0.002× | 602 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 8192 bits | 4.856 ms | 6.029 s | 0.001× | 603 | 7/7 | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 13.5 µs | 64.4 µs | 0.209× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 22.4 µs | 97.0 µs | 0.231× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 43.4 µs † | 186.3 µs † | 0.233× † | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 62.3 µs | 98.7 µs | 0.631× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 121.4 µs | 191.6 µs | 0.634× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 381.5 µs | 519.3 µs | 0.735× | 458 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 8192 bits | 1.453 ms | 1.673 ms | 0.868× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 11.9 µs | 44.1 µs | 0.269× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 19.0 µs | 82.4 µs | 0.231× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 28.8 µs | 104.6 µs | 0.275× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 50.6 µs | 85.4 µs | 0.592× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 125.2 µs | 350.1 µs | 0.358× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 429.9 µs | 489.6 µs | 0.878× | 458 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 8192 bits | 1.317 ms | 1.515 ms | 0.870× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 106.4 ns | 131.9 ns | 0.807× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 124.4 ns | 138.9 ns | 0.896× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 132.7 ns | 144.3 ns | 0.920× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 130.2 ns | 223.2 ns | 0.583× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 133.8 ns | 321.4 ns | 0.416× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 150.9 ns | 656.1 ns | 0.230× | 458 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 8192 bits | 190.0 ns | 1.3 µs | 0.150× | 458 | 7/7 | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 452.0 ns | 573.4 ns | 0.788× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 658.9 ns | 920.3 ns | 0.716× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 824.9 ns | 1.3 µs | 0.618× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 907.0 ns | 2.3 µs | 0.386× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.4 µs | 3.1 µs | 0.444× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.1 µs | 7.7 µs | 0.400× | 458 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 8192 bits | 10.5 µs | 16.7 µs | 0.625× | 458 | 7/7 | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 11.5 µs | 61.3 µs | 0.188× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 25.3 µs | 132.7 µs | 0.191× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 26.2 µs | 119.4 µs | 0.220× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 42.0 µs | 170.4 µs | 0.247× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 115.6 µs | 361.9 µs | 0.319× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 437.6 µs | 623.6 µs | 0.702× | 458 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 8192 bits | 1.377 ms | 1.534 ms | 0.898× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 13.4 µs | 49.8 µs | 0.268× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 24.9 µs | 94.1 µs | 0.265× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 39.4 µs | 103.8 µs | 0.380× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 58.8 µs | 159.8 µs | 0.368× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 121.9 µs | 375.1 µs | 0.325× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 469.5 µs | 1.205 ms | 0.390× | 458 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 8192 bits | 1.446 ms | 1.632 ms | 0.886× | 461 | 31/31 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 10.3 µs | 49.0 µs | 0.210× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 24.0 µs † | 92.2 µs | 0.261× † | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 29.0 µs | 120.9 µs | 0.240× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 42.1 µs | 156.7 µs | 0.269× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 108.0 µs | 420.2 µs | 0.257× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 479.1 µs | 947.0 µs | 0.506× | 458 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 8192 bits | 1.716 ms | 3.027 ms | 0.567× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 8.3 µs | 43.1 µs | 0.194× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 19.6 µs | 84.3 µs | 0.233× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 34.5 µs | 94.1 µs | 0.367× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 39.0 µs | 149.1 µs | 0.262× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 106.0 µs | 342.1 µs | 0.310× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 466.3 µs | 1.099 ms | 0.424× | 458 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 8192 bits | 1.505 ms | 3.470 ms | 0.434× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 66.1 ns | 83.6 ns | 0.792× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 65.6 ns | 84.9 ns | 0.772× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 67.0 ns | 88.8 ns | 0.754× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 65.6 ns | 99.3 ns | 0.661× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 72.4 ns | 244.6 ns | 0.296× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 87.0 ns | 390.1 ns | 0.223× | 458 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 8192 bits | 125.6 ns | 902.4 ns | 0.139× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 5.8 µs | 20.3 µs | 0.284× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 8.6 µs | 15.2 µs | 0.567× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 17.1 µs | 28.5 µs | 0.601× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 23.2 µs | 44.7 µs | 0.518× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 74.4 µs | 128.3 µs | 0.580× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 188.5 µs | 409.7 µs | 0.460× | 458 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 8192 bits | 641.1 µs | 1.182 ms | 0.543× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 6.0 µs | 9.2 µs | 0.648× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 10.0 µs | 14.6 µs | 0.687× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 17.3 µs | 24.9 µs | 0.694× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 21.9 µs | 85.8 µs | 0.255× | 470 | 31/31 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 67.2 µs | 101.3 µs | 0.664× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 190.7 µs | 307.9 µs | 0.619× | 458 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 8192 bits | 665.0 µs | 1.155 ms | 0.576× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 725.0 ns | 6.8 µs | 0.106× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 805.9 ns | 9.4 µs | 0.086× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 778.9 ns | 17.4 µs | 0.045× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.3 µs | 23.7 µs | 0.054× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 5.3 µs | 50.5 µs | 0.105× | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 14.1 µs † | 136.7 µs | 0.103× † | 458 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 8192 bits | 52.2 µs | 386.6 µs | 0.135× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 6.6 µs | 10.1 µs | 0.653× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 9.1 µs | 21.7 µs | 0.420× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 17.7 µs | 43.7 µs | 0.404× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 20.7 µs | 57.6 µs | 0.360× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 64.3 µs | 212.0 µs | 0.303× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 169.7 µs | 761.3 µs | 0.223× | 458 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 8192 bits | 502.1 µs | 2.109 ms | 0.238× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 958.7 ns | 2.0 µs | 0.479× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 1.1 µs | 2.3 µs | 0.463× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 1.5 µs | 3.1 µs | 0.477× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 1.9 µs | 3.9 µs | 0.473× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 2048 bits | 4.0 µs | 5.9 µs | 0.677× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 4096 bits | 10.2 µs | 13.3 µs | 0.765× | 458 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 8192 bits | 30.8 µs | 39.4 µs | 0.782× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 9.5 µs | 27.4 µs | 0.346× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 15.4 µs | 45.6 µs | 0.338× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 25.3 µs | 58.0 µs | 0.437× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 45.5 µs | 95.0 µs | 0.479× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 136.3 µs | 224.1 µs | 0.608× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 494.2 µs | 798.0 µs | 0.619× | 458 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 8192 bits | 1.254 ms | 1.871 ms | 0.670× | 461 | 31/31 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 10.6 µs | 20.8 µs | 0.510× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 13.8 µs | 32.3 µs | 0.429× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 30.3 µs | 51.1 µs | 0.594× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 43.1 µs | 68.6 µs | 0.629× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 125.8 µs | 175.2 µs | 0.718× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 407.9 µs | 517.6 µs | 0.788× | 458 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 8192 bits | 1.186 ms | 1.512 ms | 0.785× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 10.1 µs | 20.7 µs | 0.486× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 17.3 µs | 32.5 µs | 0.531× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 23.5 µs | 44.6 µs | 0.527× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 44.4 µs | 69.6 µs | 0.638× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 124.8 µs | 179.3 µs | 0.696× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 417.8 µs | 527.2 µs | 0.793× | 458 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 8192 bits | 1.198 ms | 1.512 ms | 0.792× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 8.9 µs | 26.8 µs | 0.331× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 17.7 µs | 251.9 µs † | 0.070× † | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 26.1 µs | 61.8 µs | 0.423× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 36.0 µs | 99.6 µs | 0.361× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 124.4 µs | 236.3 µs | 0.526× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 412.8 µs | 677.7 µs | 0.609× | 458 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 8192 bits | 1.243 ms | 2.034 ms | 0.611× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 361.8 ns | 469.6 ns | 0.770× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 440.4 ns | 605.9 ns | 0.727× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 496.3 ns | 1.2 µs | 0.417× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 685.6 ns | 2.1 µs | 0.322× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.4 µs | 3.3 µs | 0.417× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.0 µs | 7.3 µs | 0.407× | 458 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 8192 bits | 14.7 µs † | 19.1 µs | 0.766× † | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 70.7 ns | 103.4 ns | 0.683× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 55.1 ns | 76.6 ns | 0.720× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 61.5 ns | 104.3 ns | 0.589× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 69.4 ns | 114.2 ns | 0.608× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 66.9 ns | 196.5 ns | 0.340× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 79.5 ns | 400.0 ns | 0.199× | 458 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 8192 bits | 128.8 ns | 958.1 ns | 0.134× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 21.5 µs | 36.3 µs | 0.592× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 33.9 µs | 68.0 µs | 0.499× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 55.2 µs | 104.1 µs | 0.530× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 102.0 µs | 163.3 µs | 0.624× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 215.6 µs | 500.7 µs | 0.431× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 788.5 µs | 1.605 ms | 0.491× | 458 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 8192 bits | 2.194 ms | 4.650 ms | 0.472× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 1.0 µs | 1.5 µs | 0.671× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 1.2 µs | 2.0 µs | 0.600× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 1.5 µs | 2.7 µs | 0.538× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 2.1 µs | 3.5 µs | 0.598× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 4.8 µs | 7.1 µs | 0.675× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 10.9 µs | 22.6 µs | 0.483× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 8192 bits | 31.4 µs | 40.5 µs | 0.777× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 962.7 ns | 1.5 µs | 0.653× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 1.6 µs | 2.6 µs | 0.608× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 1.5 µs | 3.0 µs | 0.483× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 2.1 µs | 3.8 µs | 0.550× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 4.6 µs | 7.4 µs | 0.621× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 10.3 µs | 20.4 µs | 0.507× | 458 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 8192 bits | 30.7 µs | 41.9 µs | 0.732× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 5.4 µs | 17.3 µs | 0.311× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 9.6 µs | 16.6 µs | 0.580× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 17.6 µs | 30.4 µs | 0.579× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 25.6 µs | 43.4 µs | 0.590× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 70.6 µs | 123.5 µs | 0.572× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 231.3 µs | 595.0 µs | 0.389× | 458 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 8192 bits | 608.0 µs | 1.058 ms | 0.575× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 5.7 µs | 8.4 µs | 0.676× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 9.8 µs | 13.9 µs | 0.702× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 18.3 µs | 26.2 µs | 0.699× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 24.6 µs | 106.5 µs | 0.231× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 70.6 µs | 101.8 µs | 0.694× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 234.0 µs | 418.9 µs | 0.559× | 458 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 8192 bits | 608.6 µs | 1.158 ms | 0.525× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 322.6 ns | 662.5 ns | 0.487× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 424.0 ns | 926.5 ns | 0.458× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 448.8 ns | 1.1 µs | 0.415× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 438.7 ns | 1.0 µs | 0.422× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 1.2 µs | 2.2 µs | 0.557× | 458 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 2.0 µs | 4.7 µs | 0.421× | 471 | 31/31 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 8192 bits | 5.9 µs | 11.3 µs | 0.516× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.3 µs | 1.4 µs | 0.932× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 1.5 µs | 2.3 µs | 0.681× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 2.2 µs | 2.8 µs | 0.760× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 2.6 µs | 3.3 µs | 0.789× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 6.1 µs | 6.7 µs | 0.912× | 458 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 14.2 µs | 15.4 µs | 0.917× | 460 | 31/31 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 8192 bits | 42.2 µs | 44.6 µs | 0.948× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 89.6 ns | 112.3 ns | 0.797× | 459 | 31/31 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 117.2 ns | 132.0 ns | 0.888× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 119.3 ns | 139.8 ns | 0.853× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 101.0 ns | 137.7 ns | 0.733× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 98.8 ns | 284.4 ns | 0.347× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 123.7 ns | 710.8 ns | 0.174× | 458 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 8192 bits | 115.6 ns | 1.1 µs | 0.105× | 458 | 7/7 | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 495.8 ns | 605.7 ns | 0.819× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 550.2 ns | 1.0 µs | 0.548× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 763.1 ns | 1.6 µs | 0.463× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 750.3 ns | 2.0 µs | 0.374× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.3 µs | 3.2 µs | 0.421× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.8 µs | 7.0 µs | 0.545× | 458 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 8192 bits | 15.9 µs | 26.6 µs | 0.598× | 458 | 7/7 | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 7.3 µs | 14.6 µs | 0.500× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 12.9 µs | 23.3 µs | 0.552× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 20.7 µs | 41.0 µs | 0.506× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 24.6 µs | 45.2 µs | 0.544× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 80.5 µs | 149.5 µs | 0.539× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 282.2 µs | 630.0 µs | 0.448× | 458 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 8192 bits | 812.4 µs | 1.244 ms | 0.653× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 7.4 µs | 34.1 µs | 0.216× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 15.4 µs | 29.1 µs † | 0.528× † | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 20.5 µs | 97.3 µs | 0.210× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 27.4 µs | 41.2 µs | 0.665× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 88.3 µs | 125.4 µs | 0.704× | 458 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 206.9 µs | 352.7 µs | 0.587× | 460 | 31/31 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 8192 bits | 794.0 µs | 1.472 ms | 0.539× | 458 | 7/7 | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 19.6 ns | 37.2 ns | 0.527× | 458 | 7/7 | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 29.4 ns | 64.4 ns | 0.456× | 458 | 7/7 | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 60.4 ns | 76.9 ns | 0.786× | 458 | 7/7 | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 26.6 ns | 41.9 ns | 0.634× | 458 | 7/7 | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 48.7 ns | 72.3 ns | 0.674× | 458 | 7/7 | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 34.9 ns | 46.3 ns | 0.753× | 458 | 7/7 | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 35.5 ns | 36.5 ns | 0.972× | 458 | 7/7 | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 163.8 ns | 184.3 ns | 0.889× | 458 | 7/7 | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 174.3 ns | 197.3 ns | 0.884× | 458 | 7/7 | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 226.9 ns | 269.2 ns | 0.843× | 458 | 7/7 | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 229.8 ns | 265.9 ns | 0.864× | 458 | 7/7 | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 117.5 µs | 123.3 µs | 0.953× | 458 | 7/7 | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 3.4 µs | 6.3 µs | 0.543× | 458 | 7/7 | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.6 µs | 3.5 µs | 0.758× | 458 | 7/7 | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.5 µs | 3.9 µs | 0.893× | 458 | 7/7 | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 63.9 µs | 533.7 µs | 0.120× | 458 | 7/7 | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.0 µs | 3.8 µs | 0.779× | 458 | 7/7 | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 237.4 ns | 250.2 ns | 0.949× | 458 | 7/7 | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 157.4 ns | 193.8 ns | 0.812× | 458 | 7/7 | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 17.6 ns | 37.2 ns | 0.473× | 458 | 7/7 | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.895 ms | 4.405 ms | 0.884× | 458 | 7/7 | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.2 µs | 3.0 µs | 0.710× | 458 | 7/7 | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 1.9 µs | 2.6 µs | 0.705× | 458 | 7/7 | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 67.8 µs | 118.0 µs | 0.574× | 458 | 7/7 | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 37.8 ns | 49.0 ns | 0.771× | 458 | 7/7 | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 25.9 ns | 45.0 ns | 0.575× | 458 | 7/7 | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 185.4 ns | 275.2 ns | 0.674× | 458 | 7/7 | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 27.7 ns | 56.8 ns | 0.487× | 458 | 7/7 | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 60.1 ns | 70.4 ns | 0.853× | 458 | 7/7 | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 23.9 ns | 114.4 ns | 0.209× | 458 | 7/7 | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.2 µs | 5.6 µs | 0.564× | 458 | 7/7 | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.5 µs | 5.0 µs | 0.706× | 458 | 7/7 | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 4.6 µs | 6.6 µs | 0.706× | 458 | 7/7 | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 34.4 ns | 118.2 ns | 0.291× | 458 | 7/7 | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.3 µs | 2.8 µs | 0.849× | 458 | 7/7 | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 25.2 ns | 107.9 ns | 0.234× | 458 | 7/7 | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.9 µs | 3.8 µs | 0.771× | 458 | 7/7 | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 2.7 µs | 3.5 µs | 0.758× | 458 | 7/7 | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 309.9 ns | 404.1 ns | 0.767× | 458 | 7/7 | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.2 µs | 4.3 µs | 0.759× | 458 | 7/7 | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.1 µs | 4.6 µs | 0.683× | 458 | 7/7 | GMP 6.3.0; composition |

### Comparison run provenance

Reference pairs use both timings from their stated run. Source fingerprints also include newer native-only refreshes;
an em dash marks a run without a reference worker. Older observations remain historical evidence, not a claim about
unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 458 | 2026-12-31T16:27:32.809Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 459 | 2026-12-31T17:07:46.189Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 460 | 2026-12-31T17:07:48.808Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 461 | 2026-12-31T17:07:52.032Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 462 | 2026-12-31T17:07:55.109Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 463 | 2026-12-31T17:07:57.459Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 464 | 2026-12-31T17:07:59.681Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 465 | 2026-12-31T17:08:03.300Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 466 | 2026-12-31T17:08:07.403Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 467 | 2026-12-31T17:08:16.285Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 470 | 2026-12-31T17:10:13.623Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 471 | 2026-12-31T17:10:16.826Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 474 | 2026-12-31T17:10:47.150Z | `05eee170a354e03e5c74495278210d7769ffdc0ef4e768012eb9f8605b812ce3` | `078632011eb67b8c67614d68404a4a0274af9a5ec1565666a3bb3e30a8214af8` | `8333e2c710d1dba4920d889f277ecddfbaa56a496a861697d85133aef2fef20c` |
| 482 | 2026-12-31T18:20:20.511Z | `a2f9ce4df862417a5a8a0ce408607bdcdce90647ca23941afc5f687c1f7fc960` | `4d4d816031b5d6e53f9922b32c607ea08a016c7c22b24dd1d81d09009b898aa8` | `500bba6dce53325e70d2f229f556a7f0c8f568c7ca3d7604936096feb9719986` |
| 483 | 2026-12-31T18:20:25.453Z | `a2f9ce4df862417a5a8a0ce408607bdcdce90647ca23941afc5f687c1f7fc960` | `4d4d816031b5d6e53f9922b32c607ea08a016c7c22b24dd1d81d09009b898aa8` | `500bba6dce53325e70d2f229f556a7f0c8f568c7ca3d7604936096feb9719986` |
| 570 | 2026-12-31T22:26:36.777Z | `2ee6e7ff42b6642e111101075570b9326e097afb9159984d11532e37e0c71723` | `984f976df0cd4f80d0e19149f3a1014729e32fd2bfaf36b91df8c2cb16526174` | `121728d5a8a2fc119b6d263f2497fb66930f2c22e2853fbf774fd760cc2c478d` |
| 571 | 2026-12-31T22:27:00.220Z | `2ee6e7ff42b6642e111101075570b9326e097afb9159984d11532e37e0c71723` | `984f976df0cd4f80d0e19149f3a1014729e32fd2bfaf36b91df8c2cb16526174` | `121728d5a8a2fc119b6d263f2497fb66930f2c22e2853fbf774fd760cc2c478d` |
| 581 | 2026-12-31T22:49:53.431Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 582 | 2026-12-31T22:50:11.161Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 583 | 2026-12-31T22:50:28.244Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 584 | 2026-12-31T22:50:47.931Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 585 | 2026-12-31T22:51:05.284Z | `9d4f1babf0160f529508767d70af6a6df2c1ecd45576428da0b756eceb7503d0` | `c92fcfbcd920065daa90d9abb9012812425a259919f1dc6547eabe730d3da857` | `d22223124b50e63b3d90c4db757685c202fa31c70206aff9e5d3509a12c6278c` |
| 588 | 2026-12-31T23:04:59.439Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 598 | 2026-12-31T23:08:22.008Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 599 | 2026-12-31T23:08:23.220Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 600 | 2026-12-31T23:08:24.476Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 601 | 2026-12-31T23:08:26.243Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 602 | 2026-12-31T23:08:28.474Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 603 | 2026-12-31T23:08:39.156Z | `0a7be64279697bb7036039c6cf9be78464dc72e7a288a671d5dc3008fde8d002` | `e3b0bd2229a8b40017f097bb767f78687ed78d458ccbb3d8b1b99f8b2b7a2e78` | `9b573ec1cfd1b63284b2befc138ad0ba90c6a241503c6d817b8fccdc876596a9` |
| 607 | 2026-12-31T23:49:31.457Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 608 | 2026-12-31T23:50:13.801Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 609 | 2026-12-31T23:50:27.112Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 610 | 2026-12-31T23:50:35.655Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 611 | 2026-12-31T23:50:42.153Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 612 | 2026-12-31T23:50:48.577Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 613 | 2026-12-31T23:50:54.980Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 616 | 2027-01-01T08:16:24.055Z | `ff39b9e2e6027523c8e6c9cca43c688d04d9103ca4da889d3302bc1e4eaae36c` | `c78399378d2bd54b37e2f531a2aaa583feacbbc4f454aac71485d1191696b5bb` | — |
| 617 | 2027-01-01T08:26:23.159Z | `16877dc5a395e0b0902d088a8247240236ca12b3512518f3cc302dce9d78ba57` | `d260d87f98e040bf5dce6317c6fe99ab8c5cea22f5c6764b9a166795f4ddee71` | — |
| 618 | 2027-01-01T08:31:19.857Z | `fdffdea22a7b902244c0b1f16f5f7324dc1c35d4c37bf529c53f781750048029` | `f1d34a8422eb6a4f7a0fa1692f326776f324431810e97a7237120e45dd0e8218` | — |
| 619 | 2027-01-01T08:55:24.965Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 620 | 2027-01-01T09:07:03.064Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 621 | 2027-01-01T09:08:47.206Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 622 | 2027-01-01T09:12:07.018Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 623 | 2027-01-01T09:12:13.506Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 624 | 2027-01-01T09:23:24.495Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 625 | 2027-01-01T09:24:15.506Z | `bafd31486fadab70e47e98c9de05a7e538b186931174ab7caacb310657e767b4` | `7802b1c08b4775d008a999361f6689cbce48b74f6e664ec84075afe1032d26eb` | — |
| 626 | 2027-01-01T11:30:11.454Z | `9d2cc508f49af69b24dd7c1c8ba5a562dc553495d8eb3f814def50f57e8aa3c2` | `4fc713993f440b243f964e26923cc4503a16d5694f6237c224f132d72dbfaf51` | — |
| 627 | 2027-01-01T12:31:32.406Z | `70a7ac12db3ee21bff6a4180ed9eaadadb8f57c2cb9d028c3a20cede64f520df` | `ba43715a674f8c9dff7b37b5a797d7ae3b682d1dff9070093d52b81ddb4f7733` | — |
| 628 | 2027-01-01T14:24:59.816Z | `fa3e29d53d40b9711cee2bdd2398ed73efe1784c95f68564917a06cf1b7c984c` | `c1f5984ef6b8747d6f0b1d71e0bd48bb6820a4e8d4c841c09afc0bb50a0dc9e7` | — |
| 629 | 2027-01-01T15:35:04.315Z | `2d7cfef39347b82518e8871068a06e28b92c25b2fb020d1c0c0c62ee5c62e9ed` | `cd53fbbab9cd42ee55a765b59e69374f7953f83b8fd05cb484d715a05a197c6a` | — |
| 630 | 2027-01-01T15:35:19.832Z | `2d7cfef39347b82518e8871068a06e28b92c25b2fb020d1c0c0c62ee5c62e9ed` | `cd53fbbab9cd42ee55a765b59e69374f7953f83b8fd05cb484d715a05a197c6a` | — |
| 631 | 2027-01-01T15:42:28.353Z | `2d7cfef39347b82518e8871068a06e28b92c25b2fb020d1c0c0c62ee5c62e9ed` | `cd53fbbab9cd42ee55a765b59e69374f7953f83b8fd05cb484d715a05a197c6a` | — |
| 632 | 2027-01-01T15:42:31.084Z | `2d7cfef39347b82518e8871068a06e28b92c25b2fb020d1c0c0c62ee5c62e9ed` | `cd53fbbab9cd42ee55a765b59e69374f7953f83b8fd05cb484d715a05a197c6a` | — |

<!-- MARS-BENCHMARKS:END -->

The focused benchmark samples below were collected on an
`Intel(R) Core(TM) i7-4510U CPU @ 2.00GHz` laptop, with `4` logical CPUs
(`2` cores, `2` threads per core). Treat them as illustrative rather than as a
strict cross-machine baseline.

## Running Benchmarks

From the repository root:

```sh
make -j1 bench-db ARGS='run'
make -j1 bench-db ARGS='update-docs'
make -j1 bench_integrator
make -j1 bench_matrix_expr
make -j1 bench_qfloat_gamma_maths
make -j1 bench_qcomplex_maths
```

Run benchmarks sequentially, keeping processor load and allocator state
comparable between measurements.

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

Use `make -j1 bench-db ARGS='run'` for the current public `number_t` catalogue.
Its [generated timing tables](#floating-point-real) and
[independent comparisons](#independent-library-comparisons) include:

- elementary functions such as `exp`, `ln`, `lg`, `sqrt`, `sin`, `cos`, `atan`,
  `sinh`, `tanh`, and `pow`
- paired output functions such as `sincos` and `sinhcosh`
- special functions such as `gamma`, `lgamma`, `digamma`, `trigamma`,
  `tetragamma`, `erf`, `erfc`, `gammainv`, `lambert_W0`, `lambert_Wm1`,
  `beta`, `logbeta`, `binomial`, `normal_pdf`, `normal_cdf`, `Ei`, and `E1`
- named constants such as `pi`, `e`, and Euler-Mascheroni

The catalogue measures generic dispatch and result creation as well as the
mathematical operation. Floating profiles extend through **8192 bits**; the
integer and fraction profiles retain exact operands. Update the published values
with `make -j1 bench-db ARGS='update-docs'`. Historical investigations remain
labelled with their original runs and protocols.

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

The [recorded qfloat table](#qfloat) gives the current operands and medians at
approximately **106 bits**, together with independent MPFR comparisons where
available. A Number default of 256 bits does not increase qfloat precision.
The focused binary reports arithmetic means; these are a separate protocol from
the persistent catalogue's median of timed batches.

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

The [recorded qcomplex table](#qcomplex) gives the current operands and medians
at approximately **106 bits per component**, together with independent MPC
comparisons where available. Strict-rounding mismatches remain explicit and
receive no speed ratio. Focused arithmetic means and catalogue batch medians
must not be combined into one timing comparison.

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
