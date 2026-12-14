#include "DetectionParametersPanel.hpp"
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <gui_elements/parameter/ParameterWidget.hpp>
#include <gui_elements/parameter/ParameterWidgetList.hpp>
#include <parameter/ParameterInfo.hpp>


DetectionParametersPanel::DetectionParametersPanel(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : wxPanel(parent, winid, pos, size, style, name)
{
    BuildUI();
}

////////////////////////////////

void DetectionParametersPanel::SetParameters(
    const std::vector<std::shared_ptr<ParameterInfo>>& params,
    ParameterLocation where)
{
    switch (where)
    {
        case ParameterLocation::DETECTION:
            m_detParamsList->SetParameters(params);

            break;

        case ParameterLocation::REFINE:
            m_refineParamsList->SetParameters(params);

            break;

        default:
            break;
    }
}

void DetectionParametersPanel::UpdateParameter(const std::shared_ptr<ParameterInfo>& param)
{
    const wxString paramId = param->name();
    const wxString categoryId = param->category();

    std::shared_ptr<ParameterWidget> widget = m_detParamsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->Update(param);

    widget = m_refineParamsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->Update(param);
}

void DetectionParametersPanel::MarkParameterAsDirty(
    const wxString& paramId,
    const wxString& categoryId,
    bool isDirty)
{
    std::shared_ptr<ParameterWidget> widget = m_detParamsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->MarkAsDirty(isDirty);

    widget = m_refineParamsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->MarkAsDirty(isDirty);
}

void DetectionParametersPanel::UpdateDetectionLabel(const wxString& label)
{
    m_detBox->GetStaticBox()->SetLabel(label);
}

////////////////////////////////

void DetectionParametersPanel::BuildUI()
{
    // Use a vertical BoxSizer to stack the sections
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);


    // Detection parameters
    wxBoxSizer* detParamsSizer = new wxBoxSizer(wxHORIZONTAL);

    m_detBox = new wxStaticBoxSizer(wxHORIZONTAL, this, "Detection");

    wxStaticBoxSizer* detParamsBox = new wxStaticBoxSizer(wxVERTICAL, this, "Detection parameters");

    m_detParamsList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    detParamsBox->Add(m_detParamsList, 1, wxEXPAND | wxALL, 0);

    m_detBox->Add(detParamsBox, 1, wxEXPAND | wxALL, 0);

    m_detParamsList->SetMinSize(FromDIP(wxSize(280, 100)));

    // Refine parameters
    wxStaticBoxSizer* refineParamsBox = new wxStaticBoxSizer(wxVERTICAL, this, "Refine parameters");

    m_refineParamsList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    m_refineParamsList->SetMinSize(FromDIP(wxSize(280, 100)));

    refineParamsBox->Add(m_refineParamsList, 1, wxEXPAND | wxALL, 0);

    m_detBox->Add(refineParamsBox, 1, wxEXPAND | wxALL, 0);


    // Add to the main layout
    detParamsSizer->Add(m_detBox, 1, wxEXPAND | wxALL, 0);

    vbox->Add(detParamsSizer, 1, wxEXPAND | wxALL, 0);

    // Set the sizer
    SetSizer(vbox);
}
