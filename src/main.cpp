#include <iostream>
#include "ConfigReader.hpp"
#include "common/common.hpp"
#include <vector>

int
main () {
	ConfigReader *jsonConfigReader = new JsonConfigReader ();

	Config config = jsonConfigReader->ReadConfig ("config.json");

	std::cout << config.GetAdbPath () << "\n";
	std::cout << config.GetGrpcPort () << "\n";

	std::vector<std::string> emu_args = {};

	// -avd $avd_name -no-window -no-boot-anim -grpc 5567
	emu_args.push_back ("-avd");
	emu_args.push_back (config.GetAvdName ());
	// emu_args.push_back ("-no-window");
	emu_args.push_back ("-no-boot-anim");
	emu_args.push_back ("-grpc");
	emu_args.push_back (config.GetGrpcPort ());

	std::optional<ProcessManager::ProcessId>
	        pid = g_ProcessManager.Start (
	                config.GetEmulatorPath (),
	                emu_args);

	std::cout << "Emulator started\n";

	g_ProcessManager.WaitForExit (pid.value ());

	return 0;
}