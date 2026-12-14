#pragma once
#include <atomic>
#include <memory>
#include <wx/string.h>


// Forward declarations
class wxWindow;
class wxProgressDialog;


/**
 * @brief Simple progress reporter that can be called from any thread.
 *
 * Allows to report progress or pulse the dialog while keeping
 * UI updates safely routed to the main thread.
 */
class ProgressReporter : public std::enable_shared_from_this<ProgressReporter>
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~ProgressReporter() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    static std::shared_ptr<ProgressReporter> create(
        wxWindow* parent,
        const wxString& title,
        const wxString& message,
        int maximum
    );


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Updates progress to a specific value and optional message.
     * @param value Current progress value.
     * @param message Optional updated status message.
     */
     // Call from worker threads. Safe.
    void Report(
        int value,
        const wxString& message = {}
    );

    /**
     * @brief Advances the progress dialog in indeterminate/pulse mode.
     * @param message Status message shown during the pulse.
     */
    void Pulse(const wxString& message);

    /** @brief Returns true if cancellation has been requested. */
    bool IsCancelled() const;

    /** @brief Marks the operation as cancelled. */
    void SetCancelled();

private:
    explicit ProgressReporter(
        wxWindow* parent,
        const wxString& title,
        const wxString& message,
        int maximum
    );

    ProgressReporter(const ProgressReporter& other);

    void DoReport(
        int value,
        const wxString& message
    );

private:
    wxProgressDialog* m_progressDlg;

    int m_maximum = 0;

    std::atomic<bool> m_cancelled;
};