//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_DETAIL_NODE_HPP
#define LUDI_TREE_DETAIL_NODE_HPP

#include <ludi/tree/detail/transition.hpp> // transition, transition_action_t, transition_state_t
#include <concepts>                        // convertible_to, default_initializable, regular
#include <cstddef>                         // size_t
#include <cstdint>                         // uint64_t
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

// Hashes a state whole, by h(s).
template<class Hash, class State>
concept state_hash = std::default_initializable<Hash> and requires (Hash const& h, State const& s) {
        { h(s) } -> std::convertible_to<std::uint64_t>;
};

// Hashes also what an action changes, by h(s, a), so that h(result(s, a)) == (h(s) ^ h(s, a)), as Zobrist hashing does.
// https://www.chessprogramming.org/Zobrist_Hashing
template<class Hash, class State, class Action>
concept incremental_state_hash = state_hash<Hash, State> and requires (Hash const& h, State const& s, Action const& a) {
        { h(s, a) } -> std::convertible_to<std::uint64_t>;
};

// The hash of a node that has none.
struct no_hash
{};

// A state in a depth-first search, borrowed with the action it was reached by from the frames that outlive it.
template<std::regular State, std::regular Action, class Hash = no_hash>
class node_view
{
        State const* m_state      = nullptr;
        Action const* m_action    = nullptr;
        node_view const* m_parent = nullptr;
        std::size_t m_ply         = 0;
        mutable std::optional<std::uint64_t> m_hash; // once asked for

public:
        using state_type  = State;
        using action_type = Action;
        using hash_type   = Hash;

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

        // The parent tells the ply, and whether either's hash was asked for makes no difference.
        [[nodiscard]] friend constexpr auto operator==(node_view const& lhs, node_view const& rhs) noexcept
                -> bool
        {
                return lhs.m_state == rhs.m_state and lhs.m_action == rhs.m_action and lhs.m_parent == rhs.m_parent;
        }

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

        // The state's hash, computed the first time it is asked for: from the parent's where the action's change has one.
        // NOLINTNEXTLINE(misc-no-recursion): it recurses once per ply, up to the first ancestor whose hash is known
        [[nodiscard]] constexpr auto hash() const
                -> std::uint64_t
                requires state_hash<Hash, State>
        {
                if (not m_hash) {
                        if constexpr (incremental_state_hash<Hash, State, Action>) {
                                m_hash = m_parent ? m_parent->hash() ^ Hash()(m_parent->state(), *m_action) : Hash()(*m_state);
                        } else {
                                m_hash = Hash()(*m_state);
                        }
                }
                return *m_hash;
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
