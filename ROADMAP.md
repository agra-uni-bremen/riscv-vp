# Roadmap

Where the VP stands, what is planned, and what to do next. One line per item; the detail lives
in the linked plan or study. Keep this file up to date.

**Status words:** `done`, implemented and in use. `partial`, part of it is implemented and the
entry says which. `in progress`, being worked on now. `planned`, agreed but not started.
`proposed`, an idea with a written case, not yet agreed.

*Last updated: 2026-12-09.*

## State of the repository

The repository builds without warnings. The ISA test suites run with the known failures listed
in [tests/isa/suites.json](tests/isa/suites.json), and every trace case matches its reference.

## Features and goals

| Item | Status | Where | Next step |
| --- | --- | --- | --- |
| Fix bugs found by the ISA suites | proposed | [tests/isa/suites.json](tests/isa/suites.json) | rv64 SRLI drops the upper 32 bits (a `(uint32_t)` cast in rv64 `iss.cpp`; the one line fix also fixes C.SRLI). rv64 lacks the trigger CSRs that rv32 has. FLW/FSW/FLD/FSD ignore `mstatus.FS`. A `minstret` write does not suppress its own increment. EBREAK throws in the direct runner instead of trapping. Sv32/Sv39 runs crash in `CombinedMemoryInterface` because the DMI bounds checks are asserts. Each fix removes a known failure |
| Unify the rv32 and rv64 ISS | proposed | [rv32](vp/src/core/rv32), [rv64](vp/src/core/rv64) | Decide whether to unify them. After normalising the word size, `iss.cpp` still differs in 1,135 of about 2,250 lines, `iss.h` in 105 of 444, and `mmu.h` only in the namespace name |
| Unify the platform mains | proposed | [vp/src/platform](vp/src/platform) | `tiny32-mc`/`tiny64-mc`, `linux`/`linux32` and `tiny32`/`tiny64` differ mainly in the `using namespace` line. The includes resolve through the rv32 or rv64 target, so each pair can be one source compiled twice with `-DRV_ARCH_NS=rv32/rv64` |
| Decode cache | proposed | [instr.cpp](vp/src/core/common/instr.cpp), `ISS::exec_step` | Every instruction is decoded again on every execution. Cache the decode, not the fetch: keep `load_instr(pc)` every step, then look up a direct mapped table indexed by pc bits and tagged with the fetched word. A tag mismatch is a miss, so a remap, an `SFENCE.VMA` and code written at run time need no invalidation |
| Flat per pc statistics | proposed | `register_sets` in [trace.h](vp/src/trace/trace.h) | The last tree lookup on the trace insert path, once per node per executed instruction, with 112 bytes of allocation per pc. 74.6 percent of nodes run at one pc, but the 3 percent with more than six pcs take 31 percent of the updates. Keep the first entry inline and the rest in a sorted array |
| Configurable pipeline | proposed | `ISS::exec_step` | Split `exec_step` by pipeline stage instead of by extension |
| Code formatting | proposed | [.clang-format](.clang-format) | `.clang-format` matches the code style. Decide whether to reformat the about 3,400 lines that differ from it, or to format only changed lines with `git clang-format` |

## Open decisions

- `tiny32` and `tiny64` use `RealCLINT`, which follows the wall clock. The other single core
  platforms use the simulated time `CLINT<1>`. So a program that reads `mtime` on `tiny32-vp`
  retires a different number of instructions on each run, and its trace is not reproducible.
  `hwitl` is the one platform that needs wall clock time.
- `InstructionBuffer` in [rv32/iss.h](vp/src/core/rv32/iss.h) is not used and rv64 has none.
  Using it would halve the fetches for compressed code, which is about half of an rv32imc
  program.
