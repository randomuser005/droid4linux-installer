#!/usr/bin/env bash
# Copy the Qt SDK's dynamic dependencies and import modules. Do not export
# LD_LIBRARY_PATH from AppRun, since it also affects QEMU and system tools.
set -euo pipefail
qt=$(realpath "${QT_ROOT:?Point QT_ROOT at the Qt 6.8 Linux SDK}")
root=$1/runtime
mkdir -p "$root"/{lib,plugins,qml,translations,licenses,icons}
printf '[Paths]\nPrefix=runtime\n' > "$1/qt.conf"
cp -aL "$qt/qml"/{Qt,QtCore,QtQml,QtQuick} "$root/qml/"
for type in platforms xcbglintegrations imageformats iconengines; do
    cp -aL "$qt/plugins/$type" "$root/plugins/"
done
cp "$qt/translations/qtbase_pt_BR.qm" "$root/translations/"
{
    LD_LIBRARY_PATH="$qt/lib" ldd "$1/droid4linux-installer"
    LD_LIBRARY_PATH="$qt/lib" ldd "$2"
    find "$root" -name '*.so' -exec env LD_LIBRARY_PATH="$qt/lib" ldd {} +
} > "$root/dependencies"
awk '$2=="=>" && $3 ~ /^\// && $1 ~ /^(libQt6|libicu|libxcb-|libxkbcommon-x11)/ {print $1,$3}' "$root/dependencies" | sort -u |
    while read -r name from; do cp -L "$from" "$root/lib/$name"; done
rm "$root/dependencies"
test -f "$root/lib/libQt6Quick.so.6"
test -f "$root/qml/Qt/labs/folderlistmodel/qmldir"
test -f "$root/lib/libQt6Widgets.so.6"
for license in qt6-base qt6-declarative qt6-svg icu libxcb libxkbcommon libxkbcommon-x11; do
    if [[ -d "/usr/share/licenses/$license" ]]; then cp -rL "/usr/share/licenses/$license" "$root/licenses/"; fi
done
for license in /usr/share/licenses/xcb-util*; do if [[ -d "$license" ]]; then cp -rL "$license" "$root/licenses/"; fi; done
# Include a small fallback set for desktops without the Breeze theme.
if [[ -d /usr/share/icons/breeze ]]; then
    for name in dialog-warning folder-new list-remove view-refresh preferences-system-bluetooth preferences-desktop-peripherals camera-web input-gaming audio-card printer drive-removable-media-usb list-add office-chart-line system-software-install input-keyboard input-mouse camera-photo media-playback-start media-playback-pause audio-volume-high audio-volume-low go-previous go-next go-home view-grid utilities-terminal view-list-details system-shutdown view-fullscreen view-restore window-pin folder-sync package-x-generic object-rotate-right configure list-add edit-delete edit-find; do
        icon=$(find /usr/share/icons/breeze -name "$name.svg" -print -quit)
        if [[ -n "$icon" ]]; then cp -L "$icon" "$root/icons/$name.svg"; fi
    done
fi
cat > "$root/licenses/NOTICE" <<'NOTICE'
This directory contains dynamically linked Qt 6.8.3 libraries and plugins from The Qt Company and contributors, under LGPL v3. You may replace compatible libraries or debug modifications. Corresponding Qt sources and license files:
https://download.qt.io/archive/qt/6.8/6.8.3/submodules/
Breeze icons by KDE contributors, LGPL v3, https://invent.kde.org/frameworks/breeze-icons
ICU, XCB and xkbcommon retain their respective upstream licenses.
NOTICE
