//          Copyright Rein Halbersma 2010-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_DETAIL_TRANSPOSITION_HPP
#define LUDI_TREE_DETAIL_TRANSPOSITION_HPP

#include <ludi/tree/detail/score.hpp> // is_loss, is_win, loss_ply, win_ply
#include <algorithm>                  // min
#include <concepts>                   // convertible_to
#include <cstddef>                    // size_t
#include <cstdint>                    // int16_t, uint8_t, uint16_t, uint64_t
#include <optional>                   // nullopt, optional
#include <utility>                    // to_underlying

namespace ludi::tree {

// What a search with a window learned of a score: that it is at least a value, at most a value, or the value itself.
enum class bound : std::uint8_t
{
        lower = 1,
        upper = 2,
        exact = 3,
};

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): a window is written alpha before beta
[[nodiscard]] constexpr auto bound_of(int value, int alpha, int beta) noexcept
        -> bound
{
        if (value >= beta) {
                return bound::lower;
        }
        return value <= alpha ? bound::upper : bound::exact;
}

// What a search found out about a state, in four bytes: a score, how it bounds the state's own, the depth searched, and
// the index of the best action. A greater depth is held as the greatest one, and an index that does not fit as none.
class transposition
{
        static constexpr auto field_mask = 127U;
        static constexpr auto field_max  = static_cast<int>(field_mask);

        std::int16_t m_value      = 0;
        std::uint16_t m_bound : 2 = 0;
        std::uint16_t m_depth : 7 = 0;
        std::uint16_t m_index : 7 = field_max;

public:
        [[nodiscard]] transposition() = default;

        // NOLINTNEXTLINE(bugprone-easily-swappable-parameters): the depth and the index follow the order of the members
        [[nodiscard]] constexpr transposition(int value, ludi::tree::bound b, int depth, std::size_t index) noexcept
                : m_value(static_cast<std::int16_t>(value))
                , m_bound(static_cast<std::uint16_t>(std::to_underlying(b) & 3U))
                , m_depth(static_cast<std::uint16_t>(static_cast<unsigned>(std::min(depth, field_max)) & field_mask))
                , m_index(static_cast<std::uint16_t>(std::min(index, static_cast<std::size_t>(field_max)) & field_mask))
        {}

        [[nodiscard]] friend auto operator==(transposition const&, transposition const&) -> bool = default;

        [[nodiscard]] constexpr auto value() const noexcept
                -> int
        {
                return m_value;
        }

        [[nodiscard]] constexpr auto bound() const noexcept
                -> ludi::tree::bound
        {
                return static_cast<ludi::tree::bound>(m_bound);
        }

        [[nodiscard]] constexpr auto depth() const noexcept
                -> int
        {
                return m_depth;
        }

        [[nodiscard]] constexpr auto index() const noexcept
                -> std::optional<std::size_t>
        {
                return m_index == field_max ? std::nullopt : std::optional<std::size_t>(m_index);
        }

        // Whether the state's own score is known to lie outside the window, or on its edge.
        [[nodiscard]] constexpr auto is_cutoff(int alpha, int beta) const noexcept
                -> bool
        {
                return ((m_bound & std::to_underlying(ludi::tree::bound::upper)) != 0 and value() <= alpha) or
                       ((m_bound & std::to_underlying(ludi::tree::bound::lower)) != 0 and beta <= value());
        }

        // What this tells about a search to a depth. A shallower search has still proved a win or a loss, but rules out a
        // faster one only if it went as deep as the win or the loss itself. A score short of those tells nothing.
        [[nodiscard]] constexpr auto to_depth(int depth) const noexcept
                -> transposition
        {
                auto const proves_win  = is_win(value());
                auto const proves_loss = is_loss(value());
                if (this->depth() >= depth or (proves_win and this->depth() >= win_ply(value())) or (proves_loss and this->depth() >= loss_ply(value()))) {
                        return *this;
                }
                auto const proved = (proves_win ? std::to_underlying(ludi::tree::bound::lower) : 0U) | (proves_loss ? std::to_underlying(ludi::tree::bound::upper) : 0U);
                auto result       = *this;
                result.m_bound    = static_cast<std::uint16_t>(m_bound & proved & 3U);
                return result;
        }
};

// Remembers what a search found out about a state, by the state's hash and for as long as it cares to: find may forget
// any state.
template<class Table>
concept transposition_table = requires (Table& table, Table const& view, std::uint64_t hash, transposition const& t) {
        { view.find(hash) } -> std::convertible_to<transposition const*>;
        table.insert(hash, t);
};

} // namespace ludi::tree

#endif // LUDI_TREE_DETAIL_TRANSPOSITION_HPP
