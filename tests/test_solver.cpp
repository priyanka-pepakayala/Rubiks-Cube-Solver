// test_solver.cpp
//
// Lightweight, dependency-free test harness (no GoogleTest / Catch2, to
// keep the build free of external dependencies as required). Each check
// increments a pass/fail counter; the process exits non-zero if anything
// failed, so it works fine with `ctest` or a CI pipeline.

#include <iostream>
#include <sstream>
#include <random>
#include "Cube.h"
#include "Move.h"
#include "Heuristic.h"
#include "IDDFSolver.h"
#include "IDAStarSolver.h"
#include "Scrambler.h"

using namespace rcs;

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { ++g_pass; } \
    else { ++g_fail; std::cout << "FAIL: " << msg << " (" << __FILE__ << ":" << __LINE__ << ")\n"; } \
} while (0)

// ---------------------------------------------------------------- Cube ---

void test_solved_cube_detected() {
    Cube c;
    CHECK(c.isSolved(), "fresh cube should be solved");
    CHECK(c.numMisplacedCorners() == 0, "solved cube has 0 misplaced corners");
    CHECK(c.numMisplacedEdges() == 0, "solved cube has 0 misplaced edges");
}

void test_single_move_breaks_solved() {
    for (const Move& mv : allMoves()) {
        Cube c;
        c.applyMove(mv);
        CHECK(!c.isSolved(), "single move " + moveToString(mv) + " should unsolve cube");
    }
}

void test_move_inverse_identity() {
    for (const Move& mv : allMoves()) {
        Cube c;
        c.applyMove(mv);
        c.applyMove(inverseMove(mv));
        CHECK(c.isSolved(), "move " + moveToString(mv) + " then its inverse should re-solve cube");
    }
}

void test_four_quarter_turns_identity() {
    for (int f = 0; f < NUM_FACES; ++f) {
        Face face = static_cast<Face>(f);
        Cube c;
        for (int i = 0; i < 4; ++i) c.applyMove(Move{face, Turn::CW});
        CHECK(c.isSolved(), std::string("4x ") + faceChar(face) + " should be identity");
    }
    for (int f = 0; f < NUM_FACES; ++f) {
        Face face = static_cast<Face>(f);
        Cube c;
        for (int i = 0; i < 4; ++i) c.applyMove(Move{face, Turn::CCW});
        CHECK(c.isSolved(), std::string("4x ") + faceChar(face) + "' should be identity");
    }
}

void test_double_move_equals_two_cw() {
    for (int f = 0; f < NUM_FACES; ++f) {
        Face face = static_cast<Face>(f);
        Cube a, b;
        a.applyMove(Move{face, Turn::DOUBLE});
        b.applyMove(Move{face, Turn::CW});
        b.applyMove(Move{face, Turn::CW});
        CHECK(a == b, std::string(1, faceChar(face)) + "2 should equal CW,CW");
    }
    for (int f = 0; f < NUM_FACES; ++f) {
        Face face = static_cast<Face>(f);
        Cube a;
        a.applyMove(Move{face, Turn::DOUBLE});
        a.applyMove(Move{face, Turn::DOUBLE});
        CHECK(a.isSolved(), std::string(1, faceChar(face)) + "2 twice should be identity");
    }
}

void test_scramble_inverse_scramble() {
    std::mt19937 rng(42);
    for (int trial = 0; trial < 50; ++trial) {
        Scrambler scr(rng());
        std::vector<Move> seq;
        Cube c = scr.scrambledCube(25, &seq);
        std::vector<Move> inv;
        for (auto it = seq.rbegin(); it != seq.rend(); ++it) inv.push_back(inverseMove(*it));
        c.applyMoves(inv);
        CHECK(c.isSolved(), "scramble followed by inverse scramble should re-solve cube (trial " + std::to_string(trial) + ")");
    }
}

void test_commuting_opposite_faces() {
    for (auto pair : {std::pair<Face,Face>{Face::U, Face::D},
                       std::pair<Face,Face>{Face::L, Face::R},
                       std::pair<Face,Face>{Face::F, Face::B}}) {
        Cube a, b;
        a.applyMove(Move{pair.first, Turn::CW});
        a.applyMove(Move{pair.second, Turn::CCW});
        b.applyMove(Move{pair.second, Turn::CCW});
        b.applyMove(Move{pair.first, Turn::CW});
        CHECK(a == b, "opposite faces should commute");
    }
}

void test_adjacent_faces_do_not_commute() {
    Cube a, b;
    a.applyMove(Move{Face::U, Turn::CW});
    a.applyMove(Move{Face::R, Turn::CW});
    b.applyMove(Move{Face::R, Turn::CW});
    b.applyMove(Move{Face::U, Turn::CW});
    CHECK(!(a == b), "adjacent faces should NOT commute (sanity check the cube is nontrivial)");
}

void test_copy_and_equality() {
    Cube a;
    a.applyMoves(parseMoveSequence("R U F' L2 D B'"));
    Cube b = a; // copy
    CHECK(a == b, "copied cube should equal original");
    b.applyMove(Move{Face::U, Turn::CW});
    CHECK(!(a == b), "mutating the copy should not affect the original");
}

void test_random_move_sequences_never_crash_and_stay_consistent() {
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> faceDist(0, NUM_FACES - 1);
    std::uniform_int_distribution<int> turnDist(0, 2);
    for (int trial = 0; trial < 20; ++trial) {
        Cube c;
        std::vector<Move> seq;
        int len = 40;
        for (int i = 0; i < len; ++i) {
            Move mv{static_cast<Face>(faceDist(rng)), static_cast<Turn>(turnDist(rng))};
            seq.push_back(mv);
            c.applyMove(mv);
        }
        // Undo everything in reverse and check we return to solved.
        for (auto it = seq.rbegin(); it != seq.rend(); ++it) c.applyMove(inverseMove(*it));
        CHECK(c.isSolved(), "random sequence + full reverse-inverse should re-solve (trial " + std::to_string(trial) + ")");
    }
}

// ------------------------------------------------------------ Heuristic ---

void test_heuristic_zero_at_goal() {
    Cube c;
    CHECK(heuristic(c) == 0, "heuristic(solved) must be 0");
}

void test_heuristic_never_overestimates_shallow() {
    // For scrambles of exactly k moves (k small), the optimal solution is
    // at most k moves (since undoing the scramble is itself a solution of
    // length <= k). An admissible heuristic must never exceed the optimal
    // distance, so heuristic(scrambled) <= k must always hold.
    std::mt19937 rng(123);
    for (int k = 0; k <= 6; ++k) {
        for (int trial = 0; trial < 30; ++trial) {
            Scrambler scr(rng());
            Cube c = scr.scrambledCube(k);
            int h = heuristic(c);
            CHECK(h <= k, "heuristic must not exceed known upper bound k=" + std::to_string(k)
                          + " (got h=" + std::to_string(h) + ")");
        }
    }
}

void test_heuristic_positive_when_unsolved() {
    for (const Move& mv : allMoves()) {
        Cube c;
        c.applyMove(mv);
        CHECK(heuristic(c) > 0, "heuristic must be > 0 for an unsolved cube (" + moveToString(mv) + ")");
    }
}

// --------------------------------------------------------------- Solver ---

void verifySolutionSolves(const Cube& scrambled, const std::vector<Move>& solution, const std::string& label) {
    Cube c = scrambled;
    c.applyMoves(solution);
    CHECK(c.isSolved(), label + ": returned solution must actually solve the cube");
}

void test_solve_already_solved_cube() {
    Cube c;
    IDAStarSolver ida;
    SolveResult r = ida.solve(c, 10);
    CHECK(r.stats.found, "IDA* should solve an already-solved cube");
    CHECK(r.stats.solutionLength == 0, "solution length for solved cube should be 0");

    IDDFSolver iddfs;
    SolveResult r2 = iddfs.solve(c, 10);
    CHECK(r2.stats.found, "IDDFS should solve an already-solved cube");
    CHECK(r2.stats.solutionLength == 0, "IDDFS solution length for solved cube should be 0");
}

void test_solve_shallow_scrambles_iddfs() {
    std::mt19937 rng(99);
    for (int depth = 1; depth <= 4; ++depth) {
        for (int trial = 0; trial < 5; ++trial) {
            Scrambler scr(rng());
            std::vector<Move> seq;
            Cube c = scr.scrambledCube(depth, &seq);
            IDDFSolver solver;
            SolveResult r = solver.solve(c, depth + 2);
            CHECK(r.stats.found, "IDDFS should solve depth-" + std::to_string(depth) + " scramble");
            if (r.stats.found) {
                verifySolutionSolves(c, r.solution, "IDDFS depth " + std::to_string(depth));
                CHECK(r.stats.solutionLength <= depth, "IDDFS solution should be at most as long as the scramble");
            }
        }
    }
}

void test_solve_shallow_scrambles_idastar() {
    std::mt19937 rng(2024);
    for (int depth = 1; depth <= 6; ++depth) {
        for (int trial = 0; trial < 5; ++trial) {
            Scrambler scr(rng());
            std::vector<Move> seq;
            Cube c = scr.scrambledCube(depth, &seq);
            IDAStarSolver solver;
            SolveResult r = solver.solve(c, depth + 2);
            CHECK(r.stats.found, "IDA* should solve depth-" + std::to_string(depth) + " scramble");
            if (r.stats.found) {
                verifySolutionSolves(c, r.solution, "IDA* depth " + std::to_string(depth));
                CHECK(r.stats.solutionLength <= depth, "IDA* solution should be at most as long as the scramble");
            }
        }
    }
}

void test_idastar_and_iddfs_agree_on_optimal_length() {
    // Both are admissible/complete for shallow depths, so they must return
    // solutions of the same (optimal) length on the same scramble.
    std::mt19937 rng(555);
    for (int trial = 0; trial < 8; ++trial) {
        Scrambler scr(rng());
        std::vector<Move> seq;
        Cube c = scr.scrambledCube(5, &seq);
        IDAStarSolver ida;
        IDDFSolver iddfs;
        SolveResult ra = ida.solve(c, 8);
        SolveResult rb = iddfs.solve(c, 8);
        CHECK(ra.stats.found && rb.stats.found, "both solvers should find a solution");
        if (ra.stats.found && rb.stats.found) {
            CHECK(ra.stats.solutionLength == rb.stats.solutionLength,
                  "IDA* and IDDFS should agree on optimal solution length");
        }
    }
}

void test_solver_never_returns_wrong_solution_regression() {
    std::mt19937 rng(31337);
    for (int trial = 0; trial < 25; ++trial) {
        Scrambler scr(rng());
        std::vector<Move> seq;
        int depth = 1 + (trial % 6);
        Cube c = scr.scrambledCube(depth, &seq);
        IDAStarSolver solver;
        SolveResult r = solver.solve(c, depth + 2);
        if (r.stats.found) {
            verifySolutionSolves(c, r.solution, "regression trial " + std::to_string(trial));
        }
    }
}

void test_move_parsing() {
    Move mv;
    CHECK(parseMove("U", mv) && mv.face == Face::U && mv.turn == Turn::CW, "parse U");
    CHECK(parseMove("R'", mv) && mv.face == Face::R && mv.turn == Turn::CCW, "parse R'");
    CHECK(parseMove("F2", mv) && mv.face == Face::F && mv.turn == Turn::DOUBLE, "parse F2");
    CHECK(!parseMove("X", mv), "invalid face should fail to parse");
    auto seq = parseMoveSequence("R U F' L2 D B'");
    CHECK(seq.size() == 6, "parse full sequence length");
}

int main() {
    test_solved_cube_detected();
    test_single_move_breaks_solved();
    test_move_inverse_identity();
    test_four_quarter_turns_identity();
    test_double_move_equals_two_cw();
    test_scramble_inverse_scramble();
    test_commuting_opposite_faces();
    test_adjacent_faces_do_not_commute();
    test_copy_and_equality();
    test_random_move_sequences_never_crash_and_stay_consistent();

    test_heuristic_zero_at_goal();
    test_heuristic_never_overestimates_shallow();
    test_heuristic_positive_when_unsolved();

    test_solve_already_solved_cube();
    test_solve_shallow_scrambles_iddfs();
    test_solve_shallow_scrambles_idastar();
    test_idastar_and_iddfs_agree_on_optimal_length();
    test_solver_never_returns_wrong_solution_regression();

    test_move_parsing();

    std::cout << "\n==== " << g_pass << " passed, " << g_fail << " failed ====\n";
    return g_fail == 0 ? 0 : 1;
}
