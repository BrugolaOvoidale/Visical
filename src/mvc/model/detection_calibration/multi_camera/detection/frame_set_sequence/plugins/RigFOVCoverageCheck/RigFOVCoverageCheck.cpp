#include "RigFOVCoverageCheck.hpp"
#include <opencv2/calib3d.hpp>
#include <calibration/Board.hpp>
#include <mvc/model/detection_calibration/common/plugins/MultiCameraHelpers.hpp>
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckCore.hpp>


RigFOVCoverageCheck::RigFOVCoverageCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(RigFOVCoverageCheckCore::DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<RigFOVCoverageCheck> RigFOVCoverageCheck::create(double threshold)
{
    struct Enabler : public RigFOVCoverageCheck
    {
        Enabler(double thr) : RigFOVCoverageCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> RigFOVCoverageCheck::executeImpl(
    const RigSequence& rigSequence,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    std::vector<std::shared_ptr<DetectionFrameSetResult>> frameSets = rigSequence.frameSets;

    if (frameSets.empty())
        return executionResult(0.0, std::make_shared<RigFOVCoverageCheckDebug>());

    //  1. Collect shared observations per ordered camera pair
    std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>> sharedObs;
    std::set<std::string> allCams;
    MultiCameraHelpers::collectSharedObservations(rigSequence.frameSets, sharedObs, allCams);

    // 2. Compute rig FOV coverage
    RigFOVCoverageCheckCore::Result result = RigFOVCoverageCheckCore::compute(sharedObs, rigSequence.cameras, *this);

    return executionResult(
        result.score,
        std::make_shared<RigFOVCoverageCheckDebug>(std::move(result.debug))
    );
}

void RigFOVCoverageCheck::validateParameters() const
{
    RigFOVCoverageCheckCore::Parameters::validate(static_cast<const RigFOVCoverageCheckCore::Parameters>(*this));
}

std::string RigFOVCoverageCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "FOV check failed";
    case EvaluationSeverity::CRITICAL:
        return "Field of view is not covered by board images";
    case EvaluationSeverity::WARNING:
        return "Field of view is not enough covered by board images";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}
