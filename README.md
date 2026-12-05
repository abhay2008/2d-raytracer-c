# 2D Ray Tracing in C (Raylib)

A clean, single-file interactive 2D ray tracer written in C with **Raylib** (`800×800` native canvas, `60 FPS`), designed for 1st-semester computer science / graphics coursework and viva presentations. Every frame updates a CPU pixel buffer on demand via a dirty flag and streams it to a GPU texture, casting analytic shadow rays against circles and axis-aligned boxes with inverse-square point-light attenuation.

---

## Quick Navigation

| Tier | Section | Purpose |
| :--- | :--- | :--- |
| **Top — High-Level** | [Overview and Features](#overview-and-features) | Project goals, highlights, and [Project Structure](#project-structure) |
| **Top — High-Level** | [Quick Build and Run](#quick-build-and-run) | Single-command compilation (`make && ./raytrace2d`) |
| **Top — High-Level** | [Interactive Controls](#interactive-controls) | Mouse, keyboard, terminal input, and HUD reference |
| **Top — High-Level** | [Visual Demo](#visual-demo) | Animated preview (`demo.gif`) and full MP4 capture |
| **Top — High-Level** | [Case-by-Case Visual Walkthrough](#case-by-case-visual-walkthrough) | All 5 rendered cases with geometric explanations |
| **Top — High-Level** | [High-Level Logic & Algorithm](#high-level-logic--algorithm) | Flowchart (`assets/flowchart.png`), 10-step loop, and code map |
| **Bottom — Deep Dive** | [Parametric Ray Representation](#deep-dive-parametric-ray-representation) | Unnormalized segment equation $\mathbf{R}(t) = \mathbf{P} + t(\mathbf{L}-\mathbf{P})$ |
| **Bottom — Deep Dive** | [Ray-Circle Intersection](#deep-dive-ray-circle-intersection-via-quadratic-equation) | Quadratic formula, discriminant $\Delta$, and root selection |
| **Bottom — Deep Dive** | [Ray-Box Intersection](#deep-dive-ray-box-intersection-via-2d-slab-method) | 2D Slab clipping across X and Y axis intervals |
| **Bottom — Deep Dive** | [Epsilon Offset & Self-Shadowing](#deep-dive-epsilon-offset-and-self-shadowing-prevention) | Why `RAY_EPS = 0.001f` prevents boundary shadow acne |
| **Bottom — Deep Dive** | [Inverse-Square Attenuation](#deep-dive-inverse-square-distance-attenuation) | Regularized falloff $I = 1 / (1 + k d^2)$ without `sqrtf` |
| **Bottom — Deep Dive** | [Pixel Buffer & Texture Streaming](#deep-dive-raylib-pixel-buffer-and-dirty-flag-texture-streaming) | Dirty-flag caching, RGBA upload, and dual PNG/P6 PPM export |
| **Sources** | [References and Sources](#references-and-sources) | Textbooks, papers, Raylib docs, and PPM specification |

---

## Overview and Features

- **Single-File C Implementation**: Complete engine in [`main.c`](main.c) (`362` lines) using concise single-line `//` section comments suitable for 1st-semester C learners.
- **Native `800×800` CPU Ray Tracing**: Computes exact pixel-level shadows and smooth lighting across `640,000` pixels for up to `32` dynamic obstacles (`MAX_SHAPES = 32`).
- **Two Analytic Intersection Solvers**:
  - **Circles** via exact quadratic equation & discriminant (`ray_hit_circle`).
  - **Axis-Aligned Boxes** via the 2D slab clipping algorithm (`clip_slab` + `ray_hit_box`).
- **Dirty-Flag Rendering (`60 FPS`)**: Recomputes the pixel buffer and uploads the GPU texture only when the light or obstacles change (`dirty == 1`), keeping cursor movement, ray overlays, and ghost previews fluid at `60 FPS`.
- **Live Sample Ray Visualizer (`[R]`)**: Draws `24` radial rays plus silhouette rays aimed at circle tangents and box corners, marking hit points and occluded continuations.
- **Interactive Ghost Preview & Precision Input**: Translucent cursor preview scales continuously (`15–160 px`), switches between Circle and Box (`[Tab]`), and pairs with `[T]` terminal `stdin` coordinate input.
- **Dual Image Export (`[S]`)**: Exports both `output.png` (composited framebuffer with overlays & HUD) and `output.ppm` (raw ray-traced binary **P6** Netpbm image).

---

## Project Structure

```text
PLCproject/
├── main.c         # Complete single-file 2D ray tracer (math, renderer, overlays, HUD, loop)
├── Makefile       # Builds ./raytrace2d (auto-detects macOS SDK + raylib_pkg or system Raylib)
├── .gitignore     # Excludes raylib_pkg/, compiled binaries, and exported output files
├── README.md      # Two-tier project documentation and mathematical deep dives
└── assets/        # Flowchart, 5 case screenshots, demo.gif, and demo.mp4
```

> **Note:** On macOS arm64, the repository can use a local `raylib_pkg/` static library (gitignored), or automatically fall back to `pkg-config` / Homebrew `raylib` on macOS or Linux.

---

## Quick Build and Run

```bash
make && ./raytrace2d
```

Additional `Makefile` targets:

```bash
make run     # Compile (if needed) and launch ./raytrace2d
make clean   # Remove ./raytrace2d, output.ppm, and output.png
```

- Compiler flags: `-O2 -Wall -Wextra` (builds with zero warnings).
- On macOS (`Darwin`), [`Makefile`](Makefile) automatically detects `/Library/Developer/CommandLineTools/SDKs/MacOSX15*.sdk` or `MacOSX14*.sdk` when present and links `OpenGL`, `Cocoa`, `IOKit`, `CoreVideo`, `QuartzCore`, and `-lm`.

---

## Interactive Controls

| Input | Action | Implementation Detail |
| :--- | :--- | :--- |
| **Left Mouse Drag / Click** or **`L`** | Move point light source | Updates `light = (mx, my)` clamped to `[0, 800]` and sets `dirty = 1` |
| **`C`** | Add Circle at cursor | Places circle (`r = size`) at mouse position, sets `mode = SHAPE_CIRCLE`, `dirty = 1` |
| **`B`** | Add Box at cursor | Places square box (`w = h = size`) at mouse position, sets `mode = SHAPE_BOX`, `dirty = 1` |
| **`Tab`** | Switch preview shape | Toggles ghost cursor preview between `Circle` and `Box` |
| **Scroll Wheel** or **`Up` / `Down`** | Resize preview shape | Adjusts `size` in steps of `5` clamped to `[15, 160]` |
| **`R`** | Toggle sample rays overlay | Shows/hides `24` radial rays + obstacle tangent/corner rays and hit markers |
| **`T`** | Terminal coordinate input | Prompts on `stdin` for Circle `(r x y)`, Box `(w h x y)`, or Light `(x y)` |
| **`Space`** | Clear scene | Resets `num_shapes = 0` and triggers re-render (`dirty = 1`) |
| **`S`** | Save screenshot & PPM | Writes `output.png` + `output.ppm` after frame render and displays a 2s toast |
| **`Esc`** or **Window Close** | Quit application | Unloads GPU `Texture2D`, frees pixel buffer, closes Raylib window |

**On-Screen HUD:**
- **Top Bar:** Displays the `2D RAYTRACER` title and compact keybind legend.
- **Bottom Telemetry Bar:** Reports current `Mode`, `Size`, `Light: (x, y)`, `Shapes: N/32`, `Rays: ON/OFF`, and live `FPS`, plus a centered `"Saved output.png & output.ppm"` toast when `[S]` is pressed.

---

## Visual Demo

![2D Ray Tracer Interactive Demo](assets/demo.gif)

- **Full-Resolution Video:** [Watch `assets/demo.mp4` (`800×800`, H.264, `30 FPS`, `10.0s`)](assets/demo.mp4)
- **What the demo shows:** Smoothly dragging the point light across the canvas, resizing the ghost shape preview, placing circle and box obstacles, toggling `[R]` live sample rays with intersection hit dots, saving via `[S]` (showing the confirmation toast), and clearing with `[Space]`.

---

## Case-by-Case Visual Walkthrough

### Case 1 — Direct Light & Inverse-Square Falloff (No Obstacles)

![Case 1: Unobstructed Direct Light](assets/case_1_direct_light.png)

- **Scene State:** `Light: (400, 400)` | `Shapes: 0/32` | `Rays: OFF`
- **Observed Behavior:** With zero obstacles present, every shadow ray reaches the light unobstructed (`trace_ray` returns `-1.0f`). Each pixel evaluates warm RGB `(255, 220, 148)` scaled by the inverse-square falloff factor $I = 1 / (1 + 0.000018 \cdot d^2)$, forming a smooth radial illumination gradient that fades toward the canvas corners.
- [→ Deep Dive: Inverse-Square Distance Attenuation](#deep-dive-inverse-square-distance-attenuation)

### Case 2 — Circle Obstacle & Ray-Circle Quadratic Shadow

![Case 2: Circle Shadow](assets/case_2_circle_shadow.png)

- **Scene State:** `Light: (220, 250)` | `1 Circle (r = 88 at (450, 420))` | `Shapes: 1/32` | `Rays: OFF`
- **Observed Behavior:** Pixels inside the circle fail early in `inside_shape()` and render in solid slate-blue `RGB(52, 82, 122)`. Pixels on the far side solve the ray-circle quadratic equation and find a real root $t \in (0.001, 0.999)$, casting a sharp hard umbra `RGB(16, 19, 28)` bounded precisely by the two rays tangent to the circle's silhouette.
- [→ Deep Dive: Ray-Circle Intersection via Quadratic Equation](#deep-dive-ray-circle-intersection-via-quadratic-equation)

### Case 3 — Box Obstacle & 2D Slab Shadow

![Case 3: Box Shadow](assets/case_3_box_shadow.png)

- **Scene State:** `Light: (230, 250)` | `1 Box (120×120 at (460, 430))` | `Shapes: 1/32` | `Rays: OFF`
- **Observed Behavior:** The axis-aligned crimson box `RGB(122, 58, 76)` intercepts shadow rays via `ray_hit_box()`, which clips `[tmin, tmax]` against the box's X and Y slabs. Because the box has flat edges, its shadow cone expands strictly along rays passing through its extremal silhouette corners.
- [→ Deep Dive: Ray-Box Intersection via 2D Slab Method](#deep-dive-ray-box-intersection-via-2d-slab-method)

### Case 4 — Multi-Obstacle Shadows & Sample Rays Overlay

![Case 4: Multiple Shapes and Sample Rays](assets/case_4_multi_rays.png)

- **Scene State:** `Light: (200, 220)` | `4 Obstacles (2 Circles, 2 Boxes)` | `Shapes: 4/32` | `Rays: ON`
- **Observed Behavior:** `trace_ray()` tests all `4` shapes per pixel and retains the smallest valid $t \in [0, 1]$, naturally producing overlapping shadows (notice the smaller circle completely engulfed inside the larger circle's umbra). With `Rays: ON`, `draw_sample_rays()` overlays `24` radial rays plus silhouette-aimed rays: yellow segments show unblocked light paths, orange dots mark exact closest hit points, and faint red lines trace the occluded remainder.
- [→ Deep Dive: Parametric Ray Representation](#deep-dive-parametric-ray-representation)
- [→ Deep Dive: Epsilon Offset and Self-Shadowing Prevention](#deep-dive-epsilon-offset-and-self-shadowing-prevention)

### Case 5 — Dynamic Interaction, Repositioned Light & Ghost Preview

![Case 5: Interactive Moved Light and Ghost Preview](assets/case_5_interactive_moved.png)

- **Scene State:** `Light: (585, 205)` | `4 Resized Obstacles` | `Mode: Box` | `Size: 95` | `Rays: ON`
- **Observed Behavior:** Moving the light to the upper-right `(585, 205)` flips every shadow cone toward the lower-left and updates all hit markers in real time. Meanwhile, the cursor in the upper-left displays a translucent `95×95` Box ghost preview without triggering a CPU re-raytrace until a shape is actually placed (`dirty = 1`).
- [→ Deep Dive: Raylib Pixel Buffer and Dirty-Flag Texture Streaming](#deep-dive-raylib-pixel-buffer-and-dirty-flag-texture-streaming)

---

## High-Level Logic & Algorithm

![2D Ray Tracing Program Flow and Algorithm](assets/flowchart.png)

### 10-Step Program Flow

1. **Initialize Window & Scene (`main`)**: Opens an `800×800` Raylib window at `60 FPS`, allocates the `800×800` RGBA `Color` array (`pixels`), creates a streaming `Texture2D`, places the starter light at `(200, 220)` with one circle and one box, and sets `dirty = 1`.
   - [→ Deep Dive: Raylib Pixel Buffer and Dirty-Flag Texture Streaming](#deep-dive-raylib-pixel-buffer-and-dirty-flag-texture-streaming)
2. **Enter Main Interactive Loop (`while (!WindowShouldClose())`)**: Polls inputs and drives rendering once every ~16.7 ms (`SetTargetFPS(60)`).
3. **Handle Interactive Inputs**: Processes light dragging (`Left Mouse` / `L`), obstacle placement (`C` / `B`), preview mode (`Tab`), resizing (`Wheel` / `Up` / `Down`), ray toggle (`R`), terminal input (`T`), clear (`Space`), and save (`S`). Light or shape mutations set `dirty = 1`.
4. **Dirty-Flag Re-Render Gate (`if (dirty)`)**: If nothing changed in the scene, skips CPU ray tracing completely and reuses the cached GPU texture from the previous frame.
5. **Per-Pixel Loop (`render_scene`)**: Iterates row-by-row over all $800 \times 800 = 640{,}000$ pixels $P = (x, y)$.
6. **Inside Obstacle Test (`inside_shape`)**: Checks if $P$ lies inside any circle or box. If so, assigns `pixels[idx] = shapes[hit].color` immediately and skips shadow ray tracing for that pixel.
7. **Trace Shadow Ray to Light (`trace_ray`)**: Forms the parametric ray segment $\mathbf{R}(t) = \mathbf{P} + t(\mathbf{L} - \mathbf{P})$ and tests every obstacle with `ray_hit_circle` (quadratic) and `ray_hit_box` (2D slab), returning the nearest hit $t \in (\varepsilon, 1 - \varepsilon)$ or `-1.0f`.
   - [→ Deep Dive: Parametric Ray Representation](#deep-dive-parametric-ray-representation)
   - [→ Deep Dive: Ray-Circle Intersection via Quadratic Equation](#deep-dive-ray-circle-intersection-via-quadratic-equation)
   - [→ Deep Dive: Ray-Box Intersection via 2D Slab Method](#deep-dive-ray-box-intersection-via-2d-slab-method)
   - [→ Deep Dive: Epsilon Offset and Self-Shadowing Prevention](#deep-dive-epsilon-offset-and-self-shadowing-prevention)
8. **Shade Shadow vs. Direct Falloff**:
   - **Blocked (`t >= 0`):** Assigns dark cool ambient shadow `RGB(16, 19, 28)`.
   - **Clear (`t < 0`):** Evaluates inverse-square intensity $I = 1 / (1 + 0.000018 \cdot d^2)$ and writes `RGB(255*I, 220*I, 148*I)`.
   - [→ Deep Dive: Inverse-Square Distance Attenuation](#deep-dive-inverse-square-distance-attenuation)
9. **Upload Texture & Clear Flag**: Calls `UpdateTexture(tex, pixels)` to push the updated RGBA buffer to VRAM and resets `dirty = 0`.
10. **Draw Frame, Visual Overlays, HUD & Export**: Draws the background `Texture2D`, crisp vector outlines around obstacles, optional `[R]` sample rays (`draw_sample_rays`), glowing light marker, translucent ghost placement preview, and `draw_hud()`. When `[S]` is armed (`save_next`), writes `output.ppm` via `save_ppm()` and `output.png` via `TakeScreenshot()`.

### Code Map (main.c)

| Function | Role in [`main.c`](main.c) |
| :--- | :--- |
| `add_shape` | Appends a `SHAPE_CIRCLE` or `SHAPE_BOX` (up to `MAX_SHAPES = 32`) with preset fill color |
| `inside_shape` | Point-in-circle ($dx^2 + dy^2 \le r^2$) and point-in-box ($\lvert px - b_x \rvert \le w/2$, $\lvert py - b_y \rvert \le h/2$) check |
| `ray_hit_circle` | Solves $at^2 + bt + cc = 0$ and returns smallest root $t \in (\varepsilon, 1-\varepsilon)$, or `-1.0f` |
| `clip_slab` | Clips ray parameter interval `[tmin, tmax]` against one 1D slab `[pmin, pmax]` |
| `ray_hit_box` | Applies `clip_slab` on X and Y slabs to test ray-box intersection in $(\varepsilon, 1-\varepsilon)$ |
| `trace_ray` | Iterates over all shapes and returns minimum valid hit parameter $t \in [0, 1]$, or `-1.0f` |
| `render_scene` | Evaluates obstacle fill, shadow ray hit, or inverse-square falloff for every pixel |
| `save_ppm` | Exports raw CPU `pixels` array in binary Netpbm `P6` format (`WIDTH × HEIGHT × 3` bytes) |
| `draw_ray_angle` | Casts one visual ray along angle $\theta$ out to `1200 px` and draws hit/occluded segments |
| `draw_sample_rays` | Draws `24` radial rays plus circle-tangent and box-corner silhouette rays |
| `draw_hud` | Renders translucent top keybind bar, bottom telemetry bar, FPS, and save toast |
| `handle_terminal_input` | Reads numeric Circle, Box, or Light parameters from `stdin` (`[T]` key) |
| `clampf` | Clamps scalar float values into `[lo, hi]` |
| `main` | Initializes Raylib window/texture, runs the `60 FPS` dirty-flagged loop, handles exports & cleanup |

---

## Deep-Dive Technical & Mathematical Details

### Deep Dive: Parametric Ray Representation

#### Mathematical Formulation

A ray starting at pixel $\mathbf{P} = (x_0, y_0)$ and aimed directly at point light $\mathbf{L} = (x_1, y_1)$ is expressed parametrically as:

$$
\mathbf{R}(t) = \mathbf{P} + t\mathbf{D}, \qquad \mathbf{D} = \mathbf{L} - \mathbf{P} = (x_1 - x_0,\; y_1 - y_0)
$$

Notice that `main.c` deliberately keeps the direction vector **unnormalized** ($\mathbf{D} = \mathbf{L} - \mathbf{P}$ rather than $\hat{\mathbf{D}} = \mathbf{D} / \|\mathbf{D}\|$). That gives the scalar parameter $t$ an immediate physical meaning:

- **$t < 0$**: Points behind the pixel $\mathbf{P}$ (away from the light).
- **$t = 0$**: Exact pixel location $\mathbf{R}(0) = \mathbf{P}$.
- **$0 < t < 1$**: Points strictly **between** the pixel and the light source — an intersection here blocks light!
- **$t = 1$**: Exact light location $\mathbf{R}(1) = \mathbf{L}$.
- **$t > 1$**: Points **past** the light source — obstacles behind the light cannot cast shadows onto $\mathbf{P}$.

Because $t = 1$ automatically encodes the distance to the light, `trace_ray()` never needs to compute $\|\mathbf{L} - \mathbf{P}\|$ via `sqrtf()` during shadow checks.

#### Code Connection & Visual Rays

- In `ray_hit_circle()` and `ray_hit_box()`, `(x0, y0)` is the ray origin $\mathbf{P}$ and `(x1, y1)` is the ray endpoint $\mathbf{L}$.
- In `draw_ray_angle()`, the exact same `trace_ray()` function is reused to draw `[R]` overlay rays outward from the light along angle $\theta$ by placing `(x1, y1)` at distance `1200.0f` (`1200 > 800 * sqrt(2) ≈ 1131.37`, guaranteeing the ray spans the entire `800×800` diagonal).

#### Worked Numerical Example

Suppose pixel $\mathbf{P} = (600, 500)$ and light $\mathbf{L} = (200, 220)$:

1. Direction vector: $\mathbf{D} = (200 - 600,\; 220 - 500) = (-400,\; -280)$.
2. At $t = 0.5$: $\mathbf{R}(0.5) = (600 + 0.5(-400),\; 500 + 0.5(-280)) = (400,\; 360)$ — halfway to the light.
3. At $t = 1.25$: $\mathbf{R}(1.25) = (100,\; 150)$ — lies past the light source, so any obstacle there does not occlude $\mathbf{P}$.

#### Edge Cases

- **Pixel coincides with light ($\mathbf{P} = \mathbf{L}$):** $\mathbf{D} = (0, 0)$, so $\|\mathbf{D}\|^2 = 0$. Division by $\|\mathbf{D}\|^2$ or $d_x, d_y$ would produce `NaN`/`Inf`. `ray_hit_circle()` guards against this via `if (a < 1e-6f) return -1.0f;`, while `clip_slab()` guards via `if (fabsf(d) < 1e-7f)`.

[↑ Back to High-Level Overview](#high-level-logic--algorithm)

---

### Deep Dive: Ray-Circle Intersection via Quadratic Equation

#### Mathematical Derivation

A circle centered at $\mathbf{C} = (c_x, c_y)$ with radius $r$ is the locus of points $\mathbf{X}$ satisfying:

$$
\|\mathbf{X} - \mathbf{C}\|^2 = r^2
$$

Substitute the ray $\mathbf{X} = \mathbf{R}(t) = \mathbf{P} + t\mathbf{D}$ and define the center-to-origin offset $\mathbf{F} = \mathbf{P} - \mathbf{C} = (x_0 - c_x,\; y_0 - c_y)$ (`fx, fy` in `main.c`):

$$
\|\mathbf{F} + t\mathbf{D}\|^2 = r^2
$$

Expanding the dot product $(\mathbf{F} + t\mathbf{D}) \cdot (\mathbf{F} + t\mathbf{D}) = r^2$ yields a standard quadratic equation $a t^2 + b t + c = 0$:

$$
(\mathbf{D} \cdot \mathbf{D})t^2 + 2(\mathbf{F} \cdot \mathbf{D})t + (\mathbf{F} \cdot \mathbf{F} - r^2) = 0
$$

Matching `ray_hit_circle()` variable-for-variable in [`main.c`](main.c):

- $a = dx^2 + dy^2$
- $b = 2(fx \cdot dx + fy \cdot dy)$
- $cc = fx^2 + fy^2 - r^2$
- Discriminant $\Delta = b^2 - 4 \cdot a \cdot cc$

The sign of $\Delta$ classifies the intersection:

| Discriminant | Geometric Meaning | Code Action |
| :--- | :--- | :--- |
| $\Delta < 0$ | Ray misses the circle entirely | `return -1.0f` |
| $\Delta = 0$ | Ray grazes the circle tangentially at one point | $t_1 = t_2 = -b / (2a)$ |
| $\Delta > 0$ | Ray enters at $t_1 = \frac{-b - \sqrt{\Delta}}{2a}$ and exits at $t_2 = \frac{-b + \sqrt{\Delta}}{2a}$ | Test $t_1$, then $t_2$, against $(\varepsilon, 1 - \varepsilon)$ |

#### Worked Numerical Example

Using the starter scene from `main.c`: Light $\mathbf{L} = (200, 220)$, Circle $\mathbf{C} = (440, 380)$ with radius $r = 80$, and test pixel $\mathbf{P} = (680, 540)$ directly behind the circle:

1. $\mathbf{D} = (200 - 680,\; 220 - 540) = (-480,\; -320)$
2. $\mathbf{F} = (680 - 440,\; 540 - 380) = (240,\; 160)$
3. $a = (-480)^2 + (-320)^2 = 230{,}400 + 102{,}400 = 332{,}800$
4. $b = 2\big(240(-480) + 160(-320)\big) = -332{,}800$
5. $cc = 240^2 + 160^2 - 80^2 = 57{,}600 + 25{,}600 - 6{,}400 = 76{,}800$
6. $\Delta = (-332{,}800)^2 - 4(332{,}800)(76{,}800) = 8{,}519{,}680{,}000 \implies \sqrt{\Delta} \approx 92{,}302.11$
7. Roots:
   - $t_1 = \frac{332{,}800 - 92{,}302.11}{2 \times 332{,}800} \approx 0.3613$
   - $t_2 = \frac{332{,}800 + 92{,}302.11}{2 \times 332{,}800} \approx 0.6387$

Since $t_1 \approx 0.3613 \in (0.001,\; 0.999)$, `ray_hit_circle()` returns `0.3613f` and pixel $(680, 540)$ is shaded in shadow. (By contrast, for pixel $\mathbf{P}' = (680, 220)$, $\Delta = -17{,}694{,}720{,}000 < 0$, so the ray misses and the pixel receives direct light.)

#### Edge Cases

- **Degenerate zero-length ray ($a < 10^{-6}$):** Immediately returns `-1.0f` before dividing by `2.0f * a`.
- **Two roots checked in order (`t1`, then `t2`):** Because $a > 0$ and $\sqrt{\Delta} \ge 0$, $t_1 \le t_2$ always holds. Checking $t_1$ first yields the closest entry intersection; checking $t_2$ second still catches an exit wall if the origin lies at $t_1 \le \varepsilon$ (for instance, when a ray starts on or inside a boundary during `draw_sample_rays`).

[↑ Back to High-Level Overview](#high-level-logic--algorithm)

---

### Deep Dive: Ray-Box Intersection via 2D Slab Method

#### Mathematical Derivation

An axis-aligned box centered at $(b_x, b_y)$ with width $w$ and height $h$ is the Cartesian product of two 1D intervals (**slabs**):

$$
x \in \left[b_x - \frac{w}{2},\; b_x + \frac{w}{2}\right] = [x_{\min}, x_{\max}], \qquad y \in \left[b_y - \frac{h}{2},\; b_y + \frac{h}{2}\right] = [y_{\min}, y_{\max}]
$$

A ray $\mathbf{R}(t) = (x_0 + t d_x,\; y_0 + t d_y)$ lies inside the box at parameter $t$ if and only if it lies inside **both** slabs simultaneously. Along each axis $u \in \{x, y\}$, solving $u_0 + t d_u = u_{\text{bound}}$ yields the entry and exit parameters for that slab:

$$
t_1 = \frac{u_{\min} - u_0}{d_u}, \qquad t_2 = \frac{u_{\max} - u_0}{d_u}
$$

If the ray travels in the negative axis direction ($d_u < 0$), it hits $u_{\max}$ before $u_{\min}$, so `clip_slab()` swaps `t1` and `t2` whenever `t1 > t2`. Starting from the ray segment bounds $[t_{\min}, t_{\max}] = [0, 1]$, clipping sequentially against the X-slab and Y-slab intersects all three intervals:

$$
t_{\min} = \max(t_{\min},\, t_1), \qquad t_{\max} = \min(t_{\max},\, t_2)
$$

The ray intersects the box segment if and only if $t_{\min} \le t_{\max}$ survives both clips and overlaps $(\varepsilon, 1 - \varepsilon)$ (`tmax > RAY_EPS && tmin < 1.0f - RAY_EPS`).

#### Worked Numerical Example

Using the starter box in `main.c`: center $(250, 560)$, dimensions $100 \times 100$ (so $x \in [200, 300]$ and $y \in [510, 610]$), Light $\mathbf{L} = (200, 220)$, and test pixel $\mathbf{P} = (300, 720)$:

1. Ray direction: $\mathbf{D} = (200 - 300,\; 220 - 720) = (-100,\; -500)$. Initialize $[t_{\min}, t_{\max}] = [0.0,\; 1.0]$.
2. **Clip X-slab $[200, 300]$** ($x_0 = 300, d_x = -100$):
   - $t_1 = (200 - 300)/(-100) = 1.0$, $t_2 = (300 - 300)/(-100) = 0.0$.
   - Swap ($t_1 > t_2$): $(t_1, t_2) = (0.0,\; 1.0)$.
   - Overlap stays $[0.0,\; 1.0]$.
3. **Clip Y-slab $[510, 610]$** ($y_0 = 720, d_y = -500$):
   - $t_1 = (510 - 720)/(-500) = 0.42$, $t_2 = (610 - 720)/(-500) = 0.22$.
   - Swap ($t_1 > t_2$): $(t_1, t_2) = (0.22,\; 0.42)$.
   - Overlap narrows to $[\max(0.0, 0.22),\; \min(1.0, 0.42)] = [0.22,\; 0.42]$.
4. Since $0.22 \le 0.42$ and $t_{\min} = 0.22 \in (0.001,\; 0.999)$, `ray_hit_box()` returns `0.22f`, hitting the box's bottom edge at $(300 + 0.22(-100),\; 720 + 0.22(-500)) = (278,\; 610) \implies$ **Shadow!**

#### Edge Cases

- **Axis-parallel rays ($|d_u| < 10^{-7}$):** `clip_slab()` never divides by zero; it simply returns `(p >= pmin && p <= pmax)`. If the ray runs parallel and outside the slab, it immediately rejects the box.
- **Corner grazing:** When the ray passes strictly through a vertex, $t_{\min} = t_{\max}$, which passes `*tmin <= *tmax` cleanly.

[↑ Back to High-Level Overview](#high-level-logic--algorithm)

---

### Deep Dive: Epsilon Offset and Self-Shadowing Prevention

#### Why Exact `[0, 1]` Bounds Fail

In 32-bit IEEE-754 `float` arithmetic (machine epsilon $\approx 1.19 \times 10^{-7}$), testing $0 \le t \le 1$ causes **self-shadowing ("shadow acne")** and endpoint artifacts:

1. A pixel right on an obstacle's boundary (where mathematically $t = 0$) can evaluate to $t = +1.5 \times 10^{-7}$ due to rounding in `fx * fx + fy * fy - r * r` or `(pmin - p) / d`, causing the ray to falsely intersect the very surface it started from.
2. Similarly, when the point light sits right on an obstacle edge ($t \approx 1$), rounding can produce $t = 0.9999998$, turning lit pixels right next to the light dark.

#### How `main.c` Prevents It

`main.c` defines `#define RAY_EPS 0.001f` ($\varepsilon = 10^{-3}$) and constrains valid shadow hits to the open interior $(\varepsilon,\; 1 - \varepsilon) = (0.001,\; 0.999)$:

- `ray_hit_circle()`: requires `t1 > RAY_EPS && t1 < 1.0f - RAY_EPS` (and same for `t2`).
- `ray_hit_box()`: rejects intervals where `tmax <= RAY_EPS || tmin >= 1.0f - RAY_EPS`, then returns `(tmin > RAY_EPS) ? tmin : tmax`. (Pixels completely inside a box are already shaded by `inside_shape()` before `trace_ray()` runs.)

#### Worked Numerical Scale Check

For an $800\text{ px}$ long ray across the canvas, $\varepsilon = 0.001$ corresponds to:

$$
0.001 \times 800\text{ px} = 0.8\text{ px}
$$

- **Large enough** (by $>1000\times$) to absorb 32-bit `float` rounding noise near $t = 0$ and $t = 1$.
- **Small enough** (sub-pixel) to avoid visible light-leaking gaps ("Peter Panning") between an obstacle's silhouette and the start of its shadow.

[↑ Back to High-Level Overview](#high-level-logic--algorithm)

---

### Deep Dive: Inverse-Square Distance Attenuation

#### Mathematical Model

Physically, radiant flux from a point source spreads over distance, causing irradiance to fall off inversely with squared distance. To prevent division by zero at $d = 0$ (where intensity would blow up to $\infty$) and keep brightness bounded within $[0, 1]$, `render_scene()` uses a regularized inverse-square falloff curve:

$$
d^2 = (p_x - l_x)^2 + (p_y - l_y)^2
$$

$$
I(d) = \frac{1}{1 + k \cdot d^2}, \qquad k = 0.000018 = 1.8 \times 10^{-5}
$$

$$
\text{RGB}(P) = \Big(\lfloor 255 \cdot I \rfloor,\; \lfloor 220 \cdot I \rfloor,\; \lfloor 148 \cdot I \rfloor\Big)
$$

Notice an important optimization in [`main.c`](main.c): because the formula depends only on $d^2 = dx^2 + dy^2$, `render_scene()` **never calls `sqrtf()`** for any of the `640,000` pixels!

#### Worked Intensity & Color Table

The half-brightness radius occurs where $k d^2 = 1 \implies d_{1/2} = 1 / \sqrt{0.000018} \approx 235.70\text{ px}$:

| Distance $d$ (px) | $d^2$ | $k \cdot d^2$ | Intensity $I = \frac{1}{1 + k d^2}$ | Output `RGB` |
| :--- | :--- | :--- | :--- | :--- |
| `0` (light center) | `0` | `0.0000` | `1.0000` | `(255, 220, 148)` |
| `100` | `10,000` | `0.1800` | `0.8475` | `(216, 186, 125)` |
| `235.70` (half-power) | `55,556` | `1.0000` | `0.5000` | `(127, 110, 74)` |
| `400` | `160,000` | `2.8800` | `0.2577` | `(65, 56, 38)` |
| `800` (far corner) | `640,000` | `11.5200` | `0.0799` | `(20, 17, 11)` |

#### Edge Cases

- At $d = 0$, $I = 1.0$ exactly — no clamping needed to avoid `unsigned char` overflow (`255, 220, 148` all fit inside `0..255`).
- At canvas extremes ($d \approx 800\text{ px}$), direct lighting drops to `(20, 17, 11)`, blending smoothly into the dark cool shadow ambient `RGB(16, 19, 28)`.

[↑ Back to High-Level Overview](#high-level-logic--algorithm)

---

### Deep Dive: Raylib Pixel Buffer and Dirty-Flag Texture Streaming

#### Why Stream a Single Texture Instead of `DrawPixel`

Calling Raylib's `DrawPixel(x, y, col)` `640,000` times per frame would issue hundreds of thousands of CPU-side geometry commands every frame and saturate the render pipeline. Instead, `main.c` decouples **CPU ray computation** from **GPU presentation**:

1. **Contiguous RGBA Heap Buffer:** Allocates $800 \times 800 \times 4 = 2{,}560{,}000\text{ bytes}$ (`~2.44 MiB`) in `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` (`pixels`).
2. **One GPU Texture:** Wraps `pixels` in an `Image` struct and uploads it once via `LoadTextureFromImage(img)`.
3. **Dirty-Flag Gating (`dirty`):**
   - Computing `render_scene()` over $640{,}000$ pixels × up to $32$ shapes performs up to `~20.48 million` geometric tests per update.
   - Moving the cursor, resizing the ghost preview (`Wheel`/`Up`/`Down`), switching preview shape (`Tab`), or toggling sample rays (`R`) **leaves `dirty = 0`**, so `render_scene()` and `UpdateTexture()` are skipped entirely!
   - The GPU simply draws the cached `800×800` texture in a single quad draw call (`DrawTexture(tex, 0, 0, WHITE)`), then layers crisp vector overlays (`DrawCircleLinesV`, `draw_sample_rays`, light marker, ghost preview, and `draw_hud`) on top at a smooth `60 FPS`.
   - Only actions that alter the light or obstacles (`Left Drag` / `L`, `C`, `B`, `T`, `Space`) set `dirty = 1`.

#### Dual Export (`output.png` + `output.ppm`)

When `[S]` is pressed, `save_next = 1` defers saving until right **after** `EndDrawing()` finishes composing the frame:

- **`output.png`** via Raylib's `TakeScreenshot("output.png")`: captures the complete presented window including ray overlays and HUD.
- **`output.ppm`** via `save_ppm()`: writes the raw CPU `pixels` buffer (without HUD or vector overlays) in binary **Netpbm P6** format:
  - ASCII header: `P6\n800 800\n255\n`
  - Binary payload: $800 \times 800 \times 3 = 1{,}920{,}000\text{ bytes}$ (`~1.83 MiB`) of raw `R, G, B` bytes via `fwrite`, which is roughly $3\text{–}4\times$ smaller and faster to write than ASCII `P3` text.

#### Memory Lifecycle

On window exit, resources are released in strict reverse dependency order: `UnloadTexture(tex)` $\rightarrow$ `free(pixels)` $\rightarrow$ `CloseWindow()`. (`UnloadImage` is intentionally skipped because `img.data` aliases the manually freed `pixels` pointer.)

[↑ Back to High-Level Overview](#high-level-logic--algorithm)

---

## References and Sources

1. **Peter Shirley, Trevor David Black, and Steve Hollasch** — [*Ray Tracing in One Weekend*](https://raytracing.github.io/books/RayTracingInOneWeekend.html) (Parametric rays, ray-sphere/circle quadratic formulation, and shadow-ray $t$-interval epsilon tolerance).
2. **Timothy L. Kay and James T. Kajiya (1986)** — *"Ray Tracing Complex Scenes"*, *ACM SIGGRAPH Computer Graphics*, 20(4), pp. 269–278, [`doi:10.1145/15886.15916`](https://dl.acm.org/doi/10.1145/15886.15916); and **Amy Williams, Steve Barrus, R. Keith Morley, and Peter Shirley (2005)** — [*"An Efficient and Robust Ray–Box Intersection Algorithm"*](https://people.csail.mit.edu/amy/papers/box-jgt.pdf), *Journal of Graphics Tools*, 10(1), pp. 49–54 (Slab method for axis-aligned bounding boxes).
3. **Scratchapixel** — [*Scratchapixel: Computer Graphics & Ray Tracing Lessons*](https://www.scratchapixel.com/) (Geometric intersection derivations, inverse-square point-light attenuation, and shadow acne mitigation).
4. **Ramon Santamaria (raysan5)** — [*Raylib Official Documentation & Cheatsheet*](https://www.raylib.com/cheatsheet/cheatsheet.html) (`InitWindow`, `SetTargetFPS`, `LoadTextureFromImage`, `UpdateTexture`, `TakeScreenshot`).
5. **Netpbm Project** — [*PPM (Portable Pixmap) Format Specification*](https://netpbm.sourceforge.net/doc/ppm.html) (`P6` binary RGB header and byte-packed raster layout).
