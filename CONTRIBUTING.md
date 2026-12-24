# Contributing to ludi-tree

## Workflow

When adding or changing a public utility:

1. Add or update the relevant header under `include/ludi/tree/`, in namespace `ludi`, and in its folder's umbrella.
2. Add or update the test source that mirrors it under `test/src/`: `include/ludi/tree/node/history.hpp` is answered by
   `test/src/tree/node/history.cpp`. CMake creates one test executable per `.cpp` file, and fails to configure when a
   public header has no mirrored source.
3. Build and test locally (see below).
4. Update the header table and the example in [README.md](README.md) when the public API changes. Each ```` ```cpp ````
   block there is compiled as a test, so an example includes what it uses and declares what it names.

## What a PR must satisfy before it can merge

This repository enforces its quality bar through CI rather than through review discretion. A PR is mergeable once
every required check below is green; none of these are aspirational:

- **Every compiler/platform leg passes.** See the table in [README.md](README.md#continuous-integration) for the
  current matrix. Every leg is required, including every `Development` leg and the `libc++` leg. On a pull request
  each ladder builds only its floor and ceiling rungs, in Debug, while the single-purpose legs beside it run as they
  are; the weekly canary builds every rung and build type on `main`.
- **`clang-tidy` is clean.** The [Clang-Tidy workflow](.github/workflows/clang-tidy.yml) runs the checks in
  [`.clang-tidy`](.clang-tidy) with `WarningsAsErrors: '*'`, so any finding fails the job outright.
- **Line and branch coverage stay at 100%.** The [Coverage workflow](.github/workflows/coverage.yml) holds both with
  gcovr, and [`codecov.yml`](.github/codecov.yml) reports them. Excluded from this bar: `assert(...)` contract checks,
  compiler-synthesized `= default;` members, and the exception-unwinding and unreachable branches gcov attaches to
  calls.
- **No sanitizer failures.** The [Sanitizers workflow](.github/workflows/sanitizers.yml) must stay green.
- **The public headers stay self-sufficient.** Each header is compiled as its own translation unit (see
  `test/CMakeLists.txt`); don't rely on include order from another header.
- **The headers stay layered.** The [Audit workflow](.github/workflows/audit.yml) checks the `#include` lines against
  [`tools/layering.toml`](tools/layering.toml): the shared `detail/` includes no public header, and every public header
  is a leaf that only umbrellas include. It also checks that the workflow stubs render from
  [`.github/cpp-ci.toml`](.github/cpp-ci.toml) and that each include's comment names what it is used for.
- **The README's example compiles.** `test/CMakeLists.txt` writes each ```` ```cpp ```` block of
  [README.md](README.md) to a translation unit of its own, `readme.example<n>`, built with the tests' warnings.
- **The documentation site builds.** The [Pages workflow](.github/workflows/pages.yml) runs `mkdocs build --strict`
  over the README and `doc/`, which fails on a link to a page or an anchor that does not exist.
- **`clang-format` is clean.** The [Clang-Format workflow](.github/workflows/clang-format.yml) runs
  `clang-format --dry-run --Werror` against [`.clang-format`](.clang-format).
- **Workflow files pass `actionlint`.**
- **The documented consumption methods work.** The [Consumption workflow](.github/workflows/consumption.yml) builds a
  consumer using `find_package`, `add_subdirectory`, and `FetchContent`.
- **CodeQL analysis is clean.** The [CodeQL workflow](.github/workflows/codeql.yml) runs the C/C++
  `security-extended` query suite.

Match the surrounding code's style by eye where `.clang-format` doesn't have an opinion, including the Boost Software
License header comment at the top of every source and workflow file. [CLAUDE.md](CLAUDE.md) says how the code reads.

## The CI matrix

The matrix follows the channel model used by [apt.llvm.org](https://apt.llvm.org/): **stable** is the established
release, **qualification** the newest release still being qualified, and **development** the current development
branch. These are tested across the three main compiler families, the three main standard libraries and the three main
desktop platforms, with MinGW, Apple Clang and Clang-CL filling out the remaining combinations. The
[README](README.md#continuous-integration) records the versions currently assigned to each channel.

Beyond the table, the GCC workflow adds an i686 leg, with a 32-bit `size_t`, and a release against libstdc++ with
`_GLIBCXX_ASSERTIONS`; the Clang workflow with libc++ adds a release in libc++'s fast hardening mode; and the MSVC
workflow adds an x86 leg.

The workflows are stubs that call [cpp-ci](https://github.com/rhalbersma/cpp-ci)'s shared workflows at one pinned
commit, and they render from [`.github/cpp-ci.toml`](.github/cpp-ci.toml), as `tools/cpp-ci.sh`,
`tools/setup-toolchain.sh` and `tools/ci-local.sh` do. Edit the manifest, never a stub, and render:

```sh
python3 -I "$(tools/cpp-ci.sh)/.github/actions/audit/stubs.py" --write
```

## Test suite requirements

The library itself needs only xstd-misc, which CMake fetches where it is not installed. Its test suite needs more, none
of it needed to *use* ludi-tree:

| Tool | Needed for | Notes |
| :--- | :--------- | :---- |
| A conforming C++23 compiler | everything | Same requirement as the library; see the table in [README.md](README.md) for the versions under CI |
| [CMake](https://cmake.org/) 3.28+ | configuring and building | `cmake_minimum_required` in [`CMakeLists.txt`](CMakeLists.txt); CTest ships with it |
| [Boost.Test](https://www.boost.org/doc/libs/latest/libs/test/) | the unit tests under `test/src/` | The `test` feature of [`vcpkg.json`](vcpkg.json); the `*-vcpkg` presets pick it up from a `VCPKG_ROOT`-configured vcpkg, or `setup-toolchain.sh` builds it into `/usr/local` |
| [gcovr](https://gcovr.com/) | reproducing the coverage gate | `setup-toolchain.sh` installs the coverage job's version |
| `clang-tidy` and `run-clang-tidy` | reproducing the clang-tidy gate | `setup-toolchain.sh` installs one per clang rung |
| [MkDocs Material](https://squidfunk.github.io/mkdocs-material/) | building the documentation site | Hash-pinned in [`tools/mkdocs-requirements.txt`](tools/mkdocs-requirements.txt) |

## Getting a toolchain

Ubuntu 24.04 ships GCC 13, clang 18 and Boost 1.83, and none of them is what CI builds with.
[`tools/setup-toolchain.sh`](tools/setup-toolchain.sh) brings a container as close to the GitHub Actions ladders as an
Ubuntu box gets: every rung of [README.md](README.md)'s matrix, with clang-tidy for each clang, libc++, GCC's 32-bit
multilib, gcovr, actionlint and Boost.Test. It runs cpp-ci's own `tools/setup-toolchain.sh`, from a checkout at the
commit the workflows pin that [`tools/cpp-ci.sh`](tools/cpp-ci.sh) fetches once into `~/.cache/cpp-ci`. It is
idempotent. In a [Claude Code cloud](https://code.claude.com/docs/en/claude-code-on-the-web) session, the repository's
SessionStart hook, [`.claude/hooks/session-start.sh`](.claude/hooks/session-start.sh), runs it before the session
starts.

```sh
tools/setup-toolchain.sh
```

## Building and testing locally

Name the compiler: on Ubuntu 24.04 the default `c++` is GCC 13.

```sh
cmake -S . -B build -DCMAKE_CXX_COMPILER=g++-15
cmake --build build --parallel
ctest --test-dir build --output-on-failure --parallel
```

The repository also provides CMake presets. They name no compiler, so `CXX` picks it on the first configure:

```sh
CXX=g++-15 cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

Before a push, [`tools/ci-local.sh`](tools/ci-local.sh) runs the GitHub Actions jobs' Linux legs on what
`setup-toolchain.sh` installs, through cpp-ci's `tools/ci_local.py`, which reads them from this repository's workflow
stubs. Legs run cheapest first, and the run stops at the first failure; `--keep-going` runs them all regardless. Each
leg logs to `build/ci-local/<leg>.log`, and the run ends in one line per leg.

```sh
tools/ci-local.sh --quick   # before a commit
tools/ci-local.sh           # before a push or a pull request
tools/ci-local.sh --list    # every leg, in the order a full run takes them
```

MSVC, clang-cl, MinGW, Apple Clang, Emscripten, Android and iOS have no Linux equivalent, and CodeQL is CI's alone.

### Building the documentation

[`mkdocs.yml`](mkdocs.yml) serves the README as the site's index and the pages under `doc/` beside it, and
[`tools/mkdocs_hooks.py`](tools/mkdocs_hooks.py) points each relative link, written for GitHub, at the page the site
serves for it, or at its file on GitHub. To preview the site as it is edited:

```sh
python3 -m venv build/mkdocs && build/mkdocs/bin/pip install --require-hashes -r tools/mkdocs-requirements.txt
build/mkdocs/bin/mkdocs serve --strict
```

## License

By contributing, you agree that your contributions will be licensed under the
[Boost Software License, Version 1.0](LICENSE_1_0.txt), the same license that covers the rest of this repository.
