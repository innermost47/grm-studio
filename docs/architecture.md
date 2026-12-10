# GRM Studio: architecture

Status: **validated** by Anthony on 08/12/2026 (written the same day); the interface rethought with Anthony on
10/12/2026 (section 5, the room first). It gathers what GRM Guitar, GRM Hand Pan, GRM Monolith and GRM Open Labs
already do, and how they become one studio.

## 1. Why one more DAW

A DAW plays instruments side by side; each plugin knows nothing of the others. GRM Studio puts **every instrument in
one room**, solved by one set of GRM networks: where each instrument stands, how it radiates, how the room answers,
how a string or a tone field rings when its neighbour plays, and what the listener hears, **binaurally**, from where
they sit. The listener is inside a rehearsal room, a studio or a concert hall, not in front of a stereo mix.

Everything else (tracks, clips, arrangement, effects, MIDI, Ableton Link, external plugins) serves that room.

## 2. Decisions already taken (Anthony)

- A standalone application (logo, installer, splash screen), **no plugin format**.
- The engines of the existing instruments (guitar, hand pan, Monolith) live **inside** the studio, as native
  modules. Their interfaces are **not** windows opened beside the studio: each instrument is an element of the
  studio, like a DAW's native synthesizer (its device panel in the track's chain, its roll in the editor).
- The existing instruments are cut into **modules** that others reuse: the guitar gives its strings, its roll, its
  amplifiers; the hand pan gives its strikes, its fields and a roll a drum kit can start from.
- Instruments wanted: drums, sitar, sarod, guitars, hand pan, basses, didgeridoo, tablas, pianos, harps, strings,
  flutes, brass, zithers, percussion, an advanced physical synthesizer for pads and cinematic sounds. The first new
  one is the **didgeridoo** (section 10).
- Each kind of instrument has its own roll (guitar roll, drum roll, piano roll...).
- Effects (flanger, phaser...) are solved by the GRM too, added on a track as in any DAW.
- External VST plugins are hosted and interact with the built-in instruments.
- Binaural sound and Ableton Link **from the start**.
- **Builds may be sold one day** (GRM Studio stays AGPL, which allows it). So every dependency and every data set
  shipped must allow selling builds: attribution (CC BY) and share-alike are fine, **non-commercial (NC) or
  "research only" licences are excluded**. A feature that would need such data is dropped or done otherwise.
- The interface starts from the room, not from a mixing desk or a tape machine (10/12/2026, section 5): the user
  steps into a space and fills it with sound. One design system for the whole studio and every instrument in it,
  as Bitwig's and Ableton's own instruments wear their host's colours: "tempered steel" (graphite, steel white, the
  temper colours from straw to blue), SVG icons, the GRM's equations on the dialogs.

## 3. The principle every GRM instrument already follows

**The networks are solved when something changes, never in the audio callback.** Their results are plain data
(a model); the audio thread only plays them.

```
 message thread    settings, rolls, parts
       |
 solver thread(s)  GRM networks -> models          (allocate freely)
       |  Mailbox::post (lock-free)
 audio thread      take the newest model between two blocks, play it
       |  atomics (levels, playhead)
 interface         refreshed by VBlankAttachment
```

The physics lives in headers without JUCE (`constants/`, `models/`, `core/`), tested and rendered offline without a
host. What only depends on compiled-in data (the hand pan's calibrations) is solved when the program is built.

## 4. The layers

```
 L6  interface    the room seen from the listener, the instruments in it, the conductor, device panels, rolls
 L5  session      instruments and their parts, the conductor, transport, automation, MIDI, Ableton Link, effects,
                  external plugins, saving
 L4  scene        the room, where each source stands, sympathy between instruments, the binaural listener
 L3  instruments  an instrument = modules + sourced data + a roll + a device panel
 L2  modules      exciters, resonators, couplings, radiation, electronics, materials
 L1  kit          plumbing shared by everything (no physics, no JUCE)
 L0  cppgrm       the GRM engine
```

Each layer only knows the ones below it. L0 to L4 have no JUCE: everything up to the room is tested and rendered
offline, as the instruments are today.

### L1, the kit

What every instrument repeats today, written once:

- the lock-free mailbox and the solver worker (settings in, model out, only the parts whose inputs changed solved
  again);
- `Measured` (a value and its spread, the sigma a network takes), the helpers shared by networks
  (`network::measured`, `network::between`), sourced constants;
- calibrations solved at build time (a CMake function running a tool that writes a header, as GRM Hand Pan does);
- the offline renderer, WAV reading and writing, spectrum probes and meters, the test report;
- the update check, the release workflow and its packaging script.

### L2, the modules

Two families, because instruments are excited in two ways:

- **Impulsive**: a strike or a pluck gives the resonator a force, then lets go. The resonator is a bank of damped
  modes (hand pan fields, guitar strings, Monolith bodies). This is what exists today.
- **Self-sustained**: lips, a reed, a jet or a bow keep feeding the resonator, and the resonator's answer drives
  them back (a loop in time, non-linear). Didgeridoo, brass, flutes, bowed strings, sitar and sarod (their bridge)
  need it. **None of the existing instruments has it**: the didgeridoo is where it is built (section 10).

| Kind        | Modules (existing ones in brackets)                                                                       |
| ----------- | --------------------------------------------------------------------------------------------------------- |
| exciters    | finger strike and pulp, resting finger (hand pan), pick and finger (guitar), mallet, bow, lips, reed, jet |
| resonators  | strings (guitar), plates and shells (hand pan), bodies (Monolith), membranes, air columns, cavities       |
| couplings   | between modes of one instrument (hand pan, Monolith), bridge and body (guitar), lips and bore, tract      |
| radiation   | monopole, dipole, quadrupole of a mode (hand pan), cone and cabinet (guitar)                              |
| electronics | pickups, amplifiers, pedals, cabinet (guitar)                                                             |
| materials   | metals, woods, membranes, each with its sources (Monolith's material library, guitar's woods)             |

A module is a network (one function, measured values in, a plain struct out), its real-time part, its sourced
constants and its tests against measurements.

### L3, the instruments

The answer to "could a new instrument be nothing but its physical parameters and its roll?": **mostly yes, once the
modules exist.** An instrument is:

- which modules, connected how (a hand pan: finger exciter, nine fields, a cavity, a shell coupling them);
- its sourced data (scales, dimensions, materials, measured decays);
- its roll (hand pan roll, guitar roll, piano roll, drum roll...);
- its device panel (its few playable settings, in the studio's style).

A new instrument costs little only when its physics is already a module. Each new family of physics (the
self-sustained loop, a bowed string, a piano's hammer and soundboard) costs real research the first time; the
instruments after it reuse it.

### L4, the scene

- **The room**: its size, shape, materials, changeable (rehearsal room, studio, hall). Monolith and GRM Guitar
  already solve rooms.
- **The sources**: each instrument stands somewhere, facing somewhere, radiating as its modes do, from several
  points of its own body moved and turned with it (the hand pan: each of its fields and its Gu, ticket 23).
- **Sympathy between instruments**: the hand pan already exchanges energy between the modes of its fields, pair by
  pair, only for the pairs that matter (3 % of their amplitude or more). The same rule, across instruments, lets a
  guitar string answer a hand pan.
- **The listener**: a position in the room and a head (HRTF), rendered binaurally. Which HRTF set (and its licence)
  is to be chosen (section 12).

### L5, the session

The instruments present in the room and their **parts**, the **conductor** that orders the parts into a piece
(section 5), the transport and its tempo, automation, MIDI in and out, Ableton Link, effects on an instrument (solved
by the GRM), saving and loading a project, exporting audio. The hand pan's patterns, banks, arranger, transport and
undo history are a first version of several of these.

### L6, the interface

The room, the instruments in it and the conductor (section 5); a **device panel** per instrument and per effect
(the plugins' current editors are not reused as they are: their controls are redrawn in the studio's design
system); the **rolls**, built on one roll framework: lines of steps or a timeline, notes or strikes, selection, copy,
paste, clone, undo, zoom. The hand pan roll leads to a drum roll, the guitar roll stays a guitar roll, a piano roll
joins them. `VBlankAttachment` for every refresh.

## 5. The interface: the room first

Other DAWs start from tracks on a mixing desk and put the room last, a reverb on a send or at the end of the chain.
GRM Studio goes the other way: **it starts from the container and fills it with sound.** The whole interface follows
from that (Anthony, 10/12/2026): the user is in a studio, a rehearsal room or a hall, and feels it, without getting
lost in it. No tape machine, no mixing desk as the main metaphor.

- **Minimal.** Few planes, few words, the design system's colours (Anthony, 10/12/2026): the room is felt, not
  decorated.
- **The room is the home.** A new project starts by choosing a room (a studio, a rehearsal room, a concert hall),
  not an empty track. The instruments are objects standing in it; the listener is an object too, picked up and moved.
- **An immersive view, seen from the listener.** The room drawn in perspective from where the listener sits, a
  stage rather than a plan: what you see is what you hear. When the listener's head turns, the view turns with it,
  and so does the binaural sound. Not a full 3D engine: a few planes and stylised instruments, drawn on the
  interface's thread (JUCE 8 renders through the graphics card on Windows), never on the audio thread. Its cost is
  measured, not assumed (ticket 10).
- **What glows is the physics solved, never decoration.** The rings around an instrument follow the level it really
  radiates; a link between two instruments lights with the energy the GRM's sympathy really exchanges; the
  reflections drawn are the scene's real paths.
- **Stepping into an instrument.** Click an instrument: the view glides until you stand in front of it, with its
  roll and its parts. Deeper, its fields and their modes (a Chladni view: the nodal lines of a mode, as sand on a
  vibrating plate). Step back out the same way, into the room.
- **Each instrument has its player, and the player's limits** (Anthony, 10/12/2026). What the simulation plays is
  what a player could: a hand pan has two hands, a finger striking each, so neither a roll nor a keyboard plays a
  third note at once, and a hand needs its time before it strikes again. And each instrument keeps the expressive
  gestures of its own (on the hand pan: where the finger lands, a muted note, the harmonics of fifth and octave),
  on its roll and live alike. No volume knob on an acoustic instrument: its level comes from how it is played,
  where it stands and the room; gains come with the microphones, amplifiers and speakers.
- **Parts.** Each instrument has its own parts ("verse groove", "fill", "chorus"), composed in front of it, in its
  roll.
- **The conductor.** The piece is written as a rehearsal sheet: a series of **sections** (intro, verse, chorus...),
  each a card saying which part each instrument plays, or that it rests; repeats ("x2") and jumps (to a coda).
  Unlike a sheet of paper, it is visual: each card shows a miniature of every instrument's part, so the parts need
  not be known by heart.
- **Live: the same conductor, directed on the fly.** Playing live is steering the form, as a band leader cues a band:
  next section, stay on the chorus until my cue, jump to the coda; changes fall on the bar; an instrument can keep
  its part while the others move on. Composing and playing live share one concept instead of two views.
- **Automation at two zooms.** The conductor's cards (the form), or the same sections laid end to end at their real
  length (time), with the automation lanes under them. A curve belongs to a section (it comes back with every
  chorus) or to the whole piece. And one automation only this studio has: **moving in the room**. Move the listener
  or an instrument while the piece plays, the path is recorded, and drawn in the room.

## 6. Threads and the real-time budget

- One **audio graph** (tracks, effects, the scene, the listener) on the audio thread, with no allocation.
- **Solver threads** for the networks, posting models through mailboxes; the scene's networks (room, sympathy) are
  solved when the room or the instruments' places change.
- **Measured (ticket 10, `docs/real-time-budget.md`).** Hearing an instrument in the room costs far more than playing
  it: the hand pan takes under 1 % of a core, one binaural path about 0.13 % (48 kHz, after vectorising the
  convolution, ten times cheaper than at first), the room's tail about 6 %. The paths are what the budget is about.
- **Several cores.** Helper threads share each block's sources with the audio thread, with no lock; the ears get the
  same bits on one thread or many. Eight threads do about 3.3 times the work of one on the machine measured.
- **The budget is solved, not written.** At start-up the solver thread measures the machine in about a second (a GRM
  cost network, a margin for bad blocks, the threads' efficiency). The scene's paths then go to the most energetic
  reflections, whichever source they come from, as long as a bad block fits in the share of each block left to the
  scene, a studio setting. On the machine measured, half of each block holds 16 instruments of 44 paths each.
- **Left to the audio graph (milestone 2, the session).** One thread's task is one radiating point (ticket 23: the
  same paths over ten points take half the time of one source on eight threads), so a single hand pan already keeps
  the cores busy. The tail could run alongside the sources; the bad blocks of sleeping helpers vary with the
  machine's state, which the start-up probe reads.

## 7. External plugins

Hosted through JUCE (VST3, and CLAP if the host side allows it). Their own physics is invisible to the GRM: they only
give audio. In the room they are **sources** like any other: placed, facing somewhere, heard binaurally, and their
sound can excite the built-in resonators (a VST guitar making a hand pan ring), which is physically right. Their
editors can only be their own windows: what is native is the studio's own instruments.

## 8. What comes from each repository

| From           | Brings (first reading, by file names for Monolith and Open Labs)                                                    |
| -------------- | ------------------------------------------------------------------------------------------------------------------- |
| GRM Hand Pan   | mailbox, solver thread, calibrations at build, finger strike and pulp, resting finger, fields, cavity, radiation,   |
|                | sympathy between fields, mistuning, roll, patterns, banks, arranger, transport, undo history, offline renderer     |
| GRM Guitar     | strings, pick and fingers, bridge and body, pickups, amplifiers and cabinet, rooms, guitar roll, tablatures, groove |
| GRM Monolith   | modular voices, exciters, topologies, resonator bank, material library, room geometry and DSP, sympathetic         |
|                | coupling, parameter registry, presets, MIDI learn                                                                  |
| GRM Open Labs  | GRML (instruments written and compiled live), a generic engine and solver thread: a path to prototype a module      |
|                | before it is written in C++                                                                                         |

Before any module is moved, its repository is read in full: the table above is a starting inventory, not a plan.

## 9. Repository layout (target)

```
grm-studio/
├── constants/     sourced data by theme (materials, instruments, rooms, HRTF), design system
├── models/        the structs
├── kit/           L1: mailbox, solver worker, Measured, network helpers, renderer, WAV, probes
├── modules/       L2: exciters/, resonators/, couplings/, radiation/, electronics/, materials/
├── instruments/   L3: one folder per instrument (its assembly, its data)
├── scene/         L4: room, sources, sympathy, binaural listener
├── session/       L5: tracks, clips, arrangement, transport, Link, effects, external plugins, project files
├── app/           L6: the JUCE application, shell, device panels, rolls, widgets, style
├── tests/         one test per network and per ticket, against measurements
├── tools/         offline renders, probes, build-time solvers
└── docs/
```

One class a file, one widget a file, constants grouped by theme, structs in `models/`, as in every GRM project.

## 10. The first new instrument: the didgeridoo

Why it comes first: it brings the **self-sustained** family (section 4, L2), which brass, flutes and bowed strings
will reuse, and it tests the scene with a sustained, low source.

The physics to model:

- the **lips** as a valve, driven by the player's blowing pressure, opening and closing at a frequency set mostly by
  the bore (the drone sits near an impedance maximum of the bore);
- the **bore**: a long, irregular, roughly conical tube (termite-hollowed), described by its input impedance;
- the **vocal tract**: its impedance maxima (between about 1 and 3 kHz when the tongue is near the palate) carve
  formant bands into the sound, which is how players shape it; voice added to the lips gives the growls and calls;
- **circular breathing**, "toots" (overblown notes), rhythmic accents.

Sources found on 08/12/2026, from the acoustics group of UNSW (Joe Wolfe, Neville Fletcher, Lloyd Hollenberg, John
Smith), to be read in full before any constant is written:

- Tarnopolsky, Fletcher, Hollenberg, Lange, Smith, Wolfe, "The vocal tract and the sound of a didgeridoo", Nature
  436, 2005 (letter): sound and vocal tract impedance measured together while playing.
  https://www.phys.unsw.edu.au/jw/reprints/Tarnopolskyetal.pdf
- Fletcher, Hollenberg, Smith, Wolfe, "Vocal tract resonances and the sound of the Australian didjeridu (yidaki)",
  J. Acoust. Soc. Am. 2006, part I (experiment) and part II (theory, an analog network of the whole system).
  https://www.phys.unsw.edu.au/jw/reprints/Fletcheretal.pdf
- Fletcher, Hollenberg, Smith, Wolfe, "The didjeridu and the vocal tract", ISMA: bore acoustics, lip motion, vocal
  tract resonances, impedance measured while playing. https://www.phys.unsw.edu.au/jw/ISMAdidjpaper.pdf
- Schneider et al., Acoustics Australia 2007: input impedance of a forked didjeridu, a one-dimensional model of
  cylindrical elements. https://www.phys.unsw.edu.au/jw/reprints/SchneiderEtAl.pdf
- Wolfe, "A review of didjeridu (didgeridoo) acoustics", 2023.
  https://www.phys.unsw.edu.au/jw/reprints/didjeridu_review.pdf
- The group's page: https://newt.phys.unsw.edu.au/jw/yidaki.html

Its roll is to be designed with Anthony: a drone, rhythmic accents, vocal shapes and toots on a time line, closer
to automation lanes than to notes.

## 11. Milestones, in the order that avoids work done twice

1. **The kit, extracted from GRM Hand Pan** (the most recent and most tested): mailbox, solver worker, Measured,
   build-time calibrations, renderer, tests. Everything after it builds on it.
2. **A first room you can sit in**: the scene (one room, sources, binaural listener) with the hand pan as its first
   native instrument, its device panel and its roll, a transport and a first conductor, in the room seen from the
   listener (section 5). Binaural is there from the start, as asked, and the real-time budget is measured here,
   before the studio grows on it.
3. **The didgeridoo**: the self-sustained family, its roll.
4. **The guitar migrated**: strings, amplifiers, its roll; sympathy between two instruments in the room.
5. **The session grows**: the conductor directed live, automation (moving in the room included), effects solved by
   the GRM.
6. **External plugins** in the room.
7. **Ableton Link**, the installer, the splash screen, the logo.

Why this order: the instrument contract (L3) and the scene (L4) are fixed by a real instrument before a second one
depends on them; binaural comes in milestone 2 so that nothing is mixed in stereo first and redone later; live
direction and external plugins sit on a session that already plays several native instruments.

## 12. Questions, and what was decided (08/12/2026)

- **The standalone plugins after the studio**: not known yet. So the kit (L1) and the modules (L2) are written
  without JUCE as a **separate CMake library inside this repository**: the studio links it, and a plugin could take
  it with FetchContent later without a line moved. Nothing to decide now; nothing to redo either way.
- **The HRTF set** (how a head and its ears filter a sound coming from each direction, measured on real heads or a
  dummy head, shipped as SOFA files): Anthony leaves the choice to Claude. A set is kept only if its licence allows
  shipping it in builds that may be sold (section 2: CC BY yes, NC or "research only" no). If no measured set
  qualifies, binaural is not dropped: a head modelled physically (a sphere and the ears' reflections, solved by the
  GRM like any other body) needs no licence. First candidates, licences to be
  confirmed from the files themselves: HUTUBS (TU Berlin, CC BY 4.0 per its documentation), SONICOM (Imperial College),
  SADIE II (University of York). A ticket of milestone 2 compares them: SADIE II is chosen
  ([the HRTF set](hrtf-set.md)).
- **Systems**: Windows first (where the studio is developed and tested), macOS and Linux built by the CI from the
  first commit, as the plugins are, so that nothing Windows-only creeps in; installers per system at milestone 7.
- **GRML**: not now, so that it does not take time from the essentials. Later, a **live-coding module**: a module
  of the studio whose physics is written in GRML and compiled live, as in GRM Open Labs. Nothing in the layers
  stands in its way: it is one more module behind the same contract.
- **The didgeridoo's roll** (Anthony agrees): lanes on a step grid, the drone continuous, the accents as steps
  (strong or soft), the vowel as a curve, the voice and the toots as events; playable live from MIDI too (a key a
  gesture, the wheel for the vowel, a breath controller). Mock-ups at milestone 3.

## 13. Risks

- **The size of a DAW**: audio graph, latency compensation, plugin hosting, project files, clip launcher. The
  milestones keep a playable studio at each step.
- **Real-time cost** of one room for many instruments, heard binaurally: measured (ticket 10, section 6); it stays
  watched as instruments with more modes arrive.
- **Abstracting the physics too early**: modules come out of real instruments, not out of a plan; a module exists
  once two instruments use it, or one uses it and a second is the next milestone.
- **Pinned versions**: the studio depends on cppgrm; it should take it at a fixed version, not `main`.
- **Licences of the dependencies**, checked before each one is added (section 2): JUCE (AGPL or commercial),
  Ableton Link (GPL or a licence from Ableton), the VST3 and CLAP SDKs for hosting, each HRTF set.
