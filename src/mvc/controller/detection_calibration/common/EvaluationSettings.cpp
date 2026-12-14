#include "EvaluationSettings.hpp"
#include <fstream>
#include <nlohmann/json.hpp>


EvaluationSettings::EvaluationSettings(
    const std::string& moduleDir,
    const std::string& settingsFile)
    : Settings(moduleDir, settingsFile)
{
    setEntryPluginsPath(defaultEntryPluginsPath());
    setSequencePluginsPath(defaultSequencePluginsPath());
}

/////////////////////////////////////////////////////////////////////////////////

std::string EvaluationSettings::defaultEntryPluginsPath() const
{
    return Settings::directory() +
        Settings::PATH_SEP +
        moduleDirectory() +
        Settings::PATH_SEP +
        ENTRY_PLUGINS;
}

std::string EvaluationSettings::defaultSequencePluginsPath() const
{
    return Settings::directory() +
        Settings::PATH_SEP +
        moduleDirectory() +
        Settings::PATH_SEP +
        SEQUENCE_PLUGINS;
}

void EvaluationSettings::setEntryPluginsPath(const std::string& path)
{
    singleEntryPluginsPath_ = path;
}

const std::string& EvaluationSettings::getEntryPluginsPath() const
{
    return singleEntryPluginsPath_;
}

void EvaluationSettings::setSequencePluginsPath(const std::string& path)
{
    entrySeqPluginsPath_ = path;
}

const std::string& EvaluationSettings::getSequencePluginsPath() const
{
    return entrySeqPluginsPath_;
}

TaskResult EvaluationSettings::loadSettings()
{
    try
    {
        std::ifstream file(settingsPath());
        if (!file.is_open())
        {
            return {
                false,
                { "Failed to open file: " + settingsPath(), Log::Level::ERR}
            };
        }

        nlohmann::json j = nlohmann::json::parse(file);

        for (const auto& e : j)
        {
            if (e.contains("entry_plugins_path"))
                setEntryPluginsPath(e.at("entry_plugins_path"));

            if (e.contains("sequence_plugins_path"))
                setSequencePluginsPath(e.at("sequence_plugins_path"));
        }
    }
    catch (const nlohmann::json::parse_error& e)
    {
        return {
            false,
            { "JSON parse error in " + settingsPath() + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const nlohmann::json::type_error& e)
    {
        return {
            false,
            { "JSON parse error in " + settingsPath() + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const nlohmann::json::out_of_range& e)
    {
        return {
            false,
            { "Missing required field in " + settingsPath() + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const std::exception& e)
    {
        return {
            false,
            { "Exception while loading config in " + settingsPath() + ": " + e.what(), Log::Level::ERR }
        };
    }

    return true;
}

TaskResult EvaluationSettings::saveSettings() const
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

        // Build section
        j["entry_plugins_path"] = getEntryPluginsPath();
        j["sequence_plugins_path"] = getSequencePluginsPath();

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