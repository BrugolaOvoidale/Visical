#include <mvc/view/detection_calibration/common/dataset/DatasetEntryEvent.hpp>


// Payload: 
//			- std::uint32_t -> entry Id 
//			- bool -> if button check 
wxDECLARE_EVENT(GUI_SET_ACTIVE_ENTRY, DatasetEntryEvent);