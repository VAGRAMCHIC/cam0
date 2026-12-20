#pragma once

#include <QImage>
#include <QObject>
#include <QString>

#include <atomic>
#include <thread>

namespace cam0 {

class V4L2CaptureSession final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString activeDevice READ activeDevice NOTIFY activeDeviceChanged)

public:
    explicit V4L2CaptureSession(QObject *parent = nullptr);
    ~V4L2CaptureSession() override;

    V4L2CaptureSession(const V4L2CaptureSession &) = delete;
    V4L2CaptureSession &operator=(const V4L2CaptureSession &) = delete;

    [[nodiscard]] bool running() const noexcept;
    [[nodiscard]] QString status() const;
    [[nodiscard]] QString activeDevice() const;

    Q_INVOKABLE bool start(const QString &devicePath);
    Q_INVOKABLE void stop();

signals:
    void frameReady(const QImage &frame);
    void runningChanged();
    void statusChanged();
    void activeDeviceChanged();

private:
    void captureLoop(QString devicePath);
    void publishStatus(QString message);
    void publishStopped();

    std::atomic_bool m_stopRequested{false};
    std::atomic_bool m_running{false};
    std::thread m_worker;
    QString m_status{QStringLiteral("Select a camera and start preview.")};
    QString m_activeDevice;
};

} // namespace cam0
