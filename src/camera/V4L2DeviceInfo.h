#pragma once

#include <QString>

namespace cam0 {

struct V4L2DeviceInfo {
    QString path;
    QString name;
    QString driver;
    QString busInfo;
    QString version;
    QString capabilities;
    QString formatsSummary;
    bool supportsVideoCapture = false;
    bool supportsStreaming = false;
};

} // namespace cam0
