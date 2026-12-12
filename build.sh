#!/bin/bash
set -euo pipefail
cc Tests/test.c -o testgame -lm
./testgame
python3 icons.py
if ! command -v xcodegen >/dev/null; then brew install xcodegen; fi
xcodegen generate
build_app() {
  xcodebuild -project NeonRun.xcodeproj -target "$1" -sdk "$2" -configuration Release CONFIGURATION_BUILD_DIR="$PWD/out/$2" CODE_SIGNING_ALLOWED=NO ONLY_ACTIVE_ARCH=NO build
}
build_app NeonWatch watchos
build_app NeonRun iphoneos
mkdir -p Payload/NeonRun.app/Watch
ditto out/iphoneos/NeonRun.app Payload/NeonRun.app
ditto out/watchos/NeonWatch.app Payload/NeonRun.app/Watch/NeonWatch.app
host=Payload/NeonRun.app
watch=$host/Watch/NeonWatch.app
test -x "$host/NeonRun"
test -x "$watch/NeonWatch"
test "$(plutil -extract WKCompanionAppBundleIdentifier raw "$watch/Info.plist")" = "$(plutil -extract CFBundleIdentifier raw "$host/Info.plist")"
plutil -p "$watch/Info.plist"
zip -qry NeonRun.ipa Payload
unzip -tq NeonRun.ipa
