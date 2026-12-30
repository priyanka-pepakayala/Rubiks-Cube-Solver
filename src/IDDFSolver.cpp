#include "IDDFSolver.h"

namespace rcs {

bool IDDFSolver::dfs(Cube& cube, int depth, int limit, bool hasPrev, Move prev,
                      std::vector<Move>& path, SolveStats& stats) {
    ++stats.nodesExpanded;
    if (cube.isSolved()) return true;
    if (depth == limit) return false;

    for (const Move& mv : allMoves()) {
        if (isPrunedMove(hasPrev, prev, mv)) {
            ++stats.nodesPruned;
            continue;
        }
        cube.applyMove(mv);
        path.push_back(mv);
        if (dfs(cube, depth + 1, limit, true, mv, path, stats)) {
            return true; // path already holds the winning move sequence
        }
        path.pop_back();
        cube.applyMove(inverseMove(mv));
    }
    return false;
}

SolveResult IDDFSolver::solve(const Cube& start, int maxDepth) {
    SolveResult result;
    auto t0 = std::chrono::steady_clock::now();

    for (int limit = 0; limit <= maxDepth; ++limit) {
        Cube cube = start;
        std::vector<Move> path;
        result.stats.iterations++;
        if (dfs(cube, 0, limit, false, Move{Face::U, Turn::CW}, path, result.stats)) {
            result.solution = path;
            result.stats.found = true;
            result.stats.solutionLength = static_cast<int>(path.size());
            break;
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    result.stats.elapsedSeconds = std::chrono::duration<double>(t1 - t0).count();
    return result;
}

} // namespace rcs
