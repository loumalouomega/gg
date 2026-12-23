<div align="center">

<img src="doc/assets/icon.png" alt="Good Game (gg) icon" width="140" />

# Good Game (`gg`)

**A 2D side-scrolling ASCII Souls-like boss-rush game for your terminal.**

[![Standard: C99](https://img.shields.io/badge/standard-ISO%20C99-00599C?style=flat-square&logo=c&logoColor=white)](Makefile)
[![Dependencies: Zero](https://img.shields.io/badge/dependencies-zero-2ea44f?style=flat-square)](Makefile)
[![Platform: POSIX](https://img.shields.io/badge/platform-Linux%20%7C%20macOS-4c566a?style=flat-square&logo=linux&logoColor=white)](src/term.c)
[![License: MIT](https://img.shields.io/badge/license-MIT-d29922?style=flat-square)](LICENSE)
[![Status: POC](https://img.shields.io/badge/status-POC%20v0.1-e05d44?style=flat-square)](doc/roadmap.md)
[![Last Commit](https://img.shields.io/github/last-commit/loumalouomega/gg?style=flat-square&color=8957e5)](https://github.com/loumalouomega/gg/commits/master)

<br />

<img src="doc/assets/gameplay.gif" alt="Good Game terminal gameplay preview" width="748" />

*Live terminal capture of `./gg --seed 104` — class selection, 2D side-scrolling arena, telegraphed boss combat, and the classic Souls ending.*

</div>

---

## Highlights

- **Portable ISO C99, Zero Dependencies** — Compiles cleanly with `-std=c99 -Wall -Wextra -Wpedantic -Werror` using only standard C99 and POSIX `termios` + ANSI escape codes (no `ncurses` or third-party libraries).
- **Flicker-Free 2D Side-Scrolling Engine** — Double-buffered cell renderer flushed in a single write per frame across a 160-column arena with parallax ruins, sanctum pillars, flickering braziers, fog gates, and dynamic camera tracking.
- **Souls-Like Combat Fundamentals** — Manage HP and regenerating stamina, commit to light/heavy swings, roll through telegraphed strikes with invulnerability frames, drink limited healing flasks, and survive Phase II boss enrages.
- **Procedural Boss Synthesis** — Every seeded run composes a new boss by pairing a primary predefined archetype with an inherited signature move from a secondary archetype, a behavioral modifier, bounded stat scaling, and a generated title.
- **Clean Embeddable Architecture** — Core engine lives behind [`include/gg/gg.h`](include/gg/gg.h) (`gg_run()`) with a thin CLI entrypoint and deterministic headless unit tests.

---

## Playable Classes

| Class | HP | Stamina | Light / Heavy DMG | Class Skill (`K` / `X`) | Playstyle |
| --- | :---: | :---: | :---: | --- | --- |
| **Knight** | `130` | `100` | `18 / 34` | *Guarded Cleave* | High survivability; blocks 75% incoming damage during heavy windup |
| **Rogue** | `95` | `120` | `14 / 28` | *Shadow Lunge* | Fast movement, rapid stamina regen, extended roll i-frames, lunging strike |
| **Pyromancer** | `100` | `110` | `12 / 26` | *Great Fireball* | Ranged fireball projectiles for spacing and punishing boss recovery windows |

---

## Procedural Boss Catalog

Each run uses a deterministic `xorshift64*` PRNG (`--seed <num>`) to synthesize a unique encounter from four handcrafted base templates and five procedural modifiers:

| Base Template | Archetype | Native Moveset |
| --- | --- | --- |
| **Warden** | Heavy Bruiser | Great Club Slam, Crushing Sweep, Cathedral Leap |
| **Blademaster** | Agile Duelist | Piercing Lunge, Hollow Crescent, Execution Strike |
| **Pontiff** | Cinder Caster | Cinder Wave, Ember Volley, Blazing Nova |
| **Gargoyle** | Aerial Hybrid | Belfry Dive, Iron Tail Sweep, Quake Stomp |

**Procedural Modifiers**: **Frenzied** (faster & deadlier, lower HP), **Armored** (high HP, deliberate swings), **Ashen** (melee strikes shed lingering ground embers), **Abyssal** (heavy damage & dark embers), and **Relentless** (high aggression & shorter recovery). Every generated boss inherits one extra signature move from a distinct secondary template.

---

## Quick Start

Requires a C99 compiler (`gcc` or `clang`) and `make` on Linux or macOS:

```sh
git clone https://github.com/loumalouomega/gg.git
cd gg
make
./gg
```

Run the automated headless unit test suite:

```sh
make test
```

Build with debug symbols:

```sh
make debug
```

---

## CLI Options

```text
Usage: ./gg [options]

  -c, --class <name>  Select starting class (knight, rogue, pyromancer)
  -s, --seed <num>    Set deterministic procedural boss seed
  -p, --play          Skip class selection menu and enter arena
  -1, --single        Exit after a single boss encounter
  -h, --help          Show help message
```

Example — jump directly into a seeded duel as a Pyromancer:

```sh
./gg --class pyromancer --seed 104 --play
```

---

## Controls

| Key | Action |
| --- | --- |
| `A` / `D` or `Left` / `Right` | Move left / right |
| `W` or `Up` | Jump |
| `Space` or `L` | Dodge roll (grants invulnerability frames) |
| `J` or `Z` | Light attack |
| `K` or `X` | Heavy attack / Class skill |
| `E` or `H` | Drink healing flask (`3` charges) |
| `R` / `N` | Retry / next procedural boss (on outcome screen) |
| `C` | Return to class selection (on outcome screen) |
| `Q` | Quit |

---

## Project Layout

```text
gg/
├── Makefile            # Strict ISO C99 build & test targets
├── doc/
│   ├── roadmap.md      # Planned milestones and future features
│   └── assets/         # Project icon and gameplay preview GIF
├── include/gg/         # Public engine API and module headers
├── src/                # Terminal backend, world, classes, boss catalog/gen/AI, renderer
└── tests/              # Headless unit tests (PRNG, boss synthesis, combat, scrolling, AI)
```

---

## Roadmap

See [doc/roadmap.md](doc/roadmap.md) for upcoming milestones, including parry/riposte mechanics, poise breaks, procedural pre-boss gauntlets, Win32 terminal support, and `libgg` packaging.

## License

Released under the [MIT License](LICENSE).