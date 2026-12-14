#include "DetectionPipeline.hpp"
#include <format>


DetectionPipeline::DetectionPipeline(
    Detector detector,
    std::shared_ptr<const ImagePreprocessor> preprocessor,
    std::shared_ptr<Evaluator<std::shared_ptr<Board>>> boardEvaluator)
    : detector_(std::move(detector)),
      preprocessor_(std::move(preprocessor)),
      boardEvaluator_(std::move(boardEvaluator))
{
}

DetectionPipeline::~DetectionPipeline() = default;

//////////////////////////////////////////////////////////////////////

DetectionOutcome DetectionPipeline::run(
    const CvImage& original,
    const std::string& label)
{
    DetectionOutcome outcome;

    const CvImage image = preprocessor_->apply(original);

    const cv::Size& expected = detector_.getCameraIntrinsics().imageSize();
    if (image.size() != expected)
    {
        outcome.status = DetectionOutcome::Status::IMAGE_SIZE_MISMATCH;

        outcome.message = std::format(
            "Error image after preprocessing -> image size mismatch: expected ({} ; {}), got ({} ; {})",
            expected.width, expected.height, image.width(), image.height()
        );

        return outcome;
    }

    std::shared_ptr<Board> board;
    try
    {
        board = std::make_shared<Board>(std::move(detector_.detect(image)));
    }
    catch (const std::exception& ex)
    {
        outcome.status = DetectionOutcome::Status::DETECTION_ERROR;

        outcome.message = label.empty()
            ? std::string("Error detection -> ") + ex.what()
            : "Error detection '" + label + "' -> " + ex.what();

        return outcome;
    }

    outcome.board = std::make_shared<EvaluatedBoard>(std::move(boardEvaluator_->evaluate(board)));
    outcome.status = DetectionOutcome::Status::OK;

    return outcome;
}


///////////////////////////////////////////////////////////////////////////////


DetectionPipelineFactory::DetectionPipelineFactory(
    std::shared_ptr<const ImagePreprocessor> preprocessor,
    std::shared_ptr<Evaluator<std::shared_ptr<Board>>> boardEvaluator)
    : preprocessor_(std::move(preprocessor)),
      boardEvaluator_(std::move(boardEvaluator))
{
}

DetectionPipelineFactory::~DetectionPipelineFactory() = default;

///////////////////////////////////////////////////////////////////////////////

TaskResultP<std::shared_ptr<DetectionPipeline>> DetectionPipelineFactory::create(const DetectionSessionConfig& config) const
{
    if (!config.pattern)
    {
        return { std::nullopt, { "No pattern parameters in the session", Log::Level::ERR } };
    }

    std::optional<Detector> detector;

    try
    {
        detector = Detector(config.intrinsics, *config.pattern);
    }
    catch (const std::exception& ex)
    {
        return { std::nullopt, { ex.what(), Log::Level::ERR}};
    }

    return std::make_shared<DetectionPipeline>(std::move(detector.value()), preprocessor_, boardEvaluator_);
}
