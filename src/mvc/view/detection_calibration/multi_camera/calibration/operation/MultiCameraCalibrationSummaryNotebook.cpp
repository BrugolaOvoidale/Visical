#include "MultiCameraCalibrationSummaryNotebook.hpp"
#include "MultiCameraCalibrationSummaryPanel.hpp"
#include <wx/notebook.h>


MultiCameraCalibrationSummaryNotebook::MultiCameraCalibrationSummaryNotebook(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: MarkedNotebook(parent, winid, pos, size, style, name)
{
	BuildUI();
}

/////////////////////////////////////////////

void MultiCameraCalibrationSummaryNotebook::SetCameras(const std::vector<wxString>& cameras)
{
    RemoveAllPages();

    m_pages.clear();

    for (size_t i = 0 ; i < cameras.size() ; ++i)
    {
        const wxString& currCamId = cameras.at(i);

        MultiCameraCalibrationSummaryPanel* page = new MultiCameraCalibrationSummaryPanel(m_notebook);

        AddPage(
            page,
            currCamId,
            i == 0
        );

        m_pages.emplace(currCamId, page);
    }
}

MultiCameraCalibrationSummaryPanel* MultiCameraCalibrationSummaryNotebook::GetCameraPage(const wxString& cameraId)
{
    if (!m_pages.contains(cameraId))
        return nullptr;

    return m_pages.at(cameraId);
}

std::vector<MultiCameraCalibrationSummaryPanel*> MultiCameraCalibrationSummaryNotebook::GetAllCameraPages()
{
    std::vector<MultiCameraCalibrationSummaryPanel*> pages;
    pages.reserve(m_pages.size());

    for (const auto& [_, p] : m_pages) pages.push_back(p);

    return pages;
}

void MultiCameraCalibrationSummaryNotebook::BuildUI()
{
}
