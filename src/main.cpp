#include "camera/CameraListModel.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("cam0"));
    QGuiApplication::setApplicationVersion(QStringLiteral(CAM0_VERSION));
    QGuiApplication::setOrganizationName(QStringLiteral("cam0"));

    QQmlApplicationEngine engine;
    cam0::CameraListModel cameraModel;

    engine.rootContext()->setContextProperty(
        QStringLiteral("cameraModel"),
        &cameraModel
    );

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() {
            QCoreApplication::exit(EXIT_FAILURE);
        },
        Qt::QueuedConnection
    );

    engine.loadFromModule(QStringLiteral("Cam0"), QStringLiteral("Main"));

    return app.exec();
}
