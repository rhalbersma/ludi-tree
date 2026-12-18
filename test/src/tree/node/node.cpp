//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/algorithm/perft.hpp> // perft
#include <ludi/tree/node/history.hpp>    // history_view, solution
#include <ludi/tree/node/node.hpp>       // expand, node, node_view
#include <test/games/connect_four.hpp>   // state, transition
#include <boost/test/unit_test.hpp>      // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL
#include <concepts>                      // regular
#include <cstddef>                       // size_t
#include <iterator>                      // next
#include <ranges>                        // views::iota
#include <type_traits>                   // is_trivially_copyable_v
#include <vector>                        // vector

using namespace ludi;
using namespace games;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Node)
BOOST_AUTO_TEST_SUITE(Node)

using connect_four_node = node<connect_four::state, int>;
using connect_four_view = node_view<connect_four::state, int>;

BOOST_AUTO_TEST_CASE(NodesAndViewsAreRegular)
{
        static_assert(std::regular<connect_four_node>);
        static_assert(std::regular<connect_four_view>);

        auto const s    = connect_four::state{};
        auto const root = connect_four_node(s);
        auto const copy = root;
        BOOST_CHECK(copy == root);
        BOOST_CHECK(connect_four_view(&s) == connect_four_view(&s));
}

BOOST_AUTO_TEST_CASE(TheRootIsReachedByNoAction)
{
        auto const root = connect_four_node(connect_four::state{});
        BOOST_CHECK(not root.action().has_value());
        BOOST_CHECK(root.parent() == nullptr);
        BOOST_CHECK_EQUAL(root.ply(), 0);
        BOOST_CHECK(solution(root).empty());
}

BOOST_AUTO_TEST_CASE(ExpandingGivesAChildPerAction)
{
        constexpr auto t    = connect_four::transition{};
        auto const root     = connect_four_node(connect_four::state{});
        auto const children = expand(t, root);
        BOOST_CHECK_EQUAL(children.size(), t.size(root.state()));
        for (auto file = 0; auto const& child : children) {
                BOOST_CHECK(child.state() == t.result(root.state(), file));
                BOOST_CHECK(child.action() == file);
                BOOST_CHECK(child.parent() == &root);
                BOOST_CHECK_EQUAL(child.ply(), 1);
                ++file;
        }
}

BOOST_AUTO_TEST_CASE(TheSolutionIsThePathOfActionsFromTheRoot)
{
        constexpr auto t         = connect_four::transition{};
        auto const root          = connect_four_node(connect_four::state{});
        auto const children      = expand(t, root);
        auto const grandchildren = expand(t, children[3]);
        auto const& leaf         = grandchildren[4];
        BOOST_CHECK((solution(leaf) == std::vector{3, 4}));
        BOOST_CHECK_EQUAL(leaf.ply(), 2);
}

BOOST_AUTO_TEST_CASE(TheRootViewIsReachedByNoAction)
{
        auto const s    = connect_four::state{};
        auto const root = connect_four_view(&s);
        BOOST_CHECK(&root.state() == &s);
        BOOST_CHECK(root.action() == nullptr);
        BOOST_CHECK(root.parent() == nullptr);
        BOOST_CHECK_EQUAL(root.ply(), 0);
        BOOST_CHECK_EQUAL(history_view(&root).size(), 1);
        BOOST_CHECK(solution(root).empty());
}

BOOST_AUTO_TEST_CASE(AViewBorrowsItsStateAndActionFromTheFramesAboveIt)
{
        static_assert(std::is_trivially_copyable_v<connect_four_view>);

        constexpr auto t      = connect_four::transition{};
        auto const s0         = connect_four::state{};
        auto const root       = connect_four_view(&s0);
        auto const actions0   = t.actions(s0);
        auto const s1         = t.result(s0, actions0[3]);
        auto const child      = connect_four_view(&s1, &actions0[3], &root);
        auto const actions1   = t.actions(s1);
        auto const s2         = t.result(s1, actions1[4]);
        auto const grandchild = connect_four_view(&s2, &actions1[4], &child);
        BOOST_CHECK(&grandchild.state() == &s2);
        BOOST_CHECK(grandchild.action() == &actions1[4]);
        BOOST_CHECK(grandchild.parent() == &child);
        BOOST_CHECK_EQUAL(grandchild.ply(), 2);
        BOOST_CHECK((solution(grandchild) == std::vector{3, 4}));
        BOOST_CHECK_EQUAL(history_view(&grandchild).size(), 3);
        BOOST_CHECK(&*std::ranges::next(history_view(&grandchild).begin(), 2) == &root);
}

BOOST_AUTO_TEST_CASE(ARecursiveSearchOverViewsCountsWhatPerftCounts)
{
        constexpr auto t = connect_four::transition{};
        // NOLINTNEXTLINE(misc-no-recursion): a depth-limited tree search recurses once per ply, to a depth the caller bounds
        auto const count = [&](this auto const& self, connect_four_view const& n, std::size_t depth) -> std::size_t {
                if (n.ply() == depth) {
                        return 1;
                }
                auto leaves        = 0UZ;
                auto const actions = t.actions(n.state());
                for (auto const& a : actions) {
                        auto const child = t.result(n.state(), a);
                        leaves += self(connect_four_view(&child, &a, &n), depth);
                }
                return leaves;
        };
        auto const s0 = connect_four::state{};
        for (auto const depth : std::views::iota(0UZ, 5UZ)) {
                BOOST_CHECK_EQUAL(count(connect_four_view(&s0), depth), perft(t, s0, depth));
        }
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
