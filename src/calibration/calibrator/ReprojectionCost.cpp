#include "ReprojectionCost.hpp"


ReprojectionCost::ReprojectionCost(
    const cv::Point3d& boardPoint,
    const cv::Point2d& observedPixel,
    const cv::Matx33d& cameraMatrix,
    const DistortionModel& distortionModel)
    : boardPt_(boardPoint),
    obs_(observedPixel),
    cameraMatrix_(cameraMatrix),
    distortionModel_(distortionModel)
{
}

////////////////////////////////////

ceres::CostFunction* ReprojectionCost::Create(
    const cv::Point3d& boardPoint,
    const cv::Point2d& observedPixel,
    const cv::Matx33d& cameraMatrix,
    const DistortionModel& distortionModel)
{
    return new ceres::AutoDiffCostFunction<ReprojectionCost, 2, 6, 6>(
        new ReprojectionCost(boardPoint, observedPixel, cameraMatrix, distortionModel)
    );
}