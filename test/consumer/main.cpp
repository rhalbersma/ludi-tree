//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree.hpp> // node, perft, transition
#include <cstddef>       // size_t
#include <vector>        // vector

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
                return s < 10 ? 2UZ : 0UZ;
        }

        [[nodiscard]] static constexpr auto empty(int s)
                -> bool
        {
                return 10 <= s;
        }

        [[nodiscard]] static constexpr auto result(int s, int a)
                -> int
        {
                return s + a;
        }
};

auto main() -> int
{
        static_assert(ludi::tree::transition<counting>);
        constexpr auto t = counting{};
        auto const root  = ludi::tree::node<int, int>(0);
        return ludi::tree::perft(t, root.state(), 3) == 8 ? 0 : 1;
}
