#pragma once
#include <atomic>
#include <optional>


/**
 * @brief Thread-safe scoped activity flag using RAII.
 *
 * Tracks whether an activity is currently in progress via an atomic boolean
 * and exposes a movable scope guard that resets the flag on destruction.
 */
class ActivityFlag
{
public:
    /**
     * @brief RAII guard that holds ownership of an active flag state.
     *
     * Resets the associated atomic flag back to false when destroyed or
     * reassigned unless ownership has been moved away.
     */
    class Scope
    {
    public:
        //-------------------------------------------------------------------------
        // Constructor/Destructor
        //-------------------------------------------------------------------------

        /**
         * @brief Constructs a scope guard bound to an atomic flag.
         * @param f Atomic flag whose active state is managed by this scope.
         */
        explicit Scope(std::atomic<bool>& f);

        /** @brief Move constructor. Transfers ownership of the scoped task. */
        Scope(Scope&& other) noexcept;

        Scope(const Scope&) = delete;

        /** @brief Destructor. Releases the flag if still owned. */
        ~Scope();

        //-------------------------------------------------------------------------
        // Class operators
        //-------------------------------------------------------------------------

        // Move assignment.
        Scope& operator=(Scope&& other) noexcept;

        Scope& operator=(const Scope&) = delete;

    private:
        // Releases ownership and resets the flag to false if currently held.
        void release() noexcept;

    private:
        // nullptr -> owns nothing. Prevents the destructor from sending redundant false flag.
        std::atomic<bool>* f_;
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /** @brief Default constructor. Initializes the flag as inactive. */
    ActivityFlag() = default;

    ~ActivityFlag() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Attempts to acquire an active scope guard.
     * @return A Scope object if the flag was inactive, or std::nullopt if already active.
     */
    [[nodiscard]] std::optional<Scope> tryScope();

    /** @brief Returns true if the flag is currently active. */
    bool active() const;

private:
    // Atomic state indicating whether an activity is currently running.
    std::atomic<bool> flag_{ false };
};