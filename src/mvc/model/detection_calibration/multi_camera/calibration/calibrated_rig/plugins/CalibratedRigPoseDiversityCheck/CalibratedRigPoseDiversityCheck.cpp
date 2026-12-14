#include "CalibratedRigPoseDiversityCheck.hpp"


CalibratedRigPoseDiversityCheck::CalibratedRigPoseDiversityCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(PoseDiversityCheckCore::DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<CalibratedRigPoseDiversityCheck> CalibratedRigPoseDiversityCheck::create(double threshold)
{
    struct Enabler : public CalibratedRigPoseDiversityCheck
    {
        Enabler(double thr) : CalibratedRigPoseDiversityCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> CalibratedRigPoseDiversityCheck::executeImpl(
    const CalibratedRigSequence& rig,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    const std::map<FrameSetId, CalibratedFrameSet>& frameSets = rig.rig.frameSets();

    if (frameSets.empty())
        return executionResult(0.0, std::make_shared<PoseDiversityCheckDebug>());

    // 1. Shared observations per camera pair
    std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>> sharedObs;
    std::set<std::string> allCams;
    MultiCameraHelpers::collectSharedObservations(rig.rig.frameSets(), sharedObs, allCams, rig.cameras);

    // 2. Compute pose diversity
    PoseDiversityCheckCore::Result result = PoseDiversityCheckCore::compute(sharedObs, rig.calibratedCameras, *this);

    return executionResult(
        result.score,
        std::make_shared<PoseDiversityCheckDebug>(std::move(result.debug))
    );
}

void CalibratedRigPoseDiversityCheck::validateParameters() const
{
    PoseDiversityCheckCore::Parameters::validate(*this);
}

std::string CalibratedRigPoseDiversityCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Pose Diversity check failed";
    case EvaluationSeverity::CRITICAL:
        return "Pose diversity is not covered by multi-view board images";
    case EvaluationSeverity::WARNING:
        return "Pose diversity is not sufficiently covered by multi-view board images";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}
