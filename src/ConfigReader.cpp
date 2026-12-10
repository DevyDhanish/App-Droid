
#include "ConfigReader.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>

using json = nlohmann::json;

Config JsonConfigReader::ReadConfig(
    const std::string& config_file_path
) const
{
    // Open the file
    std::ifstream file_stream(config_file_path);

    if (!file_stream.is_open())
    {
        throw std::runtime_error(
            "Failed to open config file: " + config_file_path
        );
    }

    // Parse JSON directly from the file stream
    json data;

    try
    {
        file_stream >> data;
    }
    catch (const json::parse_error& e)
    {
        throw std::runtime_error(
            std::string("Invalid JSON: ") + e.what()
        );
    }

    // Extract configuration values
    return Config(
        data.at("avd_name").get<std::string>(),
        data.at("emulator_path").get<std::string>(),
        data.at("avdmanager_path").get<std::string>(),
        data.at("adb_path").get<std::string>(),
        data.at("grpc_port").get<std::string>()
    );
}
