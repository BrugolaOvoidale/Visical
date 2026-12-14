#include "TiltCheckDebug.hpp"


TiltCheckDebug::TiltCheckDebug(
	std::vector<BoardEntry> entries,
	double slantSc,
	double panSc)
	: boardEntries_(std::move(entries)),
	slantScore_(slantSc),
	panScore_(panSc)
{
}

////////////////////////////////

const std::vector<TiltCheckDebug::BoardEntry>& TiltCheckDebug::entries() const
{
	return boardEntries_;
}

double TiltCheckDebug::slantScore() const
{
	return slantScore_;
}

double TiltCheckDebug::panScore() const
{
	return panScore_;
}