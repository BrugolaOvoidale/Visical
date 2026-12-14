#include "DetectionPage.hpp"
#include <wx/notebook.h>
#include "setup/DetectionSetup.hpp"
#include "operation/DetectionOperation.hpp"


DetectionPage::DetectionPage(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : BaseView(this),
    MarkedNotebook(parent, winid, pos, size, style, name)
{
    BuildUI();
}

///////////////////////////////////////////////////////////////////////

DetectionSetup* DetectionPage::GetDetectionSetup() const
{
    return m_setupPage;
}

DetectionOperation* DetectionPage::GetDetectionOperation() const
{
    return m_operationPage;
}

void DetectionPage::SetImageSource(ImageSource src)
{
    m_imgSrc = src;

    switch (m_imgSrc)
    {
        case ImageSource::FILE:
            m_setupPage->FileMode();
            m_operationPage->SetImageSource(DetectionOperation::ImageSource::FILE);

            break;

        case ImageSource::CAMERA:
            m_setupPage->CameraMode();
            m_operationPage->SetImageSource(DetectionOperation::ImageSource::CAMERA);

            break;

        default:
            break;
    }

}

DetectionPage::ImageSource DetectionPage::GetImageSource() const
{
    return m_imgSrc;
}

//////////////////////////////////////////////////////////////////////////////////////

void DetectionPage::BuildUI()
{
    m_setupPage = new DetectionSetup(m_notebook);

    m_operationPage = new DetectionOperation(m_notebook);

    AddPage(m_setupPage, "Setup", true);

    AddPage(m_operationPage, "Operation");

    SetImageSource(ImageSource::FILE);
}
