#pragma once
#include <cstdint>
#include <unordered_map>
#include <wx/string.h>


/**
 * @brief Data Transfer Object representing the state of an entry widget.
 */
class DatasetEntryDTO
{
public:
    //-----------------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------------

    enum class Status {
        NONE,
        DETECTED,
        NOT_DETECTED,
        POSE_NOT_SOLVED
    };

    enum class EvaluationStatus {
        NONE,
        NOT_EVALUATED,
        GOOD,
        HAS_ISSUES
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a fully initialized, immutable DatasetEntryDTO instance.
     * @param mapId Unique identifier matching this widget element back to the system map.
     * @param note A contextual user or system narrative remark.
     * @param status The current state of entry.
     * @param evalCode The diagnostic quality outcome of the component.
     * @param metadata Extensible key-value pairs of raw string properties.
     */
    DatasetEntryDTO(
        std::uint32_t mapId,
        wxString note,
        Status status,
        EvaluationStatus evalCode,
        std::unordered_map<wxString, wxString> metadata = {}
    );

    ~DatasetEntryDTO() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Gets the unique layout map identifier. */
    std::uint32_t GetMapId() const;

    /** @brief Gets the custom narrative remark or note text string. */
    const wxString& GetNote() const;

    /** @brief Gets the status flag. */
    Status GetStatus() const;

    /** @brief Gets the quality validation code of the entry process. */
    EvaluationStatus GetEvaluationCode() const;

    /** @brief Gets custom extensible string attributes assigned to this entry instance. */
    const std::unordered_map<wxString, wxString>& GetMetadata() const;

private:
    // Unique component identifier.
    std::uint32_t m_mapId;

    // Informational text message.
    wxString m_note;

    // Spatial tracking status tracker.
    Status m_entryStatus;

    // Diagnostic tracking status tracker.
    EvaluationStatus m_evalCode;

    // Dynamic property mapping attributes.
    std::unordered_map<wxString, wxString> m_metadata;
};
