#pragma once

#include <QSortFilterProxyModel>

namespace cam0 {

class CameraSourceProxyModel final : public QSortFilterProxyModel {
    Q_OBJECT
    Q_PROPERTY(int cameraCount READ cameraCount NOTIFY cameraCountChanged)

public:
    explicit CameraSourceProxyModel(QObject *parent = nullptr);

    [[nodiscard]] int cameraCount() const;

signals:
    void cameraCountChanged();

protected:
    [[nodiscard]] bool filterAcceptsRow(
        int sourceRow,
        const QModelIndex &sourceParent
    ) const override;
};

} // namespace cam0
