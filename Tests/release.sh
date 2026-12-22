#!/bin/bash
# Run after Tests/check.sh in a clean Apple silicon checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
tag="${1:?expected a beta tag}"
[[ "$tag" =~ ^v[0-9]+\.[0-9]+\.[0-9]+-beta$ ]]
version=${tag#v}
zip=build/DisplayKit.zip
tmp=$(mktemp -d build/release.XXXXXX)
trap 'rm -rf "$tmp"' EXIT
python3 - "$zip" <<'PY'
import sys, zipfile
expected = {"DisplayKit.app/Contents/" + name for name in (
    "Info.plist", "MacOS/DisplayKit", "_CodeSignature/CodeResources",
    "Resources/DisplayKit.icns", "Resources/LICENSE.txt",
    "Resources/en.lproj/Localizable.strings", "Resources/es.lproj/Localizable.strings")}
with zipfile.ZipFile(sys.argv[1]) as archive:
    files = [f.filename for f in archive.infolist() if not f.is_dir()]
    if sorted(files) != sorted(expected) or archive.testzip():
        sys.exit("Unexpected files or damaged release archive")
PY
ditto -x -k "$zip" "$tmp"
app="$tmp/DisplayKit.app"
codesign --verify --strict --deep "$app"
test "$(lipo -archs "$app/Contents/MacOS/DisplayKit")" = arm64
test "$(/usr/libexec/PlistBuddy -c 'Print CFBundleShortVersionString' "$app/Contents/Info.plist")" = "${version%-beta}"
test "$("$app/Contents/MacOS/DisplayKit" --language -DisplayKitLanguage en)" = 'Apply and Quit'
mkdir -p build/release
file="DisplayKit-$version-macOS-arm64.zip"
cp "$zip" "build/release/$file"
notes="docs/releases/$tag.md"
if test -s "$notes"; then cp "$notes" build/release/notes.md
else printf 'DisplayKit %s · Apple silicon · macOS 15+\n' "$version" > build/release/notes.md; fi
cd build/release
printf '\nSHA-256 · `%s`\n' "$(shasum -a 256 "$file" | cut -d ' ' -f 1)" >> notes.md
