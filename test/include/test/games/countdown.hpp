//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef TEST_GAMES_COUNTDOWN_HPP
#define TEST_GAMES_COUNTDOWN_HPP

#include <cstddef> // size_t
#include <vector>  // vector

namespace games::countdown {

inline constexpr auto two_wins   = 100; // in nine plies or in seven
inline constexpr auto two_losses = 101; // in eight plies, either way
inline constexpr auto root       = 102; // a win in eleven plies or in nine

// A countdown to a loss, which each side can only continue: a loss in an even number of plies, and a win in an odd one.
// Three more states lead to it by two actions, the slower win or loss first. The state an action leads to names it.
struct transition
{
        using state_type  = int;
        using action_type = int;

        [[nodiscard]] static constexpr auto actions(int s)
                -> std::vector<int>
        {
                switch (s) {
                        case two_wins:
                                return {8, 6};
                        case two_losses:
                                return {7, two_wins};
                        case root:
                                return {10, two_losses};
                        default:
                                return s == 0 ? std::vector<int>() : std::vector{s - 1};
                }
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

        [[nodiscard]] static constexpr auto result(int /* s */, int a) noexcept
                -> int
        {
                return a;
        }
};

} // namespace games::countdown

#endif // TEST_GAMES_COUNTDOWN_HPP
