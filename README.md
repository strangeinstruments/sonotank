# Sonotank

**A real-time 2D physical acoustic wave tank with a movable binaural hydrophone and live PipeWire sound.**

Sculpt acoustic chambers—double slits, parabolic reflectors, whispering galleries, refractive acrylic lenses, and anechoic foam—and literally *hear* the 2D acoustic wave equation at any point in the tank through two rotatable virtual ears streaming live stereo audio into PipeWire.

Nothing is faked: interference nodal silence, stereo interaural time differences, acoustic lens focusing, cavity reverberation, and Doppler pitch bending all emerge directly from solving $\frac{\partial^2 p}{\partial t^2} = c(x,y)^2 \nabla^2 p$ at audio rate in compiled C++20.

---

## Screenshots

| Darkroom Schlieren — Double Slit | Standing-Wave Energy & Silent Nodal Lines |
|---|---|
| ![Double Slit Darkroom](docs/screenshots/sonotank_double_slit.png) | ![Standing-Wave Energy](docs/screenshots/sonotank_energy.png) |

| Drafting Vellum (Light) — Acoustic Lens | Whispering Gallery Pulse & Binaural Scope |
|---|---|
| ![Acoustic Lens Light](docs/screenshots/sonotank_lens_light.png) | ![Whispering Gallery Compact](docs/screenshots/sonotank_compact.png) |

---

## What You Can Do in the First 10 Seconds

1. **Hear silent nodal lines**: In the default **Double Slit** chamber, drag the cyan/amber **L/R hydrophone** vertically across the interference fringes and listen as the pure tone swells on bright antinodes and vanishes into eerie silence on nodal lines.
2. **Rotate your virtual ears**: Scroll the mouse wheel (or press `Q` / `E`) to rotate the binaural hydrophone axis, and click the live **L/R Oscilloscope** to switch into **XY Binaural Phase** mode.
3. **Hear emergent Doppler shift**: Drag the amber **EMIT** transducer quickly across the tank (or choose **Doppler Orbit**) to hear real pitch bending caused by wavefront compression.
4. **Sculpt live acoustics**: Select **Wall** (`2`), **Lens** (`3`), **Foam** (`4`), or **Erase** (`5`) and paint directly into the living waves—or switch Emitter Drive to **Live Mic** to inject your real PipeWire microphone into a chamber you drew.
5. **Export physical Room Impulse Responses**: Press `X` (or click **Export RIR**) to render a clean 1.5-second, 48 kHz stereo **Room Impulse Response `.wav`** of your custom chamber for use in EasyEffects, Ardour, or any convolution reverb.

---

## Keyboard Controls

| Key | Action |
|---|---|
| `1` – `5` | Select tool: Probe, Wall, Lens, Foam, Erase |
| `Space` | Pause / Resume 2D FDTD wave simulation |
| `M` | Mute / Unmute PipeWire binaural output |
| `P` / Right-Click | Drop an acoustic impulse ping |
| `V` | Cycle display mode: Wave / Energy / Caustic |
| `Q` / `E` or `[` / `]` | Rotate binaural hydrophone ears (±15°) |
| `Arrow Keys` | Fine-move hydrophone (`Shift + Arrow` moves emitter) |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo / Redo geometry edits |
| `Ctrl+S` / `Ctrl+O` | Save / Load custom chamber (`~/Documents/Sonotank/`) |
| `C` / `R` | Clear barriers / Reset current preset |
| `X` | Export 1.5s stereo Room Impulse Response `.wav` |
| `T` | Toggle Darkroom Schlieren / Drafting Vellum theme |
| `Esc` / `?` / `Ctrl+Q` | Return to Probe / Keyboard overlay / Quit |

---

## Build & Run (Native Linux)

### Dependencies (Arch / Omarchy)
```bash
sudo pacman -S base-devel cmake ninja pkgconf qt6-base qt6-declarative qt6-svg libpulse
```
*(Works natively with PipeWire via `pipewire-pulse`, or standard PulseAudio. No Electron, no browser wrapper, no account or network required.)*

### Build, Test & Launch
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/sonotank
```

### Optional Local Desktop Install
```bash
cmake --install build --prefix ~/.local
```
This installs `sonotank`, its `.desktop` launcher entry, and its custom SVG icon into `~/.local`.

---

## Architecture & Project Documents

- `src/wave_engine.{h,cpp}` — Thread-safe C++20 2D FDTD acoustic solver (`160×116` grid at 12 kHz, 4× upsampled to 48 kHz stereo), bilinear binaural hydrophone sampling, 7 physical apparatus presets, JSON serialization, and offline stereo RIR `.wav` renderer.
- `src/audio_io.{h,cpp}` — Real-time PipeWire/PulseAudio stereo playback + optional live microphone capture + stereo WAV recorder, with graceful visual fallback when audio hardware is unavailable.
- `src/tank_canvas.{h,cpp}` — LUT-accelerated 40 FPS Schlieren / Energy / Caustic renderer with high-contrast transducer overlays and direct pointer manipulation.
- `src/scope_view.{h,cpp}` — Dual-lane L/R hydrophone oscilloscope & XY binaural phase Lissajous view.
- `src/Main.qml` — Keyboard-first native Qt 6 Quick instrument interface.

Additional engineering & design documentation:
- [`UNIQUENESS.md`](UNIQUENESS.md) — Prior art & originality search
- [`DESIGN.md`](DESIGN.md) — Visual direction, interaction grammar & mockups
- [`DECISIONS.md`](DECISIONS.md) — Technical & physics architecture choices
- [`ISSUES.md`](ISSUES.md) — Live GUI test defects, independent critic reviews & polish rounds
- [`PROGRESS.md`](PROGRESS.md) — Preflight audit & milestone log

---

## License & Attributions

Released under the [MIT License](LICENSE). Built with Qt 6 (LGPLv3 / GPLv3) and `libpulse-simple` (LGPLv2.1+) on PipeWire.
