#include "CalibrationOperationUtility.hpp"
#include <fstream>
#include <UtilityFunctions.hpp>
#include <parameter/ParameterUtils.hpp>
#include <calibration/CameraIntrinsicsRegistry.hpp>
#include <calibration/DistortionModelRegistry.hpp>
#include <evaluator/PluginResult.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/plugins/CameraFOVCoverageCheck/CameraFOVCoverageCheck.hpp>


static std::shared_ptr<ParameterInfo> findParameter(
    const std::vector<std::shared_ptr<ParameterInfo>>& parameters,
    const std::string& name,
    const std::string& category)
{
    for (const auto& p : parameters)
    {
        if (p->name() == name && p->category() == category)
        {
            return p;
        }
    }

    throw std::logic_error("Missing parameter: " + name + ", " + category);
}

static const ParameterOwner::DTO& findParameter(
    const std::vector<ParameterOwner::DTO>& parameters,
    const std::string& name,
    const std::string& category)
{
    for (const auto& p : parameters)
    {
        if (p.paramId == name && p.categoryId == category)
        {
            return p;
        }
    }

    throw std::logic_error("Missing parameter: " + name + ", " + category);
}

///////////////////////////////////////////////////////////////////////////////////////////////////

TaskResultP<CalibratedCamera> CalibrationOperationUtility::loadCalibration(const std::string& path)
{
    std::optional<CalibratedCamera> camera;

    try
    {
        std::ifstream file(path);
        if (!file.is_open())
        {
            return {
                std::nullopt,
                { "Failed to open file: " + path, Log::Level::ERR}
            };
        }

        nlohmann::json j;
        file >> j;

        const auto& i = j["intrinsics"];

        std::vector<ParameterOwner::DTO> params;
        flattenJson(i, "", params);

        TaskResultP<cv::Matx33d> camMatrix = parametersAsCameraMatrix(params);

        if (!camMatrix.isSuccess())
            return { std::nullopt, camMatrix.takeLogs() };


        TaskResultP<DistortionModel> distModel = parametersAsDistortionModel(params);

        if (!distModel.isSuccess())
            return { std::nullopt, distModel.takeLogs() };


        camera = CalibratedCamera(
            camMatrix.takePayload(),
            distModel.takePayload(),
            cv::Size(j.at("image_width"), j.at("image_height")),
            j.at("reprojection_error")
        );
    }
    catch (const nlohmann::json::parse_error& e)
    {
        return {
            std::nullopt,
            { "JSON parse error in " + path + ": " + e.what(), Log::Level::ERR}
        };
    }
    catch (const std::exception& e)
    {
        return {
            std::nullopt,
            { "Exception in " + path + ": " + e.what(), Log::Level::ERR }
        };
    }

    return camera;
}

TaskResult CalibrationOperationUtility::saveCalibration(
    const std::string& path,
    const CalibratedCamera& camera)
{
    if (path.empty())
        return false;

    try
    {
        TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> cMParams = cameraMatrixAsParameters(camera.cameraMatrix());

        if (!cMParams.isSuccess())
            return { false, cMParams.takeLogs() };

        TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> dMParams = distortionModelAsParameters(camera.distortionModel());

        if (!dMParams.isSuccess())
            return { false, dMParams.takeLogs() };

        
        nlohmann::ordered_json j;

        j["image_width"] = camera.imageSize().width;
        j["image_height"] = camera.imageSize().height;
        j["reprojection_error"] = camera.reprojectionError();

        auto& i = j["intrinsics"];

        // Serialize params and params.
        // writeParams will walk each param's category path and nest values automatically.
        writeParams(i, cMParams.getPayload());
        writeParams(i, dMParams.getPayload());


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

TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> CalibrationOperationUtility::cameraMatrixAsParameters(const cv::Matx33d& cameraMatrix)
{
    static const CameraIntrinsicsRegistry REGISTRY;

    std::vector<std::shared_ptr<ParameterInfo>> params;

    // Calibrated horizontal focal length
    {
        std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
            REGISTRY.getParameter("fx", CameraIntrinsicsRegistry::CATEGORY),
            AccessMode::READWRITE
        );

        double fx = cameraMatrix(0, 0);
        tmp_aParam->setValue<double>(fx);

        std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

        params.push_back(aParam->getParameterView());
    }

    // Calibrated vertical focal length
    {
        std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
            REGISTRY.getParameter("fy", CameraIntrinsicsRegistry::CATEGORY),
            AccessMode::READWRITE
        );

        double fy = cameraMatrix(1, 1);
        tmp_aParam->setValue<double>(fy);

        std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

        params.push_back(aParam->getParameterView());
    }

    // Calibrated principal point X
    {
        std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
            REGISTRY.getParameter("cx", CameraIntrinsicsRegistry::CATEGORY),
            AccessMode::READWRITE
        );

        double cx = cameraMatrix(0, 2);
        tmp_aParam->setValue<double>(cx);

        std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

        params.push_back(aParam->getParameterView());
    }

    // Calibrated principal point Y
    {
        std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
            REGISTRY.getParameter("cy", CameraIntrinsicsRegistry::CATEGORY),
            AccessMode::READWRITE
        );

        double cy = cameraMatrix(1, 2);
        tmp_aParam->setValue<double>(cy);

        std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

        params.push_back(aParam->getParameterView());
    }

    return params;
}

TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> CalibrationOperationUtility::distortionModelAsParameters(const DistortionModel& distortionModel)
{
    static const DistortionModelRegistry REGISTRY;

    std::vector<std::shared_ptr<ParameterInfo>> params;

    // Distortion type
    {
        std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
            REGISTRY.getParameter("distortion_type", DistortionModelRegistry::CATEGORY),
            AccessMode::READWRITE
        );

        tmp_aParam->setValue<std::string>(
            UtilityFunctions::stringFromEnum(distortionModel.type()).value()
        );

        std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

        params.push_back(aParam->getParameterView());
    }

    // Calibrated distortion coefficients
    {
        auto createCoeff = [](
            std::vector<std::shared_ptr<ParameterInfo>>& params,
            const std::string& name,
            const std::string& category,
            double value)
            {
                std::shared_ptr<Parameter> tmp_aParam = ParameterUtils::cloneToParameter(
                    REGISTRY.getParameter(name, category),
                    AccessMode::READWRITE
                );

                tmp_aParam->setValue<double>(value);

                std::shared_ptr<Parameter> aParam = ParameterUtils::clone(tmp_aParam, AccessMode::READONLY);

                params.push_back(aParam->getParameterView());
            };


        const std::vector<double>& distCoeffs = distortionModel.coeffs();
        const DistortionModel::Type distortionType = distortionModel.type();

        // Always present
        // Radial distortion
        createCoeff(
            params,
            "k1",
            DistortionModelRegistry::CATEGORY_STANDARD,
            distCoeffs.at(0)
        );
        createCoeff(
            params,
            "k2",
            DistortionModelRegistry::CATEGORY_STANDARD,
            distCoeffs.at(1)
        );
        createCoeff(
            params,
            "p1",
            DistortionModelRegistry::CATEGORY_STANDARD,
            distCoeffs.at(2)
        );
        createCoeff(
            params,
            "p2",
            DistortionModelRegistry::CATEGORY_STANDARD,
            distCoeffs.at(3)
        );
        createCoeff(
            params,
            "k3",
            DistortionModelRegistry::CATEGORY_STANDARD,
            distCoeffs.at(4)
        );

        // Tangential distortion
        if (distortionType >= DistortionModel::Type::RATIONAL)
        {
            createCoeff(
                params,
                "k4",
                DistortionModelRegistry::CATEGORY_RATIONAL,
                distCoeffs.at(5)
            );
            createCoeff(
                params,
                "k5",
                DistortionModelRegistry::CATEGORY_RATIONAL,
                distCoeffs.at(6)
            );
            createCoeff(
                params,
                "k6",
                DistortionModelRegistry::CATEGORY_RATIONAL,
                distCoeffs.at(7)
            );
        }

        // Thin prism distortion
        if (distortionType >= DistortionModel::Type::THIN_PRISM)
        {
            createCoeff(
                params,
                "s1",
                DistortionModelRegistry::CATEGORY_THIN_PRISM,
                distCoeffs.at(8)
            );
            createCoeff(
                params,
                "s2",
                DistortionModelRegistry::CATEGORY_THIN_PRISM,
                distCoeffs.at(9)
            );
            createCoeff(
                params,
                "s3",
                DistortionModelRegistry::CATEGORY_THIN_PRISM,
                distCoeffs.at(10)
            );
            createCoeff(
                params,
                "s4",
                DistortionModelRegistry::CATEGORY_THIN_PRISM,
                distCoeffs.at(11)
            );
        }

        // Tilt distortion
        if (distortionType >= DistortionModel::Type::TILTED)
        {
            createCoeff(
                params,
                "tx",
                DistortionModelRegistry::CATEGORY_TILTED,
                distCoeffs.at(12)
            );
            createCoeff(
                params,
                "ty",
                DistortionModelRegistry::CATEGORY_TILTED,
                distCoeffs.at(13)
            );
        }
    }

    return params;
}

TaskResultP<cv::Matx33d> CalibrationOperationUtility::parametersAsCameraMatrix(const std::vector<std::shared_ptr<ParameterInfo>>& parameters)
{
    std::optional<cv::Matx33d> cameraMatrix;

    try
    {
        const double fx = findParameter(parameters, "fx", CameraIntrinsicsRegistry::CATEGORY)->getValue<double>();
        const double fy = findParameter(parameters, "fy", CameraIntrinsicsRegistry::CATEGORY)->getValue<double>();
        const double cx = findParameter(parameters, "cx", CameraIntrinsicsRegistry::CATEGORY)->getValue<double>();
        const double cy = findParameter(parameters, "cy", CameraIntrinsicsRegistry::CATEGORY)->getValue<double>();

        cameraMatrix = cv::Matx33d(
            fx, 0, cx,
            0, fy, cy,
            0, 0, 1
        );

    }
    catch (const std::exception& ex)
    {
        return {
            std::nullopt,
            { ex.what(), Log::Level::ERR}
        };
    }

    return cameraMatrix;
}

TaskResultP<DistortionModel> CalibrationOperationUtility::parametersAsDistortionModel(const std::vector<std::shared_ptr<ParameterInfo>>& parameters)
{
    std::optional<DistortionModel> distortionModel;

    try
    {
        // Distortion type
        const DistortionModel::Type distortionType = UtilityFunctions::enumFromInt<DistortionModel::Type>(
            findParameter(parameters, "distortion_type", DistortionModelRegistry::CATEGORY)->getValue<int>()
        ).value();

        switch (distortionType)
        {
            case DistortionModel::Type::STANDARD:
                distortionModel = DistortionModel::standard(
                    findParameter(parameters, "k1", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k2", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "p1", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "p2", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k3", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>()
                );

                break;

            case DistortionModel::Type::RATIONAL:
                distortionModel = DistortionModel::rational(
                    findParameter(parameters, "k1", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k2", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "p1", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "p2", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k3", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k4", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>(),
                    findParameter(parameters, "k5", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>(),
                    findParameter(parameters, "k6", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>()
                );

                break;

            case DistortionModel::Type::THIN_PRISM:
                distortionModel = DistortionModel::thinPrism(
                    findParameter(parameters, "k1", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k2", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "p1", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "p2", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k3", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k4", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>(),
                    findParameter(parameters, "k5", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>(),
                    findParameter(parameters, "k6", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>(),
                    findParameter(parameters, "s1", DistortionModelRegistry::CATEGORY_THIN_PRISM)->getValue<double>(),
                    findParameter(parameters, "s2", DistortionModelRegistry::CATEGORY_THIN_PRISM)->getValue<double>(),
                    findParameter(parameters, "s3", DistortionModelRegistry::CATEGORY_THIN_PRISM)->getValue<double>(),
                    findParameter(parameters, "s4", DistortionModelRegistry::CATEGORY_THIN_PRISM)->getValue<double>()
                );

                break;

            case DistortionModel::Type::TILTED:
                distortionModel = DistortionModel::tilted(
                    findParameter(parameters, "k1", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k2", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "p1", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "p2", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k3", DistortionModelRegistry::CATEGORY_STANDARD)->getValue<double>(),
                    findParameter(parameters, "k4", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>(),
                    findParameter(parameters, "k5", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>(),
                    findParameter(parameters, "k6", DistortionModelRegistry::CATEGORY_RATIONAL)->getValue<double>(),
                    findParameter(parameters, "s1", DistortionModelRegistry::CATEGORY_THIN_PRISM)->getValue<double>(),
                    findParameter(parameters, "s2", DistortionModelRegistry::CATEGORY_THIN_PRISM)->getValue<double>(),
                    findParameter(parameters, "s3", DistortionModelRegistry::CATEGORY_THIN_PRISM)->getValue<double>(),
                    findParameter(parameters, "s4", DistortionModelRegistry::CATEGORY_THIN_PRISM)->getValue<double>(),
                    findParameter(parameters, "tx", DistortionModelRegistry::CATEGORY_TILTED)->getValue<double>(),
                    findParameter(parameters, "ty", DistortionModelRegistry::CATEGORY_TILTED)->getValue<double>()
                );

                break;
        }
    }
    catch (const std::exception& ex)
    {
        return {
            std::nullopt,
            { ex.what(), Log::Level::ERR}
        };
    }

    return distortionModel;
}

TaskResultP<cv::Matx33d> CalibrationOperationUtility::parametersAsCameraMatrix(const std::vector<ParameterOwner::DTO>& parameters)
{
    std::optional<cv::Matx33d> cameraMatrix;

    try
    {
        const double fx = std::get<double>(findParameter(parameters, "fx", CameraIntrinsicsRegistry::CATEGORY).value);
        const double fy = std::get<double>(findParameter(parameters, "fy", CameraIntrinsicsRegistry::CATEGORY).value);
        const double cx = std::get<double>(findParameter(parameters, "cx", CameraIntrinsicsRegistry::CATEGORY).value);
        const double cy = std::get<double>(findParameter(parameters, "cy", CameraIntrinsicsRegistry::CATEGORY).value);

        cameraMatrix = cv::Matx33d(
            fx, 0, cx,
            0, fy, cy,
            0, 0, 1
        );
    }
    catch (const std::exception& ex)
    {
        return {
            std::nullopt,
            { ex.what(), Log::Level::ERR}
        };
    }

    return cameraMatrix;
}

TaskResultP<DistortionModel> CalibrationOperationUtility::parametersAsDistortionModel(const std::vector<ParameterOwner::DTO>& parameters)
{
    std::optional<DistortionModel> distortionModel;

    try
    {
        // Distortion type
        const DistortionModel::Type distortionType = UtilityFunctions::enumFromString<DistortionModel::Type>(
            std::get<std::string>(findParameter(parameters, "distortion_type", DistortionModelRegistry::CATEGORY).value)
        ).value();

        switch (distortionType)
        {
            case DistortionModel::Type::STANDARD:
                distortionModel = DistortionModel::standard(
                    std::get<double>(findParameter(parameters, "k1", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k2", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "p1", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "p2", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k3", DistortionModelRegistry::CATEGORY_STANDARD).value)
                );

                break;

            case DistortionModel::Type::RATIONAL:
                distortionModel = DistortionModel::rational(
                    std::get<double>(findParameter(parameters, "k1", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k2", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "p1", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "p2", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k3", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k4", DistortionModelRegistry::CATEGORY_RATIONAL).value),
                    std::get<double>(findParameter(parameters, "k5", DistortionModelRegistry::CATEGORY_RATIONAL).value),
                    std::get<double>(findParameter(parameters, "k6", DistortionModelRegistry::CATEGORY_RATIONAL).value)
                );

                break;

            case DistortionModel::Type::THIN_PRISM:
                distortionModel = DistortionModel::thinPrism(
                    std::get<double>(findParameter(parameters, "k1", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k2", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "p1", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "p2", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k3", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k4", DistortionModelRegistry::CATEGORY_RATIONAL).value),
                    std::get<double>(findParameter(parameters, "k5", DistortionModelRegistry::CATEGORY_RATIONAL).value),
                    std::get<double>(findParameter(parameters, "k6", DistortionModelRegistry::CATEGORY_RATIONAL).value),
                    std::get<double>(findParameter(parameters, "s1", DistortionModelRegistry::CATEGORY_THIN_PRISM).value),
                    std::get<double>(findParameter(parameters, "s2", DistortionModelRegistry::CATEGORY_THIN_PRISM).value),
                    std::get<double>(findParameter(parameters, "s3", DistortionModelRegistry::CATEGORY_THIN_PRISM).value),
                    std::get<double>(findParameter(parameters, "s4", DistortionModelRegistry::CATEGORY_THIN_PRISM).value)
                );

                break;

            case DistortionModel::Type::TILTED:
                distortionModel = DistortionModel::tilted(
                    std::get<double>(findParameter(parameters, "k1", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k2", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "p1", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "p2", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k3", DistortionModelRegistry::CATEGORY_STANDARD).value),
                    std::get<double>(findParameter(parameters, "k4", DistortionModelRegistry::CATEGORY_RATIONAL).value),
                    std::get<double>(findParameter(parameters, "k5", DistortionModelRegistry::CATEGORY_RATIONAL).value),
                    std::get<double>(findParameter(parameters, "k6", DistortionModelRegistry::CATEGORY_RATIONAL).value),
                    std::get<double>(findParameter(parameters, "s1", DistortionModelRegistry::CATEGORY_THIN_PRISM).value),
                    std::get<double>(findParameter(parameters, "s2", DistortionModelRegistry::CATEGORY_THIN_PRISM).value),
                    std::get<double>(findParameter(parameters, "s3", DistortionModelRegistry::CATEGORY_THIN_PRISM).value),
                    std::get<double>(findParameter(parameters, "s4", DistortionModelRegistry::CATEGORY_THIN_PRISM).value),
                    std::get<double>(findParameter(parameters, "tx", DistortionModelRegistry::CATEGORY_TILTED).value),
                    std::get<double>(findParameter(parameters, "ty", DistortionModelRegistry::CATEGORY_TILTED).value)
                );

                break;
        }
    }
    catch (const std::exception& ex)
    {
        return {
            std::nullopt,
            { ex.what(), Log::Level::ERR}
        };
    }

    return distortionModel;
}
