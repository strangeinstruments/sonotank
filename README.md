# Sonotank — Draw sound. Hear space.

*A native Linux acoustic wave tank where you sculpt walls, lenses and absorbers, move a binaural hydrophone through the resulting waves, and hear the physics in real time.*

![Sonotank — Double Slit Interference in Darkroom Schlieren Mode](docs/screenshots/sonotank_double_slit.png)

> **Experimental 2D Acoustic Instrument (`v0.1.0`):** Sonotank solves a real-time 2D finite-difference time-domain (FDTD) wave equation for interactive exploration and creative sound design. Its simulations and exported impulse responses are stylized 2D wave-tank acoustics—not calibrated 3D architectural or room-acoustics predictions.

---

## The Signature Experience

Launch Sonotank and it opens directly into the **Double Slit** chamber. A 560 Hz emitter pulses against a rigid brass twin-aperture wall, casting crisp silver-cyan interference fringes across the tank.

Grab the twin-capsule **L/R binaural hydrophone** and drag it vertically across the interference zone:
- On bright antinodes, the stereo tone swells cleanly in your headphones.
- Slide it a few centimeters onto a dark nodal line and the sound **vanishes into silence**—emitted purely by destructive wave interference in the PDE grid.
- Scroll the mouse wheel (or press `Q` / `E`) to rotate your virtual ears, and click the live oscilloscope to switch to **XY Binaural Phase** and watch the stereo phase ellipse open and collapse in real time.

Then grab **Wall (`2`)**, **Lens (`3`)**, or **Foam (`4`)** and paint directly into the living waves—or drag the **EMIT** transducer across the tank to hear real, emergent **Doppler pitch bending** from wavefront compression.

---

## Gallery

| Standing-Wave Energy & Silent Nodal Lines | Drafting Vellum (Light) — Acoustic Lens |
|---|---|
| ![Standing-Wave Energy](docs/screenshots/sonotank_energy.png) | ![Acoustic Lens Light](docs/screenshots/sonotank_lens_light.png) |

| Whispering Gallery Pulse & Dual-Lane Binaural Scope | Parabolic Dish Caustic Mode |
|---|---|
| ![Whispering Gallery Compact](docs/screenshots/sonotank_compact.png) | ![Parabolic Dish](docs/screenshots/sonotank_parabolic.png) |

---

## Seven Chamber Presets

1. **Double Slit** — Twin-aperture brass barrier demonstrating constructive antinodes and silent destructive-interference nodal lines.
2. **Parabolic Dish** — Curved reflector that gathers periodic acoustic pulses onto a sharp focal point at the hydrophone.
3. **Whispering Gallery** — Elliptical chamber where waves emitted at Focus 1 travel around the walls and re-converge at Focus 2.
4. **Acoustic Lens** — Biconvex slow-medium acrylic lens ($n \approx 1.81$) that visibly shortens wavelengths and focuses passing wavefronts.
5. **Doppler Orbit** — Automatically orbiting emitter producing continuous emergent Doppler pitch sweeps as it approaches and recedes from the hydrophone.
6. **Helmholtz** — Narrow-necked acoustic flask driven by a frequency sweep to excite cavity resonance.
7. **Blank Tank** — Open anechoic drafting tank ready for freehand plucking and custom geometry sculpting.

---

## Capabilities

- **Stereo PipeWire Output**: Streams real-time 48 kHz stereo float32 audio directly from the two bilinearly sampled hydrophone capsules (`libpulse-simple` on PipeWire or PulseAudio), with graceful fallback to visual-only mode if audio hardware is unavailable.
- **Live Microphone Input**: Switch Emitter Drive to **Live Mic** to inject live PipeWire audio/microphone input directly into the 2D wave tank as a physical pressure source.
- **Sculptable Materials**: Paint rigid reflective **Walls**, refractive slow-medium **Lenses**, anechoic absorbing **Foam**, or **Erase** back to open medium, with Undo/Redo (`Ctrl+Z` / `Ctrl+Shift+Z`) and toggleable absorbing/reflective tank edges.
- **Chamber Saving & Loading**: Save and reload custom tank geometries and transducer setups as compact RLE-encoded JSON (`Ctrl+S` / `Ctrl+O`, stored locally in `~/Documents/Sonotank/`).
- **WAV Recording & Experimental RIR Export**: Record live stereo binaural hydrophone audio to 48 kHz 16-bit PCM `.wav`, or press `X` (**Export RIR**) to render a 1.5-second stereo impulse response `.wav` of your 2D chamber for creative convolution effects in EasyEffects, Ardour, or DAWs.
- **Three Display Modes & Two Themes**: Cycle **Wave** (Schlieren pressure), **Energy** (time-averaged standing-wave intensity), and **Caustic** (`V`), in **Darkroom Schlieren** or **Drafting Vellum** light appearance (`T`).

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
| `Ctrl+S` / `Ctrl+O` | Save / Load custom chamber |
| `C` / `R` | Clear barriers / Reset current preset |
| `X` | Export 1.5s experimental stereo RIR `.wav` |
| `T` | Toggle Darkroom Schlieren / Drafting Vellum theme |
| `Esc` / `?` / `Ctrl+Q` | Return to Probe / Keyboard overlay / Quit |

---

## Requirements & Build Instructions

### Linux / Wayland Requirements
- **OS / Display**: Modern Linux desktop with Wayland (tested on Arch/Omarchy with Niri 26.04 and HiDPI 1.5× scaling; also runs on X11 or Qt offscreen).
- **Audio**: PipeWire (with `pipewire-pulse`) or PulseAudio via `libpulse-simple`.
- **Toolchain & Libraries**: C++20 compiler (GCC/Clang), CMake ≥ 3.22, Ninja (or Make), `pkg-config`, Qt 6 (`Core`, `Gui`, `Quick`, `QuickControls2`, `Svg`, `Concurrent`, `Test`), and `libpulse`.

#### Install dependencies on Arch / Omarchy
```bash
sudo pacman -S base-devel cmake ninja pkgconf qt6-base qt6-declarative qt6-svg libpulse
```

#### Build, test, and run from source
```bash
git clone https://github.com/strangeinstruments/sonotank.git
cd sonotank
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/sonotank
```

#### Optional local desktop installation
```bash
cmake --install build --prefix ~/.local
```
Installs the `sonotank` binary, `.desktop` launcher entry, and SVG icon under `~/.local`.

---

## Known Limitations & Experimental Status

- **2D acoustic model, not 3D architectural physics**: Sonotank simulates a `160×116` 2D scalar wave grid at 12 kHz (4× upsampled to 48 kHz stereo). Exported RIR `.wav` files capture the creative 2D wave-tank character of your drawn geometry and are not calibrated acoustic predictions of physical rooms.
- **Direct local save paths**: `Save` (`Ctrl+S`), `Load` (`Ctrl+O`), WAV recording, and RIR export currently write directly to `~/Documents/Sonotank/` rather than opening an `xdg-desktop-portal` file chooser dialog.
- **Live Mic feedback**: Using **Live Mic** on open speakers (without headphones) can create acoustic feedback through the tank—headphones are strongly recommended.
- **CPU rendering**: Wave rendering uses precomputed LUTs on `QQuickPaintedItem`; migrating the canvas upload to a dedicated GPU fragment shader is planned for a future release to further reduce active render CPU.

---

## Documentation

- [`DESIGN.md`](DESIGN.md) — Visual direction, interaction grammar, and rendered mockups
- [`UNIQUENESS.md`](UNIQUENESS.md) — Prior art and originality investigation
- [`DECISIONS.md`](DECISIONS.md) — Physics and native architecture decisions
- [`ISSUES.md`](ISSUES.md) — GUI test findings, independent critiques, and polish rounds
- [`PROGRESS.md`](PROGRESS.md) — Preflight audit and milestone log

---

## License & Attributions

Released under the [MIT License](LICENSE).  
Built with C++20, Qt 6 (LGPLv3 / GPLv3), and `libpulse-simple` (LGPLv2.1+) on PipeWire.
