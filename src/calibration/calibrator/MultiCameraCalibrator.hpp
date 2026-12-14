#pragma once
#include <map>
#include <set>
#include <frame_set/FrameSet.hpp>
#include "CalibratedCamera.hpp"
#include "CalibratedRig.hpp"
#include "MultiCameraCalibrationParameters.hpp"
#include "CameraId.hpp"


// Forward declarations
class Board;


/**
 * @brief Orchestrates multi-camera rig calibration using calibrated cameras.
 *
 * Computes relative extrinsics across N cameras from board detections that
 * need not all overlap directly, by chaining pairwise relative poses through a
 * spanning tree and refining poses jointly with bundle adjustment over
 * reprojection error.
 */
class MultiCameraCalibrator
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs the calibrator with camera rig and calibration settings.
     * @param rig Map of calibrated cameras keyed by camera ID.
     * @param calibParams Multi-camera calibration parameters.
     */
    MultiCameraCalibrator(
        std::map<CameraId, CalibratedCamera> rig,
        MultiCameraCalibrationParameters calibParams = MultiCameraCalibrationParameters()
    );

    ~MultiCameraCalibrator() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Validates that the provided board detections are suitable for calibration.
     * @param boards Input boards keyed by camera ID and frame-set ID.
     */
    static void validateCalibrationInput(const std::map<CameraId, std::map<FrameSetId, Board>>& boards);

    /**
     * @brief Verifies that the camera rig and calibration parameters are valid together.
     * @param rig Map of calibrated cameras keyed by camera ID.
     * @param calibParams Multi-camera calibration parameters.
     */
    static void validateParameters(
        const std::map<CameraId, CalibratedCamera>& rig,
        const MultiCameraCalibrationParameters& calibParams
    );

    /**
     * @brief Updates the camera rig configuration.
     * @param rig Map of calibrated cameras keyed by camera ID.
     */
    void setRig(std::map<CameraId, CalibratedCamera> rig);

    /**
     * @brief Updates the calibration parameters.
     * @param calibParams Multi-camera calibration parameters.
     */
    void setCalibrationParameters(MultiCameraCalibrationParameters calibParams);

    /**
     * @brief Calibrates the rig using previously detected boards.
     * @param boards Input boards keyed by camera ID and frame-set ID.
     * @return CalibratedRig object containing calibration results.
     * @throws std::exception on invalid input, invalid parameters, or solver/OpenCV errors.
     */
    CalibratedRig calibrate(const std::map<CameraId, std::map<FrameSetId, Board>>& boards) const;

private:
    // Pairwise relative pose observation between two cameras.
    struct PairEdge {
        CameraId camA = CameraId(-1), camB = CameraId(-1);   // camA < camB
        Pose T_B_from_A;
        int numSamples = 0;
    };

    // Outputs from joint pose and reprojection error optimization.
    struct BundleResult {
        std::map<CameraId, Pose> cameraPoses;
        std::map<FrameSetId, Pose> boardPoses;
        double rmsReprojectionErrorPx;
        std::map<FrameSetId, double> perSetRmsErrorPx;
        std::map<CameraId, double> perCameraRmsErrorPx;
    };

    // Returns all camera IDs present in the configured rig.
    std::vector<CameraId> allCameraIds() const;

    // Solves per-camera, per-frame board poses and records dropped frame IDs.
    std::map<CameraId, std::map<FrameSetId, Pose>> solvePerViewPnP(
        const std::map<CameraId, std::map<FrameSetId, Board>>& boards,
        std::set<FrameSetId>& droppedFrames
    ) const;

    // Estimates relative pose edges between camera pairs from shared frame poses.
    std::vector<PairEdge> estimatePairwiseEdges(const std::map<CameraId, std::map<FrameSetId, Pose>>& perViewPoses) const;

    // Builds initial camera poses along a spanning tree and collects unconnected cameras.
    bool buildSpanningTreeInit(const std::vector<PairEdge>& edges,
        std::map<CameraId, Pose>& cameraPosesInit,
        std::vector<CameraId>& unconnected
    ) const;

    // Initializes board poses across frames and marks frames that cannot be initialized.
    void initBoardPoses(
        const std::map<CameraId, Pose>& cameraPosesInit,
        const std::map<CameraId, std::map<FrameSetId, Pose>>& perViewPoses,
        std::map<FrameSetId, Pose>& boardPosesInit,
        std::set<FrameSetId>& droppedFrames
    ) const;

    // Jointly refines camera and board poses to minimize reprojection error.
    BundleResult runBundleAdjustment(
        std::map<CameraId, Pose> cameraPosesInit,
        std::map<FrameSetId, Pose> boardPosesInit,
        const std::map<CameraId, std::map<FrameSetId, Board>>& boards
    ) const;

    // Assembles the final CalibratedRig from optimization and diagnostic results.
    CalibratedRig makeCalibratedRig(
        const std::map<CameraId, std::map<FrameSetId, Board>>& boards,
        BundleResult bundleResult,
        const std::set<FrameSetId>& droppedFrames,
        const std::vector<CameraId>& unconnectedCameras
    ) const;

private:
    // Calibrated camera parameters keyed by camera ID.
    std::map<CameraId, CalibratedCamera> rig_;

    // Calibration configuration parameters.
    MultiCameraCalibrationParameters calibParams_;
};