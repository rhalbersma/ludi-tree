//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/algorithm/perft.hpp> // divide, perft, perft_depths
#include <test/games/connect_four.hpp>   // state, transition
#include <test/games/take_away.hpp>      // transition
#include <boost/test/unit_test.hpp>      // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL, BOOST_CHECK_EQUAL_COLLECTIONS
#include <array>                         // array
#include <cstdint>                       // uint64_t
#include <numeric>                       // accumulate
#include <ranges>                        // iota
#include <vector>                        // vector

using namespace ludi::tree;
using namespace games;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Algorithm)
BOOST_AUTO_TEST_SUITE(Perft)

// OEIS A212693: the first line of four is possible at ply 7, where the count drops below a power of seven.
BOOST_AUTO_TEST_CASE(ConnectFourMatchesTheKnownCounts)
{
        constexpr auto t        = connect_four::transition{};
        constexpr auto expected = std::array<std::uint64_t, 9>{1, 7, 49, 343, 2'401, 16'807, 117'649, 823'536, 5'673'234};
        static_assert(perft(t, connect_four::state{}, 2) == expected[2]);
        auto const leaves = perft_depths(t, connect_four::state{}, std::views::iota(0UZ, expected.size()));
        BOOST_CHECK_EQUAL_COLLECTIONS(leaves.begin(), leaves.end(), expected.begin(), expected.end());
}

BOOST_AUTO_TEST_CASE(PerftDepthsFollowsItsSchedule)
{
        constexpr auto t = take_away::transition{};
        BOOST_CHECK((perft_depths(t, 9, std::vector{3, 0, 1}) == std::vector<std::uint64_t>{27, 1, 3}));
        BOOST_CHECK(perft_depths(t, 9, std::vector<int>{}).empty());
}

// Every sequence of takes while the heap lasts, and those that sum to at most the heap once it can run out.
BOOST_AUTO_TEST_CASE(TakeAwayCountsTheSequencesTheHeapAllows)
{
        constexpr auto t = take_away::transition{};
        static_assert(perft(t, 9, 3) == 27);
        static_assert(perft(t, 4, 2) == 6);
        static_assert(perft(t, 4, 4) == 1);
        static_assert(perft(t, 4, 5) == 0);
}

// Connect four lists its files in a std::vector, whose allocation may throw; take-away lists a range of integers.
BOOST_AUTO_TEST_CASE(PerftIsNoexceptWhereTheTransitionIs)
{
        static_assert(noexcept(perft(take_away::transition{}, 4, 2)));
        static_assert(not noexcept(perft(connect_four::transition{}, connect_four::state{}, 2)));
}

BOOST_AUTO_TEST_CASE(DivideSplitsPerftByTheFirstAction)
{
        constexpr auto t     = connect_four::transition{};
        auto const subtotals = divide(t, connect_four::state{}, 4);
        BOOST_CHECK_EQUAL(subtotals.size(), 7);
        for (auto file = 0; auto const& [action, leaves] : subtotals) {
                BOOST_CHECK_EQUAL(action, file++);
                BOOST_CHECK_EQUAL(leaves, 343);
        }
        auto const total = std::accumulate(subtotals.begin(), subtotals.end(), std::uint64_t{0}, [](std::uint64_t sum, auto const& entry) -> std::uint64_t { return sum + entry.second; });
        BOOST_CHECK_EQUAL(total, perft(t, connect_four::state{}, 4));
        BOOST_CHECK(divide(t, connect_four::state{}, 0).empty());
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
