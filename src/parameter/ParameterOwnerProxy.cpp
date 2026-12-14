#include "ParameterOwnerProxy.hpp"


ParameterOwnerProxy::ParameterOwnerProxy(const std::shared_ptr<ParameterOwner>& pOwner)
{
    if (!pOwner)
        throw std::invalid_argument("pOwner is nullptr");

    pOwner_ = pOwner;
}

///////////////////////////////////////////////////////////////////////////////////////

std::shared_ptr<ParameterOwnerInfo> ParameterOwnerProxy::getParameterOwnerView() const
{
    return pOwner_->getParameterOwnerView();
}

TaskResult ParameterOwnerProxy::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    const std::string& value)
{
    return pOwner_->setParameter(paramId, categoryId, value);
}

TaskResult ParameterOwnerProxy::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    int value)
{
    return pOwner_->setParameter(paramId, categoryId, value);
}

TaskResult ParameterOwnerProxy::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    double value)
{
    return pOwner_->setParameter(paramId, categoryId, value);
}

TaskResult ParameterOwnerProxy::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    bool value)
{
    return pOwner_->setParameter(paramId, categoryId, value);
}

TaskResult ParameterOwnerProxy::executeCommand(
    const std::string& paramId,
    const std::string& categoryId)
{
    return pOwner_->executeCommand(paramId, categoryId);
}

TaskResult ParameterOwnerProxy::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    const std::variant<std::monostate, std::string, int, double, bool>& value)
{
    return pOwner_->setParameter(paramId, categoryId, value);
}

TaskResult ParameterOwnerProxy::setParameters(const std::vector<ParameterOwner::DTO>& params)
{
    return pOwner_->setParameters(params);
}

TaskResult ParameterOwnerProxy::setParameters(const std::vector<std::shared_ptr<ParameterInfo>>& params)
{
    return pOwner_->setParameters(params);
}

void ParameterOwnerProxy::saveParameters()
{
    return pOwner_->saveParameters();
}

TaskResult ParameterOwnerProxy::resetParameter(
    const std::string& paramId,
    const std::string& categoryId)
{
    return pOwner_->resetParameter(paramId, categoryId);
}

TaskResult ParameterOwnerProxy::resetDirtyParameters()
{
    return pOwner_->resetDirtyParameters();
}

bool ParameterOwnerProxy::isParameterDirty(
    const std::string& paramId,
    const std::string& categoryId) const
{
    return pOwner_->isParameterDirty(paramId, categoryId);
}

std::shared_ptr<ParameterInfo> ParameterOwnerProxy::getParameter(
    const std::string& paramId,
    const std::string& categoryId,
    bool required) const
{
    return pOwner_->getParameter(paramId, categoryId, required);
}

std::vector<std::shared_ptr<ParameterInfo>> ParameterOwnerProxy::getFilteredParams(
    const std::optional<std::string>& category,
    std::optional<VisibilityLevel> visibility,
    bool inAlphabeticalOrder) const
{
    return pOwner_->getFilteredParams(category, visibility, inAlphabeticalOrder);
}

std::shared_ptr<ParameterInfo> ParameterOwnerProxy::getDefaultParameter(
    const std::string& paramId,
    const std::string& categoryId,
    bool required) const
{
    return pOwner_->getDefaultParameter(paramId, categoryId, required);
}

std::vector<std::shared_ptr<ParameterInfo>> ParameterOwnerProxy::getDefaultFilteredParams(
    const std::optional<std::string>& category,
    std::optional<VisibilityLevel> visibility,
    bool inAlphabeticalOrder) const
{
    return pOwner_->getDefaultFilteredParams(category, visibility, inAlphabeticalOrder);
}

std::vector<ParamKey> ParameterOwnerProxy::getDirtyParams() const
{
    return pOwner_->getDirtyParams();
}

std::vector<std::string> ParameterOwnerProxy::getAllCategories() const
{
    return pOwner_->getAllCategories();
}

std::vector<VisibilityLevel> ParameterOwnerProxy::getAllVisibilityLevels() const
{
    return pOwner_->getAllVisibilityLevels();
}
