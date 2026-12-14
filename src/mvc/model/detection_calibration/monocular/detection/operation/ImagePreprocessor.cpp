#include "ImagePreprocessor.hpp"
#include "DetectionModelRegistry.hpp"


ImagePreprocessor::ImagePreprocessor(
    SettingsProvider provider,
    const std::shared_ptr<Logger>& logger)
    : MessageLogSink(logger), 
    provider_(std::move(provider))
{
}

ImagePreprocessor::~ImagePreprocessor() = default;

/////////////////////////////////////////////////

ImagePreprocessor::Settings ImagePreprocessor::readSettings(const ParameterOwner& parameters)
{
    ImagePreprocessor::Settings s;
    s.rotationDeg = parameters.getParameter("rotate", DetectionModelRegistry::CATEGORY_PRE_PROC, true)->getValue<int>();
    s.mirrorX = parameters.getParameter("mirror_x", DetectionModelRegistry::CATEGORY_PRE_PROC, true)->getValue<bool>();
    s.mirrorY = parameters.getParameter("mirror_y", DetectionModelRegistry::CATEGORY_PRE_PROC, true)->getValue<bool>();
    return s;
}

bool ImagePreprocessor::affectsOutput(const std::string& paramId)
{
    return paramId == "rotate" || paramId == "mirror_x" || paramId == "mirror_y";
}

CvImage ImagePreprocessor::apply(const CvImage& input) const
{
    const ImagePreprocessor::Settings s = provider_();

    if (s.isIdentity())
        return CvImage(input);

    CvImage out = input.clone();

    if (s.rotationDeg != 0)
    {
        try
        {
            out = out.rotate(static_cast<float>(s.rotationDeg));
        }
        catch (const std::exception& ex)
        {
            updateLogs({ ex.what(), Log::Level::ERR });
        }
    }

    if (s.mirrorX) out = out.mirror(CvImage::FlipAxis::X);
    if (s.mirrorY) out = out.mirror(CvImage::FlipAxis::Y);

    return out;
}
