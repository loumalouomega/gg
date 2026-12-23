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

- [x] **Kinematic Physics, Double Jump, Crouch & Air-Dash**: Accelerating gravity & terminal velocity, ground acceleration/friction, **Double Jump** (`W` ×2), **Crouch / Bend Down** (`S`/`Down` to duck high beams or fast-fall), **Air-Dash** (`F` or airborne `Space`), and ballistic projectile trajectories with velocity-aligned glyphs
- [x] **Expanded 5-Attack Player Arsenal**: Fast 3-hit combos (`J`), Strong/Heavy poise breakers (`K`), **Aerial Plunge Slams** (airborne `K`), ballistic **Long-Range Attacks** (`U`), and **Class Power Arts** (`I`)
- [x] **Enemy Menace & Screen Rumble**: Graduated 2D screen shake, heavy boss footstep tremors, telegraph build-up rumbles, and viewport dread vignettes
- [x] **Towering Bosses & Battle Taunts**: 7–9 row imposing boss silhouettes that tower over the player and deliver randomized battle-start & Phase II quotes
- [x] **Color-Coded Telegraphs & Expanded Boss Arsenals**: 10 distinct attack types (melee, ranged volleys, powers, skyfall meteor pillars, screen-spanning beams, seismic shockwaves) with color-coded asterisk telegraphs so players can read and evade each attack
- [x] **Poise & Stagger**: Visible boss poise gauge that breaks into punishable stagger windows with bonus critical damage
- [x] **Parry, Deflect & Perfect Dodge Counter**: Timed parry (`P`/`V`) to deflect attacks and shatter boss poise, plus stamina refill & empowered counter-strikes on Perfect Dodge rolls
- [x] **Hit-Stop & Impact Juice**: Freeze-frames on heavy hits, directional knockback & spark bursts, and floating combat popups (`-34`, `DODGE!`, `PARRY!`, `COUNTER!`, `STAGGER!`)
- [x] **Richer Multi-Frame Animations**: Animated stride/wing/hover cycles, 3-frame tumble rolls, multi-row slash arcs, and boss death collapse frames
- [ ] **Arena Geometry & Hazards**: Elevated platforms/ledges, destructible pillars, and lingering hazard pools (fire, frost, abyss)
- [ ] **Fog Gate Intro**: Short atmospheric walk-in and boss title reveal before combat begins

---

## Phase 1.5 — Visual Fidelity, Combat Precision & Effects

**Goal**: Elevate visual readability, animation craft, and frame-accurate combat feel.

- [ ] **Higher Resolution Rendering**: Support larger virtual canvases and dynamic terminal scaling (120×36, 160×48, and beyond), plus an optional sub-cell half-block / Braille high-resolution mode with crisp aspect-ratio scaling and responsive HUD layout
- [ ] **Proper Keyframe Animations**: Dedicated multi-frame animation sheets with anticipation, strike, follow-through, recovery, stagger, and death transitions for every player class and boss archetype (replacing single-pose swaps)
- [ ] **Refined Hitboxes & Hurtboxes**: Multi-zone hitboxes/hurtboxes aligned precisely to sprite limbs, weapon arcs, and boss weak spots, plus an optional `--debug-hitboxes` overlay flag for tuning and verification
- [ ] **Invulnerability Times (i-frames) Polish**: Frame-accurate, tunable i-frame windows across dodge rolls, air-dashes, parry recoveries, post-hit knockback, and boss phase shifts, paired with clear silhouette flicker/outline feedback
- [ ] **Impact Feedback & Visual Effects**: Layered hit-flash frames, directional slash/spark trails, expanding shockwave rings, persistent scorch marks and floor dust, weapon-clash bursts, brief screen-flash accents, and tuned hit-stop & micro-rumble curves

---

## Phase 2 — Audio, Procedural World & Progression

**Goal**: Add atmospheric audio and expand beyond single-arena encounters into full procedural runs.

- [ ] **Music & Sound Effects**: Procedural chiptune / synthesized boss music with Phase II tempo escalation, menu/victory/defeat motifs, and crisp combat SFX (optional zero-dependency audio backend with `--mute` flag)
- [ ] **Pre-Boss Gauntlet**: Side-scrolling procedural corridors with minor enemies and a bonfire checkpoint before the fog gate
- [ ] **Expanded Boss Catalog**: 8+ predefined boss templates, multi-part bosses, and rare dual-boss encounters
- [ ] **Procedural Arena Themes**: Cathedral, Iron Crypt, Sunken Ash, and Belfry tilesets paired with boss titles
- [ ] **Character Growth & Loadouts**: Additional classes (Cleric, Berserker, Archer), selectable starting weapons, and between-boss relics/upgrades
- [ ] **Endless Boss Rush & Daily Seeds**: Seeded leaderboards/run summaries and escalating boss-rush gauntlets

---

## Phase 3 — Portability, Data-Driven Content & Library API

**Goal**: Make `gg` rock-solid across platforms and cleanly reusable as a C library.

- [x] **Cross-Platform Terminal Layer**: Native Windows Console (Win32 Virtual Terminal) backend alongside POSIX `termios` with automated `windows-x86_64` CI & Release builds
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
