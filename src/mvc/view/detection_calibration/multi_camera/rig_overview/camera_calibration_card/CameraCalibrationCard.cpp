#include "CameraCalibrationCard.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/statline.h>
#include <wx/generic/statbmpg.h>
#include <wx/bmpbuttn.h>
#include <UtilityFunctions.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/plugins/CameraRMSErrorCheck/CameraRMSErrorCheck.hpp>
#include <gui_elements/base_widget/BaseWidget.hpp>
#include <gui_elements/persistent_tooltip/PersistentToolTip.hpp>
#include "CameraCalibrationCardEvents.hpp"


constexpr int CARD_PADDING = 24;
constexpr int ROW_GAP = 10;
constexpr int SECTION_GAP = 14;

const wxColour TEXT_PRIMARY(30, 38, 50);
const wxColour TEXT_SECONDARY(80, 90, 105);
const wxColour TEXT_MUTED(120, 130, 145);

const wxColour GREEN(35, 140, 65);
const wxColour GREEN_LIGHT(240, 249, 242);

const wxColour ORANGE(180, 110, 15);

const wxColour BORDER(220, 225, 232);
const wxColour STATUS_BORDER(215, 235, 220);

const wxString READY{ "Ready" };
const wxString NOT_READY{ "Not ready" };
const wxString EMPTY_VALUE{ "--" };

static const wxBitmap& ClockBitmap()
{
    static const wxBitmap bmp{
        wxImage("resources/clock.png", wxBITMAP_TYPE_PNG)
            .Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
    };

    return bmp;
}

static const wxBitmap& ReadyBitmap()
{
    static const wxBitmap bmp{
        wxImage("resources/success.png", wxBITMAP_TYPE_PNG)
            .Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
    };

    return bmp;
}

/////////////////////////////////////////////

CameraCalibrationCard::CameraCalibrationCard(
    wxWindow* parent,
    const wxString& cameraId,
    wxWindowID id)
    : wxPanel(parent, id, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL | wxBORDER),
    m_cameraId(cameraId)
{
    BuildUI();
    Clear();
}

/////////////////////////////////////////////

void CameraCalibrationCard::SetImageResolution(
    int width,
    int height)
{
    m_resolutionValue->SetLabel(
        wxString::Format(
            "%d x %d",
            width,
            height
        )
    );

    Layout();
}

void CameraCalibrationCard::SetDistortionType(const wxString& distortionType)
{
    m_distortionTypeValue->SetLabel(distortionType);

    Layout();
}

void CameraCalibrationCard::SetCalibrationInfo(const EvaluatedCalibratedCamera& info)
{
    m_ready = true;

    const CalibratedCamera& camera = info.object();

    m_saveBtn->Enable();

    const cv::Size& imgSize = camera.imageSize();

     m_resolutionValue->SetLabel(
         wxString::Format(
             "%d x %d",
             imgSize.width,
             imgSize.height
         )
     );

     m_distortionTypeValue->SetLabel(
         UtilityFunctions::stringFromEnum(camera.distortionModel().type()).value()
     );


    m_statusPanel->SetBackgroundColour(GREEN_LIGHT);

    m_statusIcon->SetBitmap(ReadyBitmap());
    m_statusIcon->SetForegroundColour(GREEN);

    m_statusText->SetLabel(READY);
    m_statusText->SetForegroundColour(GREEN);

    m_viewsValue->SetLabel(
        camera.calibratedBoards().empty() ?
        EMPTY_VALUE : 
        wxString::Format("%zu", camera.calibratedBoards().size())
    );

    m_reprojectionValue->SetLabel(
        wxString::Format(
            "%.2f px",
            camera.reprojectionError()
        )
    );

    wxColour colour = TEXT_PRIMARY;
    bool showReprojectionWarn = false;
    wxString reprojectionWarnText;

    {
        const std::vector<std::shared_ptr<PluginResult>>& assessments = info.assessments();

        auto it = std::find_if(
            assessments.begin(), assessments.end(),
            [](const std::shared_ptr<PluginResult>& p) { return p->plugin()->id() == CameraRMSErrorCheck::ID; }
        );

        if (it != assessments.end())
        {
            const std::shared_ptr<PluginResult>& pluginRes = *it;

            switch (pluginRes->severity())
            {
                case EvaluationSeverity::OK:
                    colour = GREEN;     // muted green

                    break;

                case EvaluationSeverity::WARNING:
                    colour = { 245, 166, 35 };    // amber
                    showReprojectionWarn = true;

                    break;

                case EvaluationSeverity::CRITICAL:
                    colour = { 211, 84, 0 };      // darker/redder orange
                    showReprojectionWarn = true;

                    break;

                case EvaluationSeverity::FAILED:
                    colour = { 198, 40, 40 };     // deep red, less "neon"
                    showReprojectionWarn = true;

                    break;

                default:
                    break;
            }

            reprojectionWarnText = wxString::Format(
                "From plugin '%s' : %s", CameraRMSErrorCheck::NAME, pluginRes->message()
            );
        }
    }

    if (showReprojectionWarn)
    {
        m_reprojectionWarnIcon->Show();
        PersistentToolTip::SetToolTip(m_reprojectionWarnIcon, reprojectionWarnText);
    }
    else
    {
        m_reprojectionWarnIcon->Hide();
        PersistentToolTip::RemoveToolTip(m_reprojectionWarnIcon);
    }

    m_reprojectionValue->SetForegroundColour(colour);


    Layout();
    Refresh();
}

void CameraCalibrationCard::Clear()
{
    m_ready = false;

    m_saveBtn->Disable();

    m_statusPanel->SetBackgroundColour(
        wxColour(250, 242, 230)
    );

    m_statusIcon->SetBitmap(ClockBitmap());
    m_statusIcon->SetForegroundColour(
        wxColour(190, 120, 20)
    );

    m_statusText->SetLabel(NOT_READY);
    m_statusText->SetForegroundColour(
        wxColour(180, 110, 15)
    );

    m_resolutionValue->SetLabel(EMPTY_VALUE);
    m_distortionTypeValue->SetLabel(EMPTY_VALUE);
    m_viewsValue->SetLabel(EMPTY_VALUE);
    m_reprojectionWarnIcon->Hide();
    m_reprojectionValue->SetForegroundColour(TEXT_PRIMARY);
    m_reprojectionValue->SetLabel(EMPTY_VALUE);

    Layout();
    Refresh();
}

/////////////////////////////////////////////

void CameraCalibrationCard::BuildUI()
{
    SetBackgroundColour(*wxWHITE);

    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

    // Header
    {
        wxBoxSizer* headerSizer = new wxBoxSizer(wxHORIZONTAL);

        m_cameraIcon = new wxGenericStaticBitmap(
            this,
            wxID_ANY,
            wxImage("resources/camera.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
        );

        m_cameraIcon->SetForegroundColour(TEXT_SECONDARY);

        headerSizer->Add(
            m_cameraIcon,
            0,
            wxALIGN_CENTER_VERTICAL | wxRIGHT,
            10
        );


        m_cameraName = new wxStaticText(
            this,
            wxID_ANY,
            m_cameraId
        );

        m_cameraName->SetFont(
            wxFont(
                14,
                wxFONTFAMILY_DEFAULT,
                wxFONTSTYLE_NORMAL,
                wxFONTWEIGHT_BOLD
            )
        );

        m_cameraName->SetForegroundColour(TEXT_PRIMARY);

        headerSizer->Add(
            m_cameraName,
            1,
            wxALIGN_CENTER_VERTICAL
        );

        // Load and Save calibration result

        wxBitmap openBitmap(wxImage("resources/open.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH));
        m_loadBtn = new wxBitmapButton(this, wxID_ANY, openBitmap);
        m_loadBtn->SetToolTip("Load calibration");
        m_loadBtn->Bind(wxEVT_BUTTON, &CameraCalibrationCard::OnLoad, this);

        headerSizer->Add(
            m_loadBtn,
            0,
            wxALIGN_CENTER_VERTICAL
        );

        wxBitmap saveBitmap(wxImage("resources/save.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH));
        m_saveBtn = new wxBitmapButton(this, wxID_ANY, saveBitmap);
        m_saveBtn->SetToolTip("Save calibration");
        m_saveBtn->Disable();
        m_saveBtn->Bind(wxEVT_BUTTON, &CameraCalibrationCard::OnSave, this);

        headerSizer->Add(
            m_saveBtn,
            0,
            wxALIGN_CENTER_VERTICAL
        );


        mainSizer->Add(
            headerSizer,
            0,
            wxEXPAND | wxBOTTOM,
            16
        );
    }


    // Status
    {
        m_statusPanel = new wxPanel(this);

        wxBoxSizer* statusSizer = new wxBoxSizer(wxHORIZONTAL);

        m_statusIcon = new wxGenericStaticBitmap(
            m_statusPanel,
            wxID_ANY,
            ClockBitmap()
        );

        statusSizer->Add(
            m_statusIcon,
            0,
            wxALIGN_CENTER_VERTICAL | wxRIGHT,
            8
        );


        m_statusText = new wxStaticText(
            m_statusPanel,
            wxID_ANY,
            "Not ready"
        );

        m_statusText->SetFont(
            wxFont(
                11,
                wxFONTFAMILY_DEFAULT,
                wxFONTSTYLE_NORMAL,
                wxFONTWEIGHT_BOLD
            )
        );

        statusSizer->Add(
            m_statusText,
            1,
            wxALIGN_CENTER_VERTICAL
        );


        m_statusPanel->SetSizer(statusSizer);

        mainSizer->Add(
            m_statusPanel,
            0,
            wxEXPAND | wxBOTTOM,
            18
        );
    }


    // Separator
    {
        wxStaticLine* separator = new wxStaticLine(
            this,
            wxID_ANY
        );

        mainSizer->Add(
            separator,
            0,
            wxEXPAND | wxBOTTOM,
            SECTION_GAP
        );
    }


    // Camera information
    {
        wxBoxSizer* resolutionRow = new wxBoxSizer(wxHORIZONTAL);

        wxGenericStaticBitmap* resolutionIcon = new wxGenericStaticBitmap(
            this,
            wxID_ANY,
            wxImage("resources/maximize.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
        );

        resolutionRow->Add(
            resolutionIcon,
            0,
            wxALIGN_CENTER_VERTICAL | wxRIGHT,
            8
        );

        resolutionRow->Add(
            CreateLabel(this, "Resolution"),
            1,
            wxALIGN_CENTER_VERTICAL
        );

        m_resolutionValue = CreateValue(
            this,
            wxEmptyString
        );

        resolutionRow->Add(
            m_resolutionValue,
            0,
            wxALIGN_CENTER_VERTICAL
        );

        mainSizer->Add(
            resolutionRow,
            0,
            wxEXPAND | wxBOTTOM,
            ROW_GAP
        );


        wxBoxSizer* modelRow = new wxBoxSizer(wxHORIZONTAL);

        wxGenericStaticBitmap* distortionIcon = new wxGenericStaticBitmap(
            this,
            wxID_ANY,
            wxImage("resources/bend.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
        );

        modelRow->Add(
            distortionIcon,
            0,
            wxALIGN_CENTER_VERTICAL | wxRIGHT,
            8
        );

        modelRow->Add(
            CreateLabel(this, "Distortion type"),
            1,
            wxALIGN_CENTER_VERTICAL
        );

        m_distortionTypeValue = CreateValue(
            this,
            wxEmptyString
        );

        modelRow->Add(
            m_distortionTypeValue,
            0,
            wxALIGN_CENTER_VERTICAL
        );

        mainSizer->Add(
            modelRow,
            0,
            wxEXPAND | wxBOTTOM,
            ROW_GAP
        );
    }


    // Calibration information

    // We use explicit rows for the remaining calibration values.

    {
        wxBoxSizer* viewsRow = new wxBoxSizer(wxHORIZONTAL);

        wxGenericStaticBitmap* viewsIcon = new wxGenericStaticBitmap(
            this,
            wxID_ANY,
            wxImage("resources/gallery.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
        );

        viewsRow->Add(
            viewsIcon,
            0,
            wxALIGN_CENTER_VERTICAL | wxRIGHT,
            8
        );

        viewsRow->Add(
            CreateLabel(this, "Images"),
            1,
            wxALIGN_CENTER_VERTICAL
        );

        m_viewsValue = CreateValue(
            this,
            wxEmptyString
        );

        viewsRow->Add(
            m_viewsValue,
            0,
            wxALIGN_CENTER_VERTICAL
        );

        mainSizer->Add(
            viewsRow,
            0,
            wxEXPAND | wxBOTTOM,
            ROW_GAP
        );
    }


    {
        wxBoxSizer* errorRow = new wxBoxSizer(wxHORIZONTAL);

        wxGenericStaticBitmap* errorIcon = new wxGenericStaticBitmap(
            this,
            wxID_ANY,
            wxImage("resources/dart.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
        );

        errorRow->Add(
            errorIcon,
            0,
            wxALIGN_CENTER_VERTICAL | wxRIGHT,
            8
        );

        errorRow->Add(
            CreateLabel(this, "Reprojection error"),
            1,
            wxALIGN_CENTER_VERTICAL
        );

        m_reprojectionWarnIcon = new wxGenericStaticBitmap(
            this,
            wxID_ANY,
            wxImage("resources/warning.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH)
        );

        m_reprojectionWarnIcon->Hide();

        errorRow->Add(
            m_reprojectionWarnIcon,
            0,
            wxALIGN_CENTER_VERTICAL | wxRIGHT,
            8
        );

        m_reprojectionValue = CreateValue(
            this,
            EMPTY_VALUE
        );

        errorRow->Add(
            m_reprojectionValue,
            0,
            wxALIGN_CENTER_VERTICAL
        );

        mainSizer->Add(
            errorRow,
            0,
            wxEXPAND | wxBOTTOM,
            18
        );
    }


    mainSizer->SetSizeHints(this);

    SetSizer(mainSizer);
}

wxStaticText* CameraCalibrationCard::CreateLabel(
    wxWindow* parent,
    const wxString& text,
    int fontSize)
{
    auto* label = new wxStaticText(
        parent,
        wxID_ANY,
        text
    );

    label->SetFont(
        wxFont(
            fontSize,
            wxFONTFAMILY_DEFAULT,
            wxFONTSTYLE_NORMAL,
            wxFONTWEIGHT_NORMAL
        )
    );

    label->SetForegroundColour(TEXT_SECONDARY);

    return label;
}

wxStaticText* CameraCalibrationCard::CreateValue(
    wxWindow* parent,
    const wxString& text)
{
    auto* value = new wxStaticText(
        parent,
        wxID_ANY,
        text
    );

    value->SetFont(
        wxFont(
            10,
            wxFONTFAMILY_DEFAULT,
            wxFONTSTYLE_NORMAL,
            wxFONTWEIGHT_NORMAL
        )
    );

    value->SetForegroundColour(TEXT_PRIMARY);

    return value;
}

//
void CameraCalibrationCard::OnLoad(wxCommandEvent& event)
{
    wxCommandEvent evt(GUI_CC_LOAD, GetId());
    evt.SetString(m_cameraId);

    ProcessEvent(evt);
}

//
void CameraCalibrationCard::OnSave(wxCommandEvent& event)
{
    wxCommandEvent evt(GUI_CC_SAVE, GetId());
    evt.SetString(m_cameraId);

    ProcessEvent(evt);
}
