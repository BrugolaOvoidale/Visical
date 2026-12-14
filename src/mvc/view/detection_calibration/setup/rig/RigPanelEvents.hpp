#pragma once
#include <wx/event.h>


// Payload: none
wxDECLARE_EVENT(GUI_ADD_CAMERA_ON_RIG, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_REMOVE_CAMERA_ON_RIG, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_CHANGE_RIG_TYPE, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_SYNC_RIG, wxCommandEvent);