#pragma once
#include <message_bus/MessageDispatcherProxy.hpp>
#include <parameter/ParameterOwner.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>


/**
 * @brief Manages the configuration of the board geometry.
 * 
 * This class acts as a high-level controller for detection parameters.
 * It inherits from ParameterOwner to integrate with the application's parameters system.
 */
class BoardGeometryModel :	public MessageDispatcherProxy,
							public ParameterOwner,
							public std::enable_shared_from_this<BoardGeometryModel>
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	~BoardGeometryModel() = default;


	//-----------------------------------------------------------------------------
	// Construction from factories
	//-----------------------------------------------------------------------------

	/** @brief Initializes the model as a self-contained module. */
	static std::shared_ptr<BoardGeometryModel> create(const SharedObject<BoardGeometryConfiguration>& boardGeometry);


	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		const std::string& value
	) override;

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		int value
	) override;

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		double value
	) override;

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		bool value
	) override;

	TaskResult setParameter(
		const std::string& paramId,
		const std::string& categoryId,
		const std::variant<std::monostate, std::string, int, double, bool>& value
	) override;

	TaskResult setParameters(const std::vector<DTO>& params) override;

	TaskResult resetParameter(
		const std::string& paramId,
		const std::string& categoryId
	) override;

	TaskResult resetDirtyParameters() override;

	/** @brief Returns the underlying board geometry object. */
	const SharedObject<BoardGeometryConfiguration>& boardGeometry() const;

	/** @brief */
	std::vector<std::shared_ptr<ParameterInfo>> getPatternParameters() const;

	/** @brief */
	std::vector<std::shared_ptr<ParameterInfo>> getBoardGeometryParameters() const;

private:
	// Private constructor for self-contained creation.
	BoardGeometryModel(const SharedObject<BoardGeometryConfiguration>& boardGeometry);

	// Internal initialization logic.
	void init();

	// Sets up the internal SharedObject<CameraIntrinsics state.
	void buildBoardGeometry();

	// Sets up the internal SharedObject<CameraIntrinsics state.
	void patternTypeChanged();

	// Implementation of ParameterOwner interface for shared access.
	std::shared_ptr<const ParameterOwner> getSharedParameterOwner() const override;

private:
	// Managed camera intrinsics component.
	SharedObject<BoardGeometryConfiguration> boardGeometry_;

	// Controls recompute of camera intrinsics if parameters are beign setted in batch
	bool paramsBatchUpdating_{ false };

	// An ArUco pattern type will force the size to 1x1.
	// This field keep record of the value before it was ArUco,
	// so we can revert it back.
	std::optional<cv::Size> preArucoSize_;
};