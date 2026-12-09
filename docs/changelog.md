# Changelog

What changed, newest first. Add an entry with every change that a user or a fork of the VP has to know about.

## 2.0.0

Changes since version 1.2.2.

### Added

**Execution tracing.** The VP can record every executed instruction sequence up to a fixed
length, as one execution sequence tree per starting instruction, and export the trees as JSON
(the JITR format, `-e`), csv (`--csv`) or dot graphs (`--dot`). It ranks the sequences with a
scoring function, which can be loaded at run time from a shared library (`--scoring-library`,
interactive mode `-i`). Tracing is off by default. `--trace-sequences`, any trace export or
`-i` turns it on. The code is in `vp/src/trace`.

**`large32-vp`.** tiny32 with 256 MB of memory at 0x80000000 (up to 2 GB with `--memory-size`).

**`test64-vp`.** The `test32-vp` source built against the rv64 core.

**Tests.** `tests/isa/check.py` builds the riscv-tests ISA suites (a submodule at
`tests/isa/riscv-tests`) and runs them on `test32-vp` and `test64-vp`: I, M, A, C, F, D and the
machine and supervisor tests, 238 tests in about five seconds. 17 fail: check `tests/isa/suites.json`. 
`tests/trace/check.py` compares the trace of a set of programs with
committed references and against an independent reference model. `tests/loader` and
`tests/platform` check the ELF loader and the memory layout of `large32-vp`. ctest runs all of
them, and a GitHub workflow runs them on every push to master and on every pull request.

**`--performance-mode`.** Currently just raises the TLM quantum to 100000 ns, which halves the run time. 
Useful for workloads whose results do not depend on when the core observes an interrupt or a
peripheral.

**`--ask-before-trap`.** Asks on the terminal before raising the trap for a disabled
extension, a disabled FPU or a misaligned access, and continues if the answer is yes.

**Build presets and Makefile targets.** `vp/CMakePresets.json` has Release, RelWithDebInfo,
Debug, AddressSanitizer and CI presets. `make essential` builds only the commonly used VPs.
`make BUILD_TYPE=<type>` selects the CMake build type and reconfigures when it changes.

**Measurement snapshots.** `python3 scripts/snapshot.py` runs the VP over a benchmark set from
`scripts/benchmarks.json` and writes `docs/snapshots/<date>-<commit>.json` with the wall time,
peak memory, counters, end registers and a trace digest per workload. `--compare` prints the
difference between two snapshots and warns when they used different settings.

**Development workflow.** `ROADMAP.md` lists the planned work with a status and a next step.
Larger features follow an ExecPlan in `docs/plans/`, written as `.claude/PLANS.md` describes.
`CLAUDE.md` holds the guide for coding agents.

### Changed

**SystemC 3.0.2, C++20, CMake 3.24.** The SystemC submodule is at release 3.0.2
(IEEE 1666-2023) and the VP no longer builds against SystemC 2.3. SystemC builds from the
submodule in `<build>/systemc-build` with the build type of the VP, so it is optimised in a
Release build. `USE_SYSTEM_SYSTEMC=ON` uses an installed SystemC 3.

**The Makefile builds Release by default.** It built Debug before. A Release build defines
`NDEBUG`, so the asserts are off: use the RelWithDebInfo preset to keep them.

**Boost is down to `program_options`.** `iostreams`, `log`, `lexical_cast`, `format` and
`io/ios_state` are no longer needed.

**Direct memory access is the default.** Instruction fetch and load/store read the plain memory
ranges directly instead of sending a TLM transaction for each access, which makes a run about 30
percent faster. `--no-dmi`, `--no-instr-dmi` and `--no-data-dmi` turn it off. `--use-dmi`,
`--use-instr-dmi` and `--use-data-dmi` are still accepted and have no effect.

**The system call headers are `core/rv32/syscall_handler.h` and `core/rv64/syscall_handler.h`.**
With `-I core/rv32`, the old name `syscall.h` replaced the system `<syscall.h>`, which C++20
`<atomic>` includes. The newlib system call numbers are constants in `rv32::syscall_nr` and
`rv64::syscall_nr` instead of `SYS_<name>` macros, which had the names of the host's glibc macros.

**`test32-vp` exits 1 when a test fails** and prints `to-host: 1` on a pass. It exited 0 either
way.

**The VP reports overlapping bus ports at startup.** The bus answers with the first port whose
range contains an address, so a port that an earlier one overlaps is unreachable. A
`--memory-size` that makes memory cover the CLINT is now reported instead of silently hiding it.

**A compiler warning fails the CI build.** The code builds without warnings.

### Fixed

- Instruction fetch by direct memory access skipped address translation when paging was on.
- The rv64 instruction fetch proxy read eight bytes for a four byte instruction, past the end of
  memory at its last word.
- The MMU indexed its TLB with the reserved privilege level 1 from `mstatus.mpp` and wrote past
  the array.
- `RealCLINT` ran 1.7 percent fast (integer division in its clock divider), and a `mtimecmp` of
  all ones overflowed and fired the timer almost at once.
- The ELF loader rejected a segment ending on the last byte of memory, `get_heap_addr` did not
  always return an 8 byte aligned address, and an ELF file that cannot be opened or is empty now
  ends the run with an error.
- `FU540_PLIC` wrote through an uninitialised pointer in a Release build when it decoded an
  invalid privilege level.
