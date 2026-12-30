// Move.h
//
// Defines the vocabulary of moves the solver searches over: the 6 faces,
// the 3 turn types (clockwise, counter-clockwise, double), and small helper
// functions the search algorithms need (opposite face, axis id, a fixed
// "canonical rank" used for pruning, string formatting like "R'", "U2").

#pragma once
#include <string>
#include <vector>

namespace rcs {

enum class Face : int { U = 0, D = 1, L = 2, R = 3, F = 4, B = 5 };
constexpr int NUM_FACES = 6;

enum class Turn : int { CW = 0, CCW = 1, DOUBLE = 2 };

struct Move {
    Face face;
    Turn turn;

    bool operator==(const Move& o) const { return face == o.face && turn == o.turn; }
    bool operator!=(const Move& o) const { return !(*this == o); }
};

inline Face oppositeFace(Face f) {
    switch (f) {
        case Face::U: return Face::D;
        case Face::D: return Face::U;
        case Face::L: return Face::R;
        case Face::R: return Face::L;
        case Face::F: return Face::B;
        case Face::B: return Face::F;
    }
    return Face::U; // unreachable
}

// Which physical axis (0 = X, 1 = Y, 2 = Z) a face's rotation happens about.
// U/D share the Y axis, L/R share the X axis, F/B share the Z axis.
inline int faceAxis(Face f) {
    switch (f) {
        case Face::L: case Face::R: return 0;
        case Face::U: case Face::D: return 1;
        case Face::F: case Face::B: return 2;
    }
    return -1; // unreachable
}

// A fixed, arbitrary total order used only to canonicalize the order in
// which two *commuting* opposite-face moves are searched (see Solver.h).
inline int faceCanonicalRank(Face f) { return static_cast<int>(f); } // U<D<L<R<F<B

inline Move inverseMove(const Move& mv) {
    if (mv.turn == Turn::DOUBLE) return mv; // a double turn is its own inverse
    Turn inv = (mv.turn == Turn::CW) ? Turn::CCW : Turn::CW;
    return Move{mv.face, inv};
}

inline char faceChar(Face f) {
    switch (f) {
        case Face::U: return 'U';
        case Face::D: return 'D';
        case Face::L: return 'L';
        case Face::R: return 'R';
        case Face::F: return 'F';
        case Face::B: return 'B';
    }
    return '?';
}

inline std::string moveToString(const Move& mv) {
    std::string s(1, faceChar(mv.face));
    if (mv.turn == Turn::CCW) s += '\'';
    else if (mv.turn == Turn::DOUBLE) s += '2';
    return s;
}

inline std::string movesToString(const std::vector<Move>& seq) {
    std::string s;
    for (size_t i = 0; i < seq.size(); ++i) {
        if (i) s += ' ';
        s += moveToString(seq[i]);
    }
    return s;
}

// Parses tokens like "U", "U'", "U2", "R'", ... Returns false on bad input.
bool parseMove(const std::string& token, Move& out);
std::vector<Move> parseMoveSequence(const std::string& text);

// All 18 possible moves (6 faces x 3 turn types), in a fixed order.
std::vector<Move> allMoves();

} // namespace rcs
