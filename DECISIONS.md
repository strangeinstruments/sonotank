# DECISIONS — Architecture & Product Choices

## 1. Concept Selection: `Sonotank` (2D Acoustic Wave Tank & Binaural Hydrophone)
- **Evaluated prototypes**:
  - **Prototype A (`Sonotank`)**: C++20 2D FDTD acoustic solver at 24 kHz audio rate (`160×112` grid) compiled with `-O3 -march=native` ran 1.0 full second of audio-rate PDE stepping in **281 ms** (28% of 1 CPU core, <2.5% of total 12-thread CPU), and opened a stereo float32 48 kHz PipeWire (`libpulse-simple`) stream cleanly.
  - **Prototype B (`Auscult` binary stethoscope)**: Analyzed `/usr/bin/ls` in 1.41 ms, but visually overlapped with existing Rust Hilbert-curve binary visualizers (`19h/apeiron`, `binvis.io`), and relied on an arbitrary audio mapping rather than an emergent physical phenomenon.
- **Why `Sonotank` won**:
  - Immediate 10-second visceral reaction: waves ripple visibly AND you physically hear interference nodes, reflections, refraction, and Doppler shifts emerge directly from the PDE—nothing is faked.
  - Unique in the native Linux ecosystem (`UNIQUENESS.md`).
  - Deeply rewards native compiled C++ + PipeWire low-latency audio + HiDPI Wayland rendering.

## 2. Native Technology Stack: C++20 + Qt 6 Quick (QML) + PipeWire (`libpulse-simple`)
- **Why C++20 + Qt 6 Quick**:
  - Qt 6.12.1 (`Qt6Core`, `Qt6Quick`, `Qt6QuickControls2`, `Qt6Svg`, `Qt6WaylandClient`), CMake 4.5.1, Ninja 1.13.2, and GCC 16.2.1 are all pre-installed on the reference Linux desktop.
  - Zero external crate downloads or network dependency required to build offline from a clean checkout!
  - C++20 gives bare-metal SIMD/auto-vectorized performance for the real-time 24 kHz FDTD audio thread, while Qt Quick gives crisp HiDPI Wayland UI, smooth 60 FPS `QQuickPaintedItem` / GPU-uploaded texture rendering, native keyboard shortcuts, light/dark palette support, and deterministic offscreen + live Wayland testing.
- **Why `libpulse-simple` (over PipeWire 1.6.12's `pipewire-pulse`)**:
  - Pre-installed (`libpulse 17.0` + `PipeWire 1.6.12`), ultra-reliable blocking write/read on dedicated real-time audio threads, works identically on every modern Linux desktop running PipeWire or PulseAudio with zero config changes.
  - Supports both stereo float32 playback (binaural hydrophone output) AND optional live mono capture (PipeWire microphone/loopback input into an emitter), with graceful offline/denied fallback if audio hardware is unavailable.

## 3. Physics & Audio Coupling Design
- **Grid**: `160 × 104` cells (`16,640` floats ≈ 65 KB, fits comfortably inside L1/L2 cache).
- **Solver rate**: `24,000 Hz` internal FDTD step rate, upsampled 2× via linear/cubic interpolation to `48,000 Hz` stereo float32 PipeWire output (giving 12 kHz acoustic bandwidth, warm and alias-free, at ~18% of 1 core).
- **Numerical stability**: CFL parameter $c^2 \le 0.48$ strictly clamped; soft-limiting tanh safety guard prevents any blowup even under extreme resonance or user-drawn cavities; 10-cell quadratic PML-style absorbing boundary sponge around tank edges (toggleable to hard reflective tank walls!).
- **Binaural Hydrophone**: Two pressure probes (Left & Right capsules) separated by `4.0` grid cells along a user-rotatable axis (`angle`), sampled with bilinear interpolation so dragging the hydrophone is silk-smooth with zero grid-stepping zipper noise!
- **Real-time Doppler**: Emitter positions are interpolated smoothly per audio sample when dragged, so moving an emitter compresses wavefronts ahead of it and stretches them behind it—producing physically genuine Doppler pitch shifts!
- **Materials**:
  - **Air / Water Medium** ($c^2 = 0.45$, low damping)
  - **Reflective Wall** (Brass/Stone barrier, $c^2 = 0$, rigid Neumann boundary)
  - **Acoustic Lens / Slow Medium** (Refractive Acrylic, $c^2 = 0.14$, bends waves by Snell's law!)
  - **Anechoic Foam / Absorber** (High damping, kills reflections)
  - **Eraser** (Restores open medium)
