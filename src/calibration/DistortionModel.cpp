#include "DistortionModel.hpp"
#include <stdexcept>
#include <format>


DistortionModel::DistortionModel(DistortionModel::Type distType)
	: distType_(distType)
{
    createDistortionCoefficients();
}

DistortionModel::DistortionModel(const std::vector<double>& distCoeffs)
{
    validateDistCoeffs(distCoeffs);

    distType_ = coeffsCountToDistortionType(distCoeffs.size()).value();

    distCoeffs_ = distCoeffs;
}

/////////////////////////////////////////////////////////

DistortionModel DistortionModel::standard(
    double k1, double k2, double p1, double p2, double k3)
{
    std::vector<double> distCoeffs = std::vector<double>(
        distortionTypeToCoeffsCount(DistortionModel::Type::STANDARD),
        0.0
    );

    distCoeffs.at(0) = k1;
    distCoeffs.at(1) = k2;
    distCoeffs.at(2) = p1;
    distCoeffs.at(3) = p2;
    distCoeffs.at(4) = k3;

    return DistortionModel(distCoeffs);
}

DistortionModel DistortionModel::rational(
    double k1, double k2, double p1, double p2, double k3,
    double k4, double k5, double k6)
{
    std::vector<double> distCoeffs = std::vector<double>(
        distortionTypeToCoeffsCount(DistortionModel::Type::RATIONAL),
        0.0
    );

    distCoeffs.at(0) = k1;
    distCoeffs.at(1) = k2;
    distCoeffs.at(2) = p1;
    distCoeffs.at(3) = p2;
    distCoeffs.at(4) = k3;
    distCoeffs.at(5) = k4;
    distCoeffs.at(6) = k5;
    distCoeffs.at(7) = k6;

    return DistortionModel(distCoeffs);
}

DistortionModel DistortionModel::thinPrism(
    double k1, double k2, double p1, double p2, double k3,
    double k4, double k5, double k6,
    double s1, double s2, double s3, double s4)
{
    std::vector<double> distCoeffs = std::vector<double>(
        distortionTypeToCoeffsCount(DistortionModel::Type::THIN_PRISM),
        0.0
    );

    distCoeffs.at(0) = k1;
    distCoeffs.at(1) = k2;
    distCoeffs.at(2) = p1;
    distCoeffs.at(3) = p2;
    distCoeffs.at(4) = k3;
    distCoeffs.at(5) = k4;
    distCoeffs.at(6) = k5;
    distCoeffs.at(7) = k6;
    distCoeffs.at(8) = s1;
    distCoeffs.at(9) = s2;
    distCoeffs.at(10) = s3;
    distCoeffs.at(11) = s4;

    return DistortionModel(distCoeffs);
}

DistortionModel DistortionModel::tilted(
    double k1, double k2, double p1, double p2, double k3,
    double k4, double k5, double k6,
    double s1, double s2, double s3, double s4,
    double tx, double ty)
{
    std::vector<double> distCoeffs = std::vector<double>(
        distortionTypeToCoeffsCount(DistortionModel::Type::TILTED),
        0.0
    );

    distCoeffs.at(0) = k1;
    distCoeffs.at(1) = k2;
    distCoeffs.at(2) = p1;
    distCoeffs.at(3) = p2;
    distCoeffs.at(4) = k3;
    distCoeffs.at(5) = k4;
    distCoeffs.at(6) = k5;
    distCoeffs.at(7) = k6;
    distCoeffs.at(8) = s1;
    distCoeffs.at(9) = s2;
    distCoeffs.at(10) = s3;
    distCoeffs.at(11) = s4;
    distCoeffs.at(12) = tx;
    distCoeffs.at(13) = ty;

    return DistortionModel(distCoeffs);
}

/////////////////////////////////////////////////////////

size_t DistortionModel::distortionTypeToCoeffsCount(DistortionModel::Type distModel)
{
    switch (distModel)
    {
        case DistortionModel::Type::STANDARD:       return 5;

        case DistortionModel::Type::RATIONAL:       return 8;

        case DistortionModel::Type::THIN_PRISM:     return 12;

        case DistortionModel::Type::TILTED:         return 14;
    }
}

std::optional<DistortionModel::Type> DistortionModel::coeffsCountToDistortionType(size_t coeffs)
{
    switch (coeffs)
    {
        case 5:     return DistortionModel::Type::STANDARD;

        case 8:     return DistortionModel::Type::RATIONAL;

        case 12:    return DistortionModel::Type::THIN_PRISM;

        case 14:    return DistortionModel::Type::TILTED;

        default:    return std::nullopt;
    }
}

void DistortionModel::validateDistCoeffs(const std::vector<double>& distCoeffs)
{
    // 1. Check that vector is not empty
    if (distCoeffs.empty())
    {
        throw std::invalid_argument("Distortion coefficients vector is empty");
    }

    // 2. Get the total number of coefficients
    const size_t numCoeffs = distCoeffs.size();

    // 3. Infer distortion type from coefficient count
    // OpenCV supports: 5, 8, 12, or 14 coefficients
    std::optional<DistortionModel::Type> distType = coeffsCountToDistortionType(numCoeffs);
    if (!distType.has_value())
    {
        throw std::invalid_argument(
            "Invalid number of distortion coefficients: " +
            std::to_string(numCoeffs) +
            ". Expected 5, 8, 12, or 14"
        );
    }

    // 4. Validate coefficient values (check for NaN/Inf)
    for (size_t i = 0; i < numCoeffs; ++i)
    {
        double val = distCoeffs.at(i);
        if (std::isnan(val))
        {
            throw std::invalid_argument(
                std::format("Distortion coefficient at {} is NaN", i)
            );
        }
        else if (std::isinf(val))
        {
            throw std::invalid_argument(
                std::format("Distortion coefficient at {} is Inf", i)
            );
        }
    }
}

const std::vector<double>& DistortionModel::coeffs() const
{
    return distCoeffs_;
}

DistortionModel::Type DistortionModel::type() const
{
    return distType_;
}

size_t DistortionModel::coeffsCount() const
{
    return distortionTypeToCoeffsCount(distType_);
}

double DistortionModel::coeffOrZero(size_t index) const noexcept
{
    return index < coeffsCount()
        ? distCoeffs_.at(index)
        : 0.0;
}

/////////////////////////////////////////////////////////

void DistortionModel::createDistortionCoefficients()
{
    distCoeffs_ = std::vector<double>(coeffsCount(), 0.0);
}