#pragma once
#include <mvc/controller/BaseController.hpp>
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>


// Forward declarations
class GeometryPanel;
class BoardGeometryModel;
class GeometrySettings;
class BaseUtility;
class ParameterChangedEvent;
class ParameterEvent;


/**
 * @brief Handles the board geometry parameters.
 */
class GeometryController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    GeometryController(
        GeometryPanel* view,
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::string& moduleDir,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~GeometryController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** * @brief Load settings */
    void loadSettings();

    /** * @brief Save settings */
    void saveSettings();

private:
    // Internal initialization logic.
    void init(const std::string& moduleDir);

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    // Refresh parameters from model.
    void ReloadParameters();

    void ReloadPatternParameters();

    void ReloadBoardGeometryParameters();


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Parameter edited
    void EditParam(const ParameterChangedEvent& event);
    void OnEditParam(ParameterChangedEvent& event);

    // Parameter reset
    void ResetParam(const ParameterEvent& event);
    void OnResetParam(ParameterEvent& event);


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    //
    void onBoardGeometryChanged(const Message& message);

private:
    GeometryPanel* view_;

    std::shared_ptr<BoardGeometryModel> model_;

    std::unique_ptr<GeometrySettings> settings_;

    std::unique_ptr<BaseUtility> utility_;

    SharedObject<BoardGeometryConfiguration> boardGeometry_;

    BoardPattern currBoardPattern_;
};
