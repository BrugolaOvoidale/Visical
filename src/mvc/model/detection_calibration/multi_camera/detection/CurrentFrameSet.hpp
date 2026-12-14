#pragma once
#include <memory>
#include <mutex>
#include <string>


// Forward declarations
class FrameSetMetadata;


/** @brief Metadata of the frame set currently being detected (thread-safe holder). */
class CurrentFrameSet
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CurrentFrameSet(std::shared_ptr<FrameSetMetadata> metadata = nullptr);

    ~CurrentFrameSet();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void set(std::shared_ptr<FrameSetMetadata> metadata);

    std::shared_ptr<FrameSetMetadata> get() const;

    /** @brief Id for log messages; safe when no frame set is active. */
    std::string describe() const;

private:
    mutable std::mutex mutex_;
    std::shared_ptr<FrameSetMetadata> metadata_;
};
