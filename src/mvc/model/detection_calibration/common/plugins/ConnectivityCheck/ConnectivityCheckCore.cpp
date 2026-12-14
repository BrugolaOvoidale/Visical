#include "ConnectivityCheckCore.hpp"
#include <numeric>
#include <mvc/model/detection_calibration/common/plugins/MultiCameraHelpers.hpp>


struct DisjointSet
{
    explicit DisjointSet(size_t n) : parent(n) { std::iota(parent.begin(), parent.end(), 0); }

    int find(int x)
    {
        while (parent[x] != x)
            x = parent[x] = parent[parent[x]];

        return x;
    }

    bool unite(int a, int b)
    {
        a = find(a);
        b = find(b);

        if (a == b)
            return false;

        parent[a] = b;

        return true;
    }

    std::vector<int> parent;

};

// Number of components using only edges that satisfy 'use'
template <typename Pred>
size_t countComponents(size_t nodes,
    const std::vector<ConnectivityCheckDebug::Edge>& edges,
    const std::unordered_map<std::string, int>& idx,
    Pred use)
{
    DisjointSet ds(nodes);
    size_t comps = nodes;
    for (size_t i = 0; i < edges.size(); ++i)
    {
        if (use(i) && ds.unite(idx.at(edges[i].camA), idx.at(edges[i].camB)))
            --comps;
    }

    return comps;
}

/////////////////////////////////////////////////////////////

void ConnectivityCheckCore::Parameters::validate(const Parameters& params)
{
    if (params.minSharedFrameSets == 0)
        throw std::runtime_error("minSharedFrameSets must be greater than 0");

    if (params.minSharedFrameSets > params.targetSharedFrameSets)
        throw std::runtime_error("minSharedFrameSets must be lesser or equal than targetSharedFrameSets");
}


/////////////////////////////////////////////////////////////

ConnectivityCheckCore::Result ConnectivityCheckCore::compute(
    const std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>>& sharedObs,
    const std::vector<std::string>& camList,
    const Parameters& params)
{
    // 1. Check input
    if (sharedObs.empty())
        throw std::invalid_argument("sharedObs is empty");

    if (camList.empty())
        throw std::invalid_argument("camList is empty");

    if (camList.size() < 2)
        throw std::invalid_argument("At least 2 cameras are required");

    std::unordered_map<std::string, int> idx;
    for (size_t i = 0; i < camList.size(); ++i)
    {
        idx[camList[i]] = static_cast<int>(i);
    }

    // 2. Build edges
    std::vector<ConnectivityCheckDebug::Edge> edges;
    for (const auto& [key, obs] : sharedObs)
    {
        ConnectivityCheckDebug::Edge e;
        e.camA = key.first;
        e.camB = key.second;
        e.sharedFrameSets = obs.size();
        e.active = e.sharedFrameSets >= params.minSharedFrameSets;
        e.meetsCriteria = e.sharedFrameSets >= params.targetSharedFrameSets;

        edges.push_back(std::move(e));
    }

    // 3. Connected components (active edges only)
    std::vector<std::vector<std::string>> components;
    {
        DisjointSet ds(camList.size());
        for (const auto& e : edges)
        {
            if (e.active)
                ds.unite(idx[e.camA], idx[e.camB]);
        }

        std::map<int, std::vector<std::string>> groups;
        for (const auto& cam : camList)
        {
            groups[ds.find(idx[cam])].push_back(cam);
        }

        for (auto& [root, members] : groups)
        {
            components.push_back(std::move(members));
        }
    }

    const bool connected = components.size() == 1;

    // 4. Max spanning tree (Kruskal, strongest edges first) -> bottleneck
    size_t bottleneckShared = 0;
    std::string bottleneckA;
    std::string bottleneckB;
    {
        std::vector<size_t> order;
        for (size_t i = 0; i < edges.size(); ++i)
        {
            if (edges[i].active)
                order.push_back(i);
        }

        std::sort(
            order.begin(), order.end(),
            [&](size_t a, size_t b){ return edges[a].sharedFrameSets > edges[b].sharedFrameSets; }
        );

        DisjointSet ds(camList.size());
        size_t bottleneck = std::numeric_limits<size_t>::max();
        size_t bottleneckEdge = 0;
        for (size_t i : order)
        {
            if (ds.unite(idx[edges[i].camA], idx[edges[i].camB]))
            {
                edges[i].inTree = true;
                if (edges[i].sharedFrameSets < bottleneck)
                {
                    bottleneck = edges[i].sharedFrameSets;
                    bottleneckEdge = i;
                }
            }
        }

        if (connected)
        {
            bottleneckShared = bottleneck;
            bottleneckA = edges[bottleneckEdge].camA;
            bottleneckB = edges[bottleneckEdge].camB;
        }
    }

    // 5. Bridges: tree edges whose removal disconnects the graph (informational)
    if (connected)
    {
        for (size_t i = 0; i < edges.size(); ++i)
        {
            if (!edges[i].inTree)
                continue;

            const size_t comps = countComponents(
                camList.size(), edges, idx,
                [&](size_t j) { return edges[j].active && j != i; }
            );

            edges[i].isBridge = comps > 1;
        }
    }

    // 6. Score
    double quality = 0.0;
    std::string status;
    if (!connected)
    {
        status = "Rig is not connected: " +
            std::to_string(components.size()) +
            " disjoint camera groups";
    }
    else
    {
        quality = std::clamp(
            static_cast<double>(bottleneckShared) / params.targetSharedFrameSets,
            0.0, 1.0) * 100.0;
        
        status = "Ok";
    }

    return ConnectivityCheckCore::Result(
        quality,
        ConnectivityCheckDebug(
            std::move(components),
            bottleneckShared,
            std::move(bottleneckA),
            std::move(bottleneckB),
            std::move(status),
            std::move(edges)
        )
    );
}
