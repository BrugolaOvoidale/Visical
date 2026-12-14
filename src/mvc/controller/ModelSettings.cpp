#include "ModelSettings.hpp"


ModelSettings::ModelSettings(const std::string& parametersPath)
	: parametersPath_(parametersPath)
{
}

//////////////////////////////////////////////////////////////

void ModelSettings::setParametersPath(const std::string& parametersPath)
{
	parametersPath_ = parametersPath;
}

const std::string& ModelSettings::getParametersPath() const
{
	return parametersPath_;
}
