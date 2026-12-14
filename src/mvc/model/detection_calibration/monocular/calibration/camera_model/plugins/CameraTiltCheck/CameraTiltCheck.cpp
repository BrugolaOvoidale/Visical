#include "CameraTiltCheck.hpp"




CameraTiltCheck::CameraTiltCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<CameraTiltCheck> CameraTiltCheck::create(double threshold)
{
    struct Enabler : public CameraTiltCheck
    {
        Enabler(double thr) : CameraTiltCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> CameraTiltCheck::executeImpl(
    const CalibratedCamera& calibratedCamera,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    const std::vector<CalibratedBoard>& calibratedBoards = calibratedCamera.calibratedBoards();
    std::vector<std::shared_ptr<Board>> boards;
    boards.reserve(calibratedBoards.size());

    for (const auto& cb : calibratedBoards) boards.push_back(std::make_shared<Board>(cb.board()));

    TiltCheckCore::Result result = TiltCheckCore::compute(boards, *this);

    return executionResult(
        result.score,
        std::make_shared<TiltCheckDebug>(std::move(result.debug))
    );
}

void CameraTiltCheck::validateParameters() const
{
    TiltCheckCore::Parameters::validate(*this);
}

std::string CameraTiltCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Tilt check failed";
    case EvaluationSeverity::CRITICAL:
        return "Tilt angles are not covered by sequence";
    case EvaluationSeverity::WARNING:
        return "Tilt angles are not enough covered by sequence";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}