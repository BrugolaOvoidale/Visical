#include "RigCameraWidget.hpp"
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/tglbtn.h>
#include <wx/statline.h>
#include <wx/textctrl.h>
#include <gui_elements/persistent_tooltip/PersistentToolTip.hpp>
#include "RigCameraWidgetEvents.hpp"


// Cached bitmap for the reference button when the camera is the reference.
static const wxBitmap& StarBitmap()
{
    static const wxBitmap bmp{
        wxImage("resources/star.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
    };
    return bmp;
}

// Cached bitmap for the reference button when the camera is not the reference.
static const wxBitmap& EmptyStarBitmap()
{
    static const wxBitmap bmp{
        wxImage("resources/empty_star.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
    };
    return bmp;
}

/////////////////////////////////////////////////////

RigCameraWidget::RigCameraWidget(
    wxWindow* parent,
    const wxString& cameraId)
    : BaseWidget(parent, false),
    m_cameraId(cameraId)
{
}

//////////////////////////////////////////////////////////////////////////

void RigCameraWidget::SetCameraId(const wxString& cameraId)
{
    if (!CanEditId()|| cameraId == m_cameraId)
        return;

    m_cameraId = cameraId;

    if (IsInitialized())
        DoSetCameraId();
}

const wxString& RigCameraWidget::GetCameraId() const
{
    return m_cameraId;
}

void RigCameraWidget::EnableIdEdit(bool enable)
{
    if (enable == m_isIdEditable)
        return;

    m_isIdEditable = enable;

    if (IsInitialized())
        DoEnableIdEdit();
}

bool RigCameraWidget::CanEditId() const
{
    return m_isIdEditable;
}

void RigCameraWidget::SetReference(bool isReference)
{
    if (isReference == m_isReference)
        return;

    m_isReference = isReference;

    if (IsInitialized())
        DoSetReference();
}

bool RigCameraWidget::IsReference() const
{
    return m_isReference;
}

//////////////////////////////////////////////////////////////////////////

wxPanel* RigCameraWidget::CreateHeader()
{
    // Header row
    wxPanel* header = new wxPanel(m_widgetPanel);

    wxBoxSizer* headerSizer = new wxBoxSizer(wxHORIZONTAL);

    // Reference button
	m_referenceButton = new wxBitmapToggleButton(header, wxID_ANY, wxBitmap());
    m_referenceButton->Bind(wxEVT_TOGGLEBUTTON, &RigCameraWidget::OnCameraReference, this);
    headerSizer->Add(m_referenceButton, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);
    BindSelectable(m_referenceButton);

    // Separator
    wxStaticLine* sep1 = new wxStaticLine(
        header, wxID_ANY,
        wxDefaultPosition,
        wxSize(1, 24),
        wxLI_VERTICAL
    );
    BindSelectable(sep1);

    headerSizer->Add(sep1, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);

    // Camera Id text
    m_cameraIdTxt = new wxTextCtrl(header, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
    m_cameraIdTxt->SetMinSize(header->FromDIP(wxSize(100, -1)));
    m_cameraIdTxt->SetMaxSize(header->FromDIP(wxSize(400, -1)));
    m_cameraIdTxt->Bind(wxEVT_KILL_FOCUS, &RigCameraWidget::OnEditCameraId, this);
    m_cameraIdTxt->Bind(wxEVT_TEXT_ENTER, &RigCameraWidget::OnEditCameraId, this);

    BindSelectable(m_cameraIdTxt);

    headerSizer->Add(m_cameraIdTxt, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 0);

    header->SetSizer(headerSizer);

    return header;
}

void RigCameraWidget::InitializeImpl()
{
    DoSetReference();

    DoSetCameraId();

    DoEnableIdEdit();
}

void RigCameraWidget::SetDescriptionImpl()
{
}

void RigCameraWidget::DoSetReference()
{
    m_referenceButton->SetValue(IsReference());

    if (IsReference())
    {
        m_referenceButton->SetBitmap(StarBitmap());
    }
    else
    {
        m_referenceButton->SetBitmap(EmptyStarBitmap());
    }
}

void RigCameraWidget::DoSetCameraId()
{
    m_cameraIdTxt->SetValue(m_cameraId);

    PersistentToolTip::SetToolTip(m_cameraIdTxt, m_cameraId);
}

void RigCameraWidget::DoEnableIdEdit()
{
    m_cameraIdTxt->SetEditable(m_isIdEditable);
}

void RigCameraWidget::WidgetClickImpl(const wxMouseEvent& event)
{
    // Let the parent know this camera was clicked
    wxCommandEvent evt(GUI_SELECT_CAMERA_RIG, m_widgetPanel->GetId());
    evt.SetClientData(wxUIntToPtr(GetWidgetId()));
    evt.SetString(GetCameraId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void RigCameraWidget::OnCameraReference(wxCommandEvent& event)
{
    SetReference(m_referenceButton->GetValue());

    // Let the parent know this reference changed
    wxCommandEvent evt(GUI_CAMERA_REFERENCE, m_widgetPanel->GetId());
    evt.SetString(GetCameraId());
    evt.SetInt(IsReference());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards

    event.Skip();
}

void RigCameraWidget::OnEditCameraId(wxEvent& event)
{
    if (GetCameraId() == m_cameraIdTxt->GetValue())
    {
        event.Skip();

        return;
    }

    SetCameraId(m_cameraIdTxt->GetValue());

    // Let the parent know this camera id changed
    wxCommandEvent evt(GUI_EDIT_CAMERA_ID, m_widgetPanel->GetId());
    evt.SetClientData(wxUIntToPtr(GetWidgetId()));
    evt.SetString(GetCameraId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards

    event.Skip();
}
