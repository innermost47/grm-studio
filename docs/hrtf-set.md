# The HRTF set

The listener of the scene hears through a head: for every direction a sound comes from, the filter each ear applies
(the head-related impulse response, HRIR). Which measured set the studio ships, and why.

The rule ([architecture](architecture.md), section 2): builds may be sold, so a set is kept only if its licence allows
shipping it in a sold build. Attribution and share-alike are fine; non-commercial or "research only" are not. The
licence is read **in the files that are distributed**, not only on a web page.

## The three candidates, read at the source (09/12/2026)

| | SADIE II | HUTUBS | SONICOM |
|---|---|---|---|
| Publisher | University of York, AudioLab | TU Berlin, Audio Communication Group | Imperial College London, AXD |
| Version read | V2-2, Zenodo record 12092466 (18/06/2024) | DepositOnce 10.14279/depositonce-8487 (2019) | WebDAV share `2022_SONICOM-HRTF-DATASET` |
| Licence in the SOFA files (`License`) | "Copyright 2018, University of York, Licensed under the Apache License, Version 2.0" | "cc-by 4.0" | "Creative Commons Attribution-ShareAlike 3.0 Unported License" |
| Licence elsewhere | `LICENSE.txt` in the record: Apache 2.0, unmodified; Zenodo tag: Apache 2.0 | `dc.rights.uri`: CC BY 4.0; documentation p. 2: CC BY 4.0 | paper [EP25] section 3.1: MIT; dataset page [AXD]: "publicly available for research purposes"; share README: none |
| Statements agree | yes | yes | **no** (three different licences) |
| Dummy heads | D1 Neumann KU100, D2 KEMAR | FABIAN (pp1, pp96) | KEMAR (GRAS and Knowles ears, large and small) |
| Human subjects | 18 (H3-H20) | 96 sets: FABIAN twice (pp1, pp96), one person twice (pp22, pp88), the rest one each | 300+ |
| Directions (measured) | 8802, elevation -90 to 90 | 440, elevation -90 to 90 | 793 (subject), 828 (KEMAR), elevation -45 to 90 |
| Distance | 1.2 m | 1.47 m | 1.5 m |
| Sample rates | 44.1, 48, 96 kHz | 44.1 kHz | 44.1, 48, 96 kHz |
| HRIR length | 256 taps (512 at 96 kHz) | 256 taps | 256 taps (5 ms windowed) |
| Equalisation | diffuse field, low-frequency extended | none stated in the file | free field (linear or minimum phase) |
| Extras | BRIRs, Ambisonic decoders | 3D head meshes, anthropometry, headphone IRs, SH coefficients | 3D scans, synthetic HRTFs, headphone EQ |

Every value above was read from the files with an HDF5 reader (`h5py`): the global attributes, `Data.IR`,
`Data.SamplingRate` and `SourcePosition`.

## The choice: SADIE II

**SADIE II is shipped. The default head is D2, the KEMAR. D1, the Neumann KU100, ships beside it.** Anthony chose
by ear on 09/12/2026, from the hand pan rendered in the 8 m studio through each head (ticket 09,
`tools/render_scene.cpp`): the KEMAR gives more depth.

Why SADIE II:

- **Its licence is the clearest.** Apache 2.0 is stated identically in the files, in the record and in its own
  `LICENSE.txt`. It allows commercial use and is compatible with the AGPL-3.0 of the studio. What it asks: ship a
  copy of the licence, keep the copyright notice ("Copyright 2018, University of York") and state what was changed.
- **It has the densest grid**: 8802 directions, the whole sphere. A source placed anywhere in the room is close to a
  measured direction, so the HRIR between measured directions needs little interpolation.
- **It is measured at the rates a studio runs at**: 44.1, 48 and 96 kHz, each its own measurement-derived file. No
  resampling at these rates. At other rates (88.2, 192 kHz), the 96 kHz file is resampled.
- **Dummy heads, not people**: a manufactured head that is the same for every user. Not one particular person's
  head, which another listener would hear as foreign.
- **It is small**: about 38 MB per head for the three rates, zipped.

Why not the other two:

- **HUTUBS**: its licence is clean (CC BY 4.0, stated identically three times). But its measured grid has 440
  directions, it has only 44.1 kHz, and its only dummy head is FABIAN. It is the **second source**. Its heads come
  with meshes (58) and anthropometry (93), and so would let a later ticket fit a listener's own head.
- **SONICOM**: **excluded for now.** The files say CC BY-SA 3.0, the paper says MIT, and the dataset page says
  "research purposes". Until Imperial College confirms one licence in writing, shipping it would rest on a guess.

A head modelled by the GRM (a sphere and the ears' reflections) is not needed: a measured set qualifies. It stays an
option for distances where a fixed measurement at 1.2 m is wrong (sources very close to the head), to be weighed in
ticket 09.

## How the studio takes it

- **Not committed to the repository.** The build downloads the archives from Zenodo, as it does cppgrm, and checks
  them against their SHA-256:

  | File (record 12092466) | SHA-256 |
  |---|---|
  | `D1_HRIR_SOFA.zip` (KU100) | `366321fa78f211bacc0ec6bea96701625b196a5db54ec16748b0eab0b9705f75` |
  | `D2_HRIR_SOFA.zip` (KEMAR) | `2561af2c09688c95f3909303cd2ac51cb8c15abb574903f17f635e1376cbce94` |
  | `LICENSE.txt` | `49bbe9114e49214df2ccc324cb3ac8d1d1aa1c3a0947f94c286765e86647b32e` |

  Each archive holds `<head>_44K_16bit_256tap_FIR_SOFA.sofa`, `<head>_48K_24bit_256tap_FIR_SOFA.sofa` and
  `<head>_96K_24bit_512tap_FIR_SOFA.sofa`.
- **Shipped with its licence**: the installer and the about box carry `LICENSE.txt`, the copyright notice and the
  reference below.
- **Read by the scene (ticket 09).** A SOFA file is HDF5, so the scene needs a reader. That choice, and its licence,
  belongs to ticket 09.

## Sources

- [SADIE] C. Armstrong et al., "A Perceptual Evaluation of Individual and Non-Individual HRTFs: A Case Study of the
  SADIE II Database", *Applied Sciences* (2018), https://doi.org/10.3390/app8112029. Data recorded by Cal Armstrong,
  Lewis Thresh and Gavin Kearney: https://zenodo.org/records/12092466 (V2-2).
- [HUTUBS] F. Brinkmann, M. Dinakaran, R. Pelzer, P. Grosche, D. Voss, S. Weinzierl, "A cross-validated database of
  measured and simulated HRTFs including 3D head meshes and anthropometric features", *J. Audio Eng. Soc.* (2019),
  https://doi.org/10.17743/jaes.2019.0024. Data: https://doi.org/10.14279/depositonce-8487.
- [SONICOM] I. Engel et al., "The SONICOM HRTF Dataset", *J. Audio Eng. Soc.* (2023),
  http://www.aes.org/e-lib/browse.cfm?elib=22128.
- [EP25] "The Extended SONICOM HRTF Dataset and Spatial Audio Metrics Toolbox", Forum Acusticum 2025,
  https://arxiv.org/abs/2507.05053.
- [AXD] https://www.axdesign.co.uk/tools-and-devices/sonicom-hrtf-dataset (read 09/12/2026).
