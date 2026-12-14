#pragma once
#include <mvc/controller/BaseController.hpp>


// Forward declarations
class ImagePreprocess;
class ParameterOwner;
class ParameterChangedEvent;
class ParameterEvent;


/**
 * @brief Bridge image preprocessing action between Model and UI.
 */
class ImagePreprocessController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ImagePreprocessController(
        const std::shared_ptr<ParameterOwner>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~ImagePreprocessController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** * @brief Ensures visibility of the frame. */
    void OpenView() const;

    /** * @brief Refresh parameters from model. */
    void ReloadParameters();

private:
    // Internal initialization logic.
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Parameter edited
    void EditParam(const ParameterChangedEvent& event);
    void OnEditParam(ParameterChangedEvent& event);

    // Parameter reset
    void ResetParam(const ParameterEvent& event);
    void OnResetParam(ParameterEvent& event);

private:
    ImagePreprocess* view_;

    std::shared_ptr<ParameterOwner> model_;
};
