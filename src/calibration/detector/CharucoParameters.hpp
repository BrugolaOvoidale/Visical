#pragma once
#include "ArucoFamilyParameters.hpp"


/**
 * @brief Configuration parameters for detecting ChArUco calibration patterns.
 */
class CharucoParameters : public ArucoFamilyParameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    /**
     * @brief Geometrical configuration parameters for ChArUco pattern.
     */
    class Geometry : public PatternParameters::Geometry
    {
    public:
        //-----------------------------------------------------------------------------
        // Constructor/Destructor
        //-----------------------------------------------------------------------------

        /**
         * @brief Constructs parameters by a CharucoBoard object.
         * @param charuco Geometrical parameters for a ChArUco board.
         */
        Geometry(cv::aruco::CharucoBoard board);

        ~Geometry() = default;


        //-----------------------------------------------------------------------------
        // Class members
        //-----------------------------------------------------------------------------

        // Planar chessboard where the (ArUco) markers are placed inside the white squares of a chessboard.
        cv::aruco::CharucoBoard charuco;
    };

    /**
     * @brief Configuration parameters for detecting ChArUco calibration patterns.
     */
    struct Detection : public ArucoFamilyParameters::Detection
    {
    public:
        //-----------------------------------------------------------------------------
        // Structs
        //-----------------------------------------------------------------------------

        /** @brief Default values for all ChArUco parameters. */
        struct Defaults : public ArucoFamilyParameters::Detection::Defaults {
            static inline const cv::aruco::CharucoParameters charuco;
        };


        //-----------------------------------------------------------------------------
        // Struct members
        //-----------------------------------------------------------------------------

        // ChArUco-detection specific parameters.
        cv::aruco::CharucoParameters charuco{ Defaults::charuco };
    };

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs parameters by providing the geometry of the board.
     * @param g Geometrical parameters of the ChArUco board.
     */
    CharucoParameters(Geometry g);

    ~CharucoParameters() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Geometrical parameters of the ChArUco board. */
    const Geometry& getGeometry() const override;

    //-----------------------------------------------------------------------------
    // Class members
    //-----------------------------------------------------------------------------

    /** @brief Geometrical parameters of the ChArUco board. */
    Geometry geometry;

    /** @brief Parameters used for detecting the ChArUco board */
    Detection detection;
};
