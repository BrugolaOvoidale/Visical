#pragma once
#include <message_bus/MessageDispatcherProxy.hpp>
#include <parameter/ParameterOwner.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include <shared_object/SharedObject.hpp>
#include "../common/Rig.hpp"


// Forward declarations
class CameraIntrinsicsBuilder;
template <typename T> class MessageP;


/**
 * @brief Manages the configuration and state of the camera setup and its intrinsics.
 * 
 * This class acts as a high-level controller for the camera intrinsics in the rig.
 */
class SetupModel :	public MessageDispatcherProxy,
					public ParameterOwner,
					public std::enable_shared_from_this<SetupModel>
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	~SetupModel() = default;


	//-----------------------------------------------------------------------------
	// Construction from factories
	//-----------------------------------------------------------------------------

	/** @brief Initializes the model. */
	static std::shared_ptr<SetupModel> create(const SharedObject<Rig>& rig);


	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

	/** @brief Sets the cameras inside the underlying rig object. */
	void setRig(
		const std::string& referenceCameraId,
		const std::vector<std::string>& camerasIds
	);

	/** @brief Returns the underlying rig object. */
	const SharedObject<Rig>& getRig() const;

	/** @brief Sets the default camera intrinsics mode. */
	void setCameraIntrinsicsMode(CameraIntrinsics::Mode mode);

	/** @brief Returns the default camera intrinsics mode. */
	CameraIntrinsics::Mode getCameraIntrinsicsMode() const;

	/** @brief Returns underlying CameraIntrinsics builder object for this camera. */
	std::shared_ptr<CameraIntrinsicsBuilder> getBuilder(const std::string& cameraId);

	/** @brief Returns all the underlying CameraIntrinsics builder objects. */
	std::vector<std::shared_ptr<CameraIntrinsicsBuilder>> getAllBuilders();

private:
	// Private constructor for self-contained creation.
	SetupModel(const SharedObject<Rig>& rig);

	// Internal initialization logic.
	void init();

	// Implementation of ParameterOwner interface for shared access.
	std::shared_ptr<const ParameterOwner> getSharedParameterOwner() const override;

	//-----------------------------------------------------------------------------
	// Models messages
	//-----------------------------------------------------------------------------

	//
	void builtCameraIntrinsics(const MessageP<CameraIntrinsics>& message);
	void onBuiltCameraIntrinsics(const MessageP<CameraIntrinsics>& message);

private:
	mutable std::shared_mutex mutex_;

	// Managed Rig component.
	SharedObject<Rig> rig_;

	CameraIntrinsics::Mode cameraIntrinsicsMode_{ CameraIntrinsics::Mode::AUTOMATIC };

	std::unordered_map<std::string, std::shared_ptr<CameraIntrinsicsBuilder>> models_;

	// Controls recompute of camera intrinsics if parameters are beign setted in batch
	bool paramsBatchUpdating_{ false };
};