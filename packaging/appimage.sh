#!/usr/bin/env bash
set -euo pipefail
# Supply appimagetool and the type 2 runtime from the AppImage project.
: "${APPIMAGETOOL:?Set APPIMAGETOOL to the appimagetool executable}"
: "${RUNTIME:?Set RUNTIME to the x86_64 AppImage runtime file}"
binary=$(realpath "$1")
out=$(realpath -m "$2")
name=$(basename "$binary")
case "$name" in
  droid4linux-installer) title='droid4linux Installer' ;;
  *) echo "Unexpected binary name: $name" >&2; exit 2 ;;
esac
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
app=$stage/AppDir
mkdir -p "$app/usr/bin" "$(dirname "$out")"
install -m755 "$binary" "$app/usr/bin/$name"
strip --strip-unneeded "$app/usr/bin/$name"
bash "$(dirname "$0")/runtime.sh" "$app/usr/bin" "${EMULATOR_BINARY:?Set EMULATOR_BINARY to the bundled emulator}"
ln -s "usr/bin/$name" "$app/AppRun"
install -m644 "$(dirname "$0")/logo.png" "$app/$name.png"
cat > "$app/$name.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=$title
Name[pt]=Instalador do droid4linux
Exec=$name
Icon=$name
StartupWMClass=$name
Categories=System;Emulator;
Terminal=false
DESKTOP
ARCH=x86_64 "$APPIMAGETOOL" --runtime-file "$RUNTIME" --no-appstream "$app" "$out"
