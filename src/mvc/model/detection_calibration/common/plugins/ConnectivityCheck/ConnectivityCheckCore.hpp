#pragma once
#include <calibration/Board.hpp>
#include "ConnectivityCheckDebug.hpp"
#include "../MultiCameraHelpers.hpp"


/**
 * @brief Computes a connectivity score and debug data based on how many shared frame
 * sets connect camera pairs relative to configured thresholds.
 * 
 * Models cameras as nodes and camera pairs with shared frame sets as weighted
 * edges, checks whether all cameras form a single connected component using
 * active edges, identifies the weakest link in a maximum spanning tree, and
 * computes a [0, 100] quality score from that bottleneck.
 *
 * Connectivity and graph analysis:
 *
 * - Edge construction: Each camera pair in sharedObs becomes an edge weighted
 *   by obs.size() (sharedFrameSets). Edges with sharedFrameSets greater than or
 *   equal to minSharedFrameSets are marked active; edges meeting
 *   targetSharedFrameSets are marked meetsCriteria.
 * - Connected components: A disjoint-set union over camList using only active
 *   edges groups cameras into components. The rig is considered connected only
 *   when there is a single component.
 * - Maximum spanning tree and bottleneck: Active edges are sorted by
 *   descending sharedFrameSets and added via Kruskal's algorithm to build a
 *   maximum spanning tree. When the rig is connected, bottleneckShared is the
 *   smallest sharedFrameSets weight among edges selected in the tree, identifying
 *   the weakest link (bottleneckA, bottleneckB) needed to keep the rig
 *   connected.
 * - Bridges: For a connected rig, each tree edge is tested by counting
 *   connected components without that edge; edges that split the graph into more
 *   than one component are marked isBridge for informational diagnostics.
 *
 * Scoring:
 *
 * - Disconnected rig (more than 1 component): quality is 0.0 and status reports
 *   the number of disjoint camera groups.
 * - Connected rig (1 component): the bottleneck edge weight is normalized
 *   against targetSharedFrameSets and clamped to [0, 100]:
 *
 *     quality = clamp(bottleneckShared / targetSharedFrameSets, 0.0, 1.0) * 100.0
 */
class ConnectivityCheckCore
{
public:
    static constexpr std::string_view DESCRIPTION{
        "Evaluates multi-camera connectivity and shared-observation overlap.\n\n"

        "Analysis:\n"
        "\t- Builds camera-pair edges weighted by sharedFrameSets; marks active\n"
        "\t  edges at minSharedFrameSets and target-meeting edges at targetSharedFrameSets.\n"
        "\t- Computes connected components over active edges; requires 1 component\n"
        "\t  for the rig to be connected.\n"
        "\t- Builds a maximum spanning tree (Kruskal, strongest edges first) over\n"
        "\t  active edges to find the weakest tree edge (bottleneckShared) and flags\n"
        "\t  graph bridges when connected.\n\n"

        "Score (clamped to [0, 100]):\n"
        "\t- Disconnected rig: quality = 0.0.\n"
        "\t- Connected rig:\n"
        "\t\tquality = clamp(bottleneckShared / targetSharedFrameSets, 0.0, 1.0) * 100.0\n"
    };

    /** @brief Plugin parameters */
    struct Parameters {

        /** @brief Default values for the plugin parameters */
        struct Defaults {
            static constexpr size_t minSharedFrameSets{ 5 };
            static constexpr size_t targetSharedFrameSets{ 20 };
        };

        /**
         * @brief Validates parameter values and constraints.
         * @param params Parameter set to validate.
         * @throws std::invalid_argument if any parameter is out of range or invalid.
         */
        static void validate(const Parameters& params);

        // Below this, an edge doesn't exist
        double minSharedFrameSets{ Defaults::minSharedFrameSets };

        // Weakest tree edge at/above this => 100
        double targetSharedFrameSets{ Defaults::targetSharedFrameSets };
    };

    /** @brief Result bag of the plugin */
    struct Result {
        double score = 0.0;
        ConnectivityCheckDebug debug;
    };

    /** @brief The actual algorithm, working on plain sets of frames */
    static Result compute(
        const std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>>& sharedObs,
        const std::vector<std::string>& camList,
        const Parameters& params
    );
};
