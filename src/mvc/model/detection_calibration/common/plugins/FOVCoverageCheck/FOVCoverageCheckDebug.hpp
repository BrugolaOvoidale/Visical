#pragma once
#include <evaluator/PluginDebugResult.hpp>
#include <cv/CvImage.hpp>


/**
 * @brief Container for debug information regarding Field Of View (FOV) coverage.
 */
class FOVCoverageCheckDebug : public PluginDebugResult
{
public:
	/**
	 * @brief Constructs the debug report.
	 * @param heatmap Visualization of FOV coverage.
	 */
	FOVCoverageCheckDebug(
		CvImage heatmap,
		std::optional<CvRegion> borderMask = std::nullopt)
		: heatmap_(std::move(heatmap)),
		borderMask_(std::move(borderMask))
	{
	}

	~FOVCoverageCheckDebug() = default;

	/**
	 * @brief Retrieves the coverage heatmap.
	 */
	const CvImage& heatmap() const { return heatmap_; }

	/**
	 * @brief Retrieves the border mask.
	 */
	const std::optional<CvRegion>& borderMask() const { return borderMask_; }

private:
	// Visualization of FOV coverage.
	CvImage heatmap_;

	// Excluded border.
	std::optional<CvRegion> borderMask_;
};