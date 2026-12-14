#include "DatasetEvaluationEngine.hpp"
#include <UtilityFunctions.hpp>
#include <evaluator/IEvaluator.hpp>
#include <evaluator/PluginContext.hpp>
#include <evaluator/IPlugin.hpp>


DatasetEvaluationEngine::DatasetEvaluationEngine(
    std::shared_ptr<IEvaluator> entryEvaluator,
    std::shared_ptr<IEvaluator> sequenceEvaluator)
{
    if (!entryEvaluator)
    {
        throw std::invalid_argument("entryEvaluator is nullptr");
    }

    if (!sequenceEvaluator)
    {
        throw std::invalid_argument("sequenceEvaluator is nullptr");
    }

	entryEvaluator_ = std::move(entryEvaluator);
	sequenceEvaluator_ = std::move(sequenceEvaluator);
}

///////////////////////////////////////////////////////////////////////////////

TaskResult DatasetEvaluationEngine::setPluginParameter(
    const std::string& pluginId,
    const std::string& paramId,
    const std::string& categoryId,
    const std::variant<std::monostate, std::string, int, double, bool>& value)
{
    if (entryEvaluator_->hasPlugin(pluginId))
    {
        TaskResult setRes = entryEvaluator_->setPluginParameter(pluginId, paramId, categoryId, value);

        if (setRes.isSuccess())
            reEvaluateAllEntries(pluginId);

        return setRes;
    }
    else if (sequenceEvaluator_->hasPlugin(pluginId))
    {
        TaskResult setRes = sequenceEvaluator_->setPluginParameter(pluginId, paramId, categoryId, value);

        if (setRes.isSuccess())
            reEvaluateSequence(pluginId);

        return setRes;
    }

    return { false, { "No plugin with id " + pluginId, Log::Level::ERR } };
}

TaskResult DatasetEvaluationEngine::resetPluginParameter(
    const std::string& pluginId,
    const std::string& paramId,
    const std::string& categoryId)
{
    if (entryEvaluator_->hasPlugin(pluginId))
    {
        TaskResult resetRes = entryEvaluator_->resetPluginParameter(pluginId, paramId, categoryId);

        if (resetRes.isSuccess())
            reEvaluateAllEntries(pluginId);

        return resetRes;
    }
    else if (sequenceEvaluator_->hasPlugin(pluginId))
    {
        TaskResult resetRes = sequenceEvaluator_->resetPluginParameter(pluginId, paramId, categoryId);

        if (resetRes.isSuccess())
            reEvaluateSequence(pluginId);

        return resetRes;
    }

    return { false, { "No plugin with id " + pluginId, Log::Level::ERR } };
}

TaskResult DatasetEvaluationEngine::setPluginThreshold(
    const std::string& pluginId,
    double threshold)
{
    if (entryEvaluator_->hasPlugin(pluginId))
    {
        double oldValue = entryEvaluator_->setPluginThreshold(pluginId, threshold).value();

        if (oldValue != threshold)
            reEvaluateAllEntries(pluginId);

        return true;
    }
    else if (sequenceEvaluator_->hasPlugin(pluginId))
    {
        double oldValue = sequenceEvaluator_->setPluginThreshold(pluginId, threshold).value();

        if (oldValue != threshold)
            reEvaluateSequence(pluginId);

        return true;
    }

    return { false, { "No plugin with id " + pluginId, Log::Level::ERR } };
}

std::shared_ptr<PluginContextInfo> DatasetEvaluationEngine::getPluginContext(const std::string& pluginId) const
{
    std::shared_ptr<PluginContextInfo> pluginCtx = entryEvaluator_->getRegisteredPlugin(pluginId);

    if (!pluginCtx)
        pluginCtx = sequenceEvaluator_->getRegisteredPlugin(pluginId);

    return pluginCtx;
}

TaskResult DatasetEvaluationEngine::loadEntryPlugins(const std::vector<DatasetEvaluationEngine::PluginDTO>& config)
{
    return doLoadPlugins(
        config,
        entryEvaluator_,
        getEntryPluginsFactory()
    );
}

std::vector<std::shared_ptr<PluginContextInfo>> DatasetEvaluationEngine::getEntryPlugins() const
{
    return entryEvaluator_->getAllRegisteredPlugins();
}

TaskResult DatasetEvaluationEngine::registerEntryPlugin(const std::string& pluginId)
{
    const auto& factory = getEntryPluginsFactory();

    auto factoryIt = factory.find(pluginId);
    if (factoryIt == factory.end())
    {
        return { false, { "Plugin " + pluginId + " does not exists", Log::Level::ERR } };
    }

    bool success = entryEvaluator_->registerPlugin(factoryIt->second());

    if (!success)
    {
        return { false, { "Plugin " + pluginId + " has not same T as evaluator", Log::Level::ERR } };
    }

    reEvaluateAllEntries();

    return true;
}

void DatasetEvaluationEngine::unregisterEntryPlugin(const std::string& pluginId)
{
    if (!entryEvaluator_->hasPlugin(pluginId))
        return;

    entryEvaluator_->unregisterPlugin(pluginId);

    reEvaluateAllEntries();
}

std::vector<std::shared_ptr<PluginContextInfo>> DatasetEvaluationEngine::getAvailableEntryPlugins() const
{
    const auto& factory = getEntryPluginsFactory();

	std::vector<std::shared_ptr<PluginContextInfo>> availablePlugins;
	availablePlugins.reserve(factory.size());

    for (const auto& [_, f] : factory)
    {
		availablePlugins.push_back(f()->getPluginContextView());
    }

    return availablePlugins;
}

void DatasetEvaluationEngine::setGlobalEntryPluginsThreshold(double threshold)
{
    entryEvaluator_->setAllPluginsThreshold(threshold);

    reEvaluateAllEntries();
}

TaskResult DatasetEvaluationEngine::loadSequencePlugins(const std::vector<DatasetEvaluationEngine::PluginDTO>& config)
{
    return doLoadPlugins(
        config,
        sequenceEvaluator_,
        getSequencePluginsFactory()
    );
}

std::vector<std::shared_ptr<PluginContextInfo>> DatasetEvaluationEngine::getSequencePlugins() const
{
    return sequenceEvaluator_->getAllRegisteredPlugins();
}

TaskResult DatasetEvaluationEngine::registerSequencePlugin(const std::string& pluginId)
{
    const auto& factory = getSequencePluginsFactory();

    auto factoryIt = factory.find(pluginId);
    if (factoryIt == factory.end())
    {
        return { false, { "Plugin " + pluginId + " does not exists", Log::Level::ERR } };
    }

    bool success = sequenceEvaluator_->registerPlugin(factoryIt->second());

    if (!success)
    {
        return { false, { "Plugin " + pluginId + " has not same T as evaluator", Log::Level::ERR } };
    }

    reEvaluateSequence();

    return true;
}

void DatasetEvaluationEngine::unregisterSequencePlugin(const std::string& pluginId)
{
    if (!entryEvaluator_->hasPlugin(pluginId))
        return;

    sequenceEvaluator_->unregisterPlugin(pluginId);

    reEvaluateSequence();
}

std::vector<std::shared_ptr<PluginContextInfo>> DatasetEvaluationEngine::getAvailableSequencePlugins() const
{
    const auto& factory = getSequencePluginsFactory();

    std::vector<std::shared_ptr<PluginContextInfo>> availablePlugins;
    availablePlugins.reserve(factory.size());

    for (const auto& [_, f] : factory)
    {
        availablePlugins.push_back(f()->getPluginContextView());
    }

    return availablePlugins;
}

void DatasetEvaluationEngine::setGlobalSequencePluginsThreshold(double threshold)
{
    sequenceEvaluator_->setAllPluginsThreshold(threshold);

    reEvaluateSequence();
}

TaskResult DatasetEvaluationEngine::enablePlugin(
    const std::string& pluginId,
    bool enable)
{
    if (entryEvaluator_->hasPlugin(pluginId))
    {
        bool oldValue = entryEvaluator_->enablePlugin(pluginId, enable).value();

        if (oldValue != enable)
            reEvaluateAllEntries(pluginId);

        return true;
    }
    else if (sequenceEvaluator_->hasPlugin(pluginId))
    {
        bool oldValue = sequenceEvaluator_->enablePlugin(pluginId, enable).value();

        if (oldValue != enable)
            reEvaluateSequence(pluginId);

        return true;
    }

    return { false, { "No plugin with id " + pluginId, Log::Level::ERR } };
}

///////////////////////////////////////////////////////////////////////////////

std::shared_ptr<IEvaluator> DatasetEvaluationEngine::entryEvaluator() const
{
    return entryEvaluator_;
}

std::shared_ptr<IEvaluator> DatasetEvaluationEngine::sequenceEvaluator() const
{
    return sequenceEvaluator_;
}

///////////////////////////////////////////////////////////////////////////////

TaskResult DatasetEvaluationEngine::doLoadPlugins(
    const std::vector<DatasetEvaluationEngine::PluginDTO>& config,
    const std::shared_ptr<IEvaluator>& evaluator,
    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& factory)
{
    std::vector<Log> exitLogs;

    evaluator->unregisterAllPlugins();

    for (const auto& c : config)
    {
        const std::string& pluginId = c.id;

        auto factoryIt = factory.find(pluginId);
        if (factoryIt == factory.end())
        {
            exitLogs.push_back("Plugin " + pluginId + " does not exists");

            continue;
        }

        std::shared_ptr<PluginContext> pluginCtx = factoryIt->second();
        pluginCtx->enablePlugin(c.enabled);
        pluginCtx->getPlugin()->setThreshold(c.threshold);

        bool success = evaluator->registerPlugin(pluginCtx);

        if (success)
        {
            for (const auto& p : c.parameters)
            {
                TaskResult setRes = configurePluginParameter(pluginId, p.paramId, p.categoryId, p.value);

                UtilityFunctions::moveInto(setRes.takeLogs(), exitLogs);
            }
        }
    }

    return { true , std::move(exitLogs) };
}

TaskResult DatasetEvaluationEngine::configurePluginParameter(
    const std::string& pluginId,
    const std::string& paramId,
    const std::string& categoryId,
    const std::variant<std::monostate, std::string, int, double, bool>& value)
{
    if (entryEvaluator_->hasPlugin(pluginId))
    {
        TaskResult setRes = entryEvaluator_->setPluginParameter(pluginId, paramId, categoryId, value);

        return setRes;
    }
    else if (sequenceEvaluator_->hasPlugin(pluginId))
    {
        TaskResult setRes = sequenceEvaluator_->setPluginParameter(pluginId, paramId, categoryId, value);

        return setRes;
    }

    return { false, { "No plugin with id " + pluginId, Log::Level::ERR } };
}

