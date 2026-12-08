# Sourced constants

Every physical value of the studio (materials, dimensions, decays, rooms, HRTF) is a **sourced constant**. The
convention, as in every GRM instrument:

- **One header per theme** in `constants/` (`materials.hpp`, `rooms.hpp`, one per instrument...), with no JUCE.
- **Its sources first**: the header's opening comment lists them, each under a short key (`[MR07]`, `[EC3]`),
  with authors, title, venue, year, and a DOI or URL when there is one. Measurements and standards only: a value
  nobody published is not a constant.
- **Each value cites its key** on its line, with what the source states when it is not the value itself (a range, a
  different unit): `constexpr Measured STEEL_DENSITY{7925.0, 0.01}; // kg/m3, [EC3] 7850-8000 kg/m3`.
- **Each value carries its spread** as a `grms::Measured` (`models/measured.hpp`): one standard deviation, or half
  the published range, relative. The spread becomes the sigma of the measurement in a GRM network
  (`grms::network::measurement`). **It is never tightened to get a number**: a network that does not converge with
  the published spreads says something about the model.
- A value known only to lie between two bounds is given as both bounds, and measured with
  `grms::network::between(low, high)`.
- **Its units** on its line, SI unless the source's unit is kept on purpose.
- **A test** (`tests/test_constants_<theme>.cpp`) checks that the declared spreads cover the published data they
  come from.
- **Licences**: data shipped in builds must allow selling them (CC BY and share-alike yes; NC or "research only"
  no), see `architecture.md`, section 2.
