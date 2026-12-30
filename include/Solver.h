// Solver.h
//
// Shared interface for search-based solvers (IDDFS, IDA*), plus the move
// pruning rule they both use to cut down the branching factor from 18 to
// roughly 13-15 without ever discarding a reachable optimal solution.
//
// PRUNING RULES (both are safe -- see README.md "Pruning" for the proof
// sketch of why neither one can remove an optimal solution):
//   1. Never play a move on the same face as the immediately preceding
//      move. Two consecutive turns of the same face are always equivalent
//      to a single turn (or to no turn at all), so any sequence containing
//      them is never a shortest solution.
//   2. For a pair of opposite faces (U/D, L/R, F/B), which commute (turning
//      U then D gives the exact same resulting cube as turning D then U),
//      only search one of the two orderings. We pick the one where
//      faceCanonicalRank is increasing.

#pragma once
#include <vector>
#include <optional>
#include <cstdint>
#include <string>
#include "Cube.h"
#include "Move.h"

namespace rcs {

struct SolveStats {
    long long nodesExpanded = 0;   // search nodes visited (isSolved checked)
    long long nodesPruned = 0;     // candidate moves skipped by pruning rules
    int iterations = 0;            // number of depth/threshold increases performed
    double elapsedSeconds = 0.0;
    bool found = false;
    int solutionLength = -1;
};

struct SolveResult {
    std::vector<Move> solution;
    SolveStats stats;
};

// Returns true if playing `candidate` right after `prev` would be
// provably redundant given the rules above. `hasPrev` is false at the
// start of a search (no move played yet).
inline bool isPrunedMove(bool hasPrev, const Move& prev, const Move& candidate) {
    if (!hasPrev) return false;
    if (candidate.face == prev.face) return true; // rule 1
    if (faceAxis(candidate.face) == faceAxis(prev.face)) {
        // candidate.face must be the opposite face of prev.face here,
        // since same-face was already handled above and each axis has
        // exactly two faces.
        if (faceCanonicalRank(candidate.face) < faceCanonicalRank(prev.face)) {
            return true; // rule 2: wrong order of a commuting pair
        }
    }
    return false;
}

class Solver {
public:
    virtual ~Solver() = default;
    virtual std::string name() const = 0;
    // maxLimit: maximum search depth (IDDFS) or maximum f-threshold (IDA*)
    // the solver is willing to try before giving up.
    virtual SolveResult solve(const Cube& start, int maxLimit) = 0;
};

} // namespace rcs
