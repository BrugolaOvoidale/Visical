#pragma once
#include <gui_elements/base_widget/BaseWidget.hpp>
#include "DatasetEntryDTO.hpp"


/**
 * @brief A graphic component handling the display for a dataset entry.
 */
class DatasetEntryWidget : public BaseWidget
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
    DatasetEntryWidget(
        wxWindow* parent,
        const DatasetEntryDTO& entryDTO
    );

    ~DatasetEntryWidget() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Refreshes the widget's layout and values using an updated data state.
     * @param entryDTO The new data containing updated status and structural configurations.
     */
    void Update(const DatasetEntryDTO& entryDTO);

    /** @brief Returns the unique identifier corresponding to the underlying entry model. */
    std::uint32_t GetEntryId() const;

    /**
     * @brief Updates the local user note string.
     */
    void SetNote(const wxString& note);

    /**
     * @brief Sets the internal status configuration for detection and evaluations.
     * @param detCode Status enumeration indicating target recognition states.
     * @param evalCode Status enumeration indicating analytical validation metrics.
     */
    void SetStatus(
        DatasetEntryDTO::Status detCode,
        DatasetEntryDTO::EvaluationStatus evalCode
    );

    /** @brief Returns the status. */
    DatasetEntryDTO::Status GetStatus() const;

    /** @brief Returns the evaluation status. */
    DatasetEntryDTO::EvaluationStatus GetEvaluationStatus() const;

    /**
     * @brief Flags whether this visual item requires some sort of attention.
     * @param needAttention True to display attention markers.
     */
    void SetAttention(bool needAttention);

    /** @brief Checks if this component is actively displaying an attention marker. */
    bool NeedAttention() const;

protected:
    wxPanel* CreateHeader() override;

    void InitializeImpl() override;

    void SetDescriptionImpl() override;

private:
    void DoSetNote();

    void DoSetStatus();

    void DoSetAttention();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void WidgetClickImpl(const wxMouseEvent& event) override;

protected:
    // Main header sizer.
    wxBoxSizer* m_headerSizer;

private:
    // Immutable identifier tracking the bound model instance.
    const std::uint32_t m_entryId;

    // Native label displaying custom developer or configuration logs.
    wxStaticText* m_noteItem{ nullptr };

    // Cached target note text body.
    wxString m_note;

    // Internal state indicating if attention marker is active.
    bool m_hasAttention{ false };

    // Internal mirror tracking structural detection visibility.
    DatasetEntryDTO::Status m_entryStatus;

    // Internal mirror tracking functional metric quality results.
    DatasetEntryDTO::EvaluationStatus m_evalStatus;

    // UI frame representing detection output strings.
    wxStaticText* m_detectionStatus{ nullptr };

    // UI frame representing metric validation results.
    wxStaticText* m_evaluationStatus{ nullptr };

    // UI attention marker.
    wxStaticText* m_attentionText{ nullptr };
};
