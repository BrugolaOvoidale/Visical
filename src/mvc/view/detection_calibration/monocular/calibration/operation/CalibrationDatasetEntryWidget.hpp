#pragma once
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidget.hpp>


// Forward declarations
class wxCheckBox;


/**
 * @brief A graphic component handling the display for a calibration dataset entry.
 */
class CalibrationDatasetEntryWidget : public DatasetEntryWidget
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new Entry Widget.
     * @param parent Pointer to the parent window layer.
     * @param entryDTO Handle to structural info describing this specific entry instance.
     */
    CalibrationDatasetEntryWidget(
        wxWindow* parent,
        const DatasetEntryDTO& entryDTO
    );

    ~CalibrationDatasetEntryWidget() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Toggles the active checkbox state of the entry. */
    void SetActive(bool isActive);

    /** @brief Checks if the entry is currently marked active by the user. */
    bool IsActive() const;

private:
    wxPanel* CreateHeader() override;

    void InitializeImpl() override;

    void SetDescriptionImpl() override;

    void DoSetActive();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnSetActive(wxCommandEvent& event);

private:
    // Internal state indicating if is active.
    bool m_isActive{ true };

    // UI element for indicating if is active.
    wxCheckBox* m_isActiveItem;
};
