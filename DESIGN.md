# DESIGN — Sonotank Visual & Interaction Brief

## Central Concept
**Sonotank** is a real-time 2D physical acoustic wave tank with a movable binaural hydrophone and live PipeWire sound. You sculpt physical acoustic chambers—slits, parabolic reflectors, whispering galleries, refractive lenses, and anechoic foam—and literally *hear* the wave equation at any point in the tank.

## The Feeling
Like standing in a dimly lit 1970s Swiss-German acoustic research laboratory (think Braun / Dieter Rams meets an optical Schlieren ripple tank and a precision brass Vernier caliper). Calm, tactile, instrument-grade, zero neon-cyberpunk clichés. Every pixel is either the living wave medium or a calibrated physical instrument readout.

## The Signature Moment (First 10 Seconds)
On launch, Sonotank opens directly into the **Double Slit** chamber with a gentle 330 Hz harmonic emitter already pulsing through two narrow brass apertures. Crisp silver-cyan interference fringes ripple across the dark slate tank, and a twin-capsule **binaural hydrophone** rests in the interference zone.
- The user drags the hydrophone across the fringes (or uses `Arrow` keys) → the live stereo tone swells on bright antinodes and **vanishes into silence** on dark nodal lines.
- The user clicks anywhere in the tank to drop a crisp acoustic **impulse** (or drags the emitter to hear real **Doppler pitch bending**).
- The user switches to **Wall** (`2`) or **Lens** (`3`) and draws directly into the living waves—seeing and hearing reflections and refraction instantly.

## Interaction Grammar
- **Direct Manipulation First**: The wave tank occupies ~80% of the window.
  - **Select / Probe mode (`1`)**: Drag the **Emitter** (amber circular transducer) or **Hydrophone** (cyan twin-capsule caliper); click empty water to drop an acoustic **Pluck/Impulse**; scroll wheel (or `[` / `]`) rotates the binaural hydrophone ear axis.
  - **Wall brush (`2`)**: Paint rigid reflective barriers (with Shift for straight lines).
  - **Lens brush (`3`)**: Paint refractive slow-medium acrylic lenses.
  - **Foam brush (`4`)**: Paint anechoic absorbing foam.
  - **Eraser (`5`)**: Carve open medium back out.
- **Keyboard Fluency**:
  - `Space` — Play / Pause wave physics
  - `M` — Mute / Unmute PipeWire audio
  - `P` — Drop impulse ping at emitter
  - `1–5` — Switch tools (Probe, Wall, Lens, Foam, Erase)
  - `Tab` — Cycle visualization mode (*Schlieren Wave*, *Standing-Wave Intensity*, *Combined Caustic*)
  - `Q` / `E` or `[` / `]` — Rotate binaural hydrophone orientation
  - `Arrow keys` — Fine-nudge hydrophone (1 cell; `Shift+Arrow` moves emitter)
  - `C` — Clear tank geometry (`R` resets current preset)
  - `T` — Toggle Dark / Light laboratory appearance
  - `?` — Toggle keyboard shortcut overlay
- **Compact Precision Instrument Rail** (right side, 272px wide, collapses cleanly on narrow windows):
  1. **Live Dual-Channel Hydrophone Oscilloscope** (L/R waveform + RMS dB meter + binaural phase indicator).
  2. **Chamber Presets** (Double Slit, Whispering Gallery, Parabolic Dish, Acoustic Lens, Doppler Track, Helmholtz Cavity, Open Tank).
  3. **Emitter Drive** (Tone Hz slider, Harmonic / Pulse / Pluck / Chord / **Live Mic Input** selector, Frequency & Gain controls).
  4. **Tank Physics & Actions** (Visualization mode, Open/Reflective tank edges, Brush size, Export WAV recording / Export Chamber RIR, Save/Load chamber JSON).

## Three Visual Directions Explored

### Direction A: "Darkroom Schlieren" (Selected — Dark Default + Warm Drafting-Paper Light Variant)
- **Palette (Dark)**: Deep optical-slate void `#0D1114`, brushed anodized instrument rail `#14191E`, hairline borders `#252E36`, crisp warm-ivory typography `#E6ECEF`, muted technical labels `#7E8C99`.
- **Wave Rendering**: Schlieren-inspired diverging scale—positive pressure crests in luminous ice-cyan/silver (`#8CE0F5` → `#E8FAFF`), negative troughs in deep Prussian indigo (`#102840`), zero pressure in quiet charcoal-slate (`#0C1116`). In *Intensity* mode, time-averaged acoustic energy glows warm amber-gold (`#E5A93C`) along antinodes and drops to obsidian along silent nodal lines.
- **Materials**: Rigid walls in warm matte brass/titanium (`#B8A88A` with subtle machined hatch), refractive lenses in translucent sea-glass teal (`#1F5B63`), anechoic foam in charcoal acoustic wedge texture (`#2B2729`).
- **Light Mode ("Drafting Vellum")**: Warm laboratory paper `#F4F2EC`, instrument rail `#EAE6DC`, wave crests in deep ink-teal `#0E5A6D`, troughs in warm vermilion-ochre `#B85A3A`, walls in graphite `#34393E`.
- **Why it wins**: Maximum physical legibility, unmistakable scientific-instrument gravitas, high contrast in both dark and light themes, zero generic "AI purple glow".

### Direction B: "Phosphor CRT Sonar" (Rejected)
- Monochrome P31 green phosphor (`#00FF66`) on pure black with circular polar graticule.
- *Critique*: Visually striking for 5 seconds, but fails to distinguish walls, refractive lenses, foam, and wave polarity cleanly; fatiguing in light mode and feels like a retro-gimmick rather than a modern precision instrument.

### Direction C: "Minimalist Architectural Blueprint" (Rejected)
- Stark royal-blue cyanotype background (`#123468`) with white technical hairlines.
- *Critique*: Charming for static geometry, but low dynamic range for subtle wave interference fringes and tiring during extended listening sessions.

## Typography, Motion & Accessibility
- **Typography**: Clean geometric sans (`Inter` / system sans) for UI labels + crisp tabular monospace (`JetBrains Mono` / system monospace) for all live readouts (Hz, dB, angle degrees, grid coords, RMS) so numbers never jitter horizontally.
- **Motion**: Physics runs at 60 FPS visual refresh; UI transitions are crisp 120ms cubic-out and honor reduced-motion preference.
- **Accessibility**: High-contrast WCAG AA+ text, full keyboard operation without requiring a mouse, accessible tool labels, clear focus rings, graceful empty/offline/audio-unavailable states.
