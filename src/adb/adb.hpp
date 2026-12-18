#pragma once

#include <string>

class AdbController {
  public:
	explicit AdbController (std::string adb_path);
	bool RestartServer ();
	bool ConnectToEmulator ();
	bool ResetPreviousApp ();
	bool IsAppForeground ();
	bool RunApp (const std::string &package_name);
	bool InstallApk (
	        const std::string &apk_path,
	        std::string &app_label,
	        std::string &package_name,
	        std::string &aapt_path);

  private:
	std::string adb_path;
	std::string serial = "emulator-5554";
	bool connect_requested = false;
	std::string RunCommand (const std::string &arguments, int &exit_code) const;
	std::string GetForegroundPackage () const;
};
