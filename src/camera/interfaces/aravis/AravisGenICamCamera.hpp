#ifdef WITH_GENICAM
#pragma once
#include <arv.h>
#include <camera/ICamera.hpp>


/**
 * @brief Concrete implementation of ICamera for GenICam-compliant cameras using the Aravis library.
 */
class AravisGenICamCamera : public ICamera
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~AravisGenICamCamera() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    static std::shared_ptr<AravisGenICamCamera> create(
        const std::string& serialNmb,
        const std::string& interfaceId
    );

private:
    AravisGenICamCamera() = default;

    AravisGenICamCamera(
        const std::string& serialNmb,
        const std::string& interfaceId
    );

    TaskResult checkCamera() override;

    TaskResult checkConnectionHealth() override;

    TaskResult connectCamera() override;

    TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> loadCameraParams() override;

    TaskResult disconnectCamera() override;

    TaskResultP<AcquisitionMode> acquisitionMode() const override;

    TaskResult setAcquisitionMode(AcquisitionMode acqMode) override;

    TaskResult startFrameCapture() override;

    TaskResult stopFrameCapture() override;

    TaskResult flushBuffers();

    TaskResultP<std::shared_ptr<const CvImage>> acquireFrame(int timeout) override;

    void releaseHandles();

    TaskResult setStringParameter(
        const std::string& key,
        const std::string& categoryId,
        const std::string& value
    ) override;

    TaskResult setIntParameter(
        const std::string& key,
        const std::string& categoryId,
        int value
    ) override;

    TaskResult setDoubleParameter(
        const std::string& key,
        const std::string& categoryId,
        double value
    ) override;

    TaskResult setBoolParameter(
        const std::string& key,
        const std::string& categoryId,
        bool value
    ) override;

    TaskResult executeCommandSDK(
        const std::string& key,
        const std::string& categoryId
    ) override;

private:
    // High-level Aravis camera control.
    ArvCamera* arv_cameraHandle_{ nullptr };

    // Low-level device communication handle.
    ArvDevice* arv_deviceHandle_{ nullptr };

    // Handles buffer queues and image data.
    ArvStream* arv_streamHandle_{ nullptr };

    // Internal flag tracking if the stream is active.
    bool acquiring_{ false };
};

#endif