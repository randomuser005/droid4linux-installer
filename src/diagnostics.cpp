#include <QCoreApplication>
#include "diagnostics.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QThread>
#include <QVersionNumber>
#include <fcntl.h>
#include <linux/kvm.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {
QString readFile(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

QString probe(const QString &name, const QStringList &args) {
    QProcess proc;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    proc.setProcessEnvironment(env);
    proc.start(name, args);
    if (!proc.waitForFinished(5000)) {
        proc.kill();
        proc.waitForFinished(1000);
        return {};
    }
    return QString::fromUtf8(proc.readAllStandardOutput());
}

QString capture(const QString &text, const QString &pattern) {
    return QRegularExpression(pattern).match(text).captured(1).trimmed();
}

Check checkKvm(bool amd) {
    int fd = ::open("/dev/kvm", O_RDWR | O_CLOEXEC);
    const QString module = amd ? "kvm_amd" : "kvm_intel";
    if (fd < 0) {
        if (errno == EACCES || errno == EPERM)
            return {"KVM", Check::Error, QCoreApplication::translate("Installer", "Permission denied"),
                QCoreApplication::translate("Installer", "Run ls -l /dev/kvm and id. If the kvm group owns the device and has read/write access, ") +
                QCoreApplication::translate("Installer", "ask your administrator to add your account to that group. Sign out and back in, then recheck.")};
        return {"KVM", Check::Error, QCoreApplication::translate("Installer", "/dev/kvm unavailable"),
            QCoreApplication::translate("Installer", "Enable CPU virtualization in firmware. Check the host module with lsmod | grep kvm. ") +
            QCoreApplication::translate("Installer", "If missing, an administrator can load it with sudo modprobe ") + module + "."};
    }
    const int vm = ioctl(fd, KVM_GET_API_VERSION, 0) == KVM_API_VERSION
        ? ioctl(fd, KVM_CREATE_VM, 0) : -1;
    close(fd);
    if (vm < 0)
        return {"KVM", Check::Error, QCoreApplication::translate("Installer", "VM creation failed"),
                QCoreApplication::translate("Installer", "Check firmware virtualization, nested VM support and conflicting hypervisors. Inspect kernel logs for KVM errors.")};
    close(vm);
    return {"KVM", Check::Pass, QCoreApplication::translate("Installer", "Created a test VM"), QCoreApplication::translate("Installer", "The empty test VM was closed immediately. No guest code ran.")};
}
}

Report diagnose() {
    Report r;
    const auto cpu = readFile("/proc/cpuinfo");
    const bool amd = cpu.contains("AuthenticAMD");
    const auto kvm = checkKvm(amd);
    const bool flags = cpu.contains(" vmx ") || cpu.contains(" svm ");
    r.checks << Check{QCoreApplication::translate("Installer", "Virtualization"), flags || kvm.level == Check::Pass ? Check::Pass : Check::Error,
        flags ? (amd ? "AMD-V / SVM" : "Intel VT-x / VMX") : (kvm.level == Check::Pass ? QCoreApplication::translate("Installer", "Available through KVM") : QCoreApplication::translate("Installer", "CPU flags unavailable")),
        kvm.level == Check::Pass ? QCoreApplication::translate("Installer", "Hardware virtualization is working. You can keep your current firmware settings.") :
        QCoreApplication::translate("Installer", "In BIOS/UEFI, enable ") + QString(amd ? "SVM Mode (AMD-V)" : "Intel Virtualization Technology (VT-x)") +
        QCoreApplication::translate("Installer", ". Save and restart. Inside another VM, enable nested virtualization on the outer host.")} << kvm;

    const QString memory = readFile("/proc/meminfo");
    const double available = capture(memory, R"(MemAvailable:\s*(\d+))").toDouble() / 1048576;
    const double total = capture(memory, R"(MemTotal:\s*(\d+))").toDouble() / 1048576;
    r.totalGiB = int(total);
    r.availableGiB = int(available);
    r.memory = qBound(2, r.availableGiB / 2, 4);
    r.cpuCount = qMax(1,QThread::idealThreadCount());
    r.cores = qBound(1, r.cpuCount / 2, 4);
    r.checks << Check{QCoreApplication::translate("Installer", "Memory"), available < 2 ? Check::Error : available < 4 ? Check::Warning : Check::Pass,
        QString(QCoreApplication::translate("Installer", "%1 GiB available of %2 GiB")).arg(available, 0, 'f', 1).arg(total, 0, 'f', 1),
        QCoreApplication::translate("Installer", "Close memory-intensive applications before booting. The guest needs at least 2 GiB. Leave memory for Linux.")};
    r.checks << Check{QCoreApplication::translate("Installer", "Processor"), r.cpuCount >= 4 ? Check::Pass : Check::Warning,
        QString(QCoreApplication::translate("Installer", "%1 logical CPUs")).arg(r.cpuCount), QCoreApplication::translate("Installer", "Start with half of your logical CPUs, up to four. The VM accepts 1–16 vCPUs.")};
    QDir dir(baseDir());
    while (!dir.exists() && !dir.isRoot())
        dir = QDir(QFileInfo(dir.absolutePath()).absolutePath());
    const double free = QStorageInfo(dir).bytesAvailable() / 1073741824.0;
    r.checks << Check{QCoreApplication::translate("Installer", "Storage"), free >= 3 ? Check::Pass : Check::Warning,
        QString(QCoreApplication::translate("Installer", "%1 GiB free")).arg(free, 0, 'f', 1),
        QCoreApplication::translate("Installer", "Allow about 3 GiB per new image. Local images are copied so the original file can be moved later.")};

    const QString qemu = "qemu-system-x86_64";
    const auto version = capture(probe(qemu, {"--version"}), R"(version (\d+\.\d+(?:\.\d+)?))");
    const auto opts = probe(qemu, {"-device", "virtio-gpu-gl-pci,help"});
    const bool sdl = probe(qemu, {"-display", "help"}).split('\n').contains("sdl");
    const bool qemuOk = QVersionNumber::fromString(version) >= QVersionNumber(9, 2) && sdl;
    r.checks << Check{"QEMU", qemuOk ? Check::Pass : Check::Error,
        version.isEmpty() ? QCoreApplication::translate("Installer", "Not found") : version + (sdl ? QCoreApplication::translate("Installer", " with SDL") : QCoreApplication::translate("Installer", " without SDL")),
        QCoreApplication::translate("Installer", "Install QEMU 9.2+ with SDL, KVM and user networking. On Arch or CachyOS, install qemu-desktop.")};
    const auto egl = probe("eglinfo", {"-B"});
    const auto vk = probe("vulkaninfo", {"--summary"});
    const auto renderer = capture(egl, R"(OpenGL core profile renderer: ([^\n]+))");
    const auto gpu = capture(vk, R"(deviceName\s*=\s*([^\n]+))");
    const bool virgl = opts.contains("virtio-gpu-gl-pci options:");
    const bool software = renderer.contains("llvmpipe", Qt::CaseInsensitive) || renderer.contains("softpipe", Qt::CaseInsensitive);
    r.checks << Check{"GPU / VirGL", !virgl ? Check::Error : (renderer.isEmpty() || software) ? Check::Warning : Check::Pass,
        !virgl ? QCoreApplication::translate("Installer", "Missing virtio-gpu-gl-pci") : !renderer.isEmpty() ? renderer : gpu.isEmpty() ? QCoreApplication::translate("Installer", "EGL unconfirmed") : gpu,
        QCoreApplication::translate("Installer", "Install virglrenderer, QEMU OpenGL support and the correct graphics driver. Run eglinfo -B to check hardware rendering. Verify acceleration inside Android after boot.")};
    r.venus = opts.contains("venus=") && opts.contains("blob=") && opts.contains("hostmem=")
        && !gpu.isEmpty() && !gpu.contains("llvmpipe", Qt::CaseInsensitive);
    r.checks << Check{"Vulkan", r.venus ? Check::Pass : Check::Warning,
        r.venus ? QCoreApplication::translate("Installer", "Venus available for testing") : QCoreApplication::translate("Installer", "Venus unavailable"),
        QCoreApplication::translate("Installer", "Use VirGL first. Host Vulkan support does not guarantee guest Vulkan. Check vulkaninfo --summary and the vendor's Vulkan driver.")};
    const bool noDisplay = qEnvironmentVariableIsEmpty("DISPLAY");
    r.checks << Check{QCoreApplication::translate("Installer", "Display"), noDisplay ? Check::Warning : Check::Pass,
        noDisplay ? QCoreApplication::translate("Installer", "No graphical session") : QCoreApplication::translate("Installer", "X11 / XWayland embedding"),
        QCoreApplication::translate("Installer", "Enable X11 or XWayland for the integrated player.")};
    for (const QString &name : {QString("bsdtar"), QString("curl"), QString("adb"), QString("qemu-img"), QString("mke2fs")}) {
        auto path = QStandardPaths::findExecutable(name);
        if (path.isEmpty() && name=="mke2fs") path=QStandardPaths::findExecutable(name,{"/usr/sbin","/sbin"});
        r.checks << Check{name, !path.isEmpty() ? Check::Pass : name == "bsdtar" ? Check::Error : Check::Warning,
            path.isEmpty() ? QCoreApplication::translate("Installer", "Not found") : path,
            name=="qemu-img" || name=="mke2fs" ? QCoreApplication::translate("Installer","Install QEMU tools and e2fsprogs to create Android disks.") :
            name == "adb" ? QCoreApplication::translate("Installer", "Install Android Platform Tools and put adb on PATH for boot detection and Launcher3 setup.") :
            name == "curl" ? QCoreApplication::translate("Installer", "Install curl for downloads and GitHub updates. Local ISOs work offline.") :
            QCoreApplication::translate("Installer", "Install bsdtar from libarchive to read Bliss OS images.")};
    }
    return r;
}

bool Report::blocked() const {
    for (const auto &check : checks)
        if (check.level == Check::Error)
            return true;
    return false;
}

QString Report::describe() const {
    QStringList lines;
    for (const auto &c : checks) {
        lines << QString("[%1] %2: %3").arg(c.level == Check::Pass ? "OK" : c.level == Check::Error ? QCoreApplication::translate("Installer", "FAIL") : QCoreApplication::translate("Installer", "WARN"), c.name, c.result);
        if (c.level != Check::Pass)
            lines << "  " + c.advice;
    }
    lines << QString(QCoreApplication::translate("Installer", "Recommended: --memory %1 --cores %2 --graphics virgl")).arg(memory).arg(cores);
    return lines.join('\n');
}

QString Report::validate(const Options &opt) const {
    if (blocked())
        return QCoreApplication::translate("Installer", "Resolve the failed checks and try again.");
    if (opt.memory > availableGiB)
        return QCoreApplication::translate("Installer", "Insufficient available memory. Reduce guest RAM or close applications.");
    if (opt.venus && !venus)
        return QCoreApplication::translate("Installer", "Venus is unavailable. Select VirGL.");
    return {};
}
