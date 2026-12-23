//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_DETAIL_NODE_HPP
#define LUDI_TREE_DETAIL_NODE_HPP

#include <ludi/tree/detail/transition.hpp> // transition, transition_action_t, transition_state_t
#include <concepts>                        // regular
#include <cstddef>                         // size_t
#include <optional>                        // optional
#include <utility>                         // move
#include <vector>                          // vector

namespace ludi::tree {

// A state in a search tree, with the action it was reached by, its parent and its ply from the root.
template<std::regular State, std::regular Action>
class node
{
        State m_state;
        std::optional<Action> m_action;
        node const* m_parent = nullptr;
        std::size_t m_ply    = 0;

public:
        using state_type  = State;
        using action_type = Action;

        [[nodiscard]] node() = default;

        // The root, reached by no action.
        [[nodiscard]] constexpr explicit node(State s)
                : m_state(std::move(s))
        {}

        // A child of a parent that outlives it, reached by an action.
        [[nodiscard]] constexpr node(State s, Action a, node const* parent)
                : m_state(std::move(s))
                , m_action(std::move(a))
                , m_parent(parent)
                , m_ply(parent->m_ply + 1)
        {}

        [[nodiscard]] friend auto operator==(node const&, node const&) -> bool = default;

        [[nodiscard]] constexpr auto state() const noexcept
                -> State const&
        {
                return m_state;
        }

        [[nodiscard]] constexpr auto action() const noexcept
                -> std::optional<Action> const&
        {
                return m_action;
        }

        [[nodiscard]] constexpr auto parent() const noexcept
                -> node const*
        {
                return m_parent;
        }

        [[nodiscard]] constexpr auto ply() const noexcept
                -> std::size_t
        {
                return m_ply;
        }
};

// A state in a depth-first search, borrowed with the action it was reached by from the frames that outlive it.
template<std::regular State, std::regular Action>
class node_view
{
        State const* m_state      = nullptr;
        Action const* m_action    = nullptr;
        node_view const* m_parent = nullptr;
        std::size_t m_ply         = 0;

public:
        using state_type  = State;
        using action_type = Action;

        [[nodiscard]] node_view() = default;

        // The root, reached by no action.
        [[nodiscard]] constexpr explicit node_view(State const* s) noexcept
                : m_state(s)
        {}

        // A child of a parent whose frame holds this one's state and action.
        [[nodiscard]] constexpr node_view(State const* s, Action const* a, node_view const* parent) noexcept
                : m_state(s)
                , m_action(a)
                , m_parent(parent)
                , m_ply(parent->m_ply + 1)
        {}

        [[nodiscard]] friend auto operator==(node_view const&, node_view const&) -> bool = default;

        [[nodiscard]] constexpr auto state() const noexcept
                -> State const&
        {
                return *m_state;
        }

        [[nodiscard]] constexpr auto action() const noexcept
                -> Action const*
        {
                return m_action;
        }

        [[nodiscard]] constexpr auto parent() const noexcept
                -> node_view const*
        {
                return m_parent;
        }

        [[nodiscard]] constexpr auto ply() const noexcept
                -> std::size_t
        {
                return m_ply;
        }
};

// The children of a node, one per action the transition lists in its state.
template<transition T>
[[nodiscard]] constexpr auto expand(T const& t, node<transition_state_t<T>, transition_action_t<T>> const& n)
        -> std::vector<node<transition_state_t<T>, transition_action_t<T>>>
{
        auto children = std::vector<node<transition_state_t<T>, transition_action_t<T>>>();
        children.reserve(t.size(n.state()));
        for (auto const& a : t.actions(n.state())) {
                children.emplace_back(t.result(n.state(), a), a, &n);
        }
        return children;
}

} // namespace ludi::tree

#endif // LUDI_TREE_DETAIL_NODE_HPP
