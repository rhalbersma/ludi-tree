//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/node.hpp>          // expand, node, solution
#include <test/games/connect_four.hpp> // state, transition
#include <boost/test/unit_test.hpp>    // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK_EQUAL
#include <iterator>                    // ranges::distance

using namespace games;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Node)

// Each child of the root is one action deep, and its solution is that action.
BOOST_AUTO_TEST_CASE(EachChildOfTheRootIsReachedByOneAction)
{
        constexpr auto t    = connect_four::transition{};
        auto const root     = ludi::tree::node<connect_four::state, int>(connect_four::state{});
        auto const children = ludi::tree::expand(t, root);
        BOOST_CHECK_EQUAL(children.size(), 7);
        for (auto const& child : children) {
                BOOST_CHECK_EQUAL(std::ranges::distance(ludi::tree::solution(child)), 1);
        }
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
