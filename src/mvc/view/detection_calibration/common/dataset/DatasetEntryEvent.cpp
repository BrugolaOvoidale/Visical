#include "DatasetEntryEvent.hpp"


DatasetEntryEvent::DatasetEntryEvent(
    wxEventType type,
    int winid)
    : wxCommandEvent(type, winid)
{
}

DatasetEntryEvent::DatasetEntryEvent(const DatasetEntryEvent& e)
    : wxCommandEvent(e),
    m_value(e.m_value)
{
}

wxEvent* DatasetEntryEvent::Clone() const
{
    return new DatasetEntryEvent(*this);
}

//////////////////////////////////

void DatasetEntryEvent::SetEntryId(std::uint32_t value)
{
    m_value = value;
}

std::uint32_t DatasetEntryEvent::GetEntryId() const
{
    return m_value;
}