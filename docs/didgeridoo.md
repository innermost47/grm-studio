# The didgeridoo

The studio's first self-sustained instrument ([architecture](architecture.md), section 10): the player's lips keep
feeding an air column, and the column's answer drives the lips back. What the published measurements say, the model
retained for it, every value with its source and spread, and what is still missing. Written on 16/12/2026 after
reading every source below in full; nothing here is coded yet (lot 16b).

## Sources

All from the music acoustics group of UNSW Sydney, the only group that measured the player's vocal tract while
playing. Read in full, figures included.

| Key | Reference |
| --- | --- |
| [T05] | A. Z. Tarnopolsky, N. H. Fletcher, L. C. L. Hollenberg, B. D. Lange, J. Smith, J. Wolfe, "The vocal tract and the sound of a didgeridoo", Nature 436, 39 (2005). doi:10.1038/436039a. https://www.phys.unsw.edu.au/~jw/reprints/yidakiNature.pdf |
| [T06] | A. Z. Tarnopolsky et al., "Vocal tract resonances and the sound of the Australian didjeridu (yidaki) I. Experiment", J. Acoust. Soc. Am. 119, 1194-1204 (2006). https://www.phys.unsw.edu.au/jw/reprints/Tarnopolskyetal.pdf |
| [F06] | N. H. Fletcher, L. C. L. Hollenberg, J. Smith, A. Z. Tarnopolsky, J. Wolfe, "Vocal tract resonances and the sound of the Australian didjeridu (yidaki) II. Theory", J. Acoust. Soc. Am. 119, 1205-1213 (2006). https://www.phys.unsw.edu.au/jw/reprints/Fletcheretal.pdf |
| [S07] | J. Smith, G. Rey, P. Dickens, N. Fletcher, L. Hollenberg, J. Wolfe, "Vocal tract resonances and the sound of the Australian didjeridu (yidaki) III. Determinants of playing quality", J. Acoust. Soc. Am. 121, 547-558 (2007). doi:10.1121/1.2384849. https://www.phys.unsw.edu.au/jw/reprints/didj3JASA.pdf |
| [F01] | N. H. Fletcher, L. C. L. Hollenberg, J. Smith, J. Wolfe, "The didjeridu and the vocal tract", Proc. ISMA 2001, Perugia, 87-90. https://www.phys.unsw.edu.au/jw/ISMAdidjpaper.pdf |
| [SB07] | M. Schneider, J. Smith, J. Wolfe, "Branched ducts and the didjeriduo", Acoustics Australia 35, 51-55 (2007). https://www.phys.unsw.edu.au/jw/reprints/SchneiderEtAl.pdf |
| [SP08] | M. Schneider, J. Smith, J. Wolfe, "Improving the quality of a simple plastic 'didjeridu'", Proc. Acoustics 2008, Geelong. https://www.phys.unsw.edu.au/jw/reprints/AAS2008didj.pdf |
| [SS87] | M. M. Sondhi, J. Schroeter, "A hybrid time-frequency domain articulatory speech synthesizer", IEEE Trans. Acoust. Speech Signal Process. 35(7), 955-967 (1987). doi:10.1109/TASSP.1987.1165240 (turbulence noise from the squared Reynolds number of an opening, Eqs. (19), (22)-(24)) |
| [HDP71] | H. Hollien, D. Dew, P. Philips, "Phonational frequency ranges of adults", J. Speech Hear. Res. 14(4), 755-760 (1971). doi:10.1044/jshr.1404.755 (332 men: lowest and highest phonation 78 and 698 Hz on average, falsetto included; read in its abstract) |
| [KF22] | E. Krzych-Fałta, P. Szczęsnowicz-Dąbrowska, B. Samoliński, A. Grzanka, O. Wojas, "The normal ranges of selected acoustic rhinometry parameters depending on age and sex", Adv. Dermatol. Allergol. 39(1), 171-181 (2022). doi:10.5114/ada.2021.105360 (the nasal valve's area, men, each side: 0.37 to 0.61 cm² over the age groups) |
| [B20] | H. Boutin, J. Smith, J. Wolfe, "Trombone lip mechanics with inertive and compliant loads ('lipping up and down')", J. Acoust. Soc. Am. 147, 4133-4144 (2020). doi:10.1121/10.0001466. https://newt.phys.unsw.edu.au/jw/reprints/lipping.pdf (brass players' lips, filmed: the energy they hold and lose each cycle) |
| [G14] | C. C. Gordon et al., "2012 Anthropometric Survey of U.S. Army Personnel: Methods and Summary Statistics", NATICK/TR-15/007 (2014), as tabled by The Ergonomics Center (NC State University), "Anthropometric Data for U.S. Adults" (11/2024) (eye height, sitting eye height, popliteal height: where the player's lips are; not from UNSW) |
| [W24] | J. Wolfe, J. Smith, "A review of didjeridu (didgeridoo) acoustics", Proc. Meetings on Acoustics 52, 035004 (2024), 185th ASA meeting, Sydney, December 2023. doi:10.1121/2.0001868. https://www.phys.unsw.edu.au/jw/reprints/didjeridu_review.pdf |

Cited by these papers, not read yet, and needed later (see [What is missing](#what-is-missing)): L. Hollenberg, "The
didjeridu: lip motion and low frequency harmonic generation", Aust. J. Phys. 53, 835-850 (2000) (its publisher's
pages answer 404 in December 2026); J. Wolfe, J. Smith,
the 2008 electroglottograph study of singing while playing (cited in [W24]); Wiggins and Storey (2010, MRI) and
Zolotas and Bird (2010, ultrasound) on circular breathing; Smith, Rey, Wolfe, Proc. Acoustics 2011 (the seven quality
criteria against the measured impedances).

## What the measurements say

### The instrument

- A eucalypt trunk or branch hollowed by termites, **1.2 to 1.5 m** long [T06] [W24]. Bore **30 to 50 mm at the
  mouth**, **40 to 150 mm at the far end** [T06]; on 38 instruments of the Didjshop collection, `d_in` from 30 to 60 mm
  and `d_out` (geometric mean of the largest and smallest diameters) from about 35 to 145 mm [S07] Fig. 11. A ring of
  beeswax seals the lips [S07]. The detailed bore of a real instrument is **unknown even to those who measure it**
  [S07]: only its two ends and its impedance are measured.
- **The drone is the lowest resonance**: 55 to 80 Hz, usually about 70 Hz [F06] [F01]; on the 38 instruments, the
  first impedance peak `f1` lies between **50 and 105 Hz** and the nominal pitch between A1 (55 Hz) and G2 (98 Hz),
  on average **2 % above `f1`** [S07].
- The resonances of a flared, truncated cone form a **"stretched" quasi-harmonic series**, between the 1:3:5 of a
  cylinder and the 1:2:3 of a complete cone [F06]; the second mode sounds appreciably below a twelfth [F01]. Measured:
  `f2/f1` from **2.6 to 3.0** [S07]; the "harmonicity" (slope of `f_n` against `(2n - 1) f1`, first six peaks) from
  **0.72 to 1.0** [S07].
- Measured input impedance, 0.05 to 3 kHz [S07]: characteristic impedance `Z0` (geometric mean of the first maximum
  and first minimum) **0.2 to 1 MPa s m⁻³**; first peak `Z1` **5 to 40 MPa s m⁻³**; `Z1/Z0` **20 to 70**; `Q1` **12
  to 86**; `Z2/Z1` **0.2 to 1.4**; the peak magnitudes fall as `Z_i = Z1 exp(-λ (f_i - f1))` with `λ` **1 to 6
  kHz⁻¹**. `Z0` varies as `d_in⁻²`, slope **190 ± 30 MPa s m⁻⁵** (a cylinder would give about 500) [S07].
- **What players call a good instrument** [S07] [W24]: not its pitch, not its resonance frequencies nor their
  harmonicity, but a **low impedance, above all between 1 and 2 kHz** (the maximum there: about 1 MPa s m⁻³ or less
  for the best, 3 or more for the worst; correlation p = 3 × 10⁻⁷), a low `Z0`, a wider mouth end, a wider far end,
  and, more weakly, a sharp, strong first peak (`Q1`, `Z1/Z0`). The reason: the player's vocal tract can only shape
  the sound where its own impedance peaks are comparable with the instrument's or larger [S07] [W24].
- Cylindrical PVC pipes are judged poor (3/10 on average for 38 mm), worse when narrower: **2.0, 3.2, 4.0 / 10 for
  25, 38, 50 mm** [S07] [SP08]. 50 mm is about the widest a player's face can seal [SP08]. Felt in the bore lowers
  the impedance above 1 kHz but makes the instrument quieter and lower in pitch; a flare at the far end lowers the
  high peaks and radiates more [SP08]. A forked trunk (a second branch) can lower the 1-2 kHz impedance too [SB07].

### The vocal tract

- Measured **just inside the lips, while playing**, 0.2 to 3 kHz in 5.383 Hz steps [T06] [W24]. Tongue high, near
  the palate: broad peaks at about **1.5, 2.1 and 2.8 kHz**, up to **8 to 10 MPa s m⁻³**; tract maxima in general **2
  to 10 MPa s m⁻³** in 1-3 kHz [T06]. Tongue low: no strong peak, about **1 MPa s m⁻³** [T06].
- **The formants of the sound sit at the tract's impedance minima, its anti-formants at the maxima**: slope
  **0.93**, r = **0.98**, 46 measurements, 3 players [T05] [T06]. With the tongue high, a strong formant at about
  **1.8 kHz** between peaks at 1.5 and 2.0 kHz [T05] [W24].
- Strong tract resonances need the **glottis partly closed** (adducted): it reflects the waves and keeps them from the
  resistive lungs. Experienced players do it, mostly without knowing [T05] [F06].
- The network of the whole player [F06] Fig. 2: muscle pressure and the lungs, the glottis, the upper tract `Z_V`,
  the lip valve, the bore `Z_D`, the radiation `Z_R`. Its values:
  - lungs: near 70 Hz and from 0.5 to 3 kHz, **almost purely resistive, about 2 × 10⁶ Pa s m⁻³** (the bronchus's
    characteristic impedance); tubules about 1 L, alveolar sacs about 3 L [F06];
  - adducted glottis: opening about **2 × 10 mm**, effective thickness about **5 mm**, an inertance of about
    **300 ω Pa s m⁻³**, i.e. **2 to 6 MPa s m⁻³** between 1 and 3 kHz [F06]; trachea about **20 mm** in diameter,
    `ρc/S` about **1 MPa s m⁻³** [F06];
  - high tongue: a narrow passage of about **10 mm** effective diameter from the tongue's root to the lips [F06];
  - the simplified tract of [F06] Fig. 2(d) and Table I: **two series LRC branches** (their series resonances, the
    tract's impedance **minima**, at **1.5** and **2.5 kHz**, **Q = 10**, `(L/C)^½` = **4 MPa s m⁻³**) in parallel
    with an **LR branch** (glottis, area **20 mm²**, effective length **5 mm**, and the lungs).

### The lips

- They vibrate as an **"outward swinging door"** (+, −) [T06] [F01] [F06]: the drone sits **a little above** the
  bore's resonance; the player can move it over about **a semitone (6 %)**, and raises it to bring out formants
  [F06]. Measured: about **3 Hz above** the first resonance [T06]; **1.03 × `f1`** in the high-tongue model [F06].
- Stroboscopic measurements at about 70 Hz (period 14.3 ms): the lips are **closed for about half the cycle**; the
  open area peaks at about **135 mm²** (tongue high) and **110 mm²** (tongue low) [T06] Fig. 9. Opening area
  harmonics `s_n = s0 / n²` [F06] Eq. (8), steeper than `n⁻²` above n = 5 with the tongue low [T06] Fig. 9(c).
- [F06] does **not** give the lips' mass, stiffness or damping: "a model for lip vibration is possible", its
  predictions given "by assuming reasonable values". Its Table I uses **`s0` = 50 mm²**.

### The player

- **Circular breathing** [T06] [W24] Fig. 2: blowing, the velum is raised and the cheeks fill; then the velum drops,
  the back of the tongue seals the mouth, the cheeks and tongue push the stored air into the instrument while the
  player breathes in through the nose. Inhalations typically **0.2 s**, three in **3 s** in [T06] Fig. 10. Mouth
  pressure **0.8 to 2 kPa**, flow **0.1 to 0.3 L/s** [T06]. The two phases sound different (another tract), and
  **that rhythm is imposed on the drone**; the name itself may be onomatopoeic of it [W24].
- **Toots**: brief soundings of the second resonance, typically **a ninth to an eleventh** above the drone, to break
  the drone or end a performance [W24]; between **2.5 and 3 times** the drone [F06]. Rapidly sounding the first
  three resonances ("bugling") is possible but rare [W24].
- **Singing while playing** [F06] Eq. (28) [W24]: the vocal folds at `g` and the lips at `f` both clip the flow,
  `U = A ⟨sin ω_D t − x1⟩ ⟨sin ω_V t − x2⟩`, which gives components at **`m g ± n f`**. Sung a fifth above (`g =
  3f/2`), `g − f = f/2`: an octave below the drone; a fourth above, a twelfth below; a tenth above (5:2), `ω_D/2`
  again [F06] [W24]. Measured: `f` = 71 Hz, `g` = 106 Hz, components on multiples of 35 Hz [W24] Fig. 4. The folds
  can be **driven by the lips** with no intent of singing [W24].
- Sound pressure in the mouth, comfortable playing: **130 to 145 dB** re 20 µPa [W24].
- Two styles [F06]: Eastern Arnhem Land (Yolngu) players prefer **nearly cylindrical** bores (rhythm, toots);
  Western Arnhem Land players prefer **flared** bores (formants).

## The model retained

The model is [F06]'s network, played in time rather than solved by harmonic balance, because the studio plays it
live. Every block below is a GRM network solved off the audio thread (its model a plain struct, posted by mailbox),
except the lip valve and the flow, which are the self-sustained loop and run on the audio thread.

```
 muscle pressure p_L ─ lungs + glottis ─ upper tract Z_V ─ p_M ─ lip valve S(t) ─ p_D ─ bore Z_D ─ U2 ─ Z_R ─ room
                       (LR branch)       (LRC branches)          (Eq. 9, Eq. 16)          (Eqs. 3-5)      (Eq. 6)
```

1. **The bore** (`modules/resonators`, network): the bore as a chain of truncated cones, each by its transfer
   coefficients [F06] Eq. (5) (Eq. (3) for a cylinder), the wall losses `k = ω/c − jα`, `α ≈ 10⁻⁵ β ω^½ / d`
   [F06] Eq. (4), the far end loaded by the radiation impedance [F06] Eq. (6). It gives the input impedance `Z_D(ω)`
   and the transfer `Z21 / (Z22 + Z_R)` to the radiated flow [F06] Eq. (26), from which the radiated power [F06]
   Eq. (27). `c` and `ρ` come from the existing `SoundSpeed` and `AirDensity` modules.
2. **The upper tract** (network): [F06] Fig. 2(d), two series LRC branches and an LR branch, each tongue position a
   set of branch values solved from what [T06] measured (peak frequencies, heights, the low-tongue level).
3. **The lip valve** (`modules/exciters/lips`, the first self-sustained module): [F06] Eq. (9), `m z̈ + γ ż + m
   ω0² (z − z0) = A (σ1 p_M + σ2 p_D)` with (σ1, σ2) = (+1, −1), the outward swinging door; the opening area from
   `z`; the flow by Bernoulli, `U = [2 (p_M − p_D) / ρ]^½ S(t)` [F06] Eq. (16); `p_L − p_M = Z_V U` and `p_D = Z_D U`
   [F06] Eqs. (14), (15).
4. **The voice**: a second valve on the glottis, its area clipped at the sung frequency, as [F06] Eq. (28) does.
5. **The radiation into the room**: the far end of the bore is the instrument's point in the scene (its sources, as
   the hand pan's fields are), radiating the flow `U2`.

Claude's choices, to be checked in 16b, not taken from the sources:

- **`Z_D` and the transfer played as sums of resonances.** The impedance computed by the transfer matrices is made,
  off the audio thread, into the bore's free modes with their exact residues (see [What 16b found](#what-16b-found));
  the tract into its own modes. The audio thread then solves, each
  sample, one scalar equation (Bernoulli against the instantaneous part of `Z_V + Z_D`) with no iteration. The fit
  is accepted only if it matches the transfer-matrix impedance up to 3 kHz, where every measurement stops.
- **The lips' unknowns calibrated, not invented.** Since no source gives the mass, stiffness and damping of a
  player's lips, they are solved (a GRM calibration resolved at build, as the hand pan's) so that the loop reproduces
  what [T06] and [F06] measured: playing frequency 1.03 `f1` (+3 Hz), lips closed about half the cycle, peak area
  110 to 135 mm², `s_n ∝ n⁻²`. If no set of values reproduces all four with their spreads, that is reported, not
  hidden by tightening.
- **The studio's own instruments** are described by what is measured on real ones: length, `d_in`, `d_out`, a
  profile between them, the wall-loss factor `β`. The profiles chosen must land inside the ranges of [S07] (`f1`,
  `Z0`, `Z1`, `Q1`, `f2/f1`, harmonicity). `β` = 12 is [F06]'s value for a rough bore ("about 2.4 for perfectly
  smooth walls, but may become much larger"); it is a model value, not a measurement, and is calibrated against
  `Q1` and `Z1`.
- **The tongue between low and high** (the vowel lane of the roll): the tract values interpolated between the two
  measured configurations. Only the ends are measured.

## What 16b found

The loop runs: the lips, the tract and the bore played sample by sample, one closed-form root per sample, and the
drone it plays is the measured one at 44.1, 48 and 96 kHz alike (`test_didgeridoo_loop`).

- **Resonances in time.** A response is played as its modes (`ModalResponsePlayer`): each pole an oscillator, the
  flow held over the sample, what it gives split into a history and a gain so that the valve's flow is solved
  exactly. The tract is exactly its three modes plus an inertance and a resistance (to 1e-9 from 1 Hz to 20 kHz).
  The bore's modes are its free modes (Newton on `c Z_R + d = 0` at complex frequency) with **exact residues**; only
  the modes left out above the band are fitted, as a direct and a proportional term of the impedance (the transfer:
  its modes alone). Both within 0.15 dB of the transfer matrices from 50 Hz to 3 kHz; the gap is the trace of the
  wall losses' `√ω`, which no sum of poles follows exactly, largest at the first minima, 55 dB under the maxima.
- **The vocal tract** of a high tongue, solved from [T06] and [T05]: the glottis is a hidden node, the network
  finds 13.7 mm² (the model value 20 mm² caps the first maximum near 6 MPa s m⁻³ where 8 are measured).
- **The lips**, solved at build (`tools/solve_didgeridoo_lips.cpp`, about two minutes) from eight measurements and
  five unknowns: one set of lips plays them all. Tuning 0.643 `f1` (44.6 Hz), quality 6.04, **pressed together at
  rest** (−106 mm², the pressure opens them), lungs 1573 Pa. They play the drone at 1.024 `f1`, open 55 % of the
  cycle, 119 mm² (tongue high) and 125 mm² (tongue low) at their widest, harmonics falling as `n^−2.09`, 0.16 L/s,
  1245 Pa in the mouth. Without a measure of their damping the network sent their quality to infinity (lossless lips
  play the drones as well): the quality is taken from [B20], `Q = 2π E / W` with the lips' kinetic energy (about
  37 µJ) and the work done on them each cycle (38 ± 28 µJ, which "is capable of replacing the energy lost per
  cycle"), measured on trombonists: no such measurement exists on didjeridu players.
- **Two regimes.** Blown up slowly with the tongue high, the loop settles on the bore's second resonance with the
  lips barely moving (never closing), whatever the wall losses; attacked at once (the breath let through by the
  tongue, under 20 ms) it always plays the measured drone. Players attack so; the performance does.
- **Toots** come when the lips tighten to 1.5-2 times their tuning: onto the second resonance, 2.72 times the
  drone, within [F06]'s 2.5-3. Tightening is a smaller, lighter part of the lips vibrating, as stiff (a choice: no
  source measures it): raising their frequency alone closes them, the opening a pressure holds falling as `1/ω0²`.
- **Singing** a fifth above (folds closed a third of each cycle, a choice: Eq. (28) leaves it free) brings the odd
  multiples of `f/2` out, 12 to 21 dB under the drone, absent from it otherwise, as [W24] Fig. 4.
- **The calibration bore** (1 m cylinder of 40 mm flaring to 90 mm over 0.5 m, smooth) lies within every range of
  [S07] checked: `f1` 69.4 Hz, `Z1` 21.6 MPa s m⁻³, `Z0` 0.42, `Z1/Z0`, `Q1` 52, `f2/f1` 2.78, harmonicity 0.82, the
  peaks falling with λ = 4.3 kHz⁻¹ (fitted, as [S07] Eq. (1), to the first six maxima), 1.05 MPa s m⁻³ at most
  between 1 and 2 kHz (a good instrument).
- **Listening**: `tools/render_didgeridoo.cpp` plays a thirty-second performance (attack, slow vowel, a tongue
  groove with circular breathing, toots, singing) dry and in the 8 m test studio through the KEMAR, sixteen times
  faster than real time.
- **The breath**: the air between the lips is turbulent when they open wide, its Reynolds number (Eq. (22) of
  [SS87], `Re² = 4ρ²U²/(πμ²S)`) reaching about 4000 at the widest opening. Its noise is a pressure in series with the
  pressure across the lips, `p_n = g u (Re² − Re_crit²)` [SS87] Eq. (19), the aspiration's constants (a jet into a
  duct with no obstacle, as the glottis's into the tract: a choice; [SS87]'s constriction source, tuned for a
  fricative against the teeth, gave a noise flow larger than the lips' flow itself). It lifts the floor between the
  drone's harmonics from 85 dB under them to 27 dB under, 4 to 8 kHz, only while the lips are open; their pulses
  breathe. The lips are solved on the laminar loop: a turbulent drone is a draw, its measures no longer smooth in the
  nodes; the turbulent drone is checked against the same measurements. The noise keeps the band [SS87] heard it in
  (below 10 kHz, a fourth-order roll-off), so that it is the same at every sample rate.
- **The sniff**: while the cheeks blow, the player draws back through the nose what the lungs gave the lips since
  the last breath, in 0.2 s [T06], the flow a half sine (about 2.3 L/s at its top after 1.8 s of drone), shared by
  the two nasal valves (0.49 cm² each, the middle of [KF22]). Its Reynolds number there is about 12 000: turbulent,
  the aspiration's noise again. That noise drives the passages on either side of a valve, taken as ducts that send
  nothing back (ρc/S each: a choice, the nose's resonances unmeasured); radiated as its short-circuit flow it was as
  loud as the drone, since that load is thirty times the source's own resistance. The nose is a second point the
  player sounds from, at the mouth end; a breath is placed between the calls (no one sings while breathing in), the
  tongue gliding back to seal the mouth and the cheeks squeezing in over 25 ms.
- **The calls**: "when the vocalization frequency is varied in a glide, the heterodyne frequencies also glide, some
  in either direction ... often used to imitate the cries of animals", the lips lipping down easily [W24]. The
  performance howls (the voice from 170 Hz into falsetto at 560 Hz with a vibrato, the lips lipped down 3 %), cackles
  (sung syllables climbing from 360 to 640 Hz), barks and growls, every pitch within a man's phonation [HDP71]. At a
  howl's top the components around the sung pitch lie 6 to 11 dB under the drone's fundamental. A voice may leave
  its folds a little apart (breathy: the glottis's narrowest opening a fraction of its widest, a choice); one whose
  folds never close changes nothing, bit for bit.

## The bore a composer chooses (16b'')

- **What is chosen**: the length, the diameter at the mouth and at the open end, and where the bore starts to flare
  (a cylinder of the mouth's diameter, then a cone): a PVC pipe never flares, a truncated cone flares from the mouth,
  the calibration bore flares over its last third (`BoreDesigner`).
- **What holds it**: the mouth from 25 mm (the narrowest PVC pipe players were given [S07] [SP08]) to 50 mm (the widest
  a face seals [SP08]); the open end no narrower than the mouth, no wider than 150 mm [T06], and flaring no more than
  the 38 instruments did, d_out / d_in from 1 to 3.9 (read on [S07] Fig. 11(c)); the length where the first resonance
  is one of theirs, 50 to 105 Hz (a 25 mm pipe: 0.81 to 1.71 m), found by a secant on ln f1 against ln L, always from
  1.5 m (a design held is held again unchanged).
- **The player tunes the lips to the bore**: their natural frequency follows its first mode, their gain grows as the
  square of the ratio, the law the toots already use (a choice). Without it the calibrated lips held no drone on a
  bore at 105 Hz and opened too wide at 50 Hz; with it, on every bore whose second resonance lies 2.6 to 3 times over
  its first as on the 38 instruments of [S07], from a narrow pipe to a wide bore with a bell, at its shortest and its
  longest, the drone sits 1.5 to 6.5 % above the first mode, the lips open 53 to 54 % of the cycle, 108 to 128 mm² at
  their widest, 0.12 to 0.18 L/s, 1.23 to 1.35 kPa in the mouth.
- **A cone flaring from the mouth** spaces its resonances closer (f2 about 2.1 f1; [SP08]'s long horn 1.85): no
  measured instrument does, and played with the tongue high at its shortest the widest leaps to its second mode. The
  studio lets the composer build it: it is the instrument saying no.
- **The walls of a termite bore**: [F06]'s rough value (β = 12) over a whole bore sharpens its first peak less than any
  of the 38 instruments (calibration bore: Q1 10.8, Z1 / Z0 11, both under [S07]'s lowest), so that β is calibrated on
  [S07] instead: 4.0 puts the calibration bore's Q1 at the geometric middle of theirs (31.8 against 32), Z1 / Z0 at 32;
  Z1 / Z0 leaves their range above β ≈ 6.
- **A termite bore** (`TermiteBore`): the design is its overall shape; every 10 cm a diameter is drawn within ±20 % of
  it, the mouth and the open end kept, cones between them (both choices: no profile was ever published). One tree (a
  seed) one bore. A draw is kept only if its impedance leaves none of [S07]'s ranges the smooth design holds (eight in
  ten draws do on the calibration design); the galleries lower the first resonance a little (65 to 67 Hz against 69),
  move the high peaks (λ 2.7 to 4.4 per kHz, the largest impedance in 1-2 kHz 0.8 to 1.24 MPa s/m³), and the
  calibrated player holds the drone on each. [S07]'s measures of a bore are computed once, by `BoreSignatureMeter`.
- **Toots aim at the second resonance of each bore**: the tension the sweep found on the calibration bore (1.6, for
  f2 = 2.78 f1) is kept in proportion to each bore's f2 / f1, so that a PVC pipe toots a twelfth up (3 f1) and a
  termite bore near 2.9 f1.
- **Listening**: the performance on four bores, `renders/didgeridoo_<bore>_*.wav`: a 38 mm PVC pipe 1.2 m long
  [SP08] (70.8 Hz), the calibration bore smooth (69.4 Hz), eaten by termites (tree 1, 67.1 Hz), and a 2 m bass eaten
  (45 mm flaring to 110 mm over its last 60 cm, tree 2, 51.7 Hz).

## The didgeridoo in real time (16c)

- **Solved on its worker** (`DidgeridooSolver`, on `SolverWorker` as the hand pan): a request is the design, smooth or
  eaten by a tree (its seed), and the air; the answer is the bore's free modes and residues from 20 Hz to 3 kHz (its
  `BoreResponse`) and its length. A request that changes nothing is not solved again.
- **Searching a bore's modes fast**: the impedance is sampled on a grid relative to the frequency (a step of f / (4 ×
  86), a quarter of the width of the sharpest peak [S07] measured), each peak's top, height and Q read from the
  parabola through 1 / |Z|² at three points, Newton started there. A bore is solved in 0.3 to 1.8 s, the longest
  allowed (9 m, 140 modes) included.
- **Played without allocating**: the loop reserves the oscillators of the longest bore allowed (192), so that a new
  bore is posed on the audio thread between two blocks; the player's lips are tightened to it there
  (`DidgeridooLoop::prepare`).
- **The engine** (`DidgeridooEngine`): what the player does is posed between blocks, the loop and the nose played
  sample by sample, the volume acceleration at each opening turned into the pressure a monopole makes at the scene's
  reference distance (ρ / 4π r, the hand pan's convention) on two points (`DidgeridooLayout`): the open end, a run
  along the bore at its length from the lips, and the nose, 4 cm above the lips (a choice). Rendered by blocks of any
  size, it is the offline loop bit for bit; the listening renders go through it. It costs about 2 % of a 256-sample
  block at 48 kHz on the machine of `docs/real-time-budget.md`.
- **The lips' measurement made smooth**: the lips' network descends on what a played drone measures. Counted in whole
  samples (the fraction open, the window between the first and last crossing), every measurement jumped when a cycle
  entered the record: the network wandered on those steps, and its answer hung on the last bits of the bore's modes
  and of the compiler's mathematics. `LipMotionMeter` now reads the lips' signed opening through a Hann window over the
  whole record, its zeros and crossings interpolated, the frequency from the crossings' times in a weighted line: a
  change of the lips by 10⁻⁷ moves every reading by as much. The network converges in 45 steps (191 before), a minute
  instead of five, to a lower cost (0.997 against 1.011). Its valley stays flat along the tuning: GCC and MSVC land
  0.02 apart on it, both playing the eight measurements.

## A didgeridoo part (16d)

- **The Feel, shared by every instrument** (`modules/feel`, `models/feel`): a part is a set of lanes on one grid of 48
  knots a quarter note, each lane smooth (a looped monotone cubic), held, or gated (it enters and leaves silence at a
  knot). An instrument only says what its lanes are and what shapes it offers; the lanes, recipes, couplings and
  profiles are the same for all, so that every roll that draws them is the same roll.
- **Recipes**: a named shape written on a span (start, end, bend, variation, smooth, amount, phase, seed; replace or
  add), kept with its zone: written again on the same span it is tuned, the values drawn by hand on it kept. Shapes
  that draw use dice keyed by what they draw and where, never by order (GRM Guitar's `Dice`).
- **Couplings**: a recipe can follow another lane, moving as that lane moves away from its neutral value, times a
  link from -1 to 1, as a share of each range; resolved sources first, two lanes following each other over the same
  knots refused. GRM Guitar pulled the follower toward the lane it followed: a breath following the voice fell as soon
  as the voice stopped. Here the breath is pushed by the call and left at the player's own between calls.
- **Profiles**: several recipes written at once, all or none, for one kind of instrument; saved in a `.grmfeel` file
  that names lanes and shapes (`ProfileFile`), read back checked and refused saying where. The didgeridoo offers
  nineteen (`DidgeridooProfiles`): the drone, a slow vowel, four grooves, toots, a dingo howl, a kookaburra, barks, a
  growl, a sung fifth, a pause, letting go, a swell, breaths, wandering. Sung pitches are written in semitones over
  the drone a player usually plays (70 Hz [T06]): a call keeps its shape over every bore.
- **The didgeridoo's lanes** (`DidgeridooLanes`): Breath (gated, 0 to 2 times the lungs' pressure), Vowel (the tongue,
  low to high), Lips (±3 % of their tension), Toot (held), Voice (gated, how far the folds close), Pitch (-12 to +44
  semitones over the drone, a fifth at rest [W24]), Nose (held: breathing in). Its player articulates them
  (`PartPerformance`): the breath tongued in after a pause and stopped before one, the air stopped around each toot,
  the tongue gliding to seal the mouth before a breath, the folds closing as a call begins and parting as it ends.
- **The listening performance is a part**: the 38 s of 16b' are now nineteen bars written with the profiles alone
  (`tools/didgeridoo_song.hpp`), played through the engine. Only what a profile cannot say was lost: the howl's
  vibrato, the pressure's slow waver, the exact second of each call.

## The didgeridoo in the session (16e)

- **Where it stands**: held at the player's lips, straight before them, its bore going down to the floor, the bell
  resting there (Anthony, 17/12/2026). The lips are taken at the eyes' height of the average body of ANSUR II [G14]
  (sitting eye height above the seat plus the knee's popliteal height when seated; eye height when standing), less
  7 cm from the eyes to the lips (a choice: no published distance was found). The bore's slope is the one that brings
  its far end to the floor, never steeper than 60 degrees (a choice); a bore too short to reach the floor at that
  slope leans on its support, the catalogue's "Didgeridoo stand", and the player's hand stays free. A player has one
  pair of lips: a second didgeridoo on the same stand is refused.
- **In the audio graph**: its voice solves the bore on its worker in the room's air (`DidgeridooVoice`), and its
  player (`DidgeridooPerformer`) is a part of the player of the whole stand (`StandPerformer`), beside the hands of a
  hand pan. Its parts are not compiled into gestures: the song of each player's instruments is a schedule of the
  parts each card plays (`PartSchedule`), read along the transport's clock by the voice as it renders
  (`DidgeridooSong`). Every 16 samples of the graph's count (a choice) the player poses what the part's lanes say at
  that instant, tuned to the solved bore (`PartPerformance`); the graph's block is never cut for it. A note from the
  keyboard reaches no mouth: it is refused, and counted. The graph so played is the engine and the scene driven by
  hand, bit for bit.
- **Sympathy through the room's air** (`BoreResonances`, 16e): each free mode of the bore meets the room at the open
  end, which radiates its flow. Its modal mass is not chosen: the bore's model gives it. A mode is one pole of both
  the input impedance (residue r_in) and the transfer to the open end (residue r_rad); its energy at the lips,
  |p_L|² / 4|r_in|, and its flow at the open end, |r_rad / r_in| |p_L|, give its acoustic mass there,
  m = |r_in| / 2|r_rad|². For a lossless cylinder, [F06] Eq. (3) gives m = ρ L / 2S, M = ρ S L / 2: found within 1.8 %
  (L with its end correction). With no loss at its walls, that mass and the open end's radiation resistance [F06]
  Eq. (6) give each mode the very decay the bore's model has while the open end is compact (ka < 1/2), within 0.7 %.
  On every bore, the room's air takes less than a mode's whole decay while ka < 1 (1 to 65 % of it); above, the
  studio's monopole radiation overstates a wide bell, and the room's sympathy holds the mode's area to its decay. A
  didgeridoo at rest sings with a drone 1.2 m away, and with a hand pan its player strikes (about -53 dB under its
  own drone).
- **In the project file**: the didgeridoo's bore (length, diameters, flare), its wall (smooth or termite) and tree,
  whether it leans on its support, and its parts with their Feel lanes (each lane's knots by name, each zone's recipe
  and points), the bore held in what is measured when read.

## The values

Spread = half the published range, relative to the value, as [sourced constants](sourced-constants.md) asks. "Model
value" = a value [F06] uses in its model without a range: a starting point, never treated as a measurement.

| Value | Retained | Spread or range | Source |
| --- | --- | --- | --- |
| Length | 1.35 m | 1.2-1.5 m (±11 %) | [T06] [W24] |
| Mouth end diameter `d_in` | 40 mm | 30-50 mm [T06]; 30-60 mm on 38 [S07] | [T06] [S07] |
| Far end diameter `d_out` | — | 40-150 mm [T06]; ~35-145 mm [S07] | [T06] [S07] |
| Widest mouth a face seals | 50 mm | practical limit | [SP08] |
| First resonance `f1` | — | 50-105 Hz on 38 | [S07] |
| Drone | 70 Hz | 55-80 Hz | [F06] [F01] |
| Pitch above `f1` | 2 % | average on 38 | [S07] |
| `f2/f1` | — | 2.6-3.0 | [S07] |
| Harmonicity | — | 0.72-1.0 | [S07] |
| `Z0` | — | 0.2-1 MPa s m⁻³ | [S07] |
| `Z1` | — | 5-40 MPa s m⁻³ | [S07] |
| `Q1` | — | 12-86 | [S07] |
| Max `Z` in 1-2 kHz | — | ≤ 1 (best) to ≥ 3 (worst) MPa s m⁻³ | [S07] |
| Wall-loss factor `β` | 12 (rough) | 2.4 smooth; model value | [F06] |
| Lung impedance | 2 × 10⁶ Pa s m⁻³ | "about"; model value | [F06] |
| Glottis (adducted) | 20 mm², 5 mm | "about", "perhaps"; model value | [F06] |
| Trachea | 20 mm diameter | "about" | [F06] |
| Tract resonances, high tongue | 1.5, 2.1, 2.8 kHz | measured peaks | [T06] |
| Tract peak heights | 2-10 MPa s m⁻³ | measured | [T06] |
| Tract, low tongue | ~1 MPa s m⁻³ | measured | [T06] |
| Tract model (Table I) | minima 1.5, 2.5 kHz; Q 10; 4 MPa s m⁻³ | model values | [F06] |
| Mouth pressure | 1.4 kPa | 0.8-2 kPa (±43 %) | [T06]; 1 kPa in [F06] Table I |
| Flow | 0.2 L/s | 0.1-0.3 L/s (±50 %) | [T06] |
| Inhalation | 0.2 s | typical | [T06] |
| Playing frequency | 1.03 `f1` | +3 Hz measured; total range ~6 % | [F06] [T06] |
| Lips closed | half the cycle | measured | [T06] [F06] |
| Lip opening, peak | 135 mm² high, 110 mm² low | measured | [T06] |
| Lip area harmonics | `s_n = s0 / n²` | measured | [F06] [T06] |
| Lip quality | 6 | `2π E / W`: 37 µJ held, 38 ± 28 µJ given each cycle (trombone) | [B20] |
| Toots | 2.5-3 × drone | ninth to eleventh | [F06] [W24] |
| Mouth sound pressure | 130-145 dB | comfortable playing | [W24] |

These become `constants/didgeridoo/` (one header per theme, as the hand pan's) in 16b, each a `Measured` with its
spread, and a `test_constants_didgeridoo` that checks the spreads cover the published ranges.

## How 16b is checked

Against the papers, never against a value chosen to pass:

- a cylinder of [F06] Table I (1.3 m, 40 mm, `β` = 12) and the high-tongue tract: resonances at `(2n − 1) c / 4L'`,
  the radiated spectrum of [F06] Fig. 3(b) (odd harmonics strong at low frequency, a dip at the tract's maximum);
- the PVC pipes of [SP08] Fig. 2 (1.2 m; 26, 38, 50 mm): impedance falling with the diameter;
- profiles within the ranges of [S07] for `Z0`, `Z1`, `Q1`, `f2/f1`, harmonicity;
- the lip loop: playing frequency, closed fraction, peak area, `s_n` (above);
- the formant rule: the sound's envelope minima at the tract's maxima (slope 0.93 [T06]); the formant near 1.8 kHz
  with the tongue high [T05];
- the voice: sung a fifth above, components on multiples of `f/2` [W24] Fig. 4;
- the loop's result independent of the sample rate and the block size (the studio's own rule), at 44.1, 48 and 96
  kHz.

## What is missing

Said plainly, so that nothing is invented to fill it:

- **The lips' mechanics** (mass, stiffness, damping, width) of a didjeridu player: not in the sources read; [F06]
  assumes them. Hollenberg (2000) models the lip motion and is the next paper to read. The lips are calibrated on
  what was measured of their motion, their quality on brass players' [B20]. [B20] also shows a second flow, the
  lips sweeping into the mouthpiece, and a second degree of freedom; the one-mass valve of [F06] has neither.
- **What sets the regime** a player plays in: the loop has two (above); players reach the drone by their attack,
  and nothing measured says how their lips avoid the other when the pressure rises slowly.
- **The breath**: the turbulence between the lips and in the nose takes [SS87]'s constants, found by listening to
  synthetic speech, not measured on a player; the nose's passages and resonances are not measured; the drone is as steady as the bore
  makes it (cycle-to-cycle jitter 0.008 %): nothing measured says how a player's breath wavers.
- **Real bore profiles**: never published, unknown even to the experimenters [S07]. The studio's instruments are
  profiles chosen within the measured ranges, a choice said as such; a composer chooses them within those ranges
  (above). How a player tunes the lips to another bore is not measured: the tension law is a choice.
- **The tract between the two measured tongue positions**, and **the tract during the cheek phase** of circular
  breathing (velum down, tongue sealing the mouth): not measured. The MRI and ultrasound studies (Wiggins and Storey
  2010, Zolotas and Bird 2010) are to be read before the breathing phase is modelled beyond "another tract, another
  pressure".
- **The body's limits** the instrument will enforce (the philosophy: a note the body cannot play is not played):
  how long a breath lasts (lung capacity and flow give it, the capacity needs a source; ANSUR II has none), the
  singing range of the player, how fast the tongue articulates. Each needs a source before it becomes a refusal.
- **Directivity**: [F06] Eq. (6) gives the radiation impedance, not its directions. Below `k d2 ≈ 1` (about 1.1
  kHz for a 100 mm end) the open end is nearly omnidirectional; above, a source is needed. The first version
  radiates omnidirectionally, said as such.
- **Sympathy**: the bore's resonances could join `AirSympathy` (hand pans next to a didgeridoo); its radiating area
  and modal mass are to be derived in 16c, not assumed.
