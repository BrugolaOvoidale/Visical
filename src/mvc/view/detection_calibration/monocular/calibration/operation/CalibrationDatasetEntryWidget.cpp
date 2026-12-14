#include "CalibrationDatasetEntryWidget.hpp"
#include <wx/sizer.h>
#include <wx/checkbox.h>
#include <wx/statline.h>
#include <wx/panel.h>
#include "CalibrationDatasetEntryWidgetEvents.hpp"


CalibrationDatasetEntryWidget::CalibrationDatasetEntryWidget(
    wxWindow* parent,
    const DatasetEntryDTO& entryDTO)
    : DatasetEntryWidget(parent, entryDTO)
{
}

//////////////////////////////////////////////////////////////////////////

void CalibrationDatasetEntryWidget::SetActive(bool isActive)
{
    if (m_isActive == isActive)
        return;

    m_isActive = isActive;

    if (IsInitialized())
        DoSetActive();
}

bool CalibrationDatasetEntryWidget::IsActive() const
{
    return m_isActive;
}

//////////////////////////////////////////////////////////////////////////

wxPanel* CalibrationDatasetEntryWidget::CreateHeader()
{
    wxPanel* header = DatasetEntryWidget::CreateHeader();

    // Active checkbox
    m_isActiveItem = new wxCheckBox(header, wxID_ANY, wxEmptyString);
    m_isActiveItem->Bind(wxEVT_CHECKBOX, &CalibrationDatasetEntryWidget::OnSetActive, this);
    BindSelectable(m_isActiveItem, true);
    m_headerSizer->Insert(0, m_isActiveItem, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);


    // Separator
    wxStaticLine* sep1 = new wxStaticLine(
        header, wxID_ANY,
        wxDefaultPosition,
        m_widgetPanel->FromDIP(wxSize(1, 20)),
        wxLI_VERTICAL);
    m_headerSizer->Insert(1, sep1, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);

    return header;
}

void CalibrationDatasetEntryWidget::InitializeImpl()
{
    DatasetEntryWidget::InitializeImpl();

    DoSetActive();
}

void CalibrationDatasetEntryWidget::SetDescriptionImpl()
{
    m_isActiveItem->SetToolTip("If checked, this entry will be used for the calibration process.");
}

void CalibrationDatasetEntryWidget::DoSetActive()
{
    m_isActiveItem->SetValue(m_isActive);
}

void CalibrationDatasetEntryWidget::OnSetActive(wxCommandEvent& event)
{
    const bool isChecked = m_isActiveItem->IsChecked();

    m_isActive = isChecked;

    DatasetEntryEvent evt(GUI_SET_ACTIVE_ENTRY, m_widgetPanel->GetId());
    evt.SetClientData(wxUIntToPtr(GetWidgetId()));
    evt.SetEntryId(GetEntryId());
    evt.SetInt(m_isActive);

    ProcessEvent(evt);
}