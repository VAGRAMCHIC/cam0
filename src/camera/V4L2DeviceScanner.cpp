#include "V4L2DeviceScanner.h"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <QStringList>
#include <sys/ioctl.h>
#include <unistd.h>
#include <utility>

namespace cam0 {
namespace {

[[nodiscard]] bool isVideoNode(const std::filesystem::path &path)
{
    const std::string filename = path.filename().string();
    if (filename.size() <= 5 || filename.compare(0, 5, "video") != 0) {
        return false;
    }

    return std::all_of(filename.begin() + 5, filename.end(), [](unsigned char character) {
        return character >= static_cast<unsigned char>('0')
            && character <= static_cast<unsigned char>('9');
    });
}

[[nodiscard]] QString decodeCString(const char *value, std::size_t capacity)
{
    const auto *end = static_cast<const char *>(std::memchr(value, '\0', capacity));
    const std::size_t length = end == nullptr ? capacity : static_cast<std::size_t>(end - value);
    return QString::fromLocal8Bit(value, static_cast<qsizetype>(length));
}

[[nodiscard]] int callIoctl(int descriptor, unsigned long request, void *argument)
{
    int result = 0;
    do {
        result = ::ioctl(descriptor, request, argument);
    } while (result < 0 && errno == EINTR);
    return result;
}

[[nodiscard]] QString fourccToString(std::uint32_t fourcc)
{
    char text[5] {
        static_cast<char>(fourcc & 0xFFU),
        static_cast<char>((fourcc >> 8U) & 0xFFU),
        static_cast<char>((fourcc >> 16U) & 0xFFU),
        static_cast<char>((fourcc >> 24U) & 0xFFU),
        '\0'
    };
    return QString::fromLatin1(text, 4);
}

[[nodiscard]] QString fractionToFps(const v4l2_fract &interval)
{
    if (interval.numerator == 0U || interval.denominator == 0U) {
        return QStringLiteral("unknown FPS");
    }
    const double fps = static_cast<double>(interval.denominator)
        / static_cast<double>(interval.numerator);
    return QStringLiteral("%1 FPS").arg(fps, 0, 'f', 3);
}

[[nodiscard]] QString describeFrameIntervals(
    int descriptor,
    std::uint32_t pixelFormat,
    std::uint32_t width,
    std::uint32_t height
)
{
    QStringList intervals;
    for (std::uint32_t index = 0; ; ++index) {
        v4l2_frmivalenum interval {};
        interval.index = index;
        interval.pixel_format = pixelFormat;
        interval.width = width;
        interval.height = height;

        if (callIoctl(descriptor, VIDIOC_ENUM_FRAMEINTERVALS, &interval) < 0) {
            break;
        }

        switch (interval.type) {
        case V4L2_FRMIVAL_TYPE_DISCRETE:
            intervals.append(fractionToFps(interval.discrete));
            break;
        case V4L2_FRMIVAL_TYPE_CONTINUOUS:
            intervals.append(QStringLiteral("continuous: %1 – %2 FPS")
                .arg(fractionToFps(interval.stepwise.max))
                .arg(fractionToFps(interval.stepwise.min)));
            return intervals.join(QStringLiteral(", "));
        case V4L2_FRMIVAL_TYPE_STEPWISE:
            intervals.append(QStringLiteral("stepwise: %1 – %2 FPS, step %3")
                .arg(fractionToFps(interval.stepwise.max))
                .arg(fractionToFps(interval.stepwise.min))
                .arg(fractionToFps(interval.stepwise.step)));
            return intervals.join(QStringLiteral(", "));
        default:
            return QStringLiteral("interval type %1").arg(interval.type);
        }
    }

    return intervals.isEmpty() ? QStringLiteral("frame interval unavailable")
                               : intervals.join(QStringLiteral(", "));
}

[[nodiscard]] QString describeFrameSizes(
    int descriptor,
    std::uint32_t pixelFormat
)
{
    QStringList sizes;
    for (std::uint32_t index = 0; ; ++index) {
        v4l2_frmsizeenum frameSize {};
        frameSize.index = index;
        frameSize.pixel_format = pixelFormat;

        if (callIoctl(descriptor, VIDIOC_ENUM_FRAMESIZES, &frameSize) < 0) {
            break;
        }

        if (frameSize.type == V4L2_FRMSIZE_TYPE_DISCRETE) {
            const QString size = QStringLiteral("%1×%2")
                .arg(frameSize.discrete.width)
                .arg(frameSize.discrete.height);
            const QString fps = describeFrameIntervals(
                descriptor,
                pixelFormat,
                frameSize.discrete.width,
                frameSize.discrete.height
            );
            sizes.append(QStringLiteral("%1 (%2)").arg(size, fps));
        } else if (frameSize.type == V4L2_FRMSIZE_TYPE_CONTINUOUS
                   || frameSize.type == V4L2_FRMSIZE_TYPE_STEPWISE) {
            const auto &range = frameSize.stepwise;
            const QString kind = frameSize.type == V4L2_FRMSIZE_TYPE_CONTINUOUS
                ? QStringLiteral("continuous") : QStringLiteral("stepwise");
            sizes.append(QStringLiteral("%1: %2×%3 – %4×%5, step %6×%7")
                .arg(kind)
                .arg(range.min_width).arg(range.min_height)
                .arg(range.max_width).arg(range.max_height)
                .arg(range.step_width).arg(range.step_height));
            break;
        }
    }

    return sizes.isEmpty() ? QStringLiteral("frame sizes unavailable")
                           : sizes.join(QStringLiteral("; "));
}

[[nodiscard]] QString enumerateFormats(int descriptor, v4l2_buf_type bufferType)
{
    QStringList formats;
    for (std::uint32_t index = 0; ; ++index) {
        v4l2_fmtdesc format {};
        format.index = index;
        format.type = bufferType;

        if (callIoctl(descriptor, VIDIOC_ENUM_FMT, &format) < 0) {
            break;
        }

        const QString fourcc = fourccToString(format.pixelformat);
        const QString description = decodeCString(
            reinterpret_cast<const char *>(format.description),
            sizeof(format.description)
        );
        const QString sizes = describeFrameSizes(descriptor, format.pixelformat);
        formats.append(QStringLiteral("%1 — %2\n    %3")
            .arg(fourcc, description, sizes));
    }

    return formats.join(QStringLiteral("\n"));
}

[[nodiscard]] QString queryFormats(int descriptor, std::uint32_t capabilities)
{
    QStringList allFormats;
    if ((capabilities & V4L2_CAP_VIDEO_CAPTURE) != 0U) {
        const QString formats = enumerateFormats(descriptor, V4L2_BUF_TYPE_VIDEO_CAPTURE);
        if (!formats.isEmpty()) {
            allFormats.append(QStringLiteral("Single-plane capture:\n%1").arg(formats));
        }
    }
    if ((capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE) != 0U) {
        const QString formats = enumerateFormats(descriptor, V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE);
        if (!formats.isEmpty()) {
            allFormats.append(QStringLiteral("Multiplanar capture:\n%1").arg(formats));
        }
    }
    return allFormats.isEmpty() ? QStringLiteral("No capture formats reported.")
                                : allFormats.join(QStringLiteral("\n\n"));
}

[[nodiscard]] bool queryDevice(const std::filesystem::path &path, V4L2DeviceInfo &result)
{
    const int descriptor = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (descriptor < 0) {
        return false;
    }

    v4l2_capability capability {};
    const int ioctlResult = callIoctl(descriptor, VIDIOC_QUERYCAP, &capability);
    if (ioctlResult < 0) {
        ::close(descriptor);
        return false;
    }

    const std::uint32_t effectiveCapabilities =
        (capability.capabilities & V4L2_CAP_DEVICE_CAPS) != 0U
        ? capability.device_caps : capability.capabilities;

    const bool singlePlaneCapture = (effectiveCapabilities & V4L2_CAP_VIDEO_CAPTURE) != 0U;
    const bool multiPlaneCapture = (effectiveCapabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE) != 0U;

    result.path = QString::fromLocal8Bit(path.c_str());
    result.name = decodeCString(reinterpret_cast<const char *>(capability.card), sizeof(capability.card));
    result.driver = decodeCString(reinterpret_cast<const char *>(capability.driver), sizeof(capability.driver));
    result.busInfo = decodeCString(reinterpret_cast<const char *>(capability.bus_info), sizeof(capability.bus_info));
    result.version = QStringLiteral("%1.%2.%3")
        .arg((capability.version >> 16U) & 0xFFU)
        .arg((capability.version >> 8U) & 0xFFU)
        .arg(capability.version & 0xFFU);
    result.supportsVideoCapture = singlePlaneCapture || multiPlaneCapture;
    result.supportsStreaming = (effectiveCapabilities & V4L2_CAP_STREAMING) != 0U;

    QStringList capabilityNames;
    if (singlePlaneCapture) capabilityNames.append(QStringLiteral("Video Capture"));
    if (multiPlaneCapture) capabilityNames.append(QStringLiteral("Video Capture Multiplanar"));
    if ((effectiveCapabilities & V4L2_CAP_VIDEO_OUTPUT) != 0U) capabilityNames.append(QStringLiteral("Video Output"));
    if ((effectiveCapabilities & V4L2_CAP_META_CAPTURE) != 0U) capabilityNames.append(QStringLiteral("Metadata Capture"));
    if (result.supportsStreaming) capabilityNames.append(QStringLiteral("Streaming"));
    if ((effectiveCapabilities & V4L2_CAP_READWRITE) != 0U) capabilityNames.append(QStringLiteral("Read/Write"));
    result.capabilities = capabilityNames.join(QStringLiteral(", "));

    result.formatsSummary = result.supportsVideoCapture
        ? queryFormats(descriptor, effectiveCapabilities)
        : QStringLiteral("Not a video capture node.");

    ::close(descriptor);
    return true;
}

} // namespace

QList<V4L2DeviceInfo> V4L2DeviceScanner::scan(QString *errorMessage) const
{
    QList<V4L2DeviceInfo> devices;
    std::error_code filesystemError;
    const std::filesystem::path deviceDirectory{"/dev"};

    if (!std::filesystem::exists(deviceDirectory, filesystemError)) {
        if (errorMessage != nullptr) *errorMessage = QStringLiteral("The /dev directory is unavailable.");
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
        if (!isVideoNode(path)) continue;
        V4L2DeviceInfo info;
        if (queryDevice(path, info)) devices.append(std::move(info));
    }

    std::sort(devices.begin(), devices.end(), [](const V4L2DeviceInfo &left, const V4L2DeviceInfo &right) {
        return left.path < right.path;
    });

    if (errorMessage != nullptr) errorMessage->clear();
    return devices;
}

} // namespace cam0
