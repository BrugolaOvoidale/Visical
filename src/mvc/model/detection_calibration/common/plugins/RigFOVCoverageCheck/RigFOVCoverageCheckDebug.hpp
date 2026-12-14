#pragma once
#include <evaluator/PluginDebugResult.hpp>
#include <cv/CvImage.hpp>
#include <frame_set/FrameSet.hpp>
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckCore.hpp>


/**
 * @brief Container for debug information regarding Rig Field Of View (FOV) coverage.
 */
class RigFOVCoverageCheckDebug : public PluginDebugResult
{
public:
	/**
	 * @brief Coverage summary for a pair of cameras in the rig.
	 */
	struct PairCoverage
	{
		/**
		 * @brief Per-camera coverage entry within a camera pair.
		 */
		struct Entry {
			// Identifier of the camera.
			std::string cameraId;

			// FOV coverage evaluation result for this camera.
			FOVCoverageCheckCore::Result coverage;
		};

		// Pairwise overlap or coverage score.
		double score = 0.0;

		// If sharedFrameSets is more or equal than the minimum required shared frame-sets
		bool bootstrapped = false;

		// Number of shared frame sets observed across both cameras.
		size_t sharedFrameSets = 0;

		// Status label or message describing the pair check.
		std::string status;

		// First camera entry in the pair.
		Entry A;

		// Second camera entry in the pair.
		Entry B;
	};

	/**
	 * @brief Constructs the debug report.
	 * @param pairCoverage List of pair coverages.
	 */
	RigFOVCoverageCheckDebug(std::vector<PairCoverage> pairCoverage = {})
		: pairCoverage_(std::move(pairCoverage))
	{
	}

	~RigFOVCoverageCheckDebug() = default;


	/**
	 * @brief Retrieves the List of pair coverages
	 */
	const std::vector<PairCoverage>& pairs() const { return pairCoverage_; }

private:
	//
	std::vector<PairCoverage> pairCoverage_;
};