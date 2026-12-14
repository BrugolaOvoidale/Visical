#pragma once
#include <wx/image.h>
#include <wx/colour.h>
#include <opencv2/core/mat.hpp>


// Forward declarations
class CvImage;


class ImageConverter
{
public:
    static wxImage toWx(const CvImage& img);

    static CvImage toCv(const wxImage& img);
};