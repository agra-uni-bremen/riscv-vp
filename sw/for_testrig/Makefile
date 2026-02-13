RISCV_PREFIX ?= /home/khqa/cheri/output/sdk/bin/
ARCH    ?= rv32ixcheri
ABI     ?= il32pc64d
ARCH_64    ?= rv64imafdxcheri
ABI_64     ?= l64pc128d

SYSROOT ?= /home/khqa/cheri/output/sdk/baremetal/baremetal-newlib-riscv32-purecap/riscv32-unknown-elf

SYSROOT_64 ?= /home/khqa/cheri/output/sdk/sysroot-riscv64-purecap
CHERI_INCLUDE = $(SYSROOT_64)/usr/include

BUILTINS ?= /home/khqa/cheri/output/sdk/baremetal/baremetal-riscv32-purecap/lib/libclang_rt.builtins-riscv32.a
BUILTINS_64 ?= $(SYSROOT_64)/usr/lib64/libcompiler_rt.a

override CC  = $(RISCV_PREFIX)clang
override LD  = $(RISCV_PREFIX)clang
override CXX = $(RISCV_PREFIX)clang++

CFLAGS  ?= -target riscv32-unknown-elf \
            -march=$(ARCH) \
            -mabi=$(ABI) \
            --sysroot=$(SYSROOT) \
             -fno-inline \
            -O2 -Wcheri -Wall -Wextra

CFLAGS_64  ?= -target riscv64-unknown-elf \
            -march=$(ARCH_64) \
            -mabi=$(ABI_64) \
            --sysroot=$(SYSROOT_64) \
            -I$(CHERI_INCLUDE)\
             -fno-inline -DRV64\
            -O2 -Wcheri -Wall -Wextra -nostdlib

LDFLAGS ?= -fuse-ld=lld \
           -rtlib=compiler-rt \
           -L$(SYSROOT)/lib \
            -lc -lm -lg \
            $(BUILTINS) \
            -Wl,-e,_start\
            -nodefaultlibs\
            -T link.ld \
            -Wl,--local-caprelocs=legacy\
            -static

LDFLAGS_64 ?= -fuse-ld=lld \
            -L$(SYSROOT_64)/lib \
            -Wl,-e,_start\
            -nodefaultlibs\
            -T link.ld \
            -Wl,--local-caprelocs=legacy\
            -static

TARGET = rv32.elf
TARGET_64 = rv64.elf
# Only object files are generated; source files stay untouched
SRCS := $(wildcard *.c *.S)

OBJDIR32 = build/rv32
OBJDIR64 = build/rv64

OBJS32 = $(SRCS:%=$(OBJDIR32)/%.o)
OBJS64 = $(SRCS:%=$(OBJDIR64)/%.o)

all: rv32 rv64

rv32: $(TARGET)

rv64: $(TARGET_64)

# ----- Build 32-bit -----
$(TARGET): $(OBJS32)
	$(LD) $(CFLAGS) $(OBJS32) -o $@ $(LDFLAGS)

# ----- Build 64-bit -----
$(TARGET_64): $(OBJS64)
	$(LD) $(CFLAGS_64) $(OBJS64) -o $@ $(LDFLAGS_64)


$(OBJDIR32)/%.c.o: %.c | $(OBJDIR32)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR32)/%.S.o: %.S | $(OBJDIR32)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR64)/%.c.o: %.c | $(OBJDIR64)
	$(CC) $(CFLAGS_64) -c $< -o $@

$(OBJDIR64)/%.S.o: %.S | $(OBJDIR64)
	$(CC) $(CFLAGS_64) -c $< -o $@

$(OBJDIR32):
	mkdir -p $(OBJDIR32)

$(OBJDIR64):
	mkdir -p $(OBJDIR64) 

# ============================
#   Tools & Clean
# ============================

objdump:
	$(RISCV_PREFIX)objdump -D $(TARGET) > dump.txt

clean:
	rm -rf $(OBJDIR32) $(OBJDIR64) $(TARGET) $(TARGET_64)

.PHONY: all clean objdump rv32 rv64

