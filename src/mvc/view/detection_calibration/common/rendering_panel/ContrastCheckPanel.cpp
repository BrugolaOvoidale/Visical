#include "ContrastCheckPanel.hpp"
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
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/ContrastCheck/ContrastCheckDebug.hpp>


ContrastCheckPanel::ContrastCheckPanel(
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

void ContrastCheckPanel::SetData(
	const std::shared_ptr<Board>& board,
	const std::shared_ptr<ContrastCheckDebug>& debug)
{
	m_board = board;

	m_debug = debug;

	Render();
}

void ContrastCheckPanel::ClearData()
{
    m_board.reset();

    m_debug.reset();

    Render();
}

void ContrastCheckPanel::Render()
{
    if (!m_board)
    {
        m_imagePanel->ClearDisplay();

        return;
    }

    if (!m_debug)
    {
        m_imagePanel->SetImage(ImageConverter::toWx(m_board->image()));

        return;
    }


    const std::vector<std::vector<CvContour>>& dilatedMarks = m_debug->dilatedMarks();
    const std::vector<ContrastCheckDebug::Mark>& marks = m_debug->marks();
    const size_t n = dilatedMarks.size();

    CvImage debugImg(
        CvRegion::fromContours(dilatedMarks, true).toMask(m_board->image().size())
    );
    debugImg = debugImg.toBGR();

    std::vector<size_t> compIdx(n);
    std::iota(compIdx.begin(), compIdx.end(), 0);

    std::for_each(std::execution::par, compIdx.begin(), compIdx.end(),
        [&](size_t i)
        {
            const ContrastCheckDebug::Mark& mark = marks[i];

            std::optional<CvPainter::Colour> markColour;
            switch (mark.severity())
            {
            case EvaluationSeverity::FAILED:
                markColour = { 0, 0, 255 };
                break;

            case EvaluationSeverity::CRITICAL:
                markColour = { 0, 165, 255 };
                break;

            case EvaluationSeverity::WARNING:
                markColour = { 0, 255, 255 };
                break;

            default:
                markColour = std::nullopt;
                break;
            }

            if (markColour.has_value())
            {
                // disjoint regions
                CvPainter(markColour.value())
                    .drawPoints(
                        debugImg,
                        CvRegion::fromContours(dilatedMarks[i], true).points()
                    );
            }
        }
    );

    m_imagePanel->SetImage(ImageConverter::toWx(debugImg));
}

//////////////////////////////////////

void ContrastCheckPanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    m_imagePanel = new ImagePanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_DOUBLE);
    m_imagePanel->SetBackgroundColour(*wxWHITE);
    m_imagePanel->Bind(GUI_CTRL_HOVER_PIXEL, &ContrastCheckPanel::OnPixelTooltip, this);

    vBox->Add(m_imagePanel, 1, wxEXPAND | wxALL, 0);

    SetSizer(vBox);
}

std::optional<wxString> ContrastCheckPanel::BuildPixelTooltip(const wxPoint& pixel)
{
    if (!m_board || !m_debug)
        return std::nullopt;


    const std::vector<std::vector<CvContour>>& dilatedMarks = m_debug->dilatedMarks();
    const std::vector<ContrastCheckDebug::Mark>& marks = m_debug->marks();
    const CvImage& image = m_board->image();
    const size_t n = dilatedMarks.size();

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

    std::vector<CvRegion> connectedComponents;
    connectedComponents.reserve(n);

    for (const auto& vec : dilatedMarks)
    {
        connectedComponents.push_back(CvRegion::fromContours(vec, true));
    }

    std::atomic<bool> ptFound{ false };
    std::optional<wxString> tip;

    std::vector<size_t> compIdx(n);
    std::iota(compIdx.begin(), compIdx.end(), 0);

    std::for_each(std::execution::par, compIdx.begin(), compIdx.end(),
        [&](size_t i)
        {
            const ContrastCheckDebug::Mark& mark = marks[i];
            const std::vector<cv::Point>& markPts = connectedComponents[i].points();

            for (const auto& p : markPts)
            {
                if (ptFound.load())
                    break;

                if (p.x != pixel.x || p.y != pixel.y)
                    continue;

                ptFound.store(true);

                tip = wxString::Format(
                    "(X ; Y) %d, %d\n"
                    "Value: %d\n"
                    "--- Mark #%zu ---\n"
                    "Score: %.2f%%\n"
                    "Range: %.2f\n",
                    p.x, p.y,
                    grayValue,
                    i,
                    mark.score(), mark.range()
                );

                break;
            }
        }
    );

    return tip;
}

void ContrastCheckPanel::OnPixelTooltip(const PixelEvent& event)
{
    std::optional<wxString> tooltip = BuildPixelTooltip(event.GetPixel());

    if (tooltip.has_value())
        m_imagePanel->SetPixelToolTip(tooltip.value());
    else
        m_imagePanel->UnsetPixelToolTip();
}