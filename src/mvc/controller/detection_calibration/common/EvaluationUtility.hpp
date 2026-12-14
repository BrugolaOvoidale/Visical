#pragma once
#include <nlohmann/json.hpp>
#include <mvc/model/detection_calibration/DatasetEvaluationEngine.hpp>
#include <mvc/controller/BaseUtility.hpp>


/**
 * @brief Utility class providing static helpers for loading and saving evaluation
 * plugin configurations.
 *
 * Extends BaseUtility to support serialization and deserialization of evaluation
 * plugin data to and from JSON files.
 */
class EvaluationUtility : public BaseUtility
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    EvaluationUtility() = default;

    ~EvaluationUtility();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Loads evaluation plugin configurations from a JSON file.
     * @param path File system path to the JSON configuration.
     * @return A TaskResult containing a vector of PluginDTO objects on success.
     */
    static TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> loadEvaluationPlugins(const std::string& path);

    /**
     * @brief Saves the current evaluation plugin contexts to a JSON file.
     * @param path Target file system path.
     * @param cfg Vector of shared pointers to plugin context information.
     * @return TaskResult indicating success or failure of the I/O operation.
     */
    static TaskResult saveEvaluationPlugins(
        const std::string& path,
        const std::vector<std::shared_ptr<PluginContextInfo>>& cfg
    );
    static TaskResult saveEvaluationPlugins(
        const std::string& path,
        const std::vector<DatasetEvaluationEngine::PluginDTO>& cfg
    );

protected:
    // Internal helper to parse a JSON object into a PluginDTO.
    static DatasetEvaluationEngine::PluginDTO parsePluginConfig(const nlohmann::json& pluginJson);

    // Converts a PluginContextInfo object into an ordered JSON structure.
    static nlohmann::ordered_json toJson(const PluginContextInfo& context);
    static nlohmann::ordered_json toJson(const DatasetEvaluationEngine::PluginDTO& dto);
};
