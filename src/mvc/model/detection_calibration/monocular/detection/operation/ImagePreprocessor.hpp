#pragma once
#include <functional>
#include <cv/CvImage.hpp>
#include <message_logger/MessageLogSink.hpp>
#include <parameter/ParameterOwner.hpp>
#include "DetectionCommon.hpp"


/**
 * @brief Rotation/mirroring applied to every frame before detection.
 *
 * Settings are fetched through a provider on *each* call, so changing a
 * parameter while a live session is running takes effect on the next frame.
 */
class ImagePreprocessor : public MessageLogSink
{
public:
    //-----------------------------------------------------------------------------
    // Structs and aliases
    //-----------------------------------------------------------------------------

    struct Settings
    {
        int rotationDeg = 0;
        bool mirrorX = false;
        bool mirrorY = false;

        bool isIdentity() const { return rotationDeg == 0 && !mirrorX && !mirrorY; }
    };

    using SettingsProvider = std::function<Settings()>;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ImagePreprocessor(
        SettingsProvider provider,
        const std::shared_ptr<Logger>& logger
    );

    ~ImagePreprocessor();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Reads the settings out of the model's parameter store. */
    static Settings readSettings(const ParameterOwner& parameters);

    /** @brief True if changing this parameter invalidates already computed detections. */
    static bool affectsOutput(const std::string& paramId);

    CvImage apply(const CvImage& input) const;

private:
    SettingsProvider provider_;
};
