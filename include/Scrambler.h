// Scrambler.h
//
// Generates random legal move sequences to scramble a solved cube.
// Reuses the same "don't immediately undo the previous move" pruning idea
// from Solver.h so scrambles don't waste moves cancelling each other out.

#pragma once
#include <vector>
#include <random>
#include "Move.h"
#include "Cube.h"

namespace rcs {

class Scrambler {
public:
    explicit Scrambler(unsigned seed) : rng_(seed) {}

    // Generates `length` random moves, never repeating the previous move's
    // face (same rationale as rule 1 in Solver.h -- otherwise the scramble
    // could trivially cancel itself and end up shorter than requested).
    std::vector<Move> generate(int length) {
        std::vector<Move> seq;
        seq.reserve(length);
        std::uniform_int_distribution<int> faceDist(0, NUM_FACES - 1);
        std::uniform_int_distribution<int> turnDist(0, 2);
        bool hasPrev = false;
        Face prevFace = Face::U;
        for (int i = 0; i < length; ++i) {
            Face f;
            do {
                f = static_cast<Face>(faceDist(rng_));
            } while (hasPrev && f == prevFace);
            Turn t = static_cast<Turn>(turnDist(rng_));
            seq.push_back(Move{f, t});
            prevFace = f;
            hasPrev = true;
        }
        return seq;
    }

    Cube scrambledCube(int length, std::vector<Move>* outSequence = nullptr) {
        auto seq = generate(length);
        if (outSequence) *outSequence = seq;
        Cube c;
        c.applyMoves(seq);
        return c;
    }

private:
    std::mt19937 rng_;
};

} // namespace rcs
