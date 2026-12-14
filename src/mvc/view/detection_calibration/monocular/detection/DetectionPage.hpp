#pragma once
#include <mvc/view/BaseView.hpp>
#include <gui_elements/marked_notebook/MarkedNotebook.hpp>
#include <enum/EnumTraits.hpp>


// Forward declarations
class DetectionSetup;
class DetectionOperation;


/**
 * @brief View responsible for managing the board detection calibration step.
 *
 * This panel provides user interfaces to acquire calibration patterns from either local image
 * files or live camera streams, handles regional/detection parameters, and displays real-time
 * feedback of calibration targets.
 */
class DetectionPage : public BaseView, public MarkedNotebook
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /** @brief Specifies where calibration images are sourced from. */
    enum class ImageSource
    {
        FILE,           ///< Load pre-existing frames from disk.
        CAMERA          ///< Stream live frames from a connected camera device.
    };

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionPage(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~DetectionPage() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns a pointer to the Setup workflow step panel. */
    DetectionSetup* GetDetectionSetup() const;

    /** @brief Returns a pointer to the Operation workflow step panel. */
    DetectionOperation* GetDetectionOperation() const;

    /** @brief  */
    void SetImageSource(ImageSource src);

    /** @brief  */
    ImageSource GetImageSource() const;

private:
    void BuildUI();

private:
    DetectionSetup* m_setupPage;

    DetectionOperation* m_operationPage;

    ImageSource m_imgSrc;
};

template <>
struct EnumTraits<DetectionPage::ImageSource> {
    static constexpr std::array<std::pair<DetectionPage::ImageSource, const char*>, 2> values{ {
    {DetectionPage::ImageSource::FILE, "file"},
    {DetectionPage::ImageSource::CAMERA, "camera"}
    } };
};