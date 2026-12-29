#!/usr/bin/env bash
set -euo pipefail
tool=$1
export FIXTURE_APP=$2
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export XDG_DATA_HOME="$work/data with spaces"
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
        printf '{"tag_name":"v%s","prerelease":false,"draft":false,"assets":[{"name":"droid4linux-x86_64.AppImage","digest":"sha256:%s"}]}' "$TEST_VERSION" "$digest" > "$out" ;;
    https://github.com/randomuser005/droid4linux/releases/download/*/droid4linux-x86_64.AppImage)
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
reject install --allow-unsupported --graphics invalid
reject install --allow-unsupported --variant other
reject install --allow-unsupported --variant gapps --iso 'live image.iso'
reject install --allow-unsupported --iso kernel
reject install --allow-unsupported --offline
"$tool" install --allow-unsupported --offline --iso 'live image.iso'
test ! -s "$CURL_LOG"
base=$XDG_DATA_HOME/droid4linux
test -x "$base/droid4linux-installer"
test -s "$XDG_DATA_HOME/applications/io.github.randomuser005.droid4linux.desktop"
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
test -x "$base/bin/10.0.0/droid4linux-x86_64.AppImage"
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
