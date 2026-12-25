# PROGRESS — Strange Instruments Challenge

## Preflight — Machine & Environment Audit (2026-12-25)

- **Host**: `Forge` — AMD Ryzen 5 7535U (12 threads), Radeon 680M iGPU, 11 GiB RAM (4.5 GiB available), 365 GiB free on `/home`, thermals nominal (34°C / 20°C).
- **OS**: Omarchy 4.6.3 (Arch-based Linux).
- **Compositor / Display**: **Niri 26.04** on Wayland (`WAYLAND_DISPLAY=wayland-1`, `NIRI_SOCKET=/run/user/1000/niri.wayland-1.2377.sock`). Output `eDP-1` at `1920x1200 @ 60.026 Hz`, logical `1280x800`, scale `1.5`.
  - Note: Niri is active (not Hyprland), though `/var/lib/omarchy-niri/current/bin/hyprctl` exists as a shim. Do not assume Hyprland-only IPC; use standard Wayland + Niri IPC (`niri msg`) where appropriate.
- **Compilers & Runtimes**:
  - `gcc` / `g++` 16.2.1, `cmake` 4.5.1, `ninja` 1.13.2, `pkg-config` 3.0.11
  - `rustc` / `cargo` 1.100.1
  - `python3` 3.14.10 (`gi`, `cairo`, `dbus`)
  - `go`, `node` v26.15.0
- **Native GUI & System Libraries**:
  - **GTK 4.24.2**, **libadwaita 1.10.0**, **gtk4-layer-shell 1.3.0**
  - **Qt 6.12.1** (`Qt6Core`, `Qt6Quick`, `Qt6Widgets`, `Qt6OpenGL`, `Qt6Multimedia`, `Qt6Svg`, `Qt6WaylandClient`)
  - **PipeWire 1.6.12** (`libpipewire-0.3`, `pw-dump`, `pw-link`, `pw-cat`, `pw-record`, `pw-play`, `wpctl`, `pactl`)
  - **PulseAudio (on PipeWire 1.6.12)**, **ALSA 1.2.16.1**
  - **Vulkan 1.4.363**, **OpenGL 1.2 / EGL 1.5**, **Cairo 1.18.6**, **Pango 1.58.2**, **SDL2 2.32.74**, **SDL3 3.4.22**
  - **xdg-desktop-portal** (Desktop, GNOME, GTK, Documents, PermissionStore), **D-Bus**, **MPRIS**
- **GUI Automation & Screenshot Capabilities**:
  - Real Wayland display is active; GUI apps can be launched natively.
  - `niri msg action screenshot-window`, `niri msg action focus-window`, `grim`, `slurp`, `wtype`, `wl-copy` are all installed.
  - Qt6 offscreen rendering (`QT_QPA_PLATFORM=offscreen`) is also available for deterministic automated UI tests.
- **Git & Project Workspace**: Initialized at `/home/brack/.gemini/antigravity/scratch/strange-instrument`.

---

## Milestone Log

- [x] **Preflight**: Audited Forge environment, toolchains, PipeWire, Wayland/Niri, GPU, and GUI test capabilities.
- [ ] **Phase 1 — Invention**: Generate 40+ ideas, shortlist 6, run originality searches (`UNIQUENESS.md`), prototype top 2–3, select final concept.
- [ ] **Phase 2 — Design**: Create `DESIGN.md`, explore 3 visual directions, produce rendered mockups, select strongest direction.
- [ ] **Phase 3 — Build**: Implement native Linux application, signature interaction first.
- [ ] **Phase 4 — Test, Break & Polish**: Automated tests, real GUI testing + screenshots, adversarial testing, 2 independent critiques, 5+ polish rounds (`ISSUES.md`).
- [ ] **Phase 5 — Ship**: Clean-checkout build, icon, screenshots, README, license, attributions, final verification.
