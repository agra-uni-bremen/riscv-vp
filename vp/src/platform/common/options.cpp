#include "options.h"

#include <iostream>
#include <unistd.h>
#include <boost/program_options.hpp>
#include <vector>

namespace po = boost::program_options;

Options::Options(void) {
	// clang-format off
	add_options()
		("help", "produce help message")
		("intercept-syscalls", po::bool_switch(&intercept_syscalls), "directly intercept and handle syscalls in the ISS (testing mode)")
		("error-on-zero-traphandler", po::value<bool>(&error_on_zero_traphandler), "Assume that taking an unset (zero) trap handler in machine mode is an error condition (which it usually is)")
		("debug-mode", po::bool_switch(&use_debug_runner), "start execution in debugger (using gdb rsp interface)")
		("debug-port", po::value<unsigned int>(&debug_port), "select port number to connect with GDB")
		("trace-mode", po::bool_switch(&trace_mode), "print every executed instruction")
		("tlm-global-quantum", po::value<unsigned int>(&tlm_global_quantum),
			"how far the core may run ahead of the rest of the simulation before synchronising, in ns "
			"(default 10, which is one cycle, so it synchronises on every instruction). Raising it is "
			"the largest speed knob the VP has: md5sum runs 45 percent faster at 1000. It delays when "
			"the core observes an interrupt or a peripheral by up to that time, so raise it only for a "
			"workload that does not depend on that")
		("performance-mode", po::bool_switch(&performance_mode),
			"trade timing accuracy for speed: keep direct memory access on and raise the tlm quantum "
			"to 100000 ns, which is about twice as fast as the default. The core then runs up to that "
			"far ahead of the rest of the simulation, so use it only for a workload whose result does "
			"not depend on when it observes an interrupt or a peripheral. A switch given after it wins")
		("no-instr-dmi", po::bool_switch(), "fetch instructions through the bus instead of by direct memory access")
		("no-data-dmi", po::bool_switch(), "run load/store through the bus instead of by direct memory access")
		("no-dmi", po::bool_switch(), "run both instruction fetch and load/store through the bus (about a third slower)")
		("use-instr-dmi", po::bool_switch(), "accepted and ignored: instruction dmi is the default")
		("use-data-dmi", po::bool_switch(), "accepted and ignored: data dmi is the default")
		("use-dmi", po::bool_switch(), "accepted and ignored: dmi is the default")
		("dot", po::bool_switch(&output_as_dot), "output trees as dot graphs")
		("export-sequences,seq", po::bool_switch(&output_as_json), "export the best sequences, their sub sequences and their variants as one json file (also --seq)")
		("export-tree,csv", po::bool_switch(&output_as_csv), "export one csv row per node of every tree (also --csv)")
		("export-full,e", po::bool_switch(&output_full_export), "export the JITR trace, one json file per tree. This is the export RETrace reads")
		("scoring-library", po::value<std::string>(&scoring_library), "shared library the interactive mode loads scoring functions from")
		("coverage-csv", po::value<std::string>(&coverage_csv_file)->implicit_value("sequences.csv"), "export top sequences as csv")
		("top-n", po::value<unsigned int>(&top_n)->default_value(10), "top N sequences to export")
		("trace-sequences", po::bool_switch(&trace_sequences), "record execution sequence trees and print the best sequences after the run. Every trace export and --interactive turn it on as well")
		("trace-depth", po::value<unsigned int>(&instruction_tree_depth), "length of the traced instruction sequences (default and maximum: the compiled INSTRUCTION_TREE_DEPTH)")
		("no-trace", po::bool_switch(&no_trace), "do not record execution sequences, even when an export asks for them, which makes every export empty")
		("similarity", po::value<float>(&similarity_threshold)->default_value(0.2f), "similarity threshold for filtering top sequences")
		//accepted but inert. It was a prototype for recording extra, expensive attributes for
		//sequences picked out by an earlier run, identified by their path hash. Nothing reads it.
		("path-hashes", po::value<std::vector<uint64_t>>()->multitoken(), "reserved, currently has no effect")
		("reduce-graph,r", po::value<float>(&graph_branch_threshold)->default_value(0.05f), "dot export: omit branches carrying less than this share of their tree's weight (0 draws every branch)")
		("interactive,i", po::bool_switch(&interactive_mode), "Instead of exiting after the simulation has finished, keep the internal state and wait for commands")
		("ask-before-trap", po::bool_switch(&ask_before_trap), "ask on the terminal before raising the trap for a disabled extension, a disabled FPU or a misaligned access, and continue if the answer is yes")
		("output-file,o", po::value<std::string>(&output_file), "directory the trace exports are written into")
		("input-file", po::value<std::string>(&input_program)->required(), "input file to use for execution");
	// clang-format on

	pos.add("input-file", 1);
}

void Options::add_memory_options(unsigned int &mem_start_addr, unsigned int &mem_size) {
	add_options()
		("memory-start", po::value<unsigned int>(&mem_start_addr), "set memory start address")
		("memory-size", po::value<unsigned int>(&mem_size), "set memory size");
}

void Options::add_quiet_option(bool &quiet) {
	add_options()
		("quiet", po::bool_switch(&quiet), "do not output register values on exit (the trace is still written)");
}

void Options::add_use_e_base_isa_option(bool &use_E_base_isa) {
	add_options()
		("use-E-base-isa", po::bool_switch(&use_E_base_isa), "use the E instead of the I integer base ISA");
}

void Options::add_entry_point_option(OptionValue<unsigned long> &entry_point) {
	add_options()
		("entry-point", po::value<std::string>(&entry_point.option), "set entry point address (ISS program counter)");
}

Options::~Options(){};

void Options::apply_performance_mode() {
	//keep this list and the help text of --performance-mode together
	use_instr_dmi = true;
	use_data_dmi = true;
	tlm_global_quantum = performance_mode_quantum;
}

void Options::parse(int argc, char **argv) {
	try {
		auto parser = po::command_line_parser(argc, argv);
		parser.options(*this).positional(pos);

		po::store(parser.run(), vm);

		if (vm.count("help")) {
			std::cout << *this << std::endl;
			exit(0);
		}

		po::notify(vm);

		//first, so a switch that turns one of its settings off still wins
		if (performance_mode) {
			apply_performance_mode();
			if (vm.count("tlm-global-quantum")) {
				//an explicit quantum is what the caller meant, whichever order they wrote it in
				tlm_global_quantum = vm["tlm-global-quantum"].as<unsigned int>();
			}
		}

		//direct memory access is the default, so only the switches that turn it off do anything
		if (vm["no-dmi"].as<bool>()) {
			use_data_dmi = false;
			use_instr_dmi = false;
		}
		if (vm["no-instr-dmi"].as<bool>()) {
			use_instr_dmi = false;
		}
		if (vm["no-data-dmi"].as<bool>()) {
			use_data_dmi = false;
		}
		if (vm["intercept-syscalls"].as<bool>() && vm.count("error-on-zero-traphandler") == 0) {
			// intercept syscalls active, but no overriding error-on-zero-traphandler switch
			std::cerr << "[Options] Info: switch 'intercept-syscalls' also activates 'error-on-zero-traphandler' if unset." << std::endl;
			error_on_zero_traphandler = true;
		}
	} catch (po::error &e) {
		std::cerr
			<< "Error parsing command line options: "
			<< e.what()
			<< std::endl;

		std::cout << *this << std::endl;
		exit(1);
	}
}

bool Options::tracing_requested() const {
	if (no_trace) {
		return false;
	}
	return trace_sequences || interactive_mode || output_full_export || output_as_dot || output_as_csv ||
	       output_as_json || !coverage_csv_file.empty();
}

TraceConfig Options::trace_config(unsigned int hart_id) const {
	TraceConfig config;
	config.enabled = tracing_requested();
	config.depth = instruction_tree_depth;
	config.write_trees = output_full_export;
	config.write_dot = output_as_dot;
	config.graph_branch_threshold = graph_branch_threshold;
	config.write_csv = output_as_csv;
	config.write_sequences = output_as_json;
	config.write_coverage_csv = !coverage_csv_file.empty();
	config.coverage_csv_file = coverage_csv_file;
	config.coverage_top_n = top_n;
	config.coverage_similarity_threshold = similarity_threshold;
	config.interactive = interactive_mode;
	config.scoring_library = scoring_library;
	config.input_program = input_program;
	config.hart_id = hart_id;
	config.set_output_directory(output_file);
	return config;
}

void Options::printValues(std::ostream& os) const {
	os << std::dec;
	os << "intercept_syscalls: " << intercept_syscalls << std::endl;
	os << "error-on-zero-traphandler: " << error_on_zero_traphandler << std::endl;
	os << "use_debug_runner: " << use_debug_runner << std::endl;
	os << "debug_port: " << debug_port << std::endl;
	os << "trace_mode: " << trace_mode << std::endl;
	os << "trace_sequences: " << tracing_requested() << std::endl;
	os << "trace_depth: " << instruction_tree_depth << std::endl;
	os << "no_trace: " << no_trace << std::endl;
	os << "tlm_global_quantum: " << tlm_global_quantum << std::endl;
	os << "performance_mode: " << performance_mode << std::endl;
	os << "use_instr_dmi: " << use_instr_dmi << std::endl;
	os << "use_data_dmi: " << use_data_dmi << std::endl;
	os << "ask_before_trap: " << ask_before_trap << std::endl;
	os << "output_file: " << output_file << std::endl;
	os << "export_trees: " << output_full_export << std::endl;
	os << "export_dot: " << output_as_dot << std::endl;
	os << "export_csv: " << output_as_csv << std::endl;
	os << "export_sequences: " << output_as_json << std::endl;
	os << "coverage_csv_file: " << coverage_csv_file << std::endl;
	os << "top_n: " << top_n << std::endl;
	os << "similarity: " << similarity_threshold << std::endl;
	os << "interactive: " << interactive_mode << std::endl;
}
