#include "TiltCheckCore.hpp"
#include <stdexcept>
#include <numbers>
#include <calibration/Board.hpp>


// Check if two poses are equal, whitin tolerances
static bool posesEqual(
    const Pose& a,
    const Pose& b,
    double rotTol = 1e-9,
    double transTol = 1e-9)
{
    return cv::norm(a.R, b.R, cv::NORM_INF) <= rotTol &&
        cv::norm(a.t, b.t, cv::NORM_INF) <= transTol;
}

// Normalize angles to [-180, 180] range
static double wrapDeg(double deg)
{
    deg = std::fmod(deg, 360.0);

    if (deg > 180.0)  deg -= 360.0;
    if (deg <= -180.0) deg += 360.0;

    return deg;
}

/**
 * @brief Decomposes a rotation matrix into Euler angles.
 * @param[in] R The 3x3 rotation matrix.
 * @param[out] slant Rotation around the X-axis.
 * @param[out] pan Rotation around the Y-axis.
 * @param[out] roll Rotation around the Z-axis.
 */
static void extractEulerAngles(
    const cv::Matx33d& R,
    double& slant,
    double& pan,
    double& roll)
{
    // Extract Euler angles from rotation matrix (ZYX convention)
    // Rz (roll) -> Ry (pan) -> Rx (slant/tilt)

    double sy = std::sqrt(
        R(0, 0) * R(0, 0) +
        R(1, 0) * R(1, 0)
    );

    // Testing whether the rotation matrix is close to a singular configuration
    bool singular = sy < 1e-6;

    if (!singular)
    {
        slant = std::atan2(R(2, 1), R(2, 2));   // Rx (tilt)
        pan = std::atan2(-R(2, 0), sy);         // Ry (pan)
        roll = std::atan2(R(1, 0), R(0, 0));    // Rz (roll)
    }
    else
    {
        slant = std::atan2(-R(1, 2), R(1, 1));
        pan = std::atan2(-R(2, 0), sy);
        roll = 0;
    }
}

// Maps a normalized angle value to a 0-1 score using a non-linear exponent.
static double computeSingleScore(
    double normalizedAngle,
    double scoreExponent,
    double scoreAdjustmentMultiplier)
{
    const double a = std::abs(std::pow(
        std::cos(normalizedAngle * 2 * std::numbers::pi / 180.0),
        scoreExponent)
    );

    const double s = 1.0 - a;

    return std::min(s * scoreAdjustmentMultiplier, 1.0);
}

/////////////////////////////////////////////////////////////


void TiltCheckCore::Parameters::validate(const Parameters& params)
{
    if (params.minImages == 0)
        throw std::invalid_argument("minImages must be greater than 0");
}


/////////////////////////////////////////////////////////////


TiltCheckCore::Result TiltCheckCore::compute(
    const std::vector<std::shared_ptr<Board>>& boards,
    const Parameters& parameters)
{
    if (boards.empty())
    {
        throw std::invalid_argument("No boards provided");
    }

    const size_t nBoards = boards.size();

    // Mark duplicates
    std::vector<std::optional<size_t>> duplicateOf(nBoards);
    for (size_t i = 0; i + 1 < nBoards; ++i)
    {
        if (duplicateOf[i] || !boards[i]->hasPose())
            continue;

        for (size_t j = i + 1; j < nBoards; ++j)
        {
            if (duplicateOf[j] || !boards[j]->hasPose())
                continue;

            if (posesEqual(boards[i]->pose(), boards[j]->pose()))
                duplicateOf[j] = i;
        }
    }

    std::vector<TiltCheckDebug::BoardEntry> boardEntries(nBoards);
    std::vector<double> slantScores, panScores;

    for (size_t i = 0; i < nBoards; ++i)
    {
        const std::shared_ptr<Board> board = boards[i];
        TiltCheckDebug::BoardEntry& entry = boardEntries[i];

        if (duplicateOf[i])
        {
            entry.status = TiltCheckDebug::BoardEntry::BoardStatus::DUPLICATED;
            entry.duplicateOf = duplicateOf[i];
            continue;
        }

        if (!board->hasPose())
            continue;

        // Extract Euler angles
        double pitch, yaw, roll;
        extractEulerAngles(board->pose().R, pitch, yaw, roll);

        // Convert to degrees
        double pitchDeg = pitch * 180.0 / std::numbers::pi;
        double yawDeg = yaw * 180.0 / std::numbers::pi;
        double rollDeg = roll * 180.0 / std::numbers::pi;

        // Normalize angles to [-180, 180] range
        double slant = wrapDeg(pitchDeg);
        double pan = wrapDeg(yawDeg);

        double normSlant = std::min(std::abs(slant), parameters.maxAngleCap) * parameters.angleScalingTarget / parameters.maxAngleCap;
        double normPan = std::min(std::abs(pan), parameters.maxAngleCap) * parameters.angleScalingTarget / parameters.maxAngleCap;

        double slantScore = computeSingleScore(normSlant, parameters.scoreExponent, parameters.scoreAdjustmentMultiplier);
        double panScore = computeSingleScore(normPan, parameters.scoreExponent, parameters.scoreAdjustmentMultiplier);

        slantScores.push_back(slantScore);
        panScores.push_back(panScore);

        entry.status = TiltCheckDebug::BoardEntry::BoardStatus::OK;
        entry.pose = TiltCheckDebug::BoardPose{
            slantScore, panScore,
            pitchDeg, yawDeg, rollDeg,
            normSlant, normPan
        };
    }

    if (slantScores.empty())
        throw std::runtime_error("No valid poses available for tilt check");

    std::sort(slantScores.begin(), slantScores.end(), std::greater<>());
    std::sort(panScores.begin(), panScores.end(), std::greater<>());

    const int numUsed = std::min(static_cast<int>(parameters.minImages), static_cast<int>(slantScores.size()));

    double slantScore = 0.0, panScore = 0.0;
    for (int i = 0; i < numUsed; ++i)
    {
        slantScore += slantScores[i];
        panScore += panScores[i];
    }

    slantScore /= parameters.minImages;
    panScore /= parameters.minImages;

    double quality = std::clamp(((slantScore * parameters.slantWeight) + (panScore * parameters.panWeight)), 0.0, 1.0) * 100.0;

    return TiltCheckCore::Result(
        quality,
        TiltCheckDebug(
            std::move(boardEntries),
            slantScore,
            panScore
        )
    );
}

