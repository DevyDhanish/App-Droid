#include <chrono>
#include <filesystem>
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
	if (argc < 1) {
		std::cerr << "Usage: droidlet [run <app_name> | install <apk_path>]\n";
		return 2;
	}
	const std::string command = argc >= 2 ? argv[1] : "";
	if (!command.empty () && command != "run" && command != "install") {
		std::cerr << "Usage: droidlet [run <app_name> | install <apk_path>]\n";
		return 2;
	}
	if ((command == "install" && argc != 3) ||
	    (command == "run" && argc < 3)) {
		std::cerr << "Usage: droidlet [run <app_name> | install <apk_path>]\n";
		return 2;
	}
	if (command.empty () && argc != 1) {
		std::cerr << "Usage: droidlet [run <app_name> | install <apk_path>]\n";
		return 2;
	}
	std::string argument;
	for (int i = 2; i < argc; ++i) {
		if (!argument.empty ())
			argument += ' ';
		argument += argv[i];
	}
	if (!command.empty () && argument.empty ()) {
		std::cerr << "The command argument cannot be empty\n";
		return 2;
	}

	JsonConfigReader config_reader;
	std::string config_path = "config.json";
	if (std::filesystem::exists ("../CMakeLists.txt") &&
	    std::filesystem::exists ("../config.json"))
		config_path = "../config.json";
	const Config config = config_reader.ReadConfig (config_path);
	std::string package_to_run;
	if (command == "run") {
		const auto app = config.GetAppPackages ().find (argument);
		if (app == config.GetAppPackages ().end ()) {
			std::cerr << "No app named '" << argument
			          << "' is configured in config.json (app_packages).\n";
			return 2;
		}
		package_to_run = app->second;
	}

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
	if (!adb.RestartServer ())
		return 1;
	bool adb_connected = false;
	const auto adb_deadline = std::chrono::steady_clock::now () +
	                          std::chrono::seconds (60);
	while (!adb_connected && std::chrono::steady_clock::now () < adb_deadline) {
		adb_connected = adb.ConnectToEmulator ();
		if (!adb_connected)
			std::this_thread::sleep_for (std::chrono::milliseconds (500));
	}
	if (!adb_connected) {
		std::cerr << "Could not connect ADB to the Android emulator\n";
		return 1;
	}
	if (!adb.ResetPreviousApp ())
		return 1;
	if (command == "install") {
		std::string app_label;
		std::string package_name;
		if (!adb.InstallApk (argument, app_label, package_name))
			return 1;
		try {
			config_reader.WriteAppPackage (
			        config_path, app_label, package_name);
		} catch (const std::exception &error) {
			std::cerr << "Installed app but could not update config.json: "
			          << error.what () << "\n";
			return 1;
		}
		std::cout << "Added to config.json: \"" << app_label
		          << "\": \"" << package_name << "\"\n";
		return 0;
	}
	if (command == "run" && !adb.RunApp (package_to_run))
		return 1;

	SdlDisplay display;
	const int result = display.Run (emulator, adb, channel);
	emulator.StopScreenshotStream ();
	return result;
}
