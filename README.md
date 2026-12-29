# Origami Clock

An original Pebble watchface targeting **gabbro** (Pebble Round 2, 260×260 64-color circular display). Time is expressed through a single crisp two-sided sheet of paper that physically folds, floats above painted dial markings, casts real Sun and Moon shadows, and unfolds every hour using pure integer math (zero floating point).

**RePebble App Store:** https://apps.rePebble.com/b523c3ea6da64a4086be4de0

## Showcase

| Default (Washi & Indigo) | Nocturne Jade | Terracotta Cream | Marked 24h + Date | Matcha & Cedar |
| :---: | :---: | :---: | :---: | :---: |
| ![Default](screenshots/gabbro_01_default.gif) | ![Nocturne Jade](screenshots/gabbro_02_nocturne_jade.gif) | ![Terracotta Cream](screenshots/gabbro_03_terracotta_cream.gif) | ![Marked 24h](screenshots/gabbro_04_marked_24h_smooth.gif) | ![Matcha & Cedar](screenshots/gabbro_05_matcha_cedar.gif) |

| Sakura (Pure Origami) | Cobalt Blueprint | Amber Ochre | Nordic Slate (Studio) | Harbour Ivory (Sydney) |
| :---: | :---: | :---: | :---: | :---: |
| ![Sakura](screenshots/gabbro_06_sakura_pure.gif) | ![Cobalt Blueprint](screenshots/gabbro_07_cobalt_blueprint.gif) | ![Amber Ochre](screenshots/gabbro_08_amber_ochre.gif) | ![Nordic Slate](screenshots/gabbro_09_nordic_slate_studio.gif) | ![Harbour Ivory](screenshots/gabbro_10_harbour_sydney.gif) |

## How to Read It

- **Hour:** The flush-clipped **accent corner tip** points directly toward the current hour notch on the rim.
- **Minute (by silhouette):**
  - **`:00`** — Flat square diamond
  - **`:01 → :20`** — Right wing corner folds inward flush to the center spine
  - **`:20 → :40`** — Left wing corner folds inward to form a symmetric paper-airplane dart
  - **`:40 → :59`** — Bottom tail folds upward over both wings, landing flush on the wing edge at `:59`, then unfolds flat and rotates 30° to the next hour at `:00`
- **Minute (exact):** Follow the folded triangular **rim tab** floating around the outer perimeter at `minute × 6°`.

## Features

- **Pure-integer 1/16-px AA vector renderer** (`src/c/raster.c`): Single-pass convex polygon rasterizer with `memset()` interior fast path, exact capsule-culled crease lines, hue-preserving in-place flap self-shadows, floating dial cast shadows that preserve painted markings underneath, and compact vector glyphs (`0–9`, uppercase `A–Y`, `:`, `/`) with zero bundled fonts.
- **Painted-dial depth & smart 6/12 o'clock readouts** (`src/c/origami_render.c`): Rim ticks, minute dots, and optional time/date readouts sit flat on the mat beneath floating shadows and paper. Enable Hour numeral or `H:MM` (12h/24h) and/or Date (`Day`, `Weekday`, `Month`, `M/D`, `D/M`, `Weekday + Day`, `Month + Day`, `Full`) — they replace the `6` or `12` o'clock tick directly, hide overlapping `Marked` dots, tint with the active-hour accent when current, and automatically flip or stack at the opposite pole when the paper or minute tab crosses them.
- **Toggleable animations** (automatically skipped during Quiet Time):
  - Top-of-hour unfold & 30° rotation (`:00`, 850 ms)
  - Per-minute crease & rim-tab slide (260 ms)
  - Stage lock-in bounce (`:20` & `:40`, 480 ms)
- **Real Sun & Moon lighting, phases & eclipses** (`src/c/solar.c`):
  - Pure-integer compact Meeus ephemeris for instantaneous Sun and topocentric Moon ENU position, lunar phase illumination, chord-based lunar eclipse darkening, and observer-local solar eclipse detection (`Location` permission, 6-hour phone cache, `0.01°` movement threshold, per-minute RAM cache).
  - Shadows assume the watch lies flat with **12 o'clock facing North**: cast shadow length follows `h × cot(altitude)` (capped at `22 px`) and vanishes directly overhead. Polar day, polar night, and Southern Hemisphere noon shadows behave naturally.
  - At night in `Full day–night dimming`, light and shadows switch to the real Moon when above the horizon, paper brightness scales with lunar illumination (full/gibbous moons show full-bright paper casting crisp shadows on a dark slate mat), rim ticks flip to white, and the active hour accent flips to yellow. Contrast guards keep shadows and creases distinct across 64-color dimming steps.
- **Clay settings & live 24-hour preview** (`src/pkjs/config.js`, `src/pkjs/custom-clay.js`):
  - Organized into **Palette Presets**, **Display & Readouts**, **Lighting**, **Motion & Animations**, and **Paper & Crease Colors**, with conditional visibility for dependent controls.
  - 3 one-tap 64-color presets (**Washi & Indigo**, **Nocturne Jade**, **Terracotta Cream**) plus 10 individual 64-color pickers and an ES5 HTML5 Canvas 24-hour preview.

## Building & Running

Activate the Pebble virtualenv first:

```sh
source <path-to-pebble-venv>/bin/activate
pebble build
pebble doctor
pebble install --emulator gabbro
```

To install on a paired phone:

```sh
pebble install --phone <ip>
```

## Project Layout

```
src/c/app_state.h        Shared constants, settings struct, integer math helpers
src/c/origami_clock.c    Window lifecycle, MINUTE_UNIT ticks, animation scheduler, Quiet Time guard
src/c/origami_render.c/.h Envelope Fold geometry, sky lighting, rim readouts, layered drawing
src/c/raster.c/.h        Pure-integer AA polygon, shadow, line, disc, and vector-text renderer
src/c/settings.c/.h      Table-driven persistent settings (schema-versioned) and AppMessage inbox
src/c/solar.c/.h         Pure-integer Sun + Moon ephemeris, lunar phase, and eclipse calculations
src/pkjs/index.js        Clay bootstrap and cached geolocation sender
src/pkjs/config.js       Clay configuration schema
src/pkjs/custom-clay.js  Dynamic visibility and ES5 HTML5 Canvas 24-hour live preview
package.json             Project metadata, UUID, messageKeys
wscript                  Build rules
```
