#include "IDAStarSolver.h"
#include "Heuristic.h"
#include <limits>

namespace rcs {

// Sentinel meaning "found the goal" returned through the f-value channel.
static constexpr int FOUND = -1;

int IDAStarSolver::search(Cube& cube, int g, int threshold, bool hasPrev, Move prev,
                           std::vector<Move>& path, SolveStats& stats) {
    ++stats.nodesExpanded;
    int h = heuristic(cube);
    int f = g + h;
    if (f > threshold) return f;
    if (h == 0 && cube.isSolved()) return FOUND;

    int minExceeded = std::numeric_limits<int>::max();

    for (const Move& mv : allMoves()) {
        if (isPrunedMove(hasPrev, prev, mv)) {
            ++stats.nodesPruned;
            continue;
        }
        cube.applyMove(mv);
        path.push_back(mv);

        int result = search(cube, g + 1, threshold, true, mv, path, stats);

        if (result == FOUND) {
            return FOUND; // leave path/cube as-is; caller unwinds without touching path
        }
        if (result < minExceeded) minExceeded = result;

        path.pop_back();
        cube.applyMove(inverseMove(mv));
    }
    return minExceeded;
}

SolveResult IDAStarSolver::solve(const Cube& start, int maxLimit) {
    SolveResult result;
    auto t0 = std::chrono::steady_clock::now();

    Cube cube = start;
    int threshold = heuristic(cube);
    std::vector<Move> path;

    while (threshold <= maxLimit) {
        result.stats.iterations++;
        int r = search(cube, 0, threshold, false, Move{Face::U, Turn::CW}, path, result.stats);
        if (r == FOUND) {
            result.solution = path;
            result.stats.found = true;
            result.stats.solutionLength = static_cast<int>(path.size());
            break;
        }
        if (r == std::numeric_limits<int>::max()) break; // no moves at all (shouldn't happen)
        threshold = r; // grow to the smallest f-value that exceeded the old threshold
    }

    auto t1 = std::chrono::steady_clock::now();
    result.stats.elapsedSeconds = std::chrono::duration<double>(t1 - t0).count();
    return result;
}

} // namespace rcs
