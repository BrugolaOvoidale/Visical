#pragma once
#include <wx/event.h>


// Payload: wxString -> cameraId
wxDECLARE_EVENT(GUI_CC_LOAD, wxCommandEvent);

// Payload: wxString -> cameraId
wxDECLARE_EVENT(GUI_CC_SAVE, wxCommandEvent);