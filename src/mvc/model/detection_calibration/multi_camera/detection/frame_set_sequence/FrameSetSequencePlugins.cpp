#include "FrameSetSequencePlugins.hpp"
#include <evaluator/PluginContext.hpp>

#include "plugins/RigFOVCoverageCheck/RigFOVCoverageCheck.hpp"
#include <mvc/model/detection_calibration/common/plugins/RigFOVCoverageCheck/RigFOVCoverageCheckRegistry.hpp>
#include <mvc/model/detection_calibration/common/plugins/RigFOVCoverageCheck/RigFOVCoverageCheckTranslator.hpp>

#include "plugins/PoseDiversityCheck/PoseDiversityCheck.hpp"
#include <mvc/model/detection_calibration/common/plugins/PoseDiversityCheck/PoseDiversityCheckRegistry.hpp>
#include <mvc/model/detection_calibration/common/plugins/PoseDiversityCheck/PoseDiversityCheckTranslator.hpp>

#include "plugins/ConnectivityCheck/ConnectivityCheck.hpp"
#include <mvc/model/detection_calibration/common/plugins/ConnectivityCheck/ConnectivityCheckRegistry.hpp>
#include <mvc/model/detection_calibration/common/plugins/ConnectivityCheck/ConnectivityCheckTranslator.hpp>


const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& FrameSetSequencePlugins::factories()
{
    static const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>> pluginFactories
    {
        {
            RigFOVCoverageCheck::ID,
            []()
            {
                return PluginContext::create(
                    RigFOVCoverageCheck::create(),
                    RigFOVCoverageCheckRegistry().getAllParameters(),
                    std::make_shared<RigFOVCoverageCheckTranslator>()
                );
            }
        },

        {
            PoseDiversityCheck::ID,
            []()
            {
                return PluginContext::create(
                    PoseDiversityCheck::create(),
                    PoseDiversityCheckRegistry().getAllParameters(),
                    std::make_shared<PoseDiversityCheckTranslator>()
                );
            }
        },

        {
            ConnectivityCheck::ID,
            []()
            {
                return PluginContext::create(
                    ConnectivityCheck::create(),
                    ConnectivityCheckRegistry().getAllParameters(),
                    std::make_shared<ConnectivityCheckTranslator>()
                );
            }
        },
    };

    return pluginFactories;
}
