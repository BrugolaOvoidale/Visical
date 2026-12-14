#include "ConnectivityCheck.hpp"
#include <numeric>
#include <mvc/model/detection_calibration/common/plugins/ConnectivityCheck/ConnectivityCheckCore.hpp>


ConnectivityCheck::ConnectivityCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(ConnectivityCheckCore::DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<ConnectivityCheck> ConnectivityCheck::create(double threshold)
{
    struct Enabler : public ConnectivityCheck
    {
        Enabler(double thr) : ConnectivityCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> ConnectivityCheck::executeImpl(
    const RigSequence& rigSequence,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    if (rigSequence.frameSets.empty())
        return executionResult(0.0, std::make_shared<ConnectivityCheckDebug>());

    // 1. Shared observations per camera pair
    std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>> sharedObs;
    std::set<std::string> allCams;
    MultiCameraHelpers::collectSharedObservations(rigSequence.frameSets, sharedObs, allCams);

    // Cameras that are part of the rig but never co-observed must show up as isolated nodes
    for (const auto& [camId, _] : rigSequence.cameras)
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

void ConnectivityCheck::validateParameters() const
{
    ConnectivityCheckCore::Parameters::validate(*this);
}

std::string ConnectivityCheck::getMessageForSeverity(EvaluationSeverity severity) const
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
