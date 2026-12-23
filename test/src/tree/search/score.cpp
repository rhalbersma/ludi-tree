//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/search/score.hpp> // draw_value, infinity, is_finite, is_loss, is_mate, is_win, loss_ply, loss_value, max_mate_ply, squeeze, stretch, win_ply, win_value
#include <boost/test/unit_test.hpp>   // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL
#include <algorithm>                  // all_of
#include <ranges>                     // iota

using namespace ludi::tree;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Search)
BOOST_AUTO_TEST_SUITE(Score)

// Every finite score is a loss, an evaluation or a win, in that order, and infinity is none of them.
BOOST_AUTO_TEST_CASE(LossesAndWinsLieAtTheEdges)
{
        // One check for each property: a log of every check would hold one line for each of the 65,535 scores.
        constexpr auto scores = std::views::iota(-infinity(), infinity() + 1);
        BOOST_CHECK(std::ranges::all_of(scores, [](int v) -> bool { return is_finite(v) == (-infinity() < v and v < infinity()); }));
        BOOST_CHECK(std::ranges::all_of(scores, [](int v) -> bool { return is_loss(v) == (loss_value(0) <= v and v < loss_value(max_mate_ply)); }));
        BOOST_CHECK(std::ranges::all_of(scores, [](int v) -> bool { return is_win(v) == (win_value(max_mate_ply) < v and v <= win_value(0)); }));
        BOOST_CHECK(std::ranges::all_of(scores, [](int v) -> bool { return is_mate(v) == (is_loss(v) or is_win(v)); }));
        BOOST_CHECK(not is_mate(draw_value()));
}

BOOST_AUTO_TEST_CASE(LossesAndWinsCountTheirPlies)
{
        for (auto const ply : std::views::iota(0, max_mate_ply)) {
                BOOST_CHECK_EQUAL(win_value(ply), -loss_value(ply));
                BOOST_CHECK_EQUAL(loss_ply(loss_value(ply)), ply);
                BOOST_CHECK_EQUAL(win_ply(win_value(ply)), ply);
        }
}

// Squeezing moves a loss or a win a ply further away and stretching brings it back; any other score stays.
BOOST_AUTO_TEST_CASE(SqueezeAndStretchMoveLossesAndWins)
{
        for (auto const ply : std::views::iota(0, max_mate_ply - 1)) {
                BOOST_CHECK_EQUAL(squeeze(loss_value(ply)), loss_value(ply + 1));
                BOOST_CHECK_EQUAL(squeeze(win_value(ply)), win_value(ply + 1));
                BOOST_CHECK_EQUAL(stretch(loss_value(ply + 1)), loss_value(ply));
                BOOST_CHECK_EQUAL(stretch(win_value(ply + 1)), win_value(ply));
        }
        constexpr auto evaluations = std::views::iota(loss_value(max_mate_ply), win_value(max_mate_ply) + 1);
        BOOST_CHECK(std::ranges::all_of(evaluations, [](int v) -> bool { return squeeze(v) == v; }));
        BOOST_CHECK(std::ranges::all_of(evaluations, [](int v) -> bool { return stretch(v) == v; }));
        BOOST_CHECK_EQUAL(squeeze(infinity()), infinity());
        BOOST_CHECK_EQUAL(stretch(win_value(0)), infinity());
        BOOST_CHECK_EQUAL(stretch(loss_value(0)), -infinity());
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
