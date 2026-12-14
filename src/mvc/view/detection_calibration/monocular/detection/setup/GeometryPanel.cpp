#include "GeometryPanel.hpp"
#include <wx/sizer.h>
#include <gui_elements/parameter/ParameterWidget.hpp>
#include <gui_elements/parameter/ParameterWidgetList.hpp>
#include <parameter/ParameterInfo.hpp>


GeometryPanel::GeometryPanel(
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

void GeometryPanel::SetParameters(
    const std::vector<std::shared_ptr<ParameterInfo>>& params,
    ParameterLocation where)
{
    switch (where)
    {
        case ParameterLocation::PATTERN_PARAMS:
            m_patternParamsList->SetParameters(params);

            break;

        case ParameterLocation::PATTERN_GEOMETRY:
            m_patternGeometryList->SetParameters(params);

            break;

        default:
            break;
    }
}

void GeometryPanel::UpdateParameter(const std::shared_ptr<ParameterInfo>& param)
{
    const wxString paramId = param->name();
    const wxString categoryId = param->category();

    std::shared_ptr<ParameterWidget> widget = m_patternParamsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->Update(param);

    widget = m_patternGeometryList->GetWidget(paramId, categoryId);
    if (widget)
        widget->Update(param);
}

void GeometryPanel::MarkParameterAsDirty(
    const wxString& paramId,
    const wxString& categoryId,
    bool isDirty)
{
    std::shared_ptr<ParameterWidget> widget = m_patternParamsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->MarkAsDirty(isDirty);

    widget = m_patternGeometryList->GetWidget(paramId, categoryId);
    if (widget)
        widget->MarkAsDirty(isDirty);
}

////////////////////////////////

void GeometryPanel::BuildUI()
{
    // Use a vertical BoxSizer to stack the sections
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);

    // Board params
    wxBoxSizer* boardParamsBox = new wxBoxSizer(wxHORIZONTAL);

    // Pattern params
    wxStaticBoxSizer* patternBox = new wxStaticBoxSizer(wxVERTICAL, this, "Pattern");

    m_patternParamsList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    m_patternParamsList->SetMinSize(FromDIP(wxSize(100, 100)));

    patternBox->Add(m_patternParamsList, 1, wxEXPAND | wxALL, 0);

    boardParamsBox->Add(patternBox, 1, wxEXPAND | wxALL, 0);


    // Pattern geometry
    wxStaticBoxSizer* patternGeomBox = new wxStaticBoxSizer(wxVERTICAL, this, "Geometry");

    m_patternGeometryList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    m_patternGeometryList->SetMinSize(FromDIP(wxSize(100, 100)));

    patternGeomBox->Add(m_patternGeometryList, 1, wxEXPAND | wxALL, 0);

    boardParamsBox->Add(patternGeomBox, 1, wxEXPAND | wxALL, 0);

    vbox->Add(boardParamsBox, 1, wxEXPAND | wxALL, 0);


    // Set the sizer
    SetSizer(vbox);
}
