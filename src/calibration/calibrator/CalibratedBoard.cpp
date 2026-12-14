#include "CalibratedBoard.hpp"
#include <stdexcept>
#include "../Board.hpp"
#include "CalibratedFrameSet.hpp"


CalibratedBoard::CalibratedBoard(
	const Board& board,
	Pose pose,
	double RMSerror,
	double maxError)
	: board_(board)
{
	if (!board.isDetected())
		throw std::invalid_argument("Cannot create a calibrated board with a non-detected board");

	pose_ = std::move(pose);
	RMSerror_ = RMSerror;
	maxError_ = maxError;
}

////////////////////////////////////////////////

const Board& CalibratedBoard::board() const
{
	return board_;
}

double CalibratedBoard::RMSerror() const
{
	return RMSerror_;
}

double CalibratedBoard::maxError() const
{
	return maxError_;
}

const Pose& CalibratedBoard::pose() const
{
	return pose_;
}
