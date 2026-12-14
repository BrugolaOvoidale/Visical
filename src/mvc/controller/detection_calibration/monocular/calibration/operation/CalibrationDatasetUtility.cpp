#include "CalibrationDatasetUtility.hpp"
#include <execution>
#include <calibration/Board.hpp>


TaskResult CalibrationDatasetUtility::saveImages(
    const std::string& path,
    const std::map<DetectionMap::Id, std::shared_ptr<DetectionResult>>& results)
{
    try
    {
        std::atomic<size_t> counter{ 0 };

        std::for_each(std::execution::par, results.begin(), results.end(),
            [&](const DetectionMap::Entry& kv)
            {
                size_t i = counter++;
                const std::string fileName = std::format("image_{:02d}", i) + ".png";

                kv.second
                    ->evaluatedBoard()
                    ->object()
                    ->image()
                    .write(path + "/" + fileName);
            }
        );
    }
    catch (const std::exception& ex)
    {
        return { false, Log(ex.what(), Log::Level::ERR) };
    }
    catch (...)
    {
        return { false, Log("Unknown exception", Log::Level::ERR)};
    }

    return true;
}
