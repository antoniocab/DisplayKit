#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
app=build/DisplayKit.app
exe="$app/Contents/MacOS/DisplayKit"
codesign --verify --strict "$app"
plutil -lint "$app/Contents/Info.plist"
test "$(/usr/libexec/PlistBuddy -c 'Print CFBundleIdentifier' "$app/Contents/Info.plist")" = "local.antoniocab.DisplayKit"
cmp LICENSE "$app/Contents/Resources/LICENSE.txt"
tmp=$(mktemp -d build/tests.XXXXXX)
trap 'rm -rf "$tmp"' EXIT
# Minimal synthetic EDID with one block and checksum.
{ printf '\000\377\377\377\377\377\377\000'; dd if=/dev/zero bs=119 count=1 2>/dev/null; printf '\006'; } > "$tmp/valid"
"$exe" --check "$tmp/valid"
head -c 127 "$tmp/valid" > "$tmp/short"
cp "$tmp/valid" "$tmp/corrupt"
printf '\001' | dd of="$tmp/corrupt" bs=1 seek=18 conv=notrunc 2>/dev/null
dd if=/dev/zero of="$tmp/empty" bs=128 count=1 2>/dev/null
cat "$tmp/valid" "$tmp/valid" > "$tmp/extra"
for f in short corrupt empty extra; do
 if "$exe" --check "$tmp/$f"; then echo "Incorrectly accepted $f";exit 1;fi
done
if find "$app" -iname '*.bin' | grep -q .; then exit 1;fi
clang -fobjc-arc -framework Cocoa -framework IOKit -framework ServiceManagement -framework Carbon Tests/Profiles.m -o "$tmp/profiles"
"$tmp/profiles" "$tmp"
clang -fobjc-arc -framework Cocoa -framework IOKit -framework ServiceManagement -framework Carbon Tests/Scaling.m -o "$tmp/scaling"
"$tmp/scaling" "$tmp"
clang -fobjc-arc -framework QuartzCore -framework Cocoa -framework IOKit -framework ServiceManagement -framework Carbon Tests/Paper.m -o "$tmp/paper"
"$tmp/paper"
plutil -lint Resources/*.lproj/Localizable.strings
clang -fobjc-arc -framework Foundation Tests/Language.m -o "$tmp/language"
cp -R "$app/Contents/Resources/"*.lproj "$tmp/"
"$tmp/language"
test "$("$exe" --language -DisplayKitLanguage es)" = "Aplicar y salir"
test "$("$exe" --language -DisplayKitLanguage en)" = "Apply and Quit"
./build.sh --public
unzip -Z1 build/DisplayKit.zip > "$tmp/list"
if grep -Ei '(\.bin$|Profiles\.plist$|/\._)' "$tmp/list"; then exit 1;fi
test "$(find build -type d -name '*.app' | wc -l)" -eq 1
echo "OK"
