#include "CalibratedRigConnectivityCheck.hpp"


CalibratedRigConnectivityCheck::CalibratedRigConnectivityCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(ConnectivityCheckCore::DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<CalibratedRigConnectivityCheck> CalibratedRigConnectivityCheck::create(double threshold)
{
    struct Enabler : public CalibratedRigConnectivityCheck
    {
        Enabler(double thr) : CalibratedRigConnectivityCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> CalibratedRigConnectivityCheck::executeImpl(
    const CalibratedRigSequence& rig,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    const std::map<FrameSetId, CalibratedFrameSet>& frameSets = rig.rig.frameSets();

    if (frameSets.empty())
        return executionResult(0.0, std::make_shared<ConnectivityCheckDebug>());

    // 1. Shared observations per camera pair
    std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>> sharedObs;
    std::set<std::string> allCams;
    MultiCameraHelpers::collectSharedObservations(rig.rig.frameSets(), sharedObs, allCams, rig.cameras);

    // Cameras that are part of the rig but never co-observed must show up as isolated nodes
    for (const auto& [camId, _] : rig.calibratedCameras)
    {
        allCams.insert(camId);
    }

    if (allCams.size() < 2)
    {
        return executionFailed("At least 2 cameras are required");
    }

    // 2. Compute connectivity
    ConnectivityCheckCore::Result result = ConnectivityCheckCore::compute(sharedObs, { allCams.begin(), allCams.end() }, *this);

    return executionResult(
        result.score,
        std::make_shared<ConnectivityCheckDebug>(std::move(result.debug))
    );
}

void CalibratedRigConnectivityCheck::validateParameters() const
{
    ConnectivityCheckCore::Parameters::validate(*this);
}

std::string CalibratedRigConnectivityCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Connectivity check failed";
    case EvaluationSeverity::CRITICAL:
        return "Connectivity is not covered by multi-view board images";
    case EvaluationSeverity::WARNING:
        return "Connectivity is not sufficiently covered by multi-view board images";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}
