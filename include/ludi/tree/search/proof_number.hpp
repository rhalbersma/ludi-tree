//          Copyright Rein Halbersma 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_SEARCH_PROOF_NUMBER_HPP
#define LUDI_TREE_SEARCH_PROOF_NUMBER_HPP

#include <ludi/tree/detail/node.hpp>       // state_hash
#include <ludi/tree/detail/transition.hpp> // transition, transition_action_t, transition_state_t
#include <algorithm>                       // contains, max, min
#include <concepts>                        // convertible_to, predicate
#include <cstddef>                         // size_t
#include <cstdint>                         // uint32_t, uint64_t
#include <limits>                          // numeric_limits
#include <optional>                        // optional
#include <type_traits>                     // invoke_result_t
#include <utility>                         // move
#include <vector>                          // vector

namespace ludi::tree {

// How far a goal is from being proved and from being disproved in a state: each number is an estimate of the least number
// of open states that would settle it that way, 0 once it is settled, and infinite once it is settled the other way.
// https://www.chessprogramming.org/Proof-Number_Search
class proof_numbers
{
        std::uint32_t m_proof    = 1;
        std::uint32_t m_disproof = 1;
        bool m_provisional       = false; // a disproof that rests on a repetition, so on the way to the state

public:
        static constexpr auto infinity = std::numeric_limits<std::uint32_t>::max();

        // An open state, at first sight.
        [[nodiscard]] proof_numbers() = default;

        // NOLINTNEXTLINE(bugprone-easily-swappable-parameters): a proof number is written before a disproof number
        [[nodiscard]] constexpr proof_numbers(std::uint32_t proof, std::uint32_t disproof, bool provisional = false) noexcept
                : m_proof(proof)
                , m_disproof(disproof)
                , m_provisional(provisional)
        {}

        [[nodiscard]] friend auto operator==(proof_numbers const&, proof_numbers const&) -> bool = default;

        [[nodiscard]] static constexpr auto settled(bool is_proved) noexcept
                -> proof_numbers
        {
                return is_proved ? proof_numbers(0, infinity) : proof_numbers(infinity, 0);
        }

        // A state that occurred before on the way to it: no proof, though another way to it may have one.
        [[nodiscard]] static constexpr auto repeated() noexcept
                -> proof_numbers
        {
                return {infinity, 0, true};
        }

        [[nodiscard]] constexpr auto proof() const noexcept
                -> std::uint32_t
        {
                return m_proof;
        }

        [[nodiscard]] constexpr auto disproof() const noexcept
                -> std::uint32_t
        {
                return m_disproof;
        }

        [[nodiscard]] constexpr auto is_proved() const noexcept
                -> bool
        {
                return m_proof == 0;
        }

        [[nodiscard]] constexpr auto is_disproved() const noexcept
                -> bool
        {
                return m_disproof == 0;
        }

        [[nodiscard]] constexpr auto is_settled() const noexcept
                -> bool
        {
                return is_proved() or is_disproved();
        }

        [[nodiscard]] constexpr auto is_provisional() const noexcept
                -> bool
        {
                return m_provisional;
        }
};

// The effort of settling all children: the sum of theirs, as Allis defined it. A state that several actions lead to
// counts once for each, so where many lines transpose the sums grow without bound.
struct sum_of_efforts
{
        [[nodiscard]] static constexpr auto combine(std::uint64_t sum, std::uint32_t /* max */, std::size_t /* open */) noexcept
                -> std::uint64_t
        {
                return sum;
        }

        // What one child may cost when all together may cost a limit.
        [[nodiscard]] static constexpr auto share(std::uint64_t limit, std::uint64_t combined, std::uint32_t own, std::size_t /* open */) noexcept
                -> std::uint64_t
        {
                return limit - (combined - own);
        }
};

// The effort of settling all children: that of the hardest, and one for each other child that is open.
// https://www.chessprogramming.org/Proof-Number_Search (weak proof-number search)
struct greatest_effort
{
        [[nodiscard]] static constexpr auto combine(std::uint64_t /* sum */, std::uint32_t max, std::size_t open) noexcept
                -> std::uint64_t
        {
                return open == 0 ? 0 : std::uint64_t(max) + (open - 1);
        }

        [[nodiscard]] static constexpr auto share(std::uint64_t limit, std::uint64_t /* combined */, std::uint32_t /* own */, std::size_t open) noexcept
                -> std::uint64_t
        {
                return limit - std::min<std::uint64_t>(limit, open - 1);
        }
};

// Remembers the proof numbers of a state, by its hash and for as long as it cares to; the work is the number of states
// that were searched for them.
template<class Table>
concept proof_table = requires (Table& table, Table const& view, std::uint64_t hash, proof_numbers const& p, std::size_t work) {
        { view.find(hash) } -> std::convertible_to<std::optional<proof_numbers>>;
        table.insert(hash, p, work);
};

struct proof_result
{
        proof_numbers numbers;
        std::size_t nodes = 0;
};

// Depth-first proof-number search: it goes down to the state that settles the root with the least effort, and stays below
// a state for as long as the best way down leads through it. Its memory is the table, which may forget.
// A. Nagai, Df-pn Algorithm for Searching AND/OR Trees and Its Applications, 2002
//
// Proves tells whether the one to move in a state is the one who has to reach the goal: one action that does is enough
// there, and elsewhere every action has to. Settled says whether the goal is reached or missed in a state, by
// std::nullopt while neither is so; it has to settle every state without actions. Estimate gives the numbers of an open
// state at first sight. Hash names a state to the table and to the test for repetitions.
//
// A repetition misses the goal, so a proof holds however its state is reached. A disproof may hold for one way to the state
// only, and is then provisional.
template<transition T, class Proves, class Settled, class Estimate, state_hash<transition_state_t<T>> Hash, proof_table Table, class Combine = greatest_effort>
        requires std::predicate<Proves const&, transition_state_t<T> const&> and
                 std::convertible_to<std::invoke_result_t<Settled const&, transition_state_t<T> const&>, std::optional<bool>> and
                 std::convertible_to<std::invoke_result_t<Estimate const&, transition_state_t<T> const&>, proof_numbers>
class depth_first_proof_number_search
{
public:
        using state_type  = transition_state_t<T>;
        using action_type = transition_action_t<T>;

private:
        struct child
        {
                state_type state;
                std::uint64_t hash;
                proof_numbers numbers;
                bool is_final; // nothing the search does changes it
        };

        // The children's numbers seen by the one to move: the choice is what one of them has to cost, all what they cost together.
        struct summary
        {
                std::size_t best        = 0;
                std::uint32_t choice    = proof_numbers::infinity;
                std::uint32_t runner_up = proof_numbers::infinity;
                std::uint32_t all       = 0;
                std::size_t open        = 0;
                bool is_provisional     = false;
        };

        T m_transition;
        Proves m_proves;
        Settled m_settled;
        Estimate m_estimate;
        Table m_table;
        std::vector<std::uint64_t> m_path;
        std::size_t m_nodes = 0;

public:
        [[nodiscard]] constexpr depth_first_proof_number_search(T t, Proves p, Settled s, Estimate e, Hash /* hash */, Table table, Combine /* combine */ = {})
                : m_transition(std::move(t))
                , m_proves(std::move(p))
                , m_settled(std::move(s))
                , m_estimate(std::move(e))
                , m_table(std::move(table))
        {}

        [[nodiscard]] constexpr auto table() const noexcept
                -> Table const&
        {
                return m_table;
        }

        // Searches until the state is settled, or until stop(n) after n states. What it learned stays in the table.
        template<std::predicate<std::size_t> Stop>
        [[nodiscard]] constexpr auto operator()(state_type const& s, Stop stop)
                -> proof_result
        {
                m_nodes = 0;
                m_path.clear();
                auto const root = first_sight(s, Hash()(s));
                if (root.is_final) {
                        return {root.numbers, m_nodes};
                }
                return {search(root, proof_numbers::infinity, proof_numbers::infinity, stop), m_nodes};
        }

private:
        [[nodiscard]] static constexpr auto capped(std::uint64_t n) noexcept
                -> std::uint32_t
        {
                return static_cast<std::uint32_t>(std::min<std::uint64_t>(n, proof_numbers::infinity - 1));
        }

        [[nodiscard]] constexpr auto first_sight(state_type s, std::uint64_t hash) const
                -> child
        {
                if (std::optional<bool> const is_proved = m_settled(s); is_proved) {
                        return {std::move(s), hash, proof_numbers::settled(*is_proved), true};
                }
                if (std::ranges::contains(m_path, hash)) {
                        return {std::move(s), hash, proof_numbers::repeated(), true};
                }
                auto const known   = m_table.find(hash);
                auto const numbers = known ? *known : proof_numbers(m_estimate(s));
                return {std::move(s), hash, numbers, false};
        }

        [[nodiscard]] static constexpr auto summarize(std::vector<child> const& children, bool proves)
                -> summary
        {
                auto result           = summary();
                auto sum              = std::uint64_t(0);
                auto max              = std::uint32_t(0);
                auto is_out_of_reach  = false; // one child already went the other way for good
                auto any_provisional  = false;
                auto has_firm_choice  = false;
                for (auto i = 0UZ; i < children.size(); ++i) {
                        auto const& n    = children[i].numbers;
                        auto const one   = proves ? n.proof() : n.disproof();
                        auto const every = proves ? n.disproof() : n.proof();
                        if (one < result.choice) {
                                result.runner_up = result.choice;
                                result.choice    = one;
                                result.best      = i;
                        } else {
                                result.runner_up = std::min(result.runner_up, one);
                        }
                        is_out_of_reach = is_out_of_reach or every == proof_numbers::infinity;
                        if (every != 0 and every != proof_numbers::infinity) {
                                sum += every;
                                max = std::max(max, every);
                                ++result.open;
                        }
                        any_provisional = any_provisional or n.is_provisional();
                        has_firm_choice = has_firm_choice or (one == 0 and not n.is_provisional());
                }
                result.all            = is_out_of_reach ? proof_numbers::infinity : capped(Combine::combine(sum, max, result.open));
                result.is_provisional = proves ? result.all == 0 and any_provisional : result.choice == 0 and not has_firm_choice;
                return result;
        }

        // NOLINTNEXTLINE(misc-no-recursion): a depth-first search recurses once per ply, and repeats no state on the way down
        [[nodiscard]] constexpr auto search(child const& c, std::uint32_t proof_limit, std::uint32_t disproof_limit, auto& stop)
                -> proof_numbers
        {
                auto const before = m_nodes++;
                auto const proves = static_cast<bool>(m_proves(c.state));
                m_path.push_back(c.hash);
                auto children = std::vector<child>();
                children.reserve(m_transition.size(c.state));
                for (auto const& a : m_transition.actions(c.state)) {
                        auto s          = m_transition.result(c.state, a);
                        auto const hash = std::uint64_t(Hash()(s));
                        children.push_back(first_sight(std::move(s), hash));
                }
                // The limits as the one to move sees them.
                auto const choice_limit = proves ? proof_limit : disproof_limit;
                auto const all_limit    = proves ? disproof_limit : proof_limit;
                auto numbers            = proof_numbers();
                while (true) {
                        auto const now = summarize(children, proves);
                        numbers        = proves ? proof_numbers(now.choice, now.all, now.is_provisional) : proof_numbers(now.all, now.choice, now.is_provisional);
                        if (numbers.is_settled() or now.choice >= choice_limit or now.all >= all_limit or stop(m_nodes)) {
                                break;
                        }
                        auto& next       = children[now.best];
                        auto const own   = proves ? next.numbers.disproof() : next.numbers.proof();
                        auto const one   = std::max(now.choice + 1, std::min(choice_limit, now.runner_up == proof_numbers::infinity ? now.runner_up : capped(std::uint64_t(now.runner_up) + now.runner_up / 4 + 1)));
                        auto const every = all_limit == proof_numbers::infinity ? all_limit : std::max(own + 1, capped(Combine::share(all_limit, now.all, own, now.open)));
                        next.numbers     = search(next, proves ? one : every, proves ? every : one, stop);
                        // What the search below found out about the others.
                        for (auto& other : children) {
                                if (not other.is_final and &other != &next) {
                                        other.numbers = m_table.find(other.hash).value_or(other.numbers);
                                }
                        }
                }
                m_path.pop_back();
                m_table.insert(c.hash, numbers, m_nodes - before);
                return numbers;
        }
};

// The best-first original, which keeps the whole tree: for goals that few states settle, and to check the other by.
// L.V. Allis, M. van der Meulen and H.J. van den Herik, Proof-Number Search, 1994
template<transition T, class Proves, class Settled, class Estimate, state_hash<transition_state_t<T>> Hash>
        requires std::predicate<Proves const&, transition_state_t<T> const&> and
                 std::convertible_to<std::invoke_result_t<Settled const&, transition_state_t<T> const&>, std::optional<bool>> and
                 std::convertible_to<std::invoke_result_t<Estimate const&, transition_state_t<T> const&>, proof_numbers>
class proof_number_search
{
public:
        using state_type  = transition_state_t<T>;
        using action_type = transition_action_t<T>;

private:
        static constexpr auto none = std::numeric_limits<std::size_t>::max();

        struct vertex
        {
                state_type state;
                std::uint64_t hash       = 0;
                std::size_t parent       = none;
                std::size_t first_child  = 0;
                std::size_t num_children = 0;
                proof_numbers numbers;
        };

        T m_transition;
        Proves m_proves;
        Settled m_settled;
        Estimate m_estimate;
        std::vector<vertex> m_tree;

public:
        [[nodiscard]] constexpr proof_number_search(T t, Proves p, Settled s, Estimate e, Hash /* hash */)
                : m_transition(std::move(t))
                , m_proves(std::move(p))
                , m_settled(std::move(s))
                , m_estimate(std::move(e))
        {}

        // Searches until the state is settled, or until stop(n) with n states in the tree.
        template<std::predicate<std::size_t> Stop>
        [[nodiscard]] constexpr auto operator()(state_type const& s, Stop stop)
                -> proof_result
        {
                m_tree.clear();
                add(s, none);
                while (not m_tree.front().numbers.is_settled() and not stop(m_tree.size())) {
                        auto const leaf = most_proving();
                        expand(leaf);
                        update(leaf);
                }
                return {m_tree.front().numbers, m_tree.size()};
        }

private:
        constexpr void add(state_type s, std::size_t parent)
        {
                auto const hash    = std::uint64_t(Hash()(s));
                auto const numbers = [&] -> proof_numbers {
                        if (std::optional<bool> const is_proved = m_settled(s); is_proved) {
                                return proof_numbers::settled(*is_proved);
                        }
                        for (auto i = parent; i != none; i = m_tree[i].parent) {
                                if (m_tree[i].hash == hash) {
                                        return proof_numbers::settled(false);
                                }
                        }
                        return m_estimate(s);
                }();
                m_tree.push_back({std::move(s), hash, parent, 0, 0, numbers});
        }

        [[nodiscard]] constexpr auto effort_of_choice(std::size_t i, bool proves) const
                -> std::uint32_t
        {
                return proves ? m_tree[i].numbers.proof() : m_tree[i].numbers.disproof();
        }

        [[nodiscard]] constexpr auto most_proving() const
                -> std::size_t
        {
                auto i = 0UZ;
                while (m_tree[i].num_children != 0) {
                        auto const& v     = m_tree[i];
                        auto const proves = static_cast<bool>(m_proves(v.state));
                        auto best         = v.first_child;
                        for (auto j = v.first_child; j < v.first_child + v.num_children; ++j) {
                                if (effort_of_choice(j, proves) < effort_of_choice(best, proves)) {
                                        best = j;
                                }
                        }
                        i = best;
                }
                return i;
        }

        constexpr void expand(std::size_t leaf)
        {
                auto const state         = m_tree[leaf].state;
                m_tree[leaf].first_child = m_tree.size();
                for (auto const& a : m_transition.actions(state)) {
                        add(m_transition.result(state, a), leaf);
                }
                m_tree[leaf].num_children = m_tree.size() - m_tree[leaf].first_child;
        }

        // From a state that was expanded up to the first ancestor whose numbers stay as they were.
        constexpr void update(std::size_t i)
        {
                for (; i != none; i = m_tree[i].parent) {
                        auto& v           = m_tree[i];
                        auto const proves = static_cast<bool>(m_proves(v.state));
                        auto choice       = proof_numbers::infinity;
                        auto sum          = std::uint64_t(0);
                        auto is_infinite  = false;
                        for (auto j = v.first_child; j < v.first_child + v.num_children; ++j) {
                                choice           = std::min(choice, effort_of_choice(j, proves));
                                auto const other = effort_of_choice(j, not proves);
                                is_infinite      = is_infinite or other == proof_numbers::infinity;
                                sum += other;
                        }
                        auto const all     = is_infinite ? proof_numbers::infinity : static_cast<std::uint32_t>(std::min<std::uint64_t>(sum, proof_numbers::infinity - 1));
                        auto const numbers = proves ? proof_numbers(choice, all) : proof_numbers(all, choice);
                        if (numbers == v.numbers) {
                                return;
                        }
                        v.numbers = numbers;
                }
        }
};

} // namespace ludi::tree

#endif // LUDI_TREE_SEARCH_PROOF_NUMBER_HPP
