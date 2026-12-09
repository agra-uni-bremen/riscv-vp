(glossary)=

# Glossary

This glossary records preferred terms. 

Update this page at the same time when introducing or changing a public
or potentially ambiguous term. Each new entry must name the preferred term, list
accepted aliases, and be understandable without detailed knowledge of the
implementation.

## Terms and abbreviations

```{glossary}
:sorted:

execution sequence tree
  **Preferred term:** execution sequence tree.
  The compressed record of what a program executed, one tree per starting
  instruction. Each node is one dynamically executed instruction and each path
  from the root is a contiguous {term}`sequence` the program ran, with the number
  of times it ran.

JITR
  **Preferred term:** JITR. **Accepted aliases:** JITR trace, full export. The
  JSON format the VP writes with `-e` (`--export-full`): one file per
  {term}`execution sequence tree`, read by the RETrace framework. Its version is
  `TRACE_FORMAT_VERSION` in `vp/src/trace/trace.h`.

ISA test suite
  **Preferred term:** ISA test suite. **Accepted aliases:** riscv-tests, the name
  of the upstream project. The self checking assembly programs in
  `tests/isa/riscv-tests`, one directory per extension and privilege level, for
  example `rv32ui` (user level base integer). Each program reports pass or the
  number of the failing test case through the `tohost` symbol.

snapshot
  **Preferred term:** snapshot. **Accepted aliases:** none. A committed record
  in `docs/snapshots/` of what the VP produced and cost for a fixed set of
  workloads and settings, so a change can be compared against what the VP
  produced before. Named for the commit *before* the work it documents.

trace invariant
  **Preferred term:** trace invariant. **Accepted aliases:** none. A property
  every JITR trace must have, whatever program produced it. Checked by
  `tests/trace/invariants.py`.

VP
Virtual Prototype
  **Preferred term:** VP. **Accepted expansion:** Virtual Prototype. 
  SystemC based Simulator.

sequence
  **Preferred term:** sequence. **Accepted aliases:** window, n-gram (the term related work uses for the
  same construct). A contiguous run of
  executed instructions, which is what a path in an
  {term}`execution sequence tree` is and what a custom instruction replaces. A
  value the window reads and does not produce is an operand; a value it produces
  and something else reads is a result.
```
