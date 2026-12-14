#pragma once
#include <wx/app.h>
#include <memory>
#include <string>


// Forward declarations
class Message;
class LoggerView;
class AppView;
class ControllerLogger;
class CalibrationWorkflow;
class CameraAssistantController;
class wxSingleInstanceChecker;


/**
 * @brief The central orchestrator/mediator for the application's lifecycle and sub-system communication.
 * 
 * This class acts as the entry point of the application and manages the lifetimes of sub-controllers
 * and core workflows.
 * It binds system-wide messages to specific event handlers, ensuring
 * loose coupling between UI frames and underlying hardware/business logic.
 */
class AppWorkflow : public wxApp
{
public:
	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

	AppWorkflow() = default;

	~AppWorkflow() = default;

private:
	//-----------------------------------------------------------------------------
	// WxWidgets events
	//-----------------------------------------------------------------------------

	bool Init();
	bool OnInit();

	// Request sync rig with camera assistant.
	void SyncRig();
	void OnSyncRig(const wxCommandEvent& message);

	// Request open camera assistant frame.
	void OpenCameraAssistant();
	void OnOpenCameraAssistant(const wxCommandEvent& message);

	// Request open debug logs frame.
	void OpenDebugLogs();
	void OnOpenDebugLogs(const wxCommandEvent& message);

	// Request close app.
	void CloseApp();
	void OnCloseApp(const wxCommandEvent& message);

private:
	// Raw pointer to the UI logger view.
	LoggerView* loggerView_;

	// Shared logging controller instance.
	std::shared_ptr<ControllerLogger> logger_;

	//
	AppView* view_;

	// Lifecycle container for calibration sequences.
	std::unique_ptr<CalibrationWorkflow> calibWorkflow_;

	// Lifecycle container for hardware camera interactions.
	std::unique_ptr<CameraAssistantController> cameraAssistantController_;

	// Tool to detect and prevent duplicate application instances.
	std::unique_ptr<wxSingleInstanceChecker> m_singleInstanceChecker;
};
