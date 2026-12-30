// IDDFSolver.h
//
// Baseline uninformed search: Iterative Deepening Depth-First Search.
//
// Why IDDFS instead of plain BFS or plain DFS?
//   * Plain DFS has no depth bound, so on a graph with cycles (the cube's
//     move graph has plenty -- e.g. any move followed later by its
//     inverse) it can wander arbitrarily deep instead of finding the short
//     solution that is actually available.
//   * Plain BFS finds the optimal (shortest) solution but must keep an
//     entire frontier of states in memory. At branching factor ~13 that is
//     13^d states at depth d -- for d = 8 that is already ~8*10^8 states,
//     which is infeasible to store.
//   * IDDFS re-runs a depth-limited DFS for limit = 0, 1, 2, ... until a
//     solution is found. It re-visits shallow nodes on every iteration, but
//     because the search tree's node count is dominated by its deepest
//     level (geometric growth), the wasted work is a small constant factor
//     -- while memory use stays O(depth), exactly like DFS.
//
// Limitation (this is intentional -- it is the whole point of contrasting
// this baseline with IDA* below): IDDFS has no notion of "how close am I to
// solved", so it explores every pruned-legal branch blindly. Because the
// cube's branching factor after pruning is still ~13, this becomes
// impractical past a search depth of roughly 7-8 moves -- see
// benchmarks/benchmark.cpp for actual measured numbers.

#pragma once
#include "Solver.h"
#include <chrono>

namespace rcs {

class IDDFSolver : public Solver {
public:
    std::string name() const override { return "IDDFS"; }
    SolveResult solve(const Cube& start, int maxDepth) override;

private:
    bool dfs(Cube& cube, int depth, int limit, bool hasPrev, Move prev,
             std::vector<Move>& path, SolveStats& stats);
};

} // namespace rcs
