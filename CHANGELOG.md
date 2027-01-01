# Changelog

## 0.4.0 (2027-01-01)

- Add `depth_first_proof_number_search` and `proof_number_search`, which prove or disprove that one side can reach a goal
  from a state. A proof never rests on a repetition; a disproof that does is marked provisional, until the circle it goes
  round closes at the state itself. The effort of settling several children is the greatest of theirs, or by choice their
  sum, which transpositions blow up.
- Run CI on cpp-ci v0.29.0.

## 0.3.1 (2026-12-27)

The library is as in 0.3.0.

- Run CI on cpp-ci v0.27.1, which leaves out the tests whose inputs are what they were when they last passed.

## 0.3.0 (2026-12-26)

- Declare the lists of actions in `perft` and `principal_variation_search` with xstd-misc's `[[XSTD_INDETERMINATE]]`, so
  that GCC does not write over a list's unused storage in C++26. The library depends on xstd-misc for it.
- Count perfts in `std::uint64_t` rather than `std::size_t`, which they outgrow on a 32-bit target.
- **Breaking:** require CMake 4.2, in place of 3.28.
- Depend on xstd-misc 0.5.1, and run CI on cpp-ci v0.26.0.

## 0.2.0 (2026-12-24)

- Let a `node_view` keep its state's hash, computed on first use: from its parent's by what the action changed where the
  hash can tell, as Zobrist hashing can, and whole otherwise. `principal_variation_search` takes the hash as an argument
  and looks its table up by it, so a `transposition_table` finds and inserts by a 64-bit hash instead of by a state.
- Add `is_repetition`, whether a node's state occurred before on the way from the root, by those hashes.
- Add `<ludi/tree/search.hpp>`, dctl's search without the draughts: `principal_variation_search`, scores that count the
  plies to a win or a loss, and `transposition`. Its lines run from the root on, where dctl's ran backwards.
- Add `perft_depths`, the perfts at each depth of a schedule, for a test to compare with the known counts.
- Make `perft` `noexcept` where the transition's `actions`, `size` and `result` are.
- Take the namespace `ludi::tree`, and `ludi::tree::detail` for the internals, as each ludi library's namespace follows
  its headers' path.
- Run CI on cpp-ci v0.25.0.

## 0.1.1 (2026-12-21)

- Describe the CI queue in CLAUDE.md. The library is as in 0.1.0.

## 0.1.0 (2026-12-18)

- Seed the library from tabula's game layer, as rhalbersma/tabula left it: the `transition` and `game` concepts, with
  AIMA's names, `actions` and `result`, for what a state offers and where an action leads; `node`, `node_view`,
  `expand` and the history up to the root with `solution`; and `perft` and `divide`.
- Lay the headers out as the xstd libraries do: everything in namespace `ludi`, `<ludi/tree.hpp>` over an umbrella per
  folder, `concepts/`, `node/` and `algorithm/`, over a header per entity, with the shared definitions in `detail/`.
- Run CI on cpp-ci v0.22.0, rendered from `.github/cpp-ci.toml`, with `tools/ci-local.sh` for its Linux legs.
