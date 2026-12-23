# Good Game (`gg`) Roadmap

This document tracks the planned evolution of **Good Game (`gg`)**, a 2D side-scrolling ASCII Souls-like terminal action game written in portable ISO C99 with zero external dependencies.

---

## Phase 0 — Proof of Concept (Current)

**Goal**: Deliver a playable, flicker-free terminal boss-rush POC with clean modular C99 architecture.

- [x] Zero-dependency POSIX terminal engine (`termios` raw mode, ANSI double-buffered rendering, signal-safe cleanup)
- [x] Fixed-timestep 30 FPS game loop and 2D side-scrolling camera across a 160-column arena
- [x] Souls-like combat fundamentals: HP, stamina management, dodge roll with invulnerability frames, committed attacks, healing flasks
- [x] Three starter classes: **Knight**, **Rogue**, and **Pyromancer**
- [x] Four handcrafted predefined boss templates (**Warden**, **Blademaster**, **Pontiff**, **Gargoyle**)
- [x] Procedural boss generator that remixes primary/secondary predefined templates, modifiers, stats, and titles from a deterministic seed
- [x] Telegraphed boss AI with danger-zone cues and Phase II enrage transitions
- [x] Iconic **YOU DIED** and **VICTORY ACHIEVED** banners
- [x] Headless unit test suite (`make test`)

---

## Phase 1 — Combat Depth & Game Feel

**Goal**: Deepen mechanical skill expression and make every clash feel weighty in ASCII.

- [ ] **Parry & Riposte**: Timed shield/blade parry window against melee telegraphs for high-damage critical ripostes
- [ ] **Poise & Stagger**: Boss stagger gauge that opens brief visceral punish windows after heavy attacks
- [ ] **Hit-Stop & Impact Juice**: Subtle freeze-frames on heavy hits, floating damage numbers, directional knockback arcs
- [ ] **Richer Multi-Frame Animations**: Distinct windup, strike, recovery, and death animations for all classes and boss templates
- [ ] **Arena Geometry & Hazards**: Elevated platforms/ledges, destructible pillars, and lingering hazard pools (fire, frost, abyss)
- [ ] **Fog Gate Intro**: Short atmospheric walk-in and boss title reveal before combat begins

---

## Phase 2 — Procedural World & Progression

**Goal**: Expand beyond single-arena encounters into full procedural runs.

- [ ] **Pre-Boss Gauntlet**: Side-scrolling procedural corridors with minor enemies and a bonfire checkpoint before the fog gate
- [ ] **Expanded Boss Catalog**: 8+ predefined boss templates, multi-part bosses, and rare dual-boss encounters
- [ ] **Procedural Arena Themes**: Cathedral, Iron Crypt, Sunken Ash, and Belfry tilesets paired with boss titles
- [ ] **Character Growth & Loadouts**: Additional classes (Cleric, Berserker, Archer), selectable starting weapons, and between-boss relics/upgrades
- [ ] **Endless Boss Rush & Daily Seeds**: Seeded leaderboards/run summaries and escalating boss-rush gauntlets

---

## Phase 3 — Portability, Data-Driven Content & Library API

**Goal**: Make `gg` rock-solid across platforms and cleanly reusable as a C library.

- [ ] **Cross-Platform Terminal Layer**: Add a Windows Console (Win32 Virtual Terminal) backend alongside POSIX `termios`
- [ ] **Embeddable Library API (`libgg`)**: Formalize `include/gg/gg.h` as a self-contained static library (`libgg.a`) with clean configuration, return status codes, and zero global state leaks
- [ ] **Data-Driven Boss & Class Specs**: Optional parser for loading custom boss templates and balance tables
- [ ] **Configurable Keybindings**: Support custom control layouts (Vim `hjkl`, WASD, arrow-first) via config file or CLI flags
- [ ] **Deterministic Replays**: Record seed + compact input stream for bug reports and boss-fight replays

---

## Phase 4 — Polish & Packaging

**Goal**: Prepare for wide terminal compatibility and distribution.

- [ ] **Terminal Compatibility Matrix**: Verify rendering and input across `xterm`, `alacritty`, `kitty`, `tmux`, `screen`, macOS Terminal/iTerm2, and Linux virtual consoles
- [ ] **Documentation & Man Page**: Add `doc/gg.6` manual page and architectural notes
- [ ] **Balance & Difficulty Tuning**: Playtest telemetry across all class/boss/modifier combinations to guarantee every procedural boss is tough but fair
- [ ] **Release Packaging**: Tagged releases, static build options, and package manager formulas
