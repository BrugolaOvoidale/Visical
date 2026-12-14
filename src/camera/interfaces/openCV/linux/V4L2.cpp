#ifdef __linux__
#include "V4L2.hpp"
#include <filesystem>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>
#include <unistd.h>


std::vector<std::string> V4L2::listDeviceIds()
// {
//     std::vector<std::string> ids;
//     std::string path = "/dev/v4l/by-id";

//     if (std::filesystem::exists(path))
//     {
//         for (const auto& entry : std::filesystem::directory_iterator(path))
//         {
//             ids.push_back(entry.path().string());
//         }
//     }
//     return ids;
// }
{
    std::vector<std::string> ids;
    std::string path = "/dev";

    for (const auto& entry : std::filesystem::directory_iterator(path))
    {
        std::string name = entry.path().filename().string();
        if (name.rfind("video", 0) == 0) // starts with "video"
        {
            int fd = open(entry.path().c_str(), O_RDWR);
            if (fd < 0) continue;

            v4l2_capability cap{};
            if (ioctl(fd, VIDIOC_QUERYCAP, &cap) == 0)
            {
                // Only keep devices that actually support video capture
                if (cap.device_caps & V4L2_CAP_VIDEO_CAPTURE)
                {
                    ids.push_back(entry.path().string());
                }
            }
            close(fd);
        }
    }

    path = "/dev/v4l/by-id";

    if (std::filesystem::exists(path))
    {
        for (const auto& entry : std::filesystem::directory_iterator(path))
        {
            ids.push_back(entry.path().string());
        }
    }

    return ids;
}
#endif