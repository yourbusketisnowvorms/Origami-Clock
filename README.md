# Origami Clock

An original geometric origami Pebble watchface targeting **gabbro** (Pebble Round 2, 260×260 64-color circular display).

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
- **Minute (by fold):** `:00` flat square diamond → `:01–:20` right wing folds inward to the center spine → `:20–:40` left wing folds inward to form a dart → `:40–:59` bottom tail folds up over both wings, then unfolds and rotates 30° at `:00`.
- **Minute (exact):** Follow the folded triangular **rim tab** floating around the outer perimeter at `minute × 6°`.

## Features

- **Envelope Fold & Animations:** Single two-sided paper form with 3 toggleable animations — top-of-hour unfold & 30° rotation (`:00`, 850 ms), per-minute crease & rim-tab slide (260 ms), and stage lock-in bounce (`:20` & `:40`, 480 ms) — automatically paused during Quiet Time.
- **Dial & Readouts:** Minimal (12 notches), None, or Marked (12 + 60 dots, default) rim ticks; optional floating minute tab; step or smooth hour tip motion; and optional **Time** (`Hour` or `H:MM`, 12-hour/24-hour) and **Date** (`Day`, `Weekday`, `Month`, `Weekday + Day` default, `Month + Day`, `M/D`, `D/M`, or `Full`) readouts replacing the 6 / 12 o'clock ticks and automatically flipping or stacking to avoid the paper and minute tab.
- **100% Vector Rendering:** Pure-integer 1/16-px anti-aliasing with rounded edge coverage and zero bundled fonts — single-pass convex polygon fills, capsule-culled crease lines, hue-preserving flap self-shadows, non-stacking floating dial cast shadows that preserve painted markings underneath, an optional **Soft Cast Shadows** toggle (capped 3-ring Interleaved Gradient Noise penumbra), and compact vector glyphs (`0–9`, `A–Y`, `:`, `/`).
- **Sun & Moon Lighting:** Compact pure-integer Meeus ephemeris computes Sun and topocentric Moon ENU position, lunar phase illumination, lunar eclipse darkening, and observer-local solar eclipse darkening. Watch-flat North-up cast shadows follow `h × cot(altitude)` (capped at `22 px`, zero overhead), handling polar day/night and the Southern Hemisphere naturally. At night in **Full day–night dimming**, lighting switches to the Moon, paper brightness scales with lunar illumination, rim ticks and 60-minute dots flip to white, and the active hour accent flips to yellow with contrast guards across all 64-color dimming steps.
- **Colors:** 3 one-tap 64-color presets (**Washi & Indigo**, **Nocturne Jade**, **Terracotta Cream**) plus 10 independent 64-color pickers.
- **Updates & Battery:** `MINUTE_UNIT` ticks only, per-minute RAM sky cache (zero flash wear), 6-hour phone location caching with `0.01°` drift threshold, and Quiet Time animation pause.
- **Live Preview:** Built-in Clay config preview rendered in real time with 24-hour time scrubber, Fold button, preset auto-detection, and dynamic visibility rules.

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
src/c/app_state.h         Shared constants, types, settings struct, and integer math helpers
src/c/origami_clock.c     Window lifecycle, MINUTE_UNIT ticks, animation scheduler, and Quiet Time guard
src/c/origami_render.c/.h Envelope Fold geometry, sky lighting, rim readouts, and layered drawing
src/c/raster.c/.h         Pure-integer 1/16-px AA polygon, shadow, line, disc, and vector-text renderer
src/c/settings.c/.h       Schema-versioned persistent settings and AppMessage inbox handler
src/c/solar.c/.h          Pure-integer Sun + Moon ephemeris, lunar phase, and eclipse calculations
src/pkjs/index.js         PebbleKit JS entry point, Clay integration, and location throttling
src/pkjs/config.js        Clay settings schema
src/pkjs/custom-clay.js   Dynamic visibility rules and live ES5 HTML5 canvas preview
package.json              Project metadata, UUID, platforms, permissions, and messageKeys
wscript                   Build rules
```
