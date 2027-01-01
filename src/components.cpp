#include "components.h"
#include <QFile>
#include <QStandardPaths>
#include <unistd.h>

// Only choose fixed, reviewed argv lists. Never execute text from os-release.
QStringList packageCommand(const QStringList &ids)
{
    if (ids.contains("nixos"))
        return {"nix",
                "--extra-experimental-features",
                "nix-command flakes",
                "profile",
                "install",
                "nixpkgs#qemu",
                "nixpkgs#android-tools",
                "nixpkgs#libarchive",
                "nixpkgs#e2fsprogs",
                "nixpkgs#curl",
                "nixpkgs#mesa-demos",
                "nixpkgs#vulkan-tools",
                "nixpkgs#pulseaudio"};
    if (ids.contains("ubuntu") || ids.contains("debian"))
        return {"/usr/bin/apt-get",
                "install",
                "-y",
                "qemu-system-x86",
                "qemu-system-gui",
                "qemu-system-modules-opengl",
                "qemu-utils",
                "adb",
                "libarchive-tools",
                "e2fsprogs",
                "curl",
                "mesa-utils",
                "vulkan-tools",
                "pulseaudio-utils",
                "pciutils"};
    if (ids.contains("fedora") || ids.contains("rhel"))
        return {"/usr/bin/dnf",
                "install",
                "-y",
                "qemu-system-x86",
                "qemu-img",
                "qemu-ui-sdl",
                "qemu-audio-sdl",
                "qemu-audio-pa",
                "qemu-device-display-virtio-gpu-gl",
                "qemu-device-usb-host",
                "android-tools",
                "bsdtar",
                "e2fsprogs",
                "curl",
                "glx-utils",
                "vulkan-tools",
                "pulseaudio-utils",
                "pciutils"};
    if (ids.contains("arch") || ids.contains("manjaro") || ids.contains("cachyos"))
        return {"/usr/bin/pacman", "-S",         "--needed",  "--noconfirm", "qemu-desktop",
                "android-tools",   "libarchive", "e2fsprogs", "curl",        "mesa-utils",
                "vulkan-tools",    "libpulse",   "pciutils"};
    return {};
}

QStringList components(bool gui)
{
    QFile file("/etc/os-release");
    if (!file.open(QFile::ReadOnly))
        return {};
    QStringList ids;
    while (!file.atEnd()) {
        const auto line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith("ID=") || line.startsWith("ID_LIKE="))
            ids.append(line.section('=', 1).remove('"').remove('\'').split(' ', Qt::SkipEmptyParts));
    }
    auto cmd = packageCommand(ids);
    if (cmd.isEmpty() || cmd.first() == "nix" || geteuid() == 0)
        return cmd;
    cmd.prepend(gui ? "/usr/bin/pkexec" : "/usr/bin/sudo");
    return cmd;
}
