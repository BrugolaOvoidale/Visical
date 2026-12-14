#include "DetectionParameterSchema.hpp"
#include <UtilityFunctions.hpp>
#include <calibration/detector/ChessboardParametersRegistry.hpp>
#include <calibration/detector/CircleboardParametersRegistry.hpp>
#include <calibration/detector/ArucoFamilyParametersRegistry.hpp>
#include <calibration/detector/ArucoParametersRegistry.hpp>
#include <calibration/detector/CharucoParametersRegistry.hpp>
#include <calibration/detector/AprilTagParametersRegistry.hpp>
#include "DetectionModelRegistry.hpp"

std::vector<std::shared_ptr<ParameterInfo>> collectDetectionParameterInfos()
{
    std::vector<std::shared_ptr<ParameterInfo>> infos;

    {
        DetectionModelRegistry registry;
        UtilityFunctions::moveInto(registry.getAllParameters(), infos);
    }

    {
        ChessboardParametersRegistry registry;
        UtilityFunctions::moveInto(registry.getMap().getFilteredParams(ChessboardParametersRegistry::CATEGORY_DETECTION), infos);
        UtilityFunctions::moveInto(registry.getMap().getFilteredParams(ChessboardParametersRegistry::CATEGORY_REFINE), infos);
    }

    {
        CircleboardParametersRegistry registry;
        UtilityFunctions::moveInto(registry.getMap().getFilteredParams(CircleboardParametersRegistry::CATEGORY_DETECTION), infos);
    }

    {
        ArucoFamilyParametersRegistry registry;
        UtilityFunctions::moveInto(registry.getMap().getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_DETECTION()), infos);
        UtilityFunctions::moveInto(registry.getMap().getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_REFINE()), infos);
    }

    {
        ArucoParametersRegistry registry;
        UtilityFunctions::moveInto(registry.getMap().getFilteredParams(ArucoParametersRegistry::CATEGORY_DETECTION()), infos);
    }

    {
        CharucoParametersRegistry registry;
        UtilityFunctions::moveInto(registry.getMap().getFilteredParams(CharucoParametersRegistry::CATEGORY_DETECTION), infos);
    }

    {
        AprilTagParametersRegistry registry;
        UtilityFunctions::moveInto(registry.getMap().getFilteredParams(AprilTagParametersRegistry::CATEGORY_DETECTION), infos);
    }

    return infos;
}
