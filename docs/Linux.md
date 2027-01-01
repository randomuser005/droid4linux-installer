# Linux installation

Use an x86-64 computer with virtualization enabled, working graphics drivers and access to KVM. The installer AppImage includes a private Qt runtime for both the installer and the native programs. KDE is optional. An X11 display or XWayland is required to embed QEMU. On a Wayland desktop, enable XWayland and check that `echo "$DISPLAY"` prints a display number. Keep the distribution's graphics stack and glibc installed.

## First run

Download the installer, make it executable and open it as a regular desktop user.

```sh
chmod +x droid4linux-installer-x86_64.AppImage
app=./droid4linux-installer-x86_64.AppImage
"$app" plan
"$app" diagnose
```

If FUSE is unavailable, insert `--appimage-extract-and-run` just after the executable. Use **Install Linux components** on the setup page, review the packages, approve the system prompt and recheck the results. For an existing installation, open **Change image or reinstall** to see this page. In a terminal, `"$app" components` requests installation of the packages shown by `plan`. APT, DNF and pacman may install or update dependencies. This step uses your distribution's repositories and needs a network connection. The installer itself runs as your user.

Verify that `qemu-system-x86_64 --version` reports at least 9.2, `qemu-system-x86_64 -display help` lists SDL and `qemu-system-x86_64 -device virtio-gpu-gl-pci,help` works. Older distribution releases can ship an incompatible QEMU even after a successful package installation. Use a supported distribution upgrade or its official backports. The package step leaves the kernel, firmware settings, user groups and graphics driver configuration to the administrator.

## Debian, Ubuntu and derivatives

Use a current release such as Debian 13 or Ubuntu 26.04. Older LTS versions may lack the required QEMU. Linux Mint and other derivatives use the package family reported by `ID_LIKE`. Refresh your package index before installation.

```sh
sudo apt update
sudo apt install qemu-system-x86 qemu-system-gui qemu-system-modules-opengl qemu-utils \
  adb libarchive-tools e2fsprogs curl mesa-utils vulkan-tools pulseaudio-utils pciutils
```

The [Debian display package](https://packages.debian.org/trixie/amd64/qemu-system-gui/filelist) and [Ubuntu display package](https://packages.ubuntu.com/resolute/all/qemu-system-gui/filelist) provide SDL. The [OpenGL modules](https://packages.ubuntu.com/en/resolute/otherosfs/qemu-system-modules-opengl) enable VirGL.

## Fedora and compatible DNF systems

```sh
sudo dnf install qemu-system-x86 qemu-img qemu-ui-sdl qemu-audio-sdl qemu-audio-pa \
  qemu-device-display-virtio-gpu-gl qemu-device-usb-host android-tools bsdtar \
  e2fsprogs curl glx-utils vulkan-tools pulseaudio-utils pciutils
```

Fedora distributes [SDL](https://packages.fedoraproject.org/pkgs/qemu/qemu-ui-sdl/), [accelerated virtio graphics](https://packages.fedoraproject.org/pkgs/qemu/qemu-device-display-virtio-gpu-gl/) and [USB passthrough](https://packages.fedoraproject.org/pkgs/qemu/qemu-device-usb-host/) separately. Availability varies on enterprise derivatives. On immutable systems, use your host's package layering mechanism and reboot as required.

## Arch, CachyOS and Manjaro

Start with a fully updated system. Avoid partial upgrades.

```sh
sudo pacman -S --needed qemu-desktop android-tools libarchive e2fsprogs curl \
  mesa-utils vulkan-tools libpulse pciutils
```

## NixOS

NixOS requires [AppImage support](https://wiki.nixos.org/wiki/AppImage) and a loader for the installed native executables. One declarative setup is shown below. Merge it with the existing system configuration, rebuild and log in again. Enable XWayland in your compositor.

```nix
{ pkgs, ... }: {
  programs.appimage.enable = true;
  programs.appimage.binfmt = true;
  programs.nix-ld.enable = true;
  programs.nix-ld.libraries = with pkgs; [
    stdenv.cc.cc.lib libGL glib dbus fontconfig freetype zlib zstd
    libxkbcommon xorg.libX11 xorg.libxcb xorg.libXau xorg.libXdmcp
  ];
  environment.systemPackages = with pkgs; [
    qemu android-tools libarchive e2fsprogs curl mesa-demos vulkan-tools pulseaudio pciutils
  ];
}
```

The **components** command uses `nix profile install` for user packages if you prefer a profile over `environment.systemPackages`. It does not edit your NixOS configuration or enable the loader. Check your nixpkgs revision for package renames or missing SDL support. On other distributions install equivalent packages and run `diagnose` again.

## Finish

Choose FOSS, GApps or a local ISO, then open the manager. Choose **Install Android** for persistent storage. If KVM fails, inspect `ls -l /dev/kvm` and `id`. Ask your administrator for device access if needed. Avoid running the manager as root.
