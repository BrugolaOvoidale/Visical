#include "ImageConverter.hpp"
#include <cv/CvImage.hpp>


wxImage ImageConverter::toWx(const CvImage& img)
{
    cv::Mat bgrMat = img.toBGR().mat();

    wxImage wxImg(bgrMat.cols, bgrMat.rows);

    cv::Mat rgbView(bgrMat.rows, bgrMat.cols, CV_8UC3, wxImg.GetData());

    cv::cvtColor(bgrMat, rgbView, cv::COLOR_BGR2RGB);

    return wxImg;
}

CvImage ImageConverter::toCv(const wxImage& img)
{
    if (!img.IsOk())
        return CvImage();

    cv::Mat rgbView(img.GetHeight(), img.GetWidth(), CV_8UC3, img.GetData());

    cv::Mat bgrMat;
    cv::cvtColor(rgbView, bgrMat, cv::COLOR_RGB2BGR);

    return CvImage(bgrMat);
}
