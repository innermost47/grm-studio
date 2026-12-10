# The real-time budget

Ticket 10: what the audio thread and the solver spend, part by part, so that the studio knows how many modelled
instruments it can play together in one room, and where the time goes. The numbers below are this machine's; the
studio will measure the machine it runs on (ticket 10, lot 3) rather than trust them.

## How it is measured

`tools/measure_budget.cpp` (a target of the tests, built in Release, not run by ctest: timings depend on the machine
and on what else it runs). Each part is warmed up (0.3 s of sound: every path faded in, the tail filled), then timed
block after block on the steady clock (`kit/cost_meter.hpp`) for at least 200 blocks and 0.4 s, on one core. The
median is what a part typically costs; the 99th percentile is what a real-time deadline must allow. A source's cost is
the scene with the source minus the scene without it (the room's tail alone).

The scene: the 8 m test studio (`tests/support/test_rooms.hpp`), heard through the KEMAR of SADIE II (256 taps at 44.1
and 48 kHz, 512 at 96 kHz), the source 1.5 m from the listener. The hand pan: D Kurd, its nine fields struck and
ringing.

## This machine (10/12/2026)

AMD Ryzen 7 8845HS (8 cores, 16 threads, 3.8 GHz), 16 GB, Windows 11, MSVC 19.44, Release (`/O2`, strict floating
point). One core is used.

#### The audio thread, by sample rate (block of 128 samples)

| Part | Rate | Median (us) | p99 (us) | Share of the block (median / p99) |
|---|---|---|---|---|
| room tail | 44.1 kHz | 232.3 | 306.1 | 8.00 % / 10.54 % |
| hand pan (9 fields ringing) | 44.1 kHz | 21.4 | 34.9 | 0.74 % / 1.20 % |
| one source, 1 paths | 44.1 kHz | 23.8 | 96.0 | 0.82 % / 3.31 % |
| one source, 8 paths | 44.1 kHz | 280.4 | 351.7 | 9.66 % / 12.12 % |
| one source, 32 paths | 44.1 kHz | 1156.0 | 1262.4 | 39.83 % / 43.50 % |
| one source, 64 paths | 44.1 kHz | 2309.1 | 2437.0 | 79.55 % / 83.96 % |
| one source, 128 paths | 44.1 kHz | 4633.2 | 4929.6 | 159.63 % / 169.84 % |
| one source, 225 paths | 44.1 kHz | 8171.7 | 8610.6 | 281.54 % / 296.66 % |
| one source, 225 paths (every image) | 44.1 kHz | 8172.1 | 8581.2 | 281.55 % / 295.65 % |
| room tail | 48.0 kHz | 215.2 | 228.6 | 8.07 % / 8.57 % |
| hand pan (9 fields ringing) | 48.0 kHz | 21.3 | 24.8 | 0.80 % / 0.93 % |
| one source, 1 paths | 48.0 kHz | 40.0 | 50.4 | 1.50 % / 1.89 % |
| one source, 8 paths | 48.0 kHz | 292.2 | 305.3 | 10.96 % / 11.45 % |
| one source, 32 paths | 48.0 kHz | 1157.9 | 1235.3 | 43.42 % / 46.32 % |
| one source, 64 paths | 48.0 kHz | 2315.5 | 2446.1 | 86.83 % / 91.73 % |
| one source, 128 paths | 48.0 kHz | 4640.4 | 4910.0 | 174.02 % / 184.13 % |
| one source, 225 paths | 48.0 kHz | 8211.1 | 8740.7 | 307.92 % / 327.78 % |
| one source, 225 paths (every image) | 48.0 kHz | 8200.4 | 8720.6 | 307.52 % / 327.02 % |
| room tail | 96.0 kHz | 304.1 | 378.3 | 22.81 % / 28.37 % |
| hand pan (9 fields ringing) | 96.0 kHz | 21.1 | 24.4 | 1.58 % / 1.83 % |
| one source, 1 paths | 96.0 kHz | 82.0 | 161.0 | 6.15 % / 12.08 % |
| one source, 8 paths | 96.0 kHz | 634.2 | 655.1 | 47.56 % / 49.14 % |
| one source, 32 paths | 96.0 kHz | 2511.0 | 2624.0 | 188.33 % / 196.80 % |
| one source, 64 paths | 96.0 kHz | 5028.3 | 5280.4 | 377.12 % / 396.03 % |
| one source, 128 paths | 96.0 kHz | 10076.0 | 10538.8 | 755.70 % / 790.41 % |
| one source, 225 paths | 96.0 kHz | 17757.4 | 18324.4 | 1331.80 % / 1374.33 % |
| one source, 225 paths (every image) | 96.0 kHz | 17712.7 | 18459.2 | 1328.45 % / 1384.44 % |

#### The audio thread, by block (48.0 kHz)

| Part | Block | Median (us) | Share of the block (median / p99) |
|---|---|---|---|
| room tail | 64 | 106.1 | 7.96 % / 8.32 % |
| one source, 64 paths | 64 | 1154.3 | 86.57 % / 91.74 % |
| hand pan | 64 | 10.4 | 0.78 % / 0.97 % |
| room tail | 128 | 212.3 | 7.96 % / 8.28 % |
| one source, 64 paths | 128 | 2302.7 | 86.35 % / 91.28 % |
| hand pan | 128 | 20.7 | 0.78 % / 0.93 % |
| room tail | 256 | 425.8 | 7.98 % / 10.33 % |
| one source, 64 paths | 256 | 4608.6 | 86.41 % / 90.74 % |
| hand pan | 256 | 41.3 | 0.77 % / 0.86 % |

#### The solver thread (48.0 kHz)

| Design | Median (ms) | p99 (ms) |
|---|---|---|
| the room (tail network, shape, ears) | 466.1 | 466.9 |
| a source, 1 paths | 1.04 | 1.08 |
| a source, 8 paths | 1.32 | 1.37 |
| a source, 32 paths | 2.14 | 2.91 |
| a source, 64 paths | 2.97 | 3.09 |
| a source, 128 paths | 5.55 | 5.96 |
| a source, 225 paths | 8.49 | 8.80 |
| a source, 225 paths | 8.44 | 8.97 |

## What the numbers say

- **The paths cost everything.** One binaural path costs about 36 us per block of 128 samples at 48 kHz, 1.4 % of a
  core: nearly twice the whole hand pan (0.8 %, nine fields, their couplings and the cavity). A source heard along
  64 paths takes 87 % of a core; along every image up to the mixing time (225 in this room), three cores. The
  physics of the instruments is cheap; hearing them in the room is not, yet.
- **Linear in the paths, independent of the block.** 36 us a path, whatever the number of paths (no cache cliff up
  to 225); the same share of the block at 64, 128 or 256 samples, as a convolution sample by sample must be.
- **96 kHz costs four times as much per second** for the paths: twice the samples, and the head's responses are
  twice as long (512 taps).
- **The tail** takes 8 % of a core at 48 kHz, 23 % at 96 kHz: its four ear filters are convolutions too.
- **Why a path is so slow**: each output sample is an inner product of 256 taps per ear, summed in order. Under
  strict floating point the compiler may not reorder that sum, so it is not vectorised: about 1.8 billion
  multiply-adds a second, a small part of what one core can do.
- **The solver**: a room designed in 466 ms (its tail is calibrated by measuring it), once per change of room; a
  source in 1 to 8.5 ms depending on its paths, each time it or the listener moves.

## The levers

1. **The convolution itself**: the inner product vectorised (the sum split over independent accumulators), or the
   paths convolved in the frequency domain with a partition the size of the audio block (no latency added: the
   whole block is known when it is rendered), every path's spectrum summed before one inverse transform per ear.
2. **The budget of paths**, shared across the whole scene: the most energetic reflections first, whichever source
   they come from (Anthony, 10/12/2026), the rest given to the tail.
3. **The cores**: the sources rendered in parallel.

## Lot 2a: the convolution vectorised (10/12/2026)

The inner product summed sixteen products at a time in four registers of four floats (`kit/float4.hpp`: SSE2 on
x86-64, NEON on ARM64, both always there; separate multiplies and adds, one order of the sums, so every machine gives
the same bits), and both ears of a path read from one history (`FirConvolver<MaxTaps, Outputs>`). Same machine, same
bench:

| Part, 48 kHz, block of 128 | Before | After | Gain |
|---|---|---|---|
| one binaural path | 36 us (1.4 %) | 6.1 us (0.23 %) | x 5.9 |
| one source, 64 paths | 2316 us (87 %) | 389 us (14.6 %) | x 6.0 |
| one source, 225 paths (every image) | 8200 us (308 %) | 1380 us (52 %) | x 5.9 |
| room tail | 215 us (8.1 %) | 152 us (5.7 %) | x 1.4 |
| one source, 64 paths, 96 kHz | 5028 us (377 %) | 603 us (45 %) | x 8.3 |

A path now runs at about 2.9 products a cycle, a third of what four-float registers allow. What is left of a path's
time is also its delay line (a cubic read a sample) and its fades. The tail is now mostly its network (16 lines,
filters in double), no longer its ear filters.

## Lot 2b: eight floats where the processor allows, and no FFT for the paths (10/12/2026)

Where the processor has AVX (asked once, `kit/cpu_features.hpp`), the same sums run eight floats at a time
(`kit/float8.hpp`, `kit/dot_products.hpp`): the two halves of a register are two of the four-float sums, so the bits
are the same as with four (`tests/test_dot_products.cpp` checks it at every length). Separate multiplies and adds,
never fused, for the same reason.

| Part, 48 kHz, block of 128 | Lot 1 | Lot 2a | Lot 2b |
|---|---|---|---|
| one binaural path | 36 us | 6.1 us | 3.5 us |
| one source, 64 paths | 87 % | 14.6 % | 8.4 % |
| one source, 225 paths (every image) | 308 % | 52 % | 30 % |
| one source, 64 paths, 96 kHz | 377 % | 45 % | 27 % |

**Where a path's 3.5 us go** (measured alone): the two ears' convolution about 2.1 us, the delay line read along its
gliding delay 0.7 us, the rest the path's bookkeeping and the cache.

**Why not an FFT.** A partitioned convolution by FFT would turn each path's convolution into one transform a block and
a few products of spectra. But the studio is played live: nothing may add latency, whatever block the sound card asks
for. That forces a direct head (its first 64 taps, say) before any FFT partition, and the head costs a quarter of
today's convolution on its own. With responses of 256 taps (SADIE II at 44.1 and 48 kHz), the FFT would only replace
the remaining 0.8 to 1.5 us of a 3.5 us path, for a second convolution engine, crossfades moved to the input side and
a real-time FFT to write: not worth it. It becomes worth it with longer responses: at 96 kHz (512 taps), or if a path
ever carries more than a head (a directivity or a near field of its own); the decision is to be measured again then.

## Lot 2c: the sources on several cores (10/12/2026)

`kit/realtime_workers.hpp`: helper threads share a block's jobs with the audio thread, which takes some itself; one
atomic word says what can be claimed (the run's number, its count, the next index), nothing is locked or allocated.
Between blocks a helper spins for a while, then sleeps. `RoomScene` hears each source into its own buffers and adds
them in their order: the ears get the same bits on one thread or sixteen (`tests/test_room_scene.cpp`). Each block is
started at its time, as a sound card asks (`CostMeter::measure_paced`), so helpers that sleep between blocks are woken
as they would be:

| Threads | Helpers between blocks | Median (us) | p99 (us) | Share of the block (median / p99) | Faster than one thread |
|---|---|---|---|---|---|
| 1 | - | 2060.6 | 2738.0 | 77.27 % / 102.68 % | x 1.00 |
| 2 | asleep | 1624.2 | 1707.5 | 60.91 % / 64.03 % | x 1.27 |
| 4 | asleep | 963.4 | 1129.9 | 36.13 % / 42.37 % | x 2.14 |
| 8 | asleep | 648.8 | 825.4 | 24.33 % / 30.95 % | x 3.18 |
| 16 | asleep | 711.5 | 883.8 | 26.68 % / 33.14 % | x 2.90 |
| 2 | spinning | 1664.0 | 1742.8 | 62.40 % / 65.36 % | x 1.24 |
| 4 | spinning | 911.7 | 987.2 | 34.19 % / 37.02 % | x 2.26 |
| 8 | spinning | 552.7 | 617.7 | 20.73 % / 23.16 % | x 3.73 |
| 16 | spinning | 574.0 | 1599.2 | 21.52 % / 59.97 % | x 3.59 |

- **Eight threads, about x 3.2 to x 3.7**, not eight: the room's tail (about 150 us) and the sum of the sources stay
  on the audio thread after them, and a laptop's cores slow down when all of them work. Sixteen threads (the
  hyper-threads) add nothing, and spinning helpers then fight the system for the cores (p99 x 2.6).
- **Two threads, x 1.25 only**: the system tends to put the helper on the other half of the same core.
- **Spinning or asleep**: helpers that spin through the blocks answer at once (p99 617 against 825 us at eight
  threads), but keep their cores busy all the time; on a laptop that is heat and battery. A studio setting, with the
  threads' count (helpers = physical cores - 1 by default).
- **What comes next is the graph's (ticket 11)**: the tail could run alongside the sources if it took their sends one
  block later (they reach it 20 ms or more after the direct sound anyway); jobs smaller than a whole source (a source's
  instrument, then its paths in a few groups) would keep every core busy when sources are fewer than cores.

## Lot 2d: the cost network (10/12/2026)

`scene/cost_network.hpp`: a block of B samples costs B (tail + S source + S P path) seconds, S sources of P paths each,
as a GRM network solved from measured scenes, each weighed by how well its median is known (`CostStats::median_sigma`:
one sigma is sqrt(n) / 2 ranks around the median, whatever the law of the durations). Then any scene is predicted,
with its spread; how far measured scenes stand from their predictions, in sigmas, is what `grm::discover::hidden_node`
judges. Solved here as a short measurement at start-up would be, from small scenes, and asked about larger ones:

Solved from 5 small scenes (the tail alone; up to 32 paths in all), per sample: tail 1205.9 ns (+/- 0.1 %), source 20.09 ns (+/- 4 %), path 28.63 ns (+/- 0.1 %).

| Larger scene | Measured (us) | Predicted (us) | Error | Residual (sigmas) |
|---|---|---|---|---|
| 1 x 96 paths | 503.8 | 508.7 | -1.0 % | -9.5 |
| 1 x 128 paths | 614.8 | 626.0 | -1.8 % | -18.2 |
| 1 x 160 paths | 732.8 | 743.2 | -1.4 % | -13.0 |
| 1 x 192 paths | 848.4 | 860.5 | -1.4 % | -9.7 |
| 1 x 224 paths | 964.4 | 977.7 | -1.4 % | -7.0 |
| 2 x 48 paths | 502.7 | 511.3 | -1.7 % | -15.1 |
| 2 x 64 paths | 620.1 | 628.5 | -1.3 % | -12.6 |
| 2 x 96 paths | 846.1 | 863.0 | -2.0 % | -14.9 |
| 4 x 32 paths | 625.1 | 633.7 | -1.4 % | -10.8 |
| 8 x 64 paths | 2070.5 | 2051.0 | +0.9 % | +2.1 |

hidden_node on the 10 larger scenes: a node is missing (mean residual -10.9 sigmas, t = 6.1).

- **The model predicts scenes sixteen times larger than any it was solved from to 2 %.** A start-up measurement of a
  few small scenes is enough to tell how many paths this machine can play (lot 3).
- **hidden_node finds a node missing**, honestly: the larger scenes cost about 1.4 % less than predicted, far beyond
  what the medians' sigmas (0.1 %) allow. Something is shared as scenes grow (the loop over paths, the source's history
  read by more paths while still in cache); with eight sources (512 paths, past the core's cache) the sign turns
  (+0.9 %). Worth a node only if 2 % ever matters: the budget keeps a margin from the p99 (lot 3), which is wider.

## Lot 3a: the scene's budget, to the most energetic reflections (10/12/2026)

The path budget is the whole scene's (`SceneRequest::path_budget`), no longer each source's: the most energetic
reflections first, whichever source they come from (Anthony, 10/12/2026). `scene/path_allocation.hpp`: each source keeps
its direct sound; then, one path at a time, the source whose next image carries the most energy takes one more. The
energy of a path is what a white sound keeps along it before the head: the mean of its squared weights over the
frequencies (spreading, the source's radiation toward it, the walls, the air; `PathDesigner::energy`, the weights its
design uses). A source's paths stay its nearest images, so the tail still takes over where its first image left out
arrives. Ranking a source's 225 images costs the solver 1.2 ms (designing 64 paths, 3 ms).

The ranking weighs the paths, not what the sources play: a loud instrument and a quiet one at the same place are
ranked alike. Their levels change with every note; the scene is designed when sources move.

## Lot 3b: the machine measured at start-up (10/12/2026)

`scene/cost_probe.hpp`, on the solver thread: the processor brought to its working speed (0.15 s of work), then the
tail alone and the four small scenes of lot 2d (`constants/budget.hpp`), 200 blocks each, solve the cost network;
the margin is the scenes' typical p99 over median (their median, not their worst: one scene's slowest block says
little); with helpers, a scene of two sources per thread, 100 blocks each at its time, gives the threads' efficiency.
`models/machine_costs.hpp` holds it all. The bench (`tools/measure_budget.cpp`) now times its scenes with the probe's
own.

| Threads | Probe (ms) | Tail (ns / sample) | Path (ns / sample) | Margin (p99 / median) | Threads' efficiency |
|---|---|---|---|---|---|
| 1 | 503 | 1246.4 | 27.62 | 1.42 | 1.00 |
| 8 | 827 | 1177.1 | 29.10 | 1.51 | 0.41 |

- **Half a second on one thread, under a second on eight.** Without the spin-up, the first scenes ran on a processor
  still at rest: a path seemed to cost 38 ns instead of 28, and the margin was 4.8.
- **Eight threads do 41 % of what eight lone cores would** (x 3.3), as the bench found in lot 2c.

## Lot 3c: the scene within its time (10/12/2026)

`scene/time_budget.hpp`: a bad block is predicted from the machine's costs, the margin times the tail plus the
sources' work shared by the threads (T threads at efficiency e end when the work over T e is done, never before the
longest source's own, since a source is heard by one thread). It must fit in the share of each block left to the
scene (`models/scene_time.hpp`, a studio setting). `SceneRequest::time` carries both; the scene solver gives paths
by energy until one more would not fit (`SceneSolver::allocate`), and refuses costs measured at another rate. Tested
on simulated costs, the same on every machine (`tests/test_time_budget.cpp`, `tests/test_scene_solver.cpp`).

What this machine affords, half of each block to the scene (the probe's costs, 48 kHz, blocks of 128):

| Threads | 1 source | 4 sources | 8 sources | 16 sources |
|---|---|---|---|---|
| 1 | 176 (176 each) | 174 (43 each) | 171 (21 each) | 166 (10 each) |
| 8 | 210 (210 each) | 739 (184 each) | 732 (91 each) | 718 (44 each) |

- **One thread: about 170 paths in all**, whatever the sources: four instruments of 43 reflections, sixteen of ten.
- **Eight threads: about 730**, sixteen instruments of 44 reflections each. A single source stays at one thread's
  worth (210), since a source is heard by one thread: finer jobs (ticket 11) would lift that.

## Ticket 23: the hand pan from its ten points (10/12/2026)

The hand pan now radiates from each of its nine fields and from its Gu, ten sources of the scene moved and turned
with it (`scene/instrument_points.hpp`, `instruments/handpan/shell_layout.hpp`). Measured with the bench, same
machine, 48 kHz, blocks of 128 (`tools/measure_budget.cpp`).

Playing it costs the same: its engine renders ten outputs in the time it rendered one (the fields were already
computed apart, only their sum changes).

| Engine output | Median (us) | p99 (us) | Share of the block (median / p99) |
|---|---|---|---|
| one channel | 21.3 | 32.8 | 0.80 % / 1.23 % |
| ten points | 20.7 | 37.9 | 0.78 % / 1.42 % |

Hearing it: the scene's paths go to the most energetic reflections of its ten points (half of each block to the
scene, the probe's costs of this run, several hand pans counted as copies of the first):

| Threads | 1 hand pan | 2 hand pans | 4 hand pans | 8 hand pans |
|---|---|---|---|---|
| 1 | 243 (22 to 42 a point) | 242 (6 to 13 a point) | 240 (4 to 13 a point) | 237 (2 to 3 a point) |
| 8 | 271 (22 to 44 a point) | 259 (12 to 19 a point) | 236 (4 to 13 a point) | 189 (2 to 3 a point) |

The same 320 paths shared by fewer or more sources, eight threads asleep between blocks, each block at its time:

| Sources x paths | Median (us) | p99 (us) | Share of the block (median / p99) |
|---|---|---|---|
| 1 x 320 | 990.8 | 2784.0 | 37.16 % / 104.40 % |
| 2 x 160 | 851.6 | 2603.1 | 31.94 % / 97.62 % |
| 5 x 64 | 618.7 | 2192.3 | 23.20 % / 82.21 % |
| 10 x 32 | 534.4 | 2092.1 | 20.04 % / 78.45 % |
| 20 x 16 | 518.0 | 1971.8 | 19.43 % / 73.94 % |

- **Ten points cost no more to play, and are cheaper to hear in parallel.** A source is one thread's task: one
  source of 320 paths takes 1 ms, the same paths over ten points half of it. A hand pan alone now keeps the threads
  busy, which a single source could not (lot 3c). One task per point is the graph's grain (ticket 11); twenty points
  gain little more.
- **The direct sound of every point is kept**, whatever the budget: eight hand pans are 80 direct sounds before any
  reflection, and each point gets two or three reflections. Groups of points (one source for the ring's far side,
  say) would be the lever if many hand pans must share a room; not needed for a first room.
- **The bad blocks of eight threads moved between runs.** This run's probe measured a margin of 2.99 on eight
  threads (1.51 in lot 3b, 1.29 on one thread today): the p99 of helpers woken every block varies with the machine's
  state (power, other programs), and the budget shrinks with it (16 sources: 264 paths today, 718 in lot 3c). The
  probe reads it at start-up, which is its point; spinning helpers (lot 2c) and running the tail alongside the
  sources are the levers, for the audio graph (ticket 11).

## Ticket 13: on a sound card, while the head turns (10/12/2026)

`tools/measure_device` plays the studio on this machine's default output (Realtek, WASAPI shared, 48 kHz, blocks of
480 samples = 10 ms), the window drawn, fields struck, then the head turning at 180 degrees per second. It counts the
callbacks that took longer than the sound they gave, since WASAPI counts no xruns itself.

| State | Xruns in 8 s | Worst callback |
| --- | --- | --- |
| Eight threads, helpers at normal priority, still | ~250 | 320 % |
| Helpers raised to the audio thread's class, still | 0 | 54 to 64 % |
| Same, the head turning | ~200 to 400 | 286 to 549 % |
| Changes below, the head turning (three runs) | 0 | 58 to 63 % |

- **Helpers at the audio thread's class.** At normal priority any program can take a helper's core while it holds a
  job, and the audio thread waits for it (`app/audio/audio_thread_priority.cpp`: MMCSS "Pro Audio" on Windows, a
  time constraint and the device's workgroup on macOS, SCHED_RR on Linux).
- **A moving scene cost 2.7 times a still one**, offline on one thread: each new design was set by the audio thread
  alone (2.5 ms per block), and every path crossfaded with two convolutions per sample. Now:
  - only what changed is set: a design carries revisions (`models/scene_design.hpp`), and a source the solver kept
    is not faded into itself;
  - each source's design is set by the thread that hears it (`RoomScene::stage`);
  - a fade from or to silence scales one convolution, exactly;
  - a fade between two responses mixes the kernels every four samples (Float4), not the outputs. Four is the longest
    step the click tests allow: 8 and 16 failed them.

  A moving block then costs 1.6 times a still one (4.9 against 3.2 ms on one thread).
- **The probe measures a moving scene.** Its scenes get a design of the head turned by 3 degrees every block, so the
  budget holds the worst steady state, every path crossfading. A still room now uses about 40 % of the block (55 %
  before), and the head turning about 60 %.
