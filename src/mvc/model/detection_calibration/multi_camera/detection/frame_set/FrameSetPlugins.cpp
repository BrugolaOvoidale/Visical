#include "FrameSetPlugins.hpp"
#include <evaluator/PluginContext.hpp>

#include "plugins/CoVisibilityCheck/CoVisibilityCheck.hpp"
#include "plugins/CoVisibilityCheck/CoVisibilityCheckRegistry.hpp"
#include "plugins/CoVisibilityCheck/CoVisibilityCheckTranslator.hpp"


const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& FrameSetPlugins::factories()
{
    static const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>> pluginFactories
    {
        {
            CoVisibilityCheck::ID,
            []()
            {
                return PluginContext::create(
                    CoVisibilityCheck::create(),
                    CoVisibilityCheckRegistry().getAllParameters(),
                    std::make_shared<CoVisibilityCheckTranslator>()
                );
            }
        },
    };

    return pluginFactories;
}
