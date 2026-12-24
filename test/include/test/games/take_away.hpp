//          Copyright Rein Halbersma 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef TEST_GAMES_TAKE_AWAY_HPP
#define TEST_GAMES_TAKE_AWAY_HPP

#include <algorithm> // min
#include <cstddef>   // size_t
#include <cstdint>   // uint64_t
#include <ranges>    // iota, iota_view

namespace games::take_away {

// Take one, two or three from a heap: the state is the heap, and an action the number taken.
struct transition
{
        using state_type  = int;
        using action_type = int;

        static constexpr auto max_taken = 3;

        [[nodiscard]] static constexpr auto actions(int heap) noexcept
                -> std::ranges::iota_view<int, int>
        {
                return std::views::iota(1, std::min(heap, max_taken) + 1);
        }

        [[nodiscard]] static constexpr auto size(int heap) noexcept
                -> std::size_t
        {
                return static_cast<std::size_t>(std::min(heap, max_taken));
        }

        [[nodiscard]] static constexpr auto empty(int heap) noexcept
                -> bool
        {
                return heap == 0;
        }

        [[nodiscard]] static constexpr auto result(int heap, int taken) noexcept
                -> int
        {
                return heap - taken;
        }
};

// The heap is its own hash.
struct hash
{
        [[nodiscard]] constexpr auto operator()(int heap) const noexcept
                -> std::uint64_t
        {
                return static_cast<std::uint64_t>(heap);
        }
};

} // namespace games::take_away

#endif // TEST_GAMES_TAKE_AWAY_HPP
