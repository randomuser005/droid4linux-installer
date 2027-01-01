#!/usr/bin/env bash
set -euo pipefail
tool=$1
export FIXTURE_APP=$2
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export XDG_DATA_HOME="$work/data with spaces"
export XDG_CONFIG_HOME="$work/config"
export XDG_RUNTIME_DIR="$work/runtime"
mkdir -m700 "$XDG_RUNTIME_DIR"
cd "$work"
printf 'test' > kernel
printf 'test' > initrd.img
bsdtar --format iso9660 -cf 'live image.iso' kernel initrd.img
export PATH="$work:$PATH"
export CURL_LOG="$work/requests"
touch "$CURL_LOG"

# Stand in for curl only in this temporary PATH. No network or real ISO is used.
cat > curl <<'CURL'
#!/usr/bin/env bash
set -eu
while [[ $# -gt 1 ]]; do
    if [[ $1 == --output ]]; then out=$2; shift; fi
    shift
done
echo "$1" >> "$CURL_LOG"
case "$1" in
    https://api.github.com/repos/randomuser005/droid4linux/releases/latest)
        digest=$(sha256sum "$FIXTURE_APP" | cut -d' ' -f1)
        if [[ ${BAD_HASH:-0} == 1 ]]; then digest=$(printf '%064d' 0); fi
        printf '{"tag_name":"v%s","prerelease":false,"draft":false,"assets":[{"name":"droid4linux-linux-x86_64","digest":"sha256:%s"}]}' "$TEST_VERSION" "$digest" > "$out" ;;
    https://github.com/randomuser005/droid4linux/releases/download/*/droid4linux-linux-x86_64)
        cp "$FIXTURE_APP" "$out" ;;
    https://downloads.sourceforge.net/*)
        printf 'corrupted' > "$out" ;;
    *) exit 99 ;;
esac
CURL
chmod +x curl
reject() {
    if "$tool" "$@"; then echo "Unexpected success: $*" >&2; exit 1; fi
}

reject install --allow-unsupported --memory 20
reject install --allow-unsupported --cores 0
reject install --allow-unsupported --cores 999
reject install --separate
reject image --variant unsupported
reject image --offline
reject install --allow-unsupported --graphics invalid
reject install --allow-unsupported --variant other
reject install --allow-unsupported --variant gapps --iso 'live image.iso'
reject install --allow-unsupported --iso kernel
reject install --allow-unsupported --offline
reject launch --manager --default
reject --manager status
"$tool" install --allow-unsupported --offline --iso 'live image.iso' --cores 1
"$tool" status | grep -F '"cores": 1'
test ! -s "$CURL_LOG"
base=$XDG_DATA_HOME/droid4linux
apps=$XDG_DATA_HOME/applications
test -x "$base/droid4linux-installer"
# Manager and player use the app icon, while the installer keeps its box.
for entry in droid4linux droid4linux-default droid4linux-installer; do
    test -s "$apps/$entry.desktop"
    logo=droid4linux
    if [[ $entry == droid4linux-installer ]]; then logo=$entry; fi
    grep -Fqx "Icon=$logo" "$apps/$entry.desktop"
done
grep -Fq ' launch --manager' "$apps/droid4linux.desktop"
grep -Fq ' launch --default' "$apps/droid4linux-default.desktop"
grep -Fqx 'Exec="'"$base"'/droid4linux-installer"' "$apps/droid4linux-installer.desktop"
test ! -e "$apps/io.github.randomuser005.droid4linux.desktop"
test -s "$XDG_DATA_HOME/icons/hicolor/256x256/apps/droid4linux.png"
cmp 'live image.iso' "$base"/images/*.iso
cp "$base/installation.json" initial.json

reject install --allow-unsupported --variant gapps
grep -Fq 'Gapps/Generic/Bliss-v16.9.7-x86_64-OFFICIAL-gapps' "$CURL_LOG"
reject install --allow-unsupported --variant foss
grep -Fq 'FOSS/Generic/Bliss-v16.9.7-x86_64-OFFICIAL-foss' "$CURL_LOG"
cmp initial.json "$base/installation.json"

export TEST_VERSION=10.0.0
BAD_HASH=1 reject update
cmp initial.json "$base/installation.json"
"$base/droid4linux-installer" update
"$tool" status | grep -F '"version": "10.0.0"'
test -x "$base/bin/10.0.0/droid4linux-linux-x86_64"
export TEST_VERSION=2.0.0
"$tool" update
"$tool" status | grep -F '"version": "10.0.0"'
"$tool" install --allow-unsupported --offline --iso 'live image.iso' --no-auto-update
"$tool" status | grep -F '"automatic": false'
"$tool" status | grep -F '"version": "10.0.0"'

# A new installation should select a newer GitHub release without a manual update.
export TEST_VERSION=11.0.0
"$tool" install --allow-unsupported --iso 'live image.iso' --memory 3 --cores 2 --graphics venus
"$tool" status | grep -F '"version": "11.0.0"'
"$tool" status | grep -F '"memory": 3'
"$tool" status | grep -F '"cores": 2'
"$tool" status | grep -F '"venus": true'
cmp 'live image.iso' "$base"/images/*.iso

# Stand in for the installed emulator to check launch flags without opening a window.
emulator=$base/bin/11.0.0/droid4linux-linux-x86_64
export LAUNCH_LOG="$work/launch"
cat > "$emulator" <<'EMULATOR'
#!/usr/bin/env bash
printf '%s\n' "$@" > "$LAUNCH_LOG"
EMULATOR
chmod +x "$emulator"
"$tool" launch --offline --manager
grep -Fqx -- '--manager' "$LAUNCH_LOG"
! grep -Fqx -- '--iso' "$LAUNCH_LOG"
"$tool" launch --offline --default
grep -Fqx -- '--default' "$LAUNCH_LOG"
"$tool" launch --offline
grep -Fqx -- '--default' "$LAUNCH_LOG"

# Uninstall must not touch the original ISO or follow paths outside the app.
mkdir -p "$XDG_CONFIG_HOME/droid4linux"
touch "$XDG_CONFIG_HOME/droid4linux/droid4linux.conf"
mkdir -p "$base/vms/example"
printf 'sample disk' > "$base/vms/example/disk.qcow2"
printf 'saved profile' > "$base/machines.json"
ln -s "$work" "$base/vms/external-link"
reject uninstall --keep-data --delete-data
reject update --delete-data
"$base/droid4linux-installer" uninstall
test -f "$base/vms/example/disk.qcow2"
test -f "$base/machines.json"
cmp 'live image.iso' "$base"/images/*.iso
test ! -e "$base/droid4linux-installer"
test ! -e "$base/installation.json"
test ! -e "$base/bin"
test ! -e "$XDG_DATA_HOME/icons/hicolor/256x256/apps/droid4linux.png"
for entry in droid4linux droid4linux-default droid4linux-installer; do
    test ! -e "$apps/$entry.desktop"
done
"$tool" install --allow-unsupported --offline --iso 'live image.iso'
grep -q 'sample disk' "$base/vms/example/disk.qcow2"
"$tool" uninstall --delete-data
test ! -e "$base"
test ! -e "$XDG_CONFIG_HOME/droid4linux/droid4linux.conf"
test -s 'live image.iso'
