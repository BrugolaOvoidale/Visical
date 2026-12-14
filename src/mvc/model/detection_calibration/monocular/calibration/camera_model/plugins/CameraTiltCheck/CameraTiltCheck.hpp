#pragma once
#include <mvc/model/detection_calibration/common/plugins/TiltCheck/TiltCheckCore.hpp>
#include "../CameraModelPlugin.hpp"


/**
 * @brief Evaluates the geometric diversity of a board sequence based on camera pose.
 *
 * See TiltCheckCore for more details.
 */
class CameraTiltCheck : public Plugin<CalibratedCamera, TiltCheckDebug>,
                        public TiltCheckCore::Parameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    static constexpr std::string_view ID{ "camera_tilt" };
    static constexpr std::string_view NAME{ "Tilt Check (Camera)" };
    static constexpr std::string_view DESCRIPTION{ TiltCheckCore::DESCRIPTION };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~CameraTiltCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<CameraTiltCheck> create(double threshold = DEFAULT_THRESHOLD);


private:
    // Private constructor to ensure instantiation via factory methods.
    CameraTiltCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const CalibratedCamera& calibratedCamera,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;
};
