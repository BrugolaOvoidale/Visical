#include "CameraModelPlugins.hpp"
#include <evaluator/PluginContext.hpp>

#include "plugins/CameraRMSErrorCheck/CameraRMSErrorCheck.hpp"
#include "plugins/CameraRMSErrorCheck/CameraRMSErrorCheckRegistry.hpp"
#include "plugins/CameraRMSErrorCheck/CameraRMSErrorCheckTranslator.hpp"

#include "plugins/CameraFOVCoverageCheck/CameraFOVCoverageCheck.hpp"
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckRegistry.hpp>
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckTranslator.hpp>

#include "plugins/CameraTiltCheck/CameraTiltCheck.hpp"
#include <mvc/model/detection_calibration/common/plugins/TiltCheck/TiltCheckRegistry.hpp>
#include <mvc/model/detection_calibration/common/plugins/TiltCheck/TiltCheckTranslator.hpp>


const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& CameraModelPlugins::factories()
{
    static const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>> pluginFactories
    {
        {
            CameraRMSErrorCheck::ID,
            []()
            {
                return PluginContext::create(
                    CameraRMSErrorCheck::create(),
                    CameraRMSErrorCheckRegistry().getAllParameters(),
                    std::make_shared<CameraRMSErrorCheckTranslator>()
                );
            }
        },

        {
            CameraFOVCoverageCheck::ID,
            []()
            {
                return PluginContext::create(
                    CameraFOVCoverageCheck::create(),
                    FOVCoverageCheckRegistry().getAllParameters(),
                    std::make_shared<FOVCoverageCheckTranslator>()
                );
            }
        },

        {
            CameraTiltCheck::ID,
            []()
            {
                return PluginContext::create(
                    CameraTiltCheck::create(),
                    TiltCheckRegistry().getAllParameters(),
                    std::make_shared<TiltCheckTranslator>()
                );
            }
        }
    };

    return pluginFactories;
}
