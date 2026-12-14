#pragma once
#include <gui_elements/base_widget/BaseWidgetList.hpp>


// Forward declarations
class DatasetEntryDTO;
class DatasetEntryWidget;


/**
 * @brief A scrollable UI container that manages and displays a virtual list of unique Entries.
 */
class DatasetEntryWidgetList : public BaseWidgetList
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DatasetEntryWidgetList(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxVSCROLL | wxSIMPLE_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~DatasetEntryWidgetList() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Instantiates a new Entry and appends it to the end of the list view.
     * @return false if entry is already in the list, false otherwise.
     */
    bool AppendEntry(const std::shared_ptr<DatasetEntryWidget>& entry);

    /**
    * @brief Retrieves a entry widget instance by its unique identifier string.
    * @param entryId The unique identifier of the target entry widget.
    * @return A shared pointer to the requested DatasetEntryWidget, or nullptr if not found.
    */
    std::shared_ptr<DatasetEntryWidget> GetWidget(std::uint32_t entryId);

    /**
    * @brief Retrieves a all entries widgets instances.
    * @return A vector of shared pointers to all the DatasetEntryWidget.
    */
    std::vector<std::shared_ptr<DatasetEntryWidget>> GetAllWidgets();

    /**
     * @brief Removes a entry widget from the UI list and destroys its tracking references.
     * @param toRemoveId The unique identifier of the entry to remove.
     */
    void RemoveEntry(std::uint32_t toRemoveId);

    /**
     * @brief Programmatically changes the selection focus to a specific entry widget.
     * @param entryId The string identifier of the entry to select.
     * @return true if the entry was found and successfully selected, false otherwise.
     */
    bool SelectEntry(std::uint32_t entryId);

    /**
     * @brief Returns the selected entry id, if any.
     * @return entry id if there is a selected entry, std::nullopt otherwise.
     */
    std::optional<std::uint32_t> GetSelectedEntryId() const;

private:
    void RemoveSelectedWidgetImpl(const std::shared_ptr<BaseWidget>& baseWidget) override;

    void RemoveAllWidgetsImpl() override;

private:
    std::unordered_map<std::uint32_t, std::shared_ptr<DatasetEntryWidget>> m_entryIdtoItem;

    std::unordered_map<std::shared_ptr<DatasetEntryWidget>, std::uint32_t> m_itemToEntryId;
};