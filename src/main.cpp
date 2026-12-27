#include "monitor_controller.h"
#include "sampler/system_sampler.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QStandardPaths>
#include <QTranslator>

#include <freesbee/application.h>

namespace {

void installTranslations(QCoreApplication &app)
{
    auto *translator = new QTranslator(&app);
    const QLocale locale = QLocale::system();

    QStringList dirs;
#ifdef MONITOR_BUILD_TRANSLATIONS
    dirs.append(QStringLiteral(MONITOR_BUILD_TRANSLATIONS));
#endif
#ifdef MONITOR_INSTALL_TRANSLATIONS
    dirs.append(QStringLiteral(MONITOR_INSTALL_TRANSLATIONS));
#endif
    dirs.append(QStandardPaths::locateAll(
        QStandardPaths::GenericDataLocation,
        QStringLiteral("freesbee-monitor/translations"),
        QStandardPaths::LocateDirectory));

    for (const QString &dir : dirs) {
        if (translator->load(locale, QStringLiteral("freesbee-monitor"), QStringLiteral("_"), dir)) {
            app.installTranslator(translator);
            return;
        }
    }
    delete translator;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-monitor"));
    app.setApplicationDisplayName(QCoreApplication::translate("main", "System Monitor"));
    app.setApplicationVersion(QStringLiteral(MONITOR_VERSION));
    app.setOrganizationName(QStringLiteral("Freesbee"));
    app.setOrganizationDomain(QStringLiteral("freesbee.dev"));
    app.setDesktopFileName(QStringLiteral("freesbee-monitor"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Freesbee/Monitor/assets/icons/freesbee-monitor.svg")));

    installTranslations(app);

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate(
        "main", "System resource and process monitor for the Freesbee desktop."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption demoOpt(
        QStringLiteral("demo"),
        QCoreApplication::translate("main", "Run with deterministic sample data (FreeBSD + ZFS + jails)."));
    const QCommandLineOption darkOpt(
        QStringLiteral("dark"),
        QCoreApplication::translate("main", "Start in dark mode."));
    const QCommandLineOption pageOpt(
        QStringLiteral("page"),
        QCoreApplication::translate("main", "Initial view: resources, processes, or filesystems."),
        QStringLiteral("name"),
        QStringLiteral("resources"));

    parser.addOption(demoOpt);
    parser.addOption(darkOpt);
    parser.addOption(pageOpt);
    parser.process(app);

    const bool demoMode = parser.isSet(demoOpt);
    const bool startDark = parser.isSet(darkOpt);
    QString initialPage = parser.value(pageOpt).toLower();
    if (initialPage != QStringLiteral("resources") &&
        initialPage != QStringLiteral("processes") &&
        initialPage != QStringLiteral("filesystems")) {
        initialPage = QStringLiteral("resources");
    }

    auto sampler = freesbee::monitor::createPlatformSampler(demoMode);
    MonitorController controller(std::move(sampler), startDark, initialPage);

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    engine.setInitialProperties({{QStringLiteral("controller"), QVariant::fromValue(&controller)}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(1); }, Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("Freesbee.Monitor"), QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
