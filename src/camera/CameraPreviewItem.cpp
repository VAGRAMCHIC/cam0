#include "CameraPreviewItem.h"

#include <QPainter>
#include <QRectF>

namespace cam0 {

CameraPreviewItem::CameraPreviewItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(false);
    setOpaquePainting(true);
}

void CameraPreviewItem::setFrame(const QImage &frame)
{
    m_frame = frame;
    update();
}

void CameraPreviewItem::paint(QPainter *painter)
{
    painter->fillRect(boundingRect(), QColor(QStringLiteral("#090b0c")));
    if (m_frame.isNull()) {
        return;
    }

    QSizeF targetSize = m_frame.size();
    targetSize.scale(boundingRect().size(), Qt::KeepAspectRatio);
    const QRectF target(
        (boundingRect().width() - targetSize.width()) / 2.0,
        (boundingRect().height() - targetSize.height()) / 2.0,
        targetSize.width(),
        targetSize.height()
    );
    painter->drawImage(target, m_frame);
}

} // namespace cam0
