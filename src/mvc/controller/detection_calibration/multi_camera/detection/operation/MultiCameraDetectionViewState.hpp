#pragma once
#include <cstdint>
#include <optional>


/**
 * @brief Manages the UI selection state for detection results and live frames.
 *
 * This class tracks which id is currently being rendered in the view and
 * which id is selected as the "live" reference. It acts as a bridge between
 * the data model and the user interface components.
 */
class MultiCameraDetectionViewState
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraDetectionViewState() = default;

	~MultiCameraDetectionViewState() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Clears the current rendered Id selection.
     */
    void UnsetCurrentRenderedId();

    /**
     * @brief Sets the Id of the id to be rendered in the UI.
     * @param resultId The unique identifier of the detection result.
     */
    void SetCurrentRenderedId(std::uint64_t id);

    /**
     * @brief Gets the Id of the id currently being rendered.
     * @return The Id if a id is selected, otherwise std::nullopt.
     */
    std::optional<std::uint64_t> GetCurrentRenderedId() const;

    /**
     * @brief Sets the Id of the id currently marked as "live" or active.
     * @param id The unique identifier of the id.
     */
    void SetCurrentLiveId(std::uint64_t id);

    /**
     * @brief Unsets the current live id.
     */
    void UnsetCurrentLiveFrame();

    /**
     * @brief Gets the Id of the id currently marked as live.
     * @return The Id if a id is selected, otherwise std::nullopt.
     */
    std::optional<std::uint64_t> GetCurrentLiveId() const;

private:
    /** @brief Id of the id currently displayed in the primary view. */
    std::optional<std::uint64_t> m_renderedId;

    /** @brief Id of the id currently selected for live tracking/updates. */
    std::optional<std::uint64_t> m_liveId;
};
