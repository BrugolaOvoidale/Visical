#pragma once
#include <message_bus/MessageDispatcherProxy.hpp>
#include <parameter/ParameterOwner.hpp>


// Forward declarations
class CameraIntrinsics;


/**
 * @brief This class acts as a builder for camera intrinsics, supporting
 * different operational modes (Automatic, Guided, Free).
 */
class CameraIntrinsicsBuilder :	public MessageDispatcherProxy,
								public ParameterOwner,
								public std::enable_shared_from_this<CameraIntrinsicsBuilder>
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	~CameraIntrinsicsBuilder() = default;


	//-----------------------------------------------------------------------------
	// Construction from factories
	//-----------------------------------------------------------------------------

	/** @brief Initializes the model as a self-contained module. */
	static std::shared_ptr<CameraIntrinsicsBuilder> create();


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

	TaskResult setParameters(const std::vector<std::shared_ptr<ParameterInfo>>& params) override;

	TaskResult resetParameter(
		const std::string& paramId,
		const std::string& categoryId
	) override;

	TaskResult resetDirtyParameters() override;

	/**
	 * @brief Switches camera intrinsics to automatic mode.
	 * See CamIntrinsics::automatic() for more details.
	 */
	TaskResult automaticMode();

	/**
	 * @brief Switches camera intrinsics to from hardware mode.
	 * See CamIntrinsics::fromHardware() for more details.
	 */
	TaskResult fromHardwareMode();

	/**
	 * @brief Switches camera intrinsics to free mode.
	 * See CamIntrinsics::free() for more details.
	 */
	TaskResult freeMode();

	/**
	 * @brief Returns the managed CameraIntrinsics.
	 */
	CameraIntrinsics getCameraIntrinsics() const;

private:
	// Private constructor for self-contained creation.
	CameraIntrinsicsBuilder();

	// Internal initialization logic.
	void init();

	// Build and dispatch a new CameraIntrinsics object.
	void buildCamIntrinsics();

	// Implementation of ParameterOwner interface for shared access.
	std::shared_ptr<const ParameterOwner> getSharedParameterOwner() const override;

private:
	// Managed CameraIntrinsics component.
	std::unique_ptr<CameraIntrinsics> cameraIntrinsics_;

	// Controls recompute of camera intrinsics if parameters are beign setted in batch
	bool paramsBatchUpdating_{ false };
};