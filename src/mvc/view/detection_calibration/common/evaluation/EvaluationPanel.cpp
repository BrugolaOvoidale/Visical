#include "EvaluationPanel.hpp"
#include <wx/sizer.h>
#include <wx/image.h>
#include <wx/bmpbuttn.h>
#include <wx/spinctrl.h>
#include <evaluator/PluginContextInfo.hpp>
#include <evaluator/PluginInfo.hpp>
#include <evaluator/PluginResult.hpp>
#include "EvaluationPluginWidget.hpp"
#include "EvaluationPluginWidgetList.hpp"
#include "EvaluationPluginWidgetEvents.hpp"
#include "EvaluationPanelConfigFrame.hpp"
#include "PluginPreviewWidgetEvents.hpp"
#include "EvaluationPanelEvents.hpp"


//////////////////////////////////////////////

static const wxString LOAD_ICON{ "resources/open.png" };
static const wxString SAVE_ICON{ "resources/save.png" };
static const wxString GEAR_ICON{ "resources/gear.png" };

/////////////////////////////////////////////


EvaluationPanel::EvaluationPanel(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: BaseView(this),
    wxPanel(parent, winid, pos, size, style, name)
{
    // Evaluation Section
    wxStaticBoxSizer* evaluationSection = new wxStaticBoxSizer(wxVERTICAL, this, "Evaluation");

    // Single Evaluation Section
    wxStaticBoxSizer* singleEntrySection = new wxStaticBoxSizer(wxHORIZONTAL, this, "Per-entry");

    // Layouts
    wxBoxSizer* singleEntryMainSizer = new wxBoxSizer(wxVERTICAL);

    wxBoxSizer* singleEntryButtonSizer = new wxBoxSizer(wxHORIZONTAL);

    // Load Entry Plugins Button
    wxImage openImage(LOAD_ICON, wxBITMAP_TYPE_PNG);
    openImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_loadEntryPlugins = new wxBitmapButton(this, wxID_ANY, openImage);
    m_loadEntryPlugins->SetToolTip("Load 'per-entry' quality plugins from file");
    m_loadEntryPlugins->Bind(wxEVT_BUTTON, &EvaluationPanel::OnEntryLoadPlugins, this);

    singleEntryButtonSizer->Add(m_loadEntryPlugins, 0, wxLEFT, 0);

    // Save Entry Plugins Button
    wxImage saveImage(SAVE_ICON, wxBITMAP_TYPE_PNG);
    saveImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_saveEntryPlugins = new wxBitmapButton(this, wxID_ANY, saveImage);
    m_saveEntryPlugins->SetToolTip("Save single entry quality plugins to file");
    m_saveEntryPlugins->Bind(wxEVT_BUTTON, &EvaluationPanel::OnEntrySavePlugins, this);

    singleEntryButtonSizer->Add(m_saveEntryPlugins, 0, wxLEFT, 0);

    // Config Entry Plugins Button
    wxImage plusImage(GEAR_ICON, wxBITMAP_TYPE_PNG);
    plusImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_configEntryPlugins = new wxBitmapButton(this, wxID_ANY, plusImage);
    m_configEntryPlugins->SetToolTip("Manage plugins");
    m_configEntryPlugins->Bind(wxEVT_BUTTON, &EvaluationPanel::OnEntryOpenConfigFrame, this);

    singleEntryButtonSizer->Add(m_configEntryPlugins, 0, wxLEFT, 0);

    // Add stretcher to push controls to the right
    singleEntryButtonSizer->AddStretchSpacer(1);

    // Global Threshold 
    wxBoxSizer* entryThrSizer = new wxBoxSizer(wxHORIZONTAL);

    m_applyGlobalEntryThr = new wxButton(this, wxID_ANY, "Apply");
    m_applyGlobalEntryThr->Bind(wxEVT_BUTTON, &EvaluationPanel::OnEntryGlobalThr, this);
    m_globalEntryThr = new wxSpinCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS | wxTE_PROCESS_ENTER);
    // TODO: Threshold should not be set by the View
    m_globalEntryThr->SetValue("70");

    entryThrSizer->Add(m_applyGlobalEntryThr, 0, wxALIGN_CENTER_VERTICAL | wxALL, 0);
    entryThrSizer->Add(m_globalEntryThr, 0, wxALIGN_CENTER_VERTICAL | wxALL, 0);

    singleEntryButtonSizer->Add(entryThrSizer, 0, wxEXPAND, 0);

    // Entry Plugins List
    m_entryPluginsList = new EvaluationPluginWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
    m_entryPluginsList->SetMinSize(FromDIP(wxSize(280, 40)));
    m_entryPluginsList->Bind(GUI_SELECT_EVAL_PLUGIN, &EvaluationPanel::OnEntrySelectPlugin, this);
    m_entryPluginsList->Bind(GUI_SHOW_DEB_RESULT, &EvaluationPanel::OnEntryShowDebResult, this);

    // Combine Layouts
    singleEntryMainSizer->Add(singleEntryButtonSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 0);
    singleEntryMainSizer->Add(m_entryPluginsList, 1, wxEXPAND | wxALL, 0);

    singleEntrySection->Add(singleEntryMainSizer, 1, wxEXPAND | wxALL, 0);


    // Entry Sequence Evaluation Section
    wxStaticBoxSizer* entrySequenceSection = new wxStaticBoxSizer(wxHORIZONTAL, this, "Per-sequence");

    // Layouts
    wxBoxSizer* sequenceMainSizer = new wxBoxSizer(wxVERTICAL);
    wxBoxSizer* sequenceButtonSizer = new wxBoxSizer(wxHORIZONTAL);

    // Load Entry Sequence Plugins Button
    m_loadEntrySeqPlugins = new wxBitmapButton(this, wxID_ANY, openImage);
    m_loadEntrySeqPlugins->SetToolTip("Load entry sequence quality plugins from file");
    m_loadEntrySeqPlugins->Bind(wxEVT_BUTTON, &EvaluationPanel::OnSequenceLoadPlugins, this);

    sequenceButtonSizer->Add(m_loadEntrySeqPlugins, 0, wxLEFT, 0);

    // Save Entry Sequence Plugins Button
    m_saveEntrySeqPlugins = new wxBitmapButton(this, wxID_ANY, saveImage);
    m_saveEntrySeqPlugins->SetToolTip("Save entry sequence quality plugins to file");
    m_saveEntrySeqPlugins->Bind(wxEVT_BUTTON, &EvaluationPanel::OnSequenceSavePlugins, this);

    sequenceButtonSizer->Add(m_saveEntrySeqPlugins, 0, wxLEFT, 0);

    // Config Entry Sequence Plugins Button
    m_configEntrySeqPlugins = new wxBitmapButton(this, wxID_ANY, plusImage);
    m_configEntrySeqPlugins->SetToolTip("Manage plugins");
    m_configEntrySeqPlugins->Bind(wxEVT_BUTTON, &EvaluationPanel::OnSequenceOpenConfigFrame, this);

    sequenceButtonSizer->Add(m_configEntrySeqPlugins, 0, wxLEFT, 0);

    // Add stretcher to push controls to the far right
    sequenceButtonSizer->AddStretchSpacer(1);

    // Right-side controls container
    wxBoxSizer* rightControlsSizer = new wxBoxSizer(wxHORIZONTAL);

    // Threshold
    wxBoxSizer* entrySeqThrSizer = new wxBoxSizer(wxHORIZONTAL);

    m_applyGlobalEntrySeqThr = new wxButton(this, wxID_ANY, "Apply");
    m_applyGlobalEntrySeqThr->Bind(wxEVT_BUTTON, &EvaluationPanel::OnSequenceGlobalThr, this);
    m_globalEntrySeqThr = new wxSpinCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS | wxTE_PROCESS_ENTER);
    // TODO: Threshold should not be set by the View
    m_globalEntrySeqThr->SetValue("70");

    entrySeqThrSizer->Add(m_applyGlobalEntrySeqThr, 0, wxALIGN_CENTER_VERTICAL | wxALL, 0);
    entrySeqThrSizer->Add(m_globalEntrySeqThr, 0, wxALIGN_CENTER_VERTICAL | wxALL, 0);

    rightControlsSizer->Add(entrySeqThrSizer, 0, wxALIGN_CENTER_VERTICAL | wxALL, 0);

    // Add the right controls container to the button sizer
    sequenceButtonSizer->Add(rightControlsSizer, 0, wxEXPAND, 0);

    // Entry Sequence Plugins List
    m_entrySequencePluginsList = new EvaluationPluginWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
    m_entrySequencePluginsList->SetMinSize(FromDIP(wxSize(280, 40)));
    m_entrySequencePluginsList->Bind(GUI_SELECT_EVAL_PLUGIN, &EvaluationPanel::OnSequenceSelectPlugin, this);
    m_entrySequencePluginsList->Bind(GUI_SHOW_DEB_RESULT, &EvaluationPanel::OnSequenceShowDebResult, this);

    // Combine Layouts
    sequenceMainSizer->Add(sequenceButtonSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 0);
    sequenceMainSizer->Add(m_entrySequencePluginsList, 1, wxEXPAND | wxALL, 0);

    entrySequenceSection->Add(sequenceMainSizer, 1, wxEXPAND | wxALL, 0);


    // Combine into Evaluation Section
    evaluationSection->Add(singleEntrySection, 1, wxEXPAND | wxALL, 0);
    evaluationSection->Add(entrySequenceSection, 1, wxEXPAND | wxALL, 0);


    SetSizer(evaluationSection);
}

//////////////////////////////////////////////

void EvaluationPanel::OnEntryOpenConfigFrame(wxCommandEvent& event)
{
    // Let the parent know entry config frame should be opened
    wxCommandEvent evt(GUI_ENTRY_OPEN_CONFIG, GetId());

    // Send it to parent
    ProcessEvent(evt);

    event.Skip();
}

void EvaluationPanel::OnEntrySelectPlugin(wxCommandEvent& event)
{
    m_entrySequencePluginsList->UnselectWidget();

    event.Skip();
}

void EvaluationPanel::OnEntryShowDebResult(wxCommandEvent& event)
{
    m_entrySequencePluginsList->UncheckDebButton();

    wxCommandEvent evt(GUI_ENTRY_SHOW_DEB_RESULT, GetId());
    evt.SetInt(event.GetInt());
    evt.SetString(event.GetString());
    ProcessEvent(evt);
    event.Skip();
}

void EvaluationPanel::OnEntryLoadPlugins(wxCommandEvent& event)
{
    // Let the parent know entry plugins should be loaded
    wxCommandEvent evt(GUI_ENTRY_LOAD_PLUGINS, GetId());

    // Send it to parent
    ProcessEvent(evt);

    event.Skip();
}

void EvaluationPanel::OnEntrySavePlugins(wxCommandEvent& event)
{
    // Let the parent know entry plugins should be saved
    wxCommandEvent evt(GUI_ENTRY_SAVE_PLUGINS, GetId());

    // Send it to parent
    ProcessEvent(evt);

    event.Skip();
}

void EvaluationPanel::OnEntryGlobalThr(wxCommandEvent& event)
{
    const int threshold = m_globalEntryThr->GetValue();

    // Let the parent know entry global threshold was changed
    wxCommandEvent evt(GUI_ENTRY_GLOBAL_THR, GetId());
    evt.SetInt(threshold);

    // Send it to parent
    ProcessEvent(evt);

    event.Skip();
}

void EvaluationPanel::OnSequenceOpenConfigFrame(wxCommandEvent& event)
{
    // Let the parent know sequence config frame should be opened
    wxCommandEvent evt(GUI_SEQUENCE_OPEN_CONFIG, GetId());

    // Send it to parent
    ProcessEvent(evt);

    event.Skip();
}

void EvaluationPanel::OnSequenceSelectPlugin(wxCommandEvent& event)
{
    m_entryPluginsList->UnselectWidget();

    event.Skip();
}

void EvaluationPanel::OnSequenceShowDebResult(wxCommandEvent& event)
{
    m_entryPluginsList->UncheckDebButton();

    wxCommandEvent evt(GUI_SEQUENCE_SHOW_DEB_RESULT, GetId());
    evt.SetInt(event.GetInt());
    evt.SetString(event.GetString());
    ProcessEvent(evt);
    event.Skip();
}

void EvaluationPanel::OnSequenceLoadPlugins(wxCommandEvent& event)
{
    // Let the parent know sequence plugins should be loaded
    wxCommandEvent evt(GUI_SEQUENCE_LOAD_PLUGINS, GetId());

    // Send it to parent
    ProcessEvent(evt);

    event.Skip();
}

void EvaluationPanel::OnSequenceSavePlugins(wxCommandEvent& event)
{
    // Let the parent know sequence plugins should be saved
    wxCommandEvent evt(GUI_SEQUENCE_SAVE_PLUGINS, GetId());

    // Send it to parent
    ProcessEvent(evt);

    event.Skip();
}

void EvaluationPanel::OnSequenceGlobalThr(wxCommandEvent& event)
{
    const int threshold = m_globalEntrySeqThr->GetValue();

    // Let the parent know sequence global threshold was changed
    wxCommandEvent evt(GUI_SEQUENCE_GLOBAL_THR, GetId());
    evt.SetInt(threshold);

    // Send it to parent
    ProcessEvent(evt);

    event.Skip();
}

//////////////////////////////////////////////

bool EvaluationPanel::IsShowDebPluginSelected() const
{
    return m_entryPluginsList->IsShowDebPluginSelected() || m_entrySequencePluginsList->IsShowDebPluginSelected();
}

bool EvaluationPanel::SetSelectedDebPlugin(
    const wxString& pluginId,
    PluginLocation where)
{
    bool success = false;
    switch (where)
    {
    case PluginLocation::PER_ENTRY:
        success = m_entryPluginsList->CheckDebButton(pluginId);

        break;

    case PluginLocation::PER_SEQUENCE:
        success = m_entrySequencePluginsList->CheckDebButton(pluginId);

        break;
    }

    return success;
}

std::optional<std::pair<wxString, EvaluationPanel::PluginLocation>> EvaluationPanel::GetSelectedDebPlugin() const
{
    std::optional<wxString> pluginId = m_entryPluginsList->GetSelectedDebPlugin();
    if (pluginId.has_value())
        return std::make_pair(pluginId.value(), EvaluationPanel::PluginLocation::PER_ENTRY);

    pluginId = m_entrySequencePluginsList->GetSelectedDebPlugin();
    if (pluginId.has_value())
        return std::make_pair(pluginId.value(), EvaluationPanel::PluginLocation::PER_SEQUENCE);

    return std::nullopt;
}

void EvaluationPanel::EnablePlugin(
    const wxString& pluginId,
    bool enable)
{
    std::shared_ptr<EvaluationPluginWidget> widget = m_entryPluginsList->GetWidget(pluginId);

    if (widget)
    {
        widget->SetActive(enable);
    }

    widget = m_entrySequencePluginsList->GetWidget(pluginId);

    if (widget)
    {
        widget->SetActive(enable);
    }
}

void EvaluationPanel::UpdatePlugin(const std::shared_ptr<PluginContextInfo>& pluginCtx)
{
	const wxString pluginId = pluginCtx->getPluginInfo()->id();

    std::shared_ptr<EvaluationPluginWidget> widget = m_entryPluginsList->GetWidget(pluginId);

    if (widget)
    {
        widget->UpdatePlugin(pluginCtx);
    }

    widget = m_entrySequencePluginsList->GetWidget(pluginId);

    if (widget)
    {
        widget->UpdatePlugin(pluginCtx);
    }
}

void EvaluationPanel::UpdatePluginResult(const std::shared_ptr<PluginResult>& pluginResult)
{
    const wxString pluginId = pluginResult->plugin()->id();

    std::shared_ptr<EvaluationPluginWidget> widget = m_entryPluginsList->GetWidget(pluginId);

    if (widget)
    {
        widget->UpdatePluginResult(pluginResult);
    }

    widget = m_entrySequencePluginsList->GetWidget(pluginId);

    if (widget)
    {
        widget->UpdatePluginResult(pluginResult);
    }
}

void EvaluationPanel::UpdateAllPluginsThreshold(
    double threshold,
    PluginLocation where)
{
    switch (where)
    {
        case PluginLocation::PER_ENTRY:
        {
            std::vector<std::shared_ptr<EvaluationPluginWidget>> widgets = m_entryPluginsList->GetAllWidgets();
			for (auto& w : widgets) w->SetThreshold(threshold);

            break;
        }

        case PluginLocation::PER_SEQUENCE:
            std::vector<std::shared_ptr<EvaluationPluginWidget>> widgets = m_entrySequencePluginsList->GetAllWidgets();
            for (auto& w : widgets) w->SetThreshold(threshold);

            break;
        }
}

void EvaluationPanel::AppendPlugin(
    const std::shared_ptr<PluginContextInfo>& pluginCtx,
    PluginLocation where)
{
    switch (where)
    {
        case PluginLocation::PER_ENTRY:
            m_entryPluginsList->AppendPlugin(pluginCtx);

            break;

        case PluginLocation::PER_SEQUENCE:
            m_entrySequencePluginsList->AppendPlugin(pluginCtx);

            break;
    }
}

void EvaluationPanel::ClearPlugin(const wxString& toClearId)
{
    std::shared_ptr<EvaluationPluginWidget> widget = m_entryPluginsList->GetWidget(toClearId);

    if (widget)
    {
        widget->ClearData();
    }


    widget = m_entrySequencePluginsList->GetWidget(toClearId);

    if (widget)
    {
        widget->ClearData();
    }
}

void EvaluationPanel::ClearAllPlugins(PluginLocation where)
{
    switch (where)
    {
        case PluginLocation::PER_ENTRY:
        {
            std::vector<std::shared_ptr<EvaluationPluginWidget>> widgets = m_entryPluginsList->GetAllWidgets();
            for (auto& w : widgets) w->ClearData();

            break;
        }

        case PluginLocation::PER_SEQUENCE:
        {
            std::vector<std::shared_ptr<EvaluationPluginWidget>> widgets = m_entrySequencePluginsList->GetAllWidgets();
            for (auto& w : widgets) w->ClearData();

            break;
        }
    }
}

void EvaluationPanel::RemovePlugin(const wxString& toRemoveId)
{
    m_entryPluginsList->RemovePlugin(toRemoveId);
    m_entrySequencePluginsList->RemovePlugin(toRemoveId);
}

void EvaluationPanel::RemoveAllPlugins(PluginLocation where)
{
    switch (where)
    {
    case PluginLocation::PER_ENTRY:
        m_entryPluginsList->RemoveAllWidgets();

        break;

    case PluginLocation::PER_SEQUENCE:
        m_entrySequencePluginsList->RemoveAllWidgets();

        break;
    }
}