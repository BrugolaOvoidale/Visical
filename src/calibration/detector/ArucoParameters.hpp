#pragma once
#include "ArucoFamilyParameters.hpp"


/**
 * @brief Configuration parameters for detecting Aruco calibration patterns.
 */
class ArucoParameters : public ArucoFamilyParameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    /**
     * @brief Geometrical configuration parameters for Aruco pattern.
     */
    class Geometry : public PatternParameters::Geometry
    {
    public:
        //-----------------------------------------------------------------------------
        // Constructor/Destructor
        //-----------------------------------------------------------------------------

        /**
         * @brief Constructs parameters by a Dictionary object.
         * @param markerLength Marker side length.
         * @param dictionary Set of unique ArUco markers.
         */
        Geometry(
            float markerLength,
            cv::aruco::Dictionary dictionary
        );

        ~Geometry() = default;


        //-----------------------------------------------------------------------------
        // Class members
        //-----------------------------------------------------------------------------

        // Marker side length
        float markerLength;

        // Set of unique ArUco markers
        cv::aruco::Dictionary dictionary;
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs parameters by providing providing the geometry of the board.
     * @param g Geometrical parameters of the Aruco.
     */
    ArucoParameters(Geometry g);

    ~ArucoParameters() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Geometrical parameters of the Aruco. */
    const Geometry& getGeometry() const override;

    //-----------------------------------------------------------------------------
    // Class members
    //-----------------------------------------------------------------------------

    /** @brief Geometrical parameters of the Aruco. */
    Geometry geometry;
};


struct ArucoDictionaries {};

template <>
struct EnumTraits<ArucoDictionaries> {
    using ValueType = cv::aruco::PredefinedDictionaryType;

    static constexpr std::array<std::pair<cv::aruco::PredefinedDictionaryType, const char*>, 17> values{ {
    {cv::aruco::PredefinedDictionaryType::DICT_4X4_50, "DICT_4X4_50"},
    {cv::aruco::PredefinedDictionaryType::DICT_4X4_100, "DICT_4X4_100"},
    {cv::aruco::PredefinedDictionaryType::DICT_4X4_250, "DICT_4X4_250"},
    {cv::aruco::PredefinedDictionaryType::DICT_4X4_1000, "DICT_4X4_1000"},
    {cv::aruco::PredefinedDictionaryType::DICT_5X5_50, "DICT_5X5_50"},
    {cv::aruco::PredefinedDictionaryType::DICT_5X5_100, "DICT_5X5_100"},
    {cv::aruco::PredefinedDictionaryType::DICT_5X5_250, "DICT_5X5_250"},
    {cv::aruco::PredefinedDictionaryType::DICT_5X5_1000, "DICT_5X5_1000"},
    {cv::aruco::PredefinedDictionaryType::DICT_6X6_50, "DICT_6X6_50"},
    {cv::aruco::PredefinedDictionaryType::DICT_6X6_100, "DICT_6X6_100"},
    {cv::aruco::PredefinedDictionaryType::DICT_6X6_250, "DICT_6X6_250"},
    {cv::aruco::PredefinedDictionaryType::DICT_6X6_1000, "DICT_6X6_1000"},
    {cv::aruco::PredefinedDictionaryType::DICT_7X7_50, "DICT_7X7_50"},
    {cv::aruco::PredefinedDictionaryType::DICT_7X7_100, "DICT_7X7_100"},
    {cv::aruco::PredefinedDictionaryType::DICT_7X7_250, "DICT_7X7_250"},
    {cv::aruco::PredefinedDictionaryType::DICT_7X7_1000, "DICT_7X7_1000"},
    {cv::aruco::PredefinedDictionaryType::DICT_ARUCO_MIP_36h12, "DICT_ARUCO_MIP_36h12"}
    } };
};


struct ArucoCornerRefineMethod {};

template <>
struct EnumTraits<ArucoCornerRefineMethod> {
    using ValueType = cv::aruco::CornerRefineMethod;

    static constexpr std::array<std::pair<cv::aruco::CornerRefineMethod, const char*>, 3> values{ {
    {cv::aruco::CornerRefineMethod::CORNER_REFINE_NONE, "CORNER_REFINE_NONE"},
    {cv::aruco::CornerRefineMethod::CORNER_REFINE_SUBPIX, "CORNER_REFINE_SUBPIX"},
    {cv::aruco::CornerRefineMethod::CORNER_REFINE_CONTOUR, "CORNER_REFINE_CONTOUR"},
    } };
};