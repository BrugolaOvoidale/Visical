#include "AravisGenICamRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>
#include <parameter/enum/ParameterEnum.hpp>
#include <arv.h>



const std::string& AravisGenICamRegistry::CATEGORY()
{
	static const std::string str{ "Aravis" };

	return str;
}

const std::string& AravisGenICamRegistry::CATEGORY_STREAM()
{
	static const std::string str{ CATEGORY() + Parameter::CATEGORY_SEP + "stream"};

	return str;
}

/////////////////////////////////////////////////////////////

AravisGenICamRegistry::AravisGenICamRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void AravisGenICamRegistry::registerAllParameters()
{
	static const std::string APPLIES_ON_CONNECT = " Changes take effect the next time the camera is connected.";

	// Frame retention
	{
		std::shared_ptr<ParameterInt> aParam = ParameterInt::create(
			"frame-retention",
			CATEGORY_STREAM(),
			AccessMode::READWRITE,
			VisibilityLevel::ADVANCED,
			200000,
			1,
			std::nullopt,
			1,
			"Frame retention",
			"µs",
			"Amount of time Aravis is waiting for frame completion after the "
			"last packet is received. A greater value will also increase the "
			"maximum frame latency in case of missing packets." +
			APPLIES_ON_CONNECT

		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Initial packet timeout
	{
		std::shared_ptr<ParameterInt> aParam = ParameterInt::create(
			"initial-packet-timeout",
			CATEGORY_STREAM(),
			AccessMode::READWRITE,
			VisibilityLevel::ADVANCED,
			1000,
			1,
			std::nullopt,
			1,
			"Initial packet timeout",
			"µs",
			"Delay before asking for a packet resend after the packet was "
			"detected missing for the first time. The reason for this delay "
			"is, depending on the network topology, stream packets are not "
			"always received in increasing id order. As the missing packet "
			"detection happens at each received packet, by verifying if each "
			"previous packet has been received, we could emit useless packet "
			"resend requests if they are not ordered." +
			APPLIES_ON_CONNECT
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Packet request ratio
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"packet-request-ratio",
			CATEGORY_STREAM(),
			AccessMode::READWRITE,
			VisibilityLevel::ADVANCED,
			0.25,
			0.0,
			2.0,
			0.01,
			"Packet request ratio",
			std::nullopt,
			"Maximum number of packet resend requests for a given frame, "
			"as a percentage of the number of packets per frame." +
			APPLIES_ON_CONNECT
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Packet resend
	{
		std::shared_ptr<ParameterEnum> aParam = ParameterEnum::create(
			"packet-resend",
			CATEGORY_STREAM(),
			AccessMode::READWRITE,
			VisibilityLevel::ADVANCED,
			{
				{ static_cast<int>(ARV_GV_STREAM_PACKET_RESEND_NEVER), "Never"  },
				{ static_cast<int>(ARV_GV_STREAM_PACKET_RESEND_ALWAYS), "Always" },
			},
			ARV_GV_STREAM_PACKET_RESEND_ALWAYS,
			"Packet resend",
			std::nullopt,
			"Packet resend policy. This only applies if the device supports "
			"packet resend." +
			APPLIES_ON_CONNECT
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Packet timeout
	{
		std::shared_ptr<ParameterInt> aParam = ParameterInt::create(
			"packet-timeout",
			CATEGORY_STREAM(),
			AccessMode::READWRITE,
			VisibilityLevel::ADVANCED,
			100000,
			1,
			std::nullopt,
			1,
			"Packet timeout",
			"µs",
			"Timeout while waiting for a packet after a resend request, "
			"before asking again." +
			APPLIES_ON_CONNECT
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Socket buffer
	{
		std::shared_ptr<ParameterEnum> aParam = ParameterEnum::create(
			"socket-buffer",
			CATEGORY_STREAM(),
			AccessMode::READWRITE,
			VisibilityLevel::ADVANCED,
			{
				{ static_cast<int>(ARV_GV_STREAM_SOCKET_BUFFER_FIXED), "Fixed",  },
				{ static_cast<int>(ARV_GV_STREAM_SOCKET_BUFFER_AUTO), "Auto" },
			},
			ARV_GV_STREAM_SOCKET_BUFFER_AUTO,
			"Socket buffer",
			std::nullopt,
			"Incoming socket buffer policy." +
			APPLIES_ON_CONNECT
			);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Socket buffer size
	{
		std::shared_ptr<ParameterInt> aParam = ParameterInt::create(
			"socket-buffer-size",
			CATEGORY_STREAM(),
			AccessMode::READWRITE,
			VisibilityLevel::ADVANCED,
			0,
			-1,
			std::nullopt,
			1,
			"Socket buffer size",
			"bytes",
			"Size in bytes of the incoming socket buffer. A greater value "
			"helps to lower the number of missing packets, at the expense "
			"of an increased memory usage. If the value is not strictly "
			"positive, this setting is ignored." +
			APPLIES_ON_CONNECT
		);

		registerParameter(
			aParam->getParameterView()
		);
	}
}
