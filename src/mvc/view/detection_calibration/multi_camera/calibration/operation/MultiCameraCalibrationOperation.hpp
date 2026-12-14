#pragma once
#include <wx/panel.h>
#include <mvc/view/BaseView.hpp>


// Forward declarations
class MultiCameraCalibrationSummary;
class MultiCameraCalibrationCamerasPanel;
class CalibrationDatasetPanel;
class EvaluationPanel;
class wxBitmapButton;
class wxStaticText;
class ParameterWidgetList;
class BusyOverlay;


/**
 * @brief View responsible for managing the board detection calibration step.
 *
 * This panel provides user interfaces to acquire calibration patterns from either local image
 * files or live camera streams, handles regional/detection parameters, and displays real-time
 * feedback of calibration targets.
 */
class MultiCameraCalibrationOperation : public BaseView, public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /** @brief Represents the internal state machine driving the UI element availability. */
    enum class UiState {
        IDLE,               ///< UI is waiting for user interaction.
        CALIBRATION         ///< Computation active. Disables standard inputs.
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraCalibrationOperation(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~MultiCameraCalibrationOperation() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Transitions the page into a specific execution layout state.
     *
     * Automatically activates/deactivates button configurations to match state safety requirements.
     */
    void SetUiState(UiState uiState);

    /** @brief Gets current execution state. */
    UiState GetUiState() const;

    MultiCameraCalibrationSummary* GetSummaryPanel() const;

    MultiCameraCalibrationCamerasPanel* GetCamerasPanel() const;

    CalibrationDatasetPanel* GetDatasetPanel() const;

    EvaluationPanel* GetEvaluationPanel() const;

private:
    void BuildUI();

    void UpdateCalibrateBtn();

    void IdleMode();

    void CalibrationMode();

private:
    UiState m_uiState;

    MultiCameraCalibrationSummary* m_summaryPanel;

    MultiCameraCalibrationCamerasPanel* m_camerasPanel;

    CalibrationDatasetPanel* m_calibDatasetPanel;

    EvaluationPanel* m_evaluationPanel;
};
