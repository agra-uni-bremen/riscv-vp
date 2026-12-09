#pragma once

#include "core/common/bus_lock_if.h"
#include "core/common/clint_if.h"
#include "core/common/core_defs.h"
#include "core/common/instr.h"
#include "core/common/irq_if.h"
#include "core/common/trap.h"
#include "core/common/debug.h"
#include "csr.h"
#include "fp.h"
#include "mem_if.h"
#include "syscall_if.h"
#include "util/common.h"

#include "trace/tracer.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <unordered_set>
#include <vector>

#include <tlm_utils/simple_initiator_socket.h>
#include <tlm_utils/tlm_quantumkeeper.h>
#include <systemc>

#include <list>
//#include <queue>

#define BYTE_TO_BINARY_PATTERN "%c%c%c%c%c%c%c%c"
#define BYTE_TO_BINARY(byte)  \
  (byte & 0x80 ? '1' : '0'), \
  (byte & 0x40 ? '1' : '0'), \
  (byte & 0x20 ? '1' : '0'), \
  (byte & 0x10 ? '1' : '0'), \
  (byte & 0x08 ? '1' : '0'), \
  (byte & 0x04 ? '1' : '0'), \
  (byte & 0x02 ? '1' : '0'), \
  (byte & 0x01 ? '1' : '0')


namespace rv64 {

struct RegFile {
	static constexpr unsigned NUM_REGS = 32;

	int64_t regs[NUM_REGS];

	RegFile();

	RegFile(const RegFile &other);

	void write(uint64_t index, int64_t value);

	int64_t read(uint64_t index);

	uint64_t shamt_w(uint64_t index);

	uint64_t shamt(uint64_t index);

	int64_t &operator[](const uint64_t idx);

	void show();

	enum e {
		x0 = 0,
		x1,
		x2,
		x3,
		x4,
		x5,
		x6,
		x7,
		x8,
		x9,
		x10,
		x11,
		x12,
		x13,
		x14,
		x15,
		x16,
		x17,
		x18,
		x19,
		x20,
		x21,
		x22,
		x23,
		x24,
		x25,
		x26,
		x27,
		x28,
		x29,
		x30,
		x31,

		zero = x0,
		ra = x1,
		sp = x2,
		gp = x3,
		tp = x4,
		t0 = x5,
		t1 = x6,
		t2 = x7,
		s0 = x8,
		fp = x8,
		s1 = x9,
		a0 = x10,
		a1 = x11,
		a2 = x12,
		a3 = x13,
		a4 = x14,
		a5 = x15,
		a6 = x16,
		a7 = x17,
		s2 = x18,
		s3 = x19,
		s4 = x20,
		s5 = x21,
		s6 = x22,
		s7 = x23,
		s8 = x24,
		s9 = x25,
		s10 = x26,
		s11 = x27,
		t3 = x28,
		t4 = x29,
		t5 = x30,
		t6 = x31,
	};
};

// NOTE: on this branch, currently the *simple-timing* model is still directly
// integrated in the ISS. Merge the *timedb* branch to use the timing_if.
struct ISS;

struct timing_if {
	virtual ~timing_if() {}

	virtual void update_timing(Instruction instr, Opcode::Mapping op, ISS &iss) = 0;
};

struct PendingInterrupts {
	PrivilegeLevel target_mode;
	uint64_t pending;
};

struct ISS : public external_interrupt_target, public clint_interrupt_target, public iss_syscall_if, public debug_target_if {
	clint_if *clint = nullptr;
	instr_memory_if *instr_mem = nullptr;
	data_memory_if *mem = nullptr;
	syscall_emulator_if *sys = nullptr;  // optional, if provided, the iss will intercept and handle syscalls directly
	RegFile regs;
	FpRegs fp_regs;
	uint64_t pc = 0;
	uint64_t last_pc = 0;
	bool trace = false;
	bool shall_exit = false;
	bool ignore_wfi = false;
    bool error_on_zero_traphandler = false;
	csr_table csrs;
	PrivilegeLevel prv = MachineMode;
	int64_t lr_sc_counter = 0;

	//! Progress output every n retired instructions. 
	static constexpr uint64_t progress_report_interval = 1000000;
	uint64_t next_progress_report = progress_report_interval;
	uint64_t total_num_instr = 0;

	//ask on the terminal before raising the trap for a disabled extension, a disabled FPU or a
	//misaligned access (--ask-before-trap). Off by default, so the core traps as specified.
	bool ask_before_trap = false;
	bool allow_misaligned_access = false;
	bool always_trap_misaligned_access = false;

	// last decoded and executed instruction and opcode
	Instruction instr;
	Opcode::Mapping op;

	//records the executed instructions as execution sequence trees. Configure it once before
	//the run with tracer.configure() (see vp/src/trace/tracer.h)
	Tracer tracer;

	uint64_t prev_cycles = 0;

	std::map<uint64_t, std::tuple<uint64_t,uint64_t>> memory_access_map; //map mem -> write_access | load_access
	std::tuple<uint64_t, AccessType> last_memory_access = {-1, AccessType::NONE}; //address, is_store = 2 is_load = 1 no_memory_access=0

	//system-level peripheral address ranges, registered by the platform (e.g. main.cpp) via register_peripheral_region
	struct PeripheralRegion {
		std::string name;
		uint64_t start;
		uint64_t end;
	};
	std::vector<PeripheralRegion> peripheral_regions;
	const char* last_memory_peripheral = nullptr; //peripheral name hit by the most recent memory access, if any

	void register_peripheral_region(const std::string& name, uint64_t start, uint64_t end) {
		peripheral_regions.push_back({name, start, end});
	}

	const char* resolve_peripheral(uint64_t addr) const {
		for (const auto& region : peripheral_regions) {
			if (addr >= region.start && addr <= region.end)
				return region.name.c_str();
		}
		return nullptr;
	}

	CoreExecStatus status = CoreExecStatus::Runnable;
	std::unordered_set<uint64_t> breakpoints;
	bool debug_mode = false;


	sc_core::sc_event wfi_event;

	std::string systemc_name;
	tlm_utils::tlm_quantumkeeper quantum_keeper;
	sc_core::sc_time cycle_time;
	//! Cycles executed, as a time. Uses a separate counter, because the cycle count can be inhibited
	//! (mcountinhibit.CY) while simulated time keeps running.
	//! Counting it as a plain number instead, to save the division below, needs a second table of
	//! per opcode cycle counts and is 3% slower.
	sc_core::sc_time cycle_counter;
	std::array<sc_core::sc_time, Opcode::NUMBER_OF_INSTRUCTIONS> instr_cycles;

	static constexpr int64_t REG_MIN = INT64_MIN;
	static constexpr int64_t REG32_MIN = INT32_MIN;
	static constexpr unsigned xlen = 64;

	ISS(uint64_t hart_id, bool use_E_base_isa = false);

	
	void exec_step();
	//! Drop the step of an instruction that raised a trap. See the comment on the definition.
	void discard_trapped_step();
	
	uint64_t get_current_cycles();
	
	void init(instr_memory_if *instr_mem, data_memory_if *data_mem, clint_if *clint, uint64_t entrypoint, uint64_t sp);

	void trigger_external_interrupt(PrivilegeLevel level) override;

	void clear_external_interrupt(PrivilegeLevel level) override;

	void trigger_timer_interrupt(bool status) override;

	void trigger_software_interrupt(bool status) override;
	
	
	void sys_exit() override;
	unsigned get_syscall_register_index() override;
	uint64_t read_register(unsigned idx) override;
	void write_register(unsigned idx, uint64_t value) override;

    std::vector<uint64_t> get_registers(void) override;

	Architecture get_architecture(void) override {
		return RV64;
	}

	uint64_t get_progam_counter(void) override;
	void enable_debug(void) override;
	CoreExecStatus get_status(void) override;
	void set_status(CoreExecStatus) override;
	void block_on_wfi(bool) override;

	void insert_breakpoint(uint64_t) override;
	void remove_breakpoint(uint64_t) override;
	
	uint64_t get_hart_id() override;


	void release_lr_sc_reservation() {
		lr_sc_counter = 0;
		mem->atomic_unlock();
	}

	void fp_prepare_instr();
	void fp_finish_instr();
	void fp_set_dirty();
	void fp_update_exception_flags();
	void fp_setup_rm();
	void fp_require_not_off();
	bool prompt_enable_isa(uint32_t ext_mask);
	bool prompt_allow_misaligned_access(uint64_t addr, bool isLoad, unsigned alignment);

	uint64_t get_csr_value(uint64_t addr);

	void set_csr_value(uint64_t addr, uint64_t value);

	inline bool is_invalid_csr_access(uint64_t csr_addr, bool is_write) {
		PrivilegeLevel csr_prv = (0x300 & csr_addr) >> 8;
		bool csr_readonly = ((0xC00 & csr_addr) >> 10) == 3;
		return (is_write && csr_readonly) || (prv < csr_prv);
	}

	void validate_csr_counter_read_access_rights(uint64_t addr);

	uint64_t pc_alignment_mask() {
		if (csrs.misa.has_C_extension())
			return ~uint64_t(0x1);
		else
			return ~uint64_t(0x3);
	}

	inline void trap_check_pc_alignment() {
		assert(!(pc & 0x1) && "not possible due to immediate formats and jump execution");

		if (unlikely((pc & 0x3) && (!csrs.misa.has_C_extension()))) {
			// NOTE: misaligned instruction address not possible on machines supporting compressed instructions
			raise_trap(EXC_INSTR_ADDR_MISALIGNED, pc);
		}
	}

	template <unsigned Alignment, bool isLoad>
	inline void trap_check_addr_alignment(uint64_t addr) {
		if (unlikely(addr % Alignment)) {
			if (allow_misaligned_access || prompt_allow_misaligned_access(addr, isLoad, Alignment))
				return;
			raise_trap(isLoad ? EXC_LOAD_ADDR_MISALIGNED : EXC_STORE_AMO_ADDR_MISALIGNED, addr);
		}
	}

	//! Record a store for the tracer. 
	// `memory_access_map` is an ordered map keyed by address
	// filling it is a tree insert on every store. 
	// only the (somewhat deprecated) dot export reads it, so it might be a good idea to remove in the future
	inline void log_memory_store(uint64_t address, uint64_t apc){
		if (!tracer.enabled()) {
			return;
		}
		if (tracer.records_memory_map()) {
			//update entry and invalidate last load
			memory_access_map[address] = {apc, 0};
		}
		last_memory_access = {address, AccessType::STORE};
		last_memory_peripheral = resolve_peripheral(address);
	}
	//! Record a load for the tracer. See `log_memory_store`.
	inline void log_memory_read(uint64_t address, uint64_t apc){
		if (!tracer.enabled()) {
			return;
		}
		if (tracer.records_memory_map()) {
			//update entry and keep last write
			std::get<1>(memory_access_map[address]) = apc;
		}
		last_memory_access = {address, AccessType::LOAD};
		last_memory_peripheral = resolve_peripheral(address);
	}
	
	inline void execute_amo_w(Instruction &instr, std::function<int32_t(int32_t, int32_t)> operation) {
		uint64_t addr = regs[instr.rs1()];
		trap_check_addr_alignment<4, false>(addr);
		int32_t data;
		try {
			data = mem->atomic_load_word(addr);
		} catch (SimulationTrap &e) {
			if (e.reason == EXC_LOAD_ACCESS_FAULT)
				e.reason = EXC_STORE_AMO_ACCESS_FAULT;
			throw e;
		}
		int32_t val = operation(data, (int32_t)regs[instr.rs2()]);
		mem->atomic_store_word(addr, val);
		regs[instr.rd()] = data;
	}

	inline void execute_amo_d(Instruction &instr, std::function<int64_t(int64_t, int64_t)> operation) {
		uint64_t addr = regs[instr.rs1()];
		trap_check_addr_alignment<8, false>(addr);
		uint64_t data;
		try {
			data = mem->atomic_load_double(addr);
		} catch (SimulationTrap &e) {
			if (e.reason == EXC_LOAD_ACCESS_FAULT)
				e.reason = EXC_STORE_AMO_ACCESS_FAULT;
			throw e;
		}
		uint64_t val = operation(data, regs[instr.rs2()]);
		mem->atomic_store_double(addr, val);
		regs[instr.rd()] = data;
	}

	inline bool m_mode() {
		return prv == MachineMode;
	}

	inline bool s_mode() {
		return prv == SupervisorMode;
	}

	inline bool u_mode() {
		return prv == UserMode;
	}

	PrivilegeLevel prepare_trap(SimulationTrap &e);

	void prepare_interrupt(const PendingInterrupts &x);

	PendingInterrupts compute_pending_interrupts();

	bool has_pending_enabled_interrupts() {
		return compute_pending_interrupts().target_mode != NoneMode;
	}

	bool has_local_pending_enabled_interrupts() {
		return csrs.mie.reg & csrs.mip.reg;
	}

	void return_from_trap_handler(PrivilegeLevel return_mode);

	void switch_to_trap_handler(PrivilegeLevel target_mode);

	void performance_and_sync_update(Opcode::Mapping executed_op);

	void run_step() override;

	void run() override;

	//! Print the register file unless `registers` is false, then hand the trees to the trace
	//! library. The trace is written either way: --quiet silences the registers, not the export.
	void show(bool registers = true);
};

/* Do not call the run function of the ISS directly but use one of the Runner
 * wrappers. */
struct DirectCoreRunner : public sc_core::sc_module {
	ISS &core;
	std::string thread_name;

	DirectCoreRunner(ISS &core) : sc_module(sc_core::sc_module_name(core.systemc_name.c_str())), core(core) {
		thread_name = "run" + std::to_string(core.get_hart_id());
		SC_NAMED_THREAD(run, thread_name.c_str());
	}

	void run() {
		core.run();

		if (core.status == CoreExecStatus::HitBreakpoint) {
			throw std::runtime_error(
			    "Breakpoints are not supported in the direct runner, use the debug "
			    "runner instead.");
		}
		assert(core.status == CoreExecStatus::Terminated);

		sc_core::sc_stop();
	}
};

}  // namespace rv64
