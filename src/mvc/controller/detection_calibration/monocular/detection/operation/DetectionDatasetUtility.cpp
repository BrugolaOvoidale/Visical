#include "DetectionDatasetUtility.hpp"
#include <execution>
#include <calibration/Board.hpp>
#include <gui_elements/progress_reporter/ProgressReporter.hpp>


TaskResult DetectionDatasetUtility::saveImages(
    const std::string& path,
    const std::map<DetectionMap::Id, std::shared_ptr<DetectionResult>>& results,
    std::shared_ptr<ProgressReporter> reporter)
{
    const size_t totalImages = results.size();

    std::atomic<bool> success{ true };
    std::atomic<size_t> done{ 0 };
    std::mutex errMutex;
    std::vector<Log> errors;

    std::for_each(std::execution::par, results.begin(), results.end(),
        [&](const DetectionMap::Entry& kv)
        {
            if (reporter && reporter->IsCancelled())
                return;                       // skip remaining work

            size_t current = done++;

            const std::string fileName = std::format("image_{:02d}", current) + ".png";

            try
            {
                kv.second
                    ->evaluatedBoard()
                    ->object()
                    ->image()
                    .write(path + "/" + fileName);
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
                const size_t doneReport = current + 1;

                reporter->Report(
                    static_cast<int>(doneReport),
                    wxString::Format("Saved %zu / %zu", doneReport, totalImages)
                );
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
