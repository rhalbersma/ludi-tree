//          Copyright Rein Halbersma 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/search/proof_number.hpp> // depth_first_proof_number_search, proof_number_search, proof_numbers, sum_of_efforts
#include <test/games/connect_four.hpp>       // state, transition, zobrist
#include <test/games/ring.hpp>               // transition
#include <test/games/take_away.hpp>          // hash, transition
#include <boost/test/unit_test.hpp>          // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL
#include <algorithm>                         // all_of, any_of
#include <cstddef>                           // size_t
#include <cstdint>                           // uint64_t
#include <map>                               // map
#include <optional>                          // nullopt, optional
#include <random>                            // mt19937
#include <ranges>                            // iota
#include <vector>                            // vector

using namespace games;
using namespace ludi::tree;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Search)
BOOST_AUTO_TEST_SUITE(ProofNumber)

namespace {

// Remembers every state, or forgets all but a few.
class map_table
{
        std::map<std::uint64_t, proof_numbers> m_map;
        std::size_t m_room;

public:
        [[nodiscard]] explicit map_table(std::size_t room = 1'000'000)
                : m_room(room)
        {}

        [[nodiscard]] auto find(std::uint64_t hash) const
                -> std::optional<proof_numbers>
        {
                auto const it = m_map.find(hash);
                return it != m_map.end() ? std::optional<proof_numbers>(it->second) : std::nullopt;
        }

        void insert(std::uint64_t hash, proof_numbers const& p, std::size_t /* work */)
        {
                if (m_map.size() >= m_room) {
                        m_map.clear();
                }
                m_map.insert_or_assign(hash, p);
        }
};

constexpr auto estimate = [](auto const&) -> proof_numbers { return {}; };
constexpr auto after    = [](std::size_t limit) -> auto { return [=](std::size_t n) -> bool { return n >= limit; }; };

// Taking from a heap, with whose turn it is in the lowest bit of the state.
struct turns
{
        using state_type  = int;
        using action_type = int;

        [[nodiscard]] static auto actions(int s)
        {
                return take_away::transition::actions(s / 2);
        }

        [[nodiscard]] static auto size(int s) -> std::size_t
        {
                return take_away::transition::size(s / 2);
        }

        [[nodiscard]] static auto empty(int s) -> bool
        {
                return take_away::transition::empty(s / 2);
        }

        [[nodiscard]] static auto result(int s, int a) -> int
        {
                return s - (2 * a) + (s % 2 == 0 ? 1 : -1);
        }
};

// States numbered from 0 up, each with a few actions to any other: full of circles, and of ways to one state.
struct graph
{
        using state_type  = int;
        using action_type = int;

        std::vector<std::vector<int>> edges;

        [[nodiscard]] auto actions(int s) const -> std::vector<int> const&
        {
                return edges[static_cast<std::size_t>(s)];
        }

        [[nodiscard]] auto size(int s) const -> std::size_t
        {
                return actions(s).size();
        }

        [[nodiscard]] auto empty(int s) const -> bool
        {
                return actions(s).empty();
        }

        [[nodiscard]] static auto result(int /* s */, int a) -> int
        {
                return a;
        }
};

// Four ends, the first two of them won, and states with up to three actions to any other
[[nodiscard]] auto random_graph(int size, std::mt19937& gen)
        -> graph
{
        auto g = graph{.edges = std::vector<std::vector<int>>(static_cast<std::size_t>(size))};
        for (auto const s : std::views::iota(4, size)) {
                for ([[maybe_unused]] auto const a : std::views::iota(0, 1 + static_cast<int>(gen() % 3))) {
                        g.edges[static_cast<std::size_t>(s)].push_back(static_cast<int>(gen() % static_cast<unsigned>(size)));
                }
        }
        return g;
}

// The states from which the end is won, whatever the other does: worked out backwards from the ends
[[nodiscard]] auto wins(graph const& g, auto proves)
        -> std::vector<bool>
{
        auto win = std::vector<bool>(g.edges.size(), false);
        win[0] = win[1]   = true;
        auto const is_won = [&](int c) -> bool { return win[static_cast<std::size_t>(c)]; };
        for (auto changed = true; changed;) {
                changed = false;
                for (auto const s : std::views::iota(4, static_cast<int>(g.edges.size()))) {
                        auto const& e = g.actions(s);
                        if (not is_won(s) and (proves(s) ? std::ranges::any_of(e, is_won) : std::ranges::all_of(e, is_won))) {
                                win[static_cast<std::size_t>(s)] = changed = true;
                        }
                }
        }
        return win;
}

} // namespace

BOOST_AUTO_TEST_CASE(TakeAwayIsLostOnMultiplesOfFour)
{
        // The state is the heap and whose turn it is: who faces an empty heap has lost.
        for (auto const heap : std::views::iota(0, 21)) {
                auto const start   = 2 * heap;
                auto const t       = turns{};
                auto const proves  = [](int s) -> bool { return s % 2 == 0; };
                auto const settled = [](int s) -> std::optional<bool> { return turns::empty(s) ? std::optional<bool>(s == 1) : std::nullopt; };
                auto df            = depth_first_proof_number_search(t, proves, settled, estimate, take_away::hash{}, map_table());
                auto weak          = depth_first_proof_number_search(t, proves, settled, estimate, take_away::hash{}, map_table(), sum_of_efforts{});
                auto best          = proof_number_search(t, proves, settled, estimate, take_away::hash{});
                BOOST_CHECK_EQUAL(df(start, after(100'000)).numbers.is_proved(), heap % 4 != 0);
                BOOST_CHECK_EQUAL(weak(start, after(100'000)).numbers.is_disproved(), heap % 4 == 0);
                if (heap < 13) {
                        BOOST_CHECK_EQUAL(best(start, after(1'000'000)).numbers.is_proved(), heap % 4 != 0);
                }
        }
}

// Two discs in the middle with both sides open: a third makes a double threat.
BOOST_AUTO_TEST_CASE(ConnectFourProvesADoubleThreat)
{
        auto const t = connect_four::transition{};
        auto start   = connect_four::state{};
        for (auto const file : {3, 3, 2, 2}) {
                start = t.result(start, file);
        }
        auto const us      = start.to_move();
        auto const proves  = [=](auto const& s) -> bool { return s.to_move() == us; };
        auto const settled = [=](auto const& s) -> std::optional<bool> {
                if (s.line_of_four) {
                        return s.to_move() != us;
                }
                return connect_four::transition{}.empty(s) ? std::optional<bool>(false) : std::nullopt;
        };
        BOOST_CHECK(depth_first_proof_number_search(t, proves, settled, estimate, connect_four::zobrist{}, map_table())(start, after(100'000)).numbers.is_proved());
        BOOST_CHECK(proof_number_search(t, proves, settled, estimate, connect_four::zobrist{})(start, after(100'000)).numbers.is_proved());
}

// Walking round a ring proves nothing. The search knows that for good where the circle closes, and elsewhere on the ring only
// for having come from there.
BOOST_AUTO_TEST_CASE(ARepetitionIsAProvisionalDisproofUntilItsCircleCloses)
{
        auto const never = [](int) -> std::optional<bool> { return std::nullopt; };
        auto search      = depth_first_proof_number_search(ring::transition{.size_of_ring = 3}, [](int) -> bool { return true; }, never, estimate, take_away::hash{}, map_table());
        BOOST_CHECK(search(0, after(1'000)).numbers == proof_numbers::settled(false));
        for (auto const s : {1, 2}) {
                BOOST_CHECK(search.table().find(take_away::hash{}(s)) == proof_numbers::repeated());
        }
        // From elsewhere it leans on what it remembers, of which it no longer knows where the circle closes.
        auto const found = search(1, after(1'000));
        BOOST_CHECK(found.numbers.is_disproved());
        BOOST_CHECK(found.numbers.is_provisional());
}

// A start that is settled needs no search, and a best-first search can be stopped as well.
BOOST_AUTO_TEST_CASE(AStartMayBeSettledAndASearchStopped)
{
        auto const t       = take_away::transition{};
        auto const proves  = [](int) -> bool { return false; };
        auto const settled = [](int s) -> std::optional<bool> { return s == 0 ? std::optional<bool>(true) : std::nullopt; };
        auto df            = depth_first_proof_number_search(t, proves, settled, estimate, take_away::hash{}, map_table());
        auto best          = proof_number_search(t, proves, settled, estimate, take_away::hash{});
        BOOST_CHECK(df(0, after(100)).numbers.is_proved());
        BOOST_CHECK(best(0, after(100)).numbers.is_proved());
        BOOST_CHECK(not best(40, after(3)).numbers.is_settled());
}

// Stopped before the end, a search leaves the state open and goes on from what its table remembers.
BOOST_AUTO_TEST_CASE(ASearchThatIsStoppedGoesOn)
{
        auto const t       = take_away::transition{};
        auto const settled = [](int s) -> std::optional<bool> { return s == 0 ? std::optional<bool>(true) : std::nullopt; };
        auto search        = depth_first_proof_number_search(t, [](int) -> bool { return false; }, settled, estimate, take_away::hash{}, map_table());
        BOOST_CHECK(not search(40, after(3)).numbers.is_settled());
        BOOST_CHECK(search(40, after(100'000)).numbers.is_proved());
}

// Against the truth on random graphs, worked out backwards from the ends. Every proof has to be one, and every firm
// disproof, of the start and of every state in the table, also when that forgets most of what it is told; and the original
// finds whatever there is to prove.
BOOST_AUTO_TEST_CASE(NeitherProvesNorDisprovesWhatIsNotSo)
{
        constexpr auto size  = 24;
        auto gen             = std::mt19937(1); // NOLINT(cert-msc32-c,cert-msc51-cpp,bugprone-random-generator-seed): the same graphs every run
        auto num_wins        = 0;
        auto num_proofs      = 0;
        auto num_firm        = 0;
        auto num_provisional = 0;
        for ([[maybe_unused]] auto const round : std::views::iota(0, 2'000)) {
                auto const g       = random_graph(size, gen);
                auto const proves  = [](int s) -> bool { return s % 2 == 0; };
                auto const settled = [&](int s) -> std::optional<bool> { return g.empty(s) ? std::optional<bool>(s < 2) : std::nullopt; };
                auto const win     = wins(g, proves);
                auto const start   = size - 1 - static_cast<int>(gen() % 2);
                auto const is_won  = static_cast<bool>(win[static_cast<std::size_t>(start)]);
                num_wins += static_cast<int>(is_won);
                auto const is_so = [&](proof_numbers const& p, int s) -> bool {
                        return not p.is_settled() or p.is_provisional() or p.is_proved() == win[static_cast<std::size_t>(s)];
                };
                auto const check = [&](auto search) {
                        auto const p = search(start, after(20'000)).numbers;
                        BOOST_CHECK(is_so(p, start));
                        BOOST_CHECK(std::ranges::all_of(std::views::iota(4, size), [&](int s) -> bool { return is_so(search.table().find(take_away::hash{}(s)).value_or(proof_numbers()), s); }));
                        num_proofs += static_cast<int>(p.is_proved());
                        num_firm += static_cast<int>(p.is_disproved() and not p.is_provisional());
                        num_provisional += static_cast<int>(p.is_provisional());
                };
                // Room for 12 also makes a search find that the table no longer knows what it once settled.
                for (auto const room : {1'000'000UZ, 12UZ, 4UZ}) {
                        check(depth_first_proof_number_search(g, proves, settled, estimate, take_away::hash{}, map_table(room)));
                        check(depth_first_proof_number_search(g, proves, settled, estimate, take_away::hash{}, map_table(room), sum_of_efforts{}));
                }
                auto const best = proof_number_search(g, proves, settled, estimate, take_away::hash{})(start, after(200'000)).numbers;
                BOOST_CHECK(not best.is_settled() or best.is_proved() == is_won);
        }
        BOOST_TEST_MESSAGE("wins " << num_wins << ", proofs by 6 searches " << num_proofs << ", firm disproofs " << num_firm << ", provisional " << num_provisional);
        BOOST_CHECK(num_wins > 200);
        BOOST_CHECK(num_proofs > 5 * num_wins);
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
