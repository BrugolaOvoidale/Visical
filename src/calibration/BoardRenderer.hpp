#pragma once
#include <cv/CvImage.hpp>


// Forward declarations.
class Board;


/**
 * @brief Renders visual overlays for a Board onto an image.
 */
class BoardRenderer
{
public:
    //-------------------------------------------------------------------------
    // Types
    //-------------------------------------------------------------------------

    /**
     * @brief Configuration flags controlling which board elements are drawn.
     */
    struct DrawOptions {
        DrawOptions() : drawBoard(true), drawMarks(true), drawWCS(true) {}

        // Draws the board outline.
        bool drawBoard;

        // Draws detected marks on the board.
        bool drawMarks;

        // Draws the world coordinate system axes.
        bool drawWCS;
    };


    //-------------------------------------------------------------------------
    // Operations
    //-------------------------------------------------------------------------

    /**
     * @brief Renders a board onto a CvImage using the specified draw options.
     * @param board Board to render.
     * @param options Drawing options controlling visible elements.
     * @return Rendered image containing the requested board overlays.
     */
    static CvImage render(
        const Board& board,
        const DrawOptions& options = DrawOptions()
    );
};