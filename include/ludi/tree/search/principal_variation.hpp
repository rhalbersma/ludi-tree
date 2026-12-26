//          Copyright Rein Halbersma 2010-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_SEARCH_PRINCIPAL_VARIATION_HPP
#define LUDI_TREE_SEARCH_PRINCIPAL_VARIATION_HPP

#include <ludi/tree/detail/transition.hpp>        // transition, transition_action_t, transition_state_t
#include <ludi/tree/detail/node.hpp>              // node_view, state_hash
#include <ludi/tree/detail/score.hpp>             // infinity, loss_value, squeeze, stretch, win_value
#include <ludi/tree/detail/transposition.hpp>     // bound_of, transposition, transposition_table
#include <xstd/misc/attributes/indeterminate.hpp> // XSTD_INDETERMINATE
#include <algorithm>                              // max
#include <concepts>                               // convertible_to
#include <cstddef>                                // ptrdiff_t, size_t
#include <optional>                               // nullopt, optional
#include <ranges>                                 // begin, random_access_range, size
#include <type_traits>                            // invoke_result_t
#include <utility>                                // declval, move
#include <vector>                                 // vector

namespace ludi::tree {

// What a search returns: the root's score, the actions it expects from both sides, and the number of states visited.
template<class Action>
struct principal_variation
{
        int value = 0;
        std::vector<Action> actions;
        std::size_t nodes = 0;
};

// Principal variation search: alpha-beta that searches the first action with the full window and every other one with an
// empty window, which only a better action fails. The transposition table orders the actions and cuts off states that
// were searched before; where it knows no best action, a shallower search of the same state finds one first.
// https://www.chessprogramming.org/Principal_Variation_Search
//
// Terminal scores a node where play ends, by std::nullopt for any other; it sees the node's history, for repetitions, and
// has to score every state without actions. Evaluate scores a state at the horizon, by neither a loss nor a win.
// Hash names a state to the table and to is_repetition: two states of one hash are one state to the search.
template<transition T, class Evaluate, class Terminal, state_hash<transition_state_t<T>> Hash, transposition_table Table>
        requires std::ranges::random_access_range<decltype(std::declval<T const&>().actions(std::declval<transition_state_t<T> const&>()))> and
                 std::convertible_to<std::invoke_result_t<Evaluate const&, transition_state_t<T> const&>, int> and
                 std::convertible_to<std::invoke_result_t<Terminal const&, node_view<transition_state_t<T>, transition_action_t<T>, Hash> const&>, std::optional<int>>
class principal_variation_search
{
public:
        using state_type  = transition_state_t<T>;
        using action_type = transition_action_t<T>;
        using node_type   = node_view<state_type, action_type, Hash>;

private:
        T m_transition;
        Evaluate m_evaluate;
        Terminal m_terminal;
        Table m_table;
        std::vector<std::vector<std::size_t>> m_lines; // by ply, the best line found from the node now searched there
        std::size_t m_nodes = 0;

public:
        [[nodiscard]] constexpr principal_variation_search(T t, Evaluate e, Terminal terminal, Hash /* hash */, Table table)
                : m_transition(std::move(t))
                , m_evaluate(std::move(e))
                , m_terminal(std::move(terminal))
                , m_table(std::move(table))
        {}

        // What the searches so far remember, which makes a deeper search of the same state faster.
        [[nodiscard]] constexpr auto table() const noexcept
                -> Table const&
        {
                return m_table;
        }

        [[nodiscard]] constexpr auto operator()(state_type const& s, int depth)
                -> principal_variation<action_type>
        {
                m_lines.resize(std::max(m_lines.size(), static_cast<std::size_t>(std::max(depth, 0)) + 1));
                m_nodes          = 0;
                auto const value = search(node_type(&s), -infinity(), infinity(), depth);
                return {value, line_from(s), m_nodes};
        }

private:
        [[nodiscard]] constexpr auto line_from(state_type s) const
                -> std::vector<action_type>
        {
                auto line = std::vector<action_type>();
                line.reserve(m_lines.front().size());
                for (auto const i : m_lines.front()) {
                        auto const actions = m_transition.actions(s);
                        line.push_back(std::ranges::begin(actions)[static_cast<std::ptrdiff_t>(i)]);
                        s = m_transition.result(s, line.back());
                }
                return line;
        }

        [[nodiscard]] constexpr auto find(node_type const& n) const
                -> std::optional<transposition>
        {
                transposition const* const entry = m_table.find(n.hash());
                return entry != nullptr ? std::optional<transposition>(*entry) : std::nullopt;
        }

        // The action to search first, by its index: the one the table knows, or else the best of a shallower search.
        // NOLINTNEXTLINE(misc-no-recursion): internal iterative deepening searches the same node to a smaller depth
        [[nodiscard]] constexpr auto first_index(node_type const& n, std::optional<transposition> entry, int alpha, int beta, int depth)
                -> std::size_t
        {
                if (not entry or not entry->index()) {
                        if (auto const shallower = beta - alpha > 1 ? depth - 2 : depth / 2; shallower > 0) {
                                static_cast<void>(search(n, alpha, beta, shallower));
                                m_lines[n.ply()].clear();
                                entry = find(n);
                        }
                }
                return entry ? entry->index().value_or(0) : 0;
        }

        // NOLINTNEXTLINE(misc-no-recursion): a depth-limited tree search recurses once per ply, to a depth the caller bounds
        [[nodiscard]] constexpr auto search(node_type const& n, int alpha, int beta, int depth)
                -> int
        {
                ++m_nodes;
                auto& line = m_lines[n.ply()];
                line.clear();

                // No score lies above the window, or none below it.
                if (alpha == win_value(0)) {
                        return alpha;
                }
                if (beta == loss_value(0)) {
                        return beta;
                }
                if (std::optional<int> const value = m_terminal(n); value) {
                        return *value;
                }
                if (depth <= 0) {
                        return m_evaluate(n.state());
                }
                auto const entry = find(n);
                if (entry and entry->to_depth(depth).is_cutoff(alpha, beta)) {
                        return entry->value();
                }

                auto const first = first_index(n, entry, alpha, beta, depth);
                // Unwritten where the transition leaves it so, as in perft.
                [[XSTD_INDETERMINATE]] auto const actions = m_transition.actions(n.state());
                auto const num_actions                    = static_cast<std::size_t>(std::ranges::size(actions));
                auto const original_alpha                 = alpha;
                auto best_value                           = -infinity();
                auto best_index                           = first;
                for (auto i = 0UZ; i < num_actions and best_value < beta; ++i) {
                        // The first action trades places with the one the transition lists first.
                        auto const index         = i == 0 ? first : (i == first ? 0 : i);
                        action_type const action = std::ranges::begin(actions)[static_cast<std::ptrdiff_t>(index)];
                        state_type const state   = m_transition.result(n.state(), action);
                        auto const child         = node_type(&state, &action, &n);
                        auto const value_within  = [&](int a, int b) -> int { // NOLINT(misc-no-recursion): the recursion above
                                return -squeeze(search(child, -stretch(b), -stretch(a), depth - 1));
                        };
                        auto value = value_within(alpha, i == 0 ? beta : alpha + 1);
                        if (i != 0 and alpha < value and value < beta) {
                                value = value_within(alpha, beta);
                        }
                        if (value > best_value) {
                                best_value = value;
                                best_index = index;
                        }
                        if (value > alpha) {
                                alpha                    = value;
                                auto const& continuation = m_lines[n.ply() + 1];
                                line.assign(1, index);
                                line.insert(line.end(), continuation.begin(), continuation.end());
                        }
                }
                m_table.insert(n.hash(), transposition(best_value, bound_of(best_value, original_alpha, beta), depth, best_index));
                return best_value;
        }
};

template<class T, class Evaluate, class Terminal, class Hash, class Table>
principal_variation_search(T, Evaluate, Terminal, Hash, Table) -> principal_variation_search<T, Evaluate, Terminal, Hash, Table>;

} // namespace ludi::tree

#endif // LUDI_TREE_SEARCH_PRINCIPAL_VARIATION_HPP
