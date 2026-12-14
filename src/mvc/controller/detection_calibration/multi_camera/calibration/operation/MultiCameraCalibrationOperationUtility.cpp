#include "MultiCameraCalibrationOperationUtility.hpp"
#include <fstream>
#include <calibration/CameraExtrinsicsRegistry.hpp>
#include <parameter/ParameterUtils.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/MultiCameraCalibrationResult.hpp>
#include <mvc/controller/detection_calibration/monocular/calibration/operation/CalibrationOperationUtility.hpp>


static const CameraExtrinsicsRegistry EXTRINSICS_REGISTRY;

static constexpr double RAD_TO_DEG{ 180.0 / CV_PI };


// Extract roll (X), pitch (Y), yaw (Z) in degrees from R = Rz * Ry * Rx
// Follows the common aerospace/robotics convention.
static std::array<double, 3> rotationMatrixToEulerXYZ(const cv::Matx33d& R)
{
    double sy = std::sqrt(R(0, 0) * R(0, 0) + R(1, 0) * R(1, 0));
    bool singular = sy < 1e-6; // gimbal lock: pitch ~ ±90°

    double roll, pitch, yaw;
    if (!singular)
    {
        roll = std::atan2(R(2, 1), R(2, 2));
        pitch = std::atan2(-R(2, 0), sy);
        yaw = std::atan2(R(1, 0), R(0, 0));
    }
    else
    {
        // Gimbal lock: roll and yaw become coupled, pick roll = 0
        roll = std::atan2(-R(1, 2), R(1, 1));
        pitch = std::atan2(-R(2, 0), sy);
        yaw = 0.0;
    }

    // Normalize -0.0 -> 0.0 for clean display (e.g. identity/reference camera)
    double rollDeg = roll * RAD_TO_DEG + 0.0;
    double pitchDeg = pitch * RAD_TO_DEG + 0.0;
    double yawDeg = yaw * RAD_TO_DEG + 0.0;

    return {
        rollDeg,
        pitchDeg,
        yawDeg
    };
}

////////////////////////////////////////////////////////////////////////////////////////////

MultiCameraCalibrationOperationUtility::~MultiCameraCalibrationOperationUtility() = default;

////////////////////////////////////////////////////////////////////////////////////////////

TaskResult MultiCameraCalibrationOperationUtility::saveCalibration(
    const std::string& path,
    const MultiCameraCalibrationResult& calibRes)
{
    if (path.empty())
        return false;

    try
    {
        nlohmann::ordered_json j;

        const CalibratedRig& calibratedRig = calibRes.rig().object();

        j["reference_camera_id"] = calibRes.cameraIdToString().at(calibratedRig.referenceCamera());
        j["reprojection_error"] = calibratedRig.reprojectionError();


        const std::unordered_map<std::string, CalibratedCamera>& usedCameras = calibRes.usedCameras();
        const std::map<CameraId, CalibratedRig::Camera>& cameras = calibratedRig.cameras();

        auto& camerasJson = j["cameras"];
        camerasJson = nlohmann::json::array();

        for (const auto& [camId, c] : usedCameras)
        {
            CameraId currRigCamId(calibRes.stringToCameraId().at(camId));

            const bool isConnected = cameras.contains(currRigCamId) && cameras.at(currRigCamId).isConnected();

            auto& cameraJson = camerasJson.emplace_back();

            TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> cMParams = CalibrationOperationUtility::cameraMatrixAsParameters(c.cameraMatrix());

            if (!cMParams.isSuccess())
                return { false, cMParams.takeLogs() };

            TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> dMParams = CalibrationOperationUtility::distortionModelAsParameters(c.distortionModel());

            if (!dMParams.isSuccess())
                return { false, dMParams.takeLogs() };

            cameraJson["camera_id"] = camId;
            cameraJson["image_width"] = c.imageSize().width;
            cameraJson["image_height"] = c.imageSize().height;
            if (isConnected) cameraJson["reprojection_error"] = cameras.at(currRigCamId).rmsError();

            
            auto& i = cameraJson["intrinsics"];

            writeParams(i, cMParams.getPayload());
            writeParams(i, dMParams.getPayload());


            if (isConnected)
            {
                TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> rParams = poseAsRotationParameters(cameras.at(currRigCamId).pose());

                if (!rParams.isSuccess())
                    return { false, cMParams.takeLogs() };

                TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> tParams = poseAsTranslationParameters(cameras.at(currRigCamId).pose());

                if (!tParams.isSuccess())
                    return { false, dMParams.takeLogs() };

                auto& e = cameraJson["extrinsics"];

                writeParams(e, rParams.getPayload());
                writeParams(e, tParams.getPayload());
            }
        }


        const std::vector<CameraId> unconnectedCameras = calibratedRig.unconnectedCameras();

        auto& unconnectedCamerasJson = j["unconnected_cameras"];
        unconnectedCamerasJson = nlohmann::json::array();

        for (const auto& camId : unconnectedCameras) unconnectedCamerasJson.push_back(calibRes.cameraIdToString().at(camId));


        std::ofstream file(path);
        if (!file.is_open())
        {
            return {
                false,
                { "Failed to open file: " + path, Log::Level::ERR}
            };
        }

        file << j.dump(4);

        if (file.fail())
        {
            return {
                false,
                { "Failed to write file: " + path, Log::Level::ERR}
            };
        }
    }
    catch (const nlohmann::json::type_error& e)
    {
        return {
            false,
            { "JSON parse error in " + path + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const std::exception& e)
    {
        return {
            false,
            { "Exception in " + path + ": " + e.what(), Log::Level::ERR }
        };
    }

    return true;
}

TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> MultiCameraCalibrationOperationUtility::poseAsRotationParameters(
    const Pose& pose,
    bool euler)
{
    static constexpr std::array<std::string_view, 3> EULER_PARAMS{ "roll", "pitch", "yaw" };
    static constexpr std::array<std::string_view, 3> RODRIGUES_PARAMS{ "rotation_x", "rotation_y", "rotation_z" };

    std::vector<std::shared_ptr<ParameterInfo>> parameters;

    std::array<double, 3> rot;

    // Euler
    if (euler)
    {
        rot = rotationMatrixToEulerXYZ(pose.R);
    }
    // Rodrigues
    else
    {
        const std::array<double, 6> p = pose.toParams();

        rot = std::array<double, 3>{ p[0], p[1], p[2] };
    }

    const std::array<std::string_view, 3>& paramNames = euler ? EULER_PARAMS : RODRIGUES_PARAMS;

    for (size_t i = 0 ; i < paramNames.size() ; ++i)
    {
        std::shared_ptr<Parameter> aParam = ParameterUtils::cloneToParameter(
            EXTRINSICS_REGISTRY.getParameter(paramNames[i].data(), CameraExtrinsicsRegistry::CATEGORY_ROTATION),
            AccessMode::READWRITE
        );

        aParam->setValue<double>(rot[i]);

        parameters.push_back(ParameterUtils::clone(aParam, AccessMode::READONLY)->getParameterView());
    }

    return parameters;
}

TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> MultiCameraCalibrationOperationUtility::poseAsTranslationParameters(const Pose& pose)
{
    std::vector<std::shared_ptr<ParameterInfo>> parameters;

    // Translation X
    {
        std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
            EXTRINSICS_REGISTRY.getParameter("translation_x", CameraExtrinsicsRegistry::CATEGORY_TRANSLATION),
            AccessMode::READWRITE
        );

        tmp_aParam->setValue<double>(pose.t[0]);

        std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

        parameters.push_back(aParam->getParameterView());
    }

    // Translation Y
    {
        std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
            EXTRINSICS_REGISTRY.getParameter("translation_y", CameraExtrinsicsRegistry::CATEGORY_TRANSLATION),
            AccessMode::READWRITE
        );

        tmp_aParam->setValue<double>(pose.t[1]);

        std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

        parameters.push_back(aParam->getParameterView());
    }

    // Translation Z
    {
        std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
            EXTRINSICS_REGISTRY.getParameter("translation_z", CameraExtrinsicsRegistry::CATEGORY_TRANSLATION),
            AccessMode::READWRITE
        );

        tmp_aParam->setValue<double>(pose.t[2]);

        std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

        parameters.push_back(aParam->getParameterView());
    }

    return parameters;
}

double MultiCameraCalibrationOperationUtility::computeBaseline(const Pose& pose)
{
    double tx = pose.t[0];
    double ty = pose.t[1];
    double tz = pose.t[2];

    return std::sqrt(tx * tx + ty * ty + tz * tz);
}
