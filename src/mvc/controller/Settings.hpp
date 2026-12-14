#pragma once
#include <string>


/**
 * @brief Abstract base class for managing module-specific configuration and model paths.
 *
 * This class provides a unified interface for resolving filesystem paths for settings
 * and model parameters. It uses the "Template Method" pattern, where derived classes
 * must implement the 'Impl' methods to provide module-specific naming conventions.
 */
class Settings
{
public:
    //-----------------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------------

    /** @brief Platform-independent path separator (defaults to "/"). */
    static inline const std::string PATH_SEP{ "/" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    Settings(
        const std::string& moduleDir,
        const std::string& settingsFile
    );

    /** @brief Virtual destructor to ensure proper cleanup of derived classes. */
    virtual ~Settings() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Retrieves the root configuration directory for the application.
     * @return A string representing the base config path.
     */
    static const std::string& directory();

    /**
     * @brief Interface for derived classes to provide their specific module directory.
     * @return Reference to a string containing the module directory name.
     */
    const std::string& moduleDirectory() const;

    /** @brief Constructs the full default path to the settings file. */
    std::string settingsPath() const;

    /** @brief Returns the module-specific filename for settings. */
    const std::string& settingsFile() const;

private:
    //
    std::string moduleDir_;

    //
    std::string settingsFile_;
};