#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>
#include <QCoreApplication>
#include "diagnostics.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QJsonDocument>
#include <QTextStream>
#include <memory>

int main(int argc, char **argv) {
    const bool gui = argc == 1;
    std::unique_ptr<QCoreApplication> app;
    if (gui)
        app = std::make_unique<QApplication>(argc, argv);
    else
        app = std::make_unique<QCoreApplication>(argc, argv);
    app->setApplicationName("droid4linux-installer");
    app->setApplicationVersion(INSTALLER_VERSION);
    if (gui) {
        auto *desktop = static_cast<QApplication *>(app.get());
        desktop->setDesktopFileName("droid4linux-installer");
        desktop->setWindowIcon(QIcon(":/logo.png"));
    }

    QTranslator messages, qt;
    const auto language = QLocale::system().uiLanguages().value(0);
    const bool portuguese = QLocale(language).language() == QLocale::Portuguese;
    QLocale::setDefault(portuguese ? QLocale(QLocale::Portuguese, QLocale::Brazil)
                                   : QLocale(QLocale::English, QLocale::UnitedStates));
    if (portuguese) {
        if (qt.load("qtbase_pt_BR", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
            QCoreApplication::installTranslator(&qt);
        if (messages.load(":/i18n/pt.qm"))
            QCoreApplication::installTranslator(&messages);
    }
    QCommandLineParser cli;
    cli.setApplicationDescription(QCoreApplication::translate("Installer", "Install and update droid4linux for the current user.\n") +
        QCoreApplication::translate("Installer", "Run without arguments for the graphical installer. Live sessions discard guest data."));
    cli.addVersionOption();
    cli.addHelpOption();
    cli.addPositionalArgument("command", QCoreApplication::translate("Installer", "diagnose, install, update, launch, status or uninstall"));
    cli.addOption({"keep-data", QCoreApplication::translate("Installer", "Keep images, instances and disks when uninstalling (default).")});
    cli.addOption({"delete-data", QCoreApplication::translate("Installer", "Permanently delete managed images, instances and disks when uninstalling.")});
    cli.addOption({"memory", QCoreApplication::translate("Installer", "Guest RAM in GiB (2–16, default: recommended)."), "GiB"});
    cli.addOption({"cores", QCoreApplication::translate("Installer", "Guest CPU count (2–16, default: recommended)."), "count"});
    cli.addOption({"graphics", QCoreApplication::translate("Installer", "Graphics backend (default: virgl)."), "virgl|venus", "virgl"});
    cli.addOption({"separate", QCoreApplication::translate("Installer", "Keep the SDL window separate.")});
    cli.addOption({"allow-unsupported", QCoreApplication::translate("Installer", "Stage files even if host checks fail.")});
    cli.addOption({"variant", QCoreApplication::translate("Installer", "Download Bliss OS 16.9.7 FOSS (default) or GApps with Google Play Services."), "foss|gapps"});
    cli.addOption({"iso", QCoreApplication::translate("Installer", "Copy a local Bliss OS ISO instead of downloading one."), "file"});
    cli.addOption({"no-auto-update", QCoreApplication::translate("Installer", "Disable automatic emulator updates for this installation.")});
    cli.addOption({"offline", QCoreApplication::translate("Installer", "Use a local or cached image, or skip the launch update check.")});
    cli.addOption({"manager", QCoreApplication::translate("Installer", "Open the instance manager (with launch).")});
    cli.addOption({"default", QCoreApplication::translate("Installer", "Start the default Android instance (with launch).")});
    try {
        if (gui)
            return showWindow();
        cli.process(*app);
        const auto args = cli.positionalArguments();
        if (args.size() != 1 || !QStringList{"diagnose", "install", "update", "status", "launch", "uninstall"}.contains(args.first()))
            cli.showHelp(2);
        Options opt;
        opt.command = args.first();
        if (cli.isSet("keep-data") || cli.isSet("delete-data")) {
            if (opt.command != "uninstall" || (cli.isSet("keep-data") && cli.isSet("delete-data")))
                cli.showHelp(2);
        }
        opt.iso = cli.value("iso");
        opt.automatic = !cli.isSet("no-auto-update");
        opt.offline = cli.isSet("offline");
        if (cli.isSet("variant"))
            opt.source = cli.value("variant").toLower();
        if ((opt.source != "foss" && opt.source != "gapps")
            || (cli.isSet("iso") && (opt.iso.isEmpty() || cli.isSet("variant")))
            || (opt.command != "install" && (cli.isSet("iso") || cli.isSet("variant") || !opt.automatic))
            || (opt.offline && opt.command != "install" && opt.command != "launch"))
            cli.showHelp(2);
        if (opt.command != "install") {
            for (const auto &flag : {"memory", "cores", "graphics", "allow-unsupported", "separate"})
                if (cli.isSet(flag))
                    cli.showHelp(2);
        }
        if (cli.isSet("manager") || cli.isSet("default")) {
            if (opt.command != "launch" || (cli.isSet("manager") && cli.isSet("default")))
                cli.showHelp(2);
        }
        if (opt.command == "install" || opt.command == "diagnose") {
            const auto report = diagnose();
            QTextStream(stderr) << report.describe() << Qt::endl;
            if (opt.command == "diagnose")
                return report.blocked() ? 1 : 0;
            opt.memory = cli.isSet("memory") ? cli.value("memory").toInt() : report.memory;
            opt.cores = cli.isSet("cores") ? cli.value("cores").toInt() : report.cores;
            opt.venus = cli.value("graphics") == "venus";
            opt.separate = report.separate || cli.isSet("separate");
            if (opt.memory < 2 || opt.memory > 16 || opt.cores < 2 || opt.cores > 16
                || (!opt.venus && cli.value("graphics") != "virgl"))
                cli.showHelp(2);
            const auto problem = report.validate(opt);
            if (!problem.isEmpty() && !cli.isSet("allow-unsupported")) {
                QTextStream(stderr) << problem << Qt::endl;
                return 1;
            }
        }
        if (opt.command == "uninstall") {
            QTextStream(stdout) << uninstall(!cli.isSet("delete-data")) << Qt::endl;
            return 0;
        }
        if (opt.command == "status") {
            const auto state = installed();
            QTextStream(stdout) << QJsonDocument(state).toJson();
            return state.isEmpty() ? 1 : 0;
        }
        const auto progress = [](const QString &text, int value) {
            QTextStream(stderr) << text << (value >= 0 ? QString(" %1%").arg(value) : "") << Qt::endl;
        };
        if (opt.command == "launch")
            return launch(progress, opt.offline, cli.isSet("manager"));
        if (opt.command == "install")
            QTextStream(stderr) << QCoreApplication::translate("Installer", "Bliss OS 16.9.7 is archived. Live sessions are temporary.") << Qt::endl;
        QTextStream(stdout) << run(opt, progress) << Qt::endl;
        return 0;
    } catch (const std::exception &error) {
        QTextStream(stderr) << QCoreApplication::translate("Installer", "Error: ") << error.what() << Qt::endl;
        return 1;
    }
}
