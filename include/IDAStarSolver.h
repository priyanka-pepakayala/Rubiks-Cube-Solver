// IDAStarSolver.h
//
// IDA* (Iterative Deepening A*), the project's primary solver.
//
// A* vs IDA* vs IDDFS:
//   * A* keeps an open list (priority queue) of every frontier node ordered
//     by f = g + h, plus a closed set, so it never re-expands a node -- but
//     it must store the *entire* explored frontier in memory, which is
//     infeasible for a search space this large (the cube has roughly
//     4.3 * 10^19 reachable states).
//   * IDDFS (see IDDFSolver.h) uses O(depth) memory but has no heuristic,
//     so it explores every legal branch with equal priority.
//   * IDA* combines both ideas: like IDDFS it is a depth-first search using
//     O(depth) memory (just the current path on the call stack), but
//     instead of bounding by depth it bounds by f = g + h and increases
//     that bound between iterations. Branches whose f exceeds the current
//     threshold are cut immediately, so -- unlike IDDFS -- the search
//     actively avoids states the heuristic says are far from solved. This
//     is Korf's classic 1985 formulation, and the reason it fits the cube
//     so well is exactly this pairing of A*-quality pruning with DFS-level
//     memory use.
//
// f(n) = g(n) + h(n):
//   g(n) = number of moves played so far on this path (the path is the
//          call stack, so g is just the recursion depth).
//   h(n) = heuristic.h(cube) from Heuristic.h, an admissible lower bound on
//          the number of moves still required.
//
// Because h is admissible, IDA* is guaranteed to return a solution whose
// length equals the *optimal* solution length for whatever threshold it
// terminates on -- it never returns a longer solution than necessary.

#pragma once
#include "Solver.h"
#include <chrono>

namespace rcs {

class IDAStarSolver : public Solver {
public:
    std::string name() const override { return "IDA*"; }
    // maxLimit here bounds the f-threshold IDA* is willing to grow to.
    SolveResult solve(const Cube& start, int maxLimit) override;

private:
    // Returns the minimum f-value found beyond `threshold` if no solution
    // was found (used to pick the next threshold), or -1 if solved.
    int search(Cube& cube, int g, int threshold, bool hasPrev, Move prev,
               std::vector<Move>& path, SolveStats& stats);
};

} // namespace rcs
