.globl _start
.globl main

_start:
# mul a5, a6, a6
jal main

# call exit (SYS_EXIT=93) with exit code 0 (argument in a0)
li a7,93
li a0,0
ecall
