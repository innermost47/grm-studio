# GRM Studio

A studio where every instrument plays in **one room**. Each sound is solved, not sampled: how a string or a tone field
rings, how a body radiates, how the room answers, how one instrument makes its neighbour sing, and what you hear,
**binaurally**, from where you sit. All of it comes out of **GRM networks**: physical relations solved against
published measurements, each with its uncertainty. Free software under the AGPL-3.0.

A DAW plays instruments side by side, and each plugin knows nothing of the others. GRM Studio puts them in a rehearsal
room, a studio or a concert hall that you can change, and solves them together. Tracks, clips, arrangement, effects,
MIDI, Ableton Link and external plugins all serve that room.

## Status

**Early development: there is no application to play yet.** The studio is being built from the GRM instruments that
already exist, in milestones chosen so that nothing is done twice ([architecture](docs/architecture.md), section 10):

1. **The kit** (done): a lock-free mailbox, the solver worker, measured values and network helpers, calibrations
   solved at build time, offline rendering, WAV files, level and spectrum probes.
2. **A first room you can sit in** (under way): the hand pan is the first native instrument (done, the same as GRM
   Hand Pan v0.2.3 to the last bit), cut into modules that other instruments reuse (a modal bank, a Helmholtz
   resonator, multipole radiation, couplings between bodies, a finger exciter); next, the room and the binaural
   listener.
3. **The didgeridoo**, the first self-sustained instrument (lips driving an air column).
4. **The guitar**, and sympathy between two instruments in the room.
5. **The session**: clip launcher beside the arrangement, mixer, effects solved by the GRM.
6. **External plugins** in the room.
7. **Ableton Link**, the installer, the logo.

Each instrument will have its own roll (hand pan roll, guitar roll, drum roll, piano roll...).

## The GRM family

- **[grm-core](https://github.com/innermost47/grm-core)**: the Global Relational Model and the research it comes from.
- **[cppgrm](https://github.com/innermost47/cppgrm)**: the GRM engine, one C++ header with no dependency.
- **[pygrm](https://pypi.org/project/pygrm/)**: the same engine as a Python package.
- **[GRM Hand Pan](https://github.com/innermost47/grm-hand-pan)**: a handpan built the same way, the first instrument
  the studio takes in.
- **[GRM Guitar](https://github.com/innermost47/grm-guitar-vst)**: a guitar, its strings, its amplifiers and its roll.

## How it works

**The networks are solved when something changes, never in the audio callback.** Their results are plain data (a
model); the audio thread only plays them.

```
 message thread    settings, rolls, clips
       |
 solver thread(s)  GRM networks -> models          (allocate freely)
       |  mailbox (lock-free)
 audio thread      take the newest model between two blocks, play it
```

The code is in layers, the physics without JUCE so that it is tested and rendered offline without a host:

```
 L6  interface    shell (browser, clip launcher + arrangement, mixer), device panels, rolls
 L5  session      tracks, clips, arrangement, transport, MIDI, Ableton Link, effects, external plugins
 L4  scene        the room, where each source stands, sympathy between instruments, the binaural listener
 L3  instruments  an instrument = modules + sourced data + a roll + a device panel
 L2  modules      exciters, resonators, couplings, radiation, electronics, materials
 L1  kit          mailbox, solver worker, measured values, build-time solving, offline rendering, probes
 L0  cppgrm       the GRM engine
```

Every physical value is a **sourced constant**: its publication, its units and its spread, which becomes the sigma
of the measurement in a network and is never tightened to get a number ([convention](docs/sourced-constants.md)).

## Build

You need **CMake 3.25+**, **Git** and a **C++20 compiler** (Visual Studio 2022, GCC 13 or Clang). CMake downloads
the GRM engine, pinned to a release. The CI builds and tests on Windows, Linux and macOS.

```sh
git clone https://github.com/innermost47/grm-studio.git
cd grm-studio
cmake -B build -DGRMS_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```

What only depends on compiled-in data is solved while the studio is built, by small tools that write it as exact
constants: nothing to wait for when it starts.

## Tests

Every module has its test, against measurements or against the instrument it comes from. The modules taken from GRM
Hand Pan are checked **bit for bit**: the tests fetch GRM Hand Pan v0.2.3, build it with the studio's own engine,
solve its calibrations with its own tool, and compare each module with its original over every scale, sample rate,
velocity and place of a strike. The whole instrument is null-tested: every sample it renders, in one channel and in
two, is the original's.

## Layout

```
constants/     sourced data by theme (air, materials, finger, acoustics...)
models/        the structs
kit/           L1: mailbox, solver worker, network helpers, build-time solving, renderer, WAV, probes, filters
modules/       L2: exciters/, resonators/, couplings/, radiation/
instruments/   L3: handpan/
tools/         the solvers the build runs
cmake/         dependencies, warnings, tests, build-time solvers, the hand pan reference
tests/         one test per module and per network
docs/          the architecture and the conventions
```

## License

AGPL-3.0-or-later, see [LICENSE](LICENSE). Every dependency and every data set shipped must allow selling builds:
attribution and share-alike licences are fine, non-commercial or "research only" ones are not.
