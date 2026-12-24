//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/algorithm/perft.hpp> // perft
#include <ludi/tree/node/history.hpp>    // history_view, solution
#include <ludi/tree/node/node.hpp>       // expand, incremental_state_hash, no_hash, node, node_view, state_hash
#include <test/games/connect_four.hpp>   // state, transition, whole_zobrist, zobrist
#include <boost/test/unit_test.hpp>      // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL
#include <concepts>                      // regular
#include <cstddef>                       // size_t
#include <cstdint>                       // uint64_t
#include <iterator>                      // next
#include <ranges>                        // views::iota
#include <type_traits>                   // is_trivially_copyable_v
#include <vector>                        // vector

using namespace ludi::tree;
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

        connect_four::state const s;
        auto const root = connect_four_node(s);
        auto const copy = root;
        BOOST_CHECK(copy == root);
        BOOST_CHECK(connect_four_view(&s) == connect_four_view(&s));
}

BOOST_AUTO_TEST_CASE(ViewsDifferByStateActionOrParent)
{
        connect_four::state const s;
        connect_four::state const t;
        auto const a     = 3;
        auto const b     = 3;
        auto const root  = connect_four_view(&s);
        auto const other = connect_four_view(&t);
        auto const child = connect_four_view(&t, &a, &root);
        BOOST_CHECK(child == connect_four_view(&t, &a, &root));
        BOOST_CHECK(root != other);
        BOOST_CHECK(child != connect_four_view(&t, &b, &root));
        BOOST_CHECK(child != connect_four_view(&t, &a, &other));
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
        connect_four::state const s;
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

        constexpr auto t = connect_four::transition{};
        connect_four::state const s0;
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

namespace {

// Counts the states hashed whole and the changes hashed.
struct counting_zobrist
{
        inline static auto states  = 0;
        inline static auto changes = 0;

        [[nodiscard]] auto operator()(connect_four::state const& s) const noexcept
                -> std::uint64_t
        {
                ++states;
                return connect_four::zobrist()(s);
        }

        [[nodiscard]] auto operator()(connect_four::state const& s, int file) const noexcept
                -> std::uint64_t
        {
                ++changes;
                return connect_four::zobrist()(s, file);
        }
};

} // namespace

BOOST_AUTO_TEST_CASE(AViewHashesItsStateOnce)
{
        static_assert(incremental_state_hash<connect_four::zobrist, connect_four::state, int>);
        static_assert(state_hash<connect_four::whole_zobrist, connect_four::state>);
        static_assert(not incremental_state_hash<connect_four::whole_zobrist, connect_four::state, int>);
        static_assert(not state_hash<no_hash, connect_four::state>);

        using view       = node_view<connect_four::state, int, counting_zobrist>;
        constexpr auto t = connect_four::transition{};
        connect_four::state const s0;
        auto const file       = 3;
        auto const root       = view(&s0);
        auto const s1         = t.result(s0, file);
        auto const child      = view(&s1, &file, &root);
        auto const s2         = t.result(s1, file);
        auto const grandchild = view(&s2, &file, &child);
        BOOST_CHECK_EQUAL(counting_zobrist::states, 0);

        // The grandchild's hash asks for its ancestors', and each is kept.
        BOOST_CHECK_EQUAL(grandchild.hash(), connect_four::zobrist()(s2));
        BOOST_CHECK_EQUAL(child.hash(), connect_four::zobrist()(s1));
        BOOST_CHECK_EQUAL(root.hash(), connect_four::zobrist()(s0));
        BOOST_CHECK_EQUAL(counting_zobrist::states, 1);
        BOOST_CHECK_EQUAL(counting_zobrist::changes, 2);
        BOOST_CHECK(root == view(&s0));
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
        connect_four::state const s0;
        for (auto const depth : std::views::iota(0UZ, 5UZ)) {
                BOOST_CHECK_EQUAL(count(connect_four_view(&s0), depth), perft(t, s0, depth));
        }
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
