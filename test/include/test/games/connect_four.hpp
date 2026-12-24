//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef TEST_GAMES_CONNECT_FOUR_HPP
#define TEST_GAMES_CONNECT_FOUR_HPP

#include <ludi/tree/concepts/game.hpp>       // game
#include <ludi/tree/concepts/transition.hpp> // transition
#include <algorithm>                         // all_of, count_if
#include <array>                             // array
#include <compare>                           // strong_ordering
#include <cstddef>                           // size_t
#include <cstdint>                           // uint8_t, uint64_t
#include <ranges>                            // iota
#include <utility>                           // to_underlying
#include <vector>                            // vector

namespace games::connect_four {

// The side that dropped a disc, or none on an empty place.
enum class player : std::uint8_t
{
        none,
        first,
        second,
};

[[nodiscard]] constexpr auto opponent(player p) noexcept
        -> player
{
        return p == player::first ? player::second : player::first;
}

inline constexpr auto files  = 7;
inline constexpr auto ranks  = 6;
inline constexpr auto in_row = 4;

// The discs by file and rank, each file's height, the side to move, and whether play ended in a line.
struct state
{
        std::array<std::array<player, ranks>, files> discs{};
        std::array<int, files> heights{};
        player side       = player::first;
        bool line_of_four = false;

        [[nodiscard]] friend auto operator==(state const&, state const&) -> bool                  = default;
        [[nodiscard]] friend auto operator<=>(state const&, state const&) -> std::strong_ordering = default;

        [[nodiscard]] constexpr auto to_move() const noexcept
                -> player
        {
                return side;
        }

        // The disc on a square, or none off the board.
        [[nodiscard]] constexpr auto at(int file, int rank) const noexcept
                -> player
        {
                if (file < 0 or files <= file or rank < 0 or ranks <= rank) {
                        return player::none;
                }
                return discs[static_cast<std::size_t>(file)][static_cast<std::size_t>(rank)];
        }
};

// Whether the disc on a square completes a line of four of its side's discs, counted both ways along each axis.
[[nodiscard]] constexpr auto completes_line(state const& s, int file, int rank)
        -> bool
{
        auto const owner = s.at(file, rank);
        for (auto const [df, dr] : std::array<std::array<int, 2>, 4>{{{1, 0}, {0, 1}, {1, 1}, {1, -1}}}) {
                auto length = 1;
                for (auto const sign : {+1, -1}) {
                        for (auto f = file + (sign * df), r = rank + (sign * dr); s.at(f, r) == owner; f += sign * df, r += sign * dr) {
                                ++length;
                        }
                }
                if (length >= in_row) {
                        return true;
                }
        }
        return false;
}

// The rules: drop a disc on a file that is not full, and none once a line of four ends play.
struct transition
{
        using state_type  = state;
        using action_type = int;

        // The files that take a disc, from a to g.
        [[nodiscard]] constexpr auto actions(state const& s) const
                -> std::vector<int>
        {
                auto files_open = std::vector<int>();
                if (s.line_of_four) {
                        return files_open;
                }
                for (auto const file : std::views::iota(0, files)) {
                        if (s.heights[static_cast<std::size_t>(file)] < ranks) {
                                files_open.push_back(file);
                        }
                }
                return files_open;
        }

        [[nodiscard]] constexpr auto size(state const& s) const
                -> std::size_t
        {
                return s.line_of_four ? 0UZ : static_cast<std::size_t>(std::ranges::count_if(s.heights, [](int h) -> bool { return h < ranks; }));
        }

        [[nodiscard]] constexpr auto empty(state const& s) const
                -> bool
        {
                return s.line_of_four or std::ranges::all_of(s.heights, [](int h) -> bool { return h == ranks; });
        }

        [[nodiscard]] constexpr auto result(state s, int file) const
                -> state
        {
                auto const rank                                                         = s.heights[static_cast<std::size_t>(file)]++;
                s.discs[static_cast<std::size_t>(file)][static_cast<std::size_t>(rank)] = s.side;
                s.line_of_four                                                          = completes_line(s, file, rank);
                s.side                                                                  = opponent(s.side);
                return s;
        }
};

static_assert(ludi::tree::transition<transition>);

// A random key for every disc on every square and one for the side to move, xored.
struct zobrist
{
        [[nodiscard]] constexpr auto operator()(state const& s) const noexcept
                -> std::uint64_t
        {
                auto hash = side_key(s.side);
                for (auto const file : std::views::iota(0, files)) {
                        for (auto const rank : std::views::iota(0, s.heights[static_cast<std::size_t>(file)])) {
                                hash ^= disc_key(file, rank, s.at(file, rank));
                        }
                }
                return hash;
        }

        // The disc that is dropped, and the turn that passes.
        [[nodiscard]] constexpr auto operator()(state const& s, int file) const noexcept
                -> std::uint64_t
        {
                return disc_key(file, s.heights[static_cast<std::size_t>(file)], s.side) ^ side_key(player::first) ^ side_key(player::second);
        }

private:
        // https://prng.di.unimi.it/splitmix64.c
        [[nodiscard]] static constexpr auto key(int index) noexcept
                -> std::uint64_t
        {
                auto z = static_cast<std::uint64_t>(index + 1) * 0x9e37'79b9'7f4a'7c15;
                z      = (z ^ (z >> 30U)) * 0xbf58'476d'1ce4'e5b9;
                z      = (z ^ (z >> 27U)) * 0x94d0'49bb'1331'11eb;
                return z ^ (z >> 31U);
        }

        [[nodiscard]] static constexpr auto side_key(player p) noexcept
                -> std::uint64_t
        {
                return key(std::to_underlying(p));
        }

        [[nodiscard]] static constexpr auto disc_key(int file, int rank, player p) noexcept
                -> std::uint64_t
        {
                return key((((((file + 1) * ranks) + rank) * 3) + std::to_underlying(p)));
        }
};

// The same hash of a state, computed whole each time.
struct whole_zobrist
{
        [[nodiscard]] constexpr auto operator()(state const& s) const noexcept
                -> std::uint64_t
        {
                return zobrist()(s);
        }
};

// Connect Four: play starts on an empty board and ends in a line of four, which wins, or a full board, which draws.
struct game
{
        [[nodiscard]] constexpr auto transition() const noexcept
                -> connect_four::transition
        {
                return {};
        }

        [[nodiscard]] constexpr auto initial() const noexcept
                -> state
        {
                return {};
        }

        [[nodiscard]] constexpr auto is_terminal(state const& s) const
                -> bool
        {
                return connect_four::transition{}.empty(s);
        }

        // A line of four wins for the side that dropped its last disc, the one not to move; a full board is a draw.
        [[nodiscard]] constexpr auto utility(state const& s, player p) const noexcept
                -> int
        {
                if (not s.line_of_four) {
                        return 0;
                }
                return p == s.side ? -1 : +1;
        }
};

static_assert(ludi::tree::game<game>);

} // namespace games::connect_four

#endif // TEST_GAMES_CONNECT_FOUR_HPP
