//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/algorithm.hpp>     // divide, perft
#include <test/games/connect_four.hpp> // state, transition
#include <boost/test/unit_test.hpp>    // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK_EQUAL

using namespace games;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Algorithm)

// Divide splits perft by the first action, so its subtotals at one ply are each a single leaf.
BOOST_AUTO_TEST_CASE(DivideAtOnePlyCountsOneLeafPerAction)
{
        constexpr auto t     = connect_four::transition{};
        auto const subtotals = ludi::tree::divide(t, connect_four::state{}, 1);
        BOOST_CHECK_EQUAL(subtotals.size(), ludi::tree::perft(t, connect_four::state{}, 1));
        for (auto const& entry : subtotals) {
                BOOST_CHECK_EQUAL(entry.second, 1);
        }
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
