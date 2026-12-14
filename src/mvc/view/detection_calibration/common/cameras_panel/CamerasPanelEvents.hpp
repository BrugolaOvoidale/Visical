#include <wx/event.h>


// Payload: none
wxDECLARE_EVENT(GUI_DRAW_OPTION_CHANGED, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_CAMERA_CHANGED, wxCommandEvent);

// Payload: int -> if button checked
wxDECLARE_EVENT(GUI_SHOW_ALL_DISPLAY, wxCommandEvent);