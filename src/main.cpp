// main.cpp - simple CLI for the Rubik's Cube solver.
//
// Usage:
//   rubiks_solver --scramble "R U F' L2 D B'" [--solver idastar|iddfs] [--limit N]
//   rubiks_solver --random N [--solver idastar|iddfs] [--limit N] [--seed S]
//   rubiks_solver --benchmark trials --depth D [--solver idastar|iddfs]
//   rubiks_solver --help

#include <iostream>
#include <string>
#include <memory>
#include <chrono>
#include "Cube.h"
#include "Move.h"
#include "IDDFSolver.h"
#include "IDAStarSolver.h"
#include "Scrambler.h"

using namespace rcs;

namespace {

void printHelp() {
    std::cout <<
        "Rubik's Cube Solver CLI\n\n"
        "  --scramble \"MOVES\"     Solve a specific scramble, e.g. \"R U F' L2 D B'\"\n"
        "  --random N             Generate and solve a random scramble of N moves\n"
        "  --solver NAME          idastar (default) or iddfs\n"
        "  --limit N              Max search depth/threshold (default 20)\n"
        "  --seed S               RNG seed for --random (default: time-based)\n"
        "  --benchmark T          Run T trials per depth (see benchmarks/ for full sweep)\n"
        "  --depth D              Scramble depth to use with --benchmark (default 8)\n"
        "  --help                 Show this message\n";
}

std::unique_ptr<Solver> makeSolver(const std::string& name) {
    if (name == "iddfs") return std::make_unique<IDDFSolver>();
    return std::make_unique<IDAStarSolver>();
}

void runSolve(const Cube& scrambled, const std::vector<Move>& scrambleSeq,
              const std::string& solverName, int limit) {
    auto solver = makeSolver(solverName);
    std::cout << "Scramble: " << movesToString(scrambleSeq) << "\n";
    std::cout << "Solver:   " << solver->name() << "\n";

    SolveResult r = solver->solve(scrambled, limit);
    if (!r.stats.found) {
        std::cout << "No solution found within limit " << limit
                  << " (nodes expanded: " << r.stats.nodesExpanded << ")\n";
        return;
    }

    // Independently verify the solution before trusting it.
    Cube check = scrambled;
    check.applyMoves(r.solution);
    bool verified = check.isSolved();

    std::cout << "Solution: " << movesToString(r.solution) << "\n";
    std::cout << "Moves:    " << r.stats.solutionLength << "\n";
    std::cout << "Verified: " << (verified ? "yes" : "NO - BUG") << "\n";
    std::cout << "Nodes expanded: " << r.stats.nodesExpanded
              << "  pruned: " << r.stats.nodesPruned
              << "  iterations: " << r.stats.iterations << "\n";
    std::cout << "Time: " << r.stats.elapsedSeconds << "s\n";
}

} // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);

    std::string solverName = "idastar";
    int limit = 20;
    unsigned seed = static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count());
    int benchTrials = -1;
    int benchDepth = 8;
    std::string scrambleStr;
    int randomLen = -1;

    for (size_t i = 0; i < args.size(); ++i) {
        auto next = [&](const char* flag) -> std::string {
            if (i + 1 >= args.size()) { std::cerr << "Missing value for " << flag << "\n"; std::exit(1); }
            return args[++i];
        };
        if (args[i] == "--help" || args[i] == "-h") { printHelp(); return 0; }
        else if (args[i] == "--scramble") scrambleStr = next("--scramble");
        else if (args[i] == "--random") randomLen = std::stoi(next("--random"));
        else if (args[i] == "--solver") solverName = next("--solver");
        else if (args[i] == "--limit") limit = std::stoi(next("--limit"));
        else if (args[i] == "--seed") seed = static_cast<unsigned>(std::stoul(next("--seed")));
        else if (args[i] == "--benchmark") benchTrials = std::stoi(next("--benchmark"));
        else if (args[i] == "--depth") benchDepth = std::stoi(next("--depth"));
        else { std::cerr << "Unknown argument: " << args[i] << "\n"; printHelp(); return 1; }
    }

    if (!scrambleStr.empty()) {
        auto seq = parseMoveSequence(scrambleStr);
        Cube c;
        c.applyMoves(seq);
        runSolve(c, seq, solverName, limit);
        return 0;
    }

    if (randomLen >= 0) {
        Scrambler scr(seed);
        std::vector<Move> seq;
        Cube c = scr.scrambledCube(randomLen, &seq);
        runSolve(c, seq, solverName, limit);
        return 0;
    }

    if (benchTrials > 0) {
        Scrambler scr(seed);
        auto solver = makeSolver(solverName);
        double totalTime = 0.0;
        long long totalNodes = 0;
        int solvedCount = 0;
        int totalLen = 0;
        for (int t = 0; t < benchTrials; ++t) {
            std::vector<Move> seq;
            Cube c = scr.scrambledCube(benchDepth, &seq);
            SolveResult r = solver->solve(c, limit);
            totalTime += r.stats.elapsedSeconds;
            totalNodes += r.stats.nodesExpanded;
            if (r.stats.found) { ++solvedCount; totalLen += r.stats.solutionLength; }
        }
        std::cout << "Solver: " << solver->name() << "  depth: " << benchDepth
                  << "  trials: " << benchTrials << "\n";
        std::cout << "Solved: " << solvedCount << "/" << benchTrials << "\n";
        if (solvedCount > 0) {
            std::cout << "Avg solution length: " << (double)totalLen / solvedCount << "\n";
        }
        std::cout << "Avg time: " << totalTime / benchTrials << "s\n";
        std::cout << "Avg nodes expanded: " << (double)totalNodes / benchTrials << "\n";
        return 0;
    }

    printHelp();
    return 0;
}
