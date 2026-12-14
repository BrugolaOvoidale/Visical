#pragma once
#include <mvc/model/detection_calibration/common/plugins/TiltCheck/TiltCheckCore.hpp>
#include "../BoardSequencePlugin.hpp"


/**
 * @brief Evaluates the geometric diversity of a board sequence based on camera pose.
 *
 * See TiltCheckCore for more details.
 */
class TiltCheck :   public Plugin<std::vector<std::shared_ptr<Board>>, TiltCheckDebug>,
                    public TiltCheckCore::Parameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    static constexpr std::string_view ID{ "tilt" };
    static constexpr std::string_view NAME{ "Tilt Check" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~TiltCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<TiltCheck> create(double threshold = DEFAULT_THRESHOLD);


private:
    // Private constructor to ensure instantiation via factory methods.
    TiltCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const std::vector<std::shared_ptr<Board>>& boards,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;
};
