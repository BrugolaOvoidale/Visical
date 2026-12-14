#pragma once
#include "ReprojectionCost.hpp"


template <typename T>
bool ReprojectionCost::operator()(
    const T* const camExtrinsic, // [aa(3), t(3)] world -> camera
    const T* const boardPose,    // [aa(3), t(3)] board -> world
    T* residuals) const
{
    T boardPt[3] = { T(boardPt_.x), T(boardPt_.y), T(boardPt_.z) };

    // board -> world
    T pWorld[3];
    ceres::AngleAxisRotatePoint(boardPose, boardPt, pWorld);
    pWorld[0] += boardPose[3];
    pWorld[1] += boardPose[4];
    pWorld[2] += boardPose[5];

    // world -> camera
    T pCam[3];
    ceres::AngleAxisRotatePoint(camExtrinsic, pWorld, pCam);
    pCam[0] += camExtrinsic[3];
    pCam[1] += camExtrinsic[4];
    pCam[2] += camExtrinsic[5];

    const T z = pCam[2];
    const T xn = pCam[0] / z;
    const T yn = pCam[1] / z;

    // Distortion coefficients (OpenCV order: k1,k2,p1,p2,k3,k4,k5,k6,s1,s2,s3,s4,tauX,tauY)

    const double k1 = distortionModel_.coeffOrZero(0), k2 = distortionModel_.coeffOrZero(1);
    const double p1 = distortionModel_.coeffOrZero(2), p2 = distortionModel_.coeffOrZero(3);
    const double k3 = distortionModel_.coeffOrZero(4);
    const double k4 = distortionModel_.coeffOrZero(5), k5 = distortionModel_.coeffOrZero(6), k6 = distortionModel_.coeffOrZero(7);
    const double s1 = distortionModel_.coeffOrZero(8), s2 = distortionModel_.coeffOrZero(9), s3 = distortionModel_.coeffOrZero(10), s4 = distortionModel_.coeffOrZero(11);
    const double tauX = distortionModel_.coeffOrZero(12), tauY = distortionModel_.coeffOrZero(13);

    const T r2 = xn * xn + yn * yn;
    const T r4 = r2 * r2;
    const T r6 = r4 * r2;

    // Radial term (rational model collapses to STANDARD when k4=k5=k6=0)
    const T radialNum = T(1.0) + T(k1) * r2 + T(k2) * r4 + T(k3) * r6;
    const T radialDen = T(1.0) + T(k4) * r2 + T(k5) * r4 + T(k6) * r6;
    const T radial = radialNum / radialDen;

    // Tangential + thin-prism terms (thin-prism vanishes when s1..s4=0)
    T xd = xn * radial
        + T(2.0) * T(p1) * xn * yn + T(p2) * (r2 + T(2.0) * xn * xn)
        + T(s1) * r2 + T(s2) * r4;
    T yd = yn * radial
        + T(p1) * (r2 + T(2.0) * yn * yn) + T(2.0) * T(p2) * xn * yn
        + T(s3) * r2 + T(s4) * r4;

    // Sensor tilt (identity transform when tauX == tauY == 0)
    if (tauX != 0.0 || tauY != 0.0)
    {
        const double cosX = std::cos(tauX), sinX = std::sin(tauX);
        const double cosY = std::cos(tauY), sinY = std::sin(tauY);

        // R = Ry(tauY) * Rx(tauX)
        const double R00 = cosY, R01 = sinY * sinX, R02 = sinY * cosX;
        const double R10 = 0.0, R11 = cosX, R12 = -sinX;
        const double R20 = -sinY, R21 = cosY * sinX, R22 = cosY * cosX;

        const T u = T(R00) * xd + T(R01) * yd + T(R02);
        const T v = T(R10) * xd + T(R11) * yd + T(R12);
        const T w = T(R20) * xd + T(R21) * yd + T(R22);

        xd = u / w;
        yd = v / w;
    }

    // Pinhole projection
    const T fx = T(cameraMatrix_(0, 0));
    const T fy = T(cameraMatrix_(1, 1));
    const T cx = T(cameraMatrix_(0, 2));
    const T cy = T(cameraMatrix_(1, 2));

    residuals[0] = fx * xd + cx - T(obs_.x);
    residuals[1] = fy * yd + cy - T(obs_.y);

    return true;
}