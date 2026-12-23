<div align="center">

<img src="doc/assets/icon.png" alt="Good Game (gg) icon" width="140" />

# Good Game (`gg`)

**A 2D side-scrolling ASCII Souls-like boss-rush game for your terminal.**

[![CI](https://img.shields.io/github/actions/workflow/status/loumalouomega/gg/ci.yml?branch=master&style=flat-square&label=CI&logo=githubactions&logoColor=white)](https://github.com/loumalouomega/gg/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/loumalouomega/gg?style=flat-square&color=e05d44&label=release)](https://github.com/loumalouomega/gg/releases)
[![Download Site](https://img.shields.io/badge/download-website-d29922?style=flat-square&logo=githubpages&logoColor=white)](https://loumalouomega.github.io/gg/)
[![Standard: C99](https://img.shields.io/badge/standard-ISO%20C99-00599C?style=flat-square&logo=c&logoColor=white)](Makefile)
[![Dependencies: Zero](https://img.shields.io/badge/dependencies-zero-2ea44f?style=flat-square)](Makefile)
[![Platform: Linux | macOS | Windows](https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Windows-4c566a?style=flat-square)](src/term.c)
[![License: MIT](https://img.shields.io/badge/license-MIT-d29922?style=flat-square)](LICENSE)

<br />

<img src="doc/assets/gameplay.gif" alt="Good Game terminal gameplay preview" width="748" />

*Live terminal capture of `./gg --seed 77` — towering bosses, battle-start taunts, color-coded asterisk telegraphs, dashing, screen rumble, and the classic Souls ending.*

</div>

---

## Highlights

- **Portable ISO C99, Zero Dependencies** — Compiles cleanly with `-std=c99 -Wall -Wextra -Wpedantic -Werror` using only standard C99 plus POSIX `termios` (Linux/macOS) or Win32 Console Virtual Terminal (Windows) — no `ncurses` or third-party libraries.
- **Flicker-Free 2D Side-Scrolling Engine** — Double-buffered cell renderer flushed in a single write per frame across a 160-column arena with parallax ruins, sanctum pillars, flickering braziers, fog gates, and dynamic camera tracking.
- **Towering Bosses & Battle Taunts** — 7–8 row intimidating boss silhouettes loom nearly 3× taller than the player and deliver randomized battle-start & Phase II taunts (*"Your end is here."*, *"Kneel before the ash."*).
- **10 Boss Attack Types with Color-Coded Telegraphs** — Every boss synthesizes 7 moves across melee crushes, sweeps, lunges, ballistic volleys, radial novas, **Skyfall meteor pillars**, **screen-spanning beams**, and **Earthshatter shockwaves**, each announced by distinct colored asterisk telegraphs (`*`).
- **Kinematic Physics & Aerial Mobility** — Accelerating gravity with terminal velocity, ground acceleration & friction, preserved airborne momentum, **Double Jump** (`W` ×2), **Air-Dash** (`F` or airborne `Space`), and **ballistic projectile arcs** with velocity-aligned ASCII glyphs (`/`, `-`, `\`).
- **5-Attack Player Arsenal & Tactile Combat** — Chain **3-hit Fast combos** (`J`), break poise with **Strong Attacks** (`K`) or **Aerial Plunge Slams** (airborne `K`), throw **Long-Range ballistic projectiles** (`U`), unleash **Class Power Arts** (`I`), **parry/deflect** (`P`/`V`), and trigger **Perfect Dodge** counter-empowers with hit-stop and 2D screen rumble.

---

## Download

- **Download Website**: [loumalouomega.github.io/gg](https://loumalouomega.github.io/gg/) (auto-detects Linux `x86_64` / `arm64`, macOS `arm64`, and Windows `x86_64` binaries)
- **GitHub Releases**: [github.com/loumalouomega/gg/releases](https://github.com/loumalouomega/gg/releases) (pre-built `.tar.gz` / `.zip` archives + `SHA256SUMS.txt`)

Or build directly from source in seconds:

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

---

## Playable Classes

| Class | HP | Stamina | Strong (`K`) | Long-Range (`U`) | Power Art (`I`) |
| --- | :---: | :---: | --- | --- | --- |
| **Knight** | `130` | `100` | *Guarded Cleave* (blocks 75% in windup) | *Iron Javelin* (lofted spear arc) | *Shockwave Crescent* (ground wave) |
| **Rogue** | `95` | `120` | *Shadow Lunge* (lunging thrust) | *Twin Daggers* (2 ballistic knives) | *Phantom Flurry* (rapid dash-slash) |
| **Pyromancer** | `100` | `110` | *Blazing Slam* (fiery staff smash) | *Great Fireball* (explosive lob arc) | *Cinder Pillar* (erupting flame column) |

---

## Procedural Boss Catalog & Telegraphs

Each run uses a deterministic `xorshift64*` PRNG (`--seed <num>`) to synthesize a towering encounter from four handcrafted base templates and five procedural modifiers (5 native moves + 2 inherited moves from a distinct secondary boss):

| Base Template | Archetype | Native Moveset (5) |
| --- | --- | --- |
| **Warden** | Colossal Bruiser (`11×8`) | Great Club Slam, Crushing Sweep, Cathedral Leap, Earthshatter Quake, Ruined Skyfall |
| **Blademaster** | Spectral Duelist (`9×7`) | Piercing Lunge, Hollow Crescent, Execution Strike, Horizon Razor Beam, Blade Tempest |
| **Pontiff** | Cinder Archon (`10×8`) | Cinder Wave, Ember Volley, Blazing Nova, Ashen Skyfall, Cataclysm Beam |
| **Gargoyle** | Winged Colossus (`12×8`) | Belfry Dive, Iron Tail Sweep, Quake Stomp, Shard Volley, Spire Skyfall |

**Color-Coded Asterisk Telegraphs**:
- **Red `*`** — Heavy crush / ballistic leap slam (roll or dash clear)
- **Yellow `*`** — Wide horizontal sweep or radial nova (dash out or roll through)
- **Cyan `*`** — High-speed lunge or **screen-spanning beam** (jump over low beam, roll under high beam)
- **Orange `*`** — Low flame wave or **Earthshatter shockwave** (jump or double-jump cleanly over the wave)
- **Magenta `*`** — Ballistic ember volley or **Skyfall meteor rain** (step into the safe gaps between columns)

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

---

## Controls

| Key | Action |
| --- | --- |
| `A` / `D` or `Left` / `Right` | Move left / right (kinematic acceleration & friction) |
| `W` or `Up` | Jump / **Double Jump** in mid-air |
| `S` or `Down` | **Crouch / bend down** (duck under high beams & projectiles; fast-fall in air) |
| `F`, `;` or double-tap `A` / `D` | Dash burst (ground or mid-air) |
| `Space` or `L` | Dodge roll (ground, Perfect Dodge Counter) / **Air-Dash** (mid-air) |
| `P` or `V` | Timed parry / deflect (negates hit, shatters boss poise, reflects projectiles) |
| `J` or `Z` | **Fast Attack** (3-hit combo chain with finisher bonus) |
| `K` or `X` | **Strong Attack** (ground) / **Aerial Plunge Slam** (mid-air) |
| `U` or `C` | **Long-Range Attack** (ballistic Javelin / Twin Daggers / Great Fireball) |
| `I` or `B` | **Class Power Art** (Shockwave Crescent / Phantom Flurry / Cinder Pillar) |
| `E` or `H` | Drink healing flask (`3` charges) |
| `R` / `N` | Retry / next procedural boss (on outcome screen) |
| `C` | Return to class selection (on outcome screen) |
| `Q` | Quit |

---

## Project Layout

```text
gg/
├── Makefile            # Strict ISO C99 build & test targets
├── .github/workflows/  # CI builds, multi-platform Releases, and GitHub Pages deploy
├── doc/
│   ├── roadmap.md      # Planned milestones and future features
│   └── assets/         # Project icon and gameplay preview GIF
├── site/               # Static download & landing page (GitHub Pages)
├── include/gg/         # Public engine API and module headers
├── src/                # Terminal backend, world, classes, boss catalog/gen/AI, renderer
└── tests/              # Headless unit tests (PRNG, boss synthesis, combat, dash, stagger)
```

---

## Roadmap

See [doc/roadmap.md](doc/roadmap.md) for upcoming milestones, including parry/riposte mechanics, procedural pre-boss gauntlets, Win32 terminal support, and `libgg` packaging.

## License

Released under the [MIT License](LICENSE).