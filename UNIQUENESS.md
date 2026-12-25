# UNIQUENESS — Originality & Prior Art Investigation

> Note: We do not claim absolute uniqueness. Below is a record of the searches conducted across GitHub, Flathub, GNOME Circle, KDE Applications, Hacker News, Reddit, and open-source communities, the closest existing tools discovered, and our resulting decisions.

## Summary Verdict

| # | Shortlisted Concept | Closest Existing Tools | Verdict |
|---|---|---|---|
| 1 | PipeWire Virtual Acoustic Room | `Nothingman333/Spatial-Linux`, `noble6/resona`, `EasyEffects`, `Ossia Score`, `IEM Plugin Suite` | **Rejected** (crowded space) |
| 2 | **2D Acoustic Wave Tank & Binaural Virtual Hydrophone** | `euiyun.com/wave-lab` (web), `Ciwiruk/rust_wave_simulation_2d` (no audio), Falstad Ripple Tank (no audio), `Planeverb` (research lib) | **SURVIVES — Prototype A** |
| 3 | ANS Photoelectronic Optical Synthesizer | `Virtual ANS` (native Linux), `nhthn/canvas`, `grz0zrg/fsynth` | **Rejected** (direct Linux equivalents exist) |
| 4 | **Binary Auscultation Stethoscope** | `19h/apeiron` (visual Hilbert only), `binvis.io`, `cantor.dust`, `Veles`, `aplay -t raw` | **SURVIVES — Prototype B** |
| 5 | Analog Differential-Equation Computer | `pavel-krivanek/The-Analog-Thing-Simulator`, `falstad/circuitjs1` | **Rejected** (direct equivalent exists) |
| 6 | 2D Optical Breadboard & Caustics Lab | `ricktu288/ray-optics` (`phydemo.app/ray-optics`) | **Rejected** (well-covered with dispersion & caustics) |

---

## Detailed Findings by Candidate

### Candidate 1: PipeWire Virtual Acoustic Room
- **Searches performed**:
  - `pipewire spatial audio per application room gui linux github`
  - `linux desktop audio mixer 2d room binaural hrtf drag apps`
  - `flathub gnome kde spatial audio soundstage pipewire mixer`
  - `reddit linux pipewire move audio streams 3d space headphones`
- **Closest prior art**:
  - `Nothingman333/Spatial-Linux` — native PipeWire virtual room + HRIR + per-app control.
  - `noble6/resona` — PySide6/QML PipeWire HRTF spatial audio with per-app profiles.
  - `EasyEffects` (Flathub) — convolver/HRIR spatializer.
  - `Ossia Score` — 2D/3D spatial audio trajectory canvas.
- **Decision**: **Rejected.** Even with drawable acoustic walls, the core space of PipeWire spatial audio mixers is already actively served by multiple Linux apps.

### Candidate 2: 2D Acoustic Wave Tank & Binaural Virtual Hydrophone
- **Searches performed**:
  - `"virtual hydrophone" 2d wave tank simulator audio listen github`
  - `real-time 2d acoustic fdtd wave simulator sound output linux desktop`
  - `interactive ripple tank simulator microphone listen interference doppler`
  - `flathub kde gnome physics wave tank acoustics simulator linux`
  - `hacker news OR product hunt 2d acoustic wave tank listen microphone audio`
  - `"wave lab" euiyun OR "acoustic wave" pipewire input simulator linux`
  - `pipewire audio into 2d wave simulation acoustic chamber reverb github`
  - `reddit r/linux acoustic wave simulator OR binary sonification desktop app`
  - `kde apps OR gnome circle physics acoustics synthesizer desktop instrument`
- **Closest prior art**:
  - **Wave Lab** (`euiyun.com/wave-lab`) — browser-based 2D FDTD demo with interference, Doppler, and room modes; web-only, no native PipeWire audio injection or desktop instrument ergonomics.
  - **`Ciwiruk/rust_wave_simulation_2d`** — Rust `egui` 2D staggered-grid FDTD visualizer with a visual oscilloscope probe; **visual only, no live audio output or input**.
  - **Falstad Ripple Tank / PhET Wave Interference** — educational web/Java applets; no true audio-rate FDTD synthesis or live audio routing.
  - **Microsoft Planeverb** — academic C++ research library for game audio occlusion, not an interactive desktop instrument.
  - **Seiche Acoustics / Wayverb / k-Wave** — offline 3D room impulse / ultrasound modeling, not a live tactile 2D wave tank.
- **Gap identified**: No native Linux desktop application couples a real-time 2D FDTD physical wave tank directly to PipeWire—letting you draw walls, slits, parabolic reflectors, and refractive acoustic lenses, drag emitters to hear physically emergent Doppler shifts through a **movable binaural stereo hydrophone**, and even inject live PipeWire audio/mic input into the tank as a physical acoustic wave source.
- **Decision**: **SURVIVES — Proceed to Prototype A.**

### Candidate 3: ANS Photoelectronic Optical Synthesizer
- **Searches performed**:
  - `"virtual ans" linux optical synthesizer paint sound spectrogram github`
  - `product hunt OR hacker news "virtual ans" OR "analog computer" OR "ray optics" linux`
  - `kde apps OR gnome circle physics acoustics synthesizer desktop instrument`
- **Closest prior art**:
  - **Virtual ANS** (`warmplace.ru/soft/ans/`, packaged in Nixpkgs) — mature native Linux ANS optical synthesizer.
  - **`nhthn/canvas`** (C++/SDL2/FFTW) — MetaSynth/ANS-inspired visual additive synth on Linux.
  - **`grz0zrg/fsynth`** (Fragment) — GPU shader spectral synth.
- **Decision**: **Rejected.** Direct native Linux equivalents already exist.

### Candidate 4: Binary Auscultation Stethoscope
- **Searches performed**:
  - `binary file sonification hilbert curve audio listen hex viewer github`
  - `"auditory" hex editor OR binary stethoscope OR listen to binary file linux`
  - `hacker news OR reddit binary file audio sonification reverse engineering tool`
  - `flathub OR "gnome circle" binary visualizer hilbert curve hex audio`
  - `"binary visualization" hilbert curve desktop app linux gtk qt rust github`
  - `"cantor.dust" OR "veles" OR "binvis" binary visualization audio sound`
  - `reddit r/linux acoustic wave simulator OR binary sonification desktop app`
  - `kde apps OR gnome circle physics acoustics synthesizer desktop instrument`
- **Closest prior art**:
  - **`19h/apeiron`** — Rust + wgpu Hilbert-curve binary visualizer with forensic color coding and hex inspector; **strictly visual, no audio**.
  - **`binvis.io`, `cantor.dust`, `Veles`** — visual-only binary inspection tools.
  - **`advancedresearch/hilbert_image_to_sound`** — Rust library for image-to-sound Hilbert scanning, not a binary forensic GUI.
  - **`aplay -t raw` / Audacity Raw Import / `MaxAlyokhin/binary-synth`** — raw linear PCM playback or ambient noise scripts, lacking an interactive spatial Hilbert map + perceptual acoustic stethoscope.
- **Gap identified**: No native Linux desktop instrument pairs a navigable Hilbert-curve binary entropy tapestry with a live, pleasant, perceptually meaningful **acoustic stethoscope** over PipeWire so you can glide across any local file and distinguish ELF code, strings, tables, padding, and compression by ear.
- **Decision**: **SURVIVES — Proceed to Prototype B.**

### Candidate 5: Analog Differential-Equation Computer
- **Searches performed**:
  - `analog computer simulator patch cords differential equations oscilloscope linux github`
  - `"analog computer" interactive emulator lorenz attractor patchbay desktop`
  - `product hunt OR hacker news "virtual ans" OR "analog computer" OR "ray optics" linux`
- **Closest prior art**:
  - **`pavel-krivanek/The-Analog-Thing-Simulator`** — virtual patchbay analog computer with integrators, summers, and virtual oscilloscope.
  - **`falstad/circuitjs1`** — interactive circuit/op-amp simulator with built-in scopes.
- **Decision**: **Rejected.** Direct interactive analog computer simulator already exists.

### Candidate 6: 2D Optical Breadboard & Spectral Caustics Lab
- **Searches performed**:
  - `2d ray optics simulator prism dispersion caustics desktop linux github`
  - `product hunt OR hacker news "virtual ans" OR "analog computer" OR "ray optics" linux`
- **Closest prior art**:
  - **`ricktu288/ray-optics`** (`phydemo.app/ray-optics`) — feature-complete 2D ray optics simulator with prisms, Cauchy chromatic dispersion, caustics, and WebGPU acceleration.
- **Decision**: **Rejected.** Well-served by `ricktu288/ray-optics`.
