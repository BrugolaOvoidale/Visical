#include "CalibratedRigFOVCoverageCheck.hpp"


CalibratedRigFOVCoverageCheck::CalibratedRigFOVCoverageCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(RigFOVCoverageCheckCore::DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<CalibratedRigFOVCoverageCheck> CalibratedRigFOVCoverageCheck::create(double threshold)
{
    struct Enabler : public CalibratedRigFOVCoverageCheck
    {
        Enabler(double thr) : CalibratedRigFOVCoverageCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> CalibratedRigFOVCoverageCheck::executeImpl(
    const CalibratedRigSequence& rig,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    const std::map<FrameSetId, CalibratedFrameSet>& frameSets = rig.rig.frameSets();

    if (frameSets.empty())
        return executionResult(0.0, std::make_shared<RigFOVCoverageCheckDebug>());

    //  1. Collect shared observations per ordered camera pair
    std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>> sharedObs;
    std::set<std::string> allCams;
    MultiCameraHelpers::collectSharedObservations(rig.rig.frameSets(), sharedObs, allCams, rig.cameras);

    // 2. Compute rig FOV coverage
    RigFOVCoverageCheckCore::Result result = RigFOVCoverageCheckCore::compute(sharedObs, rig.calibratedCameras, *this);

    return executionResult(
        result.score,
        std::make_shared<RigFOVCoverageCheckDebug>(std::move(result.debug))
    );
}

void CalibratedRigFOVCoverageCheck::validateParameters() const
{
    FOVCoverageCheckCore::Parameters::validate(*this);
}

std::string CalibratedRigFOVCoverageCheck::getMessageForSeverity(EvaluationSeverity severity) const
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
