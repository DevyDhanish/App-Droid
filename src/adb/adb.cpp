#include "adb.hpp"

#include "common/common.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <sstream>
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

std::string
RunProgram (
        const std::string &program, const std::string &arguments,
        int &exit_code) {
	const std::string command =
	        ShellQuote (program) + " " + arguments + " 2>&1";
	FILE *pipe = popen (command.c_str (), "r");
	if (pipe == nullptr) {
		exit_code = -1;
		return {};
	}

	std::string output;
	std::array<char, 512> buffer{};
	while (fgets (buffer.data (), static_cast<int> (buffer.size ()), pipe) != nullptr)
		output += buffer.data ();
	const int status = pclose (pipe);
	exit_code = status != -1 && WIFEXITED (status) ? WEXITSTATUS (status) : -1;
	return output;
}

// do not use this we have aapt path in config.json file so just get it from config.GetAaptPath();
std::string
FindAapt (const std::string &adb_path) {
	const std::filesystem::path sdk_root =
	        std::filesystem::path (adb_path).parent_path ().parent_path ();
	const std::filesystem::path build_tools = sdk_root / "build-tools";
	std::error_code error;
	if (!std::filesystem::is_directory (build_tools, error))
		return {};

	std::filesystem::path selected;
	for (const auto &entry : std::filesystem::directory_iterator (build_tools, error)) {
		if (error)
			break;
		const auto candidate = entry.path () / "aapt";
		if (entry.is_directory () &&
		    std::filesystem::is_regular_file (candidate, error) &&
		    candidate.string () > selected.string ())
			selected = candidate;
	}
	return selected.string ();
}

bool
ExtractApkIdentity (
        const std::string &badging, std::string &app_label,
        std::string &package_name) {
	std::istringstream lines (badging);
	std::string line;
	while (std::getline (lines, line)) {
		if (line.starts_with ("package: name='")) {
			const size_t start = std::string ("package: name='").size ();
			const size_t end = line.find ('\'', start);
			if (end != std::string::npos)
				package_name = line.substr (start, end - start);
		} else if (app_label.empty () && line.starts_with ("application-label:")) {
			const size_t start = line.find ('\'');
			const size_t end = line.rfind ('\'');
			if (start != std::string::npos && end > start)
				app_label = line.substr (start + 1, end - start - 1);
		}
	}
	if (app_label.empty ())
		app_label = package_name;
	return !package_name.empty ();
}

std::string
ExtractForegroundPackage (const std::string &activities) {
	std::string activity;
	for (const std::string marker : { "topResumedActivity=", "mResumedActivity:" }) {
		const size_t marker_pos = activities.rfind (marker);
		if (marker_pos != std::string::npos) {
			activity = activities.substr (marker_pos + marker.size ());
			break;
		}
	}
	const size_t component_pos = activity.find (" u0 ");
	if (component_pos == std::string::npos)
		return {};
	const size_t start = component_pos + 4;
	const size_t end = activity.find_first_of (" }\r\n", start);
	const std::string component = activity.substr (start, end - start);
	const size_t slash = component.find ('/');
	return slash == std::string::npos ? "" : component.substr (0, slash);
}

bool
IsLauncherOrSystemUi (const std::string &package) {
	return package == "com.android.launcher3" ||
	       package == "com.google.android.apps.nexuslauncher" ||
	       package == "com.android.systemui";
}
}

AdbController::AdbController (std::string path) : adb_path (std::move (path)) {
}

std::string
AdbController::RunCommand (const std::string &arguments, int &exit_code) const {
	return RunProgram (adb_path, arguments, exit_code);
}

bool
AdbController::RestartServer () {
	int ignored_exit_code = -1;
	RunCommand ("kill-server", ignored_exit_code);

	auto server_pid = g_ProcessManager.Start (adb_path, { "start-server" });
	if (!server_pid || !g_ProcessManager.WaitForExit (*server_pid)) {
		std::cerr << "Could not start a fresh ADB server\n";
		return false;
	}
	connect_requested = false;
	std::cout << "Started a fresh ADB server from config\n";
	return true;
}

bool
AdbController::ConnectToEmulator () {
	if (!connect_requested) {
		int connect_exit_code = -1;
		const std::string output = RunCommand (
		        "connect " + ShellQuote (serial), connect_exit_code);
		if (connect_exit_code != 0 ||
		    output.find ("failed to connect") != std::string::npos) {
			return false;
		}
		connect_requested = true;
	}

	auto trim = [] (std::string value) {
		const size_t first = value.find_first_not_of (" \t\r\n");
		if (first == std::string::npos)
			return std::string ();
		const size_t last = value.find_last_not_of (" \t\r\n");
		return value.substr (first, last - first + 1);
	};
	int exit_code = -1;
	const std::string state = trim (RunCommand (
	        "-s " + ShellQuote (serial) + " get-state", exit_code));
	if (exit_code != 0 || state != "device")
		return false;

	const std::string boot_state = trim (RunCommand (
	        "-s " + ShellQuote (serial) +
	                " shell getprop sys.boot_completed",
	        exit_code));
	if (exit_code != 0 || boot_state != "1")
		return false;

	std::cout << "ADB connected and Android is ready at " << serial << "\n";
	return true;
}

bool
AdbController::ResetPreviousApp () {
	const std::string previous_package = GetForegroundPackage ();
	if (!previous_package.empty () && !IsLauncherOrSystemUi (previous_package)) {
		int exit_code = -1;
		const std::string output = RunCommand (
		        "-s " + ShellQuote (serial) + " shell am force-stop " +
		                ShellQuote (previous_package),
		        exit_code);
		if (exit_code != 0) {
			std::cerr << "Could not stop previous app " << previous_package
			          << ": " << output;
			return false;
		}
		std::cout << "Stopped previous app " << previous_package << "\n";
	}

	int exit_code = -1;
	const std::string output = RunCommand (
	        "-s " + ShellQuote (serial) +
	                " shell am start -a android.intent.action.MAIN -c android.intent.category.HOME",
	        exit_code);
	if (exit_code != 0) {
		std::cerr << "Could not return emulator to its launcher: " << output;
		return false;
	}
	std::cout << "Returned emulator to its launcher\n";
	return true;
}

std::string
AdbController::GetForegroundPackage () const {
	int exit_code = -1;
	const std::string activities = RunCommand (
	        "-s " + ShellQuote (serial) +
	                " shell dumpsys activity activities",
	        exit_code);
	if (exit_code != 0)
		return {};
	return ExtractForegroundPackage (activities);
}

bool
AdbController::IsAppForeground () {
	const std::string package = GetForegroundPackage ();
	return !package.empty () && !IsLauncherOrSystemUi (package);
}

bool
AdbController::RunApp (const std::string &package_name) {
	int exit_code = -1;
	const std::string output = RunCommand (
	        "-s " + ShellQuote (serial) + " shell monkey -p " +
	                ShellQuote (package_name) +
	                " -c android.intent.category.LAUNCHER 1",
	        exit_code);
	if (!output.empty ())
		std::cout << output;
	if (exit_code != 0 || output.find ("No activities found") != std::string::npos) {
		std::cerr << "Could not launch Android package " << package_name << "\n";
		return false;
	}
	return true;
}

bool
AdbController::InstallApk (
        const std::string &apk_path,
        std::string &app_label,
        std::string &package_name, std::string &aapt_path) {
	if (aapt_path.empty ()) {
		std::cerr << "Could not find aapt in the Android SDK build-tools\n";
		return false;
	}

	// forget about getting info from apk

	// int aapt_exit_code = -1;
	// const std::string badging = RunProgram (
	//         aapt_path, "dump badging " + ShellQuote (apk_path), aapt_exit_code);
	// if (aapt_exit_code != 0 ||
	//     !ExtractApkIdentity (badging, app_label, package_name)) {
	// 	std::cerr << "Could not read the app name and package from APK: "
	// 	          << apk_path << "\n";
	// 	if (!badging.empty ())
	// 		std::cerr << badging;
	// 	return false;
	// }

	int exit_code = -1;
	// const std::string output = RunCommand (
	//         "-s " + ShellQuote (serial) + " install " + ShellQuote (apk_path),
	//         exit_code);
	const std::string output = RunCommand (
	        " install " + ShellQuote (apk_path),
	        exit_code);
	if (!output.empty ())
		std::cout << output;
	if (exit_code != 0 || output.find ("Success") == std::string::npos) {
		std::cerr << "Could not install APK: " << apk_path << "\n";
		return false;
	}
	std::cout << "Installed " << app_label << " (" << package_name << ")\n";
	return true;
}
