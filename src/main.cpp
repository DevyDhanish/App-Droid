#include <chrono>
#include <format>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "adb/adb.hpp"
#include "ConfigReader.hpp"
#include "common/common.hpp"
#include "display/display.hpp"
#include "emulator/emulator.hpp"

int
main (int argc, char *argv[]) {
	JsonConfigReader config_reader;
	const Config config = config_reader.ReadConfig ("config.json");

	std::vector<std::string> emulator_args {
	        "-avd", config.GetAvdName (), "-port", "5554"};
#ifdef NDEBUG
	emulator_args.push_back ("-no-window");
#endif
	emulator_args.push_back ("-no-boot-anim");
	emulator_args.push_back ("-grpc");
	emulator_args.push_back (config.GetGrpcPort ());

	const auto emulator_pid = g_ProcessManager.Start (
	        config.GetEmulatorPath (), emulator_args);
	if (!emulator_pid) {
		std::cerr << "Could not start Android emulator\n";
		return 1;
	}
	std::cout << "Emulator started\n";

	std::string host_port =
	        std::format ("localhost:{}", config.GetGrpcPort ());
	EmulatorGrpcController emulator;
	const std::shared_ptr<grpc::Channel> channel =
	        emulator.CreateChannel (host_port);

	if (!channel->WaitForConnected (
	            std::chrono::system_clock::now () + std::chrono::seconds (30))) {
		std::cerr << "Failed to connect to emulator gRPC\n";
		return 1;
	}
	std::cout << "Connected to emulator gRPC\n";

	AdbController adb (config.GetAdbPath ());
	bool adb_connected = false;
	const auto adb_deadline = std::chrono::steady_clock::now () +
	                          std::chrono::seconds (60);
	while (!adb_connected && std::chrono::steady_clock::now () < adb_deadline) {
		adb_connected = adb.StartServerAndConnect ();
		if (!adb_connected)
			std::this_thread::sleep_for (std::chrono::milliseconds (500));
	}
	if (!adb_connected) {
		std::cerr << "Could not connect ADB to the Android emulator\n";
		return 1;
	}

	SdlDisplay display;
	const int result = display.Run (emulator, adb, channel);
	emulator.StopScreenshotStream ();
	return result;
}
