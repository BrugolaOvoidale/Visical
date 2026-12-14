#include "CalibratedFrameSetPlugins.hpp"
#include <evaluator/PluginContext.hpp>

#include "plugins/FrameSetRMSErrorCheck/FrameSetRMSErrorCheck.hpp"
#include "plugins/FrameSetRMSErrorCheck/FrameSetRMSErrorCheckRegistry.hpp"
#include "plugins/FrameSetRMSErrorCheck/FrameSetRMSErrorCheckTranslator.hpp"


const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& CalibratedFrameSetPlugins::factories()
{
    static const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>> pluginFactories
    {
        {
            FrameSetRMSErrorCheck::ID,
            []()
            {
                return PluginContext::create(
                    FrameSetRMSErrorCheck::create(),
                    FrameSetRMSErrorCheckRegistry().getAllParameters(),
                    std::make_shared<FrameSetRMSErrorCheckTranslator>()
                );
            }
        }
    };

    return pluginFactories;
}
