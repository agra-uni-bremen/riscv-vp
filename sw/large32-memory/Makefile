OBJECTS  = main.o
CFLAGS   = -march=rv32i -mabi=ilp32
LDFLAGS  = -nostdlib -Wl,--no-relax -Wl,-Ttext-segment=0x80000000
VP       = large32-vp
VP_FLAGS = --intercept-syscalls --error-on-zero-traphandler=true

include ../Makefile.common
