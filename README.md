<div align="center">

<img src="doc/assets/icon.png" alt="Good Game (gg) icon" width="140" />

# Good Game (`gg`)

**A 2D side-scrolling ASCII Souls-like boss-rush game for your terminal.**

[![CI](https://img.shields.io/github/actions/workflow/status/loumalouomega/gg/ci.yml?branch=master&style=flat-square&label=CI&logo=githubactions&logoColor=white)](https://github.com/loumalouomega/gg/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/loumalouomega/gg?style=flat-square&color=e05d44&label=release)](https://github.com/loumalouomega/gg/releases)
[![Download Site](https://img.shields.io/badge/download-website-d29922?style=flat-square&logo=githubpages&logoColor=white)](https://loumalouomega.github.io/gg/)
[![Standard: C99](https://img.shields.io/badge/standard-ISO%20C99-00599C?style=flat-square&logo=c&logoColor=white)](Makefile)
[![Dependencies: Zero](https://img.shields.io/badge/dependencies-zero-2ea44f?style=flat-square)](Makefile)
[![Platform: POSIX](https://img.shields.io/badge/platform-Linux%20%7C%20macOS-4c566a?style=flat-square&logo=linux&logoColor=white)](src/term.c)
[![License: MIT](https://img.shields.io/badge/license-MIT-d29922?style=flat-square)](LICENSE)

<br />

<img src="doc/assets/gameplay.gif" alt="Good Game terminal gameplay preview" width="748" />

*Live terminal capture of `./gg --seed 77` — towering bosses, battle-start taunts, color-coded asterisk telegraphs, dashing, screen rumble, and the classic Souls ending.*

</div>

---

## Highlights

- **Portable ISO C99, Zero Dependencies** — Compiles cleanly with `-std=c99 -Wall -Wextra -Wpedantic -Werror` using only standard C99 and POSIX `termios` + ANSI escape codes (no `ncurses` or third-party libraries).
- **Flicker-Free 2D Side-Scrolling Engine** — Double-buffered cell renderer flushed in a single write per frame across a 160-column arena with parallax ruins, sanctum pillars, flickering braziers, fog gates, and dynamic camera tracking.
- **Towering Bosses & Battle Taunts** — 7–8 row intimidating boss silhouettes loom nearly 3× taller than the player and deliver randomized battle-start & Phase II taunts (*"Your end is here."*, *"Kneel before the ash."*).
- **10 Attack Types with Color-Coded Telegraphs** — Every boss synthesizes 7 moves across melee crushes, sweeps, lunges, ranged volleys, radial novas, **Skyfall meteor pillars**, **screen-spanning beams**, and **Earthshatter shockwaves**, each announced by distinct colored asterisk telegraphs (`*`) so skilled players can jump, roll, dash, or find safe pockets.
- **Tactile Souls-Like Combat** — Manage HP and regenerating stamina, **dash** on the ground or mid-air (`F` or double-tap `A`/`D`), **parry/deflect** (`P`/`V`) to shatter boss poise, trigger **Perfect Dodge** stamina refills & empowered counter-strikes, and feel every clash with **hit-stop**, 2D screen rumble, and floating combat popups (`-34`, `DODGE!`, `PARRY!`, `COUNTER!`, `STAGGER!`).

---

## Download

- **Download Website**: [loumalouomega.github.io/gg](https://loumalouomega.github.io/gg/) (auto-detects Linux `x86_64` / `arm64` and macOS `arm64` binaries)
- **GitHub Releases**: [github.com/loumalouomega/gg/releases](https://github.com/loumalouomega/gg/releases) (pre-built tarballs + `SHA256SUMS.txt`)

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

| Class | HP | Stamina | Light / Heavy DMG | Class Skill (`K` / `X`) | Playstyle |
| --- | :---: | :---: | :---: | --- | --- |
| **Knight** | `130` | `100` | `18 / 34` | *Guarded Cleave* | High survivability; blocks 75% incoming damage during heavy windup |
| **Rogue** | `95` | `120` | `14 / 28` | *Shadow Lunge* | Fast footsteps, swift shadow dash, extended roll i-frames, lunging strike |
| **Pyromancer** | `100` | `110` | `12 / 26` | *Great Fireball* | Ranged fireball projectiles for spacing and punishing boss recovery windows |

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
- **Red `*`** — Heavy crush / overhead leap slam (roll or dash clear)
- **Yellow `*`** — Wide horizontal sweep or radial nova (dash out or roll through)
- **Cyan `*`** — High-speed lunge or **screen-spanning beam** (jump over low beam, roll under high beam)
- **Orange `*`** — Low flame wave or **Earthshatter shockwave** (jump cleanly over the wave)
- **Magenta `*`** — Ranged ember volley or **Skyfall meteor rain** (step into the safe gaps between columns)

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
| `A` / `D` or `Left` / `Right` | Move left / right |
| `W` or `Up` | Jump (clear ground waves & low beams) |
| `F`, `;` or double-tap `A` / `D` | Dash burst (ground or mid-air) |
| `Space` or `L` | Dodge roll (i-frames; Perfect Dodge refills stamina & empowers counter) |
| `P` or `V` | Timed parry / deflect (negates hit, shatters boss poise, reflects projectiles) |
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