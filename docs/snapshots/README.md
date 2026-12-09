# Measurement snapshots

One file per measurement of what the VP costs: wall time, peak memory, the counters it
reported, the register file at the end of each run, and a digest of the trace it produced.
They are committed so two points in the repository's history can be subtracted.

Take one with `python3 scripts/snapshot.py` and compare two with
`python3 scripts/snapshot.py --compare OLD NEW`, which warns when the two runs used
different settings. `scripts/benchmarks.json` names the benchmark sets. The default set runs
embench workloads, which live outside this repository (`../embench-iot` by default, or
`--benchmarks DIR`); the `sw` set needs only this repository and a cross compiler.

By default a snapshot runs with `-e`, so it measures the VP with tracing on. To measure the
simulator alone, pass flags without a trace export, for example `--flags=--performance-mode`. A single flag needs the `=` form.

## Naming

`<date>-<first 6 characters of the last commit>.json`. The commit is the *previous* one on
purpose: the commit a snapshot documents does not exist until the snapshot has been taken.

A second measurement against the same commit takes a suffix saying what it is, for example
`<date>-<commit>-before-<change>.json`. Take such a pair to bracket a change: the same commit,
measured before and after, because a machine can drift by about half a percent during a
session and a single comparison cannot resolve anything smaller.

Every file records the commit, the branch, whether the tree was dirty, the build options
that change what the VP does, and the machine, so a comparison can say when two numbers are
not comparable instead of reporting the difference as a result.

## What the recorded flags do not cover

A snapshot records the flags it passed, not the defaults of the VP. When a change moves a
default, note it here with its date, so a comparison across that date does not attribute the
change to the commit.
