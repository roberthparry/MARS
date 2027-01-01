# Benchmarks

MARS includes persistent mathematical benchmarks and focused binaries for symbolic,
integrator-heavy and arithmetic-core paths.

The complete catalogue supplies the current warm-call snapshot. Dated optimisation
records above it retain their original measurements for before/after comparisons;
they are historical results, rather than estimates for the final build.

## Current catalogue, 1 January 2027

Full run **635** measured all **3914 cases** sequentially on CPU **3**, with
seven samples and a 60-second worker limit: **3040 native passes**, **874
unsupported cases**, and no native failures or timeouts. Independent comparisons
recorded **781 matches**, the same **34 fixed qfloat/qcomplex rounding
mismatches**, and one MPFR zeta reference timeout. Run **649** repeated that
8192-bit comparison with seven samples and a 300-second limit; it passed in
74.7 seconds overall. The original timeout and mismatch diagnostics remain stored.

Runs **636–648** repeat all **42 native timing warnings** with 31 samples.
Three warnings remained, all at 1024 bits: complex `logbeta`, complex
`zeta_pair` and real `digammainv`. Their flags remain visible and excluded from
baselines. Saved/final library controls produced identical complete outputs.
Separate CPU-clock control medians were **1.770/1.784 ms**, **0.874/0.858 ms**
and **2.061/1.981 ms**, respectively; wall-clock samples also varied between
repeats. These controls do not replace the catalogue protocol or clear its flags.
No warning threshold or baseline was reset.

All four guides were regenerated from the full run and its compatible final-build
confirmations. Their timing tables and independent reference pairs retain run,
sample and build provenance. The fixed-precision descriptions distinguish nominal
106-bit storage from each function's actual convergence and rounding guarantees.

Final-build verification passed **6906 qfloat** and **6776 qcomplex** cases,
including sequential repeats to review aggregate timing warnings, followed by all
**294 README examples**. The earlier Number, Calculator, Expression, Matrix and
Equation regressions are recorded with the inverse-gamma update below.
Fixed-complex gamma fixture controls retained identical complete outputs and
overlapping saved/final CPU-time ranges; aggregate warnings remain recorded.
Compliance and native numerical boundary checks passed. No memory-tool tests ran.

The final history audit retained all **268,746 results present at the start of
this refresh**, with **296,200 raw results** after verification. Case identities,
selections, fixtures and timing counters were preserved, including all 30 new
inverse fixtures. All original benchmark and reference observations and samples
were also preserved. Compaction retained an identical SQL dump; database integrity
and foreign-key checks passed.

## Real inverse-gamma update

This implementation record retains the paired measurements from runs **633–634**.
The complete catalogue below supplies the current timing snapshot.

Run **634** measured the 8192-bit `gammainv(9.5)` row at **61.959 ms**, compared with the
previously published **119.211 ms**. Paired 31-sample runs on CPU **3** separate
machine variation from the implementation change: control run **633** links the
preceding native archive into the same benchmark runner, and run **634** uses
the revised implementation. Both retain the same input and timing protocol.

| Operation | Input | Paired prior, 8192 bits | Updated, 8192 bits |
|---|---|---:|---:|
| `gammainv` | 9.5 | 76.133 ms | 61.959 ms |
| `gammainv_m1` | 2 | 76.405 ms | 62.927 ms |
| `lgammainv` | 1 | 78.326 ms | 62.359 ms |
| `lgammainv_m1` | 1 | 76.367 ms | 64.435 ms |
| `factorialinv` | 2 | 77.648 ms | 60.480 ms |

The paired 8192-bit improvement is **15.6–22.1%**. All seven precision columns
improve for all five operations; neither run records a slowdown flag. Inverse
gamma at 256 bits falls from **212.6 µs** to **89.2 µs** in this pair.

The real solver plans its Newton stages backwards from the complete guarded
target and encloses slopes at half-stage relative accuracy. An unclipped final
correction can use a Taylor residual certificate, including slope uncertainty,
forward and target errors, arithmetic roundoff and a positive trigamma bound.
The root interval must still establish one final rounding. An insufficient
certificate retains direct forward refinement. The ordinary branch bracket
starts with a coarse enclosed gamma minimum and grows independently when the
target is ambiguous. The five related inverses share this policy, with no
input-dependent answer cache.

Thirty SQL-backed independent MPFR root comparisons passed **753 assertions**,
covering 256 through 8192 bits, neighbouring stored targets, different source
and default precisions, unchanged inputs and all four host rounding modes.
The existing real-branch reference matrix also passed through 4096 bits. A
focused branch run through 256 bits passed **7,219 assertions**; separate
ownership, fresh-cache recovery and related inverse checks passed **971**,
**1,007** and **2,661 assertions** respectively. Retained non-real fixtures check
supported dispatch with independently widened MPC forward values. Allocation
fixtures require either a complete correct fallback or an ENOMEM failure, and
check each input's participating precision independently of the calling default.

Full regressions passed **13,831 Number, 1,798 Calculator, 1,793 Expression,
341 Matrix and 234 Equation cases**. Compliance and native numerical boundary
checks passed, followed by all **35 affected Number and top-level README
examples**. The new inverse benchmarks have no slowdown flags. Inherited
regression warnings were reviewed against the preceding run: the matrix Appell
Jordan case took 707 ms versus 673 ms, and high-precision zeta equation starts
took 32.0 s versus 32.3 s. Original warnings remain recorded and excluded from
baseline statistics; no thresholds or baselines were reset.

The history audit for that checkpoint retained all **250,613 starting raw results**,
existing case identities, selections, fixtures and timing counters. Its database
contained **268,746 raw results** and all 30 new inverse fixtures. Compaction preserved
an identical SQL dump; integrity and foreign-key checks passed. All original
benchmark and reference results and raw samples remain stored. No memory-tool
tests were run.

## Appell high-precision update

This implementation record retains runs **629–632**; the complete catalogue
below supplies the current timings for the same inputs.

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
run 630. These confirmations supplied the final observations for that investigation.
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

This historical sweep started from warm-call cells above 100 ms in the published catalogue that
had no matching independent-library comparison for their profile and precision.
The older full catalogue included workloads absent from the retained filtered-run
history, so both sources were inspected. Fresh measurements distinguished remaining
costs from older timings already improved by shared kernels. The same operands, CPU 3
affinity, precision and timing protocol were retained; each numerical change still
required its existing accuracy, branch, remainder and rounding checks.

Baseline run **616** refreshed 76 real and complex 8192-bit cases with seven samples
on CPU 3; all passed. Forty-one remained above 100 ms. Final runs **620–621** passed
all **532 cases** across 38 operations, both profiles and all seven precisions.
These runs and the longer confirmations below remain historical records. The complete
catalogue below has since been measured again on the final build.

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

In the current snapshot from full run **635** and confirmations **636–649**, **35**
8192-bit cells without an available independent comparison exceed 100 ms. The
remaining cases are listed below; this threshold is distinct from a statistical
timing flag. These values use the same final library build as the complete tables.

<details>
<summary>Remaining 8192-bit cases above 100 ms</summary>

| Operation | Profile | Warm median (ms) |
|---|---|---:|
| `lauricella_F` | Complex | 559.284 |
| `qdigamma` | Complex | 535.550 |
| `invzetah_a` | Complex | 499.216 |
| `gammainv_m1` | Complex | 368.955 |
| `gammainv` | Complex | 368.458 |
| `lgammainv` | Complex | 367.196 |
| `lgammainv_m1` | Complex | 366.927 |
| `lommel_S` | Complex | 362.168 |
| `factorialinv` | Complex | 360.643 |
| `tetragammainv` | Complex | 261.871 |
| `legendre_chi` | Complex | 242.022 |
| `invsinc` | Complex | 215.745 |
| `diloginv` | Complex | 211.457 |
| `trigammainv` | Complex | 198.327 |
| `digammainv` | Complex | 191.624 |
| `lambert_S_unit_circle` | Complex | 182.100 |
| `lambert_S_unit_circle` | Real | 175.111 |
| `gammainc_lower` | Complex | 172.099 |
| `lauricella_F` | Real | 167.349 |
| `invzetah_s` | Complex | 167.275 |
| `zetapinv` | Complex | 164.100 |
| `lambert_S_finite` | Complex | 144.383 |
| `appell_F3` | Complex | 142.522 |
| `gammainc_upper` | Complex | 141.626 |
| `gammainc_Q` | Complex | 139.533 |
| `gammainc_P` | Complex | 131.038 |
| `zetapinv` | Real | 130.847 |
| `bessel_J` | Complex | 129.023 |
| `struve_L` | Complex | 121.996 |
| `hypergeometric_pFq` | Complex | 119.559 |
| `logbeta` | Complex | 118.964 |
| `beta` | Complex | 118.845 |
| `appell_F4` | Complex | 118.685 |
| `struve_H` | Complex | 112.467 |
| `beta_pdf` | Complex | 107.841 |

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

The configured 128-run retention policy expired full run **458** during run **586**, after which
the automatic documentation command could no longer select a full run. Final filtered
observations were merged into the existing rows without removing operations or precision
columns. Their reference pairs and source fingerprints are included below; retained local
history was backed up before the remaining batches. Full run **635** subsequently
re-established complete coverage and the automatic documentation refresh on the final build.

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

The tables were refreshed throughout the work and then regenerated from a fresh full catalogue. Measurements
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
Benchmark run **635**, 2027-01-01T17:29:08.168Z (UTC).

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
| Ei | 2.345678 | 4.7 µs |
| Li | 2.345 | 1.4 µs |
| abs | 0.7 | 10.6 ns |
| acos | 0.7 | 1.3 µs |
| acosec | 2.345 | 1.4 µs |
| acosech | 0.7 | 902.1 ns |
| acosh | 2.345 | 807.9 ns |
| acot | 0.7 | 1.4 µs |
| acoth | 2.345 | 1.1 µs |
| add | 0.7, 0.7 | 25.4 ns |
| add_long | 17, 3 | 236.4 ns |
| addmul | 0.7, 0.7, 0.7 | 41.4 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 39.1 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 466.6 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 697.6 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 301.1 µs |
| arccovercos | 0.5 | 1.5 µs |
| arccoversin | 0.5 | 1.4 µs |
| archacovercos | 0.5 | 532.5 ns |
| archacoversin | 0.5 | 488.9 ns |
| archavercos | 0.5 | 1.0 µs |
| archaversin | 0.5 | 1.2 µs |
| arcvercos | 0.5 | 1.4 µs |
| arcversin | 0.5 | 1.5 µs |
| arg | 0.7 | 230.1 ns |
| asec | 2.345 | 1.4 µs |
| asech | 0.7 | 1.4 µs |
| asin | 0.7 | 1.2 µs |
| asinh | 0.7 | 808.0 ns |
| atan | 0.7 | 1.3 µs |
| atan2 | 0.5, -0.75 | 1.2 µs |
| atanh | 0.7 | 849.2 ns |
| bessel_I | 2, 0.7 | 1.2 µs |
| bessel_J | 2, 0.7 | 1.4 µs |
| bessel_K | 2, 0.7 | 7.8 µs |
| bessel_Y | 2, 0.7 | 8.0 µs |
| beta | 2.3, 4.5 | 32.3 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 7.9 µs |
| binomial | 5, 2 | 1.1 µs |
| ceil | 0.7 | 26.4 ns |
| chebyshev_Tn | 2, 0.7 | 728.3 ns |
| chebyshev_Un | 2, 0.7 | 678.5 ns |
| circ | 0.7 | 21.3 ns |
| clausen | 3, 0.7 | 7.3 µs |
| clausen2 | 0.7 | 3.4 µs |
| clausen2inv | 0.5 | 35.6 µs |
| conj | 0.7 | 6.3 ns |
| cos | 0.7 | 1.8 µs |
| cosec | 0.7 | 642.5 ns |
| cosech | 0.7 | 1.5 µs |
| cosh | 0.7 | 506.6 ns |
| cot | 0.7 | 927.2 ns |
| coth | 0.7 | 825.4 ns |
| covercos | 0.7 | 491.3 ns |
| coversin | 0.7 | 521.6 ns |
| cubrt | 0.7 | 242.7 ns |
| digamma | 2.345 | 2.3 µs |
| digammainv | 1 | 73.3 µs |
| dilog | 0.7 | 3.1 µs |
| diloginv | 0.5 | 15.3 µs |
| div | 0.7, 0.7 | 26.1 ns |
| erf | 0.7 | 211.4 ns |
| erfc | 0.7 | 218.3 ns |
| erfcinv | 0.5 | 224.7 ns |
| erfinv | 0.5 | 244.2 ns |
| exp | 1.23456789 | 729.0 ns |
| exp10 | 0.7 | 883.1 ns |
| exp2 | 0.7 | 832.4 ns |
| expm1 | 0.7 | 187.2 ns |
| factorialinv | 2 | 18.7 µs |
| floor | 0.7 | 27.1 ns |
| gamma | 2.345 | 3.0 µs |
| gammainc_P | 2.3, 1.4 | 5.6 µs |
| gammainc_Q | 2.3, 1.4 | 6.3 µs |
| gammainc_lower | 2.3, 1.4 | 3.8 µs |
| gammainc_upper | 2.3, 1.4 | 6.4 µs |
| gammainv | 9.5 | 24.2 µs |
| gammainv_m1 | 2 | 33.3 µs |
| hacovercos | 0.7 | 540.2 ns |
| hacoversin | 0.7 | 576.7 ns |
| harmonic_poly | 2, 0.7 | 1.1 µs |
| havercos | 0.7 | 669.8 ns |
| haversin | 0.7 | 649.6 ns |
| hermite_Hn | 2, 0.7 | 732.2 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.3 µs |
| hypot | 0.7, 1.2 | 146.1 ns |
| imag_part | 0.7 | 5.6 ns |
| inv | 0.7 | 19.1 ns |
| invE1 | 0.25 | 27.8 µs |
| invEi | 1 | 22.7 µs |
| invLi | 1 | 34.8 µs |
| invsinc | 0.5 | 11.5 µs |
| invzetah_a | 1, 2 | 132.9 µs |
| invzetah_s | 1, 1.5 | 380.8 µs |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 9.2 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.2 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 66.3 µs |
| lambert_S (unit-circle base) | 0.001 | 2.907 ms |
| lambert_W0 | 0.7 | 4.3 µs |
| lambert_Wm1 | -0.2 | 4.7 µs |
| lambert_Wn | 1, 0.7 | 12.4 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 169.3 µs |
| ldexp | 1.23456789, 3 | 62.5 ns |
| legendre_chi | 2, 0.7 | 63.4 µs |
| lerch_phi | 0.3, 2, 1.4 | 18.5 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 21.1 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 20.0 µs |
| lg | 2.345678 | 1.1 µs |
| lgamma | 2.345 | 1.9 µs |
| lgammainv | 1 | 22.5 µs |
| lgammainv_m1 | 1 | 28.4 µs |
| ln | 2.345678 | 501.5 ns |
| log | 2.345678 | 474.4 ns |
| log10 | 2.345678 | 1.1 µs |
| log1p | 0.7 | 1.0 µs |
| log2 | 2.345678 | 1.1 µs |
| logbeta | 2.3, 4.5 | 7.3 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 6.2 µs |
| lommel_S | 0.5, 0.7, 1.2 | 8.1 µs |
| mul | 0.7, 0.7 | 27.2 ns |
| mul_long | 17, 3 | 251.8 ns |
| mul_pow10 | 1.23456789, 3 | 65.6 ns |
| neg | 0.7 | 11.1 ns |
| normal_cdf | 0.7 | 47.8 ns |
| normal_logpdf | 0.7 | 18.0 ns |
| normal_logpdfinv | -2 | 94.4 ns |
| normal_pdf | 0.7 | 34.0 ns |
| normal_pdfinv | 0.125 | 991.8 ns |
| polygamma | 3, 2.345 | 2.9 µs |
| polylog | 2, 0.7 | 3.1 µs |
| polylog1 | 0.7 | 1.3 µs |
| polylog1inv | 0.5 | 243.9 ns |
| pow | 1.23456789, 3.5 | 400.7 ns |
| pow10 | 3 | 55.3 ns |
| pow_int | 1.23456789, 3 | 123.0 ns |
| pow_integer | 1.23456789, 3 | 108.3 ns |
| productlog | 0.7 | 4.4 µs |
| qdigamma | 0.5, 2.3 | 8.2 µs |
| real_part | 0.7 | 6.5 ns |
| rect | 0.7 | 24.4 ns |
| root | 1.2345, 3 | 365.0 ns |
| round | 0.7 | 29.7 ns |
| roundn | 1.23456789, 3 | 206.1 ns |
| rounds | 1.23456789, 3 | 419.5 ns |
| sec | 0.7 | 562.4 ns |
| sech | 0.7 | 574.1 ns |
| sgn | 0.7 | 18.8 ns |
| sin | 0.567 | 411.6 ns |
| sinc | 0.7 | 2.3 µs |
| sincos | 0.7 | 700.5 ns |
| sinh | 0.7 | 384.1 ns |
| sinhcosh | 0.7 | 703.5 ns |
| sqr | 0.7 | 19.9 ns |
| sqrt | 1.23456789 | 19.4 ns |
| step | 0.7 | 17.1 ns |
| struve_H | 2, 0.7 | 2.7 µs |
| struve_L | 2, 0.7 | 2.8 µs |
| sub | 0.7, 0.7 | 14.3 ns |
| submul | 0.7, 0.7, 0.7 | 51.0 ns |
| tan | 0.7 | 649.1 ns |
| tanh | 0.7 | 671.2 ns |
| tetragamma | 2.345 | 1.3 µs |
| tetragammainv | -1 | 80.9 µs |
| tri | 0.7 | 102.3 ns |
| trigamma | 2.345 | 1.2 µs |
| trigammainv | 1 | 98.6 µs |
| vercos | 0.7 | 749.3 ns |
| versin | 0.7 | 734.0 ns |
| zatahp | 2.3, 1.4 | 24.9 µs |
| zatahp (integer order) | -4, 0.75 | 23.5 µs |
| zeta | 2.345 | 23.9 µs |
| zeta_pair | 2.345 | 39.4 µs |
| zetah | 2.3, 1.4 | 16.2 µs |
| zetainv | 2 | 630.0 µs |
| zetainvn | 0, 1 | 618.0 µs |
| zetap | 2.345 | 52.5 µs |
| zetapinv | -1 | 3.141 ms |

### `qfloat`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678 | 3.1 µs |
| Ei | 2.345678 | 3.5 µs |
| Li | 2.345 | 3.0 µs |
| abs | 0.7 | 2.9 ns |
| acos | 0.7 | 621.5 ns |
| acosec | 2.345 | 634.4 ns |
| acosech | 0.7 | 730.4 ns |
| acosh | 2.345 | 743.1 ns |
| acot | 0.7 | 500.9 ns |
| acoth | 2.345 | 575.9 ns |
| add | 0.7, 0.7 | 8.5 ns |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 78.8 µs |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 511.4 µs |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 863.4 µs |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 342.0 µs |
| arccovercos | 0.5 | 637.9 ns |
| arccoversin | 0.5 | 635.4 ns |
| archacovercos | 0.5 | 26.1 ns |
| archacoversin | 0.5 | 25.4 ns |
| archavercos | 0.5 | 128.7 ns |
| archaversin | 0.5 | 125.7 ns |
| arcvercos | 0.5 | 638.3 ns |
| arcversin | 0.5 | 626.5 ns |
| asec | 2.345 | 636.6 ns |
| asech | 0.7 | 665.2 ns |
| asin | 0.7 | 633.1 ns |
| asinh | 0.7 | 733.8 ns |
| atan | 0.7 | 504.6 ns |
| atan2 | 0.5, -0.75 | 512.6 ns |
| atanh | 0.7 | 505.1 ns |
| bessel_I | 2, 0.7 | 2.9 µs |
| bessel_J | 2, 0.7 | 1.4 µs |
| bessel_K | 2, 0.7 | 14.4 µs |
| bessel_Y | 2, 0.7 | 14.5 µs |
| beta | 2.3, 4.5 | 5.3 µs |
| beta_pdf | 0.5, 2.5, 3.5 | 8.6 µs |
| binomial | 5, 2 | 138.5 ns |
| chebyshev_Tn | 2, 0.7 | 39.2 ns |
| chebyshev_Un | 2, 0.7 | 40.5 ns |
| circ | 0.7 | 16.6 ns |
| clausen | 3, 0.7 | 8.6 µs |
| clausen2 | 0.7 | 2.3 µs |
| clausen2inv | 0.5 | 45.2 µs |
| cos | 0.7 | 541.1 ns |
| cosec | 0.7 | 534.7 ns |
| cosech | 0.7 | 715.1 ns |
| cosh | 0.7 | 657.0 ns |
| cot | 0.7 | 953.0 ns |
| coth | 0.7 | 805.5 ns |
| covercos | 0.7 | 655.5 ns |
| coversin | 0.7 | 525.5 ns |
| cubrt | 0.7 | 288.9 ns |
| digamma | 2.345 | 2.7 µs |
| digammainv | 1 | 120.2 µs |
| dilog | 0.7 | 6.0 µs |
| diloginv | 0.5 | 40.6 µs |
| div | 0.7, 0.7 | 14.9 ns |
| erf | 0.7 | 1.3 µs |
| erfc | 0.7 | 1.3 µs |
| erfcinv | 0.5 | 44.9 ns |
| erfinv | 0.5 | 33.5 ns |
| exp | 1.23456789 | 704.8 ns |
| factorialinv | 2 | 29.6 µs |
| floor | 0.7 | 18.6 ns |
| gamma | 2.345 | 1.7 µs |
| gammainc_P | 2.3, 1.4 | 6.2 µs |
| gammainc_Q | 2.3, 1.4 | 6.3 µs |
| gammainc_lower | 2.3, 1.4 | 9.2 µs |
| gammainc_upper | 2.3, 1.4 | 7.7 µs |
| gammainv | 9.5 | 46.6 µs |
| gammainv_m1 | 2 | 46.8 µs |
| hacovercos | 0.7 | 497.9 ns |
| hacoversin | 0.7 | 521.2 ns |
| harmonic_poly | 2, 0.7 | 75.3 ns |
| havercos | 0.7 | 503.7 ns |
| haversin | 0.7 | 641.5 ns |
| hermite_Hn | 2, 0.7 | 49.7 ns |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 3.0 µs |
| hypot | 0.7, 1.2 | 146.6 ns |
| invE1 | 0.25 | 48.4 µs |
| invEi | 1 | 30.8 µs |
| invLi | 1 | 70.5 µs |
| invsinc | 0.5 | 17.0 µs |
| invzetah_a | 1, 2 | 234.3 µs |
| invzetah_s | 1, 1.5 | 535.8 µs |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 11.8 µs |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 333.8 ns |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 49.4 µs |
| lambert_S (unit-circle base) | 0.001 | 393.8 µs |
| lambert_W0 | 0.7 | 38.6 µs |
| lambert_Wm1 | -0.2 | 6.5 µs |
| lauricella_F | 0.5, 0.3, 2.5 | 16.4 µs |
| ldexp | 1.23456789, 3 | 12.3 ns |
| legendre_chi | 2, 0.7 | 14.3 µs |
| lerch_phi | 0.3, 2, 1.4 | 6.0 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 20.1 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 21.5 µs |
| lg | 2.345678 | 592.3 ns |
| lgamma | 2.345 | 3.3 µs |
| lgammainv | 1 | 37.5 µs |
| lgammainv_m1 | 1 | 37.8 µs |
| ln | 2.345678 | 493.5 ns |
| log | 2.345678 | 422.0 ns |
| log10 | 2.345678 | 651.3 ns |
| logbeta | 2.3, 4.5 | 12.4 µs |
| logbeta_pdf | 0.5, 2.5, 3.5 | 7.3 µs |
| lommel_S | 0.5, 0.7, 1.2 | 3.1 µs |
| mul | 0.7, 0.7 | 8.2 ns |
| mul_pow10 | 1.23456789, 3 | 42.1 ns |
| neg | 0.7 | 2.3 ns |
| normal_cdf | 0.7 | 1.4 µs |
| normal_logpdf | 0.7 | 36.0 ns |
| normal_logpdfinv | -2 | 765.0 ns |
| normal_pdf | 0.7 | 818.2 ns |
| normal_pdfinv | 0.125 | 2.7 µs |
| polygamma | 3, 2.345 | 3.2 µs |
| polylog | 2, 0.7 | 5.8 µs |
| polylog1 | 0.7 | 488.8 ns |
| polylog1inv | 0.5 | 2.2 µs |
| pow | 1.23456789, 3.5 | 1.4 µs |
| pow10 | 3 | 27.9 ns |
| pow_int | 1.23456789, 3 | 28.9 ns |
| pow_integer | 1.23456789, 3 | 41.3 ns |
| productlog | 0.7 | 122.0 µs |
| qdigamma | 0.5, 2.3 | 12.1 µs |
| rect | 0.7 | 19.0 ns |
| root | 1.2345, 3 | 324.7 ns |
| round | 0.7 | 49.7 ns |
| roundn | 1.23456789, 3 | 549.3 ns |
| rounds | 1.23456789, 3 | 759.5 ns |
| sec | 0.7 | 558.5 ns |
| sech | 0.7 | 702.2 ns |
| sgn | 0.7 | 8.9 ns |
| sin | 0.567 | 513.1 ns |
| sinc | 0.7 | 649.1 ns |
| sinh | 0.7 | 800.4 ns |
| sqr | 0.7 | 7.4 ns |
| sqrt | 1.23456789 | 51.1 ns |
| step | 0.7 | 10.1 ns |
| struve_H | 2, 0.7 | 7.6 µs |
| struve_L | 2, 0.7 | 10.3 µs |
| sub | 0.7, 0.7 | 8.5 ns |
| tan | 0.7 | 1.1 µs |
| tanh | 0.7 | 758.5 ns |
| tetragamma | 2.345 | 2.5 µs |
| tetragammainv | -1 | 104.2 µs |
| tri | 0.7 | 14.8 ns |
| trigamma | 2.345 | 1.9 µs |
| trigammainv | 1 | 157.5 µs |
| vercos | 0.7 | 506.9 ns |
| versin | 0.7 | 527.1 ns |
| zatahp | 2.3, 1.4 | 106.9 µs |
| zatahp (integer order) | -4, 0.75 | 37.6 µs |
| zeta | 2.345 | 79.4 µs |
| zetah | 2.3, 1.4 | 86.9 µs |
| zetainv | 2 | 976.6 µs |
| zetap | 2.345 | 85.7 µs |
| zetapinv | -1 | 4.203 ms |

### `qcomplex`

| Operation | Inputs | 106 bits |
|---|---|---:|
| E1 | 2.345678+0.125i | 13.7 µs |
| Ei | 2.345678+0.125i | 14.0 µs |
| Li | 2.345+0.125i | 10.5 µs |
| abs | 0.7+0.125i | 130.7 ns |
| acos | 0.7+0.125i | 1.7 µs |
| acosec | 2.345+0.125i | 1.7 µs |
| acosech | 0.7+0.125i | 1.8 µs |
| acosh | 2.345+0.125i | 2.2 µs |
| acot | 0.7+0.125i | 2.4 µs |
| acoth | 2.345+0.125i | 1.5 µs |
| add | 0.7+0.125i, 0.7+0.125i | 21.9 ns |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 492.6 µs |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 819.5 µs |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 1.100 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 1.324 ms |
| arccovercos | 0.5+0.125i | 1.9 µs |
| arccoversin | 0.5+0.125i | 1.7 µs |
| archacovercos | 0.5+0.125i | 926.8 ns |
| archacoversin | 0.5+0.125i | 853.2 ns |
| archavercos | 0.5+0.125i | 805.9 ns |
| archaversin | 0.5+0.125i | 871.9 ns |
| arcvercos | 0.5+0.125i | 1.7 µs |
| arcversin | 0.5+0.125i | 1.7 µs |
| arg | 0.7+0.125i | 528.5 ns |
| asec | 2.345+0.125i | 1.8 µs |
| asech | 0.7+0.125i | 2.2 µs |
| asin | 0.7+0.125i | 1.8 µs |
| asinh | 0.7+0.125i | 1.7 µs |
| atan | 0.7+0.125i | 2.7 µs |
| atan2 | 0.5+0.125i, -0.75+0.125i | 2.5 µs |
| atanh | 0.7+0.125i | 1.4 µs |
| bessel_I | 2, 0.7+0.125i | 48.1 µs |
| bessel_J | 2, 0.7+0.125i | 45.6 µs |
| bessel_K | 2, 0.7+0.125i | 97.1 µs |
| bessel_Y | 2, 0.7+0.125i | 114.4 µs |
| beta | 2.3+0.125i, 4.5+0.125i | 231.0 µs |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 185.3 µs |
| binomial | 5+0.125i, 2+0.125i | 158.1 µs |
| chebyshev_Tn | 2, 0.7+0.125i | 120.4 ns |
| chebyshev_Un | 2, 0.7+0.125i | 123.4 ns |
| circ | 0.7 | 25.3 ns |
| clausen | 3, 0.7+0.125i | 13.3 µs |
| clausen2 | 0.7+0.125i | 7.5 µs |
| clausen2inv | 0.5+0.125i | 198.6 µs |
| conj | 0.7+0.125i | 4.4 ns |
| cos | 0.7+0.125i | 1.6 µs |
| cosec | 0.7+0.125i | 1.7 µs |
| cosech | 0.7+0.125i | 1.7 µs |
| cosh | 0.7+0.125i | 1.7 µs |
| cot | 0.7+0.125i | 2.1 µs |
| coth | 0.7+0.125i | 1.8 µs |
| covercos | 0.7+0.125i | 1.7 µs |
| coversin | 0.7+0.125i | 1.6 µs |
| cubrt | 0.7+0.125i | 2.4 µs |
| digamma | 2.345+0.125i | 6.6 µs |
| digammainv | 1+0.125i | 4.825 ms |
| dilog | 0.7+0.125i | 25.2 µs |
| diloginv | 0.5+0.125i | 2.048 ms |
| div | 0.7+0.125i, 0.7+0.125i | 141.4 ns |
| erf | 0.7+0.125i | 25.9 µs |
| erfc | 0.7+0.125i | 24.2 µs |
| erfcinv | 0.5+0.125i | 100.3 µs |
| erfinv | 0.5+0.125i | 103.1 µs |
| exp | 1.23456789+0.125i | 1.8 µs |
| factorialinv | 2+0.125i | 1.410 ms |
| floor | 0.7+0.125i | 40.3 ns |
| gamma | 2.345+0.125i | 79.5 µs |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 106.1 µs |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 104.6 µs |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 16.5 µs |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 83.0 µs |
| gammainv | 9.5+0.125i | 1.112 ms |
| gammainv_m1 | 2+0.125i | 1.169 ms |
| hacovercos | 0.7+0.125i | 1.6 µs |
| hacoversin | 0.7+0.125i | 1.7 µs |
| harmonic_poly | 2, 0.7+0.125i | 188.8 ns |
| havercos | 0.7+0.125i | 2.0 µs |
| haversin | 0.7+0.125i | 2.2 µs |
| hermite_Hn | 2, 0.7+0.125i | 125.0 ns |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 13.8 µs |
| hypot | 0.7+0.125i, 1.2+0.125i | 425.4 ns |
| imag_part | 0.7+0.125i | 2.8 ns |
| inv | 0.7+0.125i | 87.2 ns |
| invE1 | 0.25+0.125i | 235.1 µs |
| invEi | 1+0.125i | 148.4 µs |
| invLi | 1+0.125i | 179.1 µs |
| invsinc | 0.5+0.125i | 1.881 ms |
| invzetah_a | 1+0.125i, 2 | 10.054 ms |
| invzetah_s | 1+0.125i, 1.5 | 9.025 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 51.8 µs |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 1.2 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 201.1 µs |
| lambert_S (unit-circle base) | 0.001 | 355.9 µs |
| lambert_W0 | 0.7+0.125i | 15.1 µs |
| lambert_Wm1 | -0.2+0.125i | 11.5 µs |
| lambert_Wn | 1, 0.7+0.125i | 11.9 µs |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 75.0 µs |
| ldexp | 1.23456789+0.125i, 3 | 24.0 ns |
| legendre_chi | 2, 0.7+0.125i | 95.7 µs |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 236.7 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 109.1 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 407.4 µs |
| lg | 2.345678+0.125i | 1.3 µs |
| lgamma | 2.345+0.125i | 75.7 µs |
| lgammainv | 1+0.125i | 1.452 ms |
| lgammainv_m1 | 1+0.125i | 1.441 ms |
| ln | 2.345678+0.125i | 1.0 µs |
| log | 2.345678+0.125i | 1.2 µs |
| log10 | 2.345678+0.125i | 1.2 µs |
| logbeta | 2.3+0.125i, 4.5+0.125i | 214.6 µs |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 200.2 µs |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 154.8 µs |
| mul | 0.7+0.125i, 0.7+0.125i | 52.4 ns |
| neg | 0.7+0.125i | 7.0 ns |
| normal_cdf | 0.7+0.125i | 21.2 µs |
| normal_logpdf | 0.7+0.125i | 86.9 ns |
| normal_logpdfinv | -2+0.125i | 2.7 µs |
| normal_pdf | 0.7+0.125i | 1.8 µs |
| normal_pdfinv | 0.125+0.125i | 4.1 µs |
| polygamma | 3, 2.345+0.125i | 7.4 µs |
| polylog | 2, 0.7+0.125i | 25.7 µs |
| polylog1 | 0.7+0.125i | 1.2 µs |
| polylog1inv | 0.5+0.125i | 6.0 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 3.3 µs |
| pow_integer | 1.23456789+0.125i, 3 | 136.6 ns |
| productlog | 0.7+0.125i | 16.8 µs |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 65.4 µs |
| real_part | 0.7+0.125i | 3.1 ns |
| rect | 0.7 | 23.5 ns |
| root | 1.2345+0.125i, 3 | 3.0 µs |
| round | 0.7+0.125i | 89.8 ns |
| roundn | 1.23456789+0.125i, 3 | 699.1 ns |
| rounds | 1.23456789+0.125i, 3 | 1.4 µs |
| sec | 0.7+0.125i | 2.0 µs |
| sech | 0.7+0.125i | 2.3 µs |
| sgn | 0.7 | 13.3 ns |
| sin | 0.567+0.125i | 1.8 µs |
| sinc | 0.7+0.125i | 1.9 µs |
| sinh | 0.7+0.125i | 1.8 µs |
| sqr | 0.7+0.125i | 65.2 ns |
| sqrt | 1.23456789+0.125i | 382.2 ns |
| step | 0.7 | 12.6 ns |
| struve_H | 2, 0.7+0.125i | 82.6 µs |
| struve_L | 2, 0.7+0.125i | 73.3 µs |
| sub | 0.7+0.125i, 0.7+0.125i | 20.0 ns |
| tan | 0.7+0.125i | 1.8 µs |
| tanh | 0.7+0.125i | 2.0 µs |
| tetragamma | 2.345+0.125i | 7.3 µs |
| tetragammainv | -1+0.125i | 4.978 ms |
| tri | 0.7 | 19.8 ns |
| trigamma | 2.345+0.125i | 5.6 µs |
| trigammainv | 1+0.125i | 5.426 ms |
| vercos | 0.7+0.125i | 1.8 µs |
| versin | 0.7+0.125i | 1.8 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 236.9 µs |
| zatahp (integer order) | -4, 0.75+0.125i | 107.1 µs |
| zeta | 2.345+0.125i | 144.8 µs |
| zetah | 2.3+0.125i, 1.4+0.125i | 215.3 µs |
| zetainv | 2+0.125i | 14.982 ms |
| zetainvn | 0, 1 | 783.7 µs |
| zetap | 2.345+0.125i | 146.0 µs |
| zetapinv | -1+0.125i | 42.366 ms |

### Floating point real

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits | 8192 bits |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678 | 14.6 µs | 34.8 µs | 65.9 µs | 141.1 µs | 633.5 µs | 2.335 ms | 10.554 ms |
| Ei | 2.345678 | 18.0 µs | 33.9 µs | 68.2 µs | 140.8 µs | 657.1 µs | 2.539 ms | 10.775 ms |
| Li | 2.345 | 17.0 µs | 38.3 µs | 74.3 µs | 140.8 µs | 940.5 µs | 2.208 ms | 10.155 ms |
| abs | 0.7 | 13.9 ns | 17.3 ns | 28.8 ns | 19.3 ns | 32.0 ns | 48.4 ns | 81.4 ns |
| acos | 0.7 | 6.7 µs | 13.1 µs | 15.4 µs | 26.9 µs | 97.8 µs | 272.7 µs | 1.031 ms |
| acosec | 2.345 | 5.0 µs | 11.1 µs | 15.2 µs | 24.7 µs | 95.2 µs | 486.2 µs | 926.4 µs |
| acosech | 0.7 | 3.0 µs | 7.2 µs | 10.3 µs | 21.2 µs | 51.5 µs | 164.4 µs | 647.5 µs |
| acosh | 2.345 | 3.0 µs | 7.1 µs | 10.2 µs | 20.0 µs | 418.1 µs | 164.2 µs | 433.7 µs |
| acot | 0.7 | 3.7 µs | 9.2 µs | 12.3 µs | 21.7 µs | 741.6 µs | 216.3 µs | 911.2 µs |
| acoth | 2.345 | 3.1 µs | 5.8 µs | 13.5 µs | 18.1 µs | 93.7 µs | 123.5 µs | 433.0 µs |
| add | 0.7, 0.7 | 28.5 ns | 32.7 ns | 37.5 ns | 38.2 ns | 154.9 ns | 80.1 ns | 123.8 ns |
| add_long | 17, 3 | 242.3 ns | 264.0 ns | 700.1 ns | 305.5 ns | 399.3 ns | 348.4 ns | 457.0 ns |
| addmul | 0.7, 0.7, 0.7 | 112.1 ns | 208.3 ns | 356.3 ns | 482.7 ns | 1.1 µs | 1.7 µs | 5.9 µs |
| appell_F1 | 0.5, 0.7, 0.8, 2.5, 0.2, 0.3 | 105.4 µs | 267.0 µs | 422.0 µs | 1.134 ms | 2.353 ms | 6.629 ms | 27.506 ms |
| appell_F2 | 0.5, 0.7, 0.8, 2.5, 2.6, 0.125, 0.0625 | 1.388 ms | 2.997 ms | 5.695 ms | 4.896 ms | 5.994 ms | 12.199 ms | 34.993 ms |
| appell_F3 | 0.5, 0.6, 0.7, 0.8, 2.5, 0.2, 0.3 | 1.997 ms | 4.625 ms | 7.055 ms | 6.983 ms | 11.821 ms | 21.876 ms | 46.127 ms |
| appell_F4 | 0.5, 0.7, 2.5, 2.6, 0.025, 0.04 | 941.0 µs | 2.135 ms | 3.046 ms | 3.128 ms | 5.915 ms | 10.490 ms | 26.744 ms |
| arccovercos | 0.5 | 4.4 µs | 9.7 µs | 16.5 µs | 24.7 µs | 97.1 µs | 214.1 µs | 891.3 µs |
| arccoversin | 0.5 | 4.4 µs | 10.4 µs | 14.6 µs | 24.9 µs | 102.5 µs | 228.4 µs | 894.4 µs |
| archacovercos | 0.5 | 540.3 ns | 535.4 ns | 660.7 ns | 709.4 ns | 738.9 ns | 596.3 ns | 906.7 ns |
| archacoversin | 0.5 | 522.7 ns | 554.3 ns | 707.0 ns | 655.5 ns | 824.9 ns | 827.3 ns | 764.4 ns |
| archavercos | 0.5 | 1.2 µs | 1.3 µs | 1.2 µs | 1.3 µs | 1.7 µs | 1.5 µs | 7.5 µs |
| archaversin | 0.5 | 1.2 µs | 1.3 µs | 1.6 µs | 1.3 µs | 2.0 µs | 1.4 µs | 1.8 µs |
| arcvercos | 0.5 | 6.6 µs | 12.3 µs | 17.8 µs | 22.4 µs | 88.0 µs | 238.6 µs | 947.5 µs |
| arcversin | 0.5 | 6.2 µs | 10.3 µs | 17.9 µs | 25.9 µs | 94.8 µs | 322.0 µs | 993.9 µs |
| arg | 0.7 | 287.5 ns | 348.1 ns | 366.8 ns | 432.1 ns | 574.7 ns | 447.9 ns | 342.3 ns |
| asec | 2.345 | 6.1 µs | 10.8 µs | 20.6 µs | 28.7 µs | 91.7 µs | 288.2 µs | 974.6 µs |
| asech | 0.7 | 3.4 µs | 6.4 µs | 12.3 µs | 20.5 µs | 47.6 µs | 140.5 µs | 393.4 µs |
| asin | 0.7 | 4.4 µs | 9.6 µs | 15.3 µs | 17.9 µs | 96.1 µs | 290.8 µs | 918.2 µs |
| asinh | 0.7 | 2.9 µs | 6.2 µs | 10.2 µs | 18.6 µs | 45.4 µs | 130.1 µs | 441.4 µs |
| atan | 0.7 | 4.6 µs | 8.9 µs | 11.5 µs | 30.5 µs | 79.0 µs | 227.2 µs | 925.0 µs |
| atan2 | 0.5, -0.75 | 5.0 µs | 10.0 µs | 15.6 µs | 22.6 µs | 74.2 µs | 228.4 µs | 921.3 µs |
| atanh | 0.7 | 3.1 µs | 5.3 µs | 10.8 µs | 15.2 µs | 42.5 µs | 158.0 µs | 521.0 µs |
| bessel_I | 2, 0.7 | 4.8 µs | 12.4 µs | 28.9 µs | 45.7 µs | 210.5 µs | 975.2 µs | 5.224 ms |
| bessel_J | 2, 0.7 | 5.0 µs | 16.0 µs | 28.1 µs | 45.6 µs | 181.7 µs | 761.6 µs | 4.882 ms |
| bessel_K | 2, 0.7 | 26.7 µs | 55.9 µs | 89.2 µs | 154.8 µs | 522.9 µs | 2.074 ms | 10.479 ms |
| bessel_Y | 2, 0.7 | 28.0 µs | 50.4 µs | 95.5 µs | 153.3 µs | 552.1 µs | 6.663 ms | 10.541 ms |
| beta | 2.3, 4.5 | 106.3 µs | 210.7 µs | 481.1 µs | 698.7 µs | 2.472 ms | 11.029 ms | 70.053 ms |
| beta_pdf | 0.5, 2.5, 3.5 | 89.6 µs | 166.9 µs | 361.0 µs | 615.9 µs | 2.257 ms | 10.482 ms | 60.011 ms |
| binomial | 5, 2 | 1.5 µs | 1.5 µs | 2.5 µs | 1.8 µs | 1.8 µs | 1.6 µs | 1.7 µs |
| ceil | 0.7 | 24.4 ns | 24.6 ns | 30.0 ns | 28.0 ns | 33.4 ns | 26.9 ns | 40.5 ns |
| chebyshev_Tn | 2, 0.7 | 845.0 ns | 917.5 ns | 1.2 µs | 1.4 µs | 2.5 µs | 4.8 µs | 10.9 µs |
| chebyshev_Un | 2, 0.7 | 850.8 ns | 963.1 ns | 1.0 µs | 1.5 µs | 2.6 µs | 4.9 µs | 10.3 µs |
| circ | 0.7 | 23.0 ns | 24.3 ns | 27.8 ns | 23.7 ns | 23.6 ns | 26.3 ns | 26.8 ns |
| clausen | 3, 0.7 | 17.9 µs | 28.4 µs | 75.2 µs | 108.2 µs | 438.1 µs | 1.919 ms | 11.867 ms |
| clausen2 | 0.7 | 20.5 µs | 38.9 µs | 72.1 µs | 140.3 µs | 600.0 µs | 2.413 ms | 15.268 ms |
| clausen2inv | 0.5 | 130.3 µs | 203.8 µs | 374.1 µs | 479.8 µs | 2.023 ms | 7.913 ms | 52.289 ms |
| conj | 0.7 | 17.4 ns | 18.1 ns | 20.1 ns | 23.8 ns | 28.9 ns | 45.7 ns | 89.6 ns |
| cos | 0.7 | 2.1 µs | 4.4 µs | 9.2 µs | 12.4 µs | 40.0 µs | 120.6 µs | 877.4 µs |
| cosec | 0.7 | 3.4 µs | 5.0 µs | 12.2 µs | 17.2 µs | 41.4 µs | 143.7 µs | 616.7 µs |
| cosech | 0.7 | 2.8 µs | 5.2 µs | 12.1 µs | 13.8 µs | 43.2 µs | 140.2 µs | 622.1 µs |
| cosh | 0.7 | 1.9 µs | 4.2 µs | 10.3 µs | 13.1 µs | 44.1 µs | 171.4 µs | 496.0 µs |
| cot | 0.7 | 3.0 µs | 5.3 µs | 7.9 µs | 15.6 µs | 41.3 µs | 151.9 µs | 483.8 µs |
| coth | 0.7 | 2.5 µs | 5.1 µs | 9.3 µs | 16.4 µs | 44.7 µs | 158.8 µs | 574.8 µs |
| covercos | 0.7 | 2.0 µs | 4.2 µs | 7.6 µs | 14.4 µs | 49.7 µs | 142.8 µs | 566.2 µs |
| coversin | 0.7 | 2.1 µs | 4.0 µs | 9.6 µs | 15.4 µs | 49.8 µs | 140.0 µs | 624.1 µs |
| cubrt | 0.7 | 636.7 ns | 1.0 µs | 1.5 µs | 1.7 µs | 4.0 µs | 9.0 µs | 33.0 µs |
| digamma | 2.345 | 31.9 µs | 75.5 µs | 158.6 µs | 295.9 µs | 893.8 µs | 3.277 ms | 23.184 ms |
| digammainv | 1 | 344.9 µs | 706.6 µs | 1.048 ms | 2.125 ms † | 6.782 ms | 22.660 ms | 79.197 ms |
| dilog | 0.7 | 27.9 µs | 57.3 µs | 124.2 µs | 184.8 µs | 579.5 µs | 3.849 ms | 14.626 ms |
| diloginv | 0.5 | 99.2 µs | 204.2 µs | 410.9 µs | 628.2 µs | 1.667 ms | 6.205 ms | 36.190 ms |
| div | 0.7, 0.7 | 48.7 ns | 51.4 ns | 57.0 ns | 53.7 ns | 59.9 ns | 62.2 ns | 80.4 ns |
| erf | 0.7 | 11.3 µs | 25.7 µs | 56.3 µs | 81.6 µs | 364.2 µs | 2.070 ms | 11.516 ms |
| erfc | 0.7 | 11.5 µs | 25.1 µs | 56.9 µs | 96.2 µs | 438.3 µs | 1.543 ms | 10.158 ms |
| erfcinv | 0.5 | 41.1 µs | 72.9 µs | 166.4 µs | 275.0 µs | 8.012 ms | 4.323 ms | 24.797 ms |
| erfinv | 0.5 | 41.2 µs | 76.9 µs | 165.0 µs | 287.7 µs | 7.620 ms | 3.890 ms | 24.570 ms |
| exp | 1.23456789 | 2.6 µs | 5.3 µs | 10.7 µs | 15.1 µs | 147.1 µs | 109.8 µs | 506.1 µs |
| exp10 | 0.7 | 3.2 µs | 5.9 µs | 27.7 µs | 19.4 µs | 179.8 µs | 119.0 µs | 803.4 µs |
| exp2 | 0.7 | 2.7 µs | 6.1 µs | 11.0 µs | 17.5 µs | 52.3 µs | 110.7 µs | 740.3 µs |
| expm1 | 0.7 | 2.0 µs | 6.0 µs | 9.1 µs | 16.9 µs | 66.9 µs | 141.9 µs | 522.4 µs |
| factorialinv | 2 | 89.3 µs | 207.2 µs | 327.4 µs | 532.1 µs | 1.796 ms | 12.757 ms | 81.378 ms |
| floor | 0.7 | 27.2 ns | 25.3 ns | 45.5 ns | 28.6 ns | 26.3 ns | 28.5 ns | 30.3 ns |
| gamma | 2.345 | 37.0 µs | 99.3 µs | 208.8 µs | 245.1 µs | 796.2 µs | 3.932 ms | 22.311 ms |
| gammainc_P | 2.3, 1.4 | 98.7 µs | 194.4 µs | 403.2 µs | 505.5 µs | 2.070 ms | 11.397 ms | 55.120 ms |
| gammainc_Q | 2.3, 1.4 | 112.5 µs | 235.9 µs | 449.3 µs | 580.3 µs | 2.079 ms | 10.634 ms | 49.479 ms |
| gammainc_lower | 2.3, 1.4 | 60.8 µs | 102.4 µs | 172.9 µs | 360.8 µs | 1.434 ms | 6.351 ms | 26.766 ms |
| gammainc_upper | 2.3, 1.4 | 104.5 µs | 177.7 µs | 444.4 µs | 751.9 µs | 2.283 ms | 10.501 ms | 56.725 ms |
| gammainv | 9.5 | 104.7 µs | 245.8 µs | 527.6 µs | 609.9 µs | 2.226 ms | 16.773 ms | 84.178 ms |
| gammainv_m1 | 2 | 121.6 µs | 321.5 µs | 513.1 µs | 755.2 µs | 1.932 ms | 15.984 ms | 69.883 ms |
| hacovercos | 0.7 | 2.2 µs | 4.6 µs | 9.8 µs | 14.8 µs | 48.8 µs | 156.9 µs | 591.8 µs |
| hacoversin | 0.7 | 2.8 µs | 4.5 µs | 9.9 µs | 14.0 µs | 46.1 µs | 157.0 µs | 615.9 µs |
| harmonic_poly | 2, 0.7 | 1.9 µs | 2.5 µs | 3.1 µs | 2.6 µs | 5.3 µs | 8.6 µs | 29.6 µs |
| havercos | 0.7 | 2.3 µs | 7.3 µs | 8.7 µs | 11.0 µs | 51.6 µs | 148.6 µs | 616.0 µs |
| haversin | 0.7 | 2.4 µs | 4.8 µs | 7.8 µs | 13.9 µs | 57.3 µs | 153.6 µs | 480.5 µs |
| hermite_Hn | 2, 0.7 | 1.0 µs | 1.0 µs | 1.4 µs | 1.4 µs | 3.2 µs | 5.1 µs | 10.6 µs |
| hypergeometric_pFq | 0.7, 2.5, 0.3 | 25.9 µs | 44.9 µs | 107.2 µs | 147.8 µs | 641.1 µs | 3.294 ms | 34.514 ms |
| hypot | 0.7, 1.2 | 338.6 ns | 570.3 ns | 916.8 ns | 1.4 µs | 2.8 µs | 7.1 µs | 17.1 µs |
| imag_part | 0.7 | 7.7 ns | 5.8 ns | 7.9 ns | 7.4 ns | 6.5 ns | 8.0 ns | 7.6 ns |
| inv | 0.7 | 178.7 ns | 225.1 ns | 445.4 ns | 618.1 ns | 2.0 µs | 4.6 µs | 15.6 µs |
| invE1 | 0.25 | 93.0 µs | 160.8 µs | 374.2 µs | 437.8 µs | 1.653 ms | 5.579 ms | 21.989 ms |
| invEi | 1 | 68.0 µs | 124.0 µs | 364.6 µs | 305.8 µs | 1.136 ms | 5.722 ms | 20.869 ms |
| invLi | 1 | 129.8 µs | 257.4 µs | 345.8 µs | 661.3 µs | 2.510 ms | 10.581 ms | 42.004 ms |
| invsinc | 0.5 | 34.0 µs | 47.6 µs | 88.2 µs | 85.7 µs | 295.9 µs | 826.2 µs | 3.336 ms |
| invzetah_a | 1, 2 | 536.4 µs | 1.120 ms | 1.755 ms | 1.989 ms | 6.715 ms | 21.131 ms | 90.561 ms |
| invzetah_s | 1, 1.5 | 814.5 µs | 1.313 ms | 1.993 ms | 2.295 ms | 6.601 ms | 15.948 ms | 37.598 ms |
| lambert_S | 0.5, 0.25, 1.25, 1, -1, inf | 32.8 µs | 65.6 µs | 75.2 µs | 83.4 µs | 224.8 µs | 983.8 µs | 2.311 ms |
| lambert_S (constant base) | -1, 1, 1, 1, -1, 1000 | 1.7 µs | 1.6 µs | 1.6 µs | 1.6 µs | 2.2 µs | 1.9 µs | 1.6 µs |
| lambert_S (finite section) | -1, 0.7, 1, 1, -1, 1000 | 143.1 µs | 267.3 µs | 505.5 µs | 610.6 µs | 2.363 ms | 7.731 ms | 28.650 ms |
| lambert_S (unit-circle base) | 0.001 | 5.209 ms | 5.992 ms | 8.185 ms | 10.322 ms | 22.403 ms | 61.617 ms | 175.111 ms |
| lambert_W0 | 0.7 | 26.9 µs | 49.4 µs | 57.9 µs | 98.7 µs | 233.2 µs | 791.7 µs | 1.814 ms |
| lambert_Wm1 | -0.2 | 23.2 µs | 43.4 µs | 68.9 µs | 104.7 µs | 351.4 µs | 1.098 ms | 2.162 ms |
| lambert_Wn | 1, 0.7 | 51.8 µs | 96.2 µs | 141.1 µs | 229.6 µs | 690.5 µs | 1.634 ms | 5.034 ms |
| lauricella_F | 0.5, 0.3, 2.5 | 718.6 µs | 1.535 ms | 3.237 ms | 3.422 ms | 11.347 ms | 33.287 ms | 167.349 ms |
| ldexp | 1.23456789, 3 | 68.5 ns | 53.8 ns | 65.5 ns | 60.4 ns | 98.2 ns | 90.1 ns | 127.8 ns |
| legendre_chi | 2, 0.7 | 133.5 µs | 298.6 µs | 522.4 µs | 657.8 µs | 3.297 ms | 9.910 ms | 64.455 ms |
| lerch_phi | 0.3, 2, 1.4 | 57.4 µs | 1.7 µs | 2.1 µs | 1.6 µs | 2.2 µs | 2.2 µs | 2.4 µs |
| lerch_phi (integer order) | 0.3125, -15, 0.375 | 27.6 µs | 23.5 µs | 25.4 µs | 22.7 µs | 27.8 µs | 30.7 µs | 36.2 µs |
| lerch_phi (negative order) | 0.3125, -15, 0.375 | 23.4 µs | 21.9 µs | 27.8 µs | 21.8 µs | 27.7 µs | 27.3 µs | 27.5 µs |
| lg | 2.345678 | 2.7 µs | 4.5 µs | 9.0 µs | 11.8 µs | 40.3 µs | 145.5 µs | 494.5 µs |
| lgamma | 2.345 | 33.2 µs | 75.4 µs | 150.7 µs | 201.9 µs | 803.8 µs | 3.877 ms | 24.137 ms |
| lgammainv | 1 | 99.0 µs | 201.2 µs | 460.9 µs | 615.1 µs | 1.812 ms | 13.728 ms | 70.665 ms |
| lgammainv_m1 | 1 | 109.6 µs | 218.1 µs | 500.4 µs | 629.1 µs | 2.025 ms | 14.344 ms | 73.693 ms |
| ln | 2.345678 | 2.6 µs | 3.7 µs | 9.6 µs | 11.4 µs | 38.0 µs | 128.2 µs | 448.0 µs |
| log | 2.345678 | 2.9 µs | 3.9 µs | 9.6 µs | 11.3 µs | 35.7 µs | 128.6 µs | 436.9 µs |
| log10 | 2.345678 | 5.1 µs | 5.1 µs | 6.3 µs | 11.6 µs | 34.3 µs | 130.3 µs | 590.0 µs |
| log1p | 0.7 | 3.1 µs | 7.0 µs | 10.9 µs | 13.6 µs | 41.5 µs | 135.8 µs | 387.8 µs |
| log2 | 2.345678 | 3.2 µs | 5.7 µs | 8.2 µs | 11.5 µs | 35.0 µs | 126.8 µs | 421.7 µs |
| logbeta | 2.3, 4.5 | 113.6 µs | 181.6 µs | 437.6 µs | 657.5 µs | 2.852 ms | 12.124 ms | 63.988 ms |
| logbeta_pdf | 0.5, 2.5, 3.5 | 95.7 µs | 168.0 µs | 374.8 µs | 532.9 µs | 2.445 ms | 11.245 ms | 66.403 ms |
| lommel_S | 0.5, 0.7, 1.2 | 23.2 µs | 56.2 µs | 134.7 µs | 381.5 µs | 1.853 ms | 7.825 ms | 37.599 ms |
| mul | 0.7, 0.7 | 71.9 ns | 106.0 ns | 190.8 ns | 244.7 ns | 725.8 ns | 1.7 µs | 3.9 µs |
| mul_long | 17, 3 | 343.1 ns | 269.2 ns | 364.9 ns | 307.7 ns | 379.0 ns | 334.3 ns | 276.1 ns |
| mul_pow10 | 1.23456789, 3 | 128.0 ns | 151.3 ns | 135.8 ns | 123.8 ns | 195.5 ns | 226.2 ns | 348.2 ns |
| neg | 0.7 | 17.5 ns | 17.8 ns | 17.6 ns | 23.0 ns | 26.0 ns | 36.6 ns | 85.8 ns |
| normal_cdf | 0.7 | 5.9 µs | 12.0 µs | 27.4 µs | 71.9 µs | 335.1 µs | 1.607 ms | 11.461 ms |
| normal_logpdf | 0.7 | 360.8 ns | 168.3 ns | 247.3 ns | 278.8 ns | 842.7 ns | 1.8 µs | 5.0 µs |
| normal_logpdfinv | -2 | 507.3 ns | 443.6 ns | 1.2 µs | 1.4 µs | 2.2 µs | 3.5 µs | 12.3 µs |
| normal_pdf | 0.7 | 15.3 µs | 5.8 µs | 10.2 µs | 17.4 µs | 51.3 µs | 113.5 µs | 460.1 µs |
| normal_pdfinv | 0.125 | 1.5 µs | 1.6 µs | 1.7 µs | 1.7 µs | 3.1 µs | 4.9 µs | 14.4 µs |
| polygamma | 3, 2.345 | 58.3 µs | 172.4 µs | 247.2 µs | 538.3 µs | 1.465 ms | 5.339 ms | 32.997 ms |
| polylog | 2, 0.7 | 70.7 µs | 61.8 µs | 109.1 µs | 180.4 µs | 611.3 µs | 2.551 ms | 17.368 ms |
| polylog1 | 0.7 | 3.3 µs | 8.7 µs | 8.9 µs | 14.0 µs | 43.5 µs | 165.8 µs | 443.5 µs |
| polylog1inv | 0.5 | 2.4 µs | 4.7 µs | 7.2 µs | 10.8 µs | 28.7 µs | 62.3 µs | 130.5 µs |
| pow | 1.23456789, 3.5 | 1.1 µs | 3.2 µs | 4.0 µs | 7.0 µs | 19.7 µs | 59.7 µs | 149.3 µs |
| pow10 | 3 | 55.4 ns | 56.2 ns | 63.0 ns | 65.1 ns | 72.8 ns | 61.5 ns | 69.0 ns |
| pow_int | 1.23456789, 3 | 160.5 ns | 294.7 ns | 570.0 ns | 841.6 ns | 2.0 µs | 4.9 µs | 18.7 µs |
| pow_integer | 1.23456789, 3 | 164.9 ns | 339.9 ns | 560.6 ns | 854.1 ns | 4.4 µs | 4.8 µs | 18.9 µs |
| productlog | 0.7 | 26.3 µs | 32.8 µs | 59.1 µs | 127.1 µs | 323.9 µs | 607.6 µs | 2.219 ms |
| qdigamma | 0.5, 2.3 | 280.2 µs | 528.6 µs | 983.8 µs | 1.174 ms | 4.249 ms | 15.404 ms | 99.307 ms |
| real_part | 0.7 | 19.7 ns | 18.1 ns | 21.9 ns | 20.1 ns | 29.8 ns | 37.5 ns | 98.5 ns |
| rect | 0.7 | 26.8 ns | 29.1 ns | 26.0 ns | 26.8 ns | 28.7 ns | 25.5 ns | 56.6 ns |
| root | 1.2345, 3 | 1.0 µs | 1.5 µs | 1.8 µs | 2.5 µs | 5.2 µs | 13.0 µs | 33.3 µs |
| round | 0.7 | 27.2 ns | 28.1 ns | 30.3 ns | 28.5 ns | 32.1 ns | 28.8 ns | 35.9 ns |
| roundn | 1.23456789, 3 | 348.6 ns | 470.6 ns | 450.4 ns | 561.5 ns | 676.9 ns | 880.4 ns | 1.8 µs |
| rounds | 1.23456789, 3 | 561.2 ns | 709.0 ns | 762.4 ns | 984.3 ns | 1.0 µs | 1.3 µs | 2.3 µs |
| sec | 0.7 | 2.8 µs | 5.7 µs | 7.7 µs | 12.9 µs | 45.5 µs | 133.4 µs | 516.7 µs |
| sech | 0.7 | 2.4 µs | 4.6 µs | 7.5 µs | 25.4 µs | 43.5 µs | 129.9 µs | 505.0 µs |
| sgn | 0.7 | 21.9 ns | 21.4 ns | 23.9 ns | 29.2 ns | 19.3 ns | 22.5 ns | 23.8 ns |
| sin | 0.567 | 3.7 µs | 5.4 µs | 10.6 µs | 13.2 µs | 46.3 µs | 156.6 µs | 518.9 µs |
| sinc | 0.7 | 4.9 µs | 6.9 µs | 11.6 µs | 21.1 µs | 59.1 µs | 184.0 µs | 672.3 µs |
| sincos | 0.7 | 2.6 µs | 4.4 µs | 8.4 µs | 17.3 µs | 69.3 µs | 167.9 µs | 597.3 µs |
| sinh | 0.7 | 2.2 µs | 4.8 µs | 9.7 µs | 19.3 µs | 51.0 µs | 154.3 µs | 726.8 µs |
| sinhcosh | 0.7 | 2.1 µs | 4.1 µs | 8.9 µs | 14.7 µs | 43.0 µs | 168.4 µs | 492.7 µs |
| sqr | 0.7 | 64.8 ns | 100.8 ns | 184.3 ns | 259.9 ns | 614.3 ns | 1.8 µs | 4.2 µs |
| sqrt | 1.23456789 | 195.7 ns | 432.9 ns | 695.9 ns | 768.0 ns | 3.4 µs | 3.7 µs | 12.0 µs |
| step | 0.7 | 20.2 ns | 18.2 ns | 23.1 ns | 25.7 ns | 26.7 ns | 26.4 ns | 18.9 ns |
| struve_H | 2, 0.7 | 12.5 µs | 24.2 µs | 45.5 µs | 96.3 µs | 385.7 µs | 1.433 ms | 6.430 ms |
| struve_L | 2, 0.7 | 17.0 µs | 25.4 µs | 54.3 µs | 118.5 µs | 444.1 µs | 1.601 ms | 6.474 ms |
| sub | 0.7, 0.7 | 32.3 ns | 24.5 ns | 31.4 ns | 28.7 ns | 40.6 ns | 37.5 ns | 51.2 ns |
| submul | 0.7, 0.7, 0.7 | 146.4 ns | 269.2 ns | 365.0 ns | 411.5 ns | 1.0 µs | 1.8 µs | 5.1 µs |
| tan | 0.7 | 3.1 µs | 6.6 µs | 11.1 µs | 16.5 µs | 61.9 µs | 151.7 µs | 653.4 µs |
| tanh | 0.7 | 2.9 µs | 6.8 µs | 11.5 µs | 14.6 µs | 58.7 µs | 173.5 µs | 564.9 µs |
| tetragamma | 2.345 | 37.6 µs | 175.1 µs | 210.1 µs | 338.0 µs | 1.193 ms | 4.968 ms | 22.936 ms |
| tetragammainv | -1 | 276.0 µs | 694.5 µs | 1.248 ms | 2.083 ms | 5.583 ms | 17.620 ms | 78.072 ms |
| tri | 0.7 | 129.7 ns | 124.8 ns | 122.3 ns | 170.8 ns | 166.7 ns | 219.0 ns | 330.8 ns |
| trigamma | 2.345 | 36.6 µs | 108.2 µs | 170.7 µs | 375.2 µs | 903.0 µs | 4.028 ms | 19.911 ms |
| trigammainv | 1 | 422.7 µs | 872.6 µs | 1.320 ms | 2.163 ms | 5.836 ms | 21.824 ms | 94.601 ms |
| vercos | 0.7 | 1.8 µs | 5.3 µs | 7.9 µs | 14.3 µs | 53.3 µs | 150.0 µs | 488.1 µs |
| versin | 0.7 | 1.8 µs | 3.6 µs | 6.7 µs | 17.2 µs | 42.8 µs | 156.4 µs | 570.9 µs |
| zatahp | 2.3, 1.4 | 76.3 µs | 156.4 µs | 274.9 µs | 512.6 µs | 1.173 ms | 8.650 ms | 29.377 ms |
| zatahp (integer order) | -4, 0.75 | 57.9 µs | 115.1 µs | 180.1 µs | 367.1 µs | 683.0 µs | 3.142 ms | 15.970 ms |
| zeta | 2.345 | 94.8 µs | 101.4 µs | 159.0 µs | 235.1 µs | 581.2 µs | 1.743 ms | 6.282 ms |
| zeta_pair | 2.345 | 172.8 µs | 199.1 µs | 279.2 µs | 568.2 µs | 1.270 ms | 4.385 ms | 11.333 ms |
| zetah | 2.3, 1.4 | 45.3 µs | 110.6 µs | 153.1 µs | 224.2 µs | 665.4 µs | 3.648 ms | 13.388 ms |
| zetainv | 2 | 1.492 ms | 2.085 ms | 2.646 ms | 4.662 ms | 10.291 ms | 14.090 ms | 35.829 ms |
| zetainvn | 0, 1 | 1.440 ms | 1.533 ms | 3.220 ms | 3.376 ms | 7.678 ms | 21.641 ms | 53.912 ms |
| zetap | 2.345 | 180.2 µs | 164.9 µs | 379.8 µs | 426.4 µs | 1.155 ms | 3.077 ms | 10.892 ms |
| zetapinv | -1 | 7.724 ms | 9.588 ms | 10.980 ms | 12.700 ms | 22.348 ms | 37.843 ms | 130.847 ms |

### Floating point complex

| Operation | Inputs | 256 bits | 512 bits | 768 bits | 1024 bits | 2048 bits | 4096 bits | 8192 bits |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| E1 | 2.345678+0.125i | 40.5 µs | 96.4 µs | 153.2 µs | 269.5 µs | 1.321 ms | 5.189 ms | 27.000 ms |
| Ei | 2.345678+0.125i | 47.3 µs | 100.5 µs | 171.2 µs | 346.6 µs | 1.239 ms | 4.797 ms | 33.014 ms |
| Li | 2.345+0.125i | 57.7 µs | 123.9 µs | 210.3 µs | 448.1 µs | 1.863 ms | 7.495 ms | 39.755 ms |
| abs | 0.7+0.125i | 362.7 ns | 641.5 ns | 769.5 ns | 1.2 µs | 2.6 µs | 5.3 µs | 16.6 µs |
| acos | 0.7+0.125i | 12.8 µs | 25.5 µs | 32.2 µs | 61.9 µs | 158.1 µs | 402.1 µs | 1.696 ms |
| acosec | 2.345+0.125i | 37.0 µs | 69.1 µs | 84.4 µs | 123.9 µs | 323.9 µs | 977.2 µs | 3.710 ms |
| acosech | 0.7+0.125i | 14.4 µs | 24.7 µs | 27.9 µs | 57.2 µs | 146.7 µs | 458.3 µs | 2.280 ms |
| acosh | 2.345+0.125i | 12.4 µs | 22.4 µs | 29.0 µs | 54.1 µs | 141.4 µs | 470.6 µs | 1.477 ms |
| acot | 0.7+0.125i | 10.9 µs | 20.3 µs | 26.9 µs | 83.5 µs | 188.3 µs | 479.9 µs | 1.844 ms |
| acoth | 2.345+0.125i | 27.4 µs | 44.2 µs | 67.6 µs | 115.4 µs | 321.2 µs | 953.4 µs | 3.124 ms |
| add | 0.7+0.125i, 0.7+0.125i | 126.0 ns | 149.3 ns | 135.2 ns | 130.9 ns | 145.0 ns | 226.3 ns | 235.2 ns |
| add_long | 17+0.125i, 3 | 447.3 ns | 335.8 ns | 416.4 ns | 410.6 ns | 432.3 ns | 412.7 ns | 393.5 ns |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 517.0 ns | 571.3 ns | 675.6 ns | 912.5 ns | 1.6 µs | 3.4 µs | 33.6 µs |
| appell_F1 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 0.2+0.125i, 0.3+0.125i</span> | 3.638 ms | 7.970 ms | 13.981 ms | 9.903 ms | 13.437 ms | 21.158 ms | 62.154 ms |
| appell_F2 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 0.8+0.125i, 2.5+<br/>0.125i, 2.6+0.125i, 0.125+0.125i, 0.0625</span> | 5.032 ms | 10.185 ms | 18.446 ms | 14.646 ms | 20.849 ms | 34.296 ms | 96.064 ms |
| appell_F3 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.6+0.125i, 0.7+0.125i, 0.8+<br/>0.125i, 2.5+0.125i, 0.2+0.125i, 0.3</span> | 5.156 ms | 11.799 ms | 17.982 ms | 13.977 ms | 19.508 ms | 39.494 ms | 142.522 ms |
| appell_F4 | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.7+0.125i, 2.5+0.125i, 2.6+<br/>0.125i, 0.025+0.125i, 0.04</span> | 5.001 ms | 11.190 ms | 22.469 ms | 11.916 ms | 16.295 ms | 40.690 ms | 118.685 ms |
| arccovercos | 0.5+0.125i | 9.9 µs | 19.1 µs | 25.5 µs | 50.3 µs | 151.9 µs | 487.9 µs | 1.404 ms |
| arccoversin | 0.5+0.125i | 9.7 µs | 26.4 µs | 25.3 µs | 43.5 µs | 129.2 µs | 497.0 µs | 5.224 ms |
| archacovercos | 0.5+0.125i | 27.7 µs | 46.0 µs | 67.0 µs | 100.1 µs | 225.7 µs | 645.7 µs | 5.248 ms |
| archacoversin | 0.5+0.125i | 32.6 µs | 37.7 µs | 63.7 µs | 99.6 µs | 244.1 µs | 645.5 µs | 12.249 ms |
| archavercos | 0.5+0.125i | 39.4 µs | 45.6 µs | 100.9 µs | 84.8 µs | 206.8 µs | 671.3 µs | 5.703 ms |
| archaversin | 0.5+0.125i | 37.7 µs | 56.5 µs | 87.8 µs | 131.7 µs | 220.6 µs | 562.8 µs | 2.311 ms |
| arcvercos | 0.5+0.125i | 12.9 µs | 21.7 µs | 31.1 µs | 43.8 µs | 132.8 µs | 380.6 µs | 1.558 ms |
| arcversin | 0.5+0.125i | 12.9 µs | 22.6 µs | 24.0 µs | 40.0 µs | 146.8 µs | 404.0 µs | 1.685 ms |
| arg | 0.7+0.125i | 4.4 µs | 9.3 µs | 12.5 µs | 24.9 µs | 80.5 µs | 225.1 µs | 1.067 ms |
| asec | 2.345+0.125i | 32.3 µs | 52.6 µs | 71.4 µs | 133.3 µs | 287.8 µs | 1.037 ms | 3.615 ms |
| asech | 0.7+0.125i | 12.4 µs | 20.0 µs | 30.8 µs | 47.6 µs | 117.5 µs | 395.0 µs | 1.408 ms |
| asin | 0.7+0.125i | 11.1 µs | 21.3 µs | 31.2 µs | 56.3 µs | 129.2 µs | 400.9 µs | 1.859 ms |
| asinh | 0.7+0.125i | 15.9 µs | 23.6 µs | 43.8 µs | 78.1 µs | 158.0 µs | 777.2 µs | 1.357 ms |
| atan | 0.7+0.125i | 12.9 µs | 18.7 µs | 35.7 µs | 48.6 µs | 134.4 µs | 505.7 µs | 1.419 ms |
| atan2 | 0.5+0.125i, -0.75+0.125i | 40.1 µs | 58.6 µs | 82.9 µs | 117.5 µs | 328.1 µs | 909.7 µs | 3.483 ms |
| atanh | 0.7+0.125i | 10.7 µs | 16.6 µs | 31.4 µs | 39.7 µs | 130.8 µs | 436.4 µs | 1.416 ms |
| bessel_I | 2, 0.7+0.125i | 83.6 µs | 113.5 µs | 215.5 µs | 284.2 µs | 1.017 ms | 4.241 ms | 95.318 ms |
| bessel_J | 2, 0.7+0.125i | 237.6 µs | 109.8 µs | 198.3 µs | 296.8 µs | 961.7 µs | 4.403 ms | 129.023 ms |
| bessel_K | 2, 0.7+0.125i | 207.3 µs | 421.7 µs | 543.9 µs | 1.043 ms | 3.228 ms | 18.674 ms | 68.072 ms |
| bessel_Y | 2, 0.7+0.125i | 184.5 µs | 450.9 µs | 512.9 µs | 1.308 ms | 3.573 ms | 15.105 ms | 58.312 ms |
| beta | 2.3+0.125i, 4.5+0.125i | 403.1 µs | 867.8 µs | 1.202 ms | 1.756 ms | 7.492 ms | 21.524 ms | 118.845 ms |
| beta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 490.7 µs | 1.751 ms | 1.299 ms | 2.016 ms | 6.237 ms | 22.024 ms | 107.841 ms |
| binomial | 5+0.125i, 2+0.125i | 60.4 µs | 90.8 µs | 71.6 µs | 70.9 µs | 112.4 µs | 161.5 µs | 320.4 µs |
| ceil | 0.7+0.125i | 65.4 ns | 62.6 ns | 73.6 ns | 64.7 ns | 71.8 ns | 64.4 ns | 67.2 ns |
| chebyshev_Tn | 2, 0.7+0.125i | 2.5 µs | 2.6 µs | 2.4 µs | 3.5 µs | 4.0 µs | 8.5 µs | 13.8 µs |
| chebyshev_Un | 2, 0.7+0.125i | 2.3 µs | 3.0 µs | 3.1 µs | 3.0 µs | 5.9 µs | 8.5 µs | 13.6 µs |
| circ | 0.7 | 111.4 ns | 159.8 ns | 168.8 ns | 119.2 ns | 138.7 ns | 159.1 ns | 156.1 ns |
| clausen | 3, 0.7+0.125i | 78.0 µs | 226.3 µs | 378.4 µs | 700.1 µs | 2.256 ms | 10.527 ms | 63.494 ms |
| clausen2 | 0.7+0.125i | 57.9 µs | 163.1 µs | 257.1 µs | 480.7 µs | 1.969 ms | 7.864 ms | 39.862 ms |
| clausen2inv | 0.5+0.125i | 392.7 µs | 2.527 ms | 1.064 ms | 1.417 ms | 4.552 ms | 18.017 ms | 79.060 ms |
| conj | 0.7+0.125i | 71.3 ns | 271.3 ns | 64.3 ns | 112.9 ns | 86.5 ns | 103.7 ns | 147.8 ns |
| cos | 0.7+0.125i | 7.9 µs | 10.1 µs | 16.6 µs | 29.1 µs | 76.2 µs | 256.3 µs | 731.4 µs |
| cosec | 0.7+0.125i | 8.7 µs | 13.0 µs | 19.8 µs | 26.1 µs | 82.4 µs | 342.7 µs | 765.3 µs |
| cosech | 0.7+0.125i | 6.1 µs | 13.0 µs | 17.4 µs | 26.8 µs | 86.7 µs | 330.1 µs | 682.6 µs |
| cosh | 0.7+0.125i | 6.0 µs | 12.0 µs | 15.9 µs | 24.1 µs | 76.1 µs | 279.3 µs | 663.6 µs |
| cot | 0.7+0.125i | 7.8 µs | 12.9 µs | 20.8 µs | 29.4 µs | 90.2 µs | 238.2 µs | 779.2 µs |
| coth | 0.7+0.125i | 8.5 µs | 14.0 µs | 21.8 µs | 31.7 µs | 81.5 µs | 242.2 µs | 705.9 µs |
| covercos | 0.7+0.125i | 6.4 µs | 10.6 µs | 17.8 µs | 25.2 µs | 79.6 µs | 176.1 µs | 661.9 µs |
| coversin | 0.7+0.125i | 6.6 µs | 9.6 µs | 19.2 µs | 21.3 µs | 71.0 µs | 655.3 µs | 670.6 µs |
| cubrt | 0.7+0.125i | 37.6 µs | 56.8 µs | 115.7 µs | 162.3 µs | 530.9 µs | 1.247 ms | 4.752 ms |
| digamma | 2.345+0.125i | 143.6 µs | 333.4 µs | 748.3 µs | 587.1 µs | 1.739 ms | 6.410 ms | 32.484 ms |
| digammainv | 1+0.125i | 6.198 ms | 8.929 ms | 10.649 ms | 10.423 ms | 17.274 ms | 48.235 ms | 191.624 ms |
| dilog | 0.7+0.125i | 62.9 µs | 127.7 µs | 235.4 µs | 322.4 µs | 1.133 ms | 5.235 ms | 32.580 ms |
| diloginv | 0.5+0.125i | 2.956 ms | 3.094 ms | 3.518 ms | 4.313 ms | 8.976 ms | 33.347 ms | 211.457 ms |
| div | 0.7+0.125i, 0.7+0.125i | 712.8 ns | 1.0 µs | 1.6 µs | 1.2 µs | 5.1 µs | 13.0 µs | 52.2 µs |
| erf | 0.7+0.125i | 40.8 µs | 96.4 µs | 211.2 µs | 304.7 µs | 1.471 ms | 5.727 ms | 37.487 ms |
| erfc | 0.7+0.125i | 40.5 µs | 99.7 µs | 235.4 µs | 370.2 µs | 1.256 ms | 6.991 ms | 22.940 ms |
| erfcinv | 0.5+0.125i | 172.1 µs | 453.9 µs | 671.7 µs | 925.7 µs | 3.250 ms | 15.194 ms | 54.674 ms |
| erfinv | 0.5+0.125i | 171.3 µs | 420.1 µs | 711.0 µs | 901.5 µs | 2.967 ms | 14.712 ms | 61.787 ms |
| exp | 1.23456789+0.125i | 6.9 µs | 12.7 µs | 19.1 µs | 28.9 µs | 63.7 µs | 200.6 µs | 682.0 µs |
| exp10 | 0.7+0.125i | 30.1 µs | 37.6 µs | 50.2 µs | 79.8 µs | 268.3 µs | 794.1 µs | 1.901 ms |
| exp2 | 0.7+0.125i | 25.2 µs | 25.5 µs | 55.7 µs | 82.9 µs | 247.5 µs | 858.8 µs | 2.053 ms |
| expm1 | 0.7+0.125i | 8.9 µs | 15.0 µs | 26.0 µs | 93.2 µs | 84.8 µs | 201.0 µs | 739.6 µs |
| factorialinv | 2+0.125i | 2.712 ms | 2.846 ms | 3.983 ms | 6.311 ms | 20.050 ms | 69.628 ms | 360.643 ms |
| floor | 0.7+0.125i | 90.1 ns | 69.7 ns | 64.8 ns | 73.3 ns | 83.8 ns | 64.4 ns | 63.0 ns |
| gamma | 2.345+0.125i | 159.2 µs | 295.2 µs | 436.6 µs | 801.0 µs | 2.433 ms | 9.036 ms | 47.184 ms |
| gammainc_P | 2.3+0.125i, 1.4+0.125i | 368.2 µs | 664.0 µs | 1.168 ms | 1.687 ms | 9.345 ms | 27.690 ms | 131.038 ms |
| gammainc_Q | 2.3+0.125i, 1.4+0.125i | 384.7 µs | 915.0 µs | 1.424 ms | 1.774 ms | 7.087 ms | 27.358 ms | 139.533 ms |
| gammainc_lower | 2.3+0.125i, 1.4+0.125i | 161.0 µs | 382.5 µs | 597.7 µs | 1.180 ms | 4.066 ms | 33.033 ms | 172.099 ms |
| gammainc_upper | 2.3+0.125i, 1.4+0.125i | 384.4 µs | 810.0 µs | 1.336 ms | 1.920 ms | 6.744 ms | 26.463 ms | 141.626 ms |
| gammainv | 9.5+0.125i | 2.107 ms | 3.059 ms | 4.820 ms | 6.085 ms | 18.889 ms | 67.844 ms | 368.458 ms |
| gammainv_m1 | 2+0.125i | 2.252 ms | 2.855 ms | 4.352 ms | 7.052 ms | 22.746 ms | 69.961 ms | 368.955 ms |
| hacovercos | 0.7+0.125i | 6.4 µs | 10.5 µs | 18.6 µs | 23.9 µs | 71.3 µs | 448.8 µs | 659.0 µs |
| hacoversin | 0.7+0.125i | 6.2 µs | 13.0 µs | 16.8 µs | 21.7 µs | 76.3 µs | 287.3 µs | 722.7 µs |
| harmonic_poly | 2, 0.7+0.125i | 7.3 µs | 6.6 µs | 9.5 µs | 11.8 µs | 8.7 µs | 20.7 µs | 32.9 µs |
| havercos | 0.7+0.125i | 6.6 µs | 9.4 µs | 15.3 µs | 26.3 µs | 85.1 µs | 202.3 µs | 706.6 µs |
| haversin | 0.7+0.125i | 6.8 µs | 11.7 µs | 16.4 µs | 25.0 µs | 90.0 µs | 212.9 µs | 715.9 µs |
| hermite_Hn | 2, 0.7+0.125i | 2.2 µs | 2.7 µs | 3.0 µs | 2.7 µs | 4.7 µs | 7.2 µs | 15.7 µs |
| hypergeometric_pFq | 0.7+0.125i, 2.5+0.125i, 0.3+0.125i | 54.3 µs | 113.4 µs | 158.6 µs | 273.2 µs | 1.045 ms | 3.907 ms | 119.559 ms |
| hypot | 0.7+0.125i, 1.2+0.125i | 1.3 µs | 1.8 µs | 1.8 µs | 2.1 µs | 3.6 µs | 8.2 µs | 21.1 µs |
| imag_part | 0.7+0.125i | 70.1 ns | 93.6 ns | 77.5 ns | 74.4 ns | 70.8 ns | 66.3 ns | 76.3 ns |
| inv | 0.7+0.125i | 973.1 ns | 1.5 µs | 1.4 µs | 1.8 µs | 3.9 µs | 10.0 µs | 31.9 µs |
| invE1 | 0.25+0.125i | 353.5 µs | 586.2 µs | 725.5 µs | 1.080 ms | 3.253 ms | 13.967 ms | 66.098 ms |
| invEi | 1+0.125i | 307.0 µs | 530.5 µs | 780.0 µs | 981.3 µs | 3.014 ms | 14.681 ms | 62.912 ms |
| invLi | 1+0.125i | 376.8 µs | 553.2 µs | 755.9 µs | 1.119 ms | 3.716 ms | 15.935 ms | 65.633 ms |
| invsinc | 0.5+0.125i | 1.774 ms | 2.647 ms | 3.688 ms | 5.856 ms | 15.838 ms | 56.472 ms | 215.745 ms |
| invzetah_a | 1+0.125i, 2 | 11.686 ms | 16.789 ms | 18.780 ms | 22.632 ms | 38.153 ms | 110.399 ms | 499.216 ms |
| invzetah_s | 1+0.125i, 1.5 | 12.120 ms | 11.906 ms | 12.642 ms | 15.896 ms | 32.663 ms | 65.736 ms | 167.275 ms |
| lambert_S | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">0.5+0.125i, 0.25+0.125i, 1.25+0.125i, 1,<br/> -1, inf</span> | 252.1 µs | 341.1 µs | 503.0 µs | 760.0 µs | 2.546 ms | 8.441 ms | 31.173 ms |
| lambert_S (constant base) | -1+0.125i, 1, 1+0.125i, 1, -1, 1000 | 11.0 µs | 10.7 µs | 12.1 µs | 10.5 µs | 12.0 µs | 10.2 µs | 15.3 µs |
| lambert_S (finite section) | <span style="display:inline-block;width:40ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-1+0.125i, 0.7+0.125i, 1+0.125i, 1, -1, <br/>1000</span> | 436.8 µs | 1.243 ms | 1.654 ms | 2.663 ms | 9.955 ms | 31.071 ms | 144.383 ms |
| lambert_S (unit-circle base) | 0.001 | 5.368 ms | 7.796 ms | 8.104 ms | 13.233 ms | 25.911 ms | 68.266 ms | 182.100 ms |
| lambert_W0 | 0.7+0.125i | 45.5 µs | 96.4 µs | 118.0 µs | 199.9 µs | 483.6 µs | 1.404 ms | 4.108 ms |
| lambert_Wm1 | -0.2+0.125i | 43.1 µs | 105.0 µs | 145.9 µs | 205.0 µs | 550.7 µs | 1.564 ms | 3.918 ms |
| lambert_Wn | 1, 0.7+0.125i | 49.1 µs | 112.2 µs | 130.4 µs | 243.6 µs | 522.1 µs | 1.590 ms | 5.282 ms |
| lauricella_F | 0.5+0.125i, 0.3+0.125i, 2.5+0.125i | 2.503 ms | 5.685 ms | 9.907 ms | 11.572 ms | 34.098 ms | 140.903 ms | 559.284 ms |
| ldexp | 1.23456789+0.125i, 3 | 566.0 ns | 635.8 ns | 666.0 ns | 730.7 ns | 654.3 ns | 850.0 ns | 950.1 ns |
| legendre_chi | 2, 0.7+0.125i | 353.1 µs | 587.9 µs | 1.057 ms | 1.679 ms | 5.214 ms | 26.976 ms | 242.022 ms |
| lerch_phi | 0.3+0.125i, 2+0.125i, 1.4+0.125i | 168.4 µs | 2.1 µs | 2.4 µs | 2.4 µs | 2.2 µs | 2.9 µs | 4.7 µs |
| lerch_phi (integer order) | 0.3125+0.125i, -15, 0.375+0.125i | 50.3 µs | 44.2 µs | 53.2 µs | 49.8 µs | 48.3 µs | 54.5 µs | 50.6 µs |
| lerch_phi (negative order) | 0.3125+0.125i, -15+0.125i, 0.375+0.125i | 225.4 µs | 2.1 µs | 2.2 µs | 2.3 µs | 2.3 µs | 2.8 µs | 5.6 µs |
| lg | 2.345678+0.125i | 11.7 µs | 18.1 µs | 29.7 µs | 42.4 µs | 123.1 µs | 500.9 µs | 1.914 ms |
| lgamma | 2.345+0.125i | 145.2 µs | 245.2 µs | 439.4 µs | 626.4 µs | 2.788 ms | 11.474 ms | 49.483 ms |
| lgammainv | 1+0.125i | 2.087 ms | 3.364 ms | 5.175 ms | 6.290 ms | 22.676 ms | 73.937 ms | 367.196 ms |
| lgammainv_m1 | 1+0.125i | 2.508 ms | 3.008 ms | 4.521 ms | 6.092 ms | 24.459 ms | 73.342 ms | 366.927 ms |
| ln | 2.345678+0.125i | 10.5 µs | 15.2 µs | 28.7 µs | 54.2 µs | 154.1 µs | 501.9 µs | 1.597 ms |
| log | 2.345678+0.125i | 10.2 µs | 15.8 µs | 54.6 µs | 62.7 µs | 223.5 µs | 441.4 µs | 1.523 ms |
| log10 | 2.345678+0.125i | 9.4 µs | 17.2 µs | 34.1 µs | 53.1 µs | 162.4 µs | 445.9 µs | 1.504 ms |
| log1p | 0.7+0.125i | 11.5 µs | 19.3 µs | 33.7 µs | 71.7 µs | 121.5 µs | 674.4 µs | 1.484 ms |
| log2 | 2.345678+0.125i | 10.1 µs | 16.5 µs | 25.2 µs | 107.7 µs | 121.1 µs | 516.6 µs | 1.471 ms |
| logbeta | 2.3+0.125i, 4.5+0.125i | 419.4 µs | 759.9 µs | 1.280 ms | 3.000 ms † | 6.167 ms | 26.321 ms | 118.964 ms |
| logbeta_pdf | 0.5+0.125i, 2.5+0.125i, 3.5+0.125i | 549.0 µs | 1.630 ms | 1.273 ms | 2.562 ms | 5.244 ms | 33.781 ms | 85.230 ms |
| lommel_S | 0.5+0.125i, 0.7+0.125i, 1.2+0.125i | 252.6 µs | 541.9 µs | 1.092 ms | 2.129 ms | 6.909 ms | 29.561 ms | 362.168 ms |
| mul | 0.7+0.125i, 0.7+0.125i | 402.9 ns | 413.6 ns | 590.8 ns | 728.5 ns | 1.9 µs | 2.9 µs | 12.2 µs |
| mul_long | 17+0.125i, 3 | 488.7 ns | 546.8 ns | 590.1 ns | 542.3 ns | 749.3 ns | 492.4 ns | 596.4 ns |
| mul_pow10 | 1.23456789+0.125i, 3 | 269.0 ns | 351.8 ns | 326.7 ns | 386.2 ns | 456.1 ns | 435.6 ns | 605.1 ns |
| neg | 0.7+0.125i | 57.7 ns | 63.9 ns | 70.1 ns | 241.1 ns | 69.2 ns | 115.9 ns | 139.2 ns |
| normal_cdf | 0.7+0.125i | 44.2 µs | 88.6 µs | 234.7 µs | 457.4 µs | 1.156 ms | 6.048 ms | 27.176 ms |
| normal_logpdf | 0.7+0.125i | 956.1 ns | 1.3 µs | 1.3 µs | 5.9 µs | 3.7 µs | 3.8 µs | 13.1 µs |
| normal_logpdfinv | -2+0.125i | 2.0 µs | 2.8 µs | 2.8 µs | 4.1 µs | 8.6 µs | 15.8 µs | 51.2 µs |
| normal_pdf | 0.7+0.125i | 9.4 µs | 11.3 µs | 22.6 µs | 37.8 µs | 124.6 µs | 277.4 µs | 2.152 ms |
| normal_pdfinv | 0.125+0.125i | 3.5 µs | 3.3 µs | 4.9 µs | 7.2 µs | 12.1 µs | 21.0 µs | 70.0 µs |
| polygamma | 3, 2.345+0.125i | 207.4 µs | 412.2 µs | 928.6 µs | 956.3 µs | 3.571 ms | 12.399 ms | 62.555 ms |
| polylog | 2, 0.7+0.125i | 66.0 µs | 115.0 µs | 201.8 µs | 296.6 µs | 1.538 ms | 5.206 ms | 22.124 ms |
| polylog1 | 0.7+0.125i | 13.7 µs | 16.8 µs | 30.8 µs | 41.4 µs | 172.8 µs | 405.9 µs | 1.441 ms |
| polylog1inv | 0.5+0.125i | 8.1 µs | 11.7 µs | 16.9 µs | 20.0 µs | 28.9 µs | 62.1 µs | 238.8 µs |
| pow | 1.23456789+0.125i, 3.5+0.125i | 26.2 µs | 43.4 µs | 64.3 µs | 85.5 µs | 212.2 µs | 1.272 ms | 4.237 ms |
| pow10 | 3 | 104.0 ns | 86.7 ns | 89.0 ns | 110.1 ns | 73.0 ns | 90.2 ns | 97.5 ns |
| pow_int | 1.23456789+0.125i, 3 | 1.1 µs | 1.6 µs | 1.7 µs | 2.5 µs | 13.8 µs | 11.8 µs | 42.4 µs |
| pow_integer | 1.23456789+0.125i, 3 | 1.1 µs | 1.5 µs | 2.0 µs | 2.4 µs | 5.9 µs | 13.2 µs | 43.3 µs |
| productlog | 0.7+0.125i | 43.8 µs | 98.6 µs | 124.7 µs | 207.1 µs | 966.1 µs | 1.488 ms | 3.658 ms |
| qdigamma | 0.5+0.125i, 2.3+0.125i | 2.209 ms | 4.307 ms | 8.753 ms | 12.458 ms | 35.256 ms | 106.726 ms | 535.550 ms |
| real_part | 0.7+0.125i | 73.9 ns | 75.0 ns | 65.3 ns | 85.9 ns | 113.5 ns | 102.3 ns | 156.4 ns |
| rect | 0.7 | 116.1 ns | 131.1 ns | 132.3 ns | 143.8 ns | 136.0 ns | 127.2 ns | 160.8 ns |
| root | 1.2345+0.125i, 3 | 54.5 µs | 66.6 µs | 131.6 µs | 178.6 µs | 572.5 µs | 1.557 ms | 4.612 ms |
| round | 0.7+0.125i | 81.0 ns | 76.0 ns | 72.4 ns | 65.3 ns | 82.5 ns | 67.4 ns | 73.1 ns |
| roundn | 1.23456789+0.125i, 3 | 538.5 ns | 617.3 ns | 612.4 ns | 612.9 ns | 819.6 ns | 1.2 µs | 2.5 µs |
| rounds | 1.23456789+0.125i, 3 | 1.3 µs | 1.6 µs | 1.6 µs | 1.2 µs | 1.4 µs | 2.0 µs | 3.6 µs |
| sec | 0.7+0.125i | 7.0 µs | 11.3 µs | 23.9 µs | 26.5 µs | 206.1 µs | 259.7 µs | 665.7 µs |
| sech | 0.7+0.125i | 6.6 µs | 13.5 µs | 22.2 µs | 32.3 µs | 85.8 µs | 275.1 µs | 848.4 µs |
| sgn | 0.7 | 79.7 ns | 95.9 ns | 83.4 ns | 64.3 ns | 107.4 ns | 92.9 ns | 115.7 ns |
| sin | 0.567+0.125i | 5.6 µs | 12.1 µs | 25.9 µs | 27.4 µs | 155.4 µs | 238.4 µs | 637.6 µs |
| sinc | 0.7+0.125i | 9.8 µs | 18.9 µs | 27.6 µs | 41.9 µs | 116.7 µs | 446.2 µs | 2.895 ms |
| sincos | 0.7+0.125i | 5.9 µs | 12.1 µs | 21.9 µs | 25.5 µs | 71.8 µs | 236.1 µs | 627.0 µs |
| sinh | 0.7+0.125i | 6.2 µs | 11.7 µs | 17.4 µs | 23.8 µs | 70.7 µs | 206.8 µs | 748.9 µs |
| sinhcosh | 0.7+0.125i | 6.1 µs | 12.1 µs | 19.0 µs | 28.9 µs | 72.6 µs | 245.9 µs | 775.2 µs |
| sqr | 0.7+0.125i | 369.8 ns | 414.8 ns | 531.7 ns | 509.2 ns | 928.6 ns | 2.5 µs | 7.3 µs |
| sqrt | 1.23456789+0.125i | 1.3 µs | 2.2 µs | 2.3 µs | 2.5 µs | 5.5 µs | 14.5 µs | 41.0 µs |
| step | 0.7 | 113.2 ns | 124.8 ns | 120.6 ns | 116.9 ns | 113.6 ns | 162.4 ns | 120.8 ns |
| struve_H | 2, 0.7+0.125i | 81.2 µs | 164.6 µs | 268.4 µs | 352.7 µs | 1.084 ms | 4.843 ms | 112.467 ms |
| struve_L | 2, 0.7+0.125i | 104.5 µs | 173.1 µs | 237.8 µs | 384.5 µs | 1.264 ms | 3.874 ms | 121.996 ms |
| sub | 0.7+0.125i, 0.7+0.125i | 96.6 ns | 114.6 ns | 113.9 ns | 106.1 ns | 107.1 ns | 104.5 ns | 128.5 ns |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 545.1 ns | 531.1 ns | 669.4 ns | 914.4 ns | 2.0 µs | 3.2 µs | 11.6 µs |
| tan | 0.7+0.125i | 7.9 µs | 12.5 µs | 17.6 µs | 32.8 µs | 89.0 µs | 270.7 µs | 683.7 µs |
| tanh | 0.7+0.125i | 11.4 µs | 12.4 µs | 18.5 µs | 30.8 µs | 136.3 µs | 284.4 µs | 746.3 µs |
| tetragamma | 2.345+0.125i | 193.5 µs | 451.3 µs | 907.9 µs | 1.097 ms | 2.922 ms | 9.618 ms | 48.560 ms |
| tetragammainv | -1+0.125i | 8.545 ms | 8.635 ms | 11.290 ms | 15.672 ms | 28.996 ms | 63.020 ms | 261.871 ms |
| tri | 0.7 | 246.3 ns | 232.6 ns | 219.2 ns | 304.7 ns | 253.5 ns | 363.3 ns | 501.6 ns |
| trigamma | 2.345+0.125i | 172.9 µs | 403.2 µs | 873.1 µs | 856.3 µs | 2.482 ms | 8.668 ms | 43.269 ms |
| trigammainv | 1+0.125i | 7.907 ms | 9.291 ms | 10.532 ms | 13.465 ms | 19.899 ms | 55.994 ms | 198.327 ms |
| vercos | 0.7+0.125i | 6.8 µs | 14.5 µs | 17.4 µs | 27.9 µs | 70.6 µs | 176.9 µs | 643.1 µs |
| versin | 0.7+0.125i | 6.3 µs | 19.9 µs | 16.9 µs | 29.0 µs | 77.0 µs | 185.8 µs | 716.9 µs |
| zatahp | 2.3+0.125i, 1.4+0.125i | 514.1 µs | 723.3 µs | 818.1 µs | 1.575 ms | 5.170 ms | 18.961 ms | 98.206 ms |
| zatahp (integer order) | -4, 0.75+0.125i | 270.7 µs | 336.8 µs | 559.7 µs | 964.2 µs | 2.435 ms | 10.942 ms | 49.868 ms |
| zeta | 2.345+0.125i | 205.3 µs | 184.3 µs | 339.9 µs | 526.9 µs | 1.234 ms | 4.838 ms | 11.955 ms |
| zeta_pair | 2.345+0.125i | 442.0 µs | 329.7 µs | 558.7 µs | 1.350 ms † | 2.684 ms | 8.516 ms | 21.671 ms |
| zetah | 2.3+0.125i, 1.4+0.125i | 212.6 µs | 320.8 µs | 456.1 µs | 866.4 µs | 2.995 ms | 10.975 ms | 46.687 ms |
| zetainv | 2+0.125i | 13.515 ms | 13.547 ms | 17.256 ms | 17.398 ms | 25.118 ms | 37.828 ms | 88.104 ms |
| zetainvn | 0, 1 | 1.531 ms | 1.481 ms | 3.566 ms | 3.305 ms | 8.921 ms | 20.575 ms | 57.649 ms |
| zetap | 2.345+0.125i | 391.3 µs | 434.0 µs | 559.5 µs | 945.5 µs | 3.326 ms | 8.959 ms | 21.351 ms |
| zetapinv | -1+0.125i | 35.615 ms | 48.054 ms | 48.891 ms | 46.327 ms | 50.195 ms | 109.588 ms | 164.100 ms |

### number / unrestricted integer

| Operation | Inputs | Exact |
|---|---|---:|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | 17.4 ns |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 40.3 ns |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 68.3 ns |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 26.0 ns |
| bit_length | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 13.5 ns |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 45.3 ns |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 58.2 ns |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 37.9 ns |
| clear_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 27.2 ns |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 417.4 ns |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | 157.2 ns |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 312.2 ns |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | 335.1 ns |
| factorial | 5000 | 127.1 µs |
| factors | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">54772119019154636339867862041163448790974484131459861520687327809209914339836012<br/>52275954799541486775711126005967382600118182797233708133775335788335658037065081<br/>31569062299976033041302189833215742992653063887339218309467131548996199881113600<br/>00000000000000000000000000000000000000000000000000000000000000000000000000000000<br/>0000000000000000000000000000000000000000000000</span> | 246.8 µs |
| fibonacci | 10000 | 5.0 µs |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 2.6 µs |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.8 µs |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 57.5 µs |
| isqrt | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 364.2 ns |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 3.1 µs |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 340.3 ns |
| modinv | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 4.5 µs |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 173.3 ns |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 23.1 ns |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 7.957 ms |
| partition | 5000 | 22.206 ms |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.1 µs |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | 2.2 µs |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | 70.0 µs |
| prev_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 4.666 ms |
| set_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>700</span> | 27.8 ns |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 39.3 ns |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | 27.5 ns |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | 185.0 ns |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | 36.3 ns |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | 86.0 ns |
| test_bit | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>701</span> | 16.8 ns |

### number / unrestricted fraction

| Operation | Inputs | Exact |
|---|---|---:|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 28.1 ns |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.2 µs |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 3.6 µs |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 4.8 µs |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 33.5 ns |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 2.4 µs |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 27.0 ns |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 3.1 µs |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | 3.0 µs |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | 310.7 ns |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | 3.2 µs |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | 4.8 µs |

### Independent library comparisons

Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; 1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside the timer. The workers execute sequentially. Compositions are explicitly labelled. A ratio is omitted for an unavailable, failed or mismatching result. † retains the original slowdown warning on either observation; it is not a new accepted baseline.

These comparisons use the latest completed observation for each case from run 635 onwards, on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue coverage above comes from run 635, with compatible later timing updates. Newer failures, timeouts and unavailable references are shown rather than replaced by older successes. Run and sample columns disclose filtered confirmations.

### Native Number (53 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 53 bits | 4.7 µs | 14.4 µs | 0.326× | 635 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 53 bits | 10.6 ns | 31.6 ns | 0.337× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 53 bits | 1.3 µs | 3.5 µs | 0.381× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 53 bits | 807.9 ns | 1.4 µs | 0.564× | 635 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 53 bits | 25.4 ns | 32.3 ns | 0.787× | 635 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 53 bits | 41.4 ns | 91.3 ns | 0.454× | 635 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 53 bits | 1.2 µs | 3.4 µs | 0.364× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 53 bits | 808.0 ns | 1.6 µs | 0.495× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 53 bits | 1.3 µs | 3.3 µs | 0.390× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 53 bits | 1.2 µs | 1.3 µs | 0.898× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 53 bits | 849.2 ns | 1.4 µs | 0.620× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 53 bits | 1.4 µs | 2.0 µs | 0.703× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 53 bits | 8.0 µs | 9.2 µs | 0.862× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 53 bits | 32.3 µs | 87.3 µs | 0.370× | 635 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 53 bits | 26.4 ns | 47.2 ns | 0.558× | 635 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 53 bits | 6.3 ns | 42.8 ns | 0.147× | 635 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 53 bits | 1.8 µs | 2.0 µs | 0.874× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 53 bits | 642.5 ns | 2.5 µs | 0.258× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 53 bits | 1.5 µs | 1.4 µs | 1.110× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 53 bits | 506.6 ns | 1.1 µs | 0.465× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 53 bits | 927.2 ns | 1.6 µs | 0.596× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 53 bits | 825.4 ns | 1.4 µs | 0.598× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 53 bits | 242.7 ns | 420.5 ns | 0.577× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 53 bits | 2.3 µs | 19.3 µs | 0.121× | 635 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 53 bits | 3.1 µs | 13.0 µs | 0.235× | 635 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 53 bits | 26.1 ns | 47.2 ns | 0.552× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 53 bits | 211.4 ns | 4.0 µs | 0.053× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 53 bits | 218.3 ns | 4.4 µs | 0.050× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 53 bits | 729.0 ns | 1.1 µs | 0.635× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 53 bits | 883.1 ns | 2.9 µs | 0.301× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 53 bits | 832.4 ns | 1.6 µs | 0.516× | 635 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 53 bits | 187.2 ns | 1.1 µs | 0.169× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 53 bits | 27.1 ns | 31.9 ns | 0.848× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 53 bits | 3.0 µs | 8.1 µs | 0.366× | 635 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 53 bits | 146.1 ns | 254.0 ns | 0.575× | 635 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 53 bits | 19.1 ns | 102.0 ns | 0.188× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 53 bits | 1.1 µs | 2.8 µs | 0.387× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 53 bits | 1.9 µs | 9.2 µs | 0.208× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 53 bits | 501.5 ns | 1.3 µs | 0.383× | 635 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 53 bits | 474.4 ns | 1.2 µs | 0.384× | 635 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 53 bits | 1.1 µs | 2.7 µs | 0.402× | 635 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 53 bits | 1.0 µs | 1.4 µs | 0.717× | 635 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 53 bits | 1.1 µs | 1.5 µs | 0.767× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 53 bits | 27.2 ns | 47.1 ns | 0.578× | 635 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 53 bits | 11.1 ns | 30.8 ns | 0.361× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 53 bits | 400.7 ns | 2.7 µs | 0.147× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 53 bits | 123.0 ns | 228.9 ns | 0.537× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 53 bits | 108.3 ns | 250.2 ns | 0.433× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 53 bits | 29.7 ns | 42.9 ns | 0.693× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 53 bits | 562.4 ns | 1.0 µs | 0.550× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 53 bits | 574.1 ns | 1.3 µs | 0.437× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 53 bits | 411.6 ns | 1.0 µs | 0.409× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 53 bits | 384.1 ns | 1.3 µs | 0.292× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 53 bits | 19.9 ns | 42.4 ns | 0.470× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 53 bits | 19.4 ns | 50.8 ns | 0.382× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 53 bits | 14.3 ns | 35.7 ns | 0.402× | 635 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 53 bits | 51.0 ns | 90.7 ns | 0.562× | 635 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 53 bits | 649.1 ns | 1.3 µs | 0.514× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 53 bits | 671.2 ns | 1.3 µs | 0.503× | 635 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 53 bits | 23.9 µs | 75.6 µs | 0.316× | 635 | 7/7 | MPFR 4.2.2; direct |

### qfloat (106 bits) compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 106 bits | 3.5 µs | 23.9 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| abs | 0.7 | 106 bits | 2.9 ns | 33.5 ns | 0.087× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 106 bits | 621.5 ns | 6.7 µs | 0.093× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 106 bits | 743.1 ns | 3.3 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| add | 0.7, 0.7 | 106 bits | 8.5 ns | 42.9 ns | 0.197× | 635 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 106 bits | 633.1 ns | 6.6 µs | 0.096× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 106 bits | 733.8 ns | 4.1 µs | 0.180× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 106 bits | 504.6 ns | 4.2 µs | 0.120× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 106 bits | 512.6 ns | 5.9 µs | 0.088× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 106 bits | 505.1 ns | 3.3 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_J | 2, 0.7 | 106 bits | 1.4 µs | 7.0 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| bessel_Y | 2, 0.7 | 106 bits | 14.5 µs | 15.0 µs | 0.965× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 106 bits | 5.3 µs | 135.5 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cos | 0.7 | 106 bits | 541.1 ns | 1.1 µs | 0.478× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 106 bits | 534.7 ns | 1.7 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosech | 0.7 | 106 bits | 715.1 ns | 1.7 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| cosh | 0.7 | 106 bits | 657.0 ns | 1.5 µs | 0.424× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 106 bits | 953.0 ns | 2.3 µs | 0.411× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 106 bits | 805.5 ns | 2.0 µs | 0.404× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 106 bits | 288.9 ns | 592.4 ns | 0.488× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 106 bits | 2.7 µs | 34.2 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| dilog | 0.7 | 106 bits | 6.0 µs | 24.6 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| div | 0.7, 0.7 | 106 bits | 14.9 ns | 66.0 ns | 0.226× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 106 bits | 1.3 µs | 6.0 µs | 0.216× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 106 bits | 1.3 µs | 7.6 µs | 0.167× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 106 bits | 704.8 ns | 1.7 µs | 0.409× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 106 bits | 18.6 ns | 37.8 ns | 0.492× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 106 bits | 1.7 µs | 17.2 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| hypot | 0.7, 1.2 | 106 bits | 146.6 ns | 310.0 ns | 0.473× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 106 bits | 592.3 ns | 15.0 µs | 0.040× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 106 bits | 3.3 µs | 16.9 µs | 0.197× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 106 bits | 493.5 ns | 3.5 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log | 2.345678 | 106 bits | 422.0 ns | 3.2 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| log10 | 2.345678 | 106 bits | 651.3 ns | 16.0 µs | 0.041× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 106 bits | 8.2 ns | 61.8 ns | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| neg | 0.7 | 106 bits | 2.3 ns | 38.9 ns | 0.059× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 106 bits | 1.4 µs | 4.6 µs | 0.310× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 106 bits | 28.9 ns | 339.8 ns | 0.085× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 106 bits | 41.3 ns | 335.4 ns | 0.123× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 106 bits | 49.7 ns | 49.1 ns | 1.011× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 106 bits | 558.5 ns | 1.4 µs | 0.388× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 106 bits | 702.2 ns | 2.1 µs | 0.333× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 106 bits | 513.1 ns | 1.7 µs | 0.301× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 106 bits | 800.4 ns | 1.5 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqr | 0.7 | 106 bits | 7.4 ns | 46.5 ns | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| sqrt | 1.23456789 | 106 bits | 51.1 ns | 66.6 ns | 0.768× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 106 bits | 8.5 ns | 35.0 ns | 0.242× | 635 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 106 bits | 1.1 µs | 1.9 µs | 0.606× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 106 bits | 758.5 ns | 1.5 µs | — | 635 | 7/7 | MPFR 4.2.2; direct; accuracy mismatch |
| zeta | 2.345 | 106 bits | 79.4 µs | 232.2 µs | 0.342× | 635 | 7/7 | MPFR 4.2.2; direct |

### qcomplex (106 bits) compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 106 bits | 1.7 µs | 32.8 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| acosh | 2.345+0.125i | 106 bits | 2.2 µs | 71.1 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| add | 0.7+0.125i, 0.7+0.125i | 106 bits | 21.9 ns | 96.3 ns | 0.228× | 635 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 106 bits | 1.8 µs | 29.2 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| asinh | 0.7+0.125i | 106 bits | 1.7 µs | 31.0 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| atan | 0.7+0.125i | 106 bits | 2.7 µs | 27.2 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| atanh | 0.7+0.125i | 106 bits | 1.4 µs | 27.2 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| conj | 0.7+0.125i | 106 bits | 4.4 ns | 68.1 ns | 0.065× | 635 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 106 bits | 1.6 µs | 12.9 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| cosh | 0.7+0.125i | 106 bits | 1.7 µs | 4.6 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| div | 0.7+0.125i, 0.7+0.125i | 106 bits | 141.4 ns | 5.1 µs | 0.028× | 635 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 106 bits | 1.8 µs | 5.7 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| inv | 0.7+0.125i | 106 bits | 87.2 ns | 1.2 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| lg | 2.345678+0.125i | 106 bits | 1.3 µs | 13.5 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| ln | 2.345678+0.125i | 106 bits | 1.0 µs | 9.2 µs | 0.111× | 635 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 106 bits | 1.2 µs | 9.5 µs | 0.123× | 635 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 106 bits | 1.2 µs | 13.5 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| mul | 0.7+0.125i, 0.7+0.125i | 106 bits | 52.4 ns | 353.0 ns | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| neg | 0.7+0.125i | 106 bits | 7.0 ns | 76.6 ns | 0.091× | 635 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 106 bits | 3.3 µs | 23.6 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| pow_integer | 1.23456789+0.125i, 3 | 106 bits | 136.6 ns | 1.8 µs | 0.075× | 635 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 106 bits | 1.8 µs | 8.8 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sinh | 0.7+0.125i | 106 bits | 1.8 µs | 4.7 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sqr | 0.7+0.125i | 106 bits | 65.2 ns | 506.7 ns | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |
| sqrt | 1.23456789+0.125i | 106 bits | 382.2 ns | 772.5 ns | 0.495× | 635 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 106 bits | 20.0 ns | 88.1 ns | 0.227× | 635 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 106 bits | 1.8 µs | 21.5 µs | 0.085× | 635 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 106 bits | 2.0 µs | 28.1 µs | — | 635 | 7/7 | MPC 1.3.1; direct; accuracy mismatch |

### Native Number real compared with MPFR

| Operation | Inputs | Precision | MARS | MPFR | MARS/MPFR | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Ei | 2.345678 | 256 bits | 18.0 µs | 50.5 µs | 0.357× | 635 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 512 bits | 33.9 µs | 85.0 µs | 0.399× | 635 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 768 bits | 68.2 µs | 160.5 µs | 0.425× | 635 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 1024 bits | 140.8 µs | 221.6 µs | 0.636× | 635 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 2048 bits | 657.1 µs | 1.041 ms | 0.631× | 635 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 4096 bits | 2.539 ms | 2.494 ms | 1.018× | 635 | 7/7 | MPFR 4.2.2; direct |
| Ei | 2.345678 | 8192 bits | 10.775 ms | 12.989 ms | 0.830× | 635 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 256 bits | 13.9 ns | 34.2 ns | 0.407× | 635 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 512 bits | 17.3 ns | 33.5 ns | 0.516× | 635 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 768 bits | 28.8 ns | 48.0 ns | 0.601× | 635 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 1024 bits | 19.3 ns | 42.6 ns | 0.453× | 635 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 2048 bits | 32.0 ns | 64.1 ns | 0.499× | 635 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 4096 bits | 48.4 ns | 182.6 ns | 0.265× | 635 | 7/7 | MPFR 4.2.2; direct |
| abs | 0.7 | 8192 bits | 81.4 ns | 388.3 ns | 0.210× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 256 bits | 6.7 µs | 17.6 µs | 0.381× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 512 bits | 13.1 µs | 31.2 µs | 0.419× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 768 bits | 15.4 µs | 41.1 µs | 0.374× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 1024 bits | 26.9 µs | 73.6 µs | 0.365× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 2048 bits | 97.8 µs | 197.6 µs | 0.495× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 4096 bits | 272.7 µs | 1.709 ms | 0.160× | 635 | 7/7 | MPFR 4.2.2; direct |
| acos | 0.7 | 8192 bits | 1.031 ms | 1.200 ms | 0.859× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 256 bits | 3.0 µs | 5.9 µs | 0.520× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 512 bits | 7.1 µs | 10.9 µs | 0.653× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 768 bits | 10.2 µs | 15.3 µs | 0.667× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 1024 bits | 20.0 µs | 23.5 µs | 0.852× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 2048 bits | 418.1 µs | 520.7 µs | 0.803× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 4096 bits | 164.2 µs | 253.7 µs | 0.647× | 635 | 7/7 | MPFR 4.2.2; direct |
| acosh | 2.345 | 8192 bits | 433.7 µs | 460.1 µs | 0.943× | 635 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 256 bits | 28.5 ns | 60.7 ns | 0.470× | 635 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 512 bits | 32.7 ns | 71.1 ns | 0.460× | 635 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 768 bits | 37.5 ns | 74.8 ns | 0.501× | 635 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 1024 bits | 38.2 ns | 81.4 ns | 0.469× | 635 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 2048 bits | 154.9 ns | 576.7 ns | 0.269× | 635 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 4096 bits | 80.1 ns | 262.0 ns | 0.306× | 635 | 7/7 | MPFR 4.2.2; direct |
| add | 0.7, 0.7 | 8192 bits | 123.8 ns | 1.0 µs | 0.124× | 635 | 7/7 | MPFR 4.2.2; direct |
| addmul | 0.7, 0.7, 0.7 | 256 bits | 112.1 ns | 155.5 ns | 0.721× | 635 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 512 bits | 208.3 ns | 228.7 ns | 0.911× | 635 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 768 bits | 356.3 ns | 436.2 ns | 0.817× | 635 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 1024 bits | 482.7 ns | 465.1 ns | 1.038× | 635 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 2048 bits | 1.1 µs | 1.6 µs | 0.719× | 635 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 4096 bits | 1.7 µs | 3.3 µs | 0.522× | 635 | 7/7 | MPFR 4.2.2; composition |
| addmul | 0.7, 0.7, 0.7 | 8192 bits | 5.9 µs | 12.3 µs | 0.477× | 635 | 7/7 | MPFR 4.2.2; composition |
| asin | 0.7 | 256 bits | 4.4 µs | 16.5 µs | 0.270× | 635 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 512 bits | 9.6 µs | 31.8 µs | 0.300× | 635 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 768 bits | 15.3 µs | 42.8 µs | 0.357× | 635 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 1024 bits | 17.9 µs | 77.6 µs | 0.231× | 635 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 2048 bits | 96.1 µs | 171.2 µs | 0.562× | 635 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 4096 bits | 290.8 µs | 373.3 µs | 0.779× | 635 | 7/7 | MPFR 4.2.2; direct |
| asin | 0.7 | 8192 bits | 918.2 µs | 1.145 ms | 0.802× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 256 bits | 2.9 µs | 5.5 µs | 0.525× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 512 bits | 6.2 µs | 11.2 µs | 0.560× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 768 bits | 10.2 µs | 15.0 µs | 0.680× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 1024 bits | 18.6 µs | 24.6 µs | 0.754× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 2048 bits | 45.4 µs | 64.1 µs | 0.708× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 4096 bits | 130.1 µs | 138.7 µs | 0.938× | 635 | 7/7 | MPFR 4.2.2; direct |
| asinh | 0.7 | 8192 bits | 441.4 µs | 418.3 µs | 1.055× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 256 bits | 4.6 µs | 18.6 µs | 0.249× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 512 bits | 8.9 µs | 27.8 µs | 0.319× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 768 bits | 11.5 µs | 50.7 µs | 0.228× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 1024 bits | 30.5 µs | 61.2 µs | 0.498× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 2048 bits | 79.0 µs | 170.3 µs | 0.464× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 4096 bits | 227.2 µs | 382.1 µs | 0.595× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan | 0.7 | 8192 bits | 925.0 µs | 1.138 ms | 0.813× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 256 bits | 5.0 µs | 15.9 µs | 0.316× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 512 bits | 10.0 µs | 30.1 µs | 0.331× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 768 bits | 15.6 µs | 41.5 µs | 0.376× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 1024 bits | 22.6 µs | 59.8 µs | 0.377× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 2048 bits | 74.2 µs | 139.1 µs | 0.533× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 4096 bits | 228.4 µs | 362.6 µs | 0.630× | 635 | 7/7 | MPFR 4.2.2; direct |
| atan2 | 0.5, -0.75 | 8192 bits | 921.3 µs | 1.463 ms | 0.630× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 256 bits | 3.1 µs | 6.2 µs | 0.498× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 512 bits | 5.3 µs | 10.7 µs | 0.494× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 768 bits | 10.8 µs | 18.1 µs | 0.597× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 1024 bits | 15.2 µs | 21.1 µs | 0.720× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 2048 bits | 42.5 µs | 59.1 µs | 0.720× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 4096 bits | 158.0 µs | 152.9 µs | 1.034× | 635 | 7/7 | MPFR 4.2.2; direct |
| atanh | 0.7 | 8192 bits | 521.0 µs | 542.4 µs | 0.961× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 256 bits | 5.0 µs | 7.1 µs | 0.711× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 512 bits | 16.0 µs | 15.8 µs | 1.008× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 768 bits | 28.1 µs | 33.9 µs | 0.829× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 1024 bits | 45.6 µs | 54.8 µs | 0.833× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 2048 bits | 181.7 µs | 278.9 µs | 0.651× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 4096 bits | 761.6 µs | 964.0 µs | 0.790× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_J | 2, 0.7 | 8192 bits | 4.882 ms | 5.455 ms | 0.895× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 256 bits | 28.0 µs | 33.5 µs | 0.835× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 512 bits | 50.4 µs | 72.4 µs | 0.696× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 768 bits | 95.5 µs | 137.7 µs | 0.694× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 1024 bits | 153.3 µs | 272.3 µs | 0.563× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 2048 bits | 552.1 µs | 956.6 µs | 0.577× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 4096 bits | 6.663 ms | 4.096 ms | 1.627× | 635 | 7/7 | MPFR 4.2.2; direct |
| bessel_Y | 2, 0.7 | 8192 bits | 10.541 ms | 23.839 ms | 0.442× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 256 bits | 106.3 µs | 126.9 µs | 0.838× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 512 bits | 210.7 µs | 279.6 µs | 0.754× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 768 bits | 481.1 µs | 711.0 µs | 0.677× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 1024 bits | 698.7 µs | 1.000 ms | 0.698× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 2048 bits | 2.472 ms | 3.646 ms | 0.678× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 4096 bits | 11.029 ms | 17.603 ms | 0.627× | 635 | 7/7 | MPFR 4.2.2; direct |
| beta | 2.3, 4.5 | 8192 bits | 70.053 ms | 81.173 ms | 0.863× | 635 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 256 bits | 24.4 ns | 49.8 ns | 0.491× | 635 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 512 bits | 24.6 ns | 48.1 ns | 0.512× | 635 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 768 bits | 30.0 ns | 81.8 ns | 0.366× | 635 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 1024 bits | 28.0 ns | 56.2 ns | 0.498× | 635 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 2048 bits | 33.4 ns | 93.8 ns | 0.357× | 635 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 4096 bits | 26.9 ns | 162.2 ns | 0.166× | 635 | 7/7 | MPFR 4.2.2; direct |
| ceil | 0.7 | 8192 bits | 40.5 ns | 392.6 ns | 0.103× | 635 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 256 bits | 17.4 ns | 36.8 ns | 0.472× | 635 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 512 bits | 18.1 ns | 36.1 ns | 0.502× | 635 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 768 bits | 20.1 ns | 48.4 ns | 0.416× | 635 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 1024 bits | 23.8 ns | 38.0 ns | 0.625× | 635 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 2048 bits | 28.9 ns | 78.2 ns | 0.369× | 635 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 4096 bits | 45.7 ns | 130.5 ns | 0.350× | 635 | 7/7 | MPFR 4.2.2; direct |
| conj | 0.7 | 8192 bits | 89.6 ns | 439.1 ns | 0.204× | 635 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 256 bits | 2.1 µs | 2.5 µs | 0.826× | 635 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 512 bits | 4.4 µs | 4.6 µs | 0.957× | 635 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 768 bits | 9.2 µs | 11.1 µs | 0.828× | 635 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 1024 bits | 12.4 µs | 22.2 µs | 0.561× | 635 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 2048 bits | 40.0 µs | 55.8 µs | 0.717× | 635 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 4096 bits | 120.6 µs | 181.1 µs | 0.666× | 635 | 7/7 | MPFR 4.2.2; direct |
| cos | 0.7 | 8192 bits | 877.4 µs | 1.348 ms | 0.651× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 256 bits | 3.4 µs | 4.0 µs | 0.859× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 512 bits | 5.0 µs | 6.9 µs | 0.722× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 768 bits | 12.2 µs | 13.7 µs | 0.887× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 1024 bits | 17.2 µs | 21.3 µs | 0.808× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 2048 bits | 41.4 µs | 50.4 µs | 0.821× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 4096 bits | 143.7 µs | 200.5 µs | 0.717× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosec | 0.7 | 8192 bits | 616.7 µs | 837.9 µs | 0.736× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 256 bits | 2.8 µs | 3.2 µs | 0.886× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 512 bits | 5.2 µs | 6.5 µs | 0.804× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 768 bits | 12.1 µs | 15.6 µs | 0.772× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 1024 bits | 13.8 µs | 20.4 µs | 0.675× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 2048 bits | 43.2 µs | 63.9 µs | 0.676× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 4096 bits | 140.2 µs | 223.4 µs | 0.627× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosech | 0.7 | 8192 bits | 622.1 µs | 826.5 µs | 0.753× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 256 bits | 1.9 µs | 2.6 µs | 0.730× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 512 bits | 4.2 µs | 5.9 µs | 0.700× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 768 bits | 10.3 µs | 11.6 µs | 0.885× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 1024 bits | 13.1 µs | 18.3 µs | 0.716× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 2048 bits | 44.1 µs | 57.4 µs | 0.769× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 4096 bits | 171.4 µs | 231.2 µs | 0.741× | 635 | 7/7 | MPFR 4.2.2; direct |
| cosh | 0.7 | 8192 bits | 496.0 µs | 719.6 µs | 0.689× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 256 bits | 3.0 µs | 4.0 µs | 0.741× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 512 bits | 5.3 µs | 6.9 µs | 0.762× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 768 bits | 7.9 µs | 13.0 µs | 0.604× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 1024 bits | 15.6 µs | 21.5 µs | 0.728× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 2048 bits | 41.3 µs | 57.1 µs | 0.722× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 4096 bits | 151.9 µs | 203.6 µs | 0.746× | 635 | 7/7 | MPFR 4.2.2; direct |
| cot | 0.7 | 8192 bits | 483.8 µs | 864.8 µs | 0.559× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 256 bits | 2.5 µs | 3.5 µs | 0.732× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 512 bits | 5.1 µs | 7.1 µs | 0.719× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 768 bits | 9.3 µs | 13.0 µs | 0.715× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 1024 bits | 16.4 µs | 22.7 µs | 0.723× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 2048 bits | 44.7 µs | 58.7 µs | 0.761× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 4096 bits | 158.8 µs | 209.5 µs | 0.758× | 635 | 7/7 | MPFR 4.2.2; direct |
| coth | 0.7 | 8192 bits | 574.8 µs | 857.9 µs | 0.670× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 256 bits | 636.7 ns | 930.7 ns | 0.684× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 512 bits | 1.0 µs | 1.2 µs | 0.864× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 768 bits | 1.5 µs | 1.8 µs | 0.810× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 1024 bits | 1.7 µs | 2.3 µs | 0.732× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 2048 bits | 4.0 µs | 5.0 µs | 0.813× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 4096 bits | 9.0 µs | 12.3 µs | 0.731× | 635 | 7/7 | MPFR 4.2.2; direct |
| cubrt | 0.7 | 8192 bits | 33.0 µs | 37.4 µs | 0.882× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 256 bits | 31.9 µs | 128.2 µs | 0.249× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 512 bits | 75.5 µs | 328.1 µs | 0.230× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 768 bits | 158.6 µs | 685.4 µs | 0.231× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 1024 bits | 295.9 µs | 1.232 ms | 0.240× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 2048 bits | 893.8 µs | 5.469 ms | 0.163× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 4096 bits | 3.277 ms | 23.037 ms | 0.142× | 635 | 7/7 | MPFR 4.2.2; direct |
| digamma | 2.345 | 8192 bits | 23.184 ms | 138.279 ms | 0.168× | 635 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 256 bits | 27.9 µs | 121.3 µs | 0.230× | 635 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 512 bits | 57.3 µs | 322.2 µs | 0.178× | 635 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 768 bits | 124.2 µs | 735.8 µs | 0.169× | 635 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 1024 bits | 184.8 µs | 1.117 ms | 0.165× | 635 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 2048 bits | 579.5 µs | 4.296 ms | 0.135× | 635 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 4096 bits | 3.849 ms | 20.857 ms | 0.185× | 635 | 7/7 | MPFR 4.2.2; direct |
| dilog | 0.7 | 8192 bits | 14.626 ms | 139.095 ms | 0.105× | 635 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 256 bits | 48.7 ns | 331.6 ns | 0.147× | 635 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 512 bits | 51.4 ns | 598.8 ns | 0.086× | 635 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 768 bits | 57.0 ns | 810.5 ns | 0.070× | 635 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 1024 bits | 53.7 ns | 1.3 µs | 0.040× | 635 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 2048 bits | 59.9 ns | 4.8 µs | 0.012× | 635 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 4096 bits | 62.2 ns | 11.3 µs | 0.005× | 635 | 7/7 | MPFR 4.2.2; direct |
| div | 0.7, 0.7 | 8192 bits | 80.4 ns | 39.9 µs | 0.002× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 256 bits | 11.3 µs | 19.1 µs | 0.592× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 512 bits | 25.7 µs | 52.7 µs | 0.488× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 768 bits | 56.3 µs | 94.6 µs | 0.595× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 1024 bits | 81.6 µs | 153.9 µs | 0.530× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 2048 bits | 364.2 µs | 648.0 µs | 0.562× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 4096 bits | 2.070 ms | 2.866 ms | 0.722× | 635 | 7/7 | MPFR 4.2.2; direct |
| erf | 0.7 | 8192 bits | 11.516 ms | 14.286 ms | 0.806× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 256 bits | 11.5 µs | 20.5 µs | 0.559× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 512 bits | 25.1 µs | 48.4 µs | 0.519× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 768 bits | 56.9 µs | 111.2 µs | 0.512× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 1024 bits | 96.2 µs | 171.6 µs | 0.561× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 2048 bits | 438.3 µs | 726.8 µs | 0.603× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 4096 bits | 1.543 ms | 2.659 ms | 0.580× | 635 | 7/7 | MPFR 4.2.2; direct |
| erfc | 0.7 | 8192 bits | 10.158 ms | 11.757 ms | 0.864× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 256 bits | 2.6 µs | 3.1 µs | 0.844× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 512 bits | 5.3 µs | 6.1 µs | 0.871× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 768 bits | 10.7 µs | 14.6 µs | 0.738× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 1024 bits | 15.1 µs | 24.7 µs | 0.613× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 2048 bits | 147.1 µs | 84.5 µs | 1.740× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 4096 bits | 109.8 µs | 229.8 µs | 0.478× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp | 1.23456789 | 8192 bits | 506.1 µs | 1.209 ms | 0.419× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 256 bits | 3.2 µs | 10.3 µs | 0.316× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 512 bits | 5.9 µs | 16.1 µs | 0.364× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 768 bits | 27.7 µs | 41.8 µs | 0.663× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 1024 bits | 19.4 µs | 44.9 µs | 0.433× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 2048 bits | 179.8 µs | 591.2 µs | 0.304× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 4096 bits | 119.0 µs | 361.1 µs | 0.330× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp10 | 0.7 | 8192 bits | 803.4 µs | 1.508 ms | 0.533× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 256 bits | 2.7 µs | 3.6 µs | 0.740× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 512 bits | 6.1 µs | 7.8 µs | 0.778× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 768 bits | 11.0 µs | 15.2 µs | 0.724× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 1024 bits | 17.5 µs | 23.4 µs | 0.747× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 2048 bits | 52.3 µs | 85.8 µs | 0.610× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 4096 bits | 110.7 µs | 235.5 µs | 0.470× | 635 | 7/7 | MPFR 4.2.2; direct |
| exp2 | 0.7 | 8192 bits | 740.3 µs | 924.0 µs | 0.801× | 635 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 256 bits | 2.0 µs | 3.3 µs | 0.586× | 635 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 512 bits | 6.0 µs | 5.8 µs | 1.038× | 635 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 768 bits | 9.1 µs | 12.9 µs | 0.707× | 635 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 1024 bits | 16.9 µs | 19.4 µs | 0.874× | 635 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 2048 bits | 66.9 µs | 64.5 µs | 1.036× | 635 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 4096 bits | 141.9 µs | 196.0 µs | 0.724× | 635 | 7/7 | MPFR 4.2.2; direct |
| expm1 | 0.7 | 8192 bits | 522.4 µs | 743.0 µs | 0.703× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 256 bits | 27.2 ns | 45.4 ns | 0.600× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 512 bits | 25.3 ns | 37.3 ns | 0.677× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 768 bits | 45.5 ns | 78.8 ns | 0.577× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 1024 bits | 28.6 ns | 40.7 ns | 0.702× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 2048 bits | 26.3 ns | 50.0 ns | 0.527× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 4096 bits | 28.5 ns | 141.9 ns | 0.201× | 635 | 7/7 | MPFR 4.2.2; direct |
| floor | 0.7 | 8192 bits | 30.3 ns | 368.4 ns | 0.082× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 256 bits | 37.0 µs | 44.6 µs | 0.831× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 512 bits | 99.3 µs | 122.2 µs | 0.813× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 768 bits | 208.8 µs | 214.8 µs | 0.972× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 1024 bits | 245.1 µs | 347.9 µs | 0.704× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 2048 bits | 796.2 µs | 1.056 ms | 0.754× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 4096 bits | 3.932 ms | 5.365 ms | 0.733× | 635 | 7/7 | MPFR 4.2.2; direct |
| gamma | 2.345 | 8192 bits | 22.311 ms | 28.295 ms | 0.788× | 635 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 256 bits | 338.6 ns | 546.6 ns | 0.619× | 635 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 512 bits | 570.3 ns | 924.0 ns | 0.617× | 635 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 768 bits | 916.8 ns | 1.4 µs | 0.635× | 635 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 1024 bits | 1.4 µs | 1.9 µs | 0.746× | 635 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 2048 bits | 2.8 µs | 3.7 µs | 0.749× | 635 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 4096 bits | 7.1 µs | 11.0 µs | 0.646× | 635 | 7/7 | MPFR 4.2.2; direct |
| hypot | 0.7, 1.2 | 8192 bits | 17.1 µs | 37.8 µs | 0.452× | 635 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 256 bits | 178.7 ns | 227.1 ns | 0.787× | 635 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 512 bits | 225.1 ns | 339.0 ns | 0.664× | 635 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 768 bits | 445.4 ns | 439.3 ns | 1.014× | 635 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 1024 bits | 618.1 ns | 650.9 ns | 0.950× | 635 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 2048 bits | 2.0 µs | 1.7 µs | 1.205× | 635 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 4096 bits | 4.6 µs | 4.9 µs | 0.933× | 635 | 7/7 | MPFR 4.2.2; direct |
| inv | 0.7 | 8192 bits | 15.6 µs | 16.1 µs | 0.967× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 256 bits | 2.7 µs | 15.0 µs | 0.178× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 512 bits | 4.5 µs | 23.7 µs | 0.188× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 768 bits | 9.0 µs | 33.3 µs | 0.271× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 1024 bits | 11.8 µs | 44.9 µs | 0.262× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 2048 bits | 40.3 µs | 144.2 µs | 0.280× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 4096 bits | 145.5 µs | 302.1 µs | 0.481× | 635 | 7/7 | MPFR 4.2.2; direct |
| lg | 2.345678 | 8192 bits | 494.5 µs | 1.006 ms | 0.492× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 256 bits | 33.2 µs | 42.4 µs | 0.784× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 512 bits | 75.4 µs | 101.7 µs | 0.741× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 768 bits | 150.7 µs | 303.5 µs | 0.497× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 1024 bits | 201.9 µs | 307.8 µs | 0.656× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 2048 bits | 803.8 µs | 1.218 ms | 0.660× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 4096 bits | 3.877 ms | 5.206 ms | 0.745× | 635 | 7/7 | MPFR 4.2.2; direct |
| lgamma | 2.345 | 8192 bits | 24.137 ms | 29.783 ms | 0.810× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 256 bits | 2.6 µs | 5.5 µs | 0.470× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 512 bits | 3.7 µs | 8.3 µs | 0.448× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 768 bits | 9.6 µs | 15.9 µs | 0.607× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 1024 bits | 11.4 µs | 22.0 µs | 0.517× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 2048 bits | 38.0 µs | 48.6 µs | 0.782× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 4096 bits | 128.2 µs | 159.3 µs | 0.805× | 635 | 7/7 | MPFR 4.2.2; direct |
| ln | 2.345678 | 8192 bits | 448.0 µs | 441.4 µs | 1.015× | 635 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 256 bits | 2.9 µs | 4.9 µs | 0.598× | 635 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 512 bits | 3.9 µs | 9.5 µs | 0.412× | 635 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 768 bits | 9.6 µs | 15.5 µs | 0.621× | 635 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 1024 bits | 11.3 µs | 16.7 µs | 0.673× | 635 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 2048 bits | 35.7 µs | 54.7 µs | 0.654× | 635 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 4096 bits | 128.6 µs | 134.4 µs | 0.956× | 635 | 7/7 | MPFR 4.2.2; direct |
| log | 2.345678 | 8192 bits | 436.9 µs | 430.2 µs | 1.016× | 635 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 256 bits | 5.1 µs | 11.8 µs | 0.430× | 635 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 512 bits | 5.1 µs | 21.5 µs | 0.239× | 635 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 768 bits | 6.3 µs | 35.3 µs | 0.178× | 635 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 1024 bits | 11.6 µs | 38.5 µs | 0.300× | 635 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 2048 bits | 34.3 µs | 113.6 µs | 0.302× | 635 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 4096 bits | 130.3 µs | 258.5 µs | 0.504× | 635 | 7/7 | MPFR 4.2.2; direct |
| log10 | 2.345678 | 8192 bits | 590.0 µs | 5.758 ms | 0.102× | 635 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 256 bits | 3.1 µs | 5.6 µs | 0.556× | 635 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 512 bits | 7.0 µs | 11.5 µs | 0.608× | 635 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 768 bits | 10.9 µs | 15.4 µs | 0.712× | 635 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 1024 bits | 13.6 µs | 18.6 µs | 0.730× | 635 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 2048 bits | 41.5 µs | 56.5 µs | 0.734× | 635 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 4096 bits | 135.8 µs | 129.7 µs | 1.047× | 635 | 7/7 | MPFR 4.2.2; direct |
| log1p | 0.7 | 8192 bits | 387.8 µs | 421.5 µs | 0.920× | 635 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 256 bits | 3.2 µs | 7.3 µs | 0.437× | 635 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 512 bits | 5.7 µs | 10.7 µs | 0.532× | 635 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 768 bits | 8.2 µs | 17.7 µs | 0.466× | 635 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 1024 bits | 11.5 µs | 19.6 µs | 0.590× | 635 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 2048 bits | 35.0 µs | 59.2 µs | 0.591× | 635 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 4096 bits | 126.8 µs | 157.7 µs | 0.804× | 635 | 7/7 | MPFR 4.2.2; direct |
| log2 | 2.345678 | 8192 bits | 421.7 µs | 464.4 µs | 0.908× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 256 bits | 71.9 ns | 81.4 ns | 0.884× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 512 bits | 106.0 ns | 167.4 ns | 0.633× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 768 bits | 190.8 ns | 320.1 ns | 0.596× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 1024 bits | 244.7 ns | 340.2 ns | 0.719× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 2048 bits | 725.8 ns | 1.2 µs | 0.629× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 4096 bits | 1.7 µs | 3.8 µs | 0.446× | 635 | 7/7 | MPFR 4.2.2; direct |
| mul | 0.7, 0.7 | 8192 bits | 3.9 µs | 12.7 µs | 0.303× | 635 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 256 bits | 17.5 ns | 36.4 ns | 0.481× | 635 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 512 bits | 17.8 ns | 48.0 ns | 0.371× | 635 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 768 bits | 17.6 ns | 39.4 ns | 0.446× | 635 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 1024 bits | 23.0 ns | 44.3 ns | 0.519× | 635 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 2048 bits | 26.0 ns | 55.5 ns | 0.468× | 635 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 4096 bits | 36.6 ns | 182.9 ns | 0.200× | 635 | 7/7 | MPFR 4.2.2; direct |
| neg | 0.7 | 8192 bits | 85.8 ns | 380.9 ns | 0.225× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 256 bits | 1.1 µs | 8.5 µs | 0.124× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 512 bits | 3.2 µs | 21.1 µs | 0.153× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 768 bits | 4.0 µs | 29.0 µs | 0.137× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 1024 bits | 7.0 µs | 36.3 µs | 0.193× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 2048 bits | 19.7 µs | 115.6 µs | 0.171× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 4096 bits | 59.7 µs | 353.2 µs | 0.169× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow | 1.23456789, 3.5 | 8192 bits | 149.3 µs | 1.171 ms | 0.127× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 256 bits | 160.5 ns | 334.0 ns | 0.480× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 512 bits | 294.7 ns | 443.9 ns | 0.664× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 768 bits | 570.0 ns | 717.5 ns | 0.794× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 1024 bits | 841.6 ns | 941.8 ns | 0.894× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 2048 bits | 2.0 µs | 3.3 µs | 0.604× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 4096 bits | 4.9 µs | 9.0 µs | 0.544× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_int | 1.23456789, 3 | 8192 bits | 18.7 µs | 34.2 µs | 0.545× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 256 bits | 164.9 ns | 327.2 ns | 0.504× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 512 bits | 339.9 ns | 499.5 ns | 0.681× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 768 bits | 560.6 ns | 700.5 ns | 0.800× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 1024 bits | 854.1 ns | 933.6 ns | 0.915× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 2048 bits | 4.4 µs | 4.2 µs | 1.044× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 4096 bits | 4.8 µs | 10.8 µs | 0.443× | 635 | 7/7 | MPFR 4.2.2; direct |
| pow_integer | 1.23456789, 3 | 8192 bits | 18.9 µs | 32.5 µs | 0.582× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 256 bits | 27.2 ns | 54.7 ns | 0.497× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 512 bits | 28.1 ns | 54.4 ns | 0.517× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 768 bits | 30.3 ns | 56.1 ns | 0.539× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 1024 bits | 28.5 ns | 56.6 ns | 0.504× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 2048 bits | 32.1 ns | 109.0 ns | 0.294× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 4096 bits | 28.8 ns | 173.6 ns | 0.166× | 635 | 7/7 | MPFR 4.2.2; direct |
| round | 0.7 | 8192 bits | 35.9 ns | 407.2 ns | 0.088× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 256 bits | 2.8 µs | 2.7 µs | 1.032× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 512 bits | 5.7 µs | 5.7 µs | 0.995× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 768 bits | 7.7 µs | 11.9 µs | 0.641× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 1024 bits | 12.9 µs | 18.2 µs | 0.708× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 2048 bits | 45.5 µs | 52.6 µs | 0.864× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 4096 bits | 133.4 µs | 189.4 µs | 0.704× | 635 | 7/7 | MPFR 4.2.2; direct |
| sec | 0.7 | 8192 bits | 516.7 µs | 729.8 µs | 0.708× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 256 bits | 2.4 µs | 4.0 µs | 0.608× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 512 bits | 4.6 µs | 6.9 µs | 0.659× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 768 bits | 7.5 µs | 11.3 µs | 0.663× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 1024 bits | 25.4 µs | 28.5 µs | 0.893× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 2048 bits | 43.5 µs | 59.5 µs | 0.731× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 4096 bits | 129.9 µs | 214.7 µs | 0.605× | 635 | 7/7 | MPFR 4.2.2; direct |
| sech | 0.7 | 8192 bits | 505.0 µs | 675.5 µs | 0.748× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 256 bits | 3.7 µs | 4.7 µs | 0.792× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 512 bits | 5.4 µs | 5.5 µs | 0.984× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 768 bits | 10.6 µs | 12.1 µs | 0.872× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 1024 bits | 13.2 µs | 16.6 µs | 0.796× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 2048 bits | 46.3 µs | 49.0 µs | 0.943× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 4096 bits | 156.6 µs | 217.2 µs | 0.721× | 635 | 7/7 | MPFR 4.2.2; direct |
| sin | 0.567 | 8192 bits | 518.9 µs | 807.9 µs | 0.642× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 256 bits | 2.2 µs | 2.8 µs | 0.807× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 512 bits | 4.8 µs | 6.1 µs | 0.795× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 768 bits | 9.7 µs | 13.1 µs | 0.738× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 1024 bits | 19.3 µs | 22.4 µs | 0.863× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 2048 bits | 51.0 µs | 54.8 µs | 0.930× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 4096 bits | 154.3 µs | 207.8 µs | 0.743× | 635 | 7/7 | MPFR 4.2.2; direct |
| sinh | 0.7 | 8192 bits | 726.8 µs | 767.9 µs | 0.946× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 256 bits | 64.8 ns | 73.4 ns | 0.883× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 512 bits | 100.8 ns | 124.0 ns | 0.813× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 768 bits | 184.3 ns | 239.2 ns | 0.770× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 1024 bits | 259.9 ns | 362.8 ns | 0.716× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 2048 bits | 614.3 ns | 632.7 ns | 0.971× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 4096 bits | 1.8 µs | 2.0 µs | 0.885× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqr | 0.7 | 8192 bits | 4.2 µs | 6.3 µs | 0.665× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 256 bits | 195.7 ns | 305.6 ns | 0.640× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 512 bits | 432.9 ns | 405.1 ns | 1.069× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 768 bits | 695.9 ns | 690.1 ns | 1.008× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 1024 bits | 768.0 ns | 1.2 µs | 0.665× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 2048 bits | 3.4 µs | 3.2 µs | 1.066× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 4096 bits | 3.7 µs | 4.7 µs | 0.782× | 635 | 7/7 | MPFR 4.2.2; direct |
| sqrt | 1.23456789 | 8192 bits | 12.0 µs | 10.4 µs | 1.155× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 256 bits | 32.3 ns | 84.1 ns | 0.383× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 512 bits | 24.5 ns | 45.5 ns | 0.539× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 768 bits | 31.4 ns | 67.1 ns | 0.468× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 1024 bits | 28.7 ns | 61.9 ns | 0.463× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 2048 bits | 40.6 ns | 118.3 ns | 0.344× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 4096 bits | 37.5 ns | 227.0 ns | 0.165× | 635 | 7/7 | MPFR 4.2.2; direct |
| sub | 0.7, 0.7 | 8192 bits | 51.2 ns | 659.6 ns | 0.078× | 635 | 7/7 | MPFR 4.2.2; direct |
| submul | 0.7, 0.7, 0.7 | 256 bits | 146.4 ns | 186.6 ns | 0.784× | 635 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 512 bits | 269.2 ns | 227.9 ns | 1.181× | 635 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 768 bits | 365.0 ns | 397.4 ns | 0.919× | 635 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 1024 bits | 411.5 ns | 490.8 ns | 0.838× | 635 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 2048 bits | 1.0 µs | 1.4 µs | 0.727× | 635 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 4096 bits | 1.8 µs | 3.5 µs | 0.499× | 635 | 7/7 | MPFR 4.2.2; composition |
| submul | 0.7, 0.7, 0.7 | 8192 bits | 5.1 µs | 9.7 µs | 0.530× | 635 | 7/7 | MPFR 4.2.2; composition |
| tan | 0.7 | 256 bits | 3.1 µs | 4.3 µs | 0.712× | 635 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 512 bits | 6.6 µs | 9.7 µs | 0.676× | 635 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 768 bits | 11.1 µs | 16.7 µs | 0.664× | 635 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 1024 bits | 16.5 µs | 16.7 µs | 0.989× | 635 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 2048 bits | 61.9 µs | 99.6 µs | 0.622× | 635 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 4096 bits | 151.7 µs | 233.0 µs | 0.651× | 635 | 7/7 | MPFR 4.2.2; direct |
| tan | 0.7 | 8192 bits | 653.4 µs | 963.7 µs | 0.678× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 256 bits | 2.9 µs | 3.4 µs | 0.870× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 512 bits | 6.8 µs | 8.0 µs | 0.846× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 768 bits | 11.5 µs | 13.8 µs | 0.832× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 1024 bits | 14.6 µs | 16.4 µs | 0.889× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 2048 bits | 58.7 µs | 116.1 µs | 0.506× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 4096 bits | 173.5 µs | 251.8 µs | 0.689× | 635 | 7/7 | MPFR 4.2.2; direct |
| tanh | 0.7 | 8192 bits | 564.9 µs | 689.8 µs | 0.819× | 635 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 256 bits | 94.8 µs | 1.027 ms | 0.092× | 635 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 512 bits | 101.4 µs | 5.542 ms | 0.018× | 635 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 768 bits | 159.0 µs | 11.767 ms | 0.014× | 635 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 1024 bits | 235.1 µs | 23.191 ms | 0.010× | 645 | 31/31 | MPFR 4.2.2; direct |
| zeta | 2.345 | 2048 bits | 581.2 µs | 140.201 ms | 0.004× | 635 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 4096 bits | 1.743 ms | 946.506 ms | 0.002× | 635 | 7/7 | MPFR 4.2.2; direct |
| zeta | 2.345 | 8192 bits | 6.282 ms | 6.153 s | 0.001× | 649 | 7/7 | MPFR 4.2.2; direct |

### Native Number complex compared with MPC

| Operation | Inputs | Precision | MARS | MPC | MARS/MPC | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| acos | 0.7+0.125i | 256 bits | 12.8 µs | 74.4 µs | 0.172× | 635 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 512 bits | 25.5 µs | 116.4 µs | 0.219× | 635 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 768 bits | 32.2 µs | 165.3 µs | 0.195× | 635 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 1024 bits | 61.9 µs | 92.2 µs | 0.671× | 635 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 2048 bits | 158.1 µs | 232.6 µs | 0.680× | 635 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 4096 bits | 402.1 µs | 577.0 µs | 0.697× | 635 | 7/7 | MPC 1.3.1; direct |
| acos | 0.7+0.125i | 8192 bits | 1.696 ms | 2.320 ms | 0.731× | 635 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 256 bits | 12.4 µs | 52.4 µs | 0.236× | 635 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 512 bits | 22.4 µs | 99.3 µs | 0.225× | 635 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 768 bits | 29.0 µs | 110.4 µs | 0.263× | 635 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 1024 bits | 54.1 µs | 102.3 µs | 0.529× | 635 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 2048 bits | 141.4 µs | 424.8 µs | 0.333× | 635 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 4096 bits | 470.6 µs | 546.8 µs | 0.861× | 635 | 7/7 | MPC 1.3.1; direct |
| acosh | 2.345+0.125i | 8192 bits | 1.477 ms | 1.638 ms | 0.902× | 635 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 256 bits | 126.0 ns | 150.6 ns | 0.837× | 635 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 512 bits | 149.3 ns | 147.5 ns | 1.012× | 635 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 768 bits | 135.2 ns | 195.2 ns | 0.692× | 635 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 1024 bits | 130.9 ns | 252.9 ns | 0.518× | 635 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 2048 bits | 145.0 ns | 394.0 ns | 0.368× | 635 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 4096 bits | 226.3 ns | 886.1 ns | 0.255× | 635 | 7/7 | MPC 1.3.1; direct |
| add | 0.7+0.125i, 0.7+0.125i | 8192 bits | 235.2 ns | 1.5 µs | 0.159× | 635 | 7/7 | MPC 1.3.1; direct |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 517.0 ns | 669.9 ns | 0.772× | 635 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 571.3 ns | 826.0 ns | 0.692× | 635 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 675.6 ns | 1.5 µs | 0.454× | 635 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 912.5 ns | 2.7 µs | 0.332× | 635 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.6 µs | 3.9 µs | 0.420× | 635 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.4 µs | 6.9 µs | 0.502× | 635 | 7/7 | MPC 1.3.1; composition |
| addmul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 8192 bits | 33.6 µs | 20.0 µs | 1.680× | 635 | 7/7 | MPC 1.3.1; composition |
| asin | 0.7+0.125i | 256 bits | 11.1 µs | 77.3 µs | 0.144× | 635 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 512 bits | 21.3 µs | 106.3 µs | 0.201× | 635 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 768 bits | 31.2 µs | 133.7 µs | 0.233× | 635 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 1024 bits | 56.3 µs | 406.3 µs | 0.139× | 635 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 2048 bits | 129.2 µs | 405.6 µs | 0.319× | 635 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 4096 bits | 400.9 µs | 1.256 ms | 0.319× | 635 | 7/7 | MPC 1.3.1; direct |
| asin | 0.7+0.125i | 8192 bits | 1.859 ms | 1.637 ms | 1.135× | 635 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 256 bits | 15.9 µs | 64.0 µs | 0.248× | 635 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 512 bits | 23.6 µs | 111.9 µs | 0.211× | 635 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 768 bits | 43.8 µs | 135.1 µs | 0.324× | 635 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 1024 bits | 78.1 µs | 152.1 µs | 0.513× | 635 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 2048 bits | 158.0 µs | 421.7 µs | 0.375× | 635 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 4096 bits | 777.2 µs | 1.316 ms | 0.591× | 635 | 7/7 | MPC 1.3.1; direct |
| asinh | 0.7+0.125i | 8192 bits | 1.357 ms | 1.916 ms | 0.708× | 635 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 256 bits | 12.9 µs | 55.6 µs | 0.233× | 635 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 512 bits | 18.7 µs | 101.8 µs | 0.183× | 635 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 768 bits | 35.7 µs | 126.2 µs | 0.283× | 635 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 1024 bits | 48.6 µs | 236.0 µs | 0.206× | 635 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 2048 bits | 134.4 µs | 447.8 µs | 0.300× | 635 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 4096 bits | 505.7 µs | 1.269 ms | 0.399× | 635 | 7/7 | MPC 1.3.1; direct |
| atan | 0.7+0.125i | 8192 bits | 1.419 ms | 3.556 ms | 0.399× | 635 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 256 bits | 10.7 µs | 58.0 µs | 0.184× | 635 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 512 bits | 16.6 µs | 82.3 µs | 0.202× | 635 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 768 bits | 31.4 µs | 127.2 µs | 0.247× | 635 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 1024 bits | 39.7 µs | 164.9 µs | 0.241× | 635 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 2048 bits | 130.8 µs | 404.5 µs | 0.323× | 635 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 4096 bits | 436.4 µs | 1.198 ms | 0.364× | 635 | 7/7 | MPC 1.3.1; direct |
| atanh | 0.7+0.125i | 8192 bits | 1.416 ms | 3.910 ms | 0.362× | 635 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 256 bits | 71.3 ns | 112.8 ns | 0.633× | 635 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 512 bits | 271.3 ns | 126.9 ns | 2.137× | 635 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 768 bits | 64.3 ns | 86.8 ns | 0.741× | 635 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 1024 bits | 112.9 ns | 159.5 ns | 0.708× | 635 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 2048 bits | 86.5 ns | 266.1 ns | 0.325× | 635 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 4096 bits | 103.7 ns | 508.0 ns | 0.204× | 635 | 7/7 | MPC 1.3.1; direct |
| conj | 0.7+0.125i | 8192 bits | 147.8 ns | 987.2 ns | 0.150× | 635 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 256 bits | 7.9 µs | 26.4 µs | 0.298× | 635 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 512 bits | 10.1 µs | 17.1 µs | 0.589× | 635 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 768 bits | 16.6 µs | 29.0 µs | 0.571× | 635 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 1024 bits | 29.1 µs | 42.9 µs | 0.678× | 635 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 2048 bits | 76.2 µs | 150.3 µs | 0.507× | 635 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 4096 bits | 256.3 µs | 605.3 µs | 0.423× | 635 | 7/7 | MPC 1.3.1; direct |
| cos | 0.7+0.125i | 8192 bits | 731.4 µs | 1.218 ms | 0.600× | 635 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 256 bits | 6.0 µs | 9.0 µs | 0.669× | 635 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 512 bits | 12.0 µs | 16.9 µs | 0.713× | 635 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 768 bits | 15.9 µs | 23.8 µs | 0.668× | 635 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 1024 bits | 24.1 µs | 100.8 µs | 0.239× | 635 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 2048 bits | 76.1 µs | 104.2 µs | 0.731× | 635 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 4096 bits | 279.3 µs | 385.1 µs | 0.725× | 635 | 7/7 | MPC 1.3.1; direct |
| cosh | 0.7+0.125i | 8192 bits | 663.6 µs | 1.149 ms | 0.577× | 635 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 256 bits | 712.8 ns | 7.5 µs | 0.095× | 635 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 512 bits | 1.0 µs | 12.0 µs | 0.087× | 635 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 768 bits | 1.6 µs | 18.0 µs | 0.092× | 635 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 1024 bits | 1.2 µs | 23.2 µs | 0.050× | 635 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 2048 bits | 5.1 µs | 50.2 µs | 0.101× | 635 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 4096 bits | 13.0 µs | 123.8 µs | 0.105× | 635 | 7/7 | MPC 1.3.1; direct |
| div | 0.7+0.125i, 0.7+0.125i | 8192 bits | 52.2 µs | 470.9 µs | 0.111× | 635 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 256 bits | 6.9 µs | 12.7 µs | 0.540× | 635 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 512 bits | 12.7 µs | 30.6 µs | 0.416× | 635 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 768 bits | 19.1 µs | 44.4 µs | 0.430× | 635 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 1024 bits | 28.9 µs | 67.4 µs | 0.429× | 635 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 2048 bits | 63.7 µs | 200.2 µs | 0.318× | 635 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 4096 bits | 200.6 µs | 915.2 µs | 0.219× | 635 | 7/7 | MPC 1.3.1; direct |
| exp | 1.23456789+0.125i | 8192 bits | 682.0 µs | 2.225 ms | 0.306× | 635 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 256 bits | 973.1 ns | 2.6 µs | 0.373× | 635 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 512 bits | 1.5 µs | 3.6 µs | 0.429× | 635 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 768 bits | 1.4 µs | 2.9 µs | 0.502× | 635 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 1024 bits | 1.8 µs | 3.3 µs | 0.552× | 635 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 2048 bits | 3.9 µs | 6.0 µs | 0.648× | 635 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 4096 bits | 10.0 µs | 12.9 µs | 0.773× | 635 | 7/7 | MPC 1.3.1; direct |
| inv | 0.7+0.125i | 8192 bits | 31.9 µs | 38.9 µs | 0.821× | 635 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 256 bits | 11.7 µs | 34.0 µs | 0.345× | 635 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 512 bits | 18.1 µs | 49.1 µs | 0.368× | 635 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 768 bits | 29.7 µs | 77.3 µs | 0.384× | 635 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 1024 bits | 42.4 µs | 87.3 µs | 0.486× | 635 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 2048 bits | 123.1 µs | 224.5 µs | 0.548× | 635 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 4096 bits | 500.9 µs | 695.9 µs | 0.720× | 635 | 7/7 | MPC 1.3.1; direct |
| lg | 2.345678+0.125i | 8192 bits | 1.914 ms | 3.051 ms | 0.627× | 635 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 256 bits | 10.5 µs | 23.3 µs | 0.451× | 635 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 512 bits | 15.2 µs | 38.4 µs | 0.395× | 635 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 768 bits | 28.7 µs | 65.7 µs | 0.437× | 635 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 1024 bits | 54.2 µs | 82.3 µs | 0.659× | 635 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 2048 bits | 154.1 µs | 163.1 µs | 0.945× | 635 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 4096 bits | 501.9 µs | 582.8 µs | 0.861× | 635 | 7/7 | MPC 1.3.1; direct |
| ln | 2.345678+0.125i | 8192 bits | 1.597 ms | 1.842 ms | 0.867× | 635 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 256 bits | 10.2 µs | 23.5 µs | 0.432× | 635 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 512 bits | 15.8 µs | 34.3 µs | 0.462× | 635 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 768 bits | 54.6 µs | 46.0 µs | 1.187× | 635 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 1024 bits | 62.7 µs | 88.7 µs | 0.707× | 635 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 2048 bits | 223.5 µs | 222.2 µs | 1.006× | 635 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 4096 bits | 441.4 µs | 558.6 µs | 0.790× | 635 | 7/7 | MPC 1.3.1; direct |
| log | 2.345678+0.125i | 8192 bits | 1.523 ms | 1.782 ms | 0.855× | 635 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 256 bits | 9.4 µs | 29.5 µs | 0.320× | 635 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 512 bits | 17.2 µs | 49.6 µs | 0.346× | 635 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 768 bits | 34.1 µs | 63.5 µs | 0.536× | 635 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 1024 bits | 53.1 µs | 117.4 µs | 0.452× | 635 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 2048 bits | 162.4 µs | 253.3 µs | 0.641× | 635 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 4096 bits | 445.9 µs | 699.8 µs | 0.637× | 635 | 7/7 | MPC 1.3.1; direct |
| log10 | 2.345678+0.125i | 8192 bits | 1.504 ms | 2.248 ms | 0.669× | 635 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 256 bits | 402.9 ns | 407.2 ns | 0.989× | 635 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 512 bits | 413.6 ns | 745.7 ns | 0.555× | 635 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 768 bits | 590.8 ns | 1.2 µs | 0.497× | 635 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 1024 bits | 728.5 ns | 2.5 µs | 0.293× | 635 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 2048 bits | 1.9 µs | 5.2 µs | 0.378× | 635 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 4096 bits | 2.9 µs | 7.0 µs | 0.419× | 635 | 7/7 | MPC 1.3.1; direct |
| mul | 0.7+0.125i, 0.7+0.125i | 8192 bits | 12.2 µs | 18.7 µs | 0.650× | 635 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 256 bits | 57.7 ns | 101.1 ns | 0.571× | 635 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 512 bits | 63.9 ns | 96.7 ns | 0.660× | 635 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 768 bits | 70.1 ns | 98.6 ns | 0.711× | 635 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 1024 bits | 241.1 ns | 423.1 ns | 0.570× | 635 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 2048 bits | 69.2 ns | 224.8 ns | 0.308× | 635 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 4096 bits | 115.9 ns | 550.6 ns | 0.210× | 635 | 7/7 | MPC 1.3.1; direct |
| neg | 0.7+0.125i | 8192 bits | 139.2 ns | 1.0 µs | 0.138× | 635 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 256 bits | 26.2 µs | 42.0 µs | 0.624× | 635 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 512 bits | 43.4 µs | 79.9 µs | 0.543× | 635 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 768 bits | 64.3 µs | 122.9 µs | 0.523× | 635 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 1024 bits | 85.5 µs | 149.9 µs | 0.570× | 635 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 2048 bits | 212.2 µs | 538.0 µs | 0.394× | 635 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 4096 bits | 1.272 ms | 2.030 ms | 0.626× | 635 | 7/7 | MPC 1.3.1; direct |
| pow | 1.23456789+0.125i, 3.5+0.125i | 8192 bits | 4.237 ms | 6.461 ms | 0.656× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 256 bits | 1.1 µs | 2.0 µs | 0.555× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 512 bits | 1.6 µs | 2.5 µs | 0.630× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 768 bits | 1.7 µs | 3.5 µs | 0.499× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 1024 bits | 2.5 µs | 3.6 µs | 0.703× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 2048 bits | 13.8 µs | 19.8 µs | 0.698× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 4096 bits | 11.8 µs | 24.5 µs | 0.481× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_int | 1.23456789+0.125i, 3 | 8192 bits | 42.4 µs | 53.0 µs | 0.801× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 256 bits | 1.1 µs | 1.6 µs | 0.661× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 512 bits | 1.5 µs | 2.6 µs | 0.600× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 768 bits | 2.0 µs | 3.6 µs | 0.540× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 1024 bits | 2.4 µs | 3.9 µs | 0.622× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 2048 bits | 5.9 µs | 8.4 µs | 0.705× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 4096 bits | 13.2 µs | 21.6 µs | 0.612× | 635 | 7/7 | MPC 1.3.1; direct |
| pow_integer | 1.23456789+0.125i, 3 | 8192 bits | 43.3 µs | 58.7 µs | 0.737× | 635 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 256 bits | 5.6 µs | 18.0 µs | 0.309× | 635 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 512 bits | 12.1 µs | 19.6 µs | 0.617× | 635 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 768 bits | 25.9 µs | 59.2 µs | 0.438× | 635 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 1024 bits | 27.4 µs | 47.8 µs | 0.574× | 635 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 2048 bits | 155.4 µs | 315.5 µs | 0.492× | 635 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 4096 bits | 238.4 µs | 749.0 µs | 0.318× | 635 | 7/7 | MPC 1.3.1; direct |
| sin | 0.567+0.125i | 8192 bits | 637.6 µs | 1.576 ms | 0.405× | 635 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 256 bits | 6.2 µs | 9.5 µs | 0.653× | 635 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 512 bits | 11.7 µs | 16.3 µs | 0.723× | 635 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 768 bits | 17.4 µs | 26.8 µs | 0.647× | 635 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 1024 bits | 23.8 µs | 96.8 µs | 0.246× | 635 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 2048 bits | 70.7 µs | 88.3 µs | 0.801× | 635 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 4096 bits | 206.8 µs | 355.2 µs | 0.582× | 635 | 7/7 | MPC 1.3.1; direct |
| sinh | 0.7+0.125i | 8192 bits | 748.9 µs | 1.277 ms | 0.586× | 635 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 256 bits | 369.8 ns | 705.1 ns | 0.525× | 635 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 512 bits | 414.8 ns | 921.6 ns | 0.450× | 635 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 768 bits | 531.7 ns | 1.2 µs | 0.450× | 635 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 1024 bits | 509.2 ns | 1.1 µs | 0.457× | 635 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 2048 bits | 928.6 ns | 2.1 µs | 0.453× | 635 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 4096 bits | 2.5 µs | 6.6 µs | 0.380× | 635 | 7/7 | MPC 1.3.1; direct |
| sqr | 0.7+0.125i | 8192 bits | 7.3 µs | 14.2 µs | 0.516× | 635 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 256 bits | 1.3 µs | 1.3 µs | 0.979× | 635 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 512 bits | 2.2 µs | 2.5 µs | 0.898× | 635 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 768 bits | 2.3 µs | 3.1 µs | 0.761× | 635 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 1024 bits | 2.5 µs | 3.4 µs | 0.736× | 635 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 2048 bits | 5.5 µs | 6.7 µs | 0.817× | 635 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 4096 bits | 14.5 µs | 15.8 µs | 0.920× | 635 | 7/7 | MPC 1.3.1; direct |
| sqrt | 1.23456789+0.125i | 8192 bits | 41.0 µs | 46.0 µs | 0.893× | 635 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 256 bits | 96.6 ns | 104.6 ns | 0.924× | 635 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 512 bits | 114.6 ns | 104.0 ns | 1.102× | 635 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 768 bits | 113.9 ns | 148.0 ns | 0.770× | 635 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 1024 bits | 106.1 ns | 171.3 ns | 0.619× | 635 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 2048 bits | 107.1 ns | 760.3 ns | 0.141× | 635 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 4096 bits | 104.5 ns | 602.9 ns | 0.173× | 635 | 7/7 | MPC 1.3.1; direct |
| sub | 0.7+0.125i, 0.7+0.125i | 8192 bits | 128.5 ns | 1.3 µs | 0.096× | 635 | 7/7 | MPC 1.3.1; direct |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 256 bits | 545.1 ns | 694.5 ns | 0.785× | 635 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 512 bits | 531.1 ns | 915.3 ns | 0.580× | 635 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 768 bits | 669.4 ns | 1.5 µs | 0.454× | 635 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 1024 bits | 914.4 ns | 2.3 µs | 0.395× | 635 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 2048 bits | 2.0 µs | 3.6 µs | 0.557× | 635 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 4096 bits | 3.2 µs | 6.8 µs | 0.472× | 635 | 7/7 | MPC 1.3.1; composition |
| submul | 0.7+0.125i, 0.7+0.125i, 0.7+0.125i | 8192 bits | 11.6 µs | 17.9 µs | 0.649× | 635 | 7/7 | MPC 1.3.1; composition |
| tan | 0.7+0.125i | 256 bits | 7.9 µs | 26.9 µs | 0.294× | 635 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 512 bits | 12.5 µs | 21.4 µs | 0.583× | 635 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 768 bits | 17.6 µs | 32.6 µs | 0.539× | 635 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 1024 bits | 32.8 µs | 57.7 µs | 0.569× | 635 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 2048 bits | 89.0 µs | 155.8 µs | 0.571× | 635 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 4096 bits | 270.7 µs | 466.8 µs | 0.580× | 635 | 7/7 | MPC 1.3.1; direct |
| tan | 0.7+0.125i | 8192 bits | 683.7 µs | 1.158 ms | 0.591× | 635 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 256 bits | 11.4 µs | 35.0 µs | 0.325× | 635 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 512 bits | 12.4 µs | 34.2 µs | 0.364× | 635 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 768 bits | 18.5 µs | 79.2 µs | 0.233× | 635 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 1024 bits | 30.8 µs | 51.9 µs | 0.593× | 635 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 2048 bits | 136.3 µs | 156.4 µs | 0.871× | 635 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 4096 bits | 284.4 µs | 456.2 µs | 0.623× | 635 | 7/7 | MPC 1.3.1; direct |
| tanh | 0.7+0.125i | 8192 bits | 746.3 µs | 1.235 ms | 0.604× | 635 | 7/7 | MPC 1.3.1; direct |

### Native Number integers compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">-9712853409152031141207811585727780469484705121206232579607434236969009533618825<br/>97201918971499157056640605432269691427807258223374967278846596194834524005116336<br/>17514882293623272276764857474830401626415841035971458657442133370777607803464071<br/>101158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 17.4 ns | 42.4 ns | 0.410× | 635 | 7/7 | GMP 6.3.0; direct |
| add | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 40.3 ns | 65.0 ns | 0.619× | 635 | 7/7 | GMP 6.3.0; direct |
| addmul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 68.3 ns | 86.3 ns | 0.792× | 635 | 7/7 | GMP 6.3.0; composition |
| bit_and | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 26.0 ns | 40.7 ns | 0.639× | 635 | 7/7 | GMP 6.3.0; direct |
| bit_not | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 45.3 ns | 75.4 ns | 0.601× | 635 | 7/7 | GMP 6.3.0; composition |
| bit_or | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 58.2 ns | 45.2 ns | 1.287× | 635 | 7/7 | GMP 6.3.0; direct |
| bit_xor | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 37.9 ns | 58.7 ns | 0.645× | 635 | 7/7 | GMP 6.3.0; direct |
| div | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 417.4 ns | 214.2 ns | 1.948× | 635 | 7/7 | GMP 6.3.0; direct |
| divexact | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>340282366920938463463374607431768211454</span> | Exact | 157.2 ns | 268.0 ns | 0.586× | 635 | 7/7 | GMP 6.3.0; direct |
| divmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 312.2 ns | 329.5 ns | 0.948× | 635 | 7/7 | GMP 6.3.0; direct |
| divmod_round | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>0</span> | Exact | 335.1 ns | 345.7 ns | 0.969× | 635 | 7/7 | GMP 6.3.0; direct |
| factorial | 5000 | Exact | 127.1 µs | 147.9 µs | 0.859× | 635 | 7/7 | GMP 6.3.0; direct |
| fibonacci | 10000 | Exact | 5.0 µs | 7.0 µs | 0.716× | 635 | 7/7 | GMP 6.3.0; direct |
| gcd | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 2.6 µs | 3.9 µs | 0.665× | 635 | 7/7 | GMP 6.3.0; direct |
| gcdext | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.8 µs | 3.5 µs | 1.084× | 635 | 7/7 | GMP 6.3.0; direct |
| is_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 57.5 µs | 557.3 µs | 0.103× | 635 | 7/7 | GMP 6.3.0; direct |
| lcm | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 3.1 µs | 3.7 µs | 0.852× | 635 | 7/7 | GMP 6.3.0; direct |
| mod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 340.3 ns | 262.6 ns | 1.296× | 635 | 7/7 | GMP 6.3.0; direct |
| mul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 173.3 ns | 206.4 ns | 0.840× | 635 | 7/7 | GMP 6.3.0; direct |
| neg | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 23.1 ns | 40.7 ns | 0.568× | 635 | 7/7 | GMP 6.3.0; direct |
| next_prime | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 7.957 ms | 5.805 ms | 1.371× | 635 | 7/7 | GMP 6.3.0; direct |
| pow | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.1 µs | 2.7 µs | 0.767× | 635 | 7/7 | GMP 6.3.0; direct |
| pow_int | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>5</span> | Exact | 2.2 µs | 3.2 µs | 0.683× | 635 | 7/7 | GMP 6.3.0; direct |
| powmod | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>68647976601306097149819007990813932172694353001433054093944634591855431833976560<br/>52122559640661454554977296311391480858037121987999716643812574028291115057151</span> | Exact | 70.0 µs | 133.6 µs | 0.524× | 635 | 7/7 | GMP 6.3.0; direct |
| shl | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 39.3 ns | 72.6 ns | 0.541× | 635 | 7/7 | GMP 6.3.0; direct |
| shr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>257</span> | Exact | 27.5 ns | 46.0 ns | 0.597× | 635 | 7/7 | GMP 6.3.0; direct |
| sqr | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776</span> | Exact | 185.0 ns | 272.8 ns | 0.678× | 635 | 7/7 | GMP 6.3.0; direct |
| sub | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662</span> | Exact | 36.3 ns | 79.6 ns | 0.456× | 635 | 7/7 | GMP 6.3.0; direct |
| submul | <span style="display:inline-block;width:80ch;max-width:100%;white-space:normal;overflow-wrap:anywhere">97128534091520311412078115857277804694847051212062325796074342369690095336188259<br/>72019189714991570566406054322696914278072582233749672788465961948345240051163361<br/>75148822936232722767648574748304016264158410359714586574421333707776078034640711<br/>01158385124186229995073045427448918227959893082282919863982307657776, <br/>12498846048367045926370716602609982839721641429222959125376462582674869403443996<br/>972648628699047686839582654905384579341977328653591547736951147466435189662, <br/>5</span> | Exact | 86.0 ns | 75.9 ns | 1.134× | 635 | 7/7 | GMP 6.3.0; composition |

### Native Number fractions compared with GMP

| Operation | Inputs | Precision | MARS | GMP | MARS/GMP | Run | Samples (MARS/reference) | Reference |
|---|---|---:|---:|---:|---:|---:|---:|---|
| abs | $\frac{\begin{array}{l}\text{-9712853409152031141207811585727780469484705121206232579607434236969009533618825} \\ \text{97201918971499157056640605432269691427807258223374967278846596194834524005116336} \\ \text{17514882293623272276764857474830401626415841035971458657442133370777607803464071} \\ \text{101158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 28.1 ns | 127.6 ns | 0.220× | 635 | 7/7 | GMP 6.3.0; direct |
| add | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.2 µs | 4.3 µs | 0.740× | 635 | 7/7 | GMP 6.3.0; direct |
| addmul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 3.6 µs | 4.9 µs | 0.735× | 635 | 7/7 | GMP 6.3.0; composition |
| div | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 4.8 µs | 6.6 µs | 0.726× | 635 | 7/7 | GMP 6.3.0; direct |
| inv | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 33.5 ns | 115.5 ns | 0.290× | 635 | 7/7 | GMP 6.3.0; direct |
| mul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 2.4 µs | 2.8 µs | 0.846× | 635 | 7/7 | GMP 6.3.0; direct |
| neg | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 27.0 ns | 117.2 ns | 0.231× | 635 | 7/7 | GMP 6.3.0; direct |
| pow | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 3.1 µs | 4.5 µs | 0.685× | 635 | 7/7 | GMP 6.3.0; direct |
| pow_int | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>5 | Exact | 3.0 µs | 3.9 µs | 0.771× | 635 | 7/7 | GMP 6.3.0; direct |
| sqr | $\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$ | Exact | 310.7 ns | 488.3 ns | 0.636× | 635 | 7/7 | GMP 6.3.0; direct |
| sub | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$ | Exact | 3.2 µs | 4.5 µs | 0.726× | 635 | 7/7 | GMP 6.3.0; direct |
| submul | **Input 1**<br/>$\frac{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}{\begin{array}{l}\text{68647976601306097149819007990813932172694353001433054093944634591855431833976560} \\ \text{52122559640661454554977296311391480858037121987999716643812574028291115057151}\end{array}}$<br/><br/>**Input 2**<br/>$\frac{\begin{array}{l}\text{12498846048367045926370716602609982839721641429222959125376462582674869403443996} \\ \text{972648628699047686839582654905384579341977328653591547736951147466435189662}\end{array}}{\begin{array}{l}\text{97128534091520311412078115857277804694847051212062325796074342369690095336188259} \\ \text{72019189714991570566406054322696914278072582233749672788465961948345240051163361} \\ \text{75148822936232722767648574748304016264158410359714586574421333707776078034640711} \\ \text{01158385124186229995073045427448918227959893082282919863982307657776}\end{array}}$<br/><br/>**Input 3**<br/>5 | Exact | 4.8 µs | 6.1 µs | 0.774× | 635 | 7/7 | GMP 6.3.0; composition |

### Comparison run provenance

Each row above uses both timings from its stated run. Source fingerprints identify the builds measured; older observations remain historical evidence, not a claim about unmeasured builds.

| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |
|---:|---|---|---|---|
| 635 | 2027-01-01T17:29:08.168Z | `58e68cad80033befe60b5843481c0f3db54da611ec60d991d374cfb3bb8e2837` | `adff2a4a9b4e9ef72b066f91092a4fa97714cceea52f6c7d999e024936fb2e18` | `8ba2a68fdeccb82b2165fef00d00ff0d534f2fcc1d58258816756e8d67f6f0f7` |
| 645 | 2027-01-01T17:53:44.423Z | `58e68cad80033befe60b5843481c0f3db54da611ec60d991d374cfb3bb8e2837` | `adff2a4a9b4e9ef72b066f91092a4fa97714cceea52f6c7d999e024936fb2e18` | `8ba2a68fdeccb82b2165fef00d00ff0d534f2fcc1d58258816756e8d67f6f0f7` |
| 649 | 2027-01-01T17:54:10.363Z | `58e68cad80033befe60b5843481c0f3db54da611ec60d991d374cfb3bb8e2837` | `adff2a4a9b4e9ef72b066f91092a4fa97714cceea52f6c7d999e024936fb2e18` | `8ba2a68fdeccb82b2165fef00d00ff0d534f2fcc1d58258816756e8d67f6f0f7` |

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

Earlier compiler experiments found `qfloat` `Ei`/`E1` regressions with
`-march=native -mtune=native`, while the tested `-O2` and `-O2 -flto` builds
passed. The current public qfloat and qcomplex objects use the root Makefile's
`RELEASE_OPT_FLAGS` setting, defaulting to `-O2`; native Number numerical
objects have a separate `-O3` rule. See the [platform notes](qfloat.md#platform-notes).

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
