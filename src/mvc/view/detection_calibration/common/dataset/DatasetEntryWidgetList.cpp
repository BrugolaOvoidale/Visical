#include "DatasetEntryWidgetList.hpp"
#include "DatasetEntryWidget.hpp"
#include "DatasetEntryDTO.hpp"
#include "DatasetEntryWidgetEvents.hpp"


DatasetEntryWidgetList::DatasetEntryWidgetList(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: 
    BaseWidgetList(parent,
        winid,
        pos,
        size,
        style,
        name)
{
}

//////////////////////////////////////////////////////////////////////////

bool DatasetEntryWidgetList::AppendEntry(const std::shared_ptr<DatasetEntryWidget>& entry)
{
    auto it = m_entryIdtoItem.find(entry->GetEntryId());
    if (it != m_entryIdtoItem.end())
        return false;

    m_entryIdtoItem[entry->GetEntryId()] = entry;
    m_itemToEntryId[entry] = entry->GetEntryId();

    // Bind custom event
    entry->Bind(GUI_ENTRY_CLICK, &DatasetEntryWidgetList::OnWidgetClicked, this);

    BaseWidgetList::AppendWidget(entry);

    return true;
}

std::shared_ptr<DatasetEntryWidget> DatasetEntryWidgetList::GetWidget(std::uint32_t entryId)
{
    auto it = m_entryIdtoItem.find(entryId);
    if (it == m_entryIdtoItem.end())
        return nullptr;

    return it->second;
}

std::vector<std::shared_ptr<DatasetEntryWidget>> DatasetEntryWidgetList::GetAllWidgets()
{
    std::vector<std::shared_ptr<DatasetEntryWidget>> widgets;
    widgets.reserve(m_itemToEntryId.size());

    for (const auto& pair : m_itemToEntryId)
    {
        widgets.push_back(pair.first);
    }

    return widgets;
}

void DatasetEntryWidgetList::RemoveEntry(std::uint32_t toRemoveId)
{
    auto it = m_entryIdtoItem.find(toRemoveId);
    if (it == m_entryIdtoItem.end())
        return;


    std::shared_ptr<DatasetEntryWidget> entry = it->second;

    m_entryIdtoItem.erase(toRemoveId);

    m_itemToEntryId.erase(entry);

    BaseWidgetList::RemoveWidget(entry);
}

bool DatasetEntryWidgetList::SelectEntry(std::uint32_t id)
{
    auto it = m_entryIdtoItem.find(id);
    if (it == m_entryIdtoItem.end()) return false;

    it->second->SetSelected(true);
    m_selectedWidget = it->second;

    return true;
}

std::optional<std::uint32_t> DatasetEntryWidgetList::GetSelectedEntryId() const
{
    if (!m_selectedWidget) return std::nullopt;

    std::shared_ptr<DatasetEntryWidget> selectedEntry = std::static_pointer_cast<DatasetEntryWidget>(m_selectedWidget);

    auto it = m_itemToEntryId.find(selectedEntry);
    if (it == m_itemToEntryId.end()) return std::nullopt;

    return it->second;
}

//////////////////////////////////////////////////////////////////////////

void DatasetEntryWidgetList::RemoveSelectedWidgetImpl(const std::shared_ptr<BaseWidget>& baseWidget)
{
    std::shared_ptr<DatasetEntryWidget> toRemoveWidget = std::static_pointer_cast<DatasetEntryWidget>(baseWidget);

    const std::uint32_t toRemoveId = m_itemToEntryId.at(toRemoveWidget);

    m_itemToEntryId.erase(toRemoveWidget);

    m_entryIdtoItem.erase(toRemoveId);
}

void DatasetEntryWidgetList::RemoveAllWidgetsImpl()
{
    m_entryIdtoItem.clear();
    m_itemToEntryId.clear();
}