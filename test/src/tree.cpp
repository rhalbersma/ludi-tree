//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree.hpp>               // the whole tree surface
#include <test/games/connect_four.hpp> // game
#include <boost/test/unit_test.hpp>    // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK_EQUAL

using namespace games;

BOOST_AUTO_TEST_SUITE(Tree)

// The front door reaches the concepts, the nodes and the algorithms together: perft counts the nodes expand makes.
BOOST_AUTO_TEST_CASE(PerftCountsTheNodesExpandMakes)
{
        static_assert(ludi::tree::game<connect_four::game>);
        constexpr auto g = connect_four::game{};
        auto const root  = ludi::tree::node<connect_four::state, int>(g.initial());
        BOOST_CHECK_EQUAL(ludi::tree::expand(g.transition(), root).size(), ludi::tree::perft(g.transition(), g.initial(), 1));
}

BOOST_AUTO_TEST_SUITE_END()
