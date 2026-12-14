#include "DetectorPool.hpp"


DetectorPool::DetectorPool(Factory factory)
    : factory_(std::move(factory))
{

}

DetectorPool::~DetectorPool() = default;

///////////////////////////////////////////

void DetectorPool::rebuild(const std::vector<std::string>& cameraIds)
{
    // Build outside the lock: creating models is slow and must not block readers.
    std::unordered_map<std::string, std::shared_ptr<DetectionModel>> fresh;
    fresh.reserve(cameraIds.size());

    for (const auto& id : cameraIds) fresh.emplace(id, factory_());

    std::unique_lock lock(mutex_);
    models_ = std::move(fresh);
}

bool DetectorPool::matches(const std::vector<std::string>& cameraIds) const
{
    std::shared_lock lock(mutex_);

    if (models_.size() != cameraIds.size())
        return false;

    for (const auto& id : cameraIds)
    {
        if (!models_.contains(id))
            return false;
    }

    return true;
}

std::shared_ptr<DetectionModel> DetectorPool::get(const std::string& cameraId) const
{
    std::shared_lock lock(mutex_);

    const auto it = models_.find(cameraId);

    return it != models_.end() ? it->second : nullptr;
}

std::shared_ptr<DetectionModel> DetectorPool::getBySource(SourceId sourceId) const
{
    std::shared_lock lock(mutex_);

    for (const auto& [_, model] : models_)
    {
        if (model->id() == sourceId)
            return model;
    }

    return nullptr;
}

std::optional<std::string> DetectorPool::cameraIdOf(SourceId sourceId) const
{
    std::shared_lock lock(mutex_);

    for (const auto& [camId, model] : models_)
    {
        if (model->id() == sourceId)
            return camId;
    }

    return std::nullopt;
}

std::vector<std::string> DetectorPool::cameraIds() const
{
    std::shared_lock lock(mutex_);

    std::vector<std::string> ids;
    ids.reserve(models_.size());

    for (const auto& [camId, _] : models_) ids.push_back(camId);

    return ids;
}

std::vector<std::shared_ptr<DetectionModel>> DetectorPool::all() const
{
    std::shared_lock lock(mutex_);

    std::vector<std::shared_ptr<DetectionModel>> models;
    models.reserve(models_.size());

    for (const auto& [_, model] : models_) models.push_back(model);

    return models;
}

size_t DetectorPool::size() const
{
    std::shared_lock lock(mutex_);
    return models_.size();
}

void DetectorPool::stopAll()
{
    for (const auto& model : all())
        model->stopSession();
}

void DetectorPool::endAll()
{
    for (const auto& model : all())
        model->endSession();
}
