# Checks the large32 memory layout: memory above 32 MB holds data, the CLINT still answers
# below the memory, and brk returns a heap address above 0x80000000. Then runs long enough for
# the VP to report progress. Exits with 0 on success, 1 if the memory check fails, 2 if the
# CLINT check fails and 3 if the brk check fails.

.globl _start

.equ FAR_ADDR,     0x8c000000   # 192 MB above the start of memory
.equ MEMORY_START, 0x80000000
.equ MTIMECMP,     0x02004000   # CLINT mtimecmp of hart 0
.equ PATTERN,      0x12345678
.equ SYS_BRK,      214
.equ LOOP_COUNT,   600000       # 2 instructions each, more than the VP's progress interval

.macro SYS_EXIT, exit_code
	addi a7, zero, 93
	addi a0, zero, \exit_code
	ecall
.endm

_start:
	li t0, FAR_ADDR
	li t1, PATTERN
	sw t1, 0(t0)
	lw t2, 0(t0)
	bne t1, t2, memory_fail

	li t0, MTIMECMP
	sw t1, 0(t0)
	lw t2, 0(t0)
	bne t1, t2, clint_fail

	# brk(0) returns the start of the heap, which is after the program
	li a7, SYS_BRK
	li a0, 0
	ecall
	li t0, MEMORY_START
	bltu a0, t0, brk_fail

	li t0, LOOP_COUNT
loop:
	addi t0, t0, -1
	bnez t0, loop

	SYS_EXIT 0

memory_fail:
	SYS_EXIT 1

clint_fail:
	SYS_EXIT 2

brk_fail:
	SYS_EXIT 3
