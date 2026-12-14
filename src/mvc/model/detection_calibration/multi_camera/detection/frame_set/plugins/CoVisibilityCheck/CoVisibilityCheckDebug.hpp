#pragma once
#include <evaluator/PluginDebugResult.hpp>
#include <cv/CvContour.hpp>
#include <evaluator/EvaluationDefs.hpp>


/**
 * @brief Container for debug information regarding marks contrast.
 */
class CoVisibilityCheckDebug : public PluginDebugResult
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	/**
	 * @brief Constructs the debug report.
	 * @param coVisibilityCameras List of cameras that sees the board.
	 */
	CoVisibilityCheckDebug(std::vector<std::string> coVisibilityCameras = {});

	~CoVisibilityCheckDebug() = default;


	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

	/** @brief Returns the List of cameras that sees the board. */
	const std::vector<std::string>& coVisibilityCameras() const;

private:
	// List of cameras that sees the board.
	std::vector<std::string> coVisibilityCameras_;
};