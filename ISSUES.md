# ISSUES — Defect Log & Polish Rounds

## Round 1 — Initial Live GUI & Visual Inspection (2026-12-25)

| ID | Severity | Defect | Root Cause | Status |
|---|---|---|---|---|
| #1 | High | Wavelength too long (~45 cells at 360 Hz), producing large soft blobs instead of crisp interference fringes | 24 kHz FDTD rate with `c2=0.45` gave `c*rate/f = 44.7` cells | Fixing in Round 1 (12 kHz FDTD 4× upsampled to 48 kHz + `c2=0.36` -> crisp ~10–14 cell wavelengths + 2× lower CPU!) |
| #2 | High | Top toolbar clips `Audio`, `Light`, `?` buttons when Niri tiles window to ~780px | Fixed widths + margins exceeded 760px minimum width | Fixing in Round 1 (compact responsive toolbar) |
| #3 | Medium | Button labels truncate (`Whisper Galle...`, `Helmholtz Fla...`, `Intensi...`) | Long text inside narrow 2/3-column grid buttons | Fixing in Round 1 (concise labels + tighter padding) |
| #4 | Medium | Sliders render as generic Qt Basic black circles | Unstyled `Slider` control | Fixing in Round 1 (custom Braun/Tektronix `InstSlider`) |
| #5 | Medium | Diffracted waves behind double slit appear dim compared to incident side | Linear `tanh` mapping suppresses delicate secondary fringes | Fixing in Round 1 (Schlieren gamma lift `pow(|p|, 0.68)` + tuned slit width) |
| #6 | Medium | Empty vertical margin above/below tank on taller Niri tiles + no in-tank preset caption | `160×104` aspect + no contextual apparatus caption | Fixing in Round 1 (`160×116` grid + subtle top-left apparatus header inside tank area) |
## Round 2 & 3 — Independent Design Critic, First-Time User & Live Profiling Fixes (2026-12-25)

| ID | Severity | Defect | Source | Status |
|---|---|---|---|---|
| #8 | High | Binaural L/R ear orientation inverted when facing right (`R` on top, `L` on bottom) | First-Time User + Design Critic | Fixed in Round 2 (both `WaveEngine` and `TankCanvas`: L up `-Y`, R down `+Y` at `0°`) |
| #9 | High | Right rail silently clipped `Undo/Redo`, `Capture & Export`, and `PipeWire Status` at 740px with no scrollbar | Design Critic + First-Time User | Fixed in Round 3 (zero-scroll layout at 740px + visible `ScrollBar.vertical` + moved Undo/Redo/Clear to top bar) |
| #10 | High | Live CPU usage at 119% due to per-pixel `pow`/`tanh`/`sqrt` in 60 FPS `TankCanvas::rebuildImage` | Live Profiling | Fixed in Round 2 (precomputed 513/256-entry RGB LUTs + 40 FPS visual refresh + `-ffast-math` AVX2) |
| #11 | High | `EMIT` and `L/R` canvas markers vanished over bright Energy antinodes; Acoustic Lens lacked crisp rim | Design Critic + First-Time User | Fixed in Round 2 (high-contrast pill badges + dark halos + crisp 1px optical rim on Acoustic Lens) |
| #12 | Medium | Oscilloscope L/R overlapped at 0° looking mono + cryptic `(CLICK)` label | Design Critic + First-Time User | Fixed in Round 2 (dual-lane L/R waveform + explicit `L/R WAVE · CLICK FOR XY PHASE`) |
| #13 | Medium | Contradictory toggle semantics (`Audio` dimmed when ON, `Open Edges` lacking state, `Light` colliding with optics) | Design Critic + First-Time User | Fixed in Round 3 (live green dot on `Sound`, `Edges: Open`/`Reflect`, `Light UI`/`Dark UI` in rail) |
| #14 | Medium | `Brush Size` misplaced under `EMITTER DRIVE`; `Reset` under `CAPTURE & EXPORT` | Design Critic + First-Time User | Fixed in Round 3 (Brush Width shown contextually for tools 1-4; Reset inline on Chamber Presets) |
| #15 | Medium | Status toast collided with top-left caption; bottom hint could overflow at 760px | Design Critic | Fixed in Round 3 (toast anchored at bottom-center above hint; hint width clamped + elided) |
| #16 | Medium | `InstButton`/`InstSlider` lacked pressed state, tooltips, wheel/double-click reset, exact thumb math; `Tab` hijacked focus | Design Critic | Fixed in Round 3 (pressed state, `ToolTip`s, wheel + double-click reset, centered thumb math, `V` cycles viz, `Esc` returns to Probe) |
| #17 | Low | `Energy` vs `Intensity` mismatch, `Save JSON` jargon, raw grid coords | Design Critic | Fixed in Round 3 (unified `Energy`, `Save`/`Load` with `Ctrl+S`/`Ctrl+O`, calibrated `cm` coordinates, clip-red meters) |

