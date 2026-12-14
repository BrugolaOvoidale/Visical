#include "CalibratedRigPlugins.hpp"
#include <evaluator/PluginContext.hpp>

#include "plugins/RigRMSErrorCheck/RigRMSErrorCheck.hpp"
#include "plugins/RigRMSErrorCheck/RigRMSErrorCheckRegistry.hpp"
#include "plugins/RigRMSErrorCheck/RigRMSErrorCheckTranslator.hpp"

#include "plugins/CalibratedRigConnectivityCheck/CalibratedRigConnectivityCheck.hpp"
#include <mvc/model/detection_calibration/common/plugins/ConnectivityCheck/ConnectivityCheckRegistry.hpp>
#include <mvc/model/detection_calibration/common/plugins/ConnectivityCheck/ConnectivityCheckTranslator.hpp>

#include "plugins/CalibratedRigFOVCoverageCheck/CalibratedRigFOVCoverageCheck.hpp"
#include <mvc/model/detection_calibration/common/plugins/RigFOVCoverageCheck/RigFOVCoverageCheckRegistry.hpp>
#include <mvc/model/detection_calibration/common/plugins/RigFOVCoverageCheck/RigFOVCoverageCheckTranslator.hpp>

#include "plugins/CalibratedRigPoseDiversityCheck/CalibratedRigPoseDiversityCheck.hpp"
#include <mvc/model/detection_calibration/common/plugins/PoseDiversityCheck/PoseDiversityCheckRegistry.hpp>
#include <mvc/model/detection_calibration/common/plugins/PoseDiversityCheck/PoseDiversityCheckTranslator.hpp>


const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& CalibratedRigPlugins::factories()
{
    static const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>> pluginFactories
    {
        {
            RigRMSErrorCheck::ID,
            []()
            {
                return PluginContext::create(
                    RigRMSErrorCheck::create(),
                    RigRMSErrorCheckRegistry().getAllParameters(),
                    std::make_shared<RigRMSErrorCheckTranslator>()
                );
            }
        },

        {
            CalibratedRigConnectivityCheck::ID,
            []()
            {
                return PluginContext::create(
                    CalibratedRigConnectivityCheck::create(),
                    ConnectivityCheckRegistry().getAllParameters(),
                    std::make_shared<ConnectivityCheckTranslator>()
                );
            }
        },

        {
            CalibratedRigFOVCoverageCheck::ID,
            []()
            {
                return PluginContext::create(
                    CalibratedRigFOVCoverageCheck::create(),
                    RigFOVCoverageCheckRegistry().getAllParameters(),
                    std::make_shared<RigFOVCoverageCheckTranslator>()
                );
            }
        },

        {
            CalibratedRigPoseDiversityCheck::ID,
            []()
            {
                return PluginContext::create(
                    CalibratedRigPoseDiversityCheck::create(),
                    PoseDiversityCheckRegistry().getAllParameters(),
                    std::make_shared<PoseDiversityCheckTranslator>()
                );
            }
        },
    };

    return pluginFactories;
}
