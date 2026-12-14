#include "DatasetEntryDTO.hpp"


DatasetEntryDTO::DatasetEntryDTO(
    std::uint32_t mapId,
    wxString note,
    Status status,
    EvaluationStatus evalCode,
    std::unordered_map<wxString, wxString> metadata)
    : m_mapId(mapId),
    m_note(std::move(note)),
    m_entryStatus(status),
    m_evalCode(evalCode),
    m_metadata(std::move(metadata))
{
}

/////////////////////////////////////////////////////////

std::uint32_t DatasetEntryDTO::GetMapId() const
{
    return m_mapId;
}

const wxString& DatasetEntryDTO::GetNote() const
{
    return m_note;
}

DatasetEntryDTO::Status DatasetEntryDTO::GetStatus() const
{
    return m_entryStatus;
}

DatasetEntryDTO::EvaluationStatus DatasetEntryDTO::GetEvaluationCode() const
{
    return m_evalCode;
}

const std::unordered_map<wxString, wxString>& DatasetEntryDTO::GetMetadata() const
{
    return m_metadata;
}