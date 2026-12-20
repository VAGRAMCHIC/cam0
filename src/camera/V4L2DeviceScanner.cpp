#include "V4L2DeviceScanner.h"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <QStringList>
#include <utility>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace cam0 {
namespace {

[[nodiscard]] bool isVideoNode(const std::filesystem::path &path)
{
    const std::string filename = path.filename().string();

    if (filename.size() <= 5 || filename.compare(0, 5, "video") != 0) {
        return false;
    }

    return std::all_of(
        filename.begin() + 5,
        filename.end(),
        [](unsigned char character) {
            return character >= static_cast<unsigned char>('0')
                && character <= static_cast<unsigned char>('9');
        }
    );
}

[[nodiscard]] QString decodeCString(const char *value, std::size_t capacity)
{
    const auto *end = static_cast<const char *>(std::memchr(value, '\0', capacity));
    const std::size_t length = end == nullptr
        ? capacity
        : static_cast<std::size_t>(end - value);

    return QString::fromLocal8Bit(value, static_cast<qsizetype>(length));
}

[[nodiscard]] bool queryDevice(
    const std::filesystem::path &path,
    V4L2DeviceInfo &result
)
{
    const int descriptor = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (descriptor < 0) {
        return false;
    }

    v4l2_capability capability {};
    const int ioctlResult = ::ioctl(
      descriptor,
      static_cast<unsigned long>(VIDIOC_QUERYCAP),
      &capability
    );
    const int savedErrno = errno;
    ::close(descriptor);
    errno = savedErrno;

    if (ioctlResult < 0) {
        return false;
    }

    const std::uint32_t effectiveCapabilities =
        (capability.capabilities & V4L2_CAP_DEVICE_CAPS) != 0U
        ? capability.device_caps
        : capability.capabilities;

    const bool singlePlaneCapture =
        (effectiveCapabilities & V4L2_CAP_VIDEO_CAPTURE) != 0U;
    const bool multiPlaneCapture =
        (effectiveCapabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE) != 0U;

    result.path = QString::fromLocal8Bit(path.c_str());
    result.name = decodeCString(
        reinterpret_cast<const char *>(capability.card),
        sizeof(capability.card)
    );
    result.driver = decodeCString(
        reinterpret_cast<const char *>(capability.driver),
        sizeof(capability.driver)
    );
    result.busInfo = decodeCString(
        reinterpret_cast<const char *>(capability.bus_info),
        sizeof(capability.bus_info)
    );
    result.version = QStringLiteral("%1.%2.%3")
        .arg((capability.version >> 16U) & 0xFFU)
        .arg((capability.version >> 8U) & 0xFFU)
        .arg(capability.version & 0xFFU);
    result.supportsVideoCapture = singlePlaneCapture || multiPlaneCapture;
    result.supportsStreaming =
        (effectiveCapabilities & V4L2_CAP_STREAMING) != 0U;

    QStringList capabilityNames;
    if (singlePlaneCapture) {
        capabilityNames.append(QStringLiteral("Video Capture"));
    }
    if (multiPlaneCapture) {
        capabilityNames.append(QStringLiteral("Video Capture Multiplanar"));
    }
    if ((effectiveCapabilities & V4L2_CAP_VIDEO_OUTPUT) != 0U) {
        capabilityNames.append(QStringLiteral("Video Output"));
    }
    if ((effectiveCapabilities & V4L2_CAP_META_CAPTURE) != 0U) {
        capabilityNames.append(QStringLiteral("Metadata Capture"));
    }
    if (result.supportsStreaming) {
        capabilityNames.append(QStringLiteral("Streaming"));
    }
    if ((effectiveCapabilities & V4L2_CAP_READWRITE) != 0U) {
        capabilityNames.append(QStringLiteral("Read/Write"));
    }

    result.capabilities = capabilityNames.join(QStringLiteral(", "));
    return true;
}

} // namespace

QList<V4L2DeviceInfo> V4L2DeviceScanner::scan(QString *errorMessage) const
{
    QList<V4L2DeviceInfo> devices;
    std::error_code filesystemError;

    const std::filesystem::path deviceDirectory{"/dev"};
    if (!std::filesystem::exists(deviceDirectory, filesystemError)) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("The /dev directory is unavailable.");
        }
        return devices;
    }

    std::filesystem::directory_iterator iterator(
        deviceDirectory,
        std::filesystem::directory_options::skip_permission_denied,
        filesystemError
    );
    const std::filesystem::directory_iterator end;

    if (filesystemError) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Cannot enumerate /dev: %1")
                .arg(QString::fromLocal8Bit(filesystemError.message().c_str()));
        }
        return devices;
    }

    for (; iterator != end; iterator.increment(filesystemError)) {
        if (filesystemError) {
            filesystemError.clear();
            continue;
        }

        const std::filesystem::path path = iterator->path();
        if (!isVideoNode(path)) {
            continue;
        }

        V4L2DeviceInfo info;
        if (queryDevice(path, info)) {
            devices.append(std::move(info));
        }
    }

    std::sort(
        devices.begin(),
        devices.end(),
        [](const V4L2DeviceInfo &left, const V4L2DeviceInfo &right) {
            return left.path < right.path;
        }
    );

    if (errorMessage != nullptr) {
        errorMessage->clear();
    }

    return devices;
}

} // namespace cam0
