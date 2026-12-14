#include "RigCameraWidgetList.hpp"
#include "RigCameraWidget.hpp"
#include "RigCameraWidgetEvents.hpp"


RigCameraWidgetList::RigCameraWidgetList(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: BaseWidgetList(parent,
        winid,
        pos,
        size,
        style,
        name)
{
}

//////////////////////////////////////////////////////////////////////////

bool RigCameraWidgetList::AppendCamera(const wxString& cameraId)
{
    if (m_cameraIdtoItem.contains(cameraId))
        return true;

    std::shared_ptr<RigCameraWidget> cameraWidget = std::make_shared<RigCameraWidget>(this, cameraId);

    m_cameraIdtoItem[cameraId] = cameraWidget;
    m_itemToCameraId[cameraWidget] = cameraId;

    // Bind custom event
    cameraWidget->Bind(GUI_SELECT_CAMERA_RIG, &RigCameraWidgetList::OnWidgetClicked, this);
    cameraWidget->Bind(GUI_EDIT_CAMERA_ID, &RigCameraWidgetList::OnCameraIdChanged, this);

    BaseWidgetList::AppendWidget(cameraWidget);

    return true;
}

std::shared_ptr<RigCameraWidget> RigCameraWidgetList::GetWidget(const wxString& cameraId)
{
    auto it = m_cameraIdtoItem.find(cameraId);
    if (it == m_cameraIdtoItem.end())
        return nullptr;

    return it->second;
}

std::vector<std::shared_ptr<RigCameraWidget>> RigCameraWidgetList::GetAllWidgets()
{
    std::vector<std::shared_ptr<RigCameraWidget>> allWidgets;
    
    const std::vector<std::shared_ptr<BaseWidget>> tmp = BaseWidgetList::GetAllWidgets(true);

    for (const auto& w : tmp) allWidgets.push_back(std::static_pointer_cast<RigCameraWidget>(w));

    return allWidgets;
}

void RigCameraWidgetList::RemoveCamera(const wxString& toRemoveId)
{
    auto it = m_cameraIdtoItem.find(toRemoveId);
    if (it == m_cameraIdtoItem.end())
        return;

    std::shared_ptr<RigCameraWidget> camera = it->second;

    m_cameraIdtoItem.erase(toRemoveId);

    m_itemToCameraId.erase(camera);

    BaseWidgetList::RemoveWidget(camera);
}

std::optional<wxString> RigCameraWidgetList::GetSelectedCameraId() const
{
    if (!m_selectedWidget)
        return std::nullopt;

    std::shared_ptr<RigCameraWidget> selectedBoard = std::static_pointer_cast<RigCameraWidget>(m_selectedWidget);

    auto it = m_itemToCameraId.find(selectedBoard);
    if (it == m_itemToCameraId.end())
        return std::nullopt;

    return it->second;
}

//////////////////////////////////////////////////////////////////////////

void RigCameraWidgetList::RemoveSelectedWidgetImpl(const std::shared_ptr<BaseWidget>& baseWidget)
{
    std::shared_ptr<RigCameraWidget> toRemoveWidget = std::static_pointer_cast<RigCameraWidget>(baseWidget);

    const wxString toRemoveId = m_itemToCameraId.at(toRemoveWidget);

    m_itemToCameraId.erase(toRemoveWidget);

    m_cameraIdtoItem.erase(toRemoveId);
}

void RigCameraWidgetList::RemoveAllWidgetsImpl()
{
    m_cameraIdtoItem.clear();
    m_itemToCameraId.clear();
}

void RigCameraWidgetList::OnCameraIdChanged(wxCommandEvent& event)
{
    const wxUIntPtr widgetId = wxPtrToUInt(event.GetClientData());

    std::shared_ptr<RigCameraWidget> widget = std::static_pointer_cast<RigCameraWidget>(BaseWidgetList::GetWidget(widgetId));

    if (!widget)
    {
        event.Skip();

        return;
    }

    const wxString oldCamId = m_itemToCameraId.at(widget);
    const wxString& newCamId = event.GetString();

    m_itemToCameraId[widget] = newCamId;

    m_cameraIdtoItem.erase(oldCamId);

    m_cameraIdtoItem[newCamId] = widget;

    event.Skip();
}
