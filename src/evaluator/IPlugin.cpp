#include "IPlugin.hpp"
#include <stdexcept>


// Concrete implementation of PluginInfo used to provide a read-only interface to a Plugin.
class PluginInfoImpl : public PluginInfo
{
public:
    PluginInfoImpl(const std::shared_ptr<const IPlugin>& plugin)
        : plugin_(plugin)
    {
        if (!plugin_)
        {
            throw std::invalid_argument("plugin is nullptr");
        }
    }

    /////////////////////////////////////////////////////////////

    const std::string& id() const
    {
        return plugin_->id();
    }

    const std::string& name() const
    {
        return plugin_->name();
    }

    const std::string& description() const
    {
        return plugin_->description();
    }

    double getThreshold() const
    {
        return plugin_->getThreshold();
    }

    bool supportsDebugResults() const
    {
        return plugin_->supportsDebugResults();
    }

private:
    std::shared_ptr<const IPlugin> plugin_;
};

/////////////////////////////////////////////////////////////

IPlugin::IPlugin(
    const std::string& id,
    const std::string& name,
    const std::string& description,
    const std::vector<std::string>& dependencies,
    double threshold)
    : id_(id),
    name_(name),
    description_(description),
    dependencies_(dependencies),
    threshold_(threshold)
{
}

/////////////////////////////////////////////////////////////

const std::string& IPlugin::id() const
{
    return id_;
}

const std::string& IPlugin::name() const
{
    return name_;
}

const std::string& IPlugin::description() const
{
    return description_;
}

const std::vector<std::string>& IPlugin::dependencies() const
{
    return dependencies_;
}

double IPlugin::getThreshold() const
{
    return threshold_;
}

void IPlugin::setThreshold(double thr)
{
    threshold_ = thr;
}

std::shared_ptr<PluginInfo> IPlugin::getPluginView() const
{
    return std::make_shared<PluginInfoImpl>(shared_from_this());
}
