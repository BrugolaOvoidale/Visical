#include "AppWorkflow.hpp"
#include <wx/msgdlg.h>
#include <wx/snglinst.h>
#include <wx/image.h>
#include <gui_elements/logger/LoggerView.hpp>
#include <mvc/controller/ControllerLogger.hpp>
#include <mvc/controller/camera_assistant/CameraAssistantController.hpp>
#include <mvc/controller/detection_calibration/CalibrationWorkflow.hpp>
#include <mvc/view/AppView.hpp>
#include <mvc/view/AppViewEvents.hpp>
#include <mvc/view/detection_calibration/setup/rig/RigPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionSetupEvents.hpp>
#include <camera_manager/CameraManager.hpp>
#include <camera/ICameraMessages.hpp>


//
bool AppWorkflow::Init()
{
    try
    {
        wxString appName = "Visical-" + wxGetUserId();

        m_singleInstanceChecker = std::make_unique<wxSingleInstanceChecker>(appName);

        if (m_singleInstanceChecker->IsAnotherRunning())
        {
            wxMessageBox(
                "Visical is already running!",
                "App already running",
                wxOK | wxICON_INFORMATION
            );

            return false;
        }

        // Initialize image handlers
        wxInitAllImageHandlers();

        loggerView_ = new LoggerView(nullptr, wxID_ANY, "Logger");

        logger_ = std::make_unique<ControllerLogger>(loggerView_);


        std::shared_ptr<CameraManager> cameraManagerPtr = std::make_shared<CameraManager>();

        // Camera Assistant //

        cameraAssistantController_ = std::make_unique<CameraAssistantController>(cameraManagerPtr, logger_);

        //                  //


        // Detection/Calibration //
        
        view_ = new AppView("Visical");
        view_->Bind(GUI_SYNC_RIG, &AppWorkflow::OnSyncRig, this);
        view_->Bind(GUI_CAMERA_ASSISTANT, &AppWorkflow::OnOpenCameraAssistant, this);
        view_->Bind(GUI_DEBUG_FRAME, &AppWorkflow::OnOpenDebugLogs, this);
        view_->Bind(GUI_CLOSE_APP, &AppWorkflow::OnCloseApp, this);

        calibWorkflow_ = std::make_unique<CalibrationWorkflow>(view_->GetCalibrationWorkflow(), cameraManagerPtr, logger_);

        //                  //
    }
    catch (const std::exception& e)
    {
        wxMessageBox(e.what(), "*_* Terminating", wxOK | wxICON_ERROR);

        return false;
    }
    catch (...)
    {
        wxMessageBox("Unknown exception", "*_* Terminating", wxOK | wxICON_ERROR);

        return false;
    }

    return true;
}

bool AppWorkflow::OnInit()
{
    return Init();
}

//
void AppWorkflow::SyncRig()
{
    calibWorkflow_->setRig(
        cameraAssistantController_->getCamerasList()
    );
}

void AppWorkflow::OnSyncRig(const wxCommandEvent& message)
{
    SyncRig();
}

//
void AppWorkflow::OpenCameraAssistant()
{
    cameraAssistantController_->OpenView();
}

void AppWorkflow::OnOpenCameraAssistant(const wxCommandEvent& message)
{
    OpenCameraAssistant();
}

//
void AppWorkflow::OpenDebugLogs()
{
    loggerView_->Open();
}

void AppWorkflow::OnOpenDebugLogs(const wxCommandEvent& message)
{
    OpenDebugLogs();
}

//
void AppWorkflow::CloseApp()
{
    if (!view_->AskYesNo("Do you want to quit?"))
        return;

    cameraAssistantController_->shutdown();

    calibWorkflow_->shutdown();

    view_->Close(true);

    loggerView_->Close(true);
}

void AppWorkflow::OnCloseApp(const wxCommandEvent& message)
{
    CloseApp();
}


wxIMPLEMENT_APP(AppWorkflow); // Just one call to wxIMPLEMENT_APP(MyApp) in the entire code
