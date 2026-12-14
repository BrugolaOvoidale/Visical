#pragma once
#include <wx/panel.h>
#include <mvc/view/BaseView.hpp>


// Forward declarations
class CamerasPanel;
class DetectionDatasetPanel;
class EvaluationPanel;


/**
 * @brief View responsible for managing the board detection calibration step.
 *
 * This panel provides user interfaces to acquire calibration patterns from either local image
 * files or live camera streams, handles regional/detection parameters, and displays real-time
 * feedback of calibration targets.
 */
class DetectionOperation : public BaseView, public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /** @brief Represents the internal state machine driving the UI element availability. */
    enum class UiState {
        IDLE,                   ///< UI is waiting for user interaction.
        BUSY,                   ///< Running generic heavy backend processing.
        START_LIVE,             ///< Trying to start Live.
        STOP_LIVE,              ///< Trying to stop Live.
        LIVE,                   ///< Active camera streaming feed.
        BOARD_FROM_FILE,        ///< Loading and analyzing a static file.
        BOARD_UPDATE,           ///< Modifying single board information.
        BOARD_REEVALUATE,       ///< Recalculating detection on a single target.
        SEQUENCE_REEVALUATE,    ///< Recalculating detection across a multi-frame dataset.
    };

    enum class ImageSource {
        FILE,
        CAMERA
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionOperation(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~DetectionOperation() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetImageSource(ImageSource imageSource);

    ImageSource GetImageSource() const;

    /**
     * @brief Transitions the page into a specific execution layout state.
     *
     * Automatically activates/deactivates button configurations to match state safety requirements.
     */
    void SetUiState(UiState uiState);

    /** @brief Gets current execution state. */
    UiState GetUiState() const;

    CamerasPanel* GetCamerasPanel() const;

    DetectionDatasetPanel* GetDatasetPanel() const;

    EvaluationPanel* GetEvaluationPanel() const;

private:
    void BuildUI();

    void IdleMode();

    void BusyMode();

    void LightBusyMode();

    void StartLiveMode();

    void StopLiveMode();

    void LiveMode();

    void BoardFromFileMode();

    void BoardUpdateMode();

    void BoardReevaluateMode();

    void SequenceReevaluateMode();

    void FileMode();

    void CameraMode();

private:
    ImageSource m_imageSource;

    UiState m_uiState;

    CamerasPanel* m_camerasPanel;

    DetectionDatasetPanel* m_detDatasetPanel;

    EvaluationPanel* m_evaluationPanel;
};
