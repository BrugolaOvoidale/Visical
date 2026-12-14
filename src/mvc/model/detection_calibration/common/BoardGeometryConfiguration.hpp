#pragma once
#include <calibration/detector/PatternParameters.hpp>


/**
 * @brief Holds the pattern type and geometric parameters for a calibration board.
 */
class BoardGeometryConfiguration
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a board geometry configuration.
     * @param pattern Calibration board pattern type.
     * @param geometry Shared pointer to the pattern geometry parameters.
     */
    BoardGeometryConfiguration(
        BoardPattern pattern,
        std::shared_ptr<PatternParameters::Geometry> geometry
    );

    ~BoardGeometryConfiguration() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the configured board pattern type. */
    BoardPattern pattern() const;

    /** @brief Returns a reference to the shared pattern geometry parameters. */
    const std::shared_ptr<PatternParameters::Geometry>& geometry() const;

private:
    BoardPattern pattern_;

    std::shared_ptr<PatternParameters::Geometry> geometry_;
};