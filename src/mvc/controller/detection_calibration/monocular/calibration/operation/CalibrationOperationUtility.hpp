#pragma once
#include <wx/image.h>
#include <mvc/controller/BaseUtility.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/EvaluatedCalibratedCamera.hpp>
#include <calibration/calibrator/CalibratedCamera.hpp>
#include <task_result/TaskResult.hpp>


// Forward declarations
class CalibrationResult;


/**
 * @brief Handles side-functions of the Calibration module.
 */
class CalibrationOperationUtility : public BaseUtility
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationOperationUtility() = default;

    ~CalibrationOperationUtility() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Deserializes a disk file into a calibrated camera.
     *
     * @param path The filesystem path (including filename and extension) where the result will be loaded.
     * @return TaskResult A status object indicating success or details of any failure encountered during laoding.
     */
    static TaskResultP<CalibratedCamera> loadCalibration(const std::string& path);

    /**
     * @brief Serializes and saves a calibration result to the disk.
     *
     * @param path The filesystem path (including filename and extension) where the result will be stored.
     * @param calibRes The calibration data structure to be saved.
     * @return TaskResult A status object indicating success or details of any failure encountered during saving.
     */
    static TaskResult saveCalibration(
        const std::string& path,
        const CalibratedCamera& calibRes
    );

    /**
     * @brief Serializes the camera matrix of a camera into a vector of parameters.
     *
     * @param cameraMatrix The matrix from where the parameters will be created.
     * @return TaskResult A status object indicating success or details of any failure encountered during task.
     */
    static TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> cameraMatrixAsParameters(const cv::Matx33d& cameraMatrix);

    /**
     * @brief Serializes the distortion model of a camera into a vector of parameters.
     *
     * @param camera The camera object from where the parameters will be created.
     * @return TaskResult A status object indicating success or details of any failure encountered during task.
     */
    static TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> distortionModelAsParameters(const DistortionModel& distortionModel);

    /**
     * @brief Deserializes a vector of parameters into a camera matrix.
     *
     * @param parameters The vector from where the matrix will be created.
     * @return TaskResult A status object indicating success or details of any failure encountered during task.
     */
    static TaskResultP<cv::Matx33d> parametersAsCameraMatrix(const std::vector<std::shared_ptr<ParameterInfo>>& parameters);

    /**
     * @brief Deserializes a vector of parameters into a distortion model.
     *
     * @param parameters The vector from where the distortion model will be created.
     * @return TaskResult A status object indicating success or details of any failure encountered during task.
     */
    static TaskResultP<DistortionModel> parametersAsDistortionModel(const std::vector<std::shared_ptr<ParameterInfo>>& parameters);

    /**
     * @brief Deserializes a vector of parameters into a camera matrix.
     *
     * @param parameters The vector from where the matrix will be created.
     * @return TaskResult A status object indicating success or details of any failure encountered during task.
     */
    static TaskResultP<cv::Matx33d> parametersAsCameraMatrix(const std::vector<ParameterOwner::DTO>& parameters);

    /**
     * @brief Deserializes a vector of parameters into a distortion model.
     *
     * @param parameters The vector from where the distortion model will be created.
     * @return TaskResult A status object indicating success or details of any failure encountered during task.
     */
    static TaskResultP<DistortionModel> parametersAsDistortionModel(const std::vector<ParameterOwner::DTO>& parameters);
};
