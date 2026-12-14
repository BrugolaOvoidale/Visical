#include "OverexposureCheckPanel.hpp"
#include <numeric>
#include <algorithm>
#include <execution>
#include <wx/sizer.h>
#include <ImageConverter.hpp>
#include <cv/CvContour.hpp>
#include <cv/CvPainter.hpp>
#include <calibration/Board.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include <gui_elements/image_panel/PixelEvent.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/OverexposureCheck/OverexposureCheckDebug.hpp>


OverexposureCheckPanel::OverexposureCheckPanel(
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

void OverexposureCheckPanel::SetData(
	const std::shared_ptr<Board>& board,
	const std::shared_ptr<OverexposureCheckDebug>& debug)
{
	m_board = board;

	m_debug = debug;

	Render();
}

void OverexposureCheckPanel::ClearData()
{
    m_board.reset();

    m_debug.reset();

    Render();
}

void OverexposureCheckPanel::Render()
{
    if (!m_debug)
    {
        if (!m_board)
        {
            m_imagePanel->ClearDisplay();
        }
        else
        {
            m_imagePanel->SetImage(ImageConverter::toWx(m_board->image()));
        }

        return;
    }

    CvImage debugImg = m_board->image().toBGR();

    if (!m_board)
    {
        m_imagePanel->SetImage(ImageConverter::toWx(debugImg));

        return;
    }


    const CvRegion& boardRegion = m_debug->boardRegion();
    const CvRegion& overexpRegion = m_debug->overexposedRegion();

    const std::vector<cv::Point>& overexpPts = overexpRegion.points();


    CvPainter painter({ 0, 255, 0 });

    painter.drawContour(
        debugImg,
        m_board->boardContour()
    );

    painter.setColour({ 0, 0, 255 })
        .drawPoints(
            debugImg,
            overexpPts
        );

    m_imagePanel->SetImage(ImageConverter::toWx(debugImg));
}

//////////////////////////////////////

void OverexposureCheckPanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    m_imagePanel = new ImagePanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_DOUBLE);
    m_imagePanel->SetBackgroundColour(*wxWHITE);
    m_imagePanel->Bind(GUI_CTRL_HOVER_PIXEL, &OverexposureCheckPanel::OnPixelTooltip, this);

    vBox->Add(m_imagePanel, 1, wxEXPAND | wxALL, 0);

    SetSizer(vBox);
}

std::optional<wxString> OverexposureCheckPanel::BuildPixelTooltip(const wxPoint& pixel)
{
    if (!m_board || !m_debug)
        return std::nullopt;


    const CvRegion& boardRegion = m_debug->boardRegion();
    const CvRegion& overexpRegion = m_debug->overexposedRegion();
    const CvImage& image = m_board->image();
    const double boardArea = m_debug->boardArea();
    const double areaOverexp = m_debug->overexposedArea();
    const double currRatio = areaOverexp > 0.0 ? areaOverexp / boardArea : 0.0;

    uchar grayValue;
    if (image.channels() == 1)
    {
        grayValue = image.mat().at<uchar>(pixel.y, pixel.x);
    }
    else
    {
        const cv::Vec3b cvPixel = image.mat().at<cv::Vec3b>(pixel.y, pixel.x);

        grayValue = CvPainter::BGRtoGrayScale({ cvPixel[0], cvPixel[1], cvPixel[2] });
    }

    std::atomic<bool> ptFound{ false };
    std::optional<wxString> tip;

    const auto& overexpPts = overexpRegion.points();

    std::for_each(std::execution::par, overexpPts.begin(), overexpPts.end(),
        [&](const cv::Point& p)
        {
            if (ptFound.load())
                return;

            if (p.x != pixel.x || p.y != pixel.y)
                return;

            ptFound.store(true);

            tip = wxString::Format(
                "(X ; Y) %d, %d\n"
                "Value: %d\n"
                "*** OVEREXPOSED ***\n"
                "Plate area: %.1f\n"
                "Overexp area: %.1f\n"
                "Ratio: %.2f",
                p.x, p.y,
                grayValue,
                boardArea,
                areaOverexp,
                currRatio
            );

            return;
        }
    );

    if (ptFound.load())
        return tip;

    const auto& boardPts = boardRegion.points();

    std::for_each(std::execution::par, boardPts.begin(), boardPts.end(),
        [&](const cv::Point& p)
        {
            if (ptFound.load())
                return;

            if (p.x != pixel.x || p.y != pixel.y)
                return;

            ptFound.store(true);

            tip = wxString::Format(
                "(X ; Y) %d, %d\n"
                "Value: %d\n"
                "Plate area: %.1f\n"
                "Overexp area: %.1f\n"
                "Ratio: %.2f",
                p.x, p.y,
                grayValue,
                boardArea,
                areaOverexp,
                currRatio
            );

            return;
        }
    );

    return tip;
}

void OverexposureCheckPanel::OnPixelTooltip(const PixelEvent& event)
{
    std::optional<wxString> tooltip = BuildPixelTooltip(event.GetPixel());

    if (tooltip.has_value())
        m_imagePanel->SetPixelToolTip(tooltip.value());
    else
        m_imagePanel->UnsetPixelToolTip();
}