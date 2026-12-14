#include "AppView.hpp"
#include <wx/display.h>
#include <wx/menu.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/panel.h>
#include "AppViewEvents.hpp"
#include "detection_calibration/CalibrationWorkflowView.hpp"


///////////////////////////////////////////////////

AppView::AppView(
    const wxString& title,
    bool startShowed)
    : BaseView(this),
    wxFrame(nullptr, wxID_ANY, title)
{
    // Create the File menu
    wxMenu* fileMenu = new wxMenu;
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_EXIT, "E&xit\tAlt+F4", "Quit this program");

    // Create the Help menu
    wxMenu* helpMenu = new wxMenu;
    helpMenu->Append(wxID_ABOUT, "&About\tF1", "Show information about this program");

    // Create the menu bar and attach the menus
    wxMenuBar* menuBar = new wxMenuBar;
    menuBar->Append(fileMenu, "&File");
    menuBar->Append(helpMenu, "&Help");

    menuBar->SetBackgroundColour(GetBackgroundColour());

    // Attach the menu bar to the frame
    SetMenuBar(menuBar);

    wxPanel* mainPanel = new wxPanel(this);

    wxIcon icon;
    icon.LoadFile("resources/appIcon.ico", wxBITMAP_TYPE_ICO);
    SetIcon(icon);


    // Create the notebook and add tabs
    m_calibrationWorkflowNotebook = new CalibrationWorkflowView(mainPanel, wxID_ANY);

    wxButton* showDebugFrame = new wxButton(mainPanel, wxID_ANY, "Show debug logs");
    showDebugFrame->Bind(wxEVT_BUTTON, &AppView::OnShowDebugFrame, this);

    // Create a vertical sizer and add the button above the notebook.
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    mainSizer->Add(m_calibrationWorkflowNotebook, 1, wxEXPAND | wxALL, 0);
    mainSizer->Add(showDebugFrame, 0, wxALIGN_RIGHT | wxALL, 0);
    mainPanel->SetSizerAndFit(mainSizer);
    mainPanel->SetMinSize(mainPanel->GetSize());

    // DPI-aware minimum for the whole frame
    const wxSize kMinFrameSize = FromDIP(mainSizer->GetMinSize());
    SetMinClientSize(kMinFrameSize);

    wxDisplay display(wxDisplay::GetFromWindow(this));
    wxRect screenRect = display.GetClientArea();

    // Initial size: 80%x80% of screen, but never smaller than our minimum
    const int width = std::max((int)(screenRect.GetWidth() * 0.8), kMinFrameSize.x);
    const int height = std::max((int)(screenRect.GetHeight() * 0.8), kMinFrameSize.y);
    SetSize(wxSize(width, height));

    Centre();

    Bind(wxEVT_CLOSE_WINDOW, &AppView::OnClose, this);
    Bind(wxEVT_MENU, &AppView::OnClose, this, wxID_EXIT);
    Bind(wxEVT_MENU, &AppView::OnAbout, this, wxID_ABOUT);

    Maximize(true);
    Layout();
    
    Show(startShowed);
}

///////////////////////////////////////////////////

CalibrationWorkflowView* AppView::GetCalibrationWorkflow() const
{
    return m_calibrationWorkflowNotebook;
}

///////////////////////////////////////////////////////////////////////

void AppView::OnShowDebugFrame(wxCommandEvent& event)
{ 
    wxCommandEvent evt(GUI_DEBUG_FRAME, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void AppView::OnClose(wxEvent& event)
{
    bool sendEvent = false;

    if (auto* closeEvent = dynamic_cast<wxCloseEvent*>(&event))
    {
        if (closeEvent->CanVeto())
        {
            sendEvent = true;

            closeEvent->Veto();
        }
    }
    else
    {
        sendEvent = true;
    }

    if (sendEvent)
    {
        // Let the parent know to close the app
        wxCommandEvent evt(GUI_CLOSE_APP, GetId());

        // Send it to parent
        ProcessEvent(evt);         // sends to this and upwards
    }
    else
    {
        event.Skip(); // allow normal destruction
    }
}

void AppView::OnAbout(wxCommandEvent& event)
{
    wxLaunchDefaultBrowser("https://github.com/BrugolaOvoidale/Visical");
}
