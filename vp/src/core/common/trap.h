#pragma once

#include "../rv32/rvfi-dii/rvfi_dii_trace.h" 

enum ExceptionCode {
	// interrupt exception codes (mcause)
	EXC_U_SOFTWARE_INTERRUPT = 0,
	EXC_S_SOFTWARE_INTERRUPT = 1,
	EXC_M_SOFTWARE_INTERRUPT = 3,

	EXC_U_TIMER_INTERRUPT = 4,
	EXC_S_TIMER_INTERRUPT = 5,
	EXC_M_TIMER_INTERRUPT = 7,

	EXC_U_EXTERNAL_INTERRUPT = 8,
	EXC_S_EXTERNAL_INTERRUPT = 9,
	EXC_M_EXTERNAL_INTERRUPT = 11,

	// non-interrupt exception codes (mcause)
	EXC_INSTR_ADDR_MISALIGNED = 0,
	EXC_INSTR_ACCESS_FAULT = 1,
	EXC_ILLEGAL_INSTR = 2,
	EXC_BREAKPOINT = 3,
	EXC_LOAD_ADDR_MISALIGNED = 4,
	EXC_LOAD_ACCESS_FAULT = 5,
	EXC_STORE_AMO_ADDR_MISALIGNED = 6,
	EXC_STORE_AMO_ACCESS_FAULT = 7,

	EXC_ECALL_U_MODE = 8,
	EXC_ECALL_S_MODE = 9,
	EXC_ECALL_M_MODE = 11,

	EXC_INSTR_PAGE_FAULT = 12,
	EXC_LOAD_PAGE_FAULT = 13,
	EXC_STORE_AMO_PAGE_FAULT = 15,

	EXC_CHERI = 0x1c, //spandan

/*spandan--------------------------------*/
	// CHERI exception codes
	EXC_NONE = 0x00,
	EXC_LENGTH_VIOLATE = 0x01,
	EXC_TAG_VIOLATE = 0x02,
	EXC_SEAL_VIOLATE = 0x03,
	EXC_TYPE_VIOLATE = 0x04,
	EXC_SOFT_PERM_VIOLATE = 0x08,
	EXC_GLOBAL_VIOLATE = 0x10,
	EXC_PERM_EXECUTE_VIOLATE = 0x11,
	EXC_PERM_LOAD_VIOLATE = 0x12,
	EXC_PERM_STORE_VIOLATE = 0x13,
	EXC_PERM_LOAD_CAP_VIOLATE = 0x14,
	EXC_PERM_STORE_CAP_VIOLATE = 0x15,
	EXC_PERM_STORE_LOCAL_CAP_VIOLATE = 0x16,
	EXC_PERM_ASR_VIOLATE = 0x18,
	EXC_PERM_INVOKE_VIOLATE = 0x19,
	EXC_PERM_SET_CID_VIOLATE = 0x1c,
/*spandan--------------------------------*/
};

struct SimulationTrap {
	ExceptionCode reason;
	unsigned long mtval;
};

inline void raise_trap(ExceptionCode exc, unsigned long mtval) {
	throw SimulationTrap({exc, mtval});
}

inline void raise_trap(ExceptionCode exc, unsigned long mtval, rvfi_dii_trace_t* trace) {
	if (trace != nullptr) {
		// trace->rvfi_dii_pc_wdata = mtval;
		trace->rvfi_dii_trap = 1;
		// trace->rvfi_dii_rs1_addr = 0;
		// trace->rvfi_dii_rs2_addr = 0;
		// trace->rvfi_dii_mem_addr = 0;
	}
	raise_trap(exc, mtval);
}