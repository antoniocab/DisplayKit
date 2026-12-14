#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
stage=$(mktemp -d build/package.XXXXXX)
dest=build/DisplayKit.app
cleanup(){
 if [[ -d "$stage/previous" && ! -e "$dest" ]]; then mv "$stage/previous" "$dest"; fi
 rm -rf "$stage"
}
trap cleanup EXIT
app="$stage/DisplayKit.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
clang -fobjc-arc -Wall -mmacosx-version-min=15.0 -framework Cocoa -framework IOKit -framework ServiceManagement -framework Carbon -framework ScreenCaptureKit -framework AVFoundation -framework CoreMedia -framework QuartzCore Sources/DisplayKit.m -o "$app/MacOS/DisplayKit"
cp Resources/Info.plist "$app/"
cp LICENSE "$app/Resources/LICENSE.txt"
cp -R Resources/en.lproj Resources/es.lproj "$app/Resources/"
if [[ -f Resources/DisplayKit.icns ]]; then cp Resources/DisplayKit.icns "$app/Resources/"; fi
codesign --force --sign - "$stage/DisplayKit.app"
codesign --verify --strict "$stage/DisplayKit.app"
if [[ "${1:-}" == --public ]]; then
 ditto -c -k --norsrc --noextattr --keepParent "$stage/DisplayKit.app" "$stage/DisplayKit.zip"
 mv "$stage/DisplayKit.zip" build/DisplayKit.zip
 echo build/DisplayKit.zip
 exit 0
fi
if [[ -e "$dest" ]]; then
 # Accept the legacy bundle identifier when replacing an existing local build.
 bundle_id=$(/usr/libexec/PlistBuddy -c 'Print CFBundleIdentifier' "$dest/Contents/Info.plist")
 [[ "$bundle_id" == local.antoniocab.DisplayKit || "$bundle_id" == local.lgoled.DisplayKit ]] || exit 1
 mv "$dest" "$stage/previous"
fi
mv "$stage/DisplayKit.app" "$dest"
echo "$dest"
