//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/search/score.hpp>         // draw_value, loss_value, win_value
#include <ludi/tree/search/transposition.hpp> // bound, bound_of, transposition
#include <boost/test/unit_test.hpp>           // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL

using namespace ludi::tree;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Search)
BOOST_AUTO_TEST_SUITE(Transposition)

BOOST_AUTO_TEST_CASE(BoundTellsWhereAScoreFellInItsWindow)
{
        BOOST_CHECK(bound_of(0, 0, 2) == bound::upper);
        BOOST_CHECK(bound_of(1, 0, 2) == bound::exact);
        BOOST_CHECK(bound_of(2, 0, 2) == bound::lower);
}

BOOST_AUTO_TEST_CASE(HoldsAScoreInFourBytes)
{
        static_assert(sizeof(transposition) == 4);
        for (auto const value : {loss_value(0), draw_value(), win_value(0)}) {
                auto const t = transposition(value, bound::exact, 12, 34);
                BOOST_CHECK_EQUAL(t.value(), value);
                BOOST_CHECK(t.bound() == bound::exact);
                BOOST_CHECK_EQUAL(t.depth(), 12);
                BOOST_CHECK(t.index() == 34UZ);
                BOOST_CHECK(t != transposition());
        }
}

BOOST_AUTO_TEST_CASE(EqualityComparesEveryField)
{
        auto const t = transposition(5, bound::exact, 12, 34);
        BOOST_CHECK(t == transposition(5, bound::exact, 12, 34));
        BOOST_CHECK(t != transposition(6, bound::exact, 12, 34));
        BOOST_CHECK(t != transposition(5, bound::lower, 12, 34));
        BOOST_CHECK(t != transposition(5, bound::exact, 13, 34));
        BOOST_CHECK(t != transposition(5, bound::exact, 12, 35));
}

// A depth too great to hold claims less than was searched, and an index too great to hold claims nothing.
BOOST_AUTO_TEST_CASE(ClampsWhatDoesNotFit)
{
        BOOST_CHECK_EQUAL(transposition(0, bound::exact, 128, 0).depth(), 127);
        BOOST_CHECK(transposition(0, bound::exact, 1, 126).index() == 126UZ);
        BOOST_CHECK(not transposition(0, bound::exact, 1, 127).index());
        BOOST_CHECK(not transposition(0, bound::exact, 1, 128).index());
        BOOST_CHECK(not transposition().index());
}

BOOST_AUTO_TEST_CASE(CutsOffOnTheSideItBounds)
{
        auto const cuts = [](bound b, int alpha, int beta) -> bool { return transposition(5, b, 1, 0).is_cutoff(alpha, beta); };
        BOOST_CHECK(cuts(bound::upper, 5, 9));
        BOOST_CHECK(not cuts(bound::upper, 4, 9));
        BOOST_CHECK(not cuts(bound::upper, 1, 5));
        BOOST_CHECK(cuts(bound::lower, 1, 5));
        BOOST_CHECK(not cuts(bound::lower, 1, 6));
        BOOST_CHECK(not cuts(bound::lower, 5, 9));
        BOOST_CHECK(cuts(bound::exact, 5, 9));
        BOOST_CHECK(cuts(bound::exact, 1, 5));
        BOOST_CHECK(not cuts(bound::exact, 4, 6));
}

BOOST_AUTO_TEST_CASE(CutsOffADeeperSearchByAWinOrALossItProved)
{
        auto const cuts = [](int value, bound b, int searched, int alpha, int beta) -> bool { return transposition(value, b, searched, 0).to_depth(20).is_cutoff(alpha, beta); };

        // An evaluation tells nothing about a deeper search.
        BOOST_CHECK(not cuts(5, bound::exact, 19, 5, 9));
        BOOST_CHECK(not cuts(5, bound::exact, 19, 1, 5));

        // A win in nine is one at any depth, but only a search to nine plies rules out a win in seven.
        BOOST_CHECK(cuts(win_value(9), bound::lower, 4, 0, win_value(9)));
        BOOST_CHECK(not cuts(win_value(9), bound::upper, 4, win_value(9), win_value(7)));
        BOOST_CHECK(cuts(win_value(9), bound::upper, 9, win_value(9), win_value(7)));

        // Likewise for a loss in eight, and one in six.
        BOOST_CHECK(cuts(loss_value(8), bound::upper, 4, loss_value(8), 0));
        BOOST_CHECK(not cuts(loss_value(8), bound::lower, 4, loss_value(6), loss_value(8)));
        BOOST_CHECK(cuts(loss_value(8), bound::lower, 8, loss_value(6), loss_value(8)));
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
