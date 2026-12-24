//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/node/history.hpp>  // history_iterator, history_view, is_repetition
#include <ludi/tree/node/node.hpp>     // expand, node, node_view
#include <test/games/connect_four.hpp> // state, transition
#include <test/games/take_away.hpp>    // hash
#include <boost/test/unit_test.hpp>    // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL
#include <array>                       // array
#include <concepts>                    // same_as
#include <iterator>                    // forward_iterator, forward_iterator_tag, iterator_traits, next
#include <ranges>                      // borrowed_range, common_range, distance, forward_range, sized_range, view
#include <vector>                      // vector

using namespace ludi::tree;
using namespace games;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Node)
BOOST_AUTO_TEST_SUITE(History)

BOOST_AUTO_TEST_CASE(TheHistoryRunsFromTheNodeUpToTheRoot)
{
        using history = history_view<node<connect_four::state, int>>;
        static_assert(std::forward_iterator<history_iterator<node<connect_four::state, int>>>);
        static_assert(std::same_as<std::iterator_traits<history_iterator<node<connect_four::state, int>>>::iterator_category, std::forward_iterator_tag>);
        static_assert(std::ranges::forward_range<history> and std::ranges::common_range<history> and std::ranges::sized_range<history>);
        static_assert(std::ranges::view<history> and std::ranges::borrowed_range<history>);

        constexpr auto t         = connect_four::transition{};
        auto const root          = node<connect_four::state, int>(connect_four::state{});
        auto const children      = expand(t, root);
        auto const grandchildren = expand(t, children[3]);
        auto const& leaf         = grandchildren[4];
        auto const h             = history_view(&leaf);
        BOOST_CHECK_EQUAL(h.size(), 3);
        BOOST_CHECK(&h.front() == &leaf);
        BOOST_CHECK(&*std::ranges::next(h.begin()) == &children[3]);
        BOOST_CHECK(&*std::ranges::next(h.begin(), 2) == &root);
        BOOST_CHECK_EQUAL(std::ranges::distance(h), 3);
        BOOST_CHECK_EQUAL(history_view(&root).size(), 1);
        BOOST_CHECK(&history_view(&root).front() == &root);
}

BOOST_AUTO_TEST_CASE(ADefaultConstructedHistoryIsEmpty)
{
        using history = history_view<node<connect_four::state, int>>;
        BOOST_CHECK(history().empty());
        BOOST_CHECK_EQUAL(history().size(), 0);
}

// A walk on the integers, whose steps to and fro repeat a state and whose jumps are not taken back.
BOOST_AUTO_TEST_CASE(AStateRepeatsUnlessAnActionCannotBeTakenBack)
{
        using view                = node_view<int, int, take_away::hash>;
        constexpr auto reversible = [](int step) -> bool { return -1 <= step and step <= +1; };
        auto const states         = std::array{5, 6, 5, 3, 4, 3, 5};
        auto const steps          = std::array{0, +1, -1, -2, +1, -1, +2};
        auto const repeats        = std::array{false, false, true, false, false, true, false};

        auto nodes = std::vector<view>();
        nodes.reserve(states.size());
        for (auto i = 0UZ; i < states.size(); ++i) {
                nodes.push_back(i == 0 ? view(&states[i]) : view(&states[i], &steps[i], &nodes[i - 1]));
                BOOST_CHECK_EQUAL(is_repetition(nodes.back(), reversible), repeats[i]);
        }

        // Were every action taken back, the last state would have occurred twice before.
        BOOST_CHECK(is_repetition(nodes.back(), [](int) -> bool { return true; }));
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
