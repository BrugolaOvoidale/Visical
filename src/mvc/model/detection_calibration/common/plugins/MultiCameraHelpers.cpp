#include "MultiCameraHelpers.hpp"
#include <calibration/Board.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionResult.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/DetectionFrameSetResult.hpp>


std::shared_ptr<Board> MultiCameraHelpers::detectedBoard(const std::shared_ptr<DetectionResult>& det)
{
    if (!det)
        return nullptr;
    const std::shared_ptr<EvaluatedBoard>& eb = det->evaluatedBoard();

    if (!eb)
        return nullptr;

    const std::shared_ptr<Board>& board = eb->object();

    return (board && board->isDetected()) ? board : nullptr;
}

std::vector<MultiCameraHelpers::PairKey> MultiCameraHelpers::resolveRequiredPairs(
    const std::set<std::string>& allCams,
    const std::map<PairKey, std::vector<SharedObs>>& sharedObs,
    size_t minSharedFrameSets)
{
    const auto normalize = [](PairKey k) {
        if (k.second < k.first)
            std::swap(k.first, k.second);
        return k;
        };

    std::set<PairKey> required;
    std::set<std::string> connected;

    for (const auto& [key, obs] : sharedObs)
    {
        if (obs.size() >= minSharedFrameSets)
        {
            required.insert(key);
            connected.insert(key.first);
            connected.insert(key.second);
        }
    }

    for (const auto& cam : allCams)
    {
        if (connected.count(cam))
            continue;

        for (const auto& other : allCams)
        {
            if (other != cam)
                required.insert(normalize({ cam, other }));
        }
    }

    return { required.begin(), required.end() };
}

void MultiCameraHelpers::collectSharedObservations(
    const std::vector<std::shared_ptr<DetectionFrameSetResult>>& frameSets,
    std::map<PairKey, std::vector<SharedObs>>& sharedObs,
    std::set<std::string>& allCams)
{
    for (const auto& fs : frameSets)
    {
        if (!fs)
            continue;

        std::map<std::string, std::shared_ptr<Board>> detected;
        for (const auto& [camId, det] : fs->frameSet())
        {
            allCams.insert(camId);

            if (auto board = detectedBoard(det))
                detected.emplace(camId, std::move(board));
        }

        if (detected.size() < 2)
            continue;

        for (auto a = detected.begin(); a != detected.end(); ++a)
        {
            for (auto b = std::next(a); b != detected.end(); ++b)
            {
                sharedObs[{a->first, b->first}].push_back({ a->second, b->second });
            }
        }
    }
}

void MultiCameraHelpers::collectSharedObservations(
    const std::map<FrameSetId, CalibratedFrameSet>& frameSets,
    std::map<PairKey, std::vector<SharedObs>>& sharedObs,
    std::set<std::string>& allCams,
    const std::unordered_map<CameraId, std::string>& cameraIdToString)
{
    for (const auto& [id, set] : frameSets)
    {
        std::unordered_map<CameraId, std::shared_ptr<Board>> detected;
        for (const auto& [camId, board] : set.frameSet())
        {
            const std::string& camIdStr = cameraIdToString.at(camId);

            allCams.insert(camIdStr);

            if (board.isDetected())
                detected.emplace(camId, std::make_shared<Board>(board));
        }

        if (detected.size() < 2)
            continue;

        for (auto a = detected.begin(); a != detected.end(); ++a)
        {
            for (auto b = std::next(a); b != detected.end(); ++b)
            {
                const std::string& camAStr = cameraIdToString.at(a->first);
                const std::string& camBStr = cameraIdToString.at(b->first);

                sharedObs[{camAStr, camBStr}].push_back({ a->second, b->second });
            }
        }
    }
}