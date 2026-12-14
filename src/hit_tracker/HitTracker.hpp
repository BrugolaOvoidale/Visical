#pragma once
#include <vector>
#include <unordered_map>


/** @brief Result of attempting to mark an element as hit in HitTracker. */
enum class HitResult {
    STRUCK,
    ALREADY_STRUCK,
    COMPLETED
};


/**
 * @brief Tracks hit and remaining occurrences of elements in a sequence.
 * @tparam T Element type stored and matched by value.
 */
template <typename T>
class HitTracker
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    /** @brief Index lookup state for all occurrences of a single element value. */
    struct Slot {
        std::vector<size_t> indices;   // all positions of this value in elements_
        size_t next = 0;               // indices[0..next) are struck
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    HitTracker() = default;

    ~HitTracker();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Replaces the tracked elements with a new sequence.
     * @param elements New elements to track.
     */
    void setElements(std::vector<T> elements);

    /**
     * @brief Appends additional elements to the tracked sequence.
     * @param elements Elements to add.
     */
    void addElements(std::vector<T> elements);

    /** @brief Returns the tracked elements sequence. */
    const std::vector<T>& getElements() const;

    /**
     * @brief Checks whether a value is present in the tracker.
     * @param element Element value to look for.
     * @return True if the element exists in the tracker, false otherwise.
     */
    bool contains(const T& element) const;

    /** @brief Starts tracking activity. */
    void start();

    /** @brief Stops tracking activity. */
    void stop();

    /** @brief Resets hit progress while keeping the tracked elements. */
    void reset();

    /** @brief Resumes tracking activity. */
    void resume();

    /** @brief Pauses tracking activity. */
    void pause();

    /** @brief Clears all tracked elements and state. */
    void clear();

    /** @brief Returns true if tracking is currently active. */
    bool isActive() const;

    /** @brief Returns true if all tracked elements have been hit. */
    bool isDone() const;

    /**
     * @brief Records a hit for the given element value.
     * @param toHit Element value to mark as struck.
     * @return Outcome indicating whether the hit struck an element, repeated a struck element, or completed all elements.
     */
    HitResult hit(const T& toHit);

    /** @brief Returns all elements that have been marked as struck. */
    std::vector<T> struck() const;

    /** @brief Returns all elements that have not yet been marked as struck. */
    std::vector<T> remaining() const;

private:
    // Appends elements and updates internal index structures.
    void doAddElements(std::vector<T> toAdd);

    // Resets stored elements, hit flags, slots, and counts.
    void clearData();

    // Updates isDone_ based on current hit progress.
    void updateDone();

private:
    // True while tracking is active.
    bool isActive_{ false };

    // True when all elements have been hit.
    bool isDone_{ false };

    // Sequence of tracked elements.
    std::vector<T> elements_;

    // Hit state per element index in elements_.
    std::vector<bool> struck_;

    // Maps each element value to its occurrence positions and next index.
    std::unordered_map<T, Slot> slots_;

    // Total number of struck elements.
    size_t struckCount_{ 0 };
};

#include "HitTracker.inl"