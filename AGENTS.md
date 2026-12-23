# AGENTS.md — Good Game (`gg`)

Instructions and conventions for AI coding agents and contributors working on **Good Game (`gg`)**.

---

## Project Overview

**Good Game (`gg`)** is a 2D side-scrolling ASCII Souls-like terminal boss-rush game written in portable **ISO C99** with **zero external library dependencies**.

- Public entry API: [`include/gg/gg.h`](include/gg/gg.h) (`gg_config_default()`, `gg_run()` -> `enum gg_outcome`)
- Roadmap & planned milestones: [`doc/roadmap.md`](doc/roadmap.md)
- User documentation & controls: [`README.md`](README.md)

---

## Build, Run, and Test

```sh
make          # Build release binary ./gg
make test     # Build and run headless unit test suite ./test_gg
make debug    # Rebuild ./gg with -g -O0
make clean    # Remove object files and binaries
./gg --help   # Inspect CLI options
```

Every change must compile with **zero warnings** under:

```text
-std=c99 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror
```

---

## C Coding Standards & Constraints

Follow classic UNIX C99 style consistently across `include/`, `src/`, and `tests/`:

- **Standard**: Strict ISO C99 + POSIX.1-2008 (`_POSIX_C_SOURCE=200809L`). Do not use C11+ features or compiler-specific GNU extensions.
- **Zero External Dependencies**: Do not add `ncurses`, SDL, or third-party libraries. Use only standard C99 (`libc`, `libm`) and POSIX headers (`termios.h`, `unistd.h`, `sys/ioctl.h`, `signal.h`, `time.h`).
- **Formatting**:
  - Tab indentation (8-column width).
  - K&R brace placement (`{` on same line for control flow, new line for function definitions).
  - Soft 80-column line limit where practical.
  - Use `/* ... */` block comments only (avoid `//` comments).
  - `snake_case` for functions, structs, fields, and files; `UPPER_SNAKE_CASE` with `GG_` prefix for macros and enum constants.
- **Headers & Include Guards**:
  - Every header under `include/gg/` uses `#ifndef GG_<NAME>_H` and must be self-contained.
  - Never define local macros that collide with header guards (e.g., avoid `GG_PLAYER_H` for dimensions — use `GG_PLAYER_HEIGHT`).
- **Library Boundary**:
  - Keep `src/main.c` as a thin CLI wrapper around `gg_run()` in `src/game.c`.
  - Keep game state inside structs (`struct gg_world`, `struct gg_renderer`, `struct gg_config`) rather than adding mutable global state (the sole exception is signal/termios cleanup state in `src/term.c`).

---

## Module Map

| Path | Responsibility |
| --- | --- |
| `include/gg/gg.h`, `src/game.c`, `src/main.c` | Public entry API, fixed-timestep loop (30 FPS), screen state machine, CLI flags |
| `include/gg/types.h` | Core constants, enums (`gg_class_id`, `gg_outcome`, `gg_color`), `gg_aabb` helpers |
| `include/gg/rng.h`, `src/rng.c` | Deterministic `xorshift64*` PRNG with SplitMix64 seeding |
| `include/gg/term.h`, `src/term.c` | POSIX `termios` & Win32 Console Virtual Terminal raw mode, input parser, safe terminal restore |
| `include/gg/player.h`, `src/player.c` | Class specs, kinematic physics, double jump, air-dash, roll i-frames, Parry, 5-attack kit, flasks |
| `include/gg/boss.h`, `src/boss_catalog.c` | Towering 7–8 row predefined boss templates (5 moves each), battle/Phase II quote pools, procedural modifiers |
| `src/boss_gen.c` | Procedural boss synthesizer (5 native + 2 inherited moves + modifier + title + intro quote) |
| `src/boss_ai.c` | Boss state machine (`IDLE`, `CHASE`, `TELEGRAPH`, `ACTIVE`, `RECOVERY`, `STAGGERED`, `PHASE_SHIFT`), ballistic arcs |
| `include/gg/world.h`, `src/world.c` | 160-col 2D world, ballistic projectiles, player/boss hazards, hit-stop, rumble, popups, afterimages |
| `include/gg/render.h`, `src/render.c` | Flicker-free double-buffered ANSI canvas, towering sprites, quote bubbles, colored asterisk telegraphs, poise bar |
| `tests/test_gg.c` | Headless automated C unit tests |
| `site/`, `.github/workflows/` | Static download website (GitHub Pages), CI matrix, and automated Release packaging |

---

## Key Invariants to Preserve

1. **Terminal Safety**: Any exit path (normal quit, error, `SIGINT`, `SIGTERM`, Ctrl-C) must restore original `termios` attributes, show the cursor (`\x1b[?25h`), and leave the alternate screen buffer (`\x1b[?1049l`).
2. **Flicker-Free Output**: Render into `struct gg_renderer`'s 2D cell buffer and flush once per frame using explicit row cursor addressing (`\x1b[<row>;1H`). Never scatter raw `printf()` calls across gameplay code or rely on `\n` in raw mode (`OPOST` is disabled).
3. **Deterministic Simulation**: Always use `struct gg_rng` (`gg_rng_next`, `gg_rng_range`, `gg_rng_float`) — never `rand()`/`srand()`. Identical `--seed` values must always synthesize the same procedural boss and opening quote.
4. **Procedural Boss Fairness**: Bosses are synthesized from towering predefined templates (`boss_catalog.c`, `height >= 7`) by combining a primary archetype (5 native moves) with 2 inherited moves from a distinct secondary archetype plus a modifier. Keep telegraphs reactable (`>= 10` ticks in Phase II, `>= 16` ticks for screen-spanning attacks) and render color-coded asterisk danger cues before active hitboxes.
5. **Headless Testability**: Core simulation (`rng`, `player`, `boss_*`, `world`, and off-screen `render` canvas population) must remain testable without a live TTY.

---

## Verification Checklist

Before finalizing changes:

- Run `make clean && make && make test` and confirm zero warnings and all unit tests pass.
- When changing gameplay mechanics, classes, or boss generation, add or update corresponding assertions in `tests/test_gg.c`.
- When changing terminal rendering or input handling, smoke-test `./gg --seed <num>` inside a PTY (e.g., 80x24) to confirm clean rendering and terminal restoration.
- Keep `README.md` and `doc/roadmap.md` in sync with new classes, bosses, CLI flags, controls, or completed milestones.
