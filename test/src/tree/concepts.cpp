//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/concepts.hpp>      // game, game_player_t, transition
#include <test/games/connect_four.hpp> // game, player, transition
#include <boost/test/unit_test.hpp>    // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK
#include <concepts>                    // same_as

using namespace games;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Concepts)

// A game is a transition with turns, so whatever models the one brings a model of the other.
BOOST_AUTO_TEST_CASE(AGameBringsItsTransition)
{
        static_assert(ludi::tree::game<connect_four::game>);
        static_assert(ludi::tree::transition<ludi::tree::game_transition_t<connect_four::game>>);
        static_assert(std::same_as<ludi::tree::game_player_t<connect_four::game>, connect_four::player>);
        BOOST_CHECK(connect_four::game{}.initial().to_move() == connect_four::player::first);
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
