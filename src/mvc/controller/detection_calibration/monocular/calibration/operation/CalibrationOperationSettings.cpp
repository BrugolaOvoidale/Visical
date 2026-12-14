#include "CalibrationOperationSettings.hpp"
#include <fstream>
#include <nlohmann/json.hpp>


CalibrationOperationSettings::CalibrationOperationSettings(
    const std::string& moduleDir,
	const std::string& settingsFile)
    : Settings(moduleDir, settingsFile)
{

}

CalibrationOperationSettings::~CalibrationOperationSettings() = default;

////////////////////////////////////////////////

TaskResultP<CalibrationOperationSettings::DTO> CalibrationOperationSettings::loadSettings()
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

        tmp.drawBoard = j.at("draw_board");
        tmp.drawMarks = j.at("draw_marks");
        tmp.drawWCS = j.at("draw_WCS");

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

TaskResult CalibrationOperationSettings::saveSettings(const DTO& data) const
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
        j["draw_board"] = data.drawBoard;
        j["draw_marks"] = data.drawMarks;
        j["draw_WCS"] = data.drawWCS;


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
