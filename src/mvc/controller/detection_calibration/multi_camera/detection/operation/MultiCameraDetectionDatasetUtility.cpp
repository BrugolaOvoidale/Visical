#include "MultiCameraDetectionDatasetUtility.hpp"
#include <execution>
#include <set>
#include <filesystem>
#include <mvc/model/detection_calibration/multi_camera/detection/DetectionFrameSetResult.hpp>
#include <calibration/Board.hpp>
#include <gui_elements/progress_reporter/ProgressReporter.hpp>


TaskResult MultiCameraDetectionDatasetUtility::saveImages(
    const std::string& path,
    const std::map<EvaluatedFrameSetMap::Id, std::shared_ptr<EvaluatedFrameSet>>& results,
    std::shared_ptr<ProgressReporter> reporter)
{
    // 1. Snapshot into an indexable vector
    std::vector<std::pair<size_t, std::shared_ptr<EvaluatedFrameSet>>> items;
    items.reserve(results.size());
    size_t idx = 0;
    size_t totalImages = 0;
    for (const auto& [_, evalSet] : results)
    {
        items.emplace_back(idx++, evalSet);

        totalImages += evalSet->object()->frameSet().size();
    }

    // 2. Pre-create all camera directories once, single-threaded
    std::set<std::string> camIds;
    for (const auto& [_, evalSet] : items)
    {
        for (const auto& [camId, _] : evalSet->object()->frameSet())
        {
            camIds.insert(camId);
        }
    }

    for (const auto& camId : camIds)
    {
        std::filesystem::create_directories(std::filesystem::path(path) / camId);
    }

    // 3. Parallel fan-out, with thread-safe error aggregation
    std::atomic<bool> success{ true };
    std::atomic<size_t> done{ 0 };
    std::mutex errMutex;
    std::vector<Log> errors;

    std::for_each(std::execution::par, items.begin(), items.end(),
        [&](const auto& item)
        {
            if (reporter && reporter->IsCancelled())
                return;                       // skip remaining work

            const auto& [i, evalSet] = item;

            for (const auto& [camId, detRes] : evalSet->object()->frameSet())
            {
                const std::filesystem::path filePath = std::filesystem::path(path) /
                    camId /
                    (std::format("image_{:02d}", i) + ".png");

                try
                {
                    detRes->evaluatedBoard()->object()->image().write(filePath.string());
                }
                catch (const std::exception& ex)
                {
                    success = false;
                    std::lock_guard lock(errMutex);
                    errors.emplace_back(ex.what(), Log::Level::ERR);
                }
                catch (...)
                {
                    success = false;
                    std::lock_guard lock(errMutex);
                    errors.emplace_back("Unknown exception", Log::Level::ERR);
                }

                // Progress
                if (reporter)
                {
                    size_t current = ++done;
                    reporter->Report(
                        static_cast<int>(current),
                        wxString::Format("Saved %zu / %zu", current, totalImages)
                    );
                }
            }
        }
    );

    if (reporter && reporter->IsCancelled())
    {
        success = false;
        errors.emplace_back("Save canceled by user", Log::Level::WARNING);
    }

    return { success, std::move(errors) };
}
