#include "SetupSettings.hpp"
#include <fstream>
#include <nlohmann/json.hpp>
#include <optional>
#include <UtilityFunctions.hpp>


SetupSettings::SetupSettings()
    : Settings("setup", "setup_settings.json"),
    ModelSettings(directory() + Settings::PATH_SEP + moduleDirectory() + Settings::PATH_SEP + "setup_params.json")
{

}

//////////////////////////////

TaskResultP<SetupSettings::DTO> SetupSettings::loadSettings()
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

        setParametersPath(j.at("setup_params_path"));

        DTO tmp;
        tmp.camIntrinsicsMode = UtilityFunctions::enumFromString<CameraIntrinsics::Mode>(j.at("calibration_mode")).value();
        tmp.rigType = UtilityFunctions::enumFromString<RigPanel::RigType>(j.at("rig_type")).value();
    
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
            { "Error loading file " + settingsPath() + ": " + e.what(), Log::Level::ERR}
        };
    }

    return data;
}

TaskResult SetupSettings::saveSettings(DTO data) const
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

        // Build calibration section
        j["setup_params_path"] = getParametersPath();
        j["calibration_mode"] = UtilityFunctions::stringFromEnum(data.camIntrinsicsMode).value();
        j["rig_type"] = UtilityFunctions::stringFromEnum(data.rigType).value();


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