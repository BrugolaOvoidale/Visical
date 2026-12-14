#pragma once
#include <vector>
#include <opencv2/core/matx.hpp>
#include <evaluator/PluginDebugResult.hpp>


/**
 * @brief Container for debug information regarding rig pose diversity.
 */
class PoseDiversityCheckDebug : public PluginDebugResult
{
public:
	struct PairTilt
	{
		struct Entry
		{
			// Identifier of the camera in the pair.
			std::string cameraId;

			// Median tilt angle in degrees observed for this camera.
			double medianTiltDeg;
		};

		// Diversity score computed for the camera pair.
		double score = 0.0;

		// Total number of shared frame sets between both cameras.
		size_t sharedFrameSets = 0;

		// Number of shared frame sets that meet usability criteria.
		size_t usableFrameSets = 0;

		// Spread of pose variations along the minor axis.
		double minorSpread = 0.0;

		// Spread of pose variations along the major axis.
		double majorSpread = 0.0;

		// Principal direction vector of greatest pose variation.
		cv::Vec3d majorAxis = 0.0;

		// Status label describing evaluation outcome for the pair.
		std::string status;

		// First camera entry in the pair.
		Entry A;

		// Second camera entry in the pair.
		Entry B;
	};

	/**
	 * @brief Constructs the debug report.
	 * @param pairTilt List of pairwise tilt debug records.
	 */
	PoseDiversityCheckDebug(std::vector<PairTilt> pairTilt = {})
		: pairTilt_(std::move(pairTilt))
	{
	}

	~PoseDiversityCheckDebug() = default;


	/**
	 * @brief Retrieves the list of pairwise tilt debug records.
	 * @return Constant reference to the stored pair tilt entries.
	 */
	const std::vector<PairTilt>& pairs() const { return pairTilt_; }

private:
	// Stored pairwise tilt debug records for the rig.
	std::vector<PairTilt> pairTilt_;
};