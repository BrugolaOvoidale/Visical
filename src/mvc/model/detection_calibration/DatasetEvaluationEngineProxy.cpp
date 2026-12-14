#include "DatasetEvaluationEngineProxy.hpp"


DatasetEvaluationEngineProxy::DatasetEvaluationEngineProxy(const std::shared_ptr<DatasetEvaluationEngine>& engine)
{
    if (!engine)
    {
        throw std::invalid_argument("entryEvaluator is nullptr");
    }

    engine_ = engine;
}

///////////////////////////////////////////////////////////////////////////////

TaskResult DatasetEvaluationEngineProxy::setPluginParameter(
    const std::string& pluginId,
    const std::string& paramId,
    const std::string& categoryId,
    const std::variant<std::monostate, std::string, int, double, bool>& value)
{
    return engine_->setPluginParameter(pluginId, paramId, categoryId, value);
}

TaskResult DatasetEvaluationEngineProxy::resetPluginParameter(
    const std::string& pluginId,
    const std::string& paramId,
    const std::string& categoryId)
{
    return engine_->resetPluginParameter(pluginId, paramId, categoryId);
}

TaskResult DatasetEvaluationEngineProxy::setPluginThreshold(
    const std::string& pluginId,
    double threshold)
{
    return engine_->setPluginThreshold(pluginId, threshold);
}

std::shared_ptr<PluginContextInfo> DatasetEvaluationEngineProxy::getPluginContext(const std::string& pluginId) const
{
    return engine_->getPluginContext(pluginId);
}

TaskResult DatasetEvaluationEngineProxy::loadEntryPlugins(const std::vector<DatasetEvaluationEngine::PluginDTO>& config)
{
    return engine_->loadEntryPlugins(config);
}

std::vector<std::shared_ptr<PluginContextInfo>> DatasetEvaluationEngineProxy::getEntryPlugins() const
{
    return engine_->getEntryPlugins();
}

TaskResult DatasetEvaluationEngineProxy::registerEntryPlugin(const std::string& pluginId)
{
    return engine_->registerEntryPlugin(pluginId);
}

void DatasetEvaluationEngineProxy::unregisterEntryPlugin(const std::string& pluginId)
{
    return engine_->unregisterEntryPlugin(pluginId);
}

std::vector<std::shared_ptr<PluginContextInfo>> DatasetEvaluationEngineProxy::getAvailableEntryPlugins() const
{
    return engine_->getAvailableEntryPlugins();
}

void DatasetEvaluationEngineProxy::setGlobalEntryPluginsThreshold(double threshold)
{
    return engine_->setGlobalEntryPluginsThreshold(threshold);
}

TaskResult DatasetEvaluationEngineProxy::loadSequencePlugins(const std::vector<DatasetEvaluationEngine::PluginDTO>& config)
{
    return engine_->loadSequencePlugins(config);
}

std::vector<std::shared_ptr<PluginContextInfo>> DatasetEvaluationEngineProxy::getSequencePlugins() const
{
    return engine_->getSequencePlugins();
}

TaskResult DatasetEvaluationEngineProxy::registerSequencePlugin(const std::string& pluginId)
{
    return engine_->registerSequencePlugin(pluginId);
}

void DatasetEvaluationEngineProxy::unregisterSequencePlugin(const std::string& pluginId)
{
    return engine_->unregisterSequencePlugin(pluginId);
}

std::vector<std::shared_ptr<PluginContextInfo>> DatasetEvaluationEngineProxy::getAvailableSequencePlugins() const
{
    return engine_->getAvailableSequencePlugins();
}

void DatasetEvaluationEngineProxy::setGlobalSequencePluginsThreshold(double threshold)
{
    return engine_->setGlobalSequencePluginsThreshold(threshold);
}

TaskResult DatasetEvaluationEngineProxy::enablePlugin(
    const std::string& pluginId,
    bool enable)
{
    return engine_->enablePlugin(pluginId, enable);
}
