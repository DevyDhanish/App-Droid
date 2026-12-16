
#include "ConfigReader.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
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
        data.at("grpc_port").get<std::string>(),
        data.value(
            "app_packages",
            std::unordered_map<std::string, std::string>{}
        )
    );
}

void JsonConfigReader::WriteAppPackage(
    const std::string& config_file_path,
    const std::string& app_name,
    const std::string& package_name
) const
{
    std::ifstream input(config_file_path);
    if (!input.is_open())
    {
        throw std::runtime_error(
            "Failed to open config file: " + config_file_path
        );
    }

    json data;
    try
    {
        input >> data;
    }
    catch (const json::parse_error& e)
    {
        throw std::runtime_error(std::string("Invalid JSON: ") + e.what());
    }

    if (!data.contains("app_packages") || !data["app_packages"].is_object())
        data["app_packages"] = json::object();
    data["app_packages"][app_name] = package_name;

    const std::string temporary_path = config_file_path + ".tmp";
    {
        std::ofstream output(temporary_path, std::ios::trunc);
        if (!output.is_open())
            throw std::runtime_error("Failed to write temporary config file");
        output << data.dump(4) << '\n';
        if (!output)
            throw std::runtime_error("Failed while writing config file");
    }

    std::error_code error;
    std::filesystem::rename(temporary_path, config_file_path, error);
    if (error)
    {
        std::filesystem::remove(temporary_path);
        throw std::runtime_error(
            "Failed to replace config file: " + error.message()
        );
    }
}
