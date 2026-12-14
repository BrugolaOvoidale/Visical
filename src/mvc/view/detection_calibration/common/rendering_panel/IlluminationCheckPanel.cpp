#include "IlluminationCheckPanel.hpp"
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
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/IlluminationCheck/IlluminationCheckDebug.hpp>


IlluminationCheckPanel::IlluminationCheckPanel(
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

void IlluminationCheckPanel::SetData(
	const std::shared_ptr<Board>& board,
	const std::shared_ptr<IlluminationCheckDebug>& debug)
{
	m_board = board;

	m_debug = debug;

	Render();
}

void IlluminationCheckPanel::ClearData()
{
    m_board.reset();

    m_debug.reset();

    Render();
}

void IlluminationCheckPanel::Render()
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
    const std::vector<IlluminationCheckDebug::Mark>& marks = m_debug->marks();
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
            const IlluminationCheckDebug::Mark& mark = marks[i];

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

void IlluminationCheckPanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    m_imagePanel = new ImagePanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_DOUBLE);
    m_imagePanel->SetBackgroundColour(*wxWHITE);
    m_imagePanel->Bind(GUI_CTRL_HOVER_PIXEL, &IlluminationCheckPanel::OnPixelTooltip, this);

    vBox->Add(m_imagePanel, 1, wxEXPAND | wxALL, 0);

    SetSizer(vBox);
}

std::optional<wxString> IlluminationCheckPanel::BuildPixelTooltip(const wxPoint& pixel)
{
    if (!m_board || !m_debug)
        return std::nullopt;


    const double mean = m_debug->mean();
    const double stdDev = m_debug->stdDev();
    const std::vector<std::vector<CvContour>>& dilatedMarks = m_debug->dilatedMarks();
    const std::vector<IlluminationCheckDebug::Mark>& marks = m_debug->marks();
    const size_t n = dilatedMarks.size();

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
            const IlluminationCheckDebug::Mark& mark = marks[i];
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
                    "--- Mark #%zu ---\n"
                    "Score: %.2f%%\n"
                    "Max Gray Value: %.2f\n"
                    "Deviation: %.2f\n"
                    "--- Global ---\n"
                    "Mean: %.2f\n"
                    "StdDev: %.2f",
                    p.x, p.y,
                    i,
                    mark.score(),
                    mark.maxGrayValue(),
                    mark.deviation(),
                    mean, stdDev
                );

                break;
            }
        }
    );

    return tip;
}

void IlluminationCheckPanel::OnPixelTooltip(const PixelEvent& event)
{
    std::optional<wxString> tooltip = BuildPixelTooltip(event.GetPixel());

    if (tooltip.has_value())
        m_imagePanel->SetPixelToolTip(tooltip.value());
    else
        m_imagePanel->UnsetPixelToolTip();
}