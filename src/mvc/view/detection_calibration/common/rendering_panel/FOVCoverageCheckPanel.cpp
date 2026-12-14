#include "FOVCoverageCheckPanel.hpp"
#include <wx/sizer.h>
#include <ImageConverter.hpp>
#include <cv/CvPainter.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/plugins/BoardsFOVCoverageCheck/BoardsFOVCoverageCheck.hpp>


FOVCoverageCheckPanel::FOVCoverageCheckPanel(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: RenderingPanel(parent, winid, pos, size, style, name)
{
	BuildUI();
}

//////////////////////////////////////

void FOVCoverageCheckPanel::SetData(
	std::unique_ptr<CvImage> fullImage,
	std::shared_ptr<FOVCoverageCheckDebug> debug)
{
	m_fullImage = std::move(fullImage);

	m_debug = std::move(debug);

	Render();
}

void FOVCoverageCheckPanel::SetFullImage(std::unique_ptr<CvImage> fullImage)
{
	m_fullImage = std::move(fullImage);

	Render();
}

void FOVCoverageCheckPanel::SetDebug(std::shared_ptr<FOVCoverageCheckDebug> debug)
{
	m_debug = std::move(debug);

	Render();
}

void FOVCoverageCheckPanel::ClearData()
{
	m_fullImage.reset();

    m_debug.reset();

	Render();
}

void FOVCoverageCheckPanel::Render()
{
	if (!m_fullImage || !m_debug)
	{
		m_imagePanel->ClearDisplay();

		return;
	}

	CvImage debugImg = m_fullImage->toBGR();

	CvImage LUTHeatmap = m_debug->heatmap().scaleImageMax().bitwiseNot();

	CvPainter().applyLUT(LUTHeatmap).overlay(debugImg, LUTHeatmap, m_debug->borderMask());

	m_imagePanel->SetImage(ImageConverter::toWx(debugImg));
}

//////////////////////////////////////

void FOVCoverageCheckPanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

	m_imagePanel = new ImagePanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_DOUBLE);
	m_imagePanel->SetBackgroundColour(*wxWHITE);

    vBox->Add(m_imagePanel, 1, wxEXPAND | wxALL, 0);

	SetSizer(vBox);
}
