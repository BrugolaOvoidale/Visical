#include "BoardRenderer.hpp"
#include <cv/CvPainter.hpp>
#include <calibration/Board.hpp>


static void drawBoardContour(
    CvImage& image,
    const Board& board,
    CvPainter& painter)
{
    painter.setColour({ 0, 255, 0 }).drawContour(image, board.boardContour());
}

static void drawMarksContour(
    CvImage& image,
    const Board& board,
    CvPainter& painter)
{
    painter.setColour({ 255, 255, 0 });

    const std::vector<CvContour>& marksContours = board.marksContours();

    for (const auto& m : marksContours)
    {
        painter.drawContour(image, m);
    }
}

static void drawAxisLabel(
    cv::Mat& mat,
    const std::string& text,
    const cv::Point2f& origin,
    const cv::Point2f& tip,
    const cv::Scalar& color)
{
    static constexpr int font = cv::FONT_HERSHEY_SIMPLEX;
    static constexpr double fontScale = 0.6;
    static constexpr int thickness = 2;

    cv::Point2f dir = tip - origin;
    float length = std::sqrt(dir.dot(dir));

    if (length > 0.0f)
        dir /= length; // normalize

    float offset = 20.0f; // distance beyond arrow tip
    cv::Point2f textPos = tip + dir * offset;

    cv::putText(mat,
        text,
        textPos,
        font,
        fontScale,
        color,
        thickness);
};

static void drawAxes(
    CvImage& image,
    const Board& board)
{
    std::vector<cv::Point> intAxes2D;
    {
        const std::vector<cv::Point2f>& axes2D = board.axes();
        intAxes2D.reserve(axes2D.size());

        for (const auto& p : axes2D)
        {
            intAxes2D.emplace_back(
                static_cast<int>(std::round(p.x)),
                static_cast<int>(std::round(p.y))
            );
        }
    }

    cv::Mat cvMat = image.mat();

    if (intAxes2D.size() >= 4)
    {
        cv::arrowedLine(cvMat, intAxes2D[0], intAxes2D[1], { 0, 0, 255 }, 2);
        cv::arrowedLine(cvMat, intAxes2D[0], intAxes2D[2], { 0, 255, 0 }, 2);
        cv::arrowedLine(cvMat, intAxes2D[0], intAxes2D[3], { 255, 0, 0 }, 2);

        drawAxisLabel(cvMat, "X", intAxes2D[0], intAxes2D[1], { 0, 0, 255 });
        drawAxisLabel(cvMat, "Y", intAxes2D[0], intAxes2D[2], { 0, 255, 0 });
        drawAxisLabel(cvMat, "Z", intAxes2D[0], intAxes2D[3], { 255, 0, 0 });
    }
}

//////////////////////////////

CvImage BoardRenderer::render(
	const Board& board,
	const DrawOptions& options)
{
    CvImage bgrImg = board.image().toBGR();


    CvPainter painter;

    //
    if (options.drawBoard && board.isDetected())
    {
        drawBoardContour(bgrImg, board, painter);
    }

    //
    if (options.drawMarks && board.isDetected())
    {
        drawMarksContour(bgrImg, board, painter);
    }

    //
    if (options.drawWCS && board.hasPose())
    {
        drawAxes(bgrImg, board);
    }

    return bgrImg;
}
