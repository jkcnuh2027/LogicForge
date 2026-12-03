# Relationship to the original coursework

The local Java repository was inspected to understand its organization and boundaries.
It contains W/F parsers, Boolean ASTs, expression visitors, VHDL transformations,
code-generation infrastructure, and tests. At inspection time, `Splitter` and
`Synthesizer` still threw `Todo351Exception`; those stages could not serve as a
working reference implementation. The course headers prohibit redistribution.

LogicForge is a new implementation of the general concepts, with original fixtures.
It does not include restricted Java files or staff tests and does not claim full
lab parity. In particular:

| Concept | C++ implementation |
| --- | --- |
| Lexing / recursive descent | Handwritten lexer and parser with source positions |
| AST and IR | Immutable shared expression nodes, lowered Boolean operators |
| Alternative parser generator | Not implemented; no Parboiled dependency |
| Desugaring | XOR, XNOR, NAND, NOR and bit equality lowered to AND/OR/NOT |
| Process splitting / synthesis | Complete branches lowered into per-signal mux equations |
| Component elaboration | Not implemented; one flat architecture only |
| Optimization | Boolean simplification and structural common subexpression sharing |
| Diagrams | DOT gate graph output |
| Simulation | Combinational waveform evaluation and generated C++ executable |
| Validation | Exhaustive small truth tables, randomized equivalence, rejection cases, sanitizers |

The resume should describe this C++ implementation as a new project dated December
2026, not as a completed C++ project from the original course term. CUDA, GPU kernel
profiling, ML compiler integration, and hierarchy elaboration are not implemented.
