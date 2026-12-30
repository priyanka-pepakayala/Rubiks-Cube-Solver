// Cube.h
//
// A 3x3 Rubik's Cube represented as 20 "cubies" (8 corners + 12 edges) each
// with a 3D integer position and a cumulative rotation matrix. See
// Geometry.h for the reasoning behind this choice over a flat facelet array.
//
// WHY THIS REPRESENTATION:
//   * Correctness is easy to argue: a face turn is literally a 90-degree
//     rotation of the cubies in that layer, so "turn four times = identity"
//     and "turn then turn-inverse = identity" are structural facts about
//     rotation matrices, not facts we have to hand-verify against a diagram.
//   * isSolved() is a single pass comparing each cubie's (pos, orientation)
//     to its home values -- O(20), trivial to explain.
//   * The heuristic used by IDA* (see Heuristic.h) needs to know, for each
//     corner/edge, whether it is in its correct place *and* correctly
//     oriented -- this representation gives us that directly instead of
//     requiring us to decode it from sticker colors.
//   * Copying a Cube is a flat copy of 20 small structs (cheap - important
//     since search creates/copies many cube states).
//
// Centers are intentionally not modeled: on a physical 3x3 the six centers
// never move relative to one another, so they carry no information relevant
// to whether the cube is solved or how to solve it.

#pragma once
#include <vector>
#include <array>
#include "Geometry.h"
#include "Move.h"

namespace rcs {

constexpr int NUM_CORNERS = 8;
constexpr int NUM_EDGES = 12;
constexpr int NUM_CUBIES = NUM_CORNERS + NUM_EDGES;

struct Cubie {
    Vec3 home;     // solved position; also encodes which local axes carry stickers
    Vec3 pos;      // current position
    Mat3 orient;   // cumulative rotation applied since the solved state
};

class Cube {
public:
    Cube(); // constructs a solved cube

    void reset();
    bool isSolved() const;

    void applyMove(const Move& mv);
    void applyMoves(const std::vector<Move>& seq);

    bool operator==(const Cube& other) const;
    bool operator!=(const Cube& other) const { return !(*this == other); }

    // Number of corner / edge cubies NOT currently in their solved
    // position+orientation. Used by the admissible heuristic.
    int numMisplacedCorners() const;
    int numMisplacedEdges() const;

    const std::array<Cubie, NUM_CUBIES>& cubies() const { return cubies_; }

private:
    std::array<Cubie, NUM_CUBIES> cubies_;

    void rotateLayer(int axis, int layerValue, const Mat3& rot);
};

} // namespace rcs
