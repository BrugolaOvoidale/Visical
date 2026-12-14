#include "ProgressReporter.hpp"
#include <wx/progdlg.h>
#include <wx/app.h>


ProgressReporter::ProgressReporter(
    wxWindow* parent,
    const wxString& title,
    const wxString& message,
    int maximum)
    : m_cancelled(false),
    m_maximum(maximum)
{
    const int actualMaximum = maximum > 0 ? maximum : 100;

    const int style = wxPD_APP_MODAL
        | wxPD_AUTO_HIDE
        | wxPD_CAN_ABORT
        | wxPD_ELAPSED_TIME
        | (maximum > 0 ? wxPD_SMOOTH : 0);

    m_progressDlg = new wxProgressDialog(title, message, actualMaximum, parent, style);
}

ProgressReporter::ProgressReporter(const ProgressReporter& other)
    : m_cancelled(other.m_cancelled.load()),
    m_progressDlg(other.m_progressDlg)
{
}

///////////////////////////////////

std::shared_ptr<ProgressReporter> ProgressReporter::create(
    wxWindow* parent,
    const wxString& title,
    const wxString& message,
    int maximum)
{
    struct Enabler : public ProgressReporter
    {
        Enabler(
            wxWindow* parent,
            const wxString& title,
            const wxString& message,
            int maximum)
            : ProgressReporter(parent, title, message, maximum) { }
    };

    return std::make_shared<Enabler>(parent,
        title,
        message,
        maximum
    );
}

///////////////////////////////////

void ProgressReporter::Report(
    int value,
    const wxString& message)
{
    if (m_cancelled.load())
        return;
    
    std::shared_ptr<ProgressReporter> shared_self = shared_from_this();

    wxTheApp->CallAfter([shared_self, value, message]() { shared_self->DoReport(value, message); });
}

void ProgressReporter::Pulse(const wxString& message)
{
    Report(-1, message); // -1 means Pulse
}

bool ProgressReporter::IsCancelled() const
{
    return m_cancelled.load();
}

void ProgressReporter::SetCancelled()
{
    m_cancelled.store(true);
}

///////////////////////////////////

void ProgressReporter::DoReport(
    int value,
    const wxString& message)
{
    if (IsCancelled())
        return;

    if (value >= 0 && m_maximum > 0 && value > m_progressDlg->GetRange())
    {
        wxFAIL_MSG("Progress value exceeds maximum");
        value = m_progressDlg->GetRange();
    }

    const bool cont =
        value < 0 ?
        m_progressDlg->Pulse(message) :
        m_progressDlg->Update(value, message);

    if (!cont)
        SetCancelled();   // worker checks IsCancelled() and bails out
}
