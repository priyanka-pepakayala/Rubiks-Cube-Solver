#include "Move.h"
#include <sstream>
#include <cctype>

namespace rcs {

bool parseMove(const std::string& token, Move& out) {
    if (token.empty()) return false;
    Face f;
    switch (token[0]) {
        case 'U': f = Face::U; break;
        case 'D': f = Face::D; break;
        case 'L': f = Face::L; break;
        case 'R': f = Face::R; break;
        case 'F': f = Face::F; break;
        case 'B': f = Face::B; break;
        default: return false;
    }
    Turn t = Turn::CW;
    if (token.size() >= 2) {
        if (token[1] == '\'') t = Turn::CCW;
        else if (token[1] == '2') t = Turn::DOUBLE;
        else return false;
    }
    out = Move{f, t};
    return true;
}

std::vector<Move> parseMoveSequence(const std::string& text) {
    std::vector<Move> result;
    std::istringstream iss(text);
    std::string tok;
    while (iss >> tok) {
        Move mv;
        if (parseMove(tok, mv)) result.push_back(mv);
    }
    return result;
}

std::vector<Move> allMoves() {
    std::vector<Move> moves;
    moves.reserve(NUM_FACES * 3);
    for (int f = 0; f < NUM_FACES; ++f) {
        for (int t = 0; t < 3; ++t) {
            moves.push_back(Move{static_cast<Face>(f), static_cast<Turn>(t)});
        }
    }
    return moves;
}

} // namespace rcs
