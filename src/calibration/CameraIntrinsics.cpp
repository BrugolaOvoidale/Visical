#include "CameraIntrinsics.hpp"
#include <stdexcept>
#include <format>


CameraIntrinsics::CameraIntrinsics(
    const cv::Size& imageSize,
    cv::Matx33d camMatrix,
    DistortionModel distModel)
    : distModel_(distModel)
{
    validateCamMatrix(camMatrix);

    imageSize_ = imageSize;

    cameraMatrix_ = std::move(camMatrix);

    mode_ = CameraIntrinsics::Mode::FREE;
}

CameraIntrinsics::CameraIntrinsics(
    int imageWidth,
    int imageHeight,
    cv::Matx33d camMatrix,
    DistortionModel distModel)
    : distModel_(distModel)
{
    validateCamMatrix(camMatrix);

    imageSize_ = { imageWidth, imageHeight };

    cameraMatrix_ = std::move(camMatrix);

    mode_ = CameraIntrinsics::Mode::FREE;
}

CameraIntrinsics::CameraIntrinsics(
    Mode mode,
    const cv::Size& imageSize,
    cv::Matx33d camMatrix,
    DistortionModel distModel)
    : distModel_(distModel)
{
    validateCamMatrix(camMatrix);

    imageSize_ = imageSize;

    cameraMatrix_ = std::move(camMatrix);

    mode_ = mode;
}

CameraIntrinsics::CameraIntrinsics(
    Mode mode,
    int imageWidth,
    int imageHeight,
    cv::Matx33d camMatrix,
    DistortionModel distModel)
    : distModel_(distModel)
{
    validateCamMatrix(camMatrix);

    imageSize_ = { imageWidth, imageHeight };

    cameraMatrix_ = std::move(camMatrix);

    mode_ = mode;
}

///////////////////////////////////////////////////////////

CameraIntrinsics CameraIntrinsics::automatic(
    const cv::Size& imageSize,
    DistortionModel distModel)
{
    double max = std::max(imageSize.width, imageSize.height);

    double fx = max;
    double fy = max;
    double cx = imageSize.width / 2.0;
    double cy = imageSize.height / 2.0;

    cv::Matx33d cameraMatrix(
        fx, 0, cx,
        0, fy, cy,
        0, 0, 1
    );

    return CameraIntrinsics(Mode::AUTOMATIC, imageSize, cameraMatrix, distModel);
}

CameraIntrinsics CameraIntrinsics::automatic(
    int imageWidth,
    int imageHeight,
    DistortionModel distModel)
{
    double max = std::max(imageWidth, imageHeight);

    double fx = max;
    double fy = max;
    double cx = imageWidth / 2.0;
    double cy = imageHeight / 2.0;

    cv::Matx33d cameraMatrix(
        fx, 0, cx,
        0, fy, cy,
        0, 0, 1
    );

    return CameraIntrinsics(Mode::AUTOMATIC, imageWidth, imageHeight, cameraMatrix, distModel);
}

CameraIntrinsics CameraIntrinsics::fromHardware(
    const cv::Size& imageSize,
    double focalLength,
    const cv::Size2d& pixelPitch,
    DistortionModel distModel)
{
    double fx = focalLength / pixelPitch.width;
    double fy = focalLength / pixelPitch.height;
    double cx = imageSize.width / 2.0;
    double cy = imageSize.height / 2.0;

    cv::Matx33d cameraMatrix(
        fx, 0, cx,
        0, fy, cy,
        0, 0, 1
    );

    return CameraIntrinsics(Mode::FROM_HARDWARE, imageSize, cameraMatrix, distModel);
}

CameraIntrinsics CameraIntrinsics::fromHardware(
    int imageWidth,
    int imageHeight,
    double focalLength,
    double pixelPitchWidth,
    double pixelPitchHeight,
    DistortionModel distModel)
{
    double fx = focalLength / pixelPitchWidth;
    double fy = focalLength / pixelPitchHeight;
    double cx = imageWidth / 2.0;
    double cy = imageHeight / 2.0;

    cv::Matx33d cameraMatrix(
        fx, 0, cx,
        0, fy, cy,
        0, 0, 1
    );

    return CameraIntrinsics(Mode::FROM_HARDWARE, imageWidth, imageHeight, cameraMatrix, distModel);
}

CameraIntrinsics CameraIntrinsics::free(
    const cv::Size& imageSize,
    double fx,
    double fy,
    double cx,
    double cy,
    DistortionModel distModel)
{
    cv::Matx33d cameraMatrix(
        fx, 0, cx,
        0, fy, cy,
        0, 0, 1
    );

    return CameraIntrinsics(Mode::FREE, imageSize, cameraMatrix, distModel);
}

CameraIntrinsics CameraIntrinsics::free(
    int imageWidth,
    int imageHeight,
    double fx,
    double fy,
    double cx,
    double cy,
    DistortionModel distModel)
{
    cv::Matx33d cameraMatrix(
        fx, 0, cx,
        0, fy, cy,
        0, 0, 1
    );

    return CameraIntrinsics(Mode::FREE, imageWidth, imageHeight, cameraMatrix, distModel);
}

///////////////////////////////////////////////////////////

bool CameraIntrinsics::operator==(const CameraIntrinsics& other) const
{
    return mode_ == other.mode_ &&
        imageSize_ == other.imageSize_ &&
        compareMatrix(cameraMatrix_, other.cameraMatrix_) &&
        distModel_ == other.distModel_;
}

///////////////////////////////////////////////////////////

void CameraIntrinsics::validateCamMatrix(const cv::Matx33d& camMatrix)
{
    // 1. Validate coefficient values (e.g., check for NaN/Inf)
    for (size_t r = 0; r < cv::Matx33d::rows; ++r)
    {
        for (size_t c = 0; c < cv::Matx33d::cols; ++c)
        {
            const double val = camMatrix(r, c);

            if (std::isnan(val))
            {
                throw std::invalid_argument(
                    std::format("Distortion coefficient at ({} ; {}) is NaN", r, c)
                );
            }
            else if (std::isinf(val))
            {
                throw std::invalid_argument(
                    std::format("Distortion coefficient at ({} ; {}) is Inf", r, c)
                );
            }
        }
    }
}

const cv::Size& CameraIntrinsics::imageSize() const
{
    return imageSize_;
}

const cv::Matx33d& CameraIntrinsics::cameraMatrix() const
{
    return cameraMatrix_;
}

const DistortionModel& CameraIntrinsics::distortionModel() const
{
    return distModel_;
}

CameraIntrinsics::Mode CameraIntrinsics::mode() const
{
    return mode_;
}

////////////////////////////////////////////////////////////////////////////

bool CameraIntrinsics::compareMatrix(
    const cv::Matx33d& mat1,
    const cv::Matx33d& mat2,
    double eps)
{
    for (size_t r = 0; r < cv::Matx33d::rows; ++r)
    {
        for (size_t c = 0; c < cv::Matx33d::cols; ++c)
        {
            if (std::abs(mat1(r, c) - mat2(r, c)) > eps)
                return false;
        }
    }

    return true;
}
