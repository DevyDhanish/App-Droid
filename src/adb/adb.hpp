#pragma once

#include <string>

class AdbController {
  public:
	explicit AdbController (std::string adb_path);
	bool StartServerAndConnect ();
	bool IsAppForeground ();

  private:
	std::string adb_path;
	std::string serial = "localhost:5555";
	std::string RunCommand (const std::string &arguments, int &exit_code) const;
};
