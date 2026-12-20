#include "CameraListModel.h"

#include "V4L2DeviceScanner.h"

#include <QVariant>

namespace cam0 {

CameraListModel::CameraListModel(QObject *parent)
    : QAbstractListModel(parent)
{
    refresh();
}

int CameraListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_devices.size());
}

QVariant CameraListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0
        || static_cast<qsizetype>(index.row()) >= m_devices.size()) {
        return {};
    }

    const V4L2DeviceInfo &device = m_devices.at(index.row());
    switch (role) {
    case PathRole: return device.path;
    case NameRole: return device.name;
    case DriverRole: return device.driver;
    case BusInfoRole: return device.busInfo;
    case VersionRole: return device.version;
    case CapabilitiesRole: return device.capabilities;
    case SupportsVideoCaptureRole: return device.supportsVideoCapture;
    case SupportsStreamingRole: return device.supportsStreaming;
    case FormatsSummaryRole: return device.formatsSummary;
    default: return {};
    }
}

QHash<int, QByteArray> CameraListModel::roleNames() const
{
    return {
        {PathRole, "path"},
        {NameRole, "name"},
        {DriverRole, "driver"},
        {BusInfoRole, "busInfo"},
        {VersionRole, "version"},
        {CapabilitiesRole, "capabilities"},
        {SupportsVideoCaptureRole, "supportsVideoCapture"},
        {SupportsStreamingRole, "supportsStreaming"},
        {FormatsSummaryRole, "formatsSummary"}
    };
}

QString CameraListModel::status() const { return m_status; }
int CameraListModel::deviceCount() const { return static_cast<int>(m_devices.size()); }

void CameraListModel::refresh()
{
    V4L2DeviceScanner scanner;
    QString scanError;
    const QList<V4L2DeviceInfo> foundDevices = scanner.scan(&scanError);

    beginResetModel();
    m_devices = foundDevices;
    endResetModel();

    const QString nextStatus = !scanError.isEmpty()
        ? scanError
        : QStringLiteral("Found %1 V4L2 device node(s).").arg(m_devices.size());
    if (m_status != nextStatus) {
        m_status = nextStatus;
        emit statusChanged();
    }
    emit deviceCountChanged();
}

} // namespace cam0
