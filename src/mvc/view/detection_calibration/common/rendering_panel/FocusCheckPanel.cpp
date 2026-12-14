#include "FocusCheckPanel.hpp"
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
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/FocusCheck/FocusCheckDebug.hpp>


FocusCheckPanel::FocusCheckPanel(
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

void FocusCheckPanel::SetData(
	const std::shared_ptr<Board>& board,
	const std::shared_ptr<FocusCheckDebug>& debug)
{
	m_board = board;

	m_debug = debug;

	Render();
}

void FocusCheckPanel::ClearData()
{
    m_board.reset();

    m_debug.reset();

    Render();
}

void FocusCheckPanel::Render()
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

    CvImage debugImg = m_debug->edgeImage().scaleImageMax().toBGR();

    if (!m_board)
    {
        m_imagePanel->SetImage(ImageConverter::toWx(debugImg));

        return;
    }


    const std::vector<FocusCheckDebug::Mark>& marks = m_debug->marks();
    const std::vector<CvContour>& marksContours = m_board->marksContours();
    const size_t n = marksContours.size();

    std::vector<size_t> compIdx(n);
    std::iota(compIdx.begin(), compIdx.end(), 0);

    std::for_each(std::execution::par, compIdx.begin(), compIdx.end(),
        [&](size_t i)
        {
            const FocusCheckDebug::Mark& mark = marks[i];
            const std::vector<cv::Point2f>& markPts = marksContours[i].points();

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

            case EvaluationSeverity::OK:
                markColour = { 180, 255, 180 };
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
                        CvRegion::fromContours({ marksContours[i] }, false).points()
                    );
            }
        }
    );

    m_imagePanel->SetImage(ImageConverter::toWx(debugImg));
}

//////////////////////////////////////

void FocusCheckPanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    m_imagePanel = new ImagePanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_DOUBLE);
    m_imagePanel->SetBackgroundColour(*wxWHITE);
    m_imagePanel->Bind(GUI_CTRL_HOVER_PIXEL, &FocusCheckPanel::OnPixelTooltip, this);

    vBox->Add(m_imagePanel, 1, wxEXPAND | wxALL, 0);

    SetSizer(vBox);
}

std::optional<wxString> FocusCheckPanel::BuildPixelTooltip(const wxPoint& pixel)
{
    if (!m_board || !m_debug)
        return std::nullopt;


    const double contrast = m_debug->contrast();
    const std::vector<FocusCheckDebug::Mark>& marks = m_debug->marks();
    const std::vector<CvContour>& marksContours = m_board->marksContours();
    const size_t n = marksContours.size();

    std::vector<CvContour> connectedContours;
    connectedContours.reserve(n);

    for (const auto& m : marksContours)
    {
        connectedContours.push_back(m);
    }

    std::vector<CvRegion> connectedComponents;
    connectedComponents.reserve(n);

    for (const auto& m : connectedContours)
    {
        connectedComponents.push_back(CvRegion::fromContours({ m }, true));
    }

    std::atomic<bool> ptFound{ false };
    std::optional<wxString> tip;

    std::vector<size_t> compIdx(n);
    std::iota(compIdx.begin(), compIdx.end(), 0);

    std::for_each(std::execution::par, compIdx.begin(), compIdx.end(),
        [&](size_t i)
        {
            const FocusCheckDebug::Mark& mark = marks[i];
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
                    "Mean Gradient: %.2f\n"
                    "Normalized Gradient: %.2f\n"
                    "--- Global ---\n"
                    "Contrast: %.2f",
                    p.x, p.y,
                    i,
                    mark.score(),
                    mark.meanGradient(),
                    mark.normalizedGradient(),
                    contrast
                );

                break;
            }
        }
    );

    return tip;
}

void FocusCheckPanel::OnPixelTooltip(const PixelEvent& event)
{
    std::optional<wxString> tooltip = BuildPixelTooltip(event.GetPixel());

    if (tooltip.has_value())
        m_imagePanel->SetPixelToolTip(tooltip.value());
    else
        m_imagePanel->UnsetPixelToolTip();
}