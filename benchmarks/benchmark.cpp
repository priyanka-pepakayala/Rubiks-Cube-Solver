// benchmark.cpp
//
// Actually runs both solvers over randomized scrambles at several depths
// and prints measured statistics. No numbers here are hand-typed; run this
// binary yourself to reproduce (results depend on hardware).

#include <iostream>
#include <iomanip>
#include <vector>
#include <memory>
#include <algorithm>
#include <string>
#include "Cube.h"
#include "Scrambler.h"
#include "IDDFSolver.h"
#include "IDAStarSolver.h"

using namespace rcs;

struct Agg {
    int trials = 0, solved = 0;
    double totalTime = 0, maxTime = 0;
    long long totalNodesExpanded = 0, totalNodesPruned = 0;
    int totalLen = 0, totalIterations = 0;
};

void runSweep(const std::string& solverName, int depth, int trials, int limit, unsigned seedBase) {
    Scrambler scr(seedBase + static_cast<unsigned>(depth) * 1000u);
    Agg agg;
    for (int t = 0; t < trials; ++t) {
        std::vector<Move> seq;
        Cube c = scr.scrambledCube(depth, &seq);
        std::unique_ptr<Solver> solver = (solverName == "iddfs")
            ? std::unique_ptr<Solver>(new IDDFSolver())
            : std::unique_ptr<Solver>(new IDAStarSolver());
        SolveResult r = solver->solve(c, limit);
        agg.trials++;
        agg.totalTime += r.stats.elapsedSeconds;
        agg.maxTime = std::max(agg.maxTime, r.stats.elapsedSeconds);
        agg.totalNodesExpanded += r.stats.nodesExpanded;
        agg.totalNodesPruned += r.stats.nodesPruned;
        agg.totalIterations += r.stats.iterations;
        if (r.stats.found) {
            agg.solved++;
            agg.totalLen += r.stats.solutionLength;
            // Verify every single solution -- never trust an unverified result.
            Cube check = c;
            check.applyMoves(r.solution);
            if (!check.isSolved()) {
                std::cout << "  *** VERIFICATION FAILURE at depth " << depth << " trial " << t << " ***\n";
            }
        }
    }

    std::cout << std::left << std::setw(8) << solverName
              << " depth=" << std::setw(3) << depth
              << " solved=" << agg.solved << "/" << agg.trials
              << "  avgTime=" << std::fixed << std::setprecision(4) << (agg.totalTime / agg.trials) << "s"
              << "  maxTime=" << agg.maxTime << "s"
              << "  avgNodesExpanded=" << std::setprecision(0) << (double)agg.totalNodesExpanded / agg.trials
              << "  avgLen=" << (agg.solved ? std::to_string((double)agg.totalLen / agg.solved) : "n/a")
              << "\n" << std::flush;
}

int main(int argc, char** argv) {
    int trials = 20;
    if (argc > 1) trials = std::stoi(argv[1]);

    std::cout << "=== Baseline: IDDFS (uninformed) ===\n" << std::flush;
    for (int depth : {1, 2, 3, 4, 5, 6, 7}) {
        runSweep("iddfs", depth, trials, /*limit=*/depth + 1, 1);
    }

    std::cout << "\n=== Main solver: IDA* (heuristic-guided) ===\n" << std::flush;
    for (int depth : {1, 2, 3, 4, 5, 6, 7, 8}) {
        runSweep("idastar", depth, trials, /*limit=*/depth + 2, 1);
    }

    return 0;
}
