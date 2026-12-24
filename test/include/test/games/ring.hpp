//          Copyright Rein Halbersma 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef TEST_GAMES_RING_HPP
#define TEST_GAMES_RING_HPP

#include <cstddef> // size_t
#include <ranges>  // iota, iota_view

// A ring of states that a player can only walk round, so that every state recurs.
namespace games::ring {

struct transition
{
        using state_type  = int;
        using action_type = int;

        int size_of_ring = 1;

        [[nodiscard]] static constexpr auto actions(int /* s */) noexcept
                -> std::ranges::iota_view<int, int>
        {
                return std::views::iota(1, 2);
        }

        [[nodiscard]] static constexpr auto size(int /* s */) noexcept
                -> std::size_t
        {
                return 1;
        }

        [[nodiscard]] static constexpr auto empty(int /* s */) noexcept
                -> bool
        {
                return false;
        }

        [[nodiscard]] constexpr auto result(int s, int step) const noexcept
                -> int
        {
                return (s + step) % size_of_ring;
        }
};

} // namespace games::ring

#endif // TEST_GAMES_RING_HPP
