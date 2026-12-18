# Design

## An implicit graph

A board game's states form a graph too large to store: checkers alone has some 5 × 10^20 positions. ludi-tree never holds
that graph. A `transition` generates it, one state's out-edges at a time, as a Boost.Graph `IncidenceGraph` lists a
vertex's out-edges, and the algorithms walk what it generates. A state is a vertex and an action an edge; `actions(s)`
lists the edges out of `s`, and `result(s, a)` names the vertex an edge leads to.

## The names

The names are those of Russell and Norvig's *Artificial Intelligence: A Modern Approach*, which every student of game
search meets first:

| AIMA | ludi-tree |
| :--- | :-------- |
| `ACTIONS(s)` | `t.actions(s)`, with `t.size(s)` and `t.empty(s)` beside it |
| `RESULT(s, a)` | `t.result(s, a)` |
| `TO-MOVE(s)` | `s.to_move()` |
| `IS-TERMINAL(s)` | `g.is_terminal(s)` |
| `UTILITY(s, p)` | `g.utility(s, p)` |
| the initial state | `g.initial()` |
| `NODE`, `EXPAND`, `SOLUTION` | `node`, `expand`, `solution` |

`size` and `empty` are a transition's own, beside `actions`, because a move generator counts a state's moves far more
cheaply than it lists them, and `perft` at the last ply asks only for the count.

## State and action are not concepts

A state and an action are each only `std::regular`: copyable, comparable, default-constructible. A concept of their own
would add no requirement to that, so the requirements sit on the transition that relates them, which is where a user's
type either works with the algorithms or does not.

## Nodes

A `node` owns its state, the action that reached it, a pointer to its parent and its ply from the root. Its parent
outlives it, as a stack frame of a depth-first search outlives the frames above it, so the pointer never dangles in
the searches the library runs, and a node costs no allocation. `node_view` borrows its state and action instead, by pointer
from the frames of a depth-first search that hold them, so walking down copies nothing. `solution` walks the parent pointers up to the root and returns the actions in the
order they were played.
