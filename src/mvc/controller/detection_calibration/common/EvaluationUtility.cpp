#include "EvaluationUtility.hpp"
#include <fstream>
#include <parameter/Parameter.hpp>
#include <evaluator/PluginContextInfo.hpp>
#include <evaluator/PluginInfo.hpp>


EvaluationUtility::~EvaluationUtility() = default;

//////////////////////////////////////////////////

TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>>
EvaluationUtility::loadEvaluationPlugins(const std::string& path)
{
    std::vector<DatasetEvaluationEngine::PluginDTO> configs;

    try
    {
        std::ifstream file(path);
        if (!file.is_open())
        {
            return {
                std::nullopt,
                { "Failed to open file: " + path, Log::Level::ERR}
            };
        }

        std::string content(
            (std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>()
        );

        nlohmann::json j = nlohmann::json::object();

        if (!content.empty() &&
            content.find_first_not_of(" \t\n\r") != std::string::npos)
        {
            j = nlohmann::json::parse(content);
        }
        else
        {
            return configs;
        }

        // Handle both array format and single plugin format
        if (j.is_array())
        {
            for (const auto& pluginJson : j)
            {
                configs.push_back(parsePluginConfig(pluginJson));
            }
        }
        else if (j.is_object())
        {
            // Single plugin configuration
            configs.push_back(parsePluginConfig(j));
        }
        else
        {
            return {
                std::nullopt,
                { "Invalid JSON format: expected object or array", Log::Level::ERR}
            };
        }
    }
    catch (const nlohmann::json::parse_error& e)
    {
        return {
            std::nullopt,
            { "JSON parse error in " + path + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const nlohmann::json::type_error& e)
    {
        return {
            std::nullopt,
            { "JSON parse error in " + path + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const nlohmann::json::out_of_range& e)
    {
        return {
            std::nullopt,
            { "Missing required field in " + path + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const std::exception& e)
    {
        return {
            std::nullopt,
            { "Exception in " + path + ": " + e.what(), Log::Level::ERR }
        };
    }

    return configs;
}

TaskResult EvaluationUtility::saveEvaluationPlugins(
    const std::string& path,
    const std::vector<std::shared_ptr<PluginContextInfo>>& cfg)
{
    try
    {
        nlohmann::ordered_json j = nlohmann::ordered_json::array();
        for (const auto& c : cfg)
        {
            j.push_back(toJson(*c));
        }

        std::ofstream file(path);
        if (!file.is_open())
        {
            return {
                false,
                { "Failed to open file: " + path, Log::Level::ERR}
            };
        }

        file << j.dump(4);

        if (file.fail())
        {
            return {
                false,
                { "Failed to write file: " + path, Log::Level::ERR}
            };
        }
    }
    catch (const std::exception& e)
    {
        return {
            false,
            { "Exception while saving config in " + path + ": " + e.what(), Log::Level::ERR }
        };
    }

    return true;
}

TaskResult EvaluationUtility::saveEvaluationPlugins(
    const std::string& path,
    const std::vector<DatasetEvaluationEngine::PluginDTO>& cfg)
{
    try
    {
        nlohmann::ordered_json j = nlohmann::ordered_json::array();
        for (const auto& c : cfg)
        {
            j.push_back(toJson(c));
        }

        std::ofstream file(path);
        if (!file.is_open())
        {
            return {
                false,
                { "Failed to open file: " + path, Log::Level::ERR}
            };
        }

        file << j.dump(4);

        if (file.fail())
        {
            return {
                false,
                { "Failed to write file: " + path, Log::Level::ERR}
            };
        }
    }
    catch (const std::exception& e)
    {
        return {
            false,
            { "Exception while saving config in " + path + ": " + e.what(), Log::Level::ERR }
        };
    }

    return true;
}

//////////////////////////////////////////////////

DatasetEvaluationEngine::PluginDTO EvaluationUtility::parsePluginConfig(const nlohmann::json& pluginJson)
{
    DatasetEvaluationEngine::PluginDTO config;

    config.id = pluginJson.at("id").get<std::string>();
    config.threshold = pluginJson.at("threshold").get<double>();
    config.enabled = pluginJson.at("enabled").get<bool>();

    if (pluginJson.contains("parameters") && pluginJson["parameters"].is_object())
    {
        extractParameters(pluginJson["parameters"], "", config.parameters);
    }

    return config;
}

nlohmann::ordered_json EvaluationUtility::toJson(const PluginContextInfo& context)
{
    const std::shared_ptr<PluginInfo>& pluginInfo = context.getPluginInfo();

    nlohmann::ordered_json parametersJson = nlohmann::ordered_json::object();

    for (const auto& param : context.getParameterOwnerView()->getFilteredParams())
    {
        const std::vector<std::string> categoryParts = BaseUtility::splitCategory(param->category());

        // Navigate to the nested category location
        nlohmann::ordered_json* current = &parametersJson;
        for (const auto& part : categoryParts)
        {
            if (!current->contains(part))
            {
                (*current)[part] = nlohmann::ordered_json::object();
            }
            current = &(*current)[part];
        }

        // Add parameter at the leaf level, keyed by parameter id
        (*current)[param->name()] = {
            { "value", BaseUtility::parameterValueToJson(*param) }
        };
    }

    return {
        { "id",         pluginInfo->id() },
        { "threshold",  pluginInfo->getThreshold() },
        { "enabled",    context.isPluginEnabled() },
        { "parameters", parametersJson }
    };
}

nlohmann::ordered_json EvaluationUtility::toJson(const DatasetEvaluationEngine::PluginDTO& dto)
{
    nlohmann::ordered_json parametersJson = nlohmann::ordered_json::object();

    for (const auto& param : dto.parameters)
    {
        const std::vector<std::string> categoryParts = BaseUtility::splitCategory(param.categoryId);

        // Navigate to the nested category location
        nlohmann::ordered_json* current = &parametersJson;
        for (const auto& part : categoryParts)
        {
            if (!current->contains(part))
            {
                (*current)[part] = nlohmann::ordered_json::object();
            }
            current = &(*current)[part];
        }

        // Add parameter at the leaf level, keyed by parameter id
        (*current)[param.paramId] = {
            { "value", BaseUtility::variantToJson(param.value) }
        };
    }

    return {
        { "id",         dto.id},
        { "threshold",  dto.threshold },
        { "enabled",    dto.enabled },
        { "parameters", parametersJson }
    };
}