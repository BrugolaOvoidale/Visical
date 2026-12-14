#pragma once
#include <string>


/**
 * @brief Abstract base class for managing module-specific configuration and model paths.
 *
 * This class provides a unified interface for resolving filesystem paths for settings
 * and model parameters. It uses the "Template Method" pattern, where derived classes
 * must implement the 'Impl' methods to provide module-specific naming conventions.
 */
class ModelSettings
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ModelSettings(const std::string& parametersPath);

    ~ModelSettings() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief  */
    void setParametersPath(const std::string& parametersPath);

    /** @brief  */
    const std::string& getParametersPath() const;

private:
    //
    std::string parametersPath_;
};