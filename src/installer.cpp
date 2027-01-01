#include "installer.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLockFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTemporaryFile>
#include <QThread>
#include <QVersionNumber>
#include <stdexcept>
#include <csignal>

namespace {
const QString repo = "randomuser005/droid4linux";
const QString asset = "droid4linux-linux-x86_64";
const QString api = "https://api.github.com/repos/" + repo + "/releases/latest";
const QString config = "/installation.json";
const QString manager = "/droid4linux-installer";

struct Image {
    QString directory, variant, hash;
    qint64 bytes;
    QString filename() const {
        return "Bliss-v16.9.7-x86_64-OFFICIAL-" + variant + "-20241011.iso";
    }
    QString url() const {
        return "https://downloads.sourceforge.net/project/blissos-x86/Official/BlissOS16/"
            + directory + "/Generic/" + filename();
    }
};

const Image foss{"FOSS", "foss", "735cb962ec6bd92b62eb82a812831a38d79a0dfdf12b7973d2d0f7ab001ba68e", 2342518784};
const Image gapps{"Gapps", "gapps", "17137711fb42236640ac6fe4421fcb3bd15710065fcf75c20807c018f42e3751", 2429550592};

[[noreturn]] void fail(const QString &message) {
    throw std::runtime_error(message.toStdString());
}

volatile std::sig_atomic_t interrupted=0;

void checkCancel() {
    if (interrupted || QThread::currentThread()->isInterruptionRequested())
        fail(QCoreApplication::translate("Installer", "Cancelled."));
}

QString dataDir() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
}

void mkdir(const QString &dir) {
    if (!QDir().mkpath(dir))
        fail(QCoreApplication::translate("Installer", "Cannot create ") + dir);
}

void save(const QString &path, const QByteArray &data, bool executable = false) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
        fail(QCoreApplication::translate("Installer", "Cannot write ") + path + ". " + file.errorString());
    if (executable && !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner))
        fail(QCoreApplication::translate("Installer", "Cannot mark executable: ") + path);
    if (!file.commit())
        fail(QCoreApplication::translate("Installer", "Cannot save ") + path + ". " + file.errorString());
}

QByteArray read(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        fail(QCoreApplication::translate("Installer", "Cannot read ") + path);
    return file.readAll();
}

void execute(QProcess &process, const QString &tool, const QStringList &args, int seconds,
             std::function<void()> tick = {}) {
    process.start(tool, args);
    if (!process.waitForStarted(5000))
        fail(QCoreApplication::translate("Installer", "Cannot start ") + tool + QCoreApplication::translate("Installer", ". Check that it is installed."));
    QElapsedTimer timer;
    timer.start();
    while (!process.waitForFinished(150) && process.state() != QProcess::NotRunning) {
        if (interrupted || QThread::currentThread()->isInterruptionRequested() || timer.elapsed() > seconds * 1000LL) {
            process.kill();
            process.waitForFinished(3000);
            checkCancel();
            fail(tool + QCoreApplication::translate("Installer", " timed out."));
        }
        if (tick)
            tick();
    }
    checkCancel();
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        fail(tool + QCoreApplication::translate("Installer", " failed. ") + QString::fromUtf8(process.readAllStandardError()).trimmed().left(600));
}

void download(const QString &url, const QString &path, qint64 size, const QString &title,
              const Progress &progress, int timeout) {
    progress(title, -1);
    QProcess curl;
    // Ignore user curl configuration and allow HTTPS redirects only.
    execute(curl, "curl", {"-q", "--fail", "--silent", "--show-error", "--location",
        "--proto", "=https", "--proto-redir", "=https", "--connect-timeout", "8",
        "--speed-limit", "1024", "--speed-time", "45", "--max-filesize", QString::number(size),
        "--user-agent", "droid4linux-installer/" INSTALLER_VERSION, "--output", path, url},
        timeout, [&] {
            const qint64 bytes = QFileInfo(path).size();
            progress(title + QString(" (%1 MiB)").arg(bytes / 1048576),
                     int(qMin<qint64>(99, bytes * 100 / size)));
        });
}

QString digest(QFile &in, const Progress &progress, QFile *copy = nullptr) {
    if (!in.open(QIODevice::ReadOnly) || in.size() <= 0)
        fail(QCoreApplication::translate("Installer", "Cannot read ") + in.fileName());
    QCryptographicHash hash(QCryptographicHash::Sha256);
    int last = -1;
    while (!in.atEnd()) {
        checkCancel();
        const QByteArray chunk = in.read(1024 * 1024);
        if (chunk.isEmpty())
            fail(QCoreApplication::translate("Installer", "Failed to read ") + in.fileName());
        hash.addData(chunk);
        if (copy && copy->write(chunk) != chunk.size())
            fail(QCoreApplication::translate("Installer", "Cannot copy the ISO. ") + copy->errorString());
        int percent = int(100 * in.pos() / qMax<qint64>(1, in.size()));
        if (percent != last) {
            last = percent;
            progress(copy ? QCoreApplication::translate("Installer", "Copying local ISO…") : QCoreApplication::translate("Installer", "Verifying SHA-256…"), percent);
        }
    }
    return QString::fromLatin1(hash.result().toHex());
}

void validateImage(const QString &path) {
    QFile image(path);
    if (!image.open(QIODevice::ReadOnly) || !image.seek(32769) || image.read(5) != "CD001")
        fail(QCoreApplication::translate("Installer", "Choose an ISO 9660 image of Bliss OS."));
    QProcess tar;
    execute(tar, "bsdtar", {"-tf", path, "kernel", "initrd.img"}, 90);
    const auto contents = tar.readAllStandardOutput().split('\n');
    if (!contents.contains("kernel") || !contents.contains("initrd.img"))
        fail(QCoreApplication::translate("Installer", "Incompatible ISO. Expected kernel and initrd.img at the root."));
}

QString prepareImage(const Options &opt, const Progress &progress) {
    const QString dir = baseDir() + "/images/";
    mkdir(dir);
    const bool local = !opt.iso.isEmpty();
    const Image &image = opt.source == "gapps" ? gapps : foss;
    if (!local) {
        QFile cached(dir + image.hash + ".iso");
        if (cached.exists() && digest(cached, progress) == image.hash) {
            validateImage(cached.fileName());
            return cached.fileName();
        }
        if (opt.offline)
            fail(QCoreApplication::translate("Installer", "No verified cached image. Select a local ISO or enable downloads."));
    }
    const qint64 needed = local ? QFileInfo(opt.iso).size() : image.bytes;
    const qint64 available = QStorageInfo(dir).bytesAvailable();
    if (available >= 0 && available < needed + 64 * 1024 * 1024)
        fail(QCoreApplication::translate("Installer", "Not enough free space to store the ISO. Free up space and try again."));
    QTemporaryFile stage(dir + ".image-XXXXXX");
    if (!stage.open())
        fail(QCoreApplication::translate("Installer", "Cannot stage ISO. ") + stage.errorString());
    QString hash;
    if (local) {
        if (!QFileInfo(opt.iso).isFile())
            fail(QCoreApplication::translate("Installer", "Choose a readable local ISO file."));
        validateImage(opt.iso);
        QFile input(opt.iso);
        if (QFileInfo(opt.iso).absolutePath()==QDir(dir).absolutePath() &&
            QFileInfo(opt.iso).fileName()==digest(input,progress)+".iso")
            return opt.iso;
        input.close();
        hash = digest(input, progress, &stage);
        if (!stage.flush())
            fail(QCoreApplication::translate("Installer", "Cannot save the ISO. Check available space."));
        stage.close();
    } else {
        stage.close();
        download(image.url(), stage.fileName(), image.bytes,
                 QCoreApplication::translate("Installer", "Downloading ") + image.filename(), progress, 7200);
        QFile input(stage.fileName());
        hash = digest(input, progress);
        if (hash != image.hash)
            fail(QCoreApplication::translate("Installer", "Bliss OS checksum mismatch. The download was discarded."));
    }
    validateImage(stage.fileName());
    const QString path = dir + hash + ".iso";
    if (::rename(QFile::encodeName(stage.fileName()).constData(), QFile::encodeName(path).constData()) != 0)
        fail(QCoreApplication::translate("Installer", "Cannot save the verified ISO."));
    stage.setAutoRemove(false);
    return path;
}

QString binary(const QString &version) {
    static const QRegularExpression format(R"(^[0-9]+[.][0-9]+[.][0-9]+$)");
    if (!format.match(version).hasMatch())
        fail(QCoreApplication::translate("Installer", "Invalid emulator version."));
    return baseDir() + "/bin/" + version + "/" + asset;
}

void installRuntime() {
    const auto source=QCoreApplication::applicationDirPath()+"/runtime";
    if (!QFileInfo(source+"/lib/libQt6Core.so.6").isFile()) return;
    const auto root=baseDir()+"/runtime";
    if (QFileInfo(root).isSymLink()) fail("Unsafe runtime directory");
    if (QFileInfo(source).canonicalFilePath()!=QFileInfo(root).canonicalFilePath()) {
        QDirIterator it(source,QDir::Files|QDir::NoSymLinks,QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const auto path=it.next();
            const auto dest=root+path.mid(source.size());
            const auto parent=QFileInfo(dest).absolutePath();
            mkdir(parent);
            if (!QDir(parent).canonicalPath().startsWith(QDir(root).canonicalPath()+"/") &&
                QDir(parent).canonicalPath()!=QDir(root).canonicalPath()) fail("Invalid runtime path");
            save(dest,read(path));
        }
    }
    save(baseDir()+"/qt.conf","[Paths]\nPrefix=runtime\n");
}

void deploy(const QString &version, const QByteArray &bytes, const QString &sha,
            const Progress &progress) {
    progress(QCoreApplication::translate("Installer", "Verifying droid4linux ") + version + "…", -1);
    if (QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex() != sha.toLatin1())
        fail(QCoreApplication::translate("Installer", "Emulator checksum mismatch. The previous installation is unchanged."));
    const auto dest = binary(version);
    mkdir(QFileInfo(dest).absolutePath());
    QTemporaryDir test(baseDir() + "/.smoke-XXXXXX");
    if (!test.isValid())
        fail(QCoreApplication::translate("Installer", "Cannot prepare the emulator for testing."));
    const auto path = test.filePath(asset);
    save(path, bytes, true);
    QProcess smoke;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("QT_QPA_PLATFORM", "offscreen");
    env.insert("QT_QUICK_BACKEND", "software");
    smoke.setProcessEnvironment(env);
    const auto runtime=baseDir()+"/runtime";
    if (QFileInfo(runtime+"/lib/libQt6Core.so.6").isFile()) {
        env.insert("LD_LIBRARY_PATH",runtime+"/lib");
        smoke.setProcessEnvironment(env);
        save(test.filePath("qt.conf"),"[Paths]\nPrefix=../runtime\n");
        save(QFileInfo(dest).absolutePath()+"/qt.conf","[Paths]\nPrefix=../../runtime\n");
    }
    execute(smoke, path, {"--smoke-test"}, 25);
    save(dest, bytes, true);
}

QString update(QJsonObject &state, const Progress &progress) {
    const auto release = latestRelease(progress);
    const auto current = state["version"].toString();
    if (QVersionNumber::fromString(release.version) <= QVersionNumber::fromString(current))
        return "droid4linux " + current + QCoreApplication::translate("Installer", " is up to date.");
    QTemporaryFile bundle(baseDir() + "/.update-XXXXXX");
    if (!bundle.open())
        fail(QCoreApplication::translate("Installer", "Cannot stage the emulator update."));
    bundle.close();
    download(release.url, bundle.fileName(), 256 * 1024 * 1024,
             QCoreApplication::translate("Installer", "Downloading droid4linux ") + release.version, progress, 180);
    deploy(release.version, read(bundle.fileName()), release.sha, progress);
    state["version"] = release.version;
    return QCoreApplication::translate("Installer", "Updated droid4linux to ") + release.version + ".";
}

QString quotedExec(QString path) {
    if (path.contains('\n') || path.contains('\r'))
        fail(QCoreApplication::translate("Installer", "Invalid application directory."));
    path.replace("\\", "\\\\").replace("\"", "\\\"").replace("$", "\\$").replace("`", "\\`")
        .replace("%", "%%");
    return "\"" + path + "\"";
}

void saveDesktopEntry(const QString &path, const QString &name, const QString &namePt,
                      const QString &generic, const QString &genericPt, const QString &comment,
                      const QString &commentPt, const QString &exec, const QString &wmClass) {
    const QString body =
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=" + name + "\n"
        "Name[pt]=" + namePt + "\n"
        "GenericName=" + generic + "\n"
        "GenericName[pt]=" + genericPt + "\n"
        "Comment=" + comment + "\n"
        "Comment[pt]=" + commentPt + "\n"
        "Exec=" + exec + "\n"
        "Icon=" + QString(wmClass=="droid4linux-installer" ? "droid4linux-installer" : "droid4linux") + "\n"
        "StartupWMClass=" + wmClass + "\n"
        "Categories=System;Emulator;\n"
        "Keywords=Android;Bliss;Emulator;VM;\n"
        "Terminal=false\n";
    save(path, body.toUtf8());
}

void installLauncher() {
    const auto launcher = baseDir() + manager;
    save(launcher, read(QCoreApplication::applicationFilePath()), true);
    const QString apps = dataDir() + "/applications";
    mkdir(apps);
    const QString icons = dataDir() + "/icons/hicolor/256x256/apps";
    mkdir(icons);
    save(icons + "/droid4linux.png", read(":/assets/player.png"));
    save(icons + "/droid4linux-installer.png",read(":/logo-256.png"));
    QFile::remove(apps + "/io.github.randomuser005.droid4linux.desktop");
    const auto quote = quotedExec(launcher);
    saveDesktopEntry(apps + "/droid4linux.desktop",
        "droid4linux Manager", "Gerenciador de instâncias do droid4linux",
        "Android instance manager", "Gerenciador de instâncias do Android",
        "Manage Android instances on Linux", "Gerencie instâncias do Android no Linux",
        quote + " launch --manager", "droid4linux");
    saveDesktopEntry(apps + "/droid4linux-default.desktop",
        "droid4linux Default Instance", "Iniciar instância padrão do droid4linux",
        "Default Android instance", "Instância padrão do Android",
        "Start the default Android instance directly", "Inicie diretamente a instância padrão do Android",
        quote + " launch --default", "droid4linux");
    saveDesktopEntry(apps + "/droid4linux-installer.desktop",
        "droid4linux Installer & Updates", "Instalador e atualizações do droid4linux",
        "Installer and update manager", "Instalador e gerenciador de atualizações",
        "Install or update droid4linux from GitHub", "Instale ou atualize o droid4linux direto do GitHub",
        quote, "droid4linux-installer");
}
}

ReleaseInfo latestRelease(const Progress &progress) {
    QTemporaryFile metadata(baseDir() + "/.release-XXXXXX");
    if (!metadata.open())
        fail(QCoreApplication::translate("Installer", "Cannot prepare the GitHub release check."));
    metadata.close();
    download(api, metadata.fileName(), 2000000, QCoreApplication::translate("Installer", "Checking GitHub for emulator updates…"), progress, 12);
    const auto release = QJsonDocument::fromJson(read(metadata.fileName())).object();
    const auto tag = release["tag_name"].toString();
    const auto version = tag.mid(1);
    if (!tag.startsWith('v') || release["draft"].toBool(true) || release["prerelease"].toBool(true))
        fail(QCoreApplication::translate("Installer", "Expected a published GitHub release."));
    binary(version);
    for (const auto &item : release["assets"].toArray()) {
        const auto file = item.toObject();
        if (file["name"].toString() != asset)
            continue;
        const QString sha = file["digest"].toString();
        if (!QRegularExpression("^sha256:[0-9a-f]{64}$").match(sha).hasMatch())
            fail(QCoreApplication::translate("Installer", "The GitHub release has no valid SHA-256 digest."));
        return {tag, version, "https://github.com/" + repo + "/releases/download/" + tag + "/" + asset,
                sha.mid(7)};
    }
    fail(QCoreApplication::translate("Installer", "The latest release does not contain ") + asset + ".");
}

QString baseDir() {
    return dataDir() + "/droid4linux";
}

QJsonObject installed() {
    const auto path = baseDir() + config;
    if (!QFileInfo::exists(path))
        return {};
    auto state = QJsonDocument::fromJson(read(path)).object();
    binary(state["version"].toString());
    return state;
}

QString run(const Options &opt, const Progress &progress) {
    mkdir(baseDir());
    QLockFile lock(baseDir() + "/installer.lock");
    if (!lock.tryLock())
        fail(QCoreApplication::translate("Installer", "Another installation or update is in progress."));
    if (opt.command=="image") {
        std::signal(SIGTERM, [](int){ interrupted=1; });
        return prepareImage(opt,progress);
    }
    auto state = installed();
    QString message;
    if (opt.command == "install") {
        const auto image = prepareImage(opt, progress);
        installRuntime();
        const auto version = state["version"].toString();
        if (version.isEmpty() || QVersionNumber::fromString(version) <= QVersionNumber::fromString(BUNDLE_VERSION)) {
            deploy(BUNDLE_VERSION, read(":/emulator"), BUNDLE_SHA, progress);
            state["version"] = BUNDLE_VERSION;
        }
        state["iso"] = image;
        if (!opt.iso.isEmpty()) {
            if (opt.iso!=image || state["imageName"].toString().isEmpty())
                state["imageName"]=QFileInfo(opt.iso).fileName();
        } else state.remove("imageName");
        state["source"] = opt.iso.isEmpty() ? opt.source : "local";
        state["automatic"] = opt.automatic;
        state["memory"] = opt.memory;
        state["cores"] = opt.cores;
        state["venus"] = opt.venus;
        state.remove("separate");
        state["checked"] = 0;
        QString warning;
        if (opt.automatic && !opt.offline) {
            try {
                update(state, progress);
                state["checked"] = QDateTime::currentSecsSinceEpoch();
            } catch (const std::exception &e) {
                checkCancel();
                warning = QCoreApplication::translate("Installer", " Update check skipped. ") + QString::fromUtf8(e.what());
            }
        }
        message = QCoreApplication::translate("Installer", "Installed droid4linux ") + state["version"].toString() + "." + warning;
    } else {
        if (state.isEmpty())
            fail(QCoreApplication::translate("Installer", "Install droid4linux first."));
        message = update(state, progress);
        state["checked"] = QDateTime::currentSecsSinceEpoch();
    }
    installLauncher();
    save(baseDir() + config, QJsonDocument(state).toJson());
    return message;
}

QString uninstall(bool keepData)
{
    const auto base = baseDir();
    if (QFileInfo(base).isSymLink() || !QFileInfo(base + config).isFile())
        fail(QCoreApplication::translate("Installer", "No managed installation found."));
    QLockFile lock(base + "/installer.lock");
    if (!lock.tryLock())
        fail(QCoreApplication::translate("Installer", "Another installation or update is in progress."));

    // Hold the same per-user lock as the manager until the last file is removed.
    const auto suffix = QCryptographicHash::hash(dataDir().toUtf8(), QCryptographicHash::Sha256).toHex().left(16);
    QLockFile ui(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation)
                 + "/droid4linux-ui-" + QString::fromLatin1(suffix) + ".lock");
    if (!ui.tryLock())
        fail(QCoreApplication::translate("Installer", "Close the manager and all players before uninstalling."));

    // Never follow paths from the image setting or a saved instance.
    const auto remove = [](const QString &path, bool tree = false) {
        const QFileInfo entry(path);
        if (!entry.exists() && !entry.isSymLink())
            return;
        const bool ok = tree && entry.isDir() && !entry.isSymLink()
                      ? QDir(path).removeRecursively() : QFile::remove(path);
        if (!ok)
            fail(QCoreApplication::translate("Installer", "Could not remove %1.").arg(path));
    };
    if (!keepData) {
        remove(base + "/vms", true);
        remove(base + "/images", true);
        remove(base + "/machines.json");
        remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
               + "/droid4linux/droid4linux.conf");
    }
    remove(base + "/bin", true);
    remove(base + "/runtime",true);
    remove(base + "/qt.conf");
    for (const auto *name : {"droid4linux.desktop", "droid4linux-installer.desktop",
                             "droid4linux-default.desktop", "io.github.randomuser005.droid4linux.desktop"})
        remove(dataDir() + "/applications/" + name);
    remove(dataDir() + "/icons/hicolor/256x256/apps/droid4linux.png");
    remove(dataDir() + "/icons/hicolor/256x256/apps/droid4linux-installer.png");
    remove(base + manager);
    remove(base + config);
    lock.unlock();
    QDir().rmdir(base); // Only succeeds for an empty directory.
    return keepData
        ? QCoreApplication::translate("Installer", "Uninstalled. Images, instances and disks were kept in %1.").arg(base)
        : QCoreApplication::translate("Installer", "Uninstalled droid4linux and removed its images, instances and disks.");
}

bool hasNativeEmulator(const QJsonObject &state) {
    return QFileInfo(binary(state["version"].toString())).isExecutable();
}

int launch(const Progress &progress, bool offline, bool manager) {
    auto state = installed();
    if (state.isEmpty())
        fail(QCoreApplication::translate("Installer", "Install droid4linux first."));
    if (!offline && state["automatic"].toBool()
        && QDateTime::currentSecsSinceEpoch() - state["checked"].toInteger() >= 86400) {
        try {
            Options check;
            check.command = "update";
            progress(run(check, progress), 100);
            state = installed();
        } catch (const std::exception &e) {
            progress(QCoreApplication::translate("Installer", "Update skipped. ") + QString::fromUtf8(e.what()), -1);
        }
    }
    const QString path = binary(state["version"].toString());
    if (!QFileInfo(path).isExecutable())
        fail(QCoreApplication::translate("Installer", "Missing installation files. Please reinstall."));
    const QStringList args{manager ? "--manager" : "--default"};
    return QProcess::execute(path, args);
}
