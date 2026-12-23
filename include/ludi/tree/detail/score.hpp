//          Copyright Rein Halbersma 2010-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_DETAIL_SCORE_HPP
#define LUDI_TREE_DETAIL_SCORE_HPP

#include <cstdint> // int16_t
#include <limits>  // numeric_limits

namespace ludi::tree {

// A score is an int for the side to move: a loss in n plies counts up from the least finite one, a win in n plies counts
// down from the greatest, and an evaluation lies between the two.
inline constexpr auto max_mate_ply = 255;

[[nodiscard]] constexpr auto infinity() noexcept
        -> int
{
        return std::numeric_limits<std::int16_t>::max();
}

[[nodiscard]] constexpr auto draw_value() noexcept
        -> int
{
        return 0;
}

[[nodiscard]] constexpr auto loss_value(int ply) noexcept
        -> int
{
        return ply + 1 - infinity();
}

[[nodiscard]] constexpr auto win_value(int ply) noexcept
        -> int
{
        return -loss_value(ply);
}

// The plies to a loss or a win, from its score.
[[nodiscard]] constexpr auto loss_ply(int value) noexcept
        -> int
{
        return value - loss_value(0);
}

[[nodiscard]] constexpr auto win_ply(int value) noexcept
        -> int
{
        return win_value(0) - value;
}

[[nodiscard]] constexpr auto is_finite(int value) noexcept
        -> bool
{
        return -infinity() < value and value < infinity();
}

[[nodiscard]] constexpr auto is_loss(int value) noexcept
        -> bool
{
        return loss_value(0) <= value and value < loss_value(max_mate_ply);
}

[[nodiscard]] constexpr auto is_win(int value) noexcept
        -> bool
{
        return is_loss(-value);
}

[[nodiscard]] constexpr auto is_mate(int value) noexcept
        -> bool
{
        return is_loss(value) or is_win(value);
}

// A score as the ply before sees it: a loss or a win is one ply further away, any other score is the same.
[[nodiscard]] constexpr auto squeeze(int value) noexcept
        -> int
{
        return value + static_cast<int>(is_loss(value)) - static_cast<int>(is_win(value));
}

// A score as the ply after sees it: a loss or a win is one ply nearer, any other score is the same.
[[nodiscard]] constexpr auto stretch(int value) noexcept
        -> int
{
        return value - static_cast<int>(is_loss(value)) + static_cast<int>(is_win(value));
}

} // namespace ludi::tree

#endif // LUDI_TREE_DETAIL_SCORE_HPP
