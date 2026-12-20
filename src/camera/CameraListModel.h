#pragma once

#include "V4L2DeviceInfo.h"

#include <QAbstractListModel>
#include <QList>
#include <QString>

namespace cam0 {

class CameraListModel final : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(int deviceCount READ deviceCount NOTIFY deviceCountChanged)

public:
    enum Role {
        PathRole = Qt::UserRole + 1,
        NameRole,
        DriverRole,
        BusInfoRole,
        VersionRole,
        CapabilitiesRole,
        SupportsVideoCaptureRole,
        SupportsStreamingRole
    };
    Q_ENUM(Role)

    explicit CameraListModel(QObject *parent = nullptr);

    [[nodiscard]] int rowCount(
        const QModelIndex &parent = QModelIndex()
    ) const override;

    [[nodiscard]] QVariant data(
        const QModelIndex &index,
        int role = Qt::DisplayRole
    ) const override;

    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] QString status() const;
    [[nodiscard]] int deviceCount() const;

    Q_INVOKABLE void refresh();

signals:
    void statusChanged();
    void deviceCountChanged();

private:
    QList<V4L2DeviceInfo> m_devices;
    QString m_status;
};

} // namespace cam0
