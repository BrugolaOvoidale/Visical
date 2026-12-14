#include "DetectionDatasetPanelEvents.hpp"


wxDEFINE_EVENT(GUI_LOAD_IMAGE, wxCommandEvent);

wxDEFINE_EVENT(GUI_SAVE_IMAGE, wxCommandEvent);

wxDEFINE_EVENT(GUI_SNAP_CAMERA, wxCommandEvent);

wxDEFINE_EVENT(GUI_LIVE_CAMERA, wxCommandEvent);

wxDEFINE_EVENT(GUI_STOP_SESSION, wxCommandEvent);

wxDEFINE_EVENT(GUI_AUTO_CAPTURE, wxCommandEvent);

wxDEFINE_EVENT(GUI_DET_REMOVE_BOARD, DatasetEntryEvent);

wxDEFINE_EVENT(GUI_DET_REMOVE_ALL_BOARDS, wxCommandEvent);

wxDEFINE_EVENT(GUI_IMAGE_PREPROC, wxCommandEvent);

wxDEFINE_EVENT(GUI_ACCEPT_DATASET, wxCommandEvent);
