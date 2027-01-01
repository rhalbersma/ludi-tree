# Game trees over implicit game graphs

[![Project Status: Active](https://www.repostatus.org/badges/latest/active.svg)](https://www.repostatus.org/#active)
[![License](https://img.shields.io/badge/license-Boost-blue.svg)](https://opensource.org/licenses/BSL-1.0)
[![Language](https://img.shields.io/badge/language-C++-blue.svg)](https://isocpp.org/)
[![Standard](https://img.shields.io/badge/c%2B%2B-23-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B#Standardization)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/rhalbersma/ludi-tree/badge)](https://scorecard.dev/viewer/?uri=github.com/rhalbersma/ludi-tree)

ludi-tree is a header-only library of game-tree utilities over an implicit game graph: a graph that is never stored,
only generated, one state's actions at a time. A type models a `transition` by listing the actions out of a state and
naming the state each one results in, and a `game` by adding whose turn it is, where play starts and ends, and what the
end is worth. Over those two concepts the library builds search-tree nodes, the path from the root to a node, and
`perft` and `divide`, the leaf counts that validate a move generator. The names follow Russell and Norvig's
*Artificial Intelligence: A Modern Approach*, and the generic algorithms over an implicit graph follow the spirit of
[Boost.Graph](https://www.boost.org/doc/libs/latest/libs/graph/). The library relies on the
[C++23](https://wg21.link/N4950) standard and on [xstd-misc](https://github.com/rhalbersma/xstd-misc), which is
header-only too, and every public API is in namespace `ludi::tree`.

ludi-tree is one of the ludi libraries for board games, beside [ludi-geom](https://github.com/rhalbersma/ludi-geom),
which holds board geometry.

## Headers

The headers come at three levels:

- `<ludi/tree.hpp>` includes the whole library.
- An umbrella per folder, named after it: `<ludi/tree/concepts.hpp>`, `<ludi/tree/node.hpp>` and
  `<ludi/tree/algorithm.hpp>`.
- Beneath each umbrella, in the folder of its name, a header per entity or family, such as
  `<ludi/tree/node/history.hpp>`.

| Header | Description |
| :----- | :---------- |
| `<ludi/tree/concepts.hpp>` | `transition`, the actions out of a state and the state each results in, and `game`, a transition between two agents taking turns, with their state, action and player types. |
| `<ludi/tree/node.hpp>` | `node`, a state in a search tree with the action it was reached by, its parent and its ply; `node_view`, its non-owning counterpart, which can keep its state's hash; `expand`, a node's children; `solution`, the actions from the root to a node; and `is_repetition`, whether its state occurred before on that path. |
| `<ludi/tree/algorithm.hpp>` | `perft`, the number of action sequences of a given length from a state, `divide`, the same count split by the first action, and `perft_depths`, the counts at each depth of a schedule. |
| `<ludi/tree/search.hpp>` | `principal_variation_search`, an alpha-beta search over any transition, given an evaluation, a score for the ends of play, a hash of a state and a transposition table; the scores it returns, which count the plies to a win or a loss; and `transposition`, what the table remembers of a state. `depth_first_proof_number_search`, which proves or disproves that one side can reach a goal, with a table that may forget, and `proof_number_search`, the original that keeps the whole tree. |

[CONTRIBUTING.md](CONTRIBUTING.md) builds the library itself.

## Usage

A transition names its state and action types and four members: the actions out of a state, how many there are,
whether there are none, and the state an action results in. `perft` then counts the paths of a given length:

```cpp
#include <ludi/tree.hpp>
#include <cstddef>
#include <vector>

// A counter that steps by one or by two until it reaches ten.
struct counting
{
        using state_type  = int;
        using action_type = int;

        [[nodiscard]] static constexpr auto actions(int s)
                -> std::vector<int>
        {
                return s < 10 ? std::vector<int>{1, 2} : std::vector<int>{};
        }

        [[nodiscard]] static constexpr auto size(int s)
                -> std::size_t
        {
                return actions(s).size();
        }

        [[nodiscard]] static constexpr auto empty(int s)
                -> bool
        {
                return actions(s).empty();
        }

        [[nodiscard]] static constexpr auto result(int s, int a)
                -> int
        {
                return s + a;
        }
};

static_assert(ludi::tree::transition<counting>);
static_assert(ludi::tree::perft(counting{}, 0, 3) == 8);
```

## Requirements

- A conforming [C++23](https://wg21.link/N4950) compiler
- CMake 4.2 or later when using the supplied CMake project

CI covers the toolchains in the table below, and no older ones.

## Installation

The usual approach is CMake's `FetchContent`:

```cmake
include(FetchContent)
FetchContent_Declare(
    ludi-tree
    GIT_REPOSITORY https://github.com/rhalbersma/ludi-tree.git
    GIT_TAG v0.3.1 # The newest release; main carries what has merged since.
)
FetchContent_MakeAvailable(ludi-tree)

target_link_libraries(my_target PRIVATE ludi::tree)
```

`find_package(ludi-tree 0.3.1 CONFIG REQUIRED)` and `add_subdirectory(external/ludi-tree)` provide the same `ludi::tree`
target, which brings in `xstd::misc`, from an installed xstd-misc if there is one and fetched otherwise. Tests are
built only when ludi-tree is the top-level project, so a `FetchContent` or `add_subdirectory` consumer never needs
their [Boost.Test](https://www.boost.org/doc/libs/latest/libs/test/) dependency.

## Continuous Integration

We continuously test the stable, qualification, and development branches of the
major [C++23](https://wg21.link/N4950) toolchains (compilers and standard
libraries) in both Debug and Release mode:

<!-- cpp-ci: begin of what renders from .github/cpp-ci.toml -->

| Platform | Compiler | Standard Library | Stable | Qualification | Development | Status |
| :------- | :------- | :--------------- | :----- | :------------ | :---------- | :----- |
| Linux | GCC | libstdc++ | 15 | 16 | 17-SVN | [![GCC](https://github.com/rhalbersma/ludi-tree/actions/workflows/gcc.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/gcc.yml) |
| Windows | MinGW | libstdc++ | 15 | 16 | — | [![MinGW](https://github.com/rhalbersma/ludi-tree/actions/workflows/mingw.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/mingw.yml) |
| Linux | Clang | libstdc++ | 22 (libstdc++ 15) | 23 (libstdc++ 16) | 24-SVN (libstdc++ 17-SVN) | [![Clang](https://github.com/rhalbersma/ludi-tree/actions/workflows/clang.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/clang.yml) |
| Linux | Clang | libc++ | 22 | 23 | 24-SVN | [![Clang libc++](https://github.com/rhalbersma/ludi-tree/actions/workflows/clang-libc%2B%2B.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/clang-libc%2B%2B.yml) |
| macOS | Apple Clang | libc++ | 17.0.0 (Xcode 16.4) | 21.0.0 (Xcode 26.6) | — | [![Apple Clang](https://github.com/rhalbersma/ludi-tree/actions/workflows/apple-clang.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/apple-clang.yml) |
| Windows | Clang-CL | MSVC | 19.1.5 (VS 2022) | 20.1.8 (VS 2026) | 20.1.8 (VS 2026-Preview) | [![Clang-CL](https://github.com/rhalbersma/ludi-tree/actions/workflows/clang-cl.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/clang-cl.yml) |
| Windows | MSVC | MSVC | 2022 | 2026 | 2026-Preview | [![MSVC](https://github.com/rhalbersma/ludi-tree/actions/workflows/msvc.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/msvc.yml) |

Beyond the three rungs, each of these targets builds with one toolchain release and runs the tests where the target runs:

| Target | Compiler | Standard Library | Release | Tests run under | Status |
| :----- | :------- | :--------------- | :------ | :-------------- | :----- |
| s390x | GCC | libstdc++ | 15 | `qemu-s390x` | [![s390x](https://github.com/rhalbersma/ludi-tree/actions/workflows/s390x.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/s390x.yml) |
| WebAssembly | Emscripten | libc++ | 6.0.12 | node | [![Emscripten](https://github.com/rhalbersma/ludi-tree/actions/workflows/emscripten.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/emscripten.yml) |
| Android | Clang | libc++ | NDK r30 | API 35, 36, 37, under `qemu-aarch64` | [![Android](https://github.com/rhalbersma/ludi-tree/actions/workflows/android.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/android.yml) |
| iOS | Apple Clang | libc++ | Xcode 26.3, 26.6, 27 | iOS 18, 26, 27, in the Simulator | [![iOS](https://github.com/rhalbersma/ludi-tree/actions/workflows/ios.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/ios.yml) |

<!-- cpp-ci: end of what renders from .github/cpp-ci.toml -->

[CONTRIBUTING.md](CONTRIBUTING.md#the-ci-matrix) says what each channel is, and which legs run beyond the table.

Beyond the compilers, CI holds coverage at 100%, consumes the library through `find_package`, `add_subdirectory` and
`FetchContent`, runs the sanitizers, and analyzes the code with Clang-Tidy, MSVC's `/analyze` and CodeQL:

[![Coverage](https://codecov.io/gh/rhalbersma/ludi-tree/branch/main/graph/badge.svg)](https://codecov.io/gh/rhalbersma/ludi-tree)
[![Consumption](https://github.com/rhalbersma/ludi-tree/actions/workflows/consumption.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/consumption.yml)
[![Sanitizers](https://github.com/rhalbersma/ludi-tree/actions/workflows/sanitizers.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/sanitizers.yml)
[![Clang-Tidy](https://github.com/rhalbersma/ludi-tree/actions/workflows/clang-tidy.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/clang-tidy.yml)
[![MSVC-Analyze](https://github.com/rhalbersma/ludi-tree/actions/workflows/msvc-analyze.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/msvc-analyze.yml)
[![CodeQL](https://github.com/rhalbersma/ludi-tree/actions/workflows/codeql.yml/badge.svg)](https://github.com/rhalbersma/ludi-tree/actions/workflows/codeql.yml)

## License

<pre>
         Copyright Rein Halbersma 2019-2026.
Distributed under the <a href="http://www.boost.org/users/license.html">Boost Software License, Version 1.0</a>.
   (See accompanying file LICENSE_1_0.txt or copy at
         <a href="http://www.boost.org/LICENSE_1_0.txt">http://www.boost.org/LICENSE_1_0.txt</a>)
</pre>
