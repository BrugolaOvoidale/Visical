#pragma once
#include <memory>
#include <wx/panel.h>


// Forward declarations
class wxStaticBoxSizer;
class ParameterWidgetList;
class ParameterInfo;


class DetectionParametersPanel : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    enum class ParameterLocation {
        DETECTION,
        REFINE,
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionParametersPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~DetectionParametersPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Populates the parameter panels within the view.
     * @param params Vector containing configurations blocks.
     * @param where Identifies which target sub-panel layout hosts these parameters.
     */
    void SetParameters(
        const std::vector<std::shared_ptr<ParameterInfo>>& params,
        ParameterLocation where
    );

    /** @brief Updates a specific parameters inside the view tracker. */
    void UpdateParameter(const std::shared_ptr<ParameterInfo>& param);

    /** @brief Flags a parameter visually to notify users that it has unsaved edits. */
    void MarkParameterAsDirty(
        const wxString& paramId,
        const wxString& categoryId,
        bool isDirty
    );

    /** @brief Update the label with the specified string. */
    void UpdateDetectionLabel(const wxString& label);

private:
    void BuildUI();

private:
    wxStaticBoxSizer* m_detBox;

    ParameterWidgetList* m_detParamsList;

    ParameterWidgetList* m_refineParamsList;
};