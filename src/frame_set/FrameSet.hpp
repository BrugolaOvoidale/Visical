#pragma once
#include <cstdint>
#include <unordered_map>
#include <string>
#include <memory>
#include <optional>
#include <chrono>
#include <concepts>
#include <strong_id/StrongId.hpp>


// Forward declarations
class CvImage;


struct FrameSetIdTag {};

/** * @brief A 64-bit unique identifier for a frame-set. */
using FrameSetId = StrongId<FrameSetIdTag, std::uint64_t>;


/**
 * @brief Base metadata associated with a frame-set.
 *
 * Holds a unique identifier for the frame-set.
 */
class FrameSetMetadata
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    // Alias for the frame-set identifier type.
    using Id = FrameSetId;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /** @brief Constructs metadata with a generated frame-set identifier. */
    FrameSetMetadata();

    virtual ~FrameSetMetadata() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the frame-set identifier. */
    Id id() const;

private:
    // Unique identifier of the frame-set.
    Id id_;
};


///////////////////////////////////////////////////////////////////////////////////


/**
 * @brief Metadata for a time-synchronized frame-set.
 *
 * Extends FrameSetMetadata with a reference steady-clock timestamp.
 */
class SyncedFrameSetMetadata : public FrameSetMetadata
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs synchronized frame-set metadata with a reference timestamp.
     * @param referenceTimestamp Reference time point on std::chrono::steady_clock.
     */
    SyncedFrameSetMetadata(std::chrono::steady_clock::time_point referenceTimestamp);

    ~SyncedFrameSetMetadata() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the reference timestamp of the synchronized frame-set. */
    std::chrono::steady_clock::time_point referenceTimestamp() const;

private:
    // Reference timestamp for the frame-set.
    std::chrono::steady_clock::time_point referenceTimestamp_;
};


///////////////////////////////////////////////////////////////////////////////////


/**
 * @brief Collection of image frames keyed by source identifier with associated metadata.
 * @tparam MetadataT Metadata type derived from FrameSetMetadata.
 * @tparam KeyT Key type used to index frames in the map (defaults to std::string).
 */
template <typename MetadataT, typename KeyT = std::string>
    requires std::derived_from<MetadataT, FrameSetMetadata>
class FrameSet
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a frame-set with metadata and a map of image frames.
     * @param metadata Metadata describing the frame-set.
     * @param frames Map of shared const image pointers keyed by identifier.
     */
    FrameSet(
        MetadataT metadata,
        std::unordered_map<KeyT, std::shared_ptr<const CvImage>> frames
    );

    ~FrameSet() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the frame-set metadata. */
    const MetadataT& metadata() const;

    /**
     * @brief Retrieves the image associated with the given key if present.
     * @param id Key identifying the requested frame.
     * @return Shared pointer to the image if found, or std::nullopt otherwise.
     */
    std::optional<std::shared_ptr<const CvImage>> get(const KeyT& id) const;

    /** @brief Returns the full map of frames keyed by identifier. */
    const std::unordered_map<KeyT, std::shared_ptr<const CvImage>>& getAll() const;

private:
    // Metadata associated with this frame-set.
    MetadataT metadata_;

    // Map of image frames keyed by source identifier.
    std::unordered_map<KeyT, std::shared_ptr<const CvImage>> frames_;
};

#include "FrameSet.inl"