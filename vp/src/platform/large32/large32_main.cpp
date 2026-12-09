#include <cstdlib>
#include <ctime>

#include "core/common/real_clint.h"
#include "elf_loader.h"
#include "debug_memory.h"
#include "iss.h"
#include "mem.h"
#include "memory.h"
#include "syscall_handler.h"
#include "platform/common/options.h"

#include "gdb-mc/gdb_server.h"
#include "gdb-mc/gdb_runner.h"

#include <boost/program_options.hpp>
#include <iomanip>
#include <iostream>

using namespace rv32;
namespace po = boost::program_options;

// The tiny32 platform with room for large workloads, such as a language model whose weights
// are linked into the program.
//
// Memory starts at 0x80000000, where most RISC-V platforms put their DRAM, and may grow to the
// end of the 32 bit address space (2 GB). The CLINT and the syscall region keep the addresses
// of tiny32, below the memory, so a larger memory never hides them. Programs for this platform
// must be linked at 0x80000000, e.g. with -Wl,-Ttext-segment=0x80000000.
struct Large32Options : public Options {
public:
	typedef unsigned int addr_t;

	// 256 MB holds a Q8_0 model of about 200 million parameters with its buffers.
	addr_t mem_size = 1024u * 1024u * 256u;
	addr_t mem_start_addr = 0x80000000;
	addr_t mem_end_addr = mem_start_addr + mem_size - 1;
	addr_t clint_start_addr = 0x02000000;
	addr_t clint_end_addr = 0x0200ffff;
	addr_t sys_start_addr = 0x02010000;
	addr_t sys_end_addr = 0x020103ff;

	bool quiet = false;
	bool use_E_base_isa = false;

	Large32Options(void) {
		add_quiet_option(quiet);
		add_memory_options(mem_start_addr, mem_size);
		add_use_e_base_isa_option(use_E_base_isa);
	}

	void parse(int argc, char **argv) override {
		Options::parse(argc, argv);

		// The bus answers with the first port whose range contains an address and memory is
		// the first port, so memory that overlaps a peripheral hides it.
		uint64_t start = mem_start_addr;
		uint64_t end = start + mem_size;  // exclusive
		if (mem_size == 0 || end > (uint64_t(1) << 32)) {
			std::cerr << "Error: memory of " << mem_size << " bytes at 0x" << std::hex << mem_start_addr
			          << " does not fit into the 32 bit address space" << std::dec << std::endl;
			exit(1);
		}
		if (start <= sys_end_addr && end > clint_start_addr) {
			std::cerr << "Error: memory 0x" << std::hex << start << "-0x" << end - 1
			          << " overlaps the CLINT and syscall region 0x" << clint_start_addr << "-0x"
			          << sys_end_addr << std::dec << std::endl;
			exit(1);
		}
		mem_end_addr = mem_start_addr + mem_size - 1;
	}
};

int sc_main(int argc, char **argv) {
	Large32Options opt;
	opt.parse(argc, argv);

	std::srand(std::time(nullptr));  // use current time as seed for random generator

	tlm::tlm_global_quantum::instance().set(sc_core::sc_time(opt.tlm_global_quantum, sc_core::SC_NS));

	ISS core(0, opt.use_E_base_isa);
    MMU mmu(core);
	CombinedMemoryInterface core_mem_if("MemoryInterface0", core, &mmu);
	SimpleMemory mem("SimpleMemory", opt.mem_size);
	ELFLoader loader(opt.input_program.c_str());
	SimpleBus<2, 3> bus("SimpleBus");
	SyscallHandler sys("SyscallHandler");
	DebugMemoryInterface dbg_if("DebugMemoryInterface");

	std::vector<clint_interrupt_target*> clint_targets {&core};
	RealCLINT clint("CLINT", clint_targets);

	MemoryDMI dmi = MemoryDMI::create_start_size_mapping(mem.data, opt.mem_start_addr, mem.size);
	InstrMemoryProxy instr_mem(dmi, core, &core_mem_if);

	std::shared_ptr<BusLock> bus_lock = std::make_shared<BusLock>();
	core_mem_if.bus_lock = bus_lock;

	instr_memory_if *instr_mem_if = &core_mem_if;
	data_memory_if *data_mem_if = &core_mem_if;
	if (opt.use_instr_dmi)
		instr_mem_if = &instr_mem;
	if (opt.use_data_dmi) {
		core_mem_if.dmi_ranges.emplace_back(dmi);
	}
	

	loader.load_executable_image(mem, mem.size, opt.mem_start_addr);
	core.init(instr_mem_if, data_mem_if, &clint, loader.get_entrypoint(), rv32_align_address(opt.mem_end_addr));
	sys.init(mem.data, opt.mem_start_addr, loader.get_heap_addr());
	sys.register_core(&core);

	if (opt.intercept_syscalls)
		core.sys = &sys;
	core.error_on_zero_traphandler = opt.error_on_zero_traphandler;

	core.tracer.configure(opt.trace_config());
	core.ask_before_trap = opt.ask_before_trap;

	// setup port mapping
	bus.ports[0] = new PortMapping(opt.mem_start_addr, opt.mem_end_addr);
	bus.ports[1] = new PortMapping(opt.clint_start_addr, opt.clint_end_addr);
	bus.ports[2] = new PortMapping(opt.sys_start_addr, opt.sys_end_addr);

	// connect TLM sockets
	core_mem_if.isock.bind(bus.tsocks[0]);
	dbg_if.isock.bind(bus.tsocks[1]);
	bus.isocks[0].bind(mem.tsock);
	bus.isocks[1].bind(clint.tsock);
	bus.isocks[2].bind(sys.tsock);

	// switch for printing instructions
	core.trace = opt.trace_mode;

	std::vector<debug_target_if *> threads;
	threads.push_back(&core);

	if (opt.use_debug_runner) {
		auto server = new GDBServer("GDBServer", threads, &dbg_if, opt.debug_port);
		new GDBServerRunner("GDBRunner", server, &core);
	} else {
		new DirectCoreRunner(core);
	}

	if (opt.quiet)
		 sc_core::sc_report_handler::set_verbosity_level(sc_core::SC_NONE);

	sc_core::sc_start();
	core.show(!opt.quiet);

	return 0;
}
