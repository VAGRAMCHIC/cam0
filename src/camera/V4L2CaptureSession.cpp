#include "V4L2CaptureSession.h"

#include <QByteArray>

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace cam0 {
namespace {

[[nodiscard]] int callIoctl(int descriptor, unsigned long request, void *argument)
{
    int result = 0;
    do {
        result = ::ioctl(descriptor, request, argument);
    } while (result < 0 && errno == EINTR);
    return result;
}

[[nodiscard]] QString systemError(const QString &operation)
{
    return QStringLiteral("%1: %2").arg(operation, QString::fromLocal8Bit(std::strerror(errno)));
}

struct MappedBuffer {
    void *address = MAP_FAILED;
    std::size_t length = 0;
};

void releaseBuffers(int descriptor, std::vector<MappedBuffer> &buffers, v4l2_buf_type type)
{
    for (MappedBuffer &buffer : buffers) {
        if (buffer.address != MAP_FAILED && buffer.address != nullptr) {
            ::munmap(buffer.address, buffer.length);
            buffer.address = MAP_FAILED;
            buffer.length = 0;
        }
    }
    if (descriptor >= 0) {
        v4l2_requestbuffers requestBuffers{};
        requestBuffers.count = 0;
        requestBuffers.type = type;
        requestBuffers.memory = V4L2_MEMORY_MMAP;
        callIoctl(descriptor, VIDIOC_REQBUFS, &requestBuffers);
    }
}

[[nodiscard]] int clampColor(int value)
{
    return std::clamp(value, 0, 255);
}

[[nodiscard]] QImage convertYuyv(
    const unsigned char *source,
    std::size_t sourceLength,
    std::uint32_t width,
    std::uint32_t height,
    std::uint32_t bytesPerLine
)
{
    const std::uint32_t stride = bytesPerLine == 0U ? width * 2U : bytesPerLine;
    if (width == 0U || height == 0U || (width % 2U) != 0U || stride < width * 2U) {
        return {};
    }
    const std::size_t required = static_cast<std::size_t>(stride)
        * static_cast<std::size_t>(height);
    if (sourceLength < required) {
        return {};
    }

    QImage image(static_cast<int>(width), static_cast<int>(height), QImage::Format_RGB888);
    if (image.isNull()) {
        return {};
    }

    for (std::uint32_t y = 0; y < height; ++y) {
        const unsigned char *input = source + static_cast<std::size_t>(y) * stride;
        unsigned char *output = image.scanLine(static_cast<int>(y));
        for (std::uint32_t x = 0; x + 1U < width; x += 2U) {
            const int y0 = static_cast<int>(input[0]);
            const int u = static_cast<int>(input[1]) - 128;
            const int y1 = static_cast<int>(input[2]);
            const int v = static_cast<int>(input[3]) - 128;
            const int c0 = std::max(0, y0 - 16);
            const int c1 = std::max(0, y1 - 16);
            const int red0 = (298 * c0 + 409 * v + 128) >> 8;
            const int green0 = (298 * c0 - 100 * u - 208 * v + 128) >> 8;
            const int blue0 = (298 * c0 + 516 * u + 128) >> 8;
            const int red1 = (298 * c1 + 409 * v + 128) >> 8;
            const int green1 = (298 * c1 - 100 * u - 208 * v + 128) >> 8;
            const int blue1 = (298 * c1 + 516 * u + 128) >> 8;
            const std::size_t offset = static_cast<std::size_t>(x) * 3U;
            output[offset] = static_cast<unsigned char>(clampColor(red0));
            output[offset + 1U] = static_cast<unsigned char>(clampColor(green0));
            output[offset + 2U] = static_cast<unsigned char>(clampColor(blue0));
            output[offset + 3U] = static_cast<unsigned char>(clampColor(red1));
            output[offset + 4U] = static_cast<unsigned char>(clampColor(green1));
            output[offset + 5U] = static_cast<unsigned char>(clampColor(blue1));
            input += 4;
        }
    }
    return image;
}

[[nodiscard]] QImage convertFrame(
    std::uint32_t pixelFormat,
    const unsigned char *data,
    std::size_t length,
    std::uint32_t width,
    std::uint32_t height,
    std::uint32_t bytesPerLine
)
{
    if (data == nullptr || length == 0U) {
        return {};
    }

    if (pixelFormat == V4L2_PIX_FMT_MJPEG || pixelFormat == V4L2_PIX_FMT_JPEG) {
        return QImage::fromData(data, static_cast<qsizetype>(length));
    }

    if (pixelFormat == V4L2_PIX_FMT_YUYV) {
        return convertYuyv(data, length, width, height, bytesPerLine);
    }

    if (pixelFormat == V4L2_PIX_FMT_GREY) {
        const std::uint32_t stride = bytesPerLine == 0U ? width : bytesPerLine;
        const std::size_t required = static_cast<std::size_t>(stride)
            * static_cast<std::size_t>(height);
        if (width == 0U || height == 0U || stride < width || length < required) {
            return {};
        }
        QImage image(static_cast<int>(width), static_cast<int>(height), QImage::Format_Grayscale8);
        if (image.isNull()) {
            return {};
        }
        for (std::uint32_t y = 0; y < height; ++y) {
            std::memcpy(
                image.scanLine(static_cast<int>(y)),
                data + static_cast<std::size_t>(y) * stride,
                static_cast<std::size_t>(width)
            );
        }
        return image;
    }

    return {};
}

} // namespace

V4L2CaptureSession::V4L2CaptureSession(QObject *parent)
    : QObject(parent)
{
}

V4L2CaptureSession::~V4L2CaptureSession()
{
    stop();
}

bool V4L2CaptureSession::running() const noexcept
{
    return m_running.load(std::memory_order_acquire);
}

QString V4L2CaptureSession::status() const
{
    return m_status;
}

QString V4L2CaptureSession::activeDevice() const
{
    return m_activeDevice;
}

bool V4L2CaptureSession::start(const QString &devicePath)
{
    if (devicePath.isEmpty()) {
        publishStatus(QStringLiteral("No camera device selected."));
        return false;
    }
    if (m_running.load(std::memory_order_acquire)) {
        publishStatus(QStringLiteral("A capture session is already running."));
        return false;
    }
    if (m_worker.joinable()) {
        m_worker.join();
    }

    m_stopRequested.store(false, std::memory_order_release);
    m_running.store(true, std::memory_order_release);
    m_activeDevice = devicePath;
    emit activeDeviceChanged();
    emit runningChanged();
    publishStatus(QStringLiteral("Opening %1…").arg(devicePath));
    m_worker = std::thread(&V4L2CaptureSession::captureLoop, this, devicePath);
    return true;
}

void V4L2CaptureSession::stop()
{
    if (!m_worker.joinable()) {
        if (m_running.exchange(false, std::memory_order_acq_rel)) {
            emit runningChanged();
        }
        return;
    }

    m_stopRequested.store(true, std::memory_order_release);
    m_worker.join();
    if (m_running.exchange(false, std::memory_order_acq_rel)) {
        emit runningChanged();
    }
    if (!m_activeDevice.isEmpty()) {
        m_activeDevice.clear();
        emit activeDeviceChanged();
    }
}

void V4L2CaptureSession::publishStatus(QString message)
{
    QMetaObject::invokeMethod(this, [this, message = std::move(message)]() {
        if (m_status == message) {
            return;
        }
        m_status = message;
        emit statusChanged();
    }, Qt::QueuedConnection);
}

void V4L2CaptureSession::publishStopped()
{
    QMetaObject::invokeMethod(this, [this]() {
        if (m_running.exchange(false, std::memory_order_acq_rel)) {
            emit runningChanged();
        }
        if (!m_activeDevice.isEmpty()) {
            m_activeDevice.clear();
            emit activeDeviceChanged();
        }
    }, Qt::QueuedConnection);
}

void V4L2CaptureSession::captureLoop(QString devicePath)
{
    const QByteArray nativePath = devicePath.toLocal8Bit();
    const int descriptor = ::open(nativePath.constData(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (descriptor < 0) {
        publishStatus(systemError(QStringLiteral("Cannot open %1").arg(devicePath)));
        publishStopped();
        return;
    }

    QString failure;
    bool streaming = false;
    v4l2_buf_type bufferType = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    std::vector<MappedBuffer> buffers;

    v4l2_capability capability{};
    if (callIoctl(descriptor, VIDIOC_QUERYCAP, &capability) < 0) {
        failure = systemError(QStringLiteral("VIDIOC_QUERYCAP failed"));
    } else {
        const std::uint32_t capabilities =
            (capability.capabilities & V4L2_CAP_DEVICE_CAPS) != 0U
            ? capability.device_caps : capability.capabilities;
        if ((capabilities & V4L2_CAP_VIDEO_CAPTURE) == 0U) {
            failure = QStringLiteral("This capture engine currently requires single-plane V4L2 Video Capture.");
        } else if ((capabilities & V4L2_CAP_STREAMING) == 0U) {
            failure = QStringLiteral("The device does not support V4L2 streaming I/O.");
        }
    }

    v4l2_format format{};
    format.type = bufferType;
    if (failure.isEmpty() && callIoctl(descriptor, VIDIOC_G_FMT, &format) < 0) {
        failure = systemError(QStringLiteral("VIDIOC_G_FMT failed"));
    }

    if (failure.isEmpty()) {
        const v4l2_pix_format &pixel = format.fmt.pix;
        if (pixel.width == 0U || pixel.height == 0U) {
            failure = QStringLiteral("The camera returned an invalid frame size.");
        } else if (pixel.pixelformat != V4L2_PIX_FMT_MJPEG
                   && pixel.pixelformat != V4L2_PIX_FMT_JPEG
                   && pixel.pixelformat != V4L2_PIX_FMT_YUYV
                   && pixel.pixelformat != V4L2_PIX_FMT_GREY) {
            failure = QStringLiteral("Unsupported pixel format. This preview supports MJPEG, JPEG, YUYV and GREY.");
        }
    }

    if (failure.isEmpty()) {
        v4l2_requestbuffers requestBuffers{};
        requestBuffers.count = 4;
        requestBuffers.type = bufferType;
        requestBuffers.memory = V4L2_MEMORY_MMAP;
        if (callIoctl(descriptor, VIDIOC_REQBUFS, &requestBuffers) < 0) {
            failure = systemError(QStringLiteral("VIDIOC_REQBUFS failed"));
        } else if (requestBuffers.count < 2U) {
            failure = QStringLiteral("The driver allocated fewer than two MMAP buffers.");
        } else {
            buffers.resize(requestBuffers.count);
        }
    }

    if (failure.isEmpty()) {
        for (std::uint32_t index = 0; index < static_cast<std::uint32_t>(buffers.size()); ++index) {
            v4l2_buffer buffer{};
            buffer.type = bufferType;
            buffer.memory = V4L2_MEMORY_MMAP;
            buffer.index = index;
            if (callIoctl(descriptor, VIDIOC_QUERYBUF, &buffer) < 0) {
                failure = systemError(QStringLiteral("VIDIOC_QUERYBUF failed"));
                break;
            }
            void *address = ::mmap(nullptr, buffer.length, PROT_READ | PROT_WRITE, MAP_SHARED,
                                   descriptor, static_cast<off_t>(buffer.m.offset));
            if (address == MAP_FAILED) {
                failure = systemError(QStringLiteral("mmap failed"));
                break;
            }
            buffers[index] = {address, static_cast<std::size_t>(buffer.length)};
            if (callIoctl(descriptor, VIDIOC_QBUF, &buffer) < 0) {
                failure = systemError(QStringLiteral("VIDIOC_QBUF failed"));
                break;
            }
        }
    }

    if (failure.isEmpty()) {
        if (callIoctl(descriptor, VIDIOC_STREAMON, &bufferType) < 0) {
            failure = systemError(QStringLiteral("VIDIOC_STREAMON failed"));
        } else {
            streaming = true;
            const v4l2_pix_format &pixel = format.fmt.pix;
            publishStatus(QStringLiteral("Streaming %1 · %2×%3 · %4")
                .arg(devicePath)
                .arg(pixel.width)
                .arg(pixel.height)
                .arg(QString::fromLatin1(reinterpret_cast<const char *>(&pixel.pixelformat), 4)));
        }
    }

    bool reportedDecodeFailure = false;
    while (failure.isEmpty() && streaming && !m_stopRequested.load(std::memory_order_acquire)) {
        pollfd pollDescriptor{};
        pollDescriptor.fd = descriptor;
        pollDescriptor.events = POLLIN | POLLPRI;
        const int pollResult = ::poll(&pollDescriptor, 1, 250);
        if (pollResult < 0) {
            if (errno == EINTR) {
                continue;
            }
            failure = systemError(QStringLiteral("poll failed"));
            break;
        }
        if (pollResult == 0) {
            continue;
        }
        if ((pollDescriptor.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0) {
            failure = QStringLiteral("The camera stream reported a device error.");
            break;
        }

        v4l2_buffer buffer{};
        buffer.type = bufferType;
        buffer.memory = V4L2_MEMORY_MMAP;
        if (callIoctl(descriptor, VIDIOC_DQBUF, &buffer) < 0) {
            if (errno == EAGAIN) {
                continue;
            }
            failure = systemError(QStringLiteral("VIDIOC_DQBUF failed"));
            break;
        }

        if (buffer.index >= buffers.size()) {
            failure = QStringLiteral("The driver returned an invalid buffer index.");
            break;
        }

        const auto *bytes = static_cast<const unsigned char *>(buffers[buffer.index].address);
        const std::size_t bytesUsed = std::min<std::size_t>(buffer.bytesused, buffers[buffer.index].length);
        const v4l2_pix_format &pixel = format.fmt.pix;
        QImage frame = convertFrame(pixel.pixelformat, bytes, bytesUsed,
                                    pixel.width, pixel.height, pixel.bytesperline);
        if (!frame.isNull()) {
            emit frameReady(frame);
        } else if (!reportedDecodeFailure) {
            publishStatus(QStringLiteral("A frame arrived, but its pixel data could not be decoded."));
            reportedDecodeFailure = true;
        }

        if (callIoctl(descriptor, VIDIOC_QBUF, &buffer) < 0) {
            failure = systemError(QStringLiteral("Re-queueing a capture buffer failed"));
            break;
        }
    }

    if (streaming) {
        callIoctl(descriptor, VIDIOC_STREAMOFF, &bufferType);
    }
    releaseBuffers(descriptor, buffers, bufferType);
    ::close(descriptor);

    if (!failure.isEmpty()) {
        publishStatus(failure);
    } else if (m_stopRequested.load(std::memory_order_acquire)) {
        publishStatus(QStringLiteral("Preview stopped."));
    } else {
        publishStatus(QStringLiteral("Capture session ended."));
    }
    publishStopped();
}

} // namespace cam0
