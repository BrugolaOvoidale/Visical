#pragma once
#include <gui_elements/parameter/ParameterChangedEvent.hpp>


// Payload:
//      - wxString -> plugin Id;
//      - wxString -> parameter Id;
//      - wxString -> category Id
//      - custom payload -> std::variant ('std::monostate' in case of meaningless value)
wxDECLARE_EVENT(GUI_SET_PLUGIN_PARAM_VALUE, ParameterChangedEvent);

// Payload: 
//      - wxString -> plugin Id;
//      - wxString -> parameter Id;
//      - wxString -> category Id
wxDECLARE_EVENT(GUI_RESET_PLUGIN_PARAM, ParameterEvent);
