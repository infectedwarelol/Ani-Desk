#include "input/GamepadInput.h"
#include "system/DependencyChecker.h"
#include "ui/ImageCacheProvider.h"
#include "ui/LibraryController.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QString());
    QCoreApplication::setApplicationName(QStringLiteral("ani-desk"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("cache"), new ImageCacheProvider);

    auto *library = new LibraryController(&engine);
    auto *dependencies = new DependencyChecker(&engine);
    dependencies->refresh();
    new GamepadInput(&application);

    engine.rootContext()->setContextProperty(QStringLiteral("library"), library);
    engine.rootContext()->setContextProperty(QStringLiteral("dependencies"), dependencies);
    engine.loadFromModule(QStringLiteral("AniDesk"), QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    return application.exec();
}
