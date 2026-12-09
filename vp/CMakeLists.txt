cmake_minimum_required(VERSION 3.24)
project(riscv-vp
	VERSION 2.0.0
)

option(USE_SYSTEM_SYSTEMC "use systemc version provided by the system" OFF)

# maximum length of the traced instruction sequences. Nodes keep static arrays of this size,
# so it is fixed at compile time. The effective depth can be lowered at runtime with --trace-depth.
set(INSTRUCTION_TREE_DEPTH "" CACHE STRING "maximum instruction tree depth (default: 20, see vp/src/trace/trace.h)")

# optional trace features, see vp/src/trace/trace.h
option(NO_TRACE_PARAMETER_IMMEDIATES "do not record decoded immediates (smaller traces, faster)" OFF)
option(NO_TRACE_PREDECESSOR_PCS "do not record predecessor pcs per register set" OFF)
option(NO_TRACE_BRANCH_OUTCOMES "do not record per-pc branch taken/not-taken counts" OFF)
option(TRACE_ROOT_PARAMETERS "also record parameters on the root node of each tree" ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

set(CMAKE_CXX_STANDARD 20)
# Keep whatever the caller passed in -DCMAKE_CXX_FLAGS and only add the warnings on top, so a
# sanitizer given on the command line or by a preset in CMakePresets.json stays in effect:
#   cmake --preset asan && cmake --build --preset asan
set(CMAKE_CXX_FLAGS "-Wall -Wextra -Wno-unused-parameter -Wpedantic ${CMAKE_CXX_FLAGS}")
set(CMAKE_CXX_FLAGS_DEBUG "-g3")
# -DNDEBUG is what CMake puts in a Release build itself. This project overrode the variable
# without it, so a Release build ran all 237 asserts, several of them on the per instruction
# path, which cost about 1.6 percent over the embench set.
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
# Optimised and still self checking: the same speed class as Release with the asserts live.
# Use it while changing the ISS, and Release to measure or to run a benchmark.
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g")

if(INSTRUCTION_TREE_DEPTH)
	add_compile_definitions(INSTRUCTION_TREE_DEPTH=${INSTRUCTION_TREE_DEPTH})
endif()
foreach(TRACE_FLAG NO_TRACE_PARAMETER_IMMEDIATES NO_TRACE_PREDECESSOR_PCS NO_TRACE_BRANCH_OUTCOMES TRACE_ROOT_PARAMETERS)
	if(${TRACE_FLAG})
		add_compile_definitions(${TRACE_FLAG})
	endif()
endforeach()

# Allows running tests without invoking `make install` first.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

set(CMAKE_INSTALL_PREFIX ${CMAKE_BINARY_DIR})

include(cmake/AddGitSubmodule.cmake)

find_package(Boost REQUIRED COMPONENTS program_options)

if(USE_SYSTEM_SYSTEMC)
	# A SystemC installed with CMake provides this package. Without it, the targets link
	# libsystemc by name and the compiler must find the headers in its default paths.
	find_package(SystemCLanguage 3 CONFIG)
endif()

add_subdirectory(src)

enable_testing()
list(APPEND CMAKE_CTEST_ARGUMENTS "--verbose")

add_test(NAME libgdb
	COMMAND ./test.sh
	WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/tests/libgdb")
add_test(NAME gdb
	COMMAND ./test.sh
	WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/tests/gdb")
add_test(NAME integration
	COMMAND ./test.sh
	WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/tests/integration")
add_test(NAME sw
	COMMAND ./test.sh
	WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/../sw")

# Checks that the trace the VP writes is the trace it wrote before. It takes about two
# seconds and needs no cross compiler, only the example programs under sw/ to have been built
# once. --ci leaves out the cases whose program needs a C library: their binary, and with it
# the reference, depends on the cross compiler. Run tests/trace/check.py for every case.
add_test(NAME trace
	COMMAND ./test.sh --ci
	WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/../tests/trace")

# Runs the riscv-tests ISA suites (tests/isa/riscv-tests) on test32-vp and test64-vp and
# compares the results against tests/isa/suites.json. Needs the bare metal cross compiler.
add_test(NAME isa
	COMMAND python3 check.py
	WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/../tests/isa")

# Checks that a program the VP cannot load ends with an error that names the file.
add_test(NAME loader
	COMMAND python3 check.py
	WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/../tests/loader")

# Checks the memory layout of large32-vp. Needs sw/large32-memory to have been built.
add_test(NAME platform
	COMMAND python3 check.py
	WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/../tests/platform")

set_tests_properties(gdb integration sw PROPERTIES ENVIRONMENT
	PATH=$ENV{PATH}:${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
set_tests_properties(trace isa loader platform PROPERTIES ENVIRONMENT
	VP_BIN_DIR=${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
set_tests_properties(libgdb PROPERTIES ENVIRONMENT
	RISCV_VP_BASE=${CMAKE_CURRENT_SOURCE_DIR}/..)

# Minimal build target: build a subset of platform binaries in one CMake target
# so `cmake --build --target minimal` shows a unified progress indicator.
add_custom_target(minimal
	DEPENDS
		riscv-vp
		linux-vp
		linux32-vp
		tiny32-vp
		large32-vp
		tiny64-vp
		tiny32-mc
		tiny64-mc
		microrv32-vp
	COMMENT "Build minimal set of riscv-vp binaries (no GUI/hwitl/virtual-breadboard/test32)"
)

# The binaries a change is normally checked against. tiny64-vp is here because the trace
# reference check runs a case on it, and a stale binary would pass that case silently.
# test32-vp and test64-vp run the ISA suites in tests/isa.
add_custom_target(essential
	DEPENDS
		riscv-vp
		linux32-vp
		tiny32-vp
		large32-vp
		tiny64-vp
		microrv32-vp
		test32-vp
		test64-vp
	COMMENT "Build essential set of riscv-vp binaries (no GUI/hwitl/virtual-breadboard)"
)
