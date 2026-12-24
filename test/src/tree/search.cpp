//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/tree/search.hpp>     // draw_value, loss_value, principal_variation_search, transposition, win_value
#include <test/games/take_away.hpp> // hash, transition
#include <boost/test/unit_test.hpp> // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL
#include <cstdint>                  // uint64_t
#include <optional>                 // nullopt, optional

using namespace games;

BOOST_AUTO_TEST_SUITE(Tree)
BOOST_AUTO_TEST_SUITE(Search)

namespace {

// Remembers the last state it was given: the root, once a search is done.
class last_table
{
        std::uint64_t m_hash = 0;
        std::optional<ludi::tree::transposition> m_entry;

public:
        [[nodiscard]] auto find(std::uint64_t hash) const noexcept
                -> ludi::tree::transposition const*
        {
                return m_entry and hash == m_hash ? &*m_entry : nullptr;
        }

        void insert(std::uint64_t hash, ludi::tree::transposition const& entry) noexcept
        {
                m_hash  = hash;
                m_entry = entry;
        }
};

} // namespace

// The search scores a heap that one action takes away as a win at one ply, and its table holds that score.
BOOST_AUTO_TEST_CASE(TheTableHoldsTheScoreOfTheRoot)
{
        constexpr auto heap = 3;
        auto search         = ludi::tree::principal_variation_search(
                take_away::transition{},
                [](int) -> int { return ludi::tree::draw_value(); },
                [](auto const& n) -> std::optional<int> { return n.state() == 0 ? std::optional<int>(ludi::tree::loss_value(0)) : std::nullopt; },
                take_away::hash{},
                last_table{}
        );
        auto const found = search(heap, heap);
        BOOST_CHECK_EQUAL(found.value, ludi::tree::win_value(1));
        BOOST_CHECK_EQUAL(found.actions.size(), 1);
        auto const* const entry = search.table().find(heap);
        BOOST_CHECK(entry != nullptr and entry->value() == found.value);
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
