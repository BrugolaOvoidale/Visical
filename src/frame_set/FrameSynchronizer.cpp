#include "FrameSynchronizer.hpp"
#include <cv/CvImage.hpp>
#include <camera/ICameraProxy.hpp>
#include "FrameSynchronizerMessages.hpp"


FrameSynchronizer::FrameSynchronizer(std::chrono::nanoseconds tolerance)
	: tolerance_(tolerance)
{
	buffer_ = Buffer<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>>(
		std::make_shared<TimeWindowPolicy<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>>>(
			std::chrono::seconds(1),
			[](const std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>& s) { return s->metadata().referenceTimestamp(); }
		)
	);

	worker_.start();
}

//////////////////////////////////////////////////////////////////////////////

void FrameSynchronizer::setTolerance(std::chrono::nanoseconds tolerance)
{
	tolerance_.store(tolerance);
}

std::chrono::nanoseconds FrameSynchronizer::getTolerance() const
{
	return tolerance_.load();
}

void FrameSynchronizer::start(std::vector<ICameraProxy> cameras)
{
	if (isRunning_.exchange(true))
		return;

	if (cameras.size() < 2)
		throw std::invalid_argument("There must be at least 2 cameras");

	cameras_ = std::move(cameras);

	worker_.enqueueTask(&FrameSynchronizer::run, this);
}

void FrameSynchronizer::stop()
{
	if (!isRunning_.exchange(false))
		return;
}

Buffer<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>> FrameSynchronizer::buffer() const
{
	return buffer_;
}

void FrameSynchronizer::clearBuffer()
{
	buffer_.clear();
}

//////////////////////////////////////////////////////////////////////////////

void FrameSynchronizer::run()
{
	while (isRunning_.load())
	{
		const std::unordered_map<std::string, std::vector<std::shared_ptr<const CvImage>>> buffers = peakBuffers();

		if (!allNonEmpty(buffers))
		{
			continue;
		}

		const std::chrono::steady_clock::time_point reference = pickReferenceTimepoint(buffers);

		std::unordered_map<std::string, std::shared_ptr<const CvImage>> matched;
		matched.reserve(cameras_.size());
		bool complete = true;

		for (const auto& [camId, b] : buffers)
		{
			std::shared_ptr<const CvImage> frame = findClosestWithinTolerance(b, reference);

			if (!frame)
			{
				complete = false;
				break;
			}

			matched[camId] = frame;
		}

		if (complete)
		{
			lastReference_ = reference;

			std::shared_ptr<FrameSet<SyncedFrameSetMetadata>> set = std::make_shared<FrameSet<SyncedFrameSetMetadata>>(reference, std::move(matched));

			buffer_.push(set);

			publish(MessageBodyP<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>>(MSG_FRAME_SET_READY, std::move(set)));
		}
	}
}

std::unordered_map<std::string, std::vector<std::shared_ptr<const CvImage>>> FrameSynchronizer::peakBuffers() const
{
	std::unordered_map<std::string, std::vector<std::shared_ptr<const CvImage>>> buffers;
	buffers.reserve(cameras_.size());

	std::chrono::steady_clock::time_point cutoff = lastReference_ - tolerance_.load();

	for (const auto& cam : cameras_)
	{
		std::vector<std::shared_ptr<const CvImage>> buffer = cam.getFramesBuffer();

		auto first = std::find_if(
			buffer.begin(), buffer.end(),
			[cutoff](const std::shared_ptr<const CvImage>& f) { return f->steadyTimepoint() >= cutoff; }
		);

		buffers[cam.serial()] = { first, buffer.end() };
	}

	return buffers;
}

bool FrameSynchronizer::allNonEmpty(const std::unordered_map<std::string, std::vector<std::shared_ptr<const CvImage>>>& buffers) const
{
	for (const auto& b : buffers) if (b.second.empty()) return false;

	return true;
}

std::chrono::steady_clock::time_point FrameSynchronizer::pickReferenceTimepoint(const std::unordered_map<std::string, std::vector<std::shared_ptr<const CvImage>>>& buffers) const
{
	std::chrono::steady_clock::time_point ref = buffers.begin()->second.back()->steadyTimepoint();

	for (const auto& b : buffers) ref = std::min(ref, b.second.back()->steadyTimepoint());

	return ref;
}

std::shared_ptr<const CvImage> FrameSynchronizer::findClosestWithinTolerance(
	const std::vector<std::shared_ptr<const CvImage>>& frames,
	std::chrono::steady_clock::time_point reference) const
{
	if (frames.empty()) return nullptr;

	auto abs_delta = [reference](const std::shared_ptr<const CvImage>& f)
		{
			return f->steadyTimepoint() > reference ? f->steadyTimepoint() - reference : reference - f->steadyTimepoint();
		};

	// First frame with timestamp >= reference.
	auto it = std::lower_bound(
		frames.begin(), frames.end(), reference,
		[](const std::shared_ptr<const CvImage>& f, std::chrono::steady_clock::time_point t) { return f->steadyTimepoint() < t; });

	std::shared_ptr<const CvImage> best;

	if (it != frames.end())
	{
		best = *it;		// nearest neighbor >= reference
	}
	if (it != frames.begin())
	{
		const std::shared_ptr<const CvImage>& prev = *std::prev(it); // nearest neighbor < reference
		if (!best || abs_delta(prev) < abs_delta(best))
		{
			best = prev;
		}
		// Deterministic tie-break on exact equal deltas: prefer the
		// earlier frame, so results don't depend on floating scheduling
		// noise from one run to the next.
		else if (best && abs_delta(prev) == abs_delta(best) &&
			prev->steadyTimepoint() < best->steadyTimepoint())
		{
			best = prev;
		}
	}

	if (best && abs_delta(best) <= tolerance_.load())
	{
		return best;
	}

	return nullptr;   // nothing in this buffer is close enough
}
