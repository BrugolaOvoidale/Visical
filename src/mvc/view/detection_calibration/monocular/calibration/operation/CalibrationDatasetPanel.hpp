#pragma once
#include <wx/panel.h>
#include <unordered_set>


// Forward declarations
class wxAnimationCtrl;
class wxStaticText;
class wxCheckBox;
class wxCheckBox;
class wxBitmapButton;
class wxButton;
class DatasetEntryDTO;
class CalibrationDatasetActions;
class DatasetEntryWidgetList;
class DatasetEntryEvent;


class CalibrationDatasetPanel : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    /**
     * @struct DatasetStatus
     * @brief Metrics representing the current processing and evaluation state of the active dataset.
     */
        struct DatasetStatus
        {
            size_t total{ 0 };                          ///< Total number of items/frames in the dataset.
            size_t detected{ 0 };                       ///< Number of items where calibration targets were detected.
            size_t good{ 0 };                           ///< Number of items meeting quality thresholds.
            size_t haveIssues{ 0 };                     ///< Number of items flagged with processing errors or low quality.
            std::unordered_set<std::uint32_t> active;   ///< Number of items sets as active.

            /** @brief Resets all counters to zero. */
            void Clear()
            {
                total = 0;
                detected = 0;
                good = 0;
                haveIssues = 0;
                active.clear();
            }

            /** @brief Compares equality based on exact metric matches. */
            bool operator==(const DatasetStatus& other)
            {
                return total == other.total &&
                    detected == other.detected &&
                    good == other.good &&
                    haveIssues == other.haveIssues &&
                    active == other.active;
            }
        };


    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /** @brief Represents the internal state machine driving the UI element availability. */
    enum class UiState {
        IDLE,                   ///< UI is waiting for user interaction.
        BUSY,                   ///< Running generic heavy backend processing.
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationDatasetPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CalibrationDatasetPanel() = default;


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

    /** @brief Forces selection highlight onto a specific dataset item. */
    void SelectEntry(std::uint32_t id);

    /** @brief Deselects any currently highlighted entry in the list. */
    void UnselectEntry();

    /** @brief Checks if a entry is actively selected by the user. */
    bool IsEntrySelected() const;

    /** @brief Returns the Id of the selected entry, or 'std::nullopt' if none is highlighted. */
    std::optional<std::uint32_t> GetSelectedEntry() const;

    /**
     * @brief Updates UI presentation data for a specific entry.
     * @param entryDTO The transfer object containing updated property values.
     * @param needAttention Highlights the entry visually if set to true.
     * @return true if the entry was found and updated successfully.
     * @return false if was found entry with the same Id.
     */
    bool UpdateEntry(
        const DatasetEntryDTO& entryDTO,
        bool needAttention = true
    );

    /**
     * @brief Appends a new entry tracking element to the view collection.
     * @param entryDTO Initialization properties for the entry layout.
     * @param needAttention Sets a warning highlight state initially.
     */
    bool AppendEntry(
        const DatasetEntryDTO& entryDTO,
        bool needAttention = true
    );

    /** @brief Removes a unique entry entry from the visualization tracking data. */
    void RemoveEntry(std::uint32_t id);

    /** @brief Wipes out all tracked calibration entry entries from the list layout. */
    void RemoveAllEntries();

private:
    void BuildUI();

    void RemoveEntryContribution(std::uint32_t entryId);

    void AddEntryContribution(std::uint32_t entryId);

    void DatasetUpdated();

    void IdleMode();

    void BusyMode();

    void UpdateCalibrateBtn();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnCalibrate(wxCommandEvent& event);

    void OnDatasetAction(wxCommandEvent& event);

private:
    UiState m_uiState;

    DatasetStatus m_datasetStatus;

    CalibrationDatasetActions* m_actions;

    wxButton* m_calibrateBtn;

    DatasetEntryWidgetList* m_dataset;

    std::uint32_t m_attentionEntry{ 0 };
};