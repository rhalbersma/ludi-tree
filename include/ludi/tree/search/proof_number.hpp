//          Copyright Rein Halbersma 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_TREE_SEARCH_PROOF_NUMBER_HPP
#define LUDI_TREE_SEARCH_PROOF_NUMBER_HPP

#include <ludi/tree/detail/node.hpp>       // state_hash
#include <ludi/tree/detail/transition.hpp> // transition, transition_action_t, transition_state_t
#include <algorithm>                       // find, max, min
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
                return open == 0 ? 0 : static_cast<std::uint64_t>(max) + (open - 1);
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
// A repetition misses the goal, so a proof holds however its state is reached. A disproof may rest on the states on the way
// down that it repeats, and is then provisional: it holds for that way only. On the way back up the search knows the first of
// these states. Once that is the state itself, every circle closes below it, the goal is missed by going round for ever, and
// the disproof is firm. The table keeps no more than that a disproof is provisional, as on another way down the same states
// are elsewhere or missing: what rests on such an entry stays provisional up to the root.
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
        // The first state on the way down that a disproof repeats, counted from 1 at the root.
        static constexpr auto nowhere = std::numeric_limits<std::size_t>::max(); // it is firm, or there is no disproof
        static constexpr auto unknown = 0UZ;                                     // provisional on another way down

        struct finding
        {
                proof_numbers numbers;
                std::size_t rests_on = nowhere;
        };

        struct child
        {
                state_type state;
                std::uint64_t hash;
                finding found;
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
                std::size_t rests_on    = nowhere;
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
                        return {root.found.numbers, m_nodes};
                }
                auto const numbers = search(root, proof_numbers::infinity, proof_numbers::infinity, stop).numbers;
                return {numbers, m_nodes};
        }

private:
        [[nodiscard]] static constexpr auto capped(std::uint64_t n) noexcept
                -> std::uint32_t
        {
                return static_cast<std::uint32_t>(std::min<std::uint64_t>(n, proof_numbers::infinity - 1));
        }

        [[nodiscard]] static constexpr auto recalled(proof_numbers const& numbers) noexcept
                -> finding
        {
                return {numbers, numbers.is_provisional() ? unknown : nowhere};
        }

        [[nodiscard]] constexpr auto first_sight(state_type s, std::uint64_t hash) const
                -> child
        {
                if (std::optional<bool> const is_proved = m_settled(s); is_proved) {
                        return {std::move(s), hash, {proof_numbers::settled(*is_proved)}, true};
                }
                if (auto const it = std::ranges::find(m_path, hash); it != m_path.end()) {
                        return {std::move(s), hash, {proof_numbers::repeated(), static_cast<std::size_t>(it - m_path.begin()) + 1}, true};
                }
                auto const known = m_table.find(hash);
                auto const found = known ? recalled(*known) : finding(proof_numbers(m_estimate(s)));
                return {std::move(s), hash, found, false};
        }

        [[nodiscard]] static constexpr auto summarize(std::vector<child> const& children, bool proves)
                -> summary
        {
                auto result          = summary();
                auto sum             = std::uint64_t{0};
                auto max             = std::uint32_t{0};
                auto is_out_of_reach = false;   // one child already went the other way for good
                auto first           = nowhere; // of what all children rest on
                auto last            = unknown; // of what each choice that disproves rests on
                for (auto i = 0UZ; i < children.size(); ++i) {
                        auto const& n    = children[i].found.numbers;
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
                        first = std::min(first, children[i].found.rests_on);
                        if (one == 0) {
                                last = std::max(last, children[i].found.rests_on);
                        }
                }
                result.all = is_out_of_reach ? proof_numbers::infinity : capped(Combine::combine(sum, max, result.open));
                if (proves and result.all == 0) {
                        result.rests_on = first;
                } else if (not proves and result.choice == 0) {
                        result.rests_on = last;
                }
                return result;
        }

        // How far the best choice may go before the runner-up gets its turn: a quarter past it, so as not to change too often
        [[nodiscard]] static constexpr auto past(std::uint32_t runner_up) noexcept
                -> std::uint32_t
        {
                return runner_up == proof_numbers::infinity ? runner_up : capped(static_cast<std::uint64_t>(runner_up) + (runner_up / 4) + 1);
        }

        [[nodiscard]] constexpr auto children_of(state_type const& s)
                -> std::vector<child>
        {
                auto children = std::vector<child>();
                children.reserve(m_transition.size(s));
                for (auto const& a : m_transition.actions(s)) {
                        auto next       = m_transition.result(s, a);
                        auto const hash = static_cast<std::uint64_t>(Hash()(next));
                        children.push_back(first_sight(std::move(next), hash));
                }
                return children;
        }

        // What the search below one child found out about the others. What is settled on this way down stays so, and is only
        // given up for what holds on every way.
        constexpr auto recall_others(std::vector<child>& children, child const& searched) const
                -> void
        {
                for (auto& other : children) {
                        if (other.is_final or &other == &searched) {
                                continue;
                        }
                        if (auto const known = m_table.find(other.hash); known and (not other.found.numbers.is_settled() or (known->is_settled() and not known->is_provisional()))) {
                                other.found = recalled(*known);
                        }
                }
        }

        // NOLINTNEXTLINE(misc-no-recursion): a depth-first search recurses once per ply, and repeats no state on the way down
        [[nodiscard]] constexpr auto search(child const& c, std::uint32_t proof_limit, std::uint32_t disproof_limit, auto& stop)
                -> finding
        {
                auto const before = m_nodes++;
                auto const proves = static_cast<bool>(m_proves(c.state));
                m_path.push_back(c.hash);
                auto const here = m_path.size();
                auto children   = children_of(c.state);
                // The limits as the one to move sees them.
                auto const choice_limit = proves ? proof_limit : disproof_limit;
                auto const all_limit    = proves ? disproof_limit : proof_limit;
                auto found              = finding();
                while (true) {
                        auto const now = summarize(children, proves);
                        found.rests_on = now.rests_on >= here ? nowhere : now.rests_on;
                        found.numbers  = proves ? proof_numbers(now.choice, now.all, found.rests_on != nowhere) : proof_numbers(now.all, now.choice, found.rests_on != nowhere);
                        if (found.numbers.is_settled() or now.choice >= choice_limit or now.all >= all_limit or stop(m_nodes)) {
                                break;
                        }
                        auto& next       = children[now.best];
                        auto const own   = proves ? next.found.numbers.disproof() : next.found.numbers.proof();
                        auto const one   = std::max(now.choice + 1, std::min(choice_limit, past(now.runner_up)));
                        auto const every = all_limit == proof_numbers::infinity ? all_limit : std::max(own + 1, capped(Combine::share(all_limit, now.all, own, now.open)));
                        next.found       = search(next, proves ? one : every, proves ? every : one, stop);
                        recall_others(children, next);
                }
                m_path.pop_back();
                m_table.insert(c.hash, found.numbers, m_nodes - before);
                return found;
        }
};

template<class T, class Proves, class Settled, class Estimate, class Hash, class Table>
depth_first_proof_number_search(T, Proves, Settled, Estimate, Hash, Table) -> depth_first_proof_number_search<T, Proves, Settled, Estimate, Hash, Table>;

template<class T, class Proves, class Settled, class Estimate, class Hash, class Table, class Combine>
depth_first_proof_number_search(T, Proves, Settled, Estimate, Hash, Table, Combine) -> depth_first_proof_number_search<T, Proves, Settled, Estimate, Hash, Table, Combine>;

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
                        auto sum          = std::uint64_t{0};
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

template<class T, class Proves, class Settled, class Estimate, class Hash>
proof_number_search(T, Proves, Settled, Estimate, Hash) -> proof_number_search<T, Proves, Settled, Estimate, Hash>;

} // namespace ludi::tree

#endif // LUDI_TREE_SEARCH_PROOF_NUMBER_HPP
