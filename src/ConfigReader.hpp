
#pragma once

#include <string>
#include <unordered_map>

class Config {
  private:
	std::string avd_name;
	std::string emulator_path;
	std::string avdmanager_path;
	std::string adb_path;
	std::string grpc_port;
	std::string aapt_path;
	std::unordered_map<std::string, std::string> app_packages;

  public:
	Config () = default;

	Config (
	        const std::string &avd,
	        const std::string &emulator,
	        const std::string &avdmanager,
	        const std::string &adb,
	        const std::string &rpc_port,
	        const std::string &aapt_path,
	        const std::unordered_map<std::string, std::string> &apps = {})
	    : avd_name (avd),
	      emulator_path (emulator),
	      avdmanager_path (avdmanager),
	      adb_path (adb),
	      grpc_port (rpc_port),
	      aapt_path (aapt_path),
	      app_packages (apps) {
	}

	// Getters
	const std::string &GetAvdName () const {
		return avd_name;
	}
	const std::string &GetEmulatorPath () const {
		return emulator_path;
	}
	const std::string &GetAvdManagerPath () const {
		return avdmanager_path;
	}
	const std::string &GetAdbPath () const {
		return adb_path;
	}
	const std::string &GetGrpcPort () const {
		return grpc_port;
	}
	const std::string &GetAaptPath () const {
		return aapt_path;
	}
	const std::unordered_map<std::string, std::string> &GetAppPackages () const {
		return app_packages;
	}
};

class ConfigReader {
  public:
	virtual ~ConfigReader () = default;
	virtual Config ReadConfig (const std::string &config_file_path) const = 0;
};

class JsonConfigReader : public ConfigReader {
  public:
	Config ReadConfig (const std::string &config_file_path) const override;
	void WriteAppPackage (
	        const std::string &config_file_path,
	        const std::string &app_name,
	        const std::string &package_name) const;
};
