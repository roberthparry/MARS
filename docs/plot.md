# Native SVG plots

Include `plot-t.h` for the opaque `plot_t` class. It copies height grids, measured points or
[`sampler_t`](sampler.md) results into a scene, then generates a complete SVG
image **in memory** as a `string_t`. No plotting library, temporary file,
external process, browser mathematics or JavaScript renderer is required.

Adaptive curves supplied through the [sampler](sampler.md) refine the largest
estimated discrepancy relative to tolerance first across the complete parameter
range. Rendering receives ordered points and explicit gaps; it does not reorder
refinement work or reinterpret the sampled mathematics.

Curve series have individual clipped SVG windows. A client can temporarily
translate the rendered series during a drag without painting over axis labels;
freshly sampled data is still required to fill newly exposed parts of the domain.
Native `data-plot-pan-axis` groups keep ticks, labels, grid lines and zero guides
aligned during that translation. Their `data-plot-pan-position` metadata lets
the client hide groups outside the drawing rectangle without parsing tick text.

## API

`schematic_impulses` optionally draws uniformly thin, equal-height stems with
dotted tips. It omits numerical vertical ticks; coordinates and
weights remain in hover titles. Callers provide
a zero-to-one vertical viewport. This is suitable for pure impulse spectra, not
plots comparing weights against an ordinary curve.

`PLOT_IMPULSES` interprets each point as a support coordinate and signed impulse
weight. It draws a thin stem from zero with a dotted tip and a weight tooltip; this is not a finite
height assigned to a Dirac delta. Automatic bounds include zero and every finite
impulse weight even when robust curve scaling is enabled. Manual bounds still
clip the stems. Automatic impulse ranges include a small vertical margin so
tips remain inside the frame;
sub-pixel stems are omitted from drawing, without changing the stored weights.
Use separate series for real and imaginary weights.

| API | Behaviour |
| --- | --- |
| `plot_options_default()` | 800 × 500 pixels, one million points, 32 series, grid and legend enabled. |
| `plot_new(options)` | Copy settings and UTF-8 title/axis labels; NULL selects defaults. |
| `plot_add_points(plot, points, count, name, style, colour)` | Atomically copy a non-empty measured series. |
| `plot_add_sampler(plot, samples, name, style, colour)` | Copy sample coordinates and explicit gap markers. |
| `plot_set_surface(plot, x, columns, y, rows, z)` | Copy one row-major height grid into an empty scene. |
| `plot_set_mesh(plot, x, y, z, count)` | Copy independent triangles, permitting multiple heights at the same horizontal coordinates. |
| `plot_set_segments(plot, x, y, z, count)` | Copy independent pairs of vertices as a three-dimensional space curve, preserving domain breaks. |
| `plot_set_surface_facets(plot, x, y, z, count)` | Attach refined drawing triangles to a height grid without reweighting its robust range statistics. |
| `plot_shade_interval(plot, lower, upper)` | Shade line series between the curve and zero inside an oriented real interval, including infinite limits, preserving gaps. |
| `plot_set_height_bounds(plot, minimum, maximum)` | Clip a surface to an explicit height interval. |
| `plot_include_height(plot, height)` | Include a located finite turning-point height in automatic surface bounds without changing the mesh. |
| `plot_set_bounds(plot, xmin, xmax, ymin, ymax)` | Copy an explicit finite real increasing viewport. |
| `plot_auto_bounds(plot)` | Restore bounds derived from finite data. |
| `plot_series_count(plot)` | Inspect the number of copied series. |
| `plot_to_svg(plot)` | Return an independent complete SVG string; release with `string_free()`. |
| `plot_free(plot)` | Release the scene and its copies; NULL is harmless. |

`PLOT_LINES` connects adjacent finite points unless `break_before` is set.
`PLOT_POINTS` draws individual markers. A non-finite or complex coordinate breaks
a line and is omitted as a marker. Numeric 24-bit RGB colours prevent CSS or
markup injection. Styles use direct function dispatch. Series are traversed
once per bounds, copying or rendering stage, rather than searched by name.

`plot_set_mesh()` accepts finite real coordinate arrays whose length is a non-negative
multiple of three. Every consecutive triple forms an independent triangle; the
scene copies all vertices, subject to its point limit. Meshes use the same camera,
height clipping and depth ordering as height grids. Coordinate units
retain their proportions for both height grids and meshes under a uniform camera scale rather than being
stretched independently to fill the drawing rectangle. Explicit horizontal mesh
bounds set the camera frame: supply facets already clipped to that horizontal
domain. This permits volume samplers to preserve their chosen viewport.
For a zero-length mesh, the arrays may be null. Set both horizontal bounds and
height bounds before rendering. The empty viewport retains its axes and camera,
and displays a “No surface found in this view” notice rather than fabricated facets.

`plot_set_segments()` copies a positive, even number of finite real vertices.
Each pair is independent, so a sampler can omit connections across domain gaps.
Segments share the native equal-unit camera, axes and viewport clipping with
meshes, but render as lines rather than artificial narrow triangles. SVG carries
normalised segment endpoints for retained WebGL line rendering and vector export.
Segment scenes use a fixed enclosing-sphere camera fit, shared by their initial
SVG and interactive projection, so entering an interactive view does not change
the framing. Rotating the curve retains its apparent scale.

For two-dimensional scenes, `plot_options_t.equal_units` preserves equal physical
coordinate units by centring a proportionate drawing rectangle inside the card.
It defaults to false; complex-plane projections enable it to preserve angles
and circular geometry. Numerical coordinate ranges are not altered.
Axis titles follow this drawing rectangle: the vertical title is centred to the
left of its tick labels, including when equal-unit fitting adds margins.
The left margin reserves space for both the numeric ticks and the horizontal
vertical-axis title, so multiword titles do not lose their opening letters.
Title spacing accounts for narrow letters and spaces to avoid an oversized left margin.
Equal-unit views use balanced horizontal margins to centre the drawing rectangle.

`plot_set_surface_facets()` attaches one copied set of finite real triangle vertices
to an existing rectangular height grid. The positive vertex count must be divisible
by three and fit the remaining scene point budget. The caller supplies a complete,
conforming triangulation within the grid's horizontal domain; the renderer does not
construct or repair it. Invalid input leaves the scene unchanged. The grid retains
its horizontal bounds and explicit-surface identity. Its uniformly weighted samples
still determine robust height cropping; refined extrema extend the automatic range
only when that range was not trimmed. Explicit height limits always take precedence.

`plot_shade_interval()` adds signed shading and dashed interval markers to line
series. Automatic vertical limits include zero. Explicit viewport bounds still
win, and all shading is clipped before conversion to drawing coordinates. Reversed
limits reverse the positive/negative contribution colours. Infinite endpoints are
clipped to the viewport and do not receive finite-limit markers. Shading annotates
sampled segments; it is not a quadrature rule or a claim that an improper integral
converges. Discontinuities must be supplied as gaps by the sampler.

Inputs remain caller-owned and may be freed immediately after successful
insertion. SVG remains valid after the scene is destroyed. A failed insertion
leaves the existing scene unchanged. Protect mutable scenes externally if using
threads; the API does not change the underlying mathematical threading policy.

## Axes, precision and limits

Axes are linear. Automatic bounds cover finite points; a constant coordinate is
expanded by the greater of one unit or five per cent of its magnitude. An
explicit viewport clips line segments geometrically and omits outside markers.
The renderer draws solid bottom and left axes beside the tick labels, interior
dashed interior zero guides when visible, rounded decimal tick steps, optional subtle dashed
grid lines, plain-text labels and an in-plot legend, with the top and right
edges open. Grid lines on the viewport edges are omitted. Legend entries
that do not fit vertically are omitted. Long titles or labels can overlap:
this is not a general document-layout engine.

Tick steps are 1, 2, 2.5 or 5 times a power of ten, targeting about five
intervals. Grid lines follow those ticks, not arbitrary subdivisions of the
viewport.

Set `options.smart_y = true` to opt into a robust automatic vertical range.
Set `options.guard_gaps = true` to apply the same tail protection only when line
series contain explicit discontinuities or invalid points. This avoids fitting
extreme samples near asymptotes while retaining the full range of continuous
curves. It is a viewing heuristic, not a proof of unboundedness. Explicit manual
bounds override either policy. The default for this additional option is false.
The default remains Fit all: every finite sampled value contributes to the
bounds. Robust scaling takes at most one representative per horizontal bin
(129 bins per series), so dense adaptive clusters near poles do not dominate
the estimate. If the full Y span exceeds four times the 5th–95th percentile
span, it trims the tails to that central span plus 25 per cent padding.
Fewer than 20 representatives retain the full range. For a constant central
span, a small magnitude-based reference span permits isolated outliers to be cropped.
For derivative-assisted samplers, located stationary heights with resolved edges
on both sides are retained after trimming. This viewing heuristic may still crop
unresolved genuine peaks, not just singularities.
Clipping adds no visible annotation.
Explicit `plot_set_bounds()` overrides robust selection; recreating a scene
with `smart_y = false` restores Fit all. No data is discarded or changed.

Coordinates stay as `number_t` values through clipping, subtraction and normalisation;
only the resulting drawing fractions become doubles. Large offsets therefore
do not erase representable small differences. Exactly real coordinates held in a
complex backend also support decimal ticks; non-zero imaginary components remain
outside the real coordinate domain. Both axes always label ticks in
decimal notation, never as fractions, rounded to six significant digits. This
display rounding does not change the coordinates. Scientific exponents appear
as `×10` followed by superscript digits rather than `e` notation. Label conversion
uses multiprecision arithmetic, including for exact rational ticks and values
outside the double range. SVG coordinates use a thread-local C numeric locale,
restored on return, and three decimal places in drawing units.

Width is limited to 320–8192 pixels and height to 240–8192. Scene limits are
configurable and count gaps as well as valid points. Invalid arguments give
`EINVAL`, scene limits `E2BIG`, allocation failure `ENOMEM`, no finite points
`ENODATA`, and an unrepresentable range or clipping calculation `ERANGE`.
Finite off-screen samples, including values beyond the double range near poles,
are clipped before drawing conversion. Invisible markers and segments outside
the same viewport edge are omitted. Crossing segments retain their visible
intersection; explicit sampler gaps are never joined.

Each curve series carries its XML-escaped name in an SVG `title`, providing a
native hover tooltip even when the visible legend is disabled.
Set `plot_options_t.legend_box` to enclose the legend in a background panel with
coloured line samples (thin dotted-tip stems for impulse series). `legend_background` specifies its 24-bit RGB background
(white by default). The boxed legend is drawn after the curves so they do not
obscure its labels; unboxed legends remain the default.
Enable `legend_above` together with `legend_box` to reserve a separate strip above
the data rectangle instead. This keeps the legend clear of curves and impulses;
entries are bounded to retain at least half the available plotting height.
Curve SVG viewports also carry `data-x-min`, `data-x-max`, `data-y-min` and
`data-y-max` attributes for UI coordinate inspection. These are double-precision
approximations of the native bounds, not a replacement for native numerical data.
All text is XML-escaped; invalid XML control characters are rejected. SVG uses
no scripts, external resources, generated IDs or caller-supplied markup. Its
axis, grid and tick/axis-label colours are controlled by `axis_colour`,
`grid_colour` and `label_colour` in `plot_options_t`. These are validated
24-bit RGB values; defaults are muted slate tones. Series colours are independent,
with rounded two-pixel strokes. Set `x_label` and `y_label` to empty strings to
omit axis titles while retaining numerical ticks. All colours are embedded in
the SVG, so they survive copying and saving without an external stylesheet.

[`computation_run()`](computation.md) supplies optional cooperative stopping.
Copying, bounds and drawing each reserve work per visited point. Failure or
stopping returns no partial SVG. The caller may save the completed result using
the [file module](file.md); generating or displaying a plot requires no file.

The renderer supports two-dimensional lines and markers and rectangular height
surfaces, not logarithmic axes, histograms, raster export or a browser interaction engine. The
sampler's gap detection is heuristic, not a continuity guarantee.

## Height surfaces

`plot_set_surface(plot, x, columns, y, rows, z)` copies a rectangular height
grid into an empty scene. Both coordinate arrays must be finite, real and
strictly increasing, with at least two elements. Heights are row-major:
`z[row * columns + column]`. Non-real or non-finite heights leave holes;
cells touching a missing vertex are not drawn. Finite steep facets are retained;
the renderer does not infer discontinuities from their relative height changes.
Callers with a function evaluator must sample domain gaps before supplying heights.
Surface SVGs include approximate independent-axis bounds and perspective-correct
per-facet coordinate maps for inspection. The nine `data-uv` coefficients are
affine numerators; divide each by the shared three-coefficient
`data-uv-denominator` evaluated at the same screen point. These describe the rendered
mesh, not the exact function between samples; nearly edge-on facets may omit the
map. Consumers can resample a narrower domain without enlarging the SVG artwork.
A surface counts as one series
and cannot be mixed with curves, replaced, or given explicit 2-D bounds.

The vertex count is subject to `max_points`. Library defaults fit every finite
height. Set `options.smart_y = true` before creating the scene to crop extreme
height tails automatically, using the same padded 5th–95th percentile policy
as curves, with equal weight for each finite grid sample. This is a viewing
heuristic, not a determination of where the function diverges. Constant heights receive a padded vertical
range. Normalisation retains `number_t` precision before the configurable perspective
projection. Faces are depth-ordered and shaded blue, teal and gold by height.
Temporary solid-axis meshes use owned, per-render scratch storage that is freed
before returning, keeping the native calculation stack bounded even in a forked
worker whose memory limit prevents further stack growth.
Three adjoining edges of the outer coordinate frame carry the positive-direction
arrows, tick strokes and decimal scales, without an enclosing box. The edges form
one connected chain at their actual viewport corners. A shared native selector
retains two silhouette edges and chooses adjoining scales with useful projected
length and separation at their joins. This avoids folding a short depth scale back
over another axis; equally readable arrangements favour the lower-left outline.
Interactive views retain a readable exterior arrangement across small camera
movements, changing edges only when their placement or clearance becomes unsuitable.
When a face-on view hides a box-edge direction, its depth scale retains a connected joining edge.
Tick labels retain their true mathematical values;
the shared corners represent viewport bounds rather than a translated origin.
Labels use larger type, emphasised axis names and a dark outline for contrast. Native
label layout reserves clearance between numbers, including shared corners.
Every native surface retains its complete numerical tick catalogue. Each view
selects tick strokes from their projected spacing and perspective size, prioritising
zero and the outer values when crowded. Rotation and resizing can restore all
intermediate marks without resampling the surface.
Surface labels sit beside compact three-pixel ticks, with a 1.5-pixel gap at the reference
font size; ascent, descent and perspective scaling determine their anchors.
The camera reserves a compact border while allowing for long scientific labels.
The 3D plotting area sits slightly lower, with extra space above it to separate
arrowheads and axis names from the title; this allowance reduces in short viewports.
Numeric labels keep this gap even on short axes; labels that cannot fit are omitted
without removing their tick marks. Endpoint axis names can move to avoid collisions.
Curves also thin crowded tick labels.
The camera fits the visible facets and coordinate axes with space for the heading
and labels, rather than reserving empty projected bounding-box corners. This fit
scales both screen directions uniformly and preserves mesh proportions.
Margins account for long scientific labels. Sampled meshes can miss small holes,
poles or rapid oscillations; joining finite vertices is not a continuity
guarantee. No drawable cells gives `ENODATA`, except when a manual height interval
excludes all facets: that viewport still displays its axes.

`plot_set_height_bounds(plot, minimum, maximum)` sets an existing surface's height
viewport. Both bounds must be finite and real, with minimum strictly below maximum;
invalid arguments give `EINVAL` without changing the previous interval. Manual limits
override `smart_y`. Facets are geometrically intersected with the interval in native
precision before drawing conversion; out-of-range heights are not flattened into
artificial plateaus. Missing values remain holes. `plot_auto_bounds(plot)` restores
the scene's automatic policy without resampling or changing any data.

`plot_include_height(plot, height)` copies a finite real height that an external
native search has located. Repeated calls accumulate an advisory range included
in both automatic policies; manual height bounds still win. The rectangular mesh
is unchanged. Non-real/non-finite heights or a scene without a surface give `EINVAL`.

`plot_set_view(plot, azimuth, elevation)` changes the surface camera in degrees,
without changing or resampling the copied grid. Defaults are 315° around the
surface and 30° above it, with both horizontal axes increasing from left to right
and the height axis increasing from bottom to top. Finite azimuths wrap into
[0,360); elevation accepts 5° to 85°, keeping the axes readable. Invalid arguments give `EINVAL` without
changing the previous view. Call `plot_to_svg()` again to obtain the rotated
image. Projection, depth ordering, exterior axes and tick positions all follow
the camera. `plot_set_roll(plot, roll)` adds clockwise screen-plane rotation,
defaulting to 0°. Finite rolls wrap into [0,360); invalid rolls leave the camera
unchanged and give `EINVAL`. The rotated surface is fitted into the viewport,
while text remains upright. Curve scenes ignore both camera settings.
Surface SVGs include three transparent `data-axis-handle` paths over the coordinate
axes and their endpoints. Their 44-pixel non-scaling strokes provide stable pointer
and touch hit areas when a client fits the image into a smaller viewport; they do
not change the visible geometry. Interactive clients can anchor rotation at the
initial pointer position and retain that anchor when replacing preview images.
Each surface facet also supplies its clipped, normalised three-dimensional
`data-vertices`; `data-units` preserves the native axis proportions and
`data-tick-fraction` locates native tick labels. Clients can retain these drawing
coordinates for local camera projection without parsing mathematical expressions
or converting large world-coordinate origins back to ordinary floats. These
attributes do not change the standalone SVG rendering.

Surface viewports also expose native-precision `data-exact-x-min`,
`data-exact-x-max` and corresponding `y`/`z` attributes, together with
interval-aware `data-label-*` decimal text. Exact attributes retain enough digits
to round-trip the native value; clients must keep them as text, not convert them
through browser numbers. The older approximate attributes remain available for
screen inspection. Tick labels gain digits when the span is small relative to
its origin, consistently for curves and surfaces.

Each surface axis ends in an arrow pointing towards increasing values, labelled
with the copied `x_label`, `y_label` or `z_label` option (defaults `x`, `y`, `f`).
Arrowheads extend clear of shared frame corners at the upper coordinate bound,
including inverted camera views and ranges containing only negative values.
In 3D plots, the axes are shaded circular cylinders ending in cones. Portions
behind the surface retain 40% opacity, while portions in front stay opaque.
Perspective-correct depth testing or indexed polygon clipping preserves holes
and intersections in WebGL, software rendering and SVG output.
Two-dimensional plots retain their existing line axes.
The shared camera fit reserves sixteen pixels of viewport clearance for the actual
projected shafts, arrowheads and axis names, while retaining the space above the
volume for its title. The surface and its axes share the adjusted perspective;
mathematical ranges and zoom bounds are unchanged.
Set `plot_options_t.axes_at_origin` to place the three axes through the mathematical
origin with shafts extending eight per cent beyond each end of the coordinate
interval, so they project beyond the surface. Tick positions and values keep the
original interval, and cone arrowheads still point in the positive directions.
Native-precision zero fractions keep asymmetric and very large ranges
accurate before projection. The SVG carries these fractions in `data-axis-origin`
so retained rendering applies the same placement during rotation and volume changes.
The default remains the connected exterior frame; MARS Lab uses origin-centred
axes for its surfaces and implicit meshes. The origin can lie outside the visible volume.

The surface, axes and tick positions use the same pinhole camera. With camera
depth \(Z\) increasing away from the viewer, eye distance \(D=4R\) for enclosing
radius \(R\), and focal length \(f\), the image coordinates are
\(x=c_x+fX/(D+Z)\) and \(y=c_y+fY/(D+Z)\). Consequently, equal coordinate
intervals compress with distance, and a surface viewed end-on is foreshortened.
Cylinder radii are constant in physical display coordinates before projection.
Tick and name sizes use \(s(Z)=s_{\mathrm{far}}(D+R)/(D+Z)\), with the numeric
tick reference set to 13 pixels at the far enclosing-sphere plane. This preserves
readability without clamping individual label sizes or using linear depth scaling.
Closed cylinder/cone meshes discard rear-facing polygons before bounded depth
sorting. Native SVG and the retained WebGL, Canvas and SVG renderers share the
projection; WebGL performs the corresponding homogeneous divide.

An empty label suppresses its name, not its arrow. Endpoint names take priority
over nearby tick numbers in the collision layout. The example below uses
120° azimuth, 40° elevation and 20° roll, with manual heights from 0 to 1.

```c
#include <stdbool.h>
#include <stdio.h>

#include "format-t.h"
#include "plot-t.h"

int main(void)
{
    plot_t *plot = plot_new(NULL);
    number_t axis[] = {NUM_NEG_ONE, NUM_ZERO, NUM_ONE};
    number_t heights[9];
    for (size_t r = 0; r < 3; ++r)
        for (size_t c = 0; c < 3; ++c)
            heights[r * 3 + c] = num_create_from_long((long)((r != 1) + (c != 1)));
    bool added = plot_set_surface(plot, axis, 3, axis, 3, heights) &&
                 plot_set_height_bounds(plot, NUM_ZERO, NUM_ONE) &&
                 plot_set_view(plot, 120, 40) && plot_set_roll(plot, 20);
    for (size_t i = 0; i < 9; ++i)
        num_destroy(&heights[i]);
    string_t *svg = added ? plot_to_svg(plot) : NULL;
    if (svg)
        fmt_print("Surface SVG ready; series: {series}; height: 0 to 1\n", FMT(series, plot_series_count(plot)));
    bool ok = svg != NULL;
    string_free(svg);
    plot_free(plot);
    return ok ? 0 : 1;
}
```

Output:

```text
Surface SVG ready; series: 1; height: 0 to 1
```

This small paraboloid is mirrored as `example_plot_surface` in
`tests/plot/test_plot.c`.

## Creating an SVG in memory

```c
#include <stdbool.h>
#include <stdio.h>

#include "format-t.h"
#include "plot-t.h"

int main(void)
{
    plot_options_t options = plot_options_default();
    options.title = "Measured curve";
    options.smart_y = true;
    plot_t *plot = plot_new(&options);
    plot_point_t points[] = {{NUM_ZERO, NUM_ZERO, true}, {NUM_HALF, NUM_ONE, false}, {NUM_ONE, NUM_ZERO, false}};
    bool ok = plot && plot_add_points(plot, points, 3, "Measurements", PLOT_LINES, 0x55aacc);
    string_t *svg = ok ? plot_to_svg(plot) : NULL;
    if (svg)
        fmt_print("SVG ready; series: {series}\n", FMT(series, plot_series_count(plot)));
    ok = svg != NULL;
    string_free(svg);
    plot_free(plot);
    return ok ? 0 : 1;
}
```

Output:

```text
SVG ready; series: 1
```

The SVG string contains axes, labels and the three-point curve. It can be sent
as an image response or included in an application-owned Protobuf message.
Mirrored as a README example in `tests/plot/test_plot.c`.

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
</style>
