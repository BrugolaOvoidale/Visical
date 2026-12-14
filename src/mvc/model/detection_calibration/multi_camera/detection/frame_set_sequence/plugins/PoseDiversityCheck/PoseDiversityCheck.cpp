#include "PoseDiversityCheck.hpp"
#include <opencv2/calib3d.hpp>
#include <calibration/Board.hpp>
#include <mvc/model/detection_calibration/common/plugins/MultiCameraHelpers.hpp>


PoseDiversityCheck::PoseDiversityCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(PoseDiversityCheckCore::DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PoseDiversityCheck> PoseDiversityCheck::create(double threshold)
{
    struct Enabler : public PoseDiversityCheck
    {
        Enabler(double thr) : PoseDiversityCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> PoseDiversityCheck::executeImpl(
    const RigSequence& rigSequence,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    try
    {
        if (rigSequence.frameSets.empty())
            return executionResult(0.0, std::make_shared<PoseDiversityCheckDebug>());

        // 1. Shared observations per camera pair
        std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>> sharedObs;
        std::set<std::string> allCams;
        MultiCameraHelpers::collectSharedObservations(rigSequence.frameSets, sharedObs, allCams);

        // 2. Compute pose diversity
        PoseDiversityCheckCore::Result result = PoseDiversityCheckCore::compute(sharedObs, rigSequence.cameras, *this);

        return executionResult(
            result.score,
            std::make_shared<PoseDiversityCheckDebug>(std::move(result.debug))
        );
    }
    catch (const std::exception& ex)
    {
        return executionFailed(ex.what());
    }
}

void PoseDiversityCheck::validateParameters() const
{
    PoseDiversityCheckCore::Parameters::validate(*this);
}

std::string PoseDiversityCheck::getMessageForSeverity(EvaluationSeverity severity) const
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
