// Heuristic.h
//
// An admissible lower-bound heuristic for IDA*, based on counting misplaced
// pieces -- the same family of idea as "misplaced tiles" for the 15-puzzle,
// adapted to the group structure of the Rubik's Cube.
//
// THE ARGUMENT FOR ADMISSIBILITY:
//   A single face turn physically moves exactly 8 non-center cubies: the
//   4 corners and 4 edges sitting in that face's layer. Every other cubie
//   is completely unaffected.
//
//   Therefore one move can change the "misplaced" status of at most 4
//   corners and at most 4 edges (it cannot touch more than 4 of either kind,
//   so it certainly cannot *fix* more than 4 of either kind).
//
//   Consequently:
//     moves_needed >= ceil(misplaced_corners / 4)
//     moves_needed >= ceil(misplaced_edges   / 4)
//   and since both are valid lower bounds on the same quantity, so is their
//   maximum:
//     h(state) = max( ceil(misplaced_corners/4), ceil(misplaced_edges/4) )
//
//   h is 0 exactly at the solved state (both counts are 0 there), and it
//   never overestimates the true remaining distance, so it is admissible
//   and IDA* using it is guaranteed to return an optimal-length solution.
//
// HOW STRONG IS IT? This is a deliberately simple, easily-explainable
// heuristic (Option A from the project brief), not a full pattern database.
// It typically returns small values (0-6) even for cubes that are many
// moves from solved, so it prunes usefully but far less aggressively than
// a real pattern database would. That tradeoff -- simplicity and provable
// correctness over maximum strength -- is intentional; see README.md
// "Limitations" for a discussion of how a corner pattern database would
// improve on it.

#pragma once
#include "Cube.h"
#include <algorithm>
#include <cmath>

namespace rcs {

inline int heuristic(const Cube& cube) {
    int mc = cube.numMisplacedCorners();
    int me = cube.numMisplacedEdges();
    int hc = (mc + 3) / 4; // ceil(mc/4)
    int he = (me + 3) / 4; // ceil(me/4)
    return std::max(hc, he);
}

} // namespace rcs
