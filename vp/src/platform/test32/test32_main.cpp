#include <cstdlib>
#include <ctime>

#include "core/common/clint.h"
#include "elf_loader.h"
#include "debug_memory.h"
#include "iss.h"
#include "mem.h"
#include "memory.h"
#include "syscall_handler.h"
#include "platform/common/options.h"

#include "gdb-mc/gdb_server.h"
#include "gdb-mc/gdb_runner.h"

#include "htif.h"

#include <boost/program_options.hpp>
#include <iomanip>
#include <iostream>
#include <fstream>

// test64-vp is this file compiled against the rv64 core with TEST_RV64 defined, see ../test64.
#ifdef TEST_RV64
using namespace rv64;
#define align_address rv64_align_address
#else
using namespace rv32;
#define align_address rv32_align_address
#endif
namespace po = boost::program_options;

class TestOptions : public Options {
public:
    typedef unsigned int addr_t;

    std::string test_signature;
    std::string isa;
    unsigned int max_test_instrs = 1000000;

    addr_t mem_size = 1024 * 1024 * 32;  // 32 MB ram, to place it before the CLINT and run the base examples (assume
    // memory start at zero) without modifications
    addr_t mem_start_addr = 0x00000000;
    addr_t mem_end_addr = mem_start_addr + mem_size - 1;
    addr_t clint_start_addr = 0x02000000;
    addr_t clint_end_addr = 0x0200ffff;
    addr_t sys_start_addr = 0x02010000;
    addr_t sys_end_addr = 0x020103ff;

    bool use_E_base_isa = false;

	TestOptions(void) {
        add_memory_options(mem_start_addr, mem_size);
        add_use_e_base_isa_option(use_E_base_isa);
        // clang-format off
        add_options()
            ("max-instrs", po::value<unsigned int>(&max_test_instrs), "maximum number of instructions to execute (soft limit, checked periodically)")
            ("signature", po::value<std::string>(&test_signature)->default_value(""), "output filename for the test execution signature")
            ("isa", po::value<std::string>(&isa)->default_value("imacfnus"), "ISA string for test execution (default: imacfnus)");
        // clang-format on
	}

	void parse(int argc, char **argv) override {
		Options::parse(argc, argv);
		mem_end_addr = mem_start_addr + mem_size - 1;
	}
};

void dump_test_signature(TestOptions &opt, uint8_t *mem, ELFLoader &loader) {
    auto begin_sig = loader.get_begin_signature_address();
    auto end_sig = loader.get_end_signature_address();

    {
        IosFlagsSaver ifs(std::cout);
        std::cout << std::hex;
        std::cout << "begin_signature: " << begin_sig << std::endl;
        std::cout << "end_signature: " << end_sig << std::endl;
        std::cout << "signature output file: " << opt.test_signature << std::endl;
    }

    assert (end_sig >= begin_sig);
    assert (begin_sig >= opt.mem_start_addr);

    auto begin = begin_sig - opt.mem_start_addr;
    auto end = end_sig - opt.mem_start_addr;

    std::ofstream sigfile(opt.test_signature, std::ios::out);

    auto n = begin;
    assert (n % 4 == 0);
    while (n < end) {
        uint32_t *p = ((uint32_t*)&mem[n]);
        assert ((uintptr_t)p % 4 == 0);
        sigfile << std::hex << std::setw(8) << std::setfill('0') << *p << std::endl;
        n += 4;
    }
}

int sc_main(int argc, char **argv) {
	TestOptions opt;
	opt.parse(argc, argv);

    std::srand(std::time(nullptr));  // use current time as seed for random generator

    tlm::tlm_global_quantum::instance().set(sc_core::sc_time(opt.tlm_global_quantum, sc_core::SC_NS));

    std::string out_file = opt.output_file;
    ISS core(0, opt.use_E_base_isa);
    MMU mmu(core);
    CombinedMemoryInterface core_mem_if("MemoryInterface0", core, &mmu);
    SimpleMemory mem("SimpleMemory", opt.mem_size);
    ELFLoader loader(opt.input_program.c_str());
    SimpleBus<2, 3> bus("SimpleBus");
    SyscallHandler sys("SyscallHandler");
    CLINT<1> clint("CLINT");
    DebugMemoryInterface dbg_if("DebugMemoryInterface");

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
    core.init(instr_mem_if, data_mem_if, &clint, loader.get_entrypoint(), align_address(opt.mem_end_addr));
    sys.init(mem.data, opt.mem_start_addr, loader.get_heap_addr());
    sys.register_core(&core);

    if (opt.intercept_syscalls)
        core.sys = &sys;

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

    // connect interrupt signals/communication
    clint.target_harts[0] = &core;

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

    uint64_t to_host_value = 0;
    {
        auto addr = loader.get_to_host_address();
        uint8_t *p = &(mem.data[addr - opt.mem_start_addr]);
        assert (((uintptr_t)p) % 8 == 0);  // correct alignment for uint64_t
        // A test ends by writing tohost: 1 is a pass, and any other nonzero value is a failure.
        // riscv-tests write (number of the failing test << 1) | 1.
        auto to_host_callback = [&core, &to_host_value](uint64_t x) {
            if (x != 0) {
                to_host_value = x;
                std::cout << "to-host: " << std::to_string(x) << std::endl;
                core.sys_exit();
            }
        };
        new HTIF("HTIF", (uint64_t*)p, &core.total_num_instr, opt.max_test_instrs, to_host_callback);
    }

    {
        std::transform(opt.isa.begin(), opt.isa.end(), opt.isa.begin(), ::toupper);
        core.csrs.misa.fields.extensions = core.csrs.misa.I;
        if (opt.isa.find('G') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.M | core.csrs.misa.A | core.csrs.misa.F | core.csrs.misa.D;
        if (opt.isa.find('M') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.M;
        if (opt.isa.find('A') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.A;
        if (opt.isa.find('C') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.C;
        if (opt.isa.find('F') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.F;
        if (opt.isa.find('D') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.D;
        if (opt.isa.find('N') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.N;
        if (opt.isa.find('U') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.U;
        if (opt.isa.find('S') != std::string::npos)
            core.csrs.misa.fields.extensions |= core.csrs.misa.S | core.csrs.misa.U; // NOTE: S mode implies U mode
    }

    sc_core::sc_start();

    core.show();

    if (!opt.test_signature.empty()) {
        dump_test_signature(opt, mem.data, loader);
    }

    if (to_host_value > 1) {
        std::cout << "test failed: tohost " << to_host_value << ", test number " << (to_host_value >> 1) << std::endl;
        return 1;
    }
    return 0;
}
