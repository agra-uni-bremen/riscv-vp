#pragma once

#include "core/rv32/iss.h"
#include "rvfi_dii.h"

namespace rv32 {
template <class ISS>
struct RvfiDiiCoreRunner : public sc_core::sc_module {
	ISS& core;
	rvfi_dii_t rvfi_dii;
	std::string thread_name;
	SimpleMemory& mem;

	SC_HAS_PROCESS(RvfiDiiCoreRunner);
	RvfiDiiCoreRunner(ISS& core, uint16_t port, SimpleMemory& mem)
	    : sc_module(sc_core::sc_module_name(core.systemc_name.c_str())), core(core), rvfi_dii(port, mem), mem(mem) {
		thread_name = "run" + std::to_string(core.get_hart_id());
		SC_NAMED_THREAD(run, thread_name.c_str());
	}

	void run() {
		core.enable_debug();
		do {
			std::cout<<"RVFIDII port is running "<<std::endl;

			rvfi_dii.start(&core);
		} while (!rvfi_dii.quit);
	}
};
} /* namespace cheriv9::rv64 */
