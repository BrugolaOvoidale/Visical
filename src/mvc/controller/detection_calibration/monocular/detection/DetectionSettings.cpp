#include "DetectionSettings.hpp"
#include <fstream>
#include <nlohmann/json.hpp>
#include <UtilityFunctions.hpp>


DetectionSettings::DetectionSettings(const std::string& moduleDir)
    : Settings(moduleDir, "detection_settings.json")
{

}

DetectionSettings::~DetectionSettings() = default;

////////////////////////////////////////////////

TaskResultP<DetectionPage::ImageSource> DetectionSettings::loadSettings()
{
    std::optional<DetectionPage::ImageSource> src;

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

        src = UtilityFunctions::enumFromString<DetectionPage::ImageSource>(j.at("image_source"));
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

    return src;
}

TaskResult DetectionSettings::saveSettings(DetectionPage::ImageSource imgSrc) const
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
        j["image_source"] = UtilityFunctions::stringFromEnum(imgSrc).value();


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
