#pragma once
#include <calibration/Board.hpp>
#include <calibration/detector/Detector.hpp>
#include <evaluator/Evaluator.hpp>
#include "board/EvaluatedBoard.hpp"
#include "DetectionCommon.hpp"
#include "ImagePreprocessor.hpp"


/** @brief Result of pushing one frame through the pipeline. */
struct DetectionOutcome
{
    enum class Status { OK, IMAGE_SIZE_MISMATCH, DETECTION_ERROR };

    Status status = Status::DETECTION_ERROR;
    std::shared_ptr<EvaluatedBoard> board;   ///< Valid only when ok().
    std::string message;                     ///< Valid only when !ok().

    bool ok() const { return status == Status::OK; }
    Log toLog() const { return Log(message, Log::Level::ERR); }
};

/**
 * @brief preprocess -> size check -> detect -> evaluate, for ONE frame.
 */
class DetectionPipeline
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionPipeline(
        Detector detector,
        std::shared_ptr<const ImagePreprocessor> preprocessor,
        std::shared_ptr<Evaluator<std::shared_ptr<Board>>> boardEvaluator
    );

    ~DetectionPipeline();

    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @param label Optional context (file path, board id...) used in error messages. */
    DetectionOutcome run(
        const CvImage& original,
        const std::string& label = {}
    );

private:
    Detector detector_;

    std::shared_ptr<const ImagePreprocessor> preprocessor_;

    std::shared_ptr<Evaluator<std::shared_ptr<Board>>> boardEvaluator_;
};

/** @brief Builds pipelines from a session configuration. */
class DetectionPipelineFactory
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionPipelineFactory(
        std::shared_ptr<const ImagePreprocessor> preprocessor,
        std::shared_ptr<Evaluator<std::shared_ptr<Board>>> boardEvaluator
    );

    ~DetectionPipelineFactory();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @returns nullptr on failure, with the reason in 'error'. */
    TaskResultP<std::shared_ptr<DetectionPipeline>> create(const DetectionSessionConfig& config) const;

private:
    std::shared_ptr<const ImagePreprocessor> preprocessor_;

    std::shared_ptr<Evaluator<std::shared_ptr<Board>>> boardEvaluator_;
};
