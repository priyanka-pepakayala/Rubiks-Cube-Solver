# Rubik's Cube Solver (C++17)

A from-scratch 3x3 Rubik's Cube solver in modern C++ demonstrating object-oriented
design, uninformed vs. heuristic search, and an admissible heuristic for IDA*.

This project is original: the cube is modeled with a **3D rotation-matrix
representation** (each of the 20 corner/edge cubies has a position and an
orientation matrix, and a face turn is a literal 90-degree rotation applied
to the cubies in that layer) rather than the more common flat 54-sticker
facelet table. This choice was made specifically so correctness could be
*proven structurally* (turning a face four times is a rotation-matrix
identity, not a fact you have to hand-verify against a diagram) instead of
relying on a hand-built permutation table.

## Features

- Cubie-based (position + orientation) cube representation, O(1) copy of 20 small structs
- All 18 standard moves: `U D L R F B`, their primes, and double turns (`U2`, etc.)
- Baseline **IDDFS** (Iterative Deepening DFS) uninformed solver
- Main solver: **IDA\*** using an admissible corner/edge misplacement heuristic
- Two safe move-pruning rules (no same-face repeats, canonical ordering of commuting opposite-face pairs)
- Randomized scramble generator
- CLI for solving a specific scramble, a random scramble, or running benchmarks
- A dependency-free automated test suite (568 assertions, 0 external libraries)
- A real, executed benchmark comparing IDDFS vs IDA*

## Demo

```
$ ./rubiks_solver --scramble "R U F' L2 D B'" --solver idastar --limit 10
Scramble: R U F' L2 D B'
Solver:   IDA*
Solution: B D' L2 F U' R'
Moves:    6
Verified: yes
Nodes expanded: 46911  pruned: 16329  iterations: 4
Time: 0.0256758s
```

The same scramble solved with the uninformed baseline for comparison:

```
$ ./rubiks_solver --scramble "R U F' L2 D B'" --solver iddfs --limit 10
Solution: B D' L2 F U' R'
Moves:    6
Nodes expanded: 7910667  pruned: 2756556  iterations: 7
Time: 3.38123s
```

Both find the same optimal 6-move solution; IDA* reaches it roughly **130x
faster** by pruning branches the heuristic says can't possibly lead to a
short solution.

## Architecture

```mermaid
classDiagram
    class Cube {
        -array~Cubie,20~ cubies_
        +isSolved() bool
        +applyMove(Move)
        +numMisplacedCorners() int
        +numMisplacedEdges() int
    }
    class Solver {
        <<interface>>
        +solve(Cube, int limit) SolveResult
    }
    class IDDFSolver {
        +solve(Cube, int limit) SolveResult
    }
    class IDAStarSolver {
        +solve(Cube, int limit) SolveResult
    }
    class Scrambler {
        +generate(int length) vector~Move~
        +scrambledCube(int length) Cube
    }
    Solver <|.. IDDFSolver
    Solver <|.. IDAStarSolver
    IDDFSolver ..> Cube
    IDAStarSolver ..> Cube
    Scrambler ..> Cube
```

`Solver` is a small abstract interface (`solve(cube, limit) -> SolveResult`)
implemented by `IDDFSolver` and `IDAStarSolver`. This is composition/strategy
rather than a deep inheritance hierarchy: both solvers are structurally
similar (iterative-deepening DFS variants) but differ in exactly one thing
-- what bounds the depth-first search (a hop count vs. an f-cost) -- so a
one-method interface is enough to let `main.cpp` and the benchmark treat
either one polymorphically without needing shared mutable state or virtual
data members. Deeper inheritance (e.g. a shared `IterativeDeepeningSolver`
base implementing common recursion) was considered and rejected: the
recursive bodies differ in their pruning condition (`depth == limit` vs.
`f > threshold`) and in what they need to compute per node (nothing vs. a
heuristic call), so factoring them into one templated base added more
indirection than it removed duplication.

## Cube Representation

Each of the 20 non-center cubies (8 corners + 12 edges) is:

```cpp
struct Cubie {
    Vec3 home;    // solved position, e.g. (1, 1, 1) for the corner between +x/+y/+z
    Vec3 pos;      // current position
    Mat3 orient;   // cumulative rotation matrix since solved
};
```

A face turn selects every cubie whose coordinate along that face's axis
matches the face's layer (e.g. R selects every cubie with `x == 1`) and
applies a 90-degree rotation matrix to both its position and its
orientation. Face centers are not modeled at all -- on a 3x3 they never
move relative to one another, so they carry no information about whether
the cube is solved.

**Why this representation over a flat 54-sticker array?**

| | 54-facelet array | Cubie (pos + orientation) |
|---|---|---|
| Move definition | 6 hand-written sticker-swap tables (54 indices each) | 6 rotation matrices (9 numbers each, only 3 distinct patterns) |
| Correctness argument | "trust the table" | "it's literally a 90-degree rotation, applied 4x is the identity" |
| isSolved() | compare 54 ints | compare 20 (pos, orientation) pairs |
| Heuristic support | requires decoding piece identity from sticker colors | position/orientation are already explicit |
| Copy cost | 54 ints | 20 small structs (comparable) |

The tradeoff: this representation has no notion of sticker colors, so it
can't render a picture of the cube -- only move sequences. That's an
accepted simplification; the CLI communicates state via move notation
instead of a colored diagram.

## Search Algorithms

### IDDFS (baseline, uninformed)

Iterative Deepening DFS repeatedly runs a depth-limited DFS for
`limit = 0, 1, 2, ...` until a solution is found.

- **Why not plain BFS?** BFS finds the optimal solution but must store the
  entire frontier. At a post-pruning branching factor of ~13, the frontier
  at depth 8 already has on the order of 10^8 states -- infeasible to keep
  in memory.
- **Why not plain DFS?** The move graph has cycles (e.g. any move followed
  later by its own inverse), so unbounded DFS can wander arbitrarily deep
  instead of finding a short solution that exists nearby.
- **Limitation:** IDDFS has no notion of "how close is this state to
  solved" -- it treats every legal branch as equally promising, so its cost
  grows with the *full* branching factor at every depth. See benchmark
  results below: it becomes impractical past depth ~7.

### IDA* (main solver)

```
f(n) = g(n) + h(n)
g(n) = moves played so far (the recursion depth / call stack)
h(n) = heuristic(cube), an admissible lower bound (see below)
```

IDA* is a depth-first search bounded by `f`, not depth: it repeatedly tries
threshold = h(start), then re-runs with threshold = the smallest f-value
that exceeded the previous threshold, and so on. Because it is depth-first,
memory use is O(depth) (the call stack) -- the same as IDDFS -- but because
branches are cut whenever `f > threshold`, it actively avoids exploring
states the heuristic believes are far from solved, instead of exploring
everything uniformly like IDDFS.

- **A\* vs IDA\*:** A* is essentially the same algorithm but breadth-first
  with a priority queue and a closed set, giving O(1) amortized re-expansion
  avoidance at the cost of O(states explored) memory. For a search space of
  ~4.3x10^19 reachable cube states, that memory cost is not viable; IDA*
  trades a modest amount of repeated work (re-visiting shallow nodes on each
  new threshold) for O(depth) memory.
- **Why IDA\* fits the cube well:** the state space is enormous but optimal
  solutions are short (God's Number is 20), so the "extra iterations"
  IDA* re-runs are cheap relative to the depth being searched, and the
  memory savings are what make the search feasible at all on ordinary
  hardware.

## Heuristic

`heuristic(cube) = max(ceil(misplacedCorners / 4), ceil(misplacedEdges / 4))`

**Why admissible:** a single face turn physically rotates exactly 8
non-center cubies -- the 4 corners and 4 edges in that layer -- and leaves
every other cubie untouched. So one move can change the "correctly placed
and oriented" status of at most 4 corners and at most 4 edges. That means:

```
movesNeeded >= ceil(misplacedCorners / 4)
movesNeeded >= ceil(misplacedEdges   / 4)
```

Both are individually valid lower bounds on the true remaining distance, so
their maximum is too. `heuristic(solved) = 0` (no misplaced pieces), and it
is verified in the test suite that the heuristic never exceeds a known
achievable upper bound on many random scrambles.

**Honesty about strength:** this is deliberately the simplest defensible
admissible heuristic (Option A from the project brief -- misplaced-piece
counting with the "at most 4 pieces per move" lower-bound argument), not a
pattern database. Its values are small (0-6 in practice) even for cubes
many moves from solved, so it prunes usefully but nowhere near as
aggressively as a real pattern database would. See "Limitations" below.

## Pruning

1. **No same-face repeats.** Two consecutive turns of the same face are
   always equivalent to one turn (or to nothing), so a sequence containing
   them is never a shortest solution -- discarding it can't remove an
   optimal solution.
2. **Canonical order for commuting opposite faces.** U and D (also L/R,
   F/B) commute: `U D` and `D U` produce the identical resulting cube. Only
   one of the two orderings is searched (the one with increasing
   `faceCanonicalRank`), which halves the redundant exploration of that
   pair without losing any reachable state.

Both rules only ever discard moves that are provably redundant given the
immediately preceding move, so neither can eliminate an optimal solution.
They cut the effective branching factor from 18 to roughly 13-15.

## Complexity Analysis

- **Cube state space:** ~4.3 x 10^19 reachable states (not computed by this
  project -- this is the well-known published value for the 3x3 cube group).
- **Move application:** O(1) amortized -- exactly the ≤8 cubies in the
  turned layer are touched, out of 20 total.
- **Cube copy:** O(1) -- 20 small fixed-size structs.
- **IDDFS memory:** O(d) where d is the current depth limit (the call
  stack); time is exponential in d with a branching factor of ~13-15.
- **IDA\* memory:** O(d) as well, for the same reason (depth-first).
- **IDA\* time:** exponential in the number of re-expansions needed, but in
  practice far fewer nodes than IDDFS at the same depth because of f-based
  pruning -- see the measured speedups below.
- **Heuristic computation:** O(20) per node (iterate all corners/edges).

## Benchmark Methodology

`benchmarks/benchmark.cpp` generates randomized scrambles at fixed depths
via `Scrambler`, solves each with a chosen solver, **independently verifies
every returned solution** by replaying it on the scrambled cube and
checking `isSolved()`, and aggregates timing/node-count statistics. All
numbers below come from actually running this binary (and a short
supplementary program for depths 9-10) in this project's build environment
-- see "Reproducing" below. No numbers are hand-typed or estimated.

**Hardware disclaimer:** these are wall-clock times measured on the
sandboxed container this project was built in. Absolute numbers will vary
on different hardware; the *relative* comparison between IDDFS and IDA* at
the same depth is the meaningful result.

## Benchmark Results (actually measured, 10 trials/depth unless noted)

### IDDFS (baseline)

| Depth | Solved | Avg time | Max time | Avg nodes expanded | Avg solution length |
|---|---|---|---|---|---|
| 1 | 10/10 | 0.0000s | 0.0000s | 8 | 1.0 |
| 2 | 10/10 | 0.0001s | 0.0002s | 139 | 2.0 |
| 3 | 10/10 | 0.0010s | 0.0019s | 2,217 | 3.0 |
| 4 | 10/10 | 0.0121s | 0.0184s | 30,088 | 3.9 |
| 5 | 10/10 | 0.1199s | 0.2055s | 300,234 | 4.9 |
| 6 | 10/10 | 2.0548s | 3.7011s | 4,800,976 | 5.9 |
| 7 | 10/10 | 21.8962s | 47.5698s | 52,309,411 | 6.6 |

### IDA* (main solver)

| Depth | Solved | Avg time | Max time | Avg nodes expanded | Avg solution length |
|---|---|---|---|---|---|
| 1 | 10/10 | 0.0000s | 0.0000s | 7 | 1.0 |
| 2 | 10/10 | 0.0000s | 0.0000s | 20 | 2.0 |
| 3 | 10/10 | 0.0001s | 0.0003s | 48 | 3.0 |
| 4 | 10/10 | 0.0003s | 0.0007s | 417 | 3.9 |
| 5 | 10/10 | 0.0028s | 0.0130s | 2,486 | 4.9 |
| 6 | 10/10 | 0.0186s | 0.0336s | 34,984 | 5.9 |
| 7 | 10/10 | 0.1831s | 0.4899s | 333,322 | 6.6 |
| 8 | 10/10 | 2.0296s | 4.9286s | 3,628,550 | 7.4 |
| 9 (5 trials) | 5/5 | 24.16s | 53.80s | 39,906,600 | 8.0 |

At depth 7, IDA* is roughly **120x faster** than IDDFS on average
(0.183s vs 21.9s) while returning solutions of the *same* optimal length --
this is the direct, measured payoff of the admissible heuristic.

At depth 10 a single sampled trial took 111.6s -- consistent with the trend
above (this heuristic's pruning power tapers off as scrambles get deeper,
see Limitations).

*(All solution lengths were independently verified by replaying them on the
scrambled cube; no verification failures occurred in any run performed
during development.)*

### Reproducing

```
cd build
./rcs_benchmark 10        # 10 trials per depth, depths 1-8, both solvers
```

## Build Instructions

Requires a C++17 compiler and CMake >= 3.14. No external dependencies.

```
mkdir build && cd build
cmake ..
cmake --build .
```

## Usage

```
./rubiks_solver --scramble "R U F' L2 D B'" --solver idastar --limit 12
./rubiks_solver --random 10 --seed 42 --solver idastar --limit 14
./rubiks_solver --benchmark 20 --depth 7 --solver iddfs
./rubiks_solver --help
```

## Testing

```
cd build
./rcs_tests
# or: ctest
```

The suite (568 assertions as of this build) covers:
- Cube move correctness (solved detection, move+inverse, 4x quarter turn = identity, double-turn equivalence)
- Scramble + inverse scramble returns to solved (50 randomized trials)
- Commuting/non-commuting face pairs
- Random 40-move sequences fully reversed return to solved (regression-style fuzzing)
- Heuristic admissibility (h=0 at goal, h never exceeds a known achievable upper bound)
- Solver correctness on the already-solved cube and on shallow scrambles
- **Every returned solution is independently replayed and checked to actually solve the cube** -- this is enforced everywhere a solver is used, including in the CLI and the benchmark, not just in the test suite.
- IDA* and IDDFS agreeing on optimal solution length (cross-checking two independent algorithms against each other)
- Move-string parsing

## Design Decisions

- **Cubie/rotation-matrix representation over facelets** -- see "Cube
  Representation" above.
- **Composition over inheritance for solvers** -- a one-method `Solver`
  interface, not a deep class hierarchy, because the two solvers' recursion
  bodies differ enough that sharing them would add more complexity than it
  removes.
- **No transposition/visited-state table** -- deliberately, to keep memory
  at O(depth) as claimed. A hash-based visited set would speed up search at
  the cost of the memory-complexity guarantee that is one of IDA*'s main
  selling points here.
- **No external test framework** -- a ~100-line custom harness keeps the
  build dependency-free, per the project brief.

## Limitations

- The heuristic is intentionally simple. It is a real, provably admissible
  lower bound, but a weak one -- corner/edge pattern databases (precomputed
  exact distances for all reachable configurations of a subset of pieces)
  give far tighter bounds and would let IDA* reach much deeper scrambles in
  the same time. This project stops short of that for the reasons discussed
  in the project brief: a full pattern database is a meaningfully larger
  and harder-to-explain undertaking.
- No transposition table, so some redundant work across sibling branches is
  possible (traded for the O(depth) memory guarantee).
- No graphical/colored cube rendering -- the cubie representation tracks
  position and orientation, not sticker colors, so output is move notation
  only.
- Measured benchmark numbers are specific to the machine they were run on
  and will differ on other hardware.

## Future Improvements

- A real corner pattern database (88,179,840 states = 8! x 3^7, indexable
  with a Lehmer-code-style rank, fitting in under 100MB as one byte per
  state) would sharply increase the depth reachable in a fixed time budget.
- A visited-state transposition table with a memory cap, trading some of
  the O(depth) guarantee for fewer redundant node expansions.
- A colored-facelet rendering layer on top of the existing cubie state, for
  a nicer CLI/GUI display.
- Symmetry reduction (the cube group has a 48-element symmetry group) to
  further shrink the effective search space.

## License

MIT (see LICENSE).
