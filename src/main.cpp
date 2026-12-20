#include "camera/CameraListModel.h"
#include "camera/CameraPreviewItem.h"
#include "camera/CameraSourceProxyModel.h"
#include "camera/V4L2CaptureSession.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QtQml/qqml.h>

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("cam0"));
    QGuiApplication::setApplicationVersion(QStringLiteral(CAM0_VERSION));
    QGuiApplication::setOrganizationName(QStringLiteral("cam0"));

    qmlRegisterType<cam0::CameraPreviewItem>("Cam0", 1, 0, "CameraPreview");

    QQmlApplicationEngine engine;
    cam0::CameraListModel cameraModel;
    cam0::CameraSourceProxyModel cameraSourceModel;
    cameraSourceModel.setSourceModel(&cameraModel);
    cam0::V4L2CaptureSession captureSession;

    engine.rootContext()->setContextProperty(QStringLiteral("cameraModel"), &cameraModel);
    engine.rootContext()->setContextProperty(QStringLiteral("cameraSourceModel"), &cameraSourceModel);
    engine.rootContext()->setContextProperty(QStringLiteral("captureSession"), &captureSession);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(EXIT_FAILURE); },
        Qt::QueuedConnection
    );

    engine.loadFromModule(QStringLiteral("Cam0"), QStringLiteral("Main"));
    return app.exec();
}
