#include "Pose.hpp"


Pose::Pose(
    cv::Matx33d R,
    cv::Vec3d t)
    : R(std::move(R)),
    t(std::move(t))
{
}

Pose::~Pose() = default;

//////////////////////////////////////////////////////

Pose Pose::identity()
{
    return Pose{ cv::Matx33d::eye(), cv::Vec3d(0, 0, 0) };
}

Pose Pose::fromParams(const double* p)
{
    Pose pose;

    cv::Vec3d aa(p[0], p[1], p[2]);
    cv::Matx33d Rm;

    cv::Rodrigues(aa, Rm);

    pose.R = Rm;
    pose.t = cv::Vec3d(p[3], p[4], p[5]);

    return pose;
}

//////////////////////////////////////////////////////

Pose Pose::operator*(const Pose& other) const
{
    Pose res;

    res.R = R * other.R;
    res.t = R * other.t + t;

    return res;
}

//////////////////////////////////////////////////////

std::array<double, 6> Pose::toParams() const
{
    cv::Vec3d aa = rvec();

    return { aa[0], aa[1], aa[2], t[0], t[1], t[2] };
}

cv::Vec3d Pose::rvec() const
{
    cv::Vec3d rvec;

    cv::Rodrigues(R, rvec);

    return rvec;
}

cv::Point3d Pose::apply(const cv::Point3d& p) const
{
    cv::Vec3d v(p.x, p.y, p.z);

    cv::Vec3d r = R * v + t;

    return cv::Point3d(r[0], r[1], r[2]);
}

Pose Pose::inverse() const
{
    Pose inv;

    inv.R = R.t();
    inv.t = -(inv.R * t);

    return inv;
}