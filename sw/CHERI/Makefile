OBJECTS  = main.o cheri.o bootstrap.o
CFLAGS   = -march=rv32i_ucheri -mabi=ilp32
LDFLAGS  = -nostartfiles -Wl,--no-relax

#ifdef DEBUG
DEBUGFLAG = -ggdb
#else
DEBUGFLAG = 
#endif

include ../Makefile.common
