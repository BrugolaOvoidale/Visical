#pragma once
#include <vector>
#include <opencv2/core/matx.hpp>
#include <evaluator/PluginDebugResult.hpp>


/**
 * @brief Container for debug information regarding rig connectivity.
 */
class ConnectivityCheckDebug : public PluginDebugResult
{
public:
	/**
	 * @brief Represents a connection edge between two cameras in the rig graph.
	 */
	struct Edge
	{
		// First camera ID connected by this edge.
		std::string camA;

		// Second camera ID connected by this edge.
		std::string camB;

		// Number of shared frame sets between camA and camB.
		size_t sharedFrameSets = 0;

		// True if sharedFrameSets is at least minSharedFrameSets.
		bool active = false;

		// True if part of the maximum spanning tree or forest.
		bool inTree = false;

		// True if removing this edge disconnects the graph.
		bool isBridge = false;

		// True if sharedFrameSets is at least kTargetSharedFrameSets.
		bool meetsCriteria = false;
	};

	/**
	 * @brief Constructs the debug report for a connectivity check.
	 * @param components Connected components expressed as lists of camera IDs.
	 * @param bottleneckShared Shared frame set count on the bottleneck edge, or 0 if disconnected.
	 * @param bottleneckA First camera ID of the bottleneck edge.
	 * @param bottleneckB Second camera ID of the bottleneck edge.
	 * @param status Summary status string for the connectivity check.
	 * @param edges List of evaluated camera-to-camera edges.
	 */
	ConnectivityCheckDebug(
		std::vector<std::vector<std::string>> components = {},
		size_t bottleneckShared = 0,
		std::string bottleneckA = {},
		std::string bottleneckB = {},
		std::string status = {},
		std::vector<Edge> edges = {})
		: edges_(std::move(edges)),
		components_(std::move(components)),
		bottleneckShared_(bottleneckShared),
		bottleneckA_(std::move(bottleneckA)),
		bottleneckB_(std::move(bottleneckB)),
		status_(std::move(status))
	{
	}

	~ConnectivityCheckDebug() = default;


	/** @brief Returns the list of evaluated edges. */
	const std::vector<Edge>& edges() const { return edges_; }

	/** @brief Returns the list of connected components with camera IDs per component. */
	const std::vector<std::vector<std::string>>& components() const { return components_; }

	/** @brief Returns the shared frame set count of the bottleneck edge, or 0 if not connected. */
	size_t bottleneckShared() const { return bottleneckShared_; }

	/** @brief Returns the first camera ID of the bottleneck edge. */
	const std::string& bottleneckA() const { return bottleneckA_; }

	/** @brief Returns the second camera ID of the bottleneck edge. */
	const std::string& bottleneckB() const { return bottleneckB_; }

	/** @brief Returns the connectivity check status string. */
	const std::string& status() const { return status_; }

private:
	std::vector<Edge> edges_;

	std::vector<std::vector<std::string>> components_;

	size_t bottleneckShared_{ 0 };

	std::string bottleneckA_;

	std::string bottleneckB_;

	std::string status_;
};