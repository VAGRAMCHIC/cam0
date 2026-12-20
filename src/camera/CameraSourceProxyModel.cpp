#include "CameraSourceProxyModel.h"

#include "CameraListModel.h"

namespace cam0 {

CameraSourceProxyModel::CameraSourceProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    connect(this, &QAbstractItemModel::modelReset, this, [this]() {
        emit cameraCountChanged();
    });
    connect(this, &QAbstractItemModel::rowsInserted, this,
        [this](const QModelIndex &, int, int) {
            emit cameraCountChanged();
        });
    connect(this, &QAbstractItemModel::rowsRemoved, this,
        [this](const QModelIndex &, int, int) {
            emit cameraCountChanged();
        });
}

int CameraSourceProxyModel::cameraCount() const
{
    return QSortFilterProxyModel::rowCount();
}

bool CameraSourceProxyModel::filterAcceptsRow(
    int sourceRow,
    const QModelIndex &sourceParent
) const
{
    if (sourceModel() == nullptr) {
        return false;
    }

    const QModelIndex sourceIndex = sourceModel()->index(sourceRow, 0, sourceParent);
    return sourceModel()->data(sourceIndex, CameraListModel::SupportsVideoCaptureRole).toBool();
}

} // namespace cam0
