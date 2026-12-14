#include "TiltCheck.hpp"
#include <numbers>
#include <opencv2/calib3d.hpp>




TiltCheck::TiltCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(TiltCheckCore::DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<TiltCheck> TiltCheck::create(double threshold)
{
    struct Enabler : public TiltCheck
    {
        Enabler(double thr) : TiltCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> TiltCheck::executeImpl(
    const std::vector<std::shared_ptr<Board>>& boards,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    if (boards.empty())
    {
        return executionResult(
            0.0,
            std::make_shared<TiltCheckDebug>(std::vector<TiltCheckDebug::BoardEntry>{}, 0.0, 0.0)
        );
    }

    TiltCheckCore::Result result = TiltCheckCore::compute(boards, *this);

    return executionResult(
        result.score,
        std::make_shared<TiltCheckDebug>(std::move(result.debug))
    );
}

void TiltCheck::validateParameters() const
{
    TiltCheckCore::Parameters::validate(*this);
}

std::string TiltCheck::getMessageForSeverity(EvaluationSeverity severity) const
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