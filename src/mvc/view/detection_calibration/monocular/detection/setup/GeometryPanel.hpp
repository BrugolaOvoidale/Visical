#pragma once
#include <memory>
#include <wx/panel.h>


// Forward declarations
class ParameterWidgetList;
class ParameterInfo;


class GeometryPanel : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    enum class ParameterLocation {
        PATTERN_PARAMS,         ///< Pattern parameters list box.
        PATTERN_GEOMETRY,       ///< Pattern geometry list box.
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    GeometryPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~GeometryPanel() = default;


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

private:
    void BuildUI();

private:
    ParameterWidgetList* m_patternParamsList;

    ParameterWidgetList* m_patternGeometryList;
};