# VP Core Agent Guide

This file contains repository-specific instructions for coding agents working on the VP.
This repository contains the SystemC RISC-V Virtual Prototype (VP). It simulates RISC-V
programs on several platforms and can optionally record execution traces to find hotspots and
candidates for application specific hardware. 

## Repository Layout

Most tasks only touch a handful of files.

- `vp/src/core`: the simulator core including fetch, decode and execute. `common` contains shared
  definitions; `rv32` and `rv64` implement the 32 and 64 bit RISC-V ISA.
- `vp/src/core/rv32/iss.h` and `iss.cpp`: the instruction set simulator. Almost any change to
  the core touches these files.
- `vp/src/core/common/instr.h`: instruction masks and encodings. `mmu.h`: memory management.
  `vp/src/core/rv32/mem.h`: memory transactions.
- `vp/src/trace`: execution sequence trees. `trace.h`/`trace.cpp` hold the node type that builds
  them, `tracer.h` the per core recorder the ISS drives, and `export_*.cpp` the outputs including
  the JITR JSON. `score.h` is the interface a `--scoring-library` plugin compiles against.
- `vp/src/platform`: the platforms. Each main models a different target or board. 
  The tiny and large platforms map the CLINT at 0x02000000 and the syscall device at
  0x02010000; each `*_main.cpp` defines its memory map in `bus.ports`. `platform/common`
  holds the peripherals that several platforms share (UARTs, PLICs, bus, memory);
  peripherals of one platform stay in its own directory, e.g. `basic` (timer, DMA, sensors,
  display, ethernet). The CLINT is in `vp/src/core/common`.
- `sw`: small example programs, including the programs of the trace tests.
- `tests`: the checks, see Tests below. `scripts/vpbench.py` is the helper they share with
  `scripts/snapshot.py`, see Snapshots.
- `docs`: the changelog, the glossary, the ExecPlans in `docs/plans` and the snapshots in
  `docs/snapshots`. `ROADMAP.md` lists the planned work.
- `img`, `env`: logo and the Qt display of the basic platform. Rarely relevant.
- `out`: the usual output directory for traces and test output. Never commit it.

## Working Principles

- Follow the repository's documented development policies.
  Use neighboring code as evidence of established practice, not as
  authority when it conflicts with current policy.
- Prefer the smallest change that fully solves the problem.
- Write code comments, documentation, tests, changelog entries, 
for the final design. Never preserve prompts, review chronology, former names,
  or abandoned approaches unless they remain necessary user-facing context.
- Apply
  Orwell's six rules for writing 
  to every category of prose, including reasoning, descriptions, commit
  messages, documentation, docstrings, comments, test text, diagnostics, and
  handoffs:

  1. Do not use a familiar metaphor, simile, or other figure of speech.
  2. Use a short word when it has the same meaning as a long word.
  3. Remove every word that does not add meaning.
  4. Use active voice when possible.
  5. Use everyday English instead of a foreign phrase, scientific word, or
     jargon term when this does not reduce precision.
  6. Break a rule before it makes the text unclear, incorrect, or needlessly
     difficult to read.

- Apply the relevant principles of ASD-STE100 Simplified Technical English: 
  use short, direct sentences; give each sentence one main idea; use one term for one meaning; and use explicit nouns instead of vague pronouns. These are mandatory style rules, not a claim of formal ASD-STE10 compliance.
- Base terminology and phrasing on repository usage and established precedents
  in the electronic design automation domain, compiler,
  and general computer science communities. Use the established term that most
  precisely matches the concept. If communities use different terms, explain the
  mapping once. Never invent synonyms for variety.
- Use the preferred terms in `docs/glossary.md`. Update the glossary in the same
  change when a public or potentially ambiguous term is introduced or
  changed.
- Use only ASCII in code and documentation (no em dash, ellipsis character or invisible
  characters).
- Add or update automated tests for every behavioral change. During
  development, run the narrowest relevant test first, then the required checks
  before handoff.
- Add tests that protect intended behavior or reproduce a concrete regression.
  Never test provisional implementation choices that are not part of the
  supported contract.
- Place tests in the corresponding test tree, organized by the subsystem that
  owns the behavior.
- Add an entry to `docs/changelog.md` for important changes a user or a fork has to know about.
- Update CLAUDE.md files with important concepts when necessary, but keep them concise. Do not add new lines to this file unless they are generally relevant for all use-cases. 
- Keep commit messages concise and easy to understand. 

## Building

The VP is C++20 and needs SystemC 3, which the submodule `vp/src/vendor/systemc` provides.
`make essential` builds only the commonly used targets; bugs in the others almost always show
in these as well. CI builds with every warning an error, so a change must build without
warnings. `vp/CMakePresets.json` has presets for Debug, RelWithDebInfo, AddressSanitizer and
the CI build.

A header on the include path must not have the name of a C library header: `-I` directories
come first also for `#include <...>`, so `syscall.h` once replaced the system `<syscall.h>`.

## Running

```bash
./vp/build/bin/tiny32-vp --intercept-syscalls "$program"
```

Tracing is off by default and the VP runs as a plain simulator. `--trace-sequences`, any trace
export (`-e` writes the JITR trace) or `--interactive` turns it on; `--no-trace` turns it off
again. With tracing on, the VP writes `[Progress] Executed N instructions` and the last five
steps to stderr every million instructions. Recording costs about five times the simulation.

```bash
./vp/build/bin/tiny32-vp --intercept-syscalls "$program" --output-file "$out_dir/" -e --performance-mode
```

`--performance-mode` raises the TLM quantum, so the core runs further ahead of the rest of the
simulation before synchronising. It halves the run time. Use it when the result does not depend
on when the core observes an interrupt or a peripheral. Every trace test case produces the same
trace with it as without. A switch given after it wins.

Direct memory access is on by default and is worth about 30 percent. `--no-dmi` turns it off,
which is only needed when something has to observe the core's memory traffic on the bus.

`--ask-before-trap` makes the core ask on the terminal before it traps for a disabled
extension, a disabled FPU or a misaligned access. By default it traps as specified.

## Tests

Run them after changes. Together they take under ten seconds. CI runs them too.

```bash
python3 tests/isa/check.py       # riscv-tests on test32-vp/test64-vp: does the VP execute correctly?
python3 tests/trace/check.py     # trace cases: did the trace change, and are they correct?
python3 tests/loader/check.py    # a program that cannot be loaded ends with an error that names it
python3 tests/platform/check.py  # large32-vp reaches memory above 32 MB and its peripherals
```

`tests/isa/suites.json` lists the known failures of the simulator with their reasons.
`tests/trace/check.py` compares each case against its committed reference, checks the trace
invariants (`invariants.py`), and compares the model cases node by node against an independent
reference model (`model.py`). `VP_DEVIATIONS` in `model.py` names where the tracer differs from
the meaning of the instructions. Fixing such a difference means: delete the entry, then record
the traces again with `--update`. A trace check failure starting with `invariant:` or `model:`
means the trace is wrong, not just changed. The READMEs in `tests/isa` and `tests/trace`
explain the output. `python3 tests/trace/invariants.py <out dir> --depth <d>` checks the trace
of any program.

Not covered yet: the platforms other than tiny32, tiny64, large32, basic and test32/64 are built
but never run, and the trace cases with C programs need a C library the CI image lacks.

## Roadmap

`ROADMAP.md` lists every planned or proposed feature with a status and a next step. Add an entry
when a feature is agreed, and change its status in the commit that changes the work.
Do not keep a history of completed work items in the file. 
Completed task are already fully described in the plan document. 

## ExecPlans

When writing complex features or significant refactors, use an ExecPlan (as
described in [`.claude/PLANS.md`](.claude/PLANS.md)) from design to
implementation. Keep one ExecPlan per independently implemented task and store
it under `docs/plans/<task-slug>.md`; the plan is a living record of that
task's decisions and progress.

## Important Concepts

### JITR and execution sequence trees

One JSON file per *root instruction* (`<program>ADD.json` holds every sequence of at most the
trace depth that starts with `ADD`). Each node is one dynamically executed instruction; a
root to node path is a contiguous executed sequence. The tree is a prefix tree.

| Field | Meaning |
| ----- | ------- |
| `instruction` | Mnemonic, e.g. `"ADD"` |
| `type` | Numeric instruction class from the VP |
| `weight` | Occurrences of this sequence during execution |
| `true_weight` | Non-overlapping occurrence count (the coverage numerator) |
| `register_sets` | `{"<pc>": {count, rd, rs1, rs2, predecessors}}` - **the PC is the key, a decimal string**. `predecessors` is `{"<pc>": count}` for the instruction that ran immediately before, summing to `count` |
| `dependencies_true/anti/output` | *Backward offsets* along the path (`1` = parent) |
| `inputs` / `outputs` | Union of source/destination register numbers |
| `parameters` | `[[pc, [[value, count], ...]], ...]` - the decoded immediate of every instruction carrying one, signed 64-bit, pc-ordered; branches and jumps record their **target PC**. Here PCs are JSON *numbers*. |
| `BranchOutcomes` | `{"<pc>": {offset, taken, not_taken}}`. `Direction`/`offsets` summarise taken executions only and exclude `JALR` |
| `format_version` | `"1.2"`, on the root node only |
| `children` | Nested nodes |

### Snapshots

Snapshots record what the VP costs and produces at one state of the repository: run time, peak
memory, counters, end registers and a trace digest per workload. They measure the effect of a
change across commits. Snapshots are **committed**, in `docs/snapshots/`, named
`<date>-<first 6 chars of the last commit id>.json`. The id is the *previous* commit on
purpose: the commit a snapshot documents does not exist until it has been taken.

```bash
python3 scripts/snapshot.py                                  # before the change
python3 scripts/snapshot.py                                  # after the change
python3 scripts/snapshot.py --compare docs/snapshots/OLD.json docs/snapshots/NEW.json
```

`--compare` prints the deltas.
The default set runs embench workloads from `--benchmarks DIR` (defaults to `../embench-iot`); `--set sw` needs only this repository. `docs/snapshots/README.md` has the details.
