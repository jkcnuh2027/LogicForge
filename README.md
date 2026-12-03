# LogicForge

A standalone C++17 compiler, optimizer, and simulator for a deliberately small,
combinational subset of VHDL. The project explores compiler correctness,
intermediate representations, common subexpression elimination, and measurable
performance tradeoffs. It is a CPU compiler project, not a CUDA or ML compiler.

## Build and run

Requires a C++17 compiler, Make, and Python 3 for integration tests. No third-party
C++ libraries are required. Graphviz is optional for rendering emitted DOT files.

```sh
make test
./build/logicforge ir examples/selector.vhd
./build/logicforge simulate examples/selector.vhd examples/selector.w
./build/logicforge dot examples/selector.vhd > build/circuit.dot
# Optional: dot -Tsvg build/circuit.dot > build/circuit.svg
./build/logicforge cpp examples/selector.vhd > build/simulator.cpp
clang++ -std=c++17 build/simulator.cpp -o build/simulator
./build/simulator 101
./build/logicforge stats examples/redundant.f --formula
make sanitize
make clean
make perf
```

`--no-opt` disables optimization for comparisons. The generated executable accepts
one bit string in the port declaration order and prints named output values.
Errors return a nonzero exit code. CMake is provided as an alternative build:
`cmake -S . -B build/cmake && cmake --build build/cmake && ctest --test-dir build/cmake`.
The Make workflow is the locally validated build path.

## Pipeline

1. A lexer tracks line/column locations and handles case-insensitive identifiers,
   Boolean literals, and VHDL comments.
2. A recursive descent parser builds immutable expression trees. Supported surface
   operators are lowered to a small Boolean IR (`not`, `and`, `or`, variables,
   constants); complete `if/else` branches become multiplexers. Each assigned signal
   in a process becomes a separate equation.
3. Semantic checks reject duplicate drivers, assignments to inputs, undriven
   references, combinational cycles, and incomplete process sensitivity lists.
4. Optimization applies constant folding, identities, double negation, idempotence,
   complements, absorption, and commutative canonicalization. Structural interning
   shares common expressions across equations, producing a DAG.
5. Backends produce Boolean formulas, Graphviz gate diagrams, waveform outputs,
   and standalone C++ simulators. Code generation emits each shared Boolean
   operation once as a temporary, in dependency order.

## Supported language and limits

- One entity and one architecture per VHDL input, scalar `bit` input/output ports,
  internal bit signals, and concurrent assignments.
- Unlabelled combinational processes with explicit sensitivity lists. Nested
  `if/then/else` is allowed; both branches must assign the same signals.
- Operators: `not`, `and`, `or`, `xor`, `xnor`, `nand`, `nor`, and bit equality.
  Parenthesize different logical operators rather than relying on C-like precedence.
- Boolean formula input: `x <= (a and b) or (not c);`. Free variables become inputs;
  assigned variables become outputs.
- Waveform input: `a: 0 1 0 1;`. All input waves must have equal length.

This is **not a full VHDL implementation**. It does not support hierarchy/component
elaboration, vectors, clocks, delays, events, latches, multiple design units, loops,
`elsif`, labelled processes, or repeated assignments to a signal within a process.
Simulation is combinational evaluation per sample, not an event/delta-cycle engine.
The optimizer is local and structural, not a SAT solver or a full synthesis tool.
Parsing and expression traversal are recursive; untrusted, extremely deep inputs
are outside the current scope. Equality supports single-bit comparisons only.

## Validation and benchmarks

`make test` runs operator truth tables, randomized optimization equivalence checks,
semantic rejection cases, waveform simulation, and compilation/execution of generated
C++ against an independent selector oracle. `make sanitize` repeats these tests under
AddressSanitizer and UndefinedBehaviorSanitizer.

`make perf` verifies all truth-table rows for synthetic repeated-expression workloads,
then reports IR node counts, optimization time, and interpreter time before/after
optimization. Both interpreter timings include dependency ordering and map allocation;
they are **not GPU kernel timings**. `make benchmark` separately measures CLI overhead.
See `benchmarks/RESULTS.md` for a recorded local run and its limitations.

## Background and attribution

Inspired by the compiler concepts in University of Waterloo ECE 351: waveforms,
Boolean formulas, and a small hardware-description language. The original course
repository contains redistribution restrictions and is not included. This project
uses newly written C++ implementation code, examples, and tests; no Java source,
course scaffolding, or staff test fixtures are bundled. It is not an official ECE 351
solution or a feature-complete translation of the labs. Development was assisted
by an AI coding agent; contributors should review and understand the implementation
before presenting or extending it.
