//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/concepts/transition.hpp>        // transition, transition_state_t
#include <ludi/tree/node/history.hpp>               // history_view, is_repetition
#include <ludi/tree/search/principal_variation.hpp> // principal_variation_search
#include <ludi/tree/search/score.hpp>               // draw_value, infinity, is_loss, is_win, loss_value, squeeze, win_value
#include <ludi/tree/search/transposition.hpp>       // bound, transposition
#include <test/games/connect_four.hpp>              // files, player, ranks, state, transition, whole_zobrist, zobrist
#include <test/games/countdown.hpp>                 // root, transition, two_wins
#include <test/games/needle.hpp>                    // transition
#include <test/games/ring.hpp>                      // transition
#include <test/games/take_away.hpp>                 // hash, transition
#include <boost/test/unit_test.hpp>                 // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL, BOOST_CHECK_LT
#include <algorithm>                                // max, min
#include <concepts>                                 // same_as
#include <cstddef>                                  // size_t
#include <cstdint>                                  // uint64_t
#include <map>                                      // map
#include <optional>                                 // nullopt, optional
#include <ranges>                                   // iota
#include <vector>                                   // vector

using namespace games;
using namespace ludi::tree;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Search)
BOOST_AUTO_TEST_SUITE(PrincipalVariation)

namespace {

// Remembers every state.
class map_table
{
        std::map<std::uint64_t, transposition> m_map;

public:
        [[nodiscard]] auto find(std::uint64_t hash) const
                -> transposition const*
        {
                auto const it = m_map.find(hash);
                return it != m_map.end() ? &it->second : nullptr;
        }

        void insert(std::uint64_t hash, transposition const& t)
        {
                m_map.insert_or_assign(hash, t);
        }
};

// Forgets every state.
struct no_table
{
        [[nodiscard]] auto find(std::uint64_t /* hash */) const noexcept
                -> transposition const*
        {
                return nullptr;
        }

        void insert(std::uint64_t /* hash */, transposition const& /* t */) noexcept {}
};

// The definition of a score, which the search has to find while visiting fewer states.
template<transition T>
// NOLINTNEXTLINE(misc-no-recursion): a depth-limited tree search recurses once per ply
auto negamax(T const& t, transition_state_t<T> const& s, int depth, auto const& evaluate, auto const& score_end, std::size_t& nodes)
        -> int
{
        ++nodes;
        if (std::optional<int> const value = score_end(s); value) {
                return *value;
        }
        if (depth == 0) {
                return evaluate(s);
        }
        auto best          = -infinity();
        auto const actions = t.actions(s);
        for (auto const& a : actions) {
                best = std::max(best, -squeeze(negamax(t, t.result(s, a), depth - 1, evaluate, score_end, nodes)));
        }
        return best;
}

template<transition T>
auto replay(T const& t, transition_state_t<T> s, auto const& actions)
        -> transition_state_t<T>
{
        for (auto const& a : actions) {
                s = t.result(s, a);
        }
        return s;
}

// Whoever takes the last match wins, so the side to move has lost once the heap is empty.
constexpr auto end_of_heap = [](int heap) -> std::optional<int> { return heap == 0 ? std::optional<int>(loss_value(0)) : std::nullopt; };

// Whoever takes the last match loses, so the side to move has won once the heap is empty.
constexpr auto end_of_misere_heap = [](int heap) -> std::optional<int> { return heap == 0 ? std::optional<int>(win_value(0)) : std::nullopt; };

constexpr auto end_of_line = [](connect_four::state const& s) -> std::optional<int> {
        if (s.line_of_four) {
                return loss_value(0);
        }
        return connect_four::transition{}.empty(s) ? std::optional<int>(draw_value()) : std::nullopt;
};

// Discs near the middle file, for the side to move.
constexpr auto centrality = [](connect_four::state const& s) -> int {
        auto sum = 0;
        for (auto const file : std::views::iota(0, connect_four::files)) {
                for (auto const rank : std::views::iota(0, connect_four::ranks)) {
                        if (auto const p = s.at(file, rank); p != connect_four::player::none) {
                                auto const weight = std::min(file, connect_four::files - 1 - file) + (rank == 0 ? 1 : 0);
                                sum += p == s.to_move() ? weight : -weight;
                        }
                }
        }
        return sum;
};

template<class Table, class Hash = connect_four::zobrist>
void check_connect_four(std::vector<int> const& opening, int depth)
{
        auto const t     = connect_four::transition{};
        auto const start = replay(t, connect_four::state{}, opening);
        auto search      = principal_variation_search(t, centrality, [](auto const& n) -> std::optional<int> { return end_of_line(n.state()); }, Hash{}, Table{});
        for (auto const d : std::views::iota(0, depth + 1)) {
                auto nodes          = 0UZ;
                auto const expected = negamax(t, start, d, centrality, end_of_line, nodes);
                auto const found    = search(start, d);
                BOOST_CHECK_EQUAL(found.value, expected);
                if (d > 3) {
                        BOOST_CHECK_LT(found.nodes, nodes);
                }

                // The line leads to the score, unless the table cut it short.
                auto const last = replay(t, start, found.actions);
                auto value      = end_of_line(last).value_or(centrality(last));
                for ([[maybe_unused]] auto const& a : found.actions) {
                        value = -squeeze(value);
                }
                if (std::same_as<Table, no_table>) {
                        BOOST_CHECK_EQUAL(value, found.value);
                }
        }
}

} // namespace

// A heap is lost when it is a multiple of four, and otherwise won by leaving one: the winner takes the rest of each four.
BOOST_AUTO_TEST_CASE(TakeAwayIsLostOnMultiplesOfFour)
{
        auto const t        = take_away::transition{};
        auto const evaluate = [](int) -> int { return draw_value(); };
        for (auto const heap : std::views::iota(0, 21)) {
                auto search      = principal_variation_search(t, evaluate, [](auto const& n) -> std::optional<int> { return end_of_heap(n.state()); }, take_away::hash{}, map_table{});
                auto nodes       = 0UZ;
                auto const found = search(heap, heap);
                BOOST_CHECK_EQUAL(found.value, negamax(t, heap, heap, evaluate, end_of_heap, nodes));
                BOOST_CHECK_EQUAL(is_loss(found.value), heap % 4 == 0);
                BOOST_CHECK_EQUAL(is_win(found.value), heap % 4 != 0);
                if (heap != 0) {
                        BOOST_CHECK(search.table().find(take_away::hash()(heap)) != nullptr);
                }
        }
}

// A heap is lost when it is one more than a multiple of four. A win now takes an even number of plies, so a search that
// has found one at two plies looks for a win at none among the other actions, and no score lies above that window.
BOOST_AUTO_TEST_CASE(MisereTakeAwayIsLostOneAboveMultiplesOfFour)
{
        auto const t        = take_away::transition{};
        auto const evaluate = [](int) -> int { return draw_value(); };
        for (auto const heap : std::views::iota(0, 21)) {
                auto search      = principal_variation_search(t, evaluate, [](auto const& n) -> std::optional<int> { return end_of_misere_heap(n.state()); }, take_away::hash{}, map_table{});
                auto nodes       = 0UZ;
                auto const found = search(heap, heap);
                BOOST_CHECK_EQUAL(found.value, negamax(t, heap, heap, evaluate, end_of_misere_heap, nodes));
                BOOST_CHECK_EQUAL(is_loss(found.value), heap % 4 == 1);
                BOOST_CHECK_EQUAL(is_win(found.value), heap % 4 != 1);
        }
}

BOOST_AUTO_TEST_CASE(ConnectFourAgreesWithNegamaxWithoutATable)
{
        check_connect_four<no_table>({}, 5);
        check_connect_four<no_table>({3, 0, 3, 0}, 5);
        check_connect_four<no_table>({3, 0, 3, 0, 2}, 5);
}

BOOST_AUTO_TEST_CASE(ConnectFourAgreesWithNegamaxWithATable)
{
        check_connect_four<map_table>({}, 5);
        check_connect_four<map_table>({3, 0, 3, 0}, 5);
        check_connect_four<map_table>({3, 0, 3, 0, 2}, 5);
}

BOOST_AUTO_TEST_CASE(ConnectFourAgreesWithNegamaxHashingEachStateWhole)
{
        check_connect_four<map_table, connect_four::whole_zobrist>({}, 5);
        check_connect_four<map_table, connect_four::whole_zobrist>({3, 0, 3, 0, 2}, 5);
}

// A table can hold a win in nine from a search of four plies, which did not see the win in seven. It tells a deeper search
// nothing about a faster win, so the root still wins in nine plies rather than in eleven.
BOOST_AUTO_TEST_CASE(FindsAFasterWinThanAShallowSearchRemembers)
{
        auto table = map_table();
        table.insert(countdown::two_wins, transposition(win_value(9), bound::upper, 4, 0));
        table.insert(countdown::root, transposition(draw_value(), bound::exact, 1, 0));
        auto search = principal_variation_search(countdown::transition{}, [](int) -> int { return draw_value(); }, [](auto const& n) -> std::optional<int> { return end_of_heap(n.state()); }, take_away::hash{}, table);
        BOOST_CHECK_EQUAL(search(countdown::root, 11).value, win_value(9));
}

// Two discs in the middle with both sides open: a third makes a double threat, and the fourth wins at ply 3.
BOOST_AUTO_TEST_CASE(FindsTheLineToAWin)
{
        auto const t     = connect_four::transition{};
        auto const start = replay(t, connect_four::state{}, std::vector<int>{3, 3, 2, 2});
        auto search      = principal_variation_search(t, centrality, [](auto const& n) -> std::optional<int> { return end_of_line(n.state()); }, connect_four::zobrist{}, no_table{});
        auto const found = search(start, 4);
        BOOST_CHECK_EQUAL(found.value, win_value(3));
        BOOST_CHECK_EQUAL(found.actions.size(), 3);
        BOOST_CHECK(replay(t, start, found.actions).line_of_four);
}

// The table then holds the root's score without its best action, which every deeper search has to find again.
BOOST_AUTO_TEST_CASE(FindsABestActionTheTableCannotHold)
{
        auto search = principal_variation_search(needle::transition{}, [](int) -> int { return draw_value(); }, [](auto const& n) -> std::optional<int> {
                switch (n.state()) {
                case needle::transition::won:   return loss_value(0);
                case needle::transition::drawn: return draw_value();
                default:                     return std::nullopt;
                } }, take_away::hash{}, map_table{});
        for (auto const depth : std::views::iota(1, 5)) {
                auto const found = search(needle::transition::start, depth);
                BOOST_CHECK_EQUAL(found.value, win_value(1));
                BOOST_CHECK(found.actions == std::vector{needle::transition::winner});
                auto const* const entry = search.table().find(take_away::hash()(needle::transition::start));
                BOOST_CHECK(entry != nullptr and not entry->index());
        }
}

// The search hands over each node with its history, so a game can score a repetition as a draw.
BOOST_AUTO_TEST_CASE(TerminalSeesTheHistoryOfANode)
{
        auto longest = 0UZ;
        auto search  = principal_variation_search(take_away::transition{}, [](int) -> int { return draw_value(); }, [&](auto const& n) -> std::optional<int> {
                longest = std::max(longest, history_view(&n).size());
                return end_of_heap(n.state()); }, take_away::hash{}, no_table{});
        static_cast<void>(search(9, 5));
        BOOST_CHECK_EQUAL(longest, 6);
}

// A ring of states that nobody can leave: walking on forever repeats, so a search that scores repetitions as draws ends.
BOOST_AUTO_TEST_CASE(TerminalCanScoreARepetition)
{
        constexpr auto size = 3;
        auto longest        = 0UZ;
        auto search         = principal_variation_search(ring::transition{.size_of_ring = size}, [](int) -> int { return 1; }, [&](auto const& n) -> std::optional<int> {
                longest = std::max(longest, n.ply());
                return is_repetition(n, [](int) -> bool { return true; }) ? std::optional<int>(draw_value()) : std::nullopt; }, take_away::hash{}, no_table{});
        BOOST_CHECK_EQUAL(search(0, 2 * size).value, draw_value());
        BOOST_CHECK_EQUAL(longest, size);
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
