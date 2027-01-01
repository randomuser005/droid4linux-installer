# droid4linux Installer

Install [droid4linux](https://github.com/randomuser005/droid4linux) for the current Linux user with a compact, animated Qt Widgets installer or the same installation engine from a terminal. The interface uses the project box logo, native desktop colors, standard file dialogs, keyboard shortcuts and system icons, following the [KDE Human Interface Guidelines](https://develop.kde.org/hig/).

[Download the x86-64 installer AppImage](https://github.com/randomuser005/droid4linux/releases/latest/download/droid4linux-installer-x86_64.AppImage) · [Release files and SHA-256 checksums](https://github.com/randomuser005/droid4linux/releases/latest)

> [!IMPORTANT]
> **Open manager** after installation and choose **Install Android** to keep apps and files on a virtual disk. Starting a Live session discards Android changes on restart or shutdown. New instances have network access by default. You can turn it off in the manager.

## Requirements

- Linux x86-64 with glibc 2.34 or later, hardware virtualization and KVM.
- The installer bundles Qt 6.8, the required QML modules, XCB support and plugins. The installed native executables share a private runtime. No separate Qt installation is needed for the packaged build.
- QEMU 9.2+ with SDL display and audio, Intel HDA, user networking, OpenGL and virtio-gpu-gl, virglrenderer, XCB, a working graphics driver, and X11 or XWayland.
- `bsdtar` from libarchive, `curl` for HTTPS downloads, and `adb` for Android diagnostics. Install `eglinfo` and `vulkaninfo` to identify the graphics stack.
- About 3 GiB of free space for each new reference image. Local images are copied to managed storage. For persistent Android, install `qemu-img` and `mke2fs` and leave about 8 GiB of working space.

See [Linux setup](docs/Linux.md) for Debian, Ubuntu, Fedora, Arch, CachyOS and NixOS. Choose **Install Linux components** to review the package list before authorizing changes. Package installation requires working distribution repositories. Use `plan` to preview the equivalent terminal command.

## Graphical installation

Make the download executable and run it as your regular user. You can use `--appimage-extract-and-run` immediately after the executable name if FUSE is unavailable.

```sh
chmod +x droid4linux-installer-x86_64.AppImage
./droid4linux-installer-x86_64.AppImage
```

1. Let the installer check your computer. Select **Details** for instructions and **Recheck** after fixing a problem. The assistant leaves firmware, kernel modules and account permissions unchanged.
2. Choose **Download Bliss OS 16.9.7** (FOSS or GApps) or **Use a local ISO file**. Set the automatic update preference and click **Install**.
3. Select **Open manager**. This is the only launch action in the installer and updater. Adjust hardware and choose **Install Android** for a persistent instance. In the player, press Ctrl+K to map keys.
4. Use **Set as default** to choose the instance for the direct desktop shortcut. The shortcut can start a temporary session if the chosen instance has no disk.

The installer, manager and player use Portuguese for Portuguese system locales and English otherwise. The following three menu entries are installed for the current user.

```
~/.local/share/applications/
  droid4linux.desktop             Manager (droid4linux --manager)
  droid4linux-default.desktop     Direct default instance (droid4linux --default)
  droid4linux-installer.desktop   Installer and updates (graphical helper)
```

The manager and player use the app logo. Installer & Updates retains the box logo.

![droid4linux setup in English](docs/installer.png)

<details>
<summary>Portuguese interface</summary>

![droid4linux setup in Portuguese](docs/installer-pt.png)

</details>

## System checks

The assistant checks CPU virtualization flags and the [Linux KVM API](https://docs.kernel.org/virt/kvm/api.html). It creates and immediately closes an empty VM to confirm the current account can use KVM. If the test fails, check the following.

| Finding | Suggested action |
| --- | --- |
| Virtualization unavailable | Enable Intel VT-x or AMD SVM in the host BIOS/UEFI. If Linux runs inside a VM, check nested virtualization on the outer host. |
| Missing `/dev/kvm` | Check the CPU-specific KVM module and kernel logs. A sandbox or container may hide the device. |
| KVM permission denied | Inspect `ls -l /dev/kvm` and `id`. Check your distribution's group or ACL policy. Sign out and back in after a group change. |
| Low memory | Close applications or lower the guest allocation. At least 2 GiB must be available for the VM. |
| GPU unconfirmed | Check driver installation, `eglinfo -B`, `vulkaninfo --summary` and `qemu-system-x86_64 -device virtio-gpu-gl-pci,help`. |
| Embedding unavailable | Enable X11 or XWayland for the integrated player. |

## Command line

Use `plan` to inspect the package list and `components` to install it. The manager calls `image --variant foss` or `image --variant gapps` to download or verify a cached ISO without changing the installation or default profile. These commands use the same digest check as installation. Only the absolute ISO path is written to standard output on success.

The CLI works without a display for diagnostics and installation. A graphical session is required to run the emulator.

```sh
installer=./droid4linux-installer-x86_64.AppImage
"$installer" diagnose
"$installer" install --variant foss --memory 4 --cores 4 --graphics virgl
"$installer" status
"$installer" launch --manager
```

Alternative installation commands select GApps explicitly or use a trusted local file.

```sh
"$installer" install --variant gapps
"$installer" install --iso "$HOME/Downloads/Bliss.iso" --offline --no-auto-update
```

| Command or flag | Behavior |
| --- | --- |
| `diagnose` | Prints checks, remediation and recommendations. Returns 1 for a blocking failure. |
| `install` | Runs the checks, verifies the image layout, tests the emulator and installs three desktop shortcuts. |
| `--memory N`, `--cores N` | Assign 2–16 GiB of RAM and 1–16 vCPUs within the host limits. The defaults use the assistant's recommendations. |
| `--graphics virgl\|venus` | Select a graphics backend. Venus is experimental. |
| `--variant foss\|gapps` | Download or reuse a verified ISO. The default is FOSS. |
| `--iso FILE` | Copy a local ISO with `kernel` and `initrd.img` at the root. Mutually exclusive with `--variant`. |
| `--allow-unsupported` | Stage files on a host that fails diagnostic checks. Hardware requirements still apply at launch. |
| `--offline` | Skip downloads or the update check. Android network access is controlled separately in the manager. Requires a local or cached image at install time. |
| `--no-auto-update` | Disable future automatic checks for this installation. |
| `uninstall`, `uninstall --keep-data` | Remove executables, icon and shortcuts, keeping images, profiles, snapshots and virtual disks. |
| `uninstall --delete-data` | Permanently remove the managed Android data as well. |
| `update` | Explicitly check the emulator's GitHub Releases and install a newer version. |
| `status` | Print the active version, managed image, VM settings and update policy as JSON. |
| `launch` | Check for updates when due and start the default instance. |
| `launch --manager`, `launch --default` | Open the instance manager or start the default instance directly. |

## Images and updates

![Installed version and GitHub release check](docs/updates.png)

The [Bliss OS archive](https://blissos.org/download.html) provides unsupported snapshots. The installer offers [16.9.7 FOSS](https://sourceforge.net/projects/blissos-x86/files/Official/BlissOS16/FOSS/Generic/Bliss-v16.9.7-x86_64-OFFICIAL-foss-20241011.iso/download) without Google Play Services and [16.9.7 GApps](https://sourceforge.net/projects/blissos-x86/files/Official/BlissOS16/Gapps/Generic/Bliss-v16.9.7-x86_64-OFFICIAL-gapps-20241011.iso/download) with Google Play Services. The installer verifies downloaded images against pinned SHA-256 values. For manual imports, verify the source and checksum yourself. No ISO or Google package is bundled.

**Migrating from an older emulator AppImage** requires running the new installer once. Choose your current ISO or edition and reinstall. The new release uses a regular Linux executable. Existing profiles and disks are kept.

Automatic updates cover **the emulator only**. With this option enabled the installer checks GitHub during online installation and on launch if 24 hours have elapsed since the last successful check. No background daemon is installed. Failed checks leave the installed version usable. A failed check can be retried on the next launch.

The updater reads the latest published release of `randomuser005/droid4linux`, expects a `vMAJOR.MINOR.PATCH` tag and the asset `droid4linux-linux-x86_64`, checks the SHA-256 digest supplied by GitHub, and runs an offscreen smoke test before switching versions. This relies on the GitHub repository and HTTPS trust chain. The digest comes from GitHub and provides no independent publisher signature. Previous version directories and cached ISOs remain on disk.

## Files and removal

The default data directory is `~/.local/share/droid4linux`. The installer respects `XDG_DATA_HOME`.

- `installation.json` holds the active version, managed ISO path, resource settings and update policy.
- `images/` contains ISO copies named by their SHA-256 digest.
- `bin/<version>/` contains the native emulator executable.
- `machines.json` and `vms/` hold instance settings, key mappings and persistent Android disks.
- `droid4linux-installer` is the installed helper used by the installer and menu entries.
- `$XDG_DATA_HOME/applications/droid4linux.desktop`, `droid4linux-default.desktop` and `droid4linux-installer.desktop` are the three menu shortcuts.
- `$XDG_DATA_HOME/icons/hicolor/256x256/apps/droid4linux.png` is the shared box logo.

Close all player and manager windows. Open **Installer & Updates** and select **Uninstall**. Keep the checkbox selected to preserve images, instance settings, key mappings, virtual disks and snapshots for a later reinstall. If the installed helper predates this feature, open the latest installer AppImage.

![Uninstall dialog with the option to keep Android data selected](docs/uninstall.png)

```sh
./droid4linux-installer-x86_64.AppImage uninstall --keep-data
```

Uninstalling removes the installed executables, installer state, menu shortcuts and icon. Your downloaded AppImage and original ISO outside the managed directory remain in place. To restore retained instances, run the installer again with the same data directory.

**Permanent removal** is available by clearing the checkbox and selecting **Uninstall and delete data** or explicitly passing `uninstall --delete-data`. This deletes managed ISOs, virtual disks, Android apps, files, snapshots and profiles. Back up the data directory before choosing this option.

## Build from source

Use CMake 3.22+, Ninja, C++20, Qt 6.8+ development files including Linguist Tools and a tested native emulator executable. The AppImage packaging script uses `strip`, the bundled box logo in `packaging/logo.png`, [appimagetool](https://github.com/AppImage/appimagetool) and the [type 2 runtime](https://github.com/AppImage/type2-runtime). Set both paths to absolute executable or runtime file paths.

```sh
export APPIMAGETOOL=/path/to/appimagetool
export RUNTIME=/path/to/runtime-x86_64

mkdir -p dist
install -m755 ../droid4linux/build/droid4linux dist/droid4linux-linux-x86_64
strip --strip-unneeded dist/droid4linux-linux-x86_64

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DEMULATOR_BINARY="$PWD/dist/droid4linux-linux-x86_64" -DEMULATOR_VERSION=0.3.6
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
export QT_ROOT=/path/to/Qt/6.8.3/gcc_64
export EMULATOR_BINARY="$PWD/dist/droid4linux-linux-x86_64"
packaging/appimage.sh build/droid4linux-installer dist/droid4linux-installer-x86_64.AppImage
```

The player embeds [droid4linux Integration](https://github.com/randomuser005/droid4linux-integration), an optional Android Files provider designed for Bliss OS 16.9.7. Other builds may not work. Enable folders in the instance editor and install the companion from the player sidebar. Access defaults to read only. Full access lets Android change or delete the Linux originals. The release script includes the same signed APK and SHA-256 checksum alongside the native player and installer AppImage.

For a complete portable build use `bash packaging/release.sh` from the emulator repository with both repositories side by side. The release script expects the Qt Linux SDK, the AppImage type 2 runtime, appimagetool and Breeze fallback icons on the build host. See [Qt deployment](https://doc.qt.io/qt-6/linux-deployment.html). The integration tests use a temporary data directory, a synthetic ISO and a local stand-in for curl. They exercise image validation, release selection, checksum failure, settings preservation and downgrade prevention.
