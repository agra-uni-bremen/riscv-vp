"""Check the memory layout of the large32 platform.

    python3 tests/platform/check.py

large32-vp puts its memory at 0x80000000 and keeps the CLINT and the syscall region of tiny32
below it. The program sw/large32-memory writes and reads back a word 192 MB above the start of
memory and a CLINT register, and checks that brk returns a heap address above 0x80000000. It
exits with 0 only if all three checks pass. The check runs it with the default memory and with
memory that reaches the end of the 32 bit address space. A memory layout that overlaps the
peripherals or does not fit into the address space must end the run with an error.

The program runs for more than a million instructions. With tracing on (--trace-sequences),
the VP reports its progress, and that report must go to stderr: stdout carries the output of
the program. Tracing is off by default, and then there is no report, because the report shows
the last steps of the tracer.

The binaries come from vp/build/bin, or from the directory in VP_BIN_DIR. Build the program
first with `make -C sw/large32-memory`.
"""

import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent / "scripts"))
import vpbench  # noqa: E402


def run(vp, program, options):
    process = subprocess.run([str(vp), "--intercept-syscalls", "--quiet", *options, str(program)],
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                             env={**os.environ, "SYSTEMC_DISABLE_COPYRIGHT_MESSAGE": "1"}, timeout=60)
    return process.returncode, process.stdout, process.stderr


def main():
    try:
        vp = vpbench.find_vp("large32-vp")
        program = vpbench.resolve_program("sw/large32-memory")
    except vpbench.VpError as error:
        print(f"[platform-check] {error}")
        return 1

    two_gb = str(2 * 1024 * 1024 * 1024)
    # (name, options, expected exit code or None for any error, text the output must contain,
    #  whether the progress report must be on stderr (True), absent (False) or is not checked)
    cases = [
        ("default memory, traced", ["--trace-sequences"], 0, "", True),
        ("default memory, not traced by default", [], 0, "", False),
        ("default memory, tracing turned off", ["--trace-sequences", "--no-trace"], 0, "", False),
        ("memory up to the end of the address space", ["--memory-size", two_gb], 0, "", False),
        ("memory over the peripherals", ["--memory-start", "0"], None,
         "overlaps the CLINT and syscall region", None),
        ("memory past the address space", ["--memory-size", str(int(two_gb) + 1)], None,
         "does not fit into the 32 bit address space", None),
    ]

    failures = []
    for name, options, expected_code, expected_text, progress in cases:
        code, stdout, stderr = run(vp, program, options)
        output = stdout + stderr
        problem = ""
        if expected_code is None:
            # a negative return code is a signal, such as -11 for a segmentation fault
            if code <= 0 or expected_text not in output:
                problem = f"expected an error containing \"{expected_text}\""
        elif code != expected_code:
            problem = f"expected exit {expected_code}"
        elif progress is True and ("[Progress]" in stdout or "[Progress]" not in stderr):
            problem = "expected the progress report on stderr only"
        elif progress is False and "[Progress]" in output:
            problem = "expected no progress report"
        if not problem:
            print(f"ok    {name}")
        else:
            failures.append(name)
            print(f"FAIL  {name}: exit {code}, {problem}")
            for line in output.splitlines()[-5:]:
                print(f"      {line}")

    if failures:
        print(f"\n{len(failures)} platform cases failed: {', '.join(failures)}")
        return 1
    print("\nall platform cases pass")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
