#pragma once
#include "ParameterOwner.hpp"


/**
 * @brief Proxy providing controlled access onlt to the ParameterOwner instance.
 */
class ParameterOwnerProxy
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	ParameterOwnerProxy(const std::shared_ptr<ParameterOwner>& pOwner);

	~ParameterOwnerProxy() = default;


	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

	std::shared_ptr<ParameterOwnerInfo> getParameterOwnerView() const;

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		const std::string& value
	);

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		int value
	);

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		double value
	);

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		bool value
	);

	TaskResult executeCommand(
		const std::string& paramId,
		const std::string& categoryId
	);

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		const std::variant<std::monostate, std::string, int, double, bool>& value
	);

	TaskResult setParameters(const std::vector<ParameterOwner::DTO>& params);

	TaskResult setParameters(const std::vector<std::shared_ptr<ParameterInfo>>& params);

	void saveParameters();

	TaskResult resetParameter(
		const std::string& paramId,
		const std::string& categoryId
	);

	TaskResult resetDirtyParameters();

	bool isParameterDirty(
		const std::string& paramId,
		const std::string& categoryId
	) const;

	std::shared_ptr<ParameterInfo> getParameter(
		const std::string& paramId,
		const std::string& categoryId,
		bool required = false
	) const;

	std::vector<std::shared_ptr<ParameterInfo>> getFilteredParams(
		const std::optional<std::string>& category = std::nullopt,
		std::optional<VisibilityLevel> visibility = std::nullopt,
		bool inAlphabeticalOrder = false
	) const;


	std::shared_ptr<ParameterInfo> getDefaultParameter(
		const std::string& paramId,
		const std::string& categoryId,
		bool required = false
	) const;

	std::vector<std::shared_ptr<ParameterInfo>> getDefaultFilteredParams(
		const std::optional<std::string>& category = std::nullopt,
		std::optional<VisibilityLevel> visibility = std::nullopt,
		bool inAlphabeticalOrder = false
	) const;

	std::vector<ParamKey> getDirtyParams() const;

	std::vector<std::string> getAllCategories() const;

	std::vector<VisibilityLevel> getAllVisibilityLevels() const;

private:
	std::shared_ptr<ParameterOwner> pOwner_;
};
