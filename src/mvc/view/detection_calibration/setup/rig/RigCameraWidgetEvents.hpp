#pragma once
#include <wx/event.h>


// Payload: wxString -> camera Id
wxDECLARE_EVENT(GUI_SELECT_CAMERA_RIG, wxCommandEvent);

// Payload:
//			- wxString -> camera Id
//			- int [0, 1] -> if button check
wxDECLARE_EVENT(GUI_CAMERA_REFERENCE, wxCommandEvent);

// Payload: wxString -> camera Id
wxDECLARE_EVENT(GUI_EDIT_CAMERA_ID, wxCommandEvent);
