#pragma once

#include <QImage>
#include <QQuickPaintedItem>

namespace cam0 {

class CameraPreviewItem : public QQuickPaintedItem {
    Q_OBJECT

public:
    explicit CameraPreviewItem(QQuickItem *parent = nullptr);

    Q_INVOKABLE void setFrame(const QImage &frame);
    void paint(QPainter *painter) override;

private:
    QImage m_frame;
};

} // namespace cam0
