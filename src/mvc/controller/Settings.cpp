#include "Settings.hpp"


Settings::Settings(
	const std::string& moduleDir,
	const std::string& settingsFile)
	: moduleDir_(moduleDir),
	settingsFile_(settingsFile)
{
}

//////////////////////////////////////////////////////////////

const std::string& Settings::directory()
{
	static const std::string dir = "config";

	return dir;
}

const std::string& Settings::moduleDirectory() const
{
	return moduleDir_;
}

std::string Settings::settingsPath() const
{
	return directory() +
		PATH_SEP +
		moduleDirectory() +
		PATH_SEP +
		settingsFile();
}

const std::string& Settings::settingsFile() const
{
	return settingsFile_;
}
