#pragma once
#include <mvc/controller/Settings.hpp>
#include <task_result/TaskResult.hpp>


/**
 * @brief Manages configuration paths and plugin settings for a Evaluation Stage.
 *
 * This class extends Settings to provide specific handling for
 * entry and sequence plugins.
 */
class EvaluationSettings : public Settings
{
public:
    //-----------------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------------

    static inline const std::string ENTRY_PLUGINS{ "entry_plugins.json" };
    static inline const std::string SEQUENCE_PLUGINS{ "sequence_plugins.json" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    EvaluationSettings(
        const std::string& moduleDir,
        const std::string& settingsFile
    );

    ~EvaluationSettings() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Resolves the default path for the entry plugins JSON file.
     * @return A string containing the default path based on the module directory.
     */
    std::string defaultEntryPluginsPath() const;

    /**
     * @brief Resolves the default path for the sequence plugins JSON file.
     * @return A string containing the default path.
     */
    std::string defaultSequencePluginsPath() const;

    /** @brief Overrides the current entry plugins path. */
    void setEntryPluginsPath(const std::string& path);

    /** @brief Gets the current entry plugins path. */
    const std::string& getEntryPluginsPath() const;

    /** @brief Overrides the current sequence plugins path. */
    void setSequencePluginsPath(const std::string& path);

    /** @brief Gets the current sequence plugins path. */
    const std::string& getSequencePluginsPath() const;

    /**
     * @brief Loads the detection settings from the default JSON path.
     * @return A TaskResult containing the Loaded struct if successful,
     * or error details on failure.
     */
    TaskResult loadSettings();

    /**
     * @brief Persists the provided settings to the local JSON configuration file.
     * @return TaskResult indicating success or the specific cause of persistence failure.
     */
    TaskResult saveSettings() const;

private:
    // Path to the entry plugins configuration.
    std::string singleEntryPluginsPath_;

    // Path to the sequence plugins configuration.
    std::string entrySeqPluginsPath_;
};
