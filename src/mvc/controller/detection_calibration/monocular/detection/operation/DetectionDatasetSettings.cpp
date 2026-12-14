#include "DetectionDatasetSettings.hpp"
#include <fstream>
#include <nlohmann/json.hpp>


DetectionDatasetSettings::DetectionDatasetSettings(const std::string& moduleDir)
    : Settings(moduleDir, "detection_settings.json")
{

}

DetectionDatasetSettings::~DetectionDatasetSettings() = default;

////////////////////////////////////////////////

TaskResultP<DetectionDatasetSettings::DTO> DetectionDatasetSettings::loadSettings()
{
    std::optional<DTO> data;

    try
    {
        std::ifstream file(settingsPath());
        if (!file.is_open())
        {
            return {
                std::nullopt,
                { "Failed to open file: " + settingsPath(), Log::Level::ERR}
            };
        }

        nlohmann::json j = nlohmann::json::parse(file);

        DTO tmp;

        tmp.autoCapture = j.at("auto_capture");

		data = std::move(tmp);
    }
    catch (const nlohmann::json::parse_error& e)
    {
        return {
            std::nullopt,
            { "JSON parse error in " + settingsPath() + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const nlohmann::json::type_error& e)
    {
        return {
            std::nullopt,
            { "JSON parse error in " + settingsPath() + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const nlohmann::json::out_of_range& e)
    {
        return {
            std::nullopt,
            { "Missing required field in " + settingsPath() + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const std::exception& e)
    {
        return {
            std::nullopt,
            { "Exception while loading config in " + settingsPath() + ": " + e.what(), Log::Level::ERR }
        };
    }

    return data;
}

TaskResult DetectionDatasetSettings::saveSettings(DTO data) const
{
    try
    {
        std::ifstream file(settingsPath());
        nlohmann::json j;

        if (file.is_open())
        {
            try
            {
                file >> j;
            }
            catch (const nlohmann::json::parse_error&)
            {
                // File exists but isn't valid JSON
                j = nlohmann::json::object();
            }
        }
        else
        {
            j = nlohmann::json::object();
        }

        // Build detection section
        j["auto_capture"] = data.autoCapture;

        // Write to file
        std::ofstream out(settingsPath());
        if (!out.is_open())
        {
            return {
                false,
                { "Failed to open file: " + settingsPath(), Log::Level::ERR}
            };
        }

        out << j.dump(4); // Pretty print with 4-space indentation
        out.close();

        if (out.fail())
        {
            return {
                false,
                { "Failed to write file: " + settingsPath(), Log::Level::ERR}
            };
        }
    }
    catch (const nlohmann::json::type_error& e)
    {
        return {
            false,
            { "JSON parse error in " + settingsPath() + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const std::exception& e)
    {
        return {
            false,
            { "Exception while saving config in " + settingsPath() + ": " + e.what(), Log::Level::ERR }
        };
    }

    return true;
}
