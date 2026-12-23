//          Copyright Rein Halbersma 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef TEST_GAMES_NEEDLE_HPP
#define TEST_GAMES_NEEDLE_HPP

#include <cstddef> // size_t
#include <ranges>  // iota, iota_view

namespace games::needle {

// One choice among more actions than a transposition has indices for, of which only one that lies beyond them wins.
struct transition
{
        using state_type  = int;
        using action_type = int;

        static constexpr auto start       = 0;
        static constexpr auto won         = 1;
        static constexpr auto drawn       = 2;
        static constexpr auto num_actions = 200;
        static constexpr auto winner      = 150;

        [[nodiscard]] static constexpr auto actions(int s) noexcept
                -> std::ranges::iota_view<int, int>
        {
                return std::views::iota(0, s == start ? num_actions : 0);
        }

        [[nodiscard]] static constexpr auto size(int s) noexcept
                -> std::size_t
        {
                return actions(s).size();
        }

        [[nodiscard]] static constexpr auto empty(int s) noexcept
                -> bool
        {
                return actions(s).empty();
        }

        [[nodiscard]] static constexpr auto result(int /* s */, int action) noexcept
                -> int
        {
                return action == winner ? won : drawn;
        }
};

} // namespace games::needle

#endif // TEST_GAMES_NEEDLE_HPP
