#include "adb.hpp"

#include "common/common.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sys/wait.h>

namespace {
std::string
ShellQuote (const std::string &value) {
	std::string quoted = "'";
	for (char ch : value) {
		if (ch == '\'')
			quoted += "'\\''";
		else
			quoted += ch;
	}
	quoted += "'";
	return quoted;
}
}

AdbController::AdbController (std::string path) : adb_path (std::move (path)) {}

std::string
AdbController::RunCommand (const std::string &arguments, int &exit_code) const {
	const std::string command = ShellQuote (adb_path) + " " + arguments + " 2>&1";
	FILE *pipe = popen (command.c_str (), "r");
	if (pipe == nullptr) {
		exit_code = -1;
		return {};
	}

	std::string output;
	std::array<char, 512> buffer {};
	while (fgets (buffer.data (), static_cast<int> (buffer.size ()), pipe) != nullptr)
		output += buffer.data ();
	const int status = pclose (pipe);
	exit_code = status != -1 && WIFEXITED (status) ? WEXITSTATUS (status) : -1;
	return output;
}

bool
AdbController::StartServerAndConnect () {
	auto server_pid = g_ProcessManager.Start (adb_path, {"start-server"});
	if (!server_pid || !g_ProcessManager.WaitForExit (*server_pid)) {
		std::cerr << "Could not start ADB server\n";
		return false;
	}

	auto connect_pid = g_ProcessManager.Start (adb_path, {"connect", serial});
	if (!connect_pid || !g_ProcessManager.WaitForExit (*connect_pid)) {
		std::cerr << "Could not connect ADB to emulator\n";
		return false;
	}

	int exit_code = -1;
	const std::string state = RunCommand (
	        "-s " + ShellQuote (serial) + " get-state", exit_code);
	if (exit_code != 0 || state.find ("device") == std::string::npos) {
		std::cerr << "ADB did not connect to emulator: " << state;
		return false;
	}
	std::cout << "ADB connected to emulator at " << serial << "\n";
	return true;
}

bool
AdbController::IsAppForeground () {
	int exit_code = -1;
	const std::string activities = RunCommand (
	        "-s " + ShellQuote (serial) +
	                " shell dumpsys activity activities",
	        exit_code);
	if (exit_code != 0)
		return false;

	std::string activity;
	for (const std::string marker : {"topResumedActivity=", "mResumedActivity:"}) {
		const size_t marker_pos = activities.rfind (marker);
		if (marker_pos != std::string::npos) {
			activity = activities.substr (marker_pos + marker.size ());
			break;
		}
	}
	const size_t component_pos = activity.find (" u0 ");
	if (component_pos == std::string::npos)
		return false;
	const size_t start = component_pos + 4;
	const size_t end = activity.find_first_of (" }\r\n", start);
	const std::string component = activity.substr (start, end - start);
	const size_t slash = component.find ('/');
	if (slash == std::string::npos)
		return false;
	const std::string package = component.substr (0, slash);
	return package != "com.android.launcher3" &&
	       package != "com.google.android.apps.nexuslauncher" &&
	       package != "com.android.systemui";
}
