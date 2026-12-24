//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_NODE_HISTORY_HPP
#define LUDI_TREE_NODE_HISTORY_HPP

#include <algorithm> // any_of, reverse
#include <concepts>  // predicate
#include <cstddef>   // ptrdiff_t, size_t
#include <iterator>  // forward_iterator_tag
#include <ranges>    // enable_borrowed_range, view_interface, views::take, views::take_while
#include <vector>    // vector

namespace ludi::tree {

// Steps from a node to its parent, a ply at a time; past the root it equals the default-constructed end.
template<class Node>
class history_iterator
{
        Node const* m_node = nullptr;

public:
        using iterator_concept  = std::forward_iterator_tag;
        using iterator_category = std::forward_iterator_tag;
        using value_type        = Node;
        using difference_type   = std::ptrdiff_t;

        [[nodiscard]] history_iterator() = default;

        [[nodiscard]] constexpr explicit history_iterator(Node const* n) noexcept
                : m_node(n)
        {}

        [[nodiscard]] friend auto operator==(history_iterator const&, history_iterator const&) -> bool = default;

        [[nodiscard]] constexpr auto operator*() const noexcept
                -> Node const&
        {
                return *m_node;
        }

        [[nodiscard]] constexpr auto operator->() const noexcept
                -> Node const*
        {
                return m_node;
        }

        constexpr auto operator++() noexcept
                -> history_iterator&
        {
                m_node = m_node->parent();
                return *this;
        }

        constexpr auto operator++(int) noexcept
                -> history_iterator
        {
                auto nrv = *this;
                ++*this;
                return nrv;
        }
};

// A node and its ancestors, newest first, up to the root; the nodes must outlive it.
template<class Node>
class history_view : public std::ranges::view_interface<history_view<Node>>
{
        Node const* m_node = nullptr;

public:
        [[nodiscard]] history_view() = default;

        [[nodiscard]] constexpr explicit history_view(Node const* n) noexcept
                : m_node(n)
        {}

        [[nodiscard]] constexpr auto begin() const noexcept
                -> history_iterator<Node>
        {
                return history_iterator<Node>(m_node);
        }

        [[nodiscard]] constexpr auto end() const noexcept
                -> history_iterator<Node>
        {
                return history_iterator<Node>();
        }

        [[nodiscard]] constexpr auto size() const noexcept
                -> std::size_t
        {
                return m_node ? m_node->ply() + 1 : 0;
        }
};

template<class Node>
history_view(Node const*) -> history_view<Node>;

// The actions from the root to a node, in the order they were taken.
template<class Node>
[[nodiscard]] constexpr auto solution(Node const& n)
        -> std::vector<typename Node::action_type>
{
        auto actions = std::vector<typename Node::action_type>();
        actions.reserve(n.ply());
        for (auto const& m : history_view(&n) | std::views::take(n.ply())) {
                actions.push_back(*m.action()); // NOLINT(bugprone-unchecked-optional-access): every node above the root was reached by an action
        }
        std::ranges::reverse(actions);
        return actions;
}

// Whether a node's state occurred before on the way from the root, as their hashes tell. An action that is not reversible,
// such as a capture, leaves states that no later action returns to, so the search for one ends there.
// https://www.chessprogramming.org/Repetitions
template<class Node, std::predicate<typename Node::action_type const&> Reversible>
[[nodiscard]] constexpr auto is_repetition(Node const& n, Reversible reversible)
        -> bool
{
        auto const is_reversible = [&](Node const& m) -> bool { return m.action() and reversible(*m.action()); };
        return std::ranges::any_of(history_view(&n) | std::views::take_while(is_reversible), [&](Node const& m) -> bool {
                return m.parent()->hash() == n.hash();
        });
}

} // namespace ludi::tree

template<class Node>
constexpr bool std::ranges::enable_borrowed_range<ludi::tree::history_view<Node>> = true;

#endif // LUDI_TREE_NODE_HISTORY_HPP
