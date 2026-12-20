#pragma once

#include "V4L2DeviceInfo.h"

#include <QList>
#include <QString>

namespace cam0 {

class V4L2DeviceScanner final {
public:
    [[nodiscard]] QList<V4L2DeviceInfo> scan(QString *errorMessage = nullptr) const;
};

} // namespace cam0
