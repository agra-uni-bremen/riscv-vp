"""Check that the VP reports a program it cannot load instead of crashing.

    python3 tests/loader/check.py

The VP maps the ELF file into memory before the simulation starts. A file that does not
exist or is empty must end the run with an error that names the file. A program with a
loadable segment that does not lie completely inside the memory of the platform must end the
run with an error that names the file and the segment: the check writes such programs, one
segment of 16 bytes each, for tiny32-vp (memory at 0x0, 32 MB) and large32-vp (memory at
0x80000000, 256 MB). A segmentation fault or a silent exit is a failure. A valid program must
still run, so that the check cannot pass because every run fails.

The binaries come from vp/build/bin, or from the directory in VP_BIN_DIR.
"""

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent / "scripts"))
import vpbench  # noqa: E402


def write_elf(path, address, size):
    """Write a 32 bit RISC-V executable with one loadable segment of `size` bytes at `address`."""
    elf_header_size, program_header_size = 52, 32
    data_offset = elf_header_size + program_header_size
    ident = b"\x7fELF" + bytes([1, 1, 1]) + bytes(9)  # 32 bit, little endian, version 1
    elf_header = ident + struct.pack("<HHIIIIIHHHHHH", 2, 243, 1, address, elf_header_size, 0, 0,
                                     elf_header_size, program_header_size, 1, 40, 0, 0)
    program_header = struct.pack("<8I", 1, data_offset, address, address, size, size, 5, 4)
    path.write_bytes(elf_header + program_header + bytes(size))


def run(vp, program):
    process = subprocess.run([str(vp), "--intercept-syscalls", str(program)],
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                             env={**os.environ, "SYSTEMC_DISABLE_COPYRIGHT_MESSAGE": "1"}, timeout=60)
    return process.returncode, process.stdout


def main():
    try:
        vp = vpbench.find_vp("tiny32-vp")
        large32 = vpbench.find_vp("large32-vp")
        valid = vpbench.resolve_program("sw/trace-test-minimal")
    except vpbench.VpError as error:
        print(f"[loader-check] {error}")
        return 1

    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        missing = Path(tmp) / "missing.elf"
        empty = Path(tmp) / "empty.elf"
        empty.write_bytes(b"")
        outside = Path(tmp) / "outside.elf"
        past_end = Path(tmp) / "past_end.elf"
        before_start = Path(tmp) / "before_start.elf"
        write_elf(outside, 0x80000000, 16)
        write_elf(past_end, 0x01FFFFF8, 16)
        write_elf(before_start, 0x7FFFFFF8, 16)
        cases = [
            ("missing file", vp, missing, f"cannot open '{missing}': No such file or directory"),
            ("empty file", vp, empty, f"cannot map '{empty}'"),
            ("segment outside the memory", vp, outside,
             f"cannot load '{outside}': the segment at 0x80000000-0x8000000f lies outside "
             "the memory at 0x0-0x1ffffff"),
            ("segment past the end of the memory", vp, past_end,
             f"cannot load '{past_end}': the segment at 0x1fffff8-0x2000007 does not fit into "
             "the memory at 0x0-0x1ffffff"),
            ("segment before the start of the memory", large32, before_start,
             f"cannot load '{before_start}': the segment at 0x7ffffff8-0x80000007 does not fit into "
             "the memory at 0x80000000-0x8fffffff"),
        ]
        for name, case_vp, program, expected in cases:
            code, output = run(case_vp, program)
            # a negative return code is a signal, such as -11 for a segmentation fault
            if code <= 0 or expected not in output:
                failures.append(name)
                print(f"FAIL  {name}: exit {code}, expected an error containing \"{expected}\"")
                for line in output.splitlines()[-5:]:
                    print(f"      {line}")
            else:
                print(f"ok    {name}")

    code, output = run(vp, valid)
    if code != 0:
        failures.append("valid program")
        print(f"FAIL  valid program: exit {code}")
        for line in output.splitlines()[-5:]:
            print(f"      {line}")
    else:
        print("ok    valid program")

    if failures:
        print(f"\n{len(failures)} loader cases failed: {', '.join(failures)}")
        return 1
    print("\nall loader cases pass")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
