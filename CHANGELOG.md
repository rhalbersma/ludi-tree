# Changelog

## Unreleased

- Make `perft` `noexcept` where the transition's `actions`, `size` and `result` are.
- Take the namespace `ludi::tree`, and `ludi::tree::detail` for the internals, as each ludi library's namespace follows
  its headers' path.
- Seed the library from tabula's game layer, as rhalbersma/tabula left it: the `transition` and `game` concepts, with
  AIMA's names, `actions` and `result`, for what a state offers and where an action leads; `node`, `node_view`,
  `expand` and the history up to the root with `solution`; and `perft` and `divide`.
- Lay the headers out as the xstd libraries do: everything in namespace `ludi`, `<ludi/tree.hpp>` over an umbrella per
  folder, `concepts/`, `node/` and `algorithm/`, over a header per entity, with the shared definitions in `detail/`.
- Run CI on cpp-ci v0.22.0, rendered from `.github/cpp-ci.toml`, with `tools/ci-local.sh` for its Linux legs.
