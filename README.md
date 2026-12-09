# RISC-V based Virtual Prototype (VP)

<p align="center">
  <img src="./img/riscv-vp_logo.png" alt="RISC-V based Virtual Prototype (VP)" width="250"/>
</p>

### Key features of our VP:

 - RV32GC and RV64GC core support (i.e. RV32IMAFDC and RV64IMAFDC)
 - Implemented in SystemC TLM-2.0 (SystemC 3)
 - SW debug capabilities (GDB RSP interface) with Eclipse
 - Virtual Breadboard GUI (interactive IO) featuring C++ and Lua modeled digital devices (separate repository)
 - FreeRTOS, RIOT, Zephyr, Linux support
 - Generic and configurable bus
 - CLINT and PLIC-based interrupt controller + additional peripherals
 - Instruction-based timing model + annotated TLM 2.0 transaction delays
 - Peripherals, e.g. display, flash controller, preliminary ethernet
 - Example configuration for the SiFive HiFive1 (currently only Rev. A) board available
 - Support for simulation of multi-core platforms
 - Machine-, Supervisor- and User-mode (including user traps) privilege levels and CSRs
 - Virtual memory support (Sv32, Sv39, Sv48)
 - Optional execution tracing: records which instruction sequences a program executes and how
   often, to find candidates for application specific hardware optimizations (see [Execution tracing](#execution-tracing))
 - Checked against the riscv-tests ISA test suites

For related information, e.g. verification, please visit https://www.informatik.uni-bremen.de/agra/projects/risc-v/ or contact <riscv@informatik.uni-bremen.de>.
We accept pull requests and in general contributions are very welcome.
If you are using the RISC-V VP in a scientific paper, please cite https://doi.org/10.1016/j.sysarc.2020.101756. For the Virtual Breadboard GUI, please refer to https://www.mdpi.com/2079-9268/12/4/52. For the execution tracing, please refer to https://doi.org/10.23919/DATE69613.2026.11539431.

[docs/changelog.md](docs/changelog.md) lists what changed in version 2.0.

In the following we provide build instructions and how to compile and run software on the VP.


#### 1) Build requirements

The VP needs a C++20 compiler (GCC 13 and Clang 18 are tested), CMake 3.24 or newer and the
Boost `program_options` library. SystemC 3 is a submodule and is built together with the VP.

On Ubuntu 24.04, install these:
```bash
sudo apt-get install build-essential cmake git libboost-program-options-dev
```

On Fedora, following actions are required:
```bash
sudo dnf install cmake git boost-devel
sudo dnf groupinstall "C Development Tools and Libraries"
```

The display of the basic platform (`make all`, see below) also needs Qt 5, e.g. `qtbase5-dev` on Ubuntu.

#### 2) Build this RISC-V Virtual Prototype:

Check out all submodules (`git submodule update --init --recursive`), and type `make`. This
configures the build in *vp/build*, builds SystemC from the submodule, builds every VP and copies
the binaries into *vp/build/bin*.

Further targets and settings:

| Command | Effect |
| --- | --- |
| `make all` | also builds the display of the basic platform (requires Qt 5) |
| `make essential` | only the commonly used VPs (riscv-vp, linux32-vp, tiny32-vp, large32-vp, tiny64-vp, microrv32-vp, test32-vp, test64-vp) |
| `make BUILD_TYPE=Debug` | a different CMake build type (default: Release) |
| `make USE_SYSTEM_SYSTEMC=ON` | use an installed SystemC 3 instead of the submodule |
| `make clean` | removes *vp/build* |

`vp/CMakePresets.json` has presets for other configurations, such as a debug build or one with
AddressSanitizer:
```bash
cd vp && cmake --preset debug && cmake --build --preset debug
```

#### 3) Building the interactive environment GUI (`vp-breadboard`)

The GUI for interacting with the VP has moved to [https://github.com/agra-uni-bremen/virtual-breadboard](https://github.com/agra-uni-bremen/virtual-breadboard).

#### 4) Building SW examples using the GNU toolchain

##### Requirements

In order to test the software examples, a configured RISC-V GNU toolchain is required in your `$PATH`.
Several standard packages are required to build the toolchain.
For more information on prerequisites for the RISC-V GNU toolchain visit https://github.com/riscv/riscv-gnu-toolchain.
With the packages installed, the toolchain can be build as follows:

```bash
# in some source folder
git clone https://github.com/riscv/riscv-gnu-toolchain.git
cd riscv-gnu-toolchain
git submodule update --init --recursive # this may take a while
./configure --prefix=$(pwd)/../riscv-gnu-toolchain-dist-rv32imac-ilp32 --with-arch=rv32imac --with-abi=ilp32
make -j$(nproc)
```

If wanted, move the `riscv-gnu-toolchain-dist-rv32imac-ilp32` folder to your `/opt/` folder and add it to your path in your `~/.bashrc`
(e.g. `PATH=$PATH:/opt/riscv-gnu-toolchain-dist-rv32imac-ilp32/bin`)

Alternatively, many distributions ship a cross compiler, e.g. `gcc-riscv64-unknown-elf` and
`picolibc-riscv64-unknown-elf` on Ubuntu. Set `RISCV_PREFIX` to its prefix if it is not `riscv32-unknown-elf-`.

##### Running the examples

In *sw*:

```bash
cd simple-sensor    # can be replaced with different example
make                # (requires RISC-V GNU toolchain in PATH)
make sim            # (requires *riscv-vp*, i.e. *vp/build/bin/riscv-vp*, executable in PATH)
```

A program can also be run directly:

```bash
./vp/build/bin/tiny32-vp --intercept-syscalls sw/basic-c/main
```

`tiny32-vp` has 32 MB of memory at address 0. `large32-vp` places 256 MB (up to 2 GB with
`--memory-size`) at 0x80000000 for programs that do not fit. Link them with `-Wl,-Ttext-segment=0x80000000`.

Useful options (see `--help` of each VP for all of them):

| Option | Effect |
| --- | --- |
| `--intercept-syscalls` | handle newlib system calls in the ISS |
| `--debug-mode` | wait for a GDB connection (port 5005, change with `--debug-port`) |
| `--trace-mode` | print every executed instruction |
| `--performance-mode` | trade timing accuracy for speed, about twice as fast. Use it for a workload whose result does not depend on when the core observes an interrupt or a peripheral |
| `--no-dmi` | send every fetch, load and store over the TLM bus instead of using direct memory access, about a third slower. Only needed when something has to observe the memory traffic on the bus |
| `--ask-before-trap` | ask on the terminal before raising the trap for a disabled extension, a disabled FPU or a misaligned access |
| `--quiet` | do not print the register values on exit |

#### Alternative Setup: Docker

Instead of compiling the riscv-vp manually, a `Dockerfile` is also
provided which eases this process. In order to build a Docker image from
this file run the following command:

	$ docker build -t riscv-vp .

Afterwards, start a new Docker container using:

	$ docker run --rm -it riscv-vp

Within this Docker container, the riscv-vp source tree is available in
`/home/riscv-vp/riscv-vp/`. A RISC-V cross compiler toolchain is also
part of the container. As such, it is possible to compile and run any of
the examples from the `./sw` subdirectory in this container. For
example:

	$ cd /home/riscv-vp/riscv-vp/sw/basic-c/
	$ make
	$ make sim

#### Execution tracing

The execution tracing finds candidates for application-specific hardware optimizations: it records every executed
instruction sequence up to a fixed length and how often it ran, as one *execution sequence tree*
per starting instruction. Each node of a tree is one executed instruction, and each path from
the root is a sequence the program executed, with its register dependencies, immediates, branch
outcomes and memory accesses.

Tracing is off by default. It is on when one
of the following options is given:

| Option | Effect |
| --- | --- |
| `--trace-sequences` | record the trees and print the best sequences after the run |
| `-e` / `--export-full` | write the trees as JSON (the JITR format), one file per tree |
| `--dot` | write the trees as dot graphs |
| `--csv` | write one csv row per node of every tree |
| `--seq` | write the best sequences, their sub sequences and variants as one JSON file |
| `--coverage-csv [file]` | write the best sequences with their coverage as csv |
| `-i` / `--interactive` | keep the trees after the run and take commands, e.g. to load scoring functions from `--scoring-library` |

`--output-file <directory>/` selects the directory the files are written into. The VP does not create it. 
`--trace-depth <n>` lowers the length of the recorded sequences, and `--no-trace`
turns tracing off again. Recording costs about five times the simulation, so combine it with
`--performance-mode` for long benchmarks:

```bash
mkdir -p out
./vp/build/bin/tiny32-vp --intercept-syscalls sw/basic-c/main --output-file out/ -e --performance-mode
```

The exported trees are read by the RETrace framework. Every tree carries a `format_version`
(currently `1.2`, defined as `TRACE_FORMAT_VERSION` in `vp/src/trace/trace.h`). The minor version
changes when fields are added, the major version when existing fields change meaning.

The maximum sequence length and the optional parts of the trace are fixed at compile time:

| CMake option | Effect |
| --- | --- |
| `-DINSTRUCTION_TREE_DEPTH=<n>` | maximum sequence length (default 20). `--trace-depth` can lower it at run time |
| `-DNO_TRACE_PARAMETER_IMMEDIATES=ON` | do not record decoded immediates |
| `-DNO_TRACE_PREDECESSOR_PCS=ON` | do not record predecessor pcs |
| `-DNO_TRACE_BRANCH_OUTCOMES=ON` | do not record per pc branch outcomes |
| `-DTRACE_ROOT_PARAMETERS=OFF` | do not record parameters on the root node of each tree |
| `-DCMAKE_CXX_FLAGS=-DNO_EXECUTION_TRACING` | leave the tracing out of the core |

The concepts behind the execution tracing are described in
[this paper introducing it](https://ieeexplore.ieee.org/abstract/document/10272131) and in
[this paper with the latest results](https://doi.org/10.23919/DATE69613.2026.11539431).

#### Tests

```bash
python3 tests/isa/check.py       # riscv-tests ISA suites on test32-vp and test64-vp
python3 tests/trace/check.py     # execution traces against their committed references
python3 tests/loader/check.py    # a program that cannot be loaded ends with an error that names it
python3 tests/platform/check.py  # memory layout of large32-vp
```

They need a RISC-V cross compiler and the VPs from `make essential`; the trace and platform
checks also need the programs under *sw* built (`make -C sw/<program>`). `cd vp/build && ctest`
runs them together with the GDB and integration tests. The READMEs in *tests/isa* and
*tests/trace* explain the output.

#### FAQ

**Q:** How do I exit the VP?

**A:** All VPs use the input TTY in raw mode and forward all control
characters to the guest. For this reason, one cannot use Ctrl-c to exit
the VP. Instead, press Ctrl-a to enter command mode and press Ctrl-x to
exit the VP.

**Q:** How do I emit a Ctrl-a control character?

**A:** Enter control mode using Ctrl-a and press Ctrl-a again to send a
literal Ctrl-a control character to the guest.

#### Acknowledgements:

This work was supported in part by the German Federal Ministry of Education and Research (BMBF) within the project CONFIRM under contract no. 16ES0565 and within the project SATiSFy under contract no. 16KIS0821K and within the project VerSys under contract no. 01IW19001 and within the project Scale4Edge under contract no. 16ME0127, and by the University of Bremen's graduate school SyDe, funded by the German Excellence Initiative.
The execution tracing was supported in part by the German Federal Ministry of Research, Technology and Space (BMFTR) within the projects Scale4Edge under grant no. 16ME0127, ECXL under grant no. 01IW22002 and VE-HEP under grant no. 16KIS1342.
