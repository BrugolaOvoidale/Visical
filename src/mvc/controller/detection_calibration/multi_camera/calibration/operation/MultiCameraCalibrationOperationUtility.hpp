#pragma once
#include <queue>
#include <mutex>
#include <mvc/controller/BaseUtility.hpp>
#include <task_result/TaskResult.hpp>
#include <gui_elements/opengl_canvas/OpenGLCanvas.hpp>
#include <calibration/calibrator/CalibratedRig.hpp>


// Forward declarations
class MultiCameraCalibrationResult;


/**
 * @brief Handles side-functions of the Multi-camera Calibration module.
 */
class MultiCameraCalibrationOperationUtility : public BaseUtility
{
public:
   //-----------------------------------------------------------------------------
   // Constructor/Destructor
   //-----------------------------------------------------------------------------

   MultiCameraCalibrationOperationUtility() = default;

   ~MultiCameraCalibrationOperationUtility();


   //-----------------------------------------------------------------------------
   // Class operators
   //-----------------------------------------------------------------------------

   /**
    * @brief Serializes and saves a multi-camera calibration result to the disk.
    *
    * @param path The filesystem path (including filename and extension) where the result will be stored.
    * @param calibRes The calibration data structure to be saved.
    * @return TaskResult A status object indicating success or details of any failure encountered during saving.
    */
   static TaskResult saveCalibration(
       const std::string& path,
       const MultiCameraCalibrationResult& calibRes
   );

   /**
    * @brief Serializes the rotation matrix of a camera pose into a vector of parameters.
    *
    * @param pose The pose from where the parameters will be created.
    * @param euler If true, parameters are returned in Euler format, otherwise in Rodrigues.
    * @return TaskResult A status object indicating success or details of any failure encountered during saving.
    */
   static TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> poseAsRotationParameters(
       const Pose& pose,
       bool euler = false
   );

   /**
    * @brief Serializes the translation vector of a camera pose into a vector of parameters.
    *
    * @param pose The pose object from where the parameters will be created.
    * @return TaskResult A status object indicating success or details of any failure encountered during saving.
    */
   static TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> poseAsTranslationParameters(const Pose& pose);

   /**
    * @brief Compute the baseline froma camera pose.
    *
    * @param pose The pose object from where the baseline will be created.
    * @return The computed baseline.
    */
   static double computeBaseline(const Pose& pose);
};
