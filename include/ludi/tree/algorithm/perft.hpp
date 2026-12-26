//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_ALGORITHM_PERFT_HPP
#define LUDI_TREE_ALGORITHM_PERFT_HPP

#include <ludi/tree/detail/transition.hpp>        // transition, transition_action_t, transition_state_t
#include <xstd/misc/attributes/indeterminate.hpp> // XSTD_INDETERMINATE
#include <concepts>                               // convertible_to
#include <cstddef>                                // size_t
#include <cstdint>                                // uint64_t
#include <ranges>                                 // input_range, range_reference_t
#include <utility>                                // declval, pair
#include <vector>                                 // vector

namespace ludi::tree {

// The number of action sequences of exactly a given length from a state, counted by a depth-limited tree search. It
// outgrows 32 bits within a few plies, so it takes 64 whatever the target.
template<transition T>
// NOLINTNEXTLINE(misc-no-recursion): a depth-limited tree search recurses once per ply, to a depth the caller bounds
[[nodiscard]] constexpr auto perft(T const& t, transition_state_t<T> const& s, std::size_t depth) noexcept(noexcept(t.actions(s)) and noexcept(t.size(s)) and noexcept(t.result(s, std::declval<transition_action_t<T> const&>())))
        -> std::uint64_t
{
        if (depth == 0) {
                return 1;
        }
        if (depth == 1) {
                return t.size(s);
        }
        // Named: MSVC's constant evaluation destroys a range-for's prvalue range twice when recursing.
        // Unwritten where the transition leaves it so: C++26 would have a list that holds its actions in place cleared first.
        [[XSTD_INDETERMINATE]] auto const actions = t.actions(s);
        auto leaves                               = std::uint64_t{0};
        for (auto const& a : actions) {
                leaves += perft(t, t.result(s, a), depth - 1);
        }
        return leaves;
}

// Each action in a state, in the order the transition lists them, with the perft one shorter from where it leads.
template<transition T>
[[nodiscard]] constexpr auto divide(T const& t, transition_state_t<T> const& s, std::size_t depth)
        -> std::vector<std::pair<transition_action_t<T>, std::uint64_t>>
{
        auto subtotals = std::vector<std::pair<transition_action_t<T>, std::uint64_t>>();
        if (depth == 0) {
                return subtotals;
        }
        for (auto const& a : t.actions(s)) {
                subtotals.emplace_back(a, perft(t, t.result(s, a), depth - 1));
        }
        return subtotals;
}

// The perft of a state at each depth of a schedule, such as std::views::iota(1, 8), in the schedule's order.
template<transition T, std::ranges::input_range Depths>
        requires std::convertible_to<std::ranges::range_reference_t<Depths>, std::size_t>
[[nodiscard]] constexpr auto perft_depths(T const& t, transition_state_t<T> const& s, Depths&& depths) // NOLINT(cppcoreguidelines-missing-std-forward): only iterated
        -> std::vector<std::uint64_t>
{
        auto leaves = std::vector<std::uint64_t>();
        for (auto const depth : depths) {
                leaves.push_back(perft(t, s, static_cast<std::size_t>(depth)));
        }
        return leaves;
}

} // namespace ludi::tree

#endif // LUDI_TREE_ALGORITHM_PERFT_HPP
