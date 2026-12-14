#pragma once
#include "FrameSet.hpp"


template <typename MetadataT, typename KeyT>
    requires std::derived_from<MetadataT, FrameSetMetadata>
FrameSet<MetadataT, KeyT>::FrameSet(
    MetadataT metadata,
    std::unordered_map<KeyT, std::shared_ptr<const CvImage>> frames)
    : metadata_(std::move(metadata)),
    frames_(std::move(frames))
{
}

//////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename MetadataT, typename KeyT>
    requires std::derived_from<MetadataT, FrameSetMetadata>
inline const MetadataT& FrameSet<MetadataT, KeyT>::metadata() const
{
    return metadata_;
}

template <typename MetadataT, typename KeyT>
    requires std::derived_from<MetadataT, FrameSetMetadata>
inline std::optional<std::shared_ptr<const CvImage>> FrameSet<MetadataT, KeyT>::get(const KeyT& id) const
{
    auto it = frames_.find(id);
    if (it == frames_.end())
        return std::nullopt;

    return it->second;
}

template <typename MetadataT, typename KeyT>
    requires std::derived_from<MetadataT, FrameSetMetadata>
inline const std::unordered_map<KeyT, std::shared_ptr<const CvImage>>& FrameSet<MetadataT, KeyT>::getAll() const
{
    return frames_;
}