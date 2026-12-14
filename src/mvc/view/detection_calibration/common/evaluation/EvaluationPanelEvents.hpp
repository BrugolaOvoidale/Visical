#include <wx/event.h>


// Per-board events

// Payload: int [0, 1] -> if button check
wxDECLARE_EVENT(GUI_ENTRY_SHOW_DEB_RESULT, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_ENTRY_LOAD_PLUGINS, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_ENTRY_SAVE_PLUGINS, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_ENTRY_OPEN_CONFIG, wxCommandEvent);

// Payload: int -> threshold
wxDECLARE_EVENT(GUI_ENTRY_GLOBAL_THR, wxCommandEvent);


// Per-sequence events

// Payload: int [0, 1] -> if button check
wxDECLARE_EVENT(GUI_SEQUENCE_SHOW_DEB_RESULT, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_SEQUENCE_LOAD_PLUGINS, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_SEQUENCE_SAVE_PLUGINS, wxCommandEvent);

// Payload: none
wxDECLARE_EVENT(GUI_SEQUENCE_OPEN_CONFIG, wxCommandEvent);

// Payload: int -> threshold
wxDECLARE_EVENT(GUI_SEQUENCE_GLOBAL_THR, wxCommandEvent);
