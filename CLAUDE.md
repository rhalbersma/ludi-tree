# CLAUDE.md

[CONTRIBUTING.md](CONTRIBUTING.md) is the authority on what a PR must pass, and
[`.clang-format`](.clang-format) on where the code sits on the page. This file is the authority on
how the code reads, which no gate checks. Code satisfies all three; nothing here licenses a
clang-format diff.

<!-- cpp-ci: begin comments -->
## Comments

What follows is about explanatory prose in hand-written C++. A license header, an `#endif` naming
its guard, the note saying what an `#include` was needed for, and a tool directive — `NOLINT`,
`IWYU pragma`, `GCOVR_EXCL_LINE`, `clang-format off` — are none of them prose, and none of them
bound by these rules. Other file types use their own comment syntax and are not covered at all.

- **One line each.** A comment is a single `//` line. Never continue it onto a second. A note that
  will not fit is carrying something that belongs in a name, a type, or a document; put it there
  rather than wrapping it across lines.
- **120 columns, indentation included.** This is a limit on a line that *is* a comment.
  `.clang-format` sets `ColumnLimit: 0` and will not wrap for you, so this is yours to hold. Code
  lines have no such limit and routinely run past it, and a comment trailing one inherits the room
  the code took: what is measured is the comment's own line, never the statement it annotates.
- **Self-contained.** Name no file in this repository, no issue or pull request, and no other
  comment — not design.md, not "as above", not "which X already records". A reader who has only the
  lines in front of them must be able to act on it. A standard clause, a paper number or another
  fixed outside citation is not a reference of that kind: it names the authority for a constraint
  the code cannot otherwise justify, and it stays valid wherever the line ends up.
- **Prefer a name.** Rename the variable, extract the function, or tighten the type before reaching
  for prose. The best comment is the one a good name made unnecessary.
- **Declarative, and about the code as it stands.** Say what the code does, not what it used to do
  or why it changed: no "used to", "no longer", "once answered", "now that X is gone". A reader
  cannot see the version you are contrasting with. History is in the commit logs.

Shorten to the claim the code cannot make for itself. A measurement, a standard citation or a
rejected alternative earns its line when it says why this code is the way it is; the reasoning that
led there belongs in a document or in the commit that made the change.
<!-- cpp-ci: end comments -->

## Include order

Three groups, in this order, with no blank line between them: this project's own `<ludi/...>`
headers, then third-party ones such as `<boost/...>` and `<absl/...>`, then the standard library.
Alphabetical by path within each group, so `<cstddef>` precedes `<functional>`, and
`<ludi/tree/concepts/game.hpp>` precedes `<ludi/tree/concepts/transition.hpp>`.

`.clang-format` sets `SortIncludes: Never`, so nothing enforces this and nothing will reorder for
you. A file that already deviates is a file to fix, not the convention speaking.

**An umbrella header is the exception.** Where every include carries `IWYU pragma: export`, the
file publishes a surface rather than naming what it needs, and its order is the one a reader
should meet it in: a macro before what expands it, a type before the functions returning it, and
whatever grouping the comments mark. Alphabetizing that throws away the argument it was making.

A trailing `//` names what each include is for, and that comment, an `IWYU pragma` and a `NOLINT`
belong to the line rather than to the position: move the whole line or none of it. Reordering
changes which header is found first, so build and test afterwards rather than trusting that only
whitespace moved.

<!-- cpp-ci: begin trailing-return-types -->
## Trailing return types

Every function starts with `auto`. No leading return types, `main` included, which is
`auto main() -> int`. Constructors, destructors, conversion operators and deduction guides have no
return type of their own to write and are exempt.

Where the type is written it goes after the parameter list, never before it. Leaving it to
deduction is allowed, and is the better choice where the return statement states the type more
exactly than a written one would.

Where the arrow goes depends on what follows it.

**Same line**, for a declaration with no compound-statement body — `= default` and `= delete`
included — and for every lambda:

```cpp
[[nodiscard]] friend auto operator==(T const&, T const&) -> bool = default;
auto operator=(T const&) -> T& = delete;
for_each_block(n, len, [&](std::size_t pos, block_type mask) -> void { block_at(pos, ones, mask); });
```

**Indented new line**, in a function definition, where a body follows:

```cpp
[[nodiscard]] constexpr auto offset() const noexcept
        -> std::size_t
{
        return m_offset;
}
```
<!-- cpp-ci: end trailing-return-types -->

<!-- cpp-ci: begin one-order -->
## One order for a type's parts

A class's data members, its constructor's parameters and its accessors come in one order. A reader who has met one
meets the others in the same sequence, and the constructor's initializer list then follows its parameter list line
for line, in the declaration order `-Wreorder` already holds it to:

```cpp
class node
{
        State m_state;
        std::optional<Action> m_action;
        node const* m_parent = nullptr;
        // ...

public:
        constexpr node(State s, Action a, node const& parent);
        [[nodiscard]] constexpr auto state() const noexcept -> State const&;
        [[nodiscard]] constexpr auto action() const noexcept -> std::optional<Action> const&;
        [[nodiscard]] constexpr auto parent() const noexcept -> node const*;
};
```

A member that no parameter sets, as a ply counted from the parent, keeps its place among the members, and a parameter
with no member of its own, as a step cost added into a running total, comes after those that have one.
<!-- cpp-ci: end one-order -->

<!-- cpp-ci: begin language-already-says -->
## What the language already says

Do not write out what a declaration already has.

`constexpr` is not written on a **defaulted or deleted** member. The standard admits it there only
where the function would have been implicitly `constexpr` anyway, so it never carries information.

```cpp
[[nodiscard]] friend auto operator==(T const&, T const&) -> bool = default;
auto operator=(T const&) -> T& = delete;
```

`noexcept` is not written on a **defaulted** member either. Its exception specification is deduced from
what the definition calls, and a guarantee worth having is asserted in a test, which proves the deduced
answer rather than imposing one that a throwing member would turn into `std::terminate`.

```cpp
[[nodiscard]] T() = default;
static_assert(std::is_nothrow_default_constructible_v<T>);
```

The exception is a member over a dependency that throws nothing without declaring so, such as
`std::vector`'s `==` or `boost::container::static_vector`'s `swap`. There the deduced answer is wrong,
so the right one is written, and a comment names the dependency.

A **lambda** is implicitly `constexpr` when it is eligible, so that is not written either. It is also
not implicitly `noexcept`: `static_assert(!noexcept(plain(1)))` holds for a lambda with nothing
written on it. Write `noexcept` on a lambda where it is wanted, and keep it where it is already
there.
<!-- cpp-ci: end language-already-says -->

## `detail` is exposition-only

What sits in a `detail` namespace plays the part the standard gives an exposition-only name: it is specified by
the code that uses it, and no user spells it. Follow the standard's practice with it, and go no further.

- **No public header opens a `detail` namespace.** Machinery goes in a header under a `detail/` directory, and the
  public header includes it. `test/CMakeLists.txt` fails configuration on a public header that does otherwise.
- **A `detail` name may appear wherever the standard puts an exposition-only one:** as a base class, in a member's
  body, on the right-hand side of a concept, in a deduction guide, and in a constraint. `subrange` is constrained on
  *`convertible-to-non-slicing`*, `vector`'s `from_range` constructor on *`container-compatible-range`*, and
  `span`'s deduction guide returns through *`maybe-static-ext`*.
- **A default template argument is public where a user may set a later parameter,** since that spells every one
  before it: `less<Key>`, `char_traits<charT>`, `allocator<T>`, `dynamic_extent`. The standard's one exception,
  `basic_simd`'s *`native-abi<T>`*, sits on the last parameter, which users reach through the `simd<T, N>` alias.
- **A constraint becomes a public concept when users have a reason to name it.** A public concept carries
  semantics: do not promote one to keep a `detail` name out of a signature, and do not merge two to save a name.

## Namespaces and folders

Every public name is in namespace `ludi`, whatever library of the ludi family defines it, and the library's own
machinery in `ludi::detail`. The library is the folder, not the namespace: `ludi::node` is spelled the same whether a
user reached it through `<ludi/tree.hpp>` or `<ludi/tree/node/node.hpp>`.

The headers come at three levels: `<ludi/tree.hpp>` gathers the library, an umbrella per folder such as
`<ludi/tree/node.hpp>` gathers that folder, and beneath it a header per entity or family, such as
`<ludi/tree/node/history.hpp>`. An umbrella includes, with `IWYU pragma: export`, and defines nothing.

## Push implementation down, pull interface up

A definition lives at the lowest folder that every user of it can reach, and a public header is a front over
it. The folders under `include/ludi/tree/` stack in two kinds:

- **The shared `detail/` is the bottom.** It holds every definition more than one folder needs: the `transition`
  concept with its traits and aliases, and `sized_range_of`. It includes no public ludi-tree header.
- **The layers above it are fronts.** `concepts/`, `node/` and `algorithm/`, side by side: each public header
  re-exports what `detail/` defines, or builds on `detail/` and its own folder's `detail/`, and never on another layer.

Two rules make every header deletable on its own, and every folder too:

- **A public header is a leaf.** Only an umbrella includes it. The library's own headers include the definition under
  `detail/` instead, in the shared one where another folder needs it and in the folder's own where only its neighbours
  do.
- **A folder's own `detail/` is private to it.** What a second folder needs moves to the shared `detail/`.

cpp-ci's layering check, in the Audit workflow and `tools/ci-local.sh audit`, checks all of it from the `#include`
lines against [`tools/layering.toml`](tools/layering.toml), and fails on a folder that file does not classify, so a
new folder says which kind it is before it lands. A public header keeps its path when its definition moves down: users
include the front, and the front stays where it was.

## Tests: Murphy, not Machiavelli

Easy to use and hard to misuse holds in the tests too. Test a concept, and any other functionality, against the
cases users will meet and the pitfalls they will fall into, never against a construction built to break a clause.

- **Existing types only:** the standard library's, Boost's, and those of this library, its sibling ludi libraries
  and the xstd libraries. A test defines no type merely to satisfy or violate a concept.
- **Positives are real models:** the types users will pass, such as the games under `test/include/test/games/`
  for `transition` and `game`.
- **Negatives are the mistakes users will make:** a near-miss a reader would expect to qualify, such as a game's
  state, which has a player to move but no `actions`, for `transition`. A type that is plainly not one, such as `int`,
  proves nothing and is left out.
- **An unexpected clause names its pitfall.** A clause in a concept or a function's constraint that a reader would
  not expect carries a one-line comment naming the real-world mistake it guards against, and a near-miss test shows
  an existing type it turns away. Where no existing type makes that mistake, the definition alone states the clause.

A fixture that runs a component over a user-shaped argument probes no concept, and stays.

## Where tests live

Everything that checks the code lives under `test/`: the unit tests in `test/src/`, mirroring `include/`, their shared
helpers in `test/include/`, and each suite with a CMake option or a workflow of its own in a directory beside them, as
`test/consumer/` is for the consumption workflow. A new suite goes there too, never at the top level. `changes.yml`
counts a path under `test/` as built, so a suite that no compiler ladder builds is listed there as unbuilt, or each
change to it runs the full matrix.

## Checking your work

Break things here, not on CI's runners, where a push waits hours for its first result. Two scripts make that
possible, and the work relies on them rather than on whatever happens to be installed:

- [`tools/setup-toolchain.sh`](tools/setup-toolchain.sh) installs what CI builds with, through cpp-ci's own setup
  script at the commit the workflows pin: every rung of [README.md](README.md)'s matrix, clang-tidy for each of the
  three clangs, the format gate's clang-format 22, the CMake the workflows pin and the Boost CI resolves. Run it once
  per container; it is idempotent, and in a Claude Code cloud session the SessionStart hook in
  `.claude/hooks/session-start.sh` has already run it.
- [`tools/ci-local.sh`](tools/ci-local.sh) runs the CI jobs' Linux legs on that toolchain, cheapest first. cpp-ci's
  `ci_local.py` derives the shared workflows' legs from the stubs, so a leg a stub gains is a leg the script gains;
  the legs this repository defines run beside them. Run `--quick` while iterating, and every leg before a push. Push
  only what it reports green: CI is there to confirm, not to discover.

Run every job that takes more than a moment in the background: the setup script, a `ci-local.sh` run, a build, a
test suite, clang-tidy. A leg takes minutes and a full run far longer, and a conversation waiting on one in the
foreground cannot answer the question that arrives meanwhile. Start it, keep working or answering, and read its log
when it reports back.

Never build with whatever `g++` or `clang++` happen to resolve to. Ubuntu 24.04 ships GCC 13, which predates
the C++23 library this one relies on, such as `std::views::iota` over `0UZ`, and a check that quietly falls
back to a cut-down reproduction proves less than it appears to. What `ci-local.sh` cannot cover, MSVC, clang-cl,
MinGW, Apple Clang, Emscripten, Android, iOS, CodeQL and the libc++ and sanitizer legs of the two newer rungs, is CI's
alone; say so rather than claim it was checked.

A comment or formatting change is not exempt, because two gates read lines rather than syntax. `NOLINT` and
`GCOVR_EXCL_LINE` suppress the line they sit on, so a formatter that splits that line leaves the marker behind on
the wrong half, where it goes silent with nothing to say it has. Check that the code is byte-identical when a
change is meant to be comment-only, and that every marker still sits on the line it names.

<!-- cpp-ci: begin ci-queue -->
## CI queue

cpp-ci, xstd-misc, xstd-ints, xstd-bits, ludi-geom, ludi-tree, ludi-dctl and ludi-egdb share one account's runners.
A push to a pull request runs dozens of jobs, and pull requests whose CI runs side by side finish no sooner for it:
each waits longer for its first result, and every merge makes the others' runs stale. CI is therefore a queue, one
pull request long, and one steward session opens, drives and merges every pull request in it. **Workers never open a
pull request.** The queue is the pinned [CI queue](https://github.com/rhalbersma/cpp-ci/issues/142) issue in cpp-ci:
its table is the single source of truth, and its body names the steward session. Where any other text in this file or
a skill tells you to open or merge a pull request, this section governs instead.

- **A pull request is what merges or reverts as one.** Changes that touch the same files, or that are only tests or
  only documentation, go on one branch rather than one per issue.
- **Branch off `main`, and neither stack nor fan out.** The steward merges `main` into a branch when its turn comes,
  never rebasing, so its one run is against the `main` it will land on.
- **Push once per round.** Reproduce a failure and fix it locally, and enqueue again when everything passes: a push
  to an open pull request cancels the run before it, but not the jobs that already took their slots.

To enqueue a branch:

1. Get `tools/ci-local.sh` green, the full run and not `--quick`. In a repository without that script, run its own
   local tests instead.
2. Run `tools/enqueue.sh`, with `--depends` for what the entry waits on, such as `--depends "xstd-ints v0.6.0
   tagged"`. It refuses a `HEAD` the full run did not record as green, pushes the branch, which runs no CI by itself,
   and comments on the queue issue. Without the script, push the branch and comment there with the repo, branch,
   head sha, your session id, `ci-local full: green` and the dependency.
3. Wake the steward, which the script prints, with `send_message`: a comment alone wakes no session.

The steward merges `main` into the branch, opens the pull request as a draft and hands it to auto-merge, which
squash-merges it once the required checks pass; where a repository has no required checks yet, the steward merges it
by hand on green. A real failure comes back to you with the failing job, a log excerpt and a diagnosis. Fix it, get
the full local run green again, and re-enqueue.
<!-- cpp-ci: end ci-queue -->

<!-- cpp-ci: begin nodiscard -->
## `[[nodiscard]]`

Every function that returns a value carries it. Two kinds do not.

**A reference handed back for chaining.** `operator@=` and anything else returning `*this` is meant to
be used or dropped as the caller pleases.

**A by-product the caller may reasonably ignore.** These return something worth having, and calling
them for their effect alone is ordinary use:

- `operator++(int)` and `operator--(int)`, whose old value `it++;` discards by design
- `insert`, `insert_range`, `emplace`, `emplace_hint` and `erase`, whose iterator or
  `pair<iterator, bool>` is a by-product of the modification
- `emplace_back` and the `unchecked_` and `try_` doors, whose reference or `optional<reference>` most
  callers never look at
- `test_set`, whose previous bit is useful and routinely dropped

A function returning `void` needs nothing: there is no result to discard.
<!-- cpp-ci: end nodiscard -->
