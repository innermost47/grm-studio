# GRM Studio

A studio where every instrument plays in **one room**. Each sound is solved, not sampled: how a string or a tone field
rings, how a body radiates, how the room answers, how one instrument makes its neighbour sing, and what you hear,
**binaurally**, from where you sit. All of it comes out of **GRM networks**: physical relations solved against
published measurements, each with its uncertainty. Free software under the AGPL-3.0.

A DAW plays instruments side by side, and each plugin knows nothing of the others; the room comes last, a reverb on a
send. GRM Studio goes the other way: **it starts from the room and fills it with sound.** You step into a rehearsal
room, a studio or a concert hall that you can change, place your instruments in it, and hear them from where you
stand. Composing, playing live, effects, MIDI, Ableton Link and external plugins all serve that room.

## The interface: the room first

![The studio: a D Kurd hand pan in an 8 m studio, seen from the listener, the conductor's cards below](docs/images/studio.png)

- **The room is the home.** A project starts by building its room, not with an empty track: as the cathedral
  builders built for the sound first, the place comes before the instruments, and the music after them. A large
  dialog opens on every new project with a studio ready for those who want to compose at once, and other places to
  start from (a rehearsal room, a vocal booth, a live room, a hall). The place is seen from outside, as a doll's
  house you turn round: drag a wall or the ceiling by its handle (or step its length, width and height in place),
  choose each face's material, drawn in the colour of what it absorbs, from straw (it reflects) to blue (it absorbs),
  and read the volume and the reverberation time it makes. Every change is heard at once and can be undone; the
  dialog's cross drops all of it. Drag the listener where you will sit. The room's text in the top bar opens it again.
  Caves, outdoors, sounds of the place (water, fire, wind, generated, not recorded), a 3D model of a real place, its
  audience, microphones and speakers come in later versions.

![Building the room: the place seen from outside, the front wall's handle pulled to 10 m, its faces in the colour of what they absorb, the places offered on the right](docs/images/studio_room.png)

- **The listener is an object** you pick up and move, in the room and while building it.
- **Seen from the listener.** The room is drawn in perspective from where you sit: what you see is what you hear.
  Turn the head, and the view and the sound turn together.
- **What glows is the physics.** Rings follow the level an instrument really radiates; a link between two
  instruments lights with the energy their sympathy really exchanges.
- **Every note seen where it is played.** An instrument is drawn to its real measures: the hand pan's fields are
  ellipses as large as their outlines, measured on a real hand pan, laid on the dome with their dimples. Each note its
  player plays shows on it as it sounds: a disc where the finger struck, in the colour of the hand that struck it,
  a ripple spreading from it the farther the harder it struck; a muted note's finger stays on the field, barred, as
  long as it presses; a harmonic shows the other hand's finger laid where it damps; a note no hand could play shows
  crossed out. The same for every instrument to come.
- **Step into an instrument.** Double-click it, or a card's row, and the view glides to the player's place: its roll
  opens on the part that card plays, the card looped with all its instruments (or this one alone), every change heard
  at once. Each hit is drawn in the hand the player strikes it with; a hit no hand can reach in time is drawn crossed
  out: the instrument says no. Click another card and the roll follows; leave, and the piece plays on from that card.
  Deeper, later, its tone fields and their modes.

![The hand pan roll: the verse's groove, each hit in the hand that plays it, the verse card outlined below](docs/images/studio_roll.png)

![The hand pan from its player's place while the groove plays: a right-hand strike muted, its finger barred on the field, a left-hand strike fading](docs/images/studio_played.png)

- **The didgeridoo, composed in its lanes.** A player can hold one beside the hand pans (one mouth: a second is
  refused, with the reason written). Its bore is chosen in place: length, mouth, open end, where it flares, a smooth
  wall or one eaten by termites, held within what has been measured. Its roll stacks seven Feel lanes (breath, vowel,
  lips, toot, voice, pitch, nose) on one time axis, and the player articulates them: the tongue's attack, the air cut
  around a toot, the nose breathing in between. Drag a stretch on the ruler (or none: the whole part), and write a
  profile on it from beside each lane (drone, grooves, accents on the beats, in triplets or shuffled, a dingo's howl,
  a kookaburra, barks, a sung fifth...), or bring a lane back to rest with its Reset: one step of the history, heard
  at once. The cards draw its lanes small, like the hand pan's hits.

![The didgeridoo roll: two bars chosen on the ruler, each lane's profiles and Reset beside it](docs/images/studio_didgeridoo_profiles.png)

- **The conductor.** A piece is written like a rehearsal sheet: sections (intro, verse, chorus...), each a card saying
  which part every instrument plays, with a miniature of each part so you need not know them by heart. No menu to
  open: bars, signature, repeats and each instrument's part are chosen in place (scroll, or click either side); drag
  the bar above the cards to give them more room. A card holds up to four variants (A to D): a new one starts as a
  copy of the one shown, drag a tab onto another to copy it there, and a row under the tabs says which variant each
  repeat plays (A A A B: the fill on the last pass). Jumps, automation per section or for the whole piece, and moving in the room as an automation of its own.
- **A project, kept whole.** The room, the air, the head you hear through, where every instrument and the listener
  stand, the players, the parts and the cards with their variants, the tempo: saved in one readable file (`.grms`,
  JSON) and opened again to the last bit. File > New, Open, Open Recent, Save, Save As, with the usual shortcuts
  (Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S; Cmd on macOS); the studio asks before changes are lost, and opens on the
  project it was left on.
- **One history.** Every change to what is composed, a card, a variant, a part or a hit dragged in the roll, is one
  step of a single history: Ctrl+Z undoes it wherever it was made, Ctrl+Y (or Ctrl+Shift+Z) makes it again. The cards
  selected are copied, cut, pasted, duplicated (Ctrl+D: the same parts, a change heard in both), cloned (Ctrl+Shift+D:
  their own copies of the parts) and removed with the usual keys; in the roll the same keys act on the hits.
- **Live, the same conductor.** Playing live is directing the form, as a band leader cues a band: next section, stay
  on the chorus until my cue, jump to the coda, on the bar.

One design system dresses the whole studio and every instrument in it: "tempered steel", graphite surfaces and the
colours heated steel takes, from straw to blue.

## Status

**Early development.** The application opens a room with a hand pan you can strike, move and hear binaurally, and a
conductor whose cards (sections) you add, reorder and play, and the hand pan roll where the parts are composed, card by
card; a project is saved and opened again. The studio is being built from the GRM instruments that already exist, in milestones chosen so that nothing is done twice ([architecture](docs/architecture.md), section 11):

1. **The kit** (done): a lock-free mailbox, the solver worker, measured values and network helpers, calibrations
   solved at build time, offline rendering, WAV files, level and spectrum probes.
2. **A first room you can sit in** (under way): the hand pan is the first native instrument (done, the same as GRM
   Hand Pan v0.2.3 to the last bit), cut into modules that other instruments reuse (a modal bank, a Helmholtz
   resonator, multipole radiation, couplings between bodies, a finger exciter); the room and the binaural listener
   (done: image sources and a feedback delay network, heard through measured heads, sources and listener that move
   without a click); the design system (done); the real-time budget (measured, then solved on each machine at
   start-up: the paths go to the most energetic reflections, on several cores); the session, the room seen from the
   listener, sympathy through the room's air, parts, the transport, the conductor's cards and the hand pan roll
   the variants of a card, the saved project and one history for the whole studio, and the room built at the start
   of each project (done; a first version, to grow with caves, outdoors, sounds of the place, a loaded 3D model, the
   audience, microphones and speakers).
3. **The didgeridoo**, the first self-sustained instrument (lips driving an air column): modelled from the published
   measurements, played in the room, composed in its roll (under way: edits of a recipe by hand, copy and paste of a
   stretch, its notes shown on the other rolls).
4. **The guitar**, and sympathy between two instruments in the room.
5. **The session grows**: the conductor directed live, automation, effects solved by the GRM.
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
 message thread    settings, rolls, parts
       |
 solver thread(s)  GRM networks -> models          (allocate freely)
       |  mailbox (lock-free)
 audio thread      take the newest model between two blocks, play it
```

The code is in layers, the physics without JUCE so that it is tested and rendered offline without a host:

```
 L6  interface    the room seen from the listener, the instruments in it, the conductor, device panels, rolls
 L5  session      instruments and their parts, the conductor, transport, automation, MIDI, Link, effects, plugins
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
