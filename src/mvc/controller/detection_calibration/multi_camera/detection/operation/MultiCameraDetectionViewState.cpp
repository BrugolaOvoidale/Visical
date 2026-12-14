#include "MultiCameraDetectionViewState.hpp"


void MultiCameraDetectionViewState::UnsetCurrentRenderedId()
{
	if (m_renderedId.has_value() && m_liveId.has_value() &&
		m_renderedId.value() == m_liveId.value())
	{
		m_liveId.reset();
	}

	m_renderedId.reset();
}

void MultiCameraDetectionViewState::SetCurrentRenderedId(std::uint64_t id)
{
	m_renderedId = id;
}

std::optional<std::uint64_t> MultiCameraDetectionViewState::GetCurrentRenderedId() const
{
	return m_renderedId;
}

void MultiCameraDetectionViewState::UnsetCurrentLiveFrame()
{
	if (m_renderedId.has_value() && m_liveId.has_value() &&
		m_renderedId.value() == m_liveId.value())
	{
		m_renderedId.reset();
	}

	m_liveId.reset();
}

void MultiCameraDetectionViewState::SetCurrentLiveId(std::uint64_t id)
{
	m_liveId = id;
}

std::optional<std::uint64_t> MultiCameraDetectionViewState::GetCurrentLiveId() const
{
	return m_liveId;
}