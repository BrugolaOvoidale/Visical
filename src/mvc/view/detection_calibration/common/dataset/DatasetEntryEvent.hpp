#pragma once
#include <cstdint>
#include <wx/event.h>


/**
 * @brief Custom wxWidgets command event used to propagate entry-related notifications.
 */
class DatasetEntryEvent : public wxCommandEvent
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new Entry Event object.
     * @param type The specific type of the event.
     * @param winid The window identifier of the source object emitting this event.
     */
    DatasetEntryEvent(wxEventType type = wxEVT_NULL, int winid = 0);

    /**
     * @brief Copy constructor.
     * @param e The source event instance to copy data from.
     */
    DatasetEntryEvent(const DatasetEntryEvent& e);

    /**
     * @brief Creates a deep copy of the event instance on the heap.
     * @return A pointer to the newly allocated DatasetEntryEvent clone.
     */
    wxEvent* Clone() const override;

    ~DatasetEntryEvent() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------
    
    /**
     * @brief Sets the unique identifier of the entry associated with this event.
     * @param value The 32-bit entry tracking Id.
     */
    void SetEntryId(std::uint32_t value);

    /**
     * @brief Retrieves the unique identifier of the entry associated with this event.
     * @return The 32-bit entry tracking Id.
     */
    std::uint32_t GetEntryId() const;

private:
    std::uint32_t m_value{ 0 };
};
