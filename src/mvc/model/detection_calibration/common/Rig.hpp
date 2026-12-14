#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <calibration/CameraIntrinsics.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/EvaluatedCalibratedCamera.hpp>


/**
 * @brief Represents a camera rig configuration and its calibration state.
 *
 * Holds camera intrinsics, an optional reference camera identifier,
 * calibrated camera models, and whether the rig is monocular or multi-camera.
 */
class Rig
{
public:
    //-----------------------------------------------------------------------------
    // Enums and constants
    //-----------------------------------------------------------------------------

    /** @brief Identifies whether the rig consists of one or multiple cameras. */
    enum class Type {
        MONOCULAR,
        MULTI
    };

    // Tag used to identify dummy or placeholder entries.
    static inline const std::string DUMMY_TAG{ "dummy" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a rig from a reference camera ID, camera intrinsics,
     * and optional calibrated camera data.
     * @param refCamId Identifier of the reference camera.
     * @param camerasIntrinsics Map of camera intrinsics keyed by camera ID.
     * @param calibratedCameras Optional map of calibrated cameras keyed by camera ID.
     * @throws std::invalid_argument if inputs are invalid (such as missing reference
     * camera or mismatched camera entries).
     */
    Rig(
        std::string refCamId,
        std::unordered_map<std::string, CameraIntrinsics> camerasIntrinsics,
        std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras = {}
    );

    ~Rig() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Creates a monocular rig for a single camera.
     * @param cameraId Identifier of the camera.
     * @param cameraIntrinsics Intrinsics for the camera.
     * @param calibratedCamera Optional calibrated camera model.
     * @return A Rig configured with Type::MONOCULAR.
     */
    static Rig monocular(
        std::string cameraId,
        CameraIntrinsics cameraIntrinsics,
        std::optional<EvaluatedCalibratedCamera> calibratedCamera = std::nullopt
    );

    /**
     * @brief Creates a multi-camera rig with a designated reference camera.
     * @param refCamId Identifier of the reference camera.
     * @param camerasIntrinsics Map of camera intrinsics keyed by camera ID.
     * @param calibratedCameras Optional map of calibrated cameras keyed by camera ID.
     * @return A Rig configured with Type::MULTI.
     */
    static Rig multi(
        std::string refCamId,
        std::unordered_map<std::string, CameraIntrinsics> camerasIntrinsics,
        std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras = {}
    );


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the reference camera identifier. */
    const std::string& referenceCameraId() const;

    /** @brief Returns the list of camera identifiers in the rig. */
    std::vector<std::string> camerasIds() const;

    /** @brief Returns the map of camera intrinsics keyed by camera ID. */
    const std::unordered_map<std::string, CameraIntrinsics>& camerasIntrinsics() const;

    /** @brief Returns the map of calibrated cameras keyed by camera ID. */
    const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras() const;

    /** @brief Returns the rig type (monocular or multi-camera). */
    Type type() const;

private:
    std::string refCamId_;

    std::unordered_map<std::string, CameraIntrinsics> camerasIntrinsics_;

    std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras_;

    Type type_;
};