#!/bin/bash
# macOS: build RADAR and wrap VST3 + AU (+ Standalone app) into RADAR-installer.pkg
# usage: installer/make_pkg.sh            (optional: SIGN_ID="Developer ID Application: ..." INSTALLER_ID="Developer ID Installer: ...")
set -euo pipefail
cd "$(dirname "$0")/.."
ART=build/RADAR_artefacts/Release
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j8

STAGE=build/pkgroot; rm -rf "$STAGE" build/pkgs; mkdir -p build/pkgs
mkdir -p "$STAGE/vst3/Library/Audio/Plug-Ins/VST3" "$STAGE/au/Library/Audio/Plug-Ins/Components" "$STAGE/app/Applications"
cp -R "$ART/VST3/RADAR.vst3"          "$STAGE/vst3/Library/Audio/Plug-Ins/VST3/"
cp -R "$ART/AU/RADAR.component"       "$STAGE/au/Library/Audio/Plug-Ins/Components/"
cp -R "$ART/Standalone/RADAR.app"     "$STAGE/app/Applications/"

# ad-hoc signature is the minimum for Apple Silicon; SIGN_ID gives a real one
ID="${SIGN_ID:--}"
for b in "$STAGE"/vst3/Library/Audio/Plug-Ins/VST3/RADAR.vst3 "$STAGE"/au/Library/Audio/Plug-Ins/Components/RADAR.component "$STAGE"/app/Applications/RADAR.app; do
  codesign --force --deep --options runtime -s "$ID" "$b"
done

for p in vst3 au app; do pkgbuild --root "$STAGE/$p" --identifier "com.ferluht.radar.$p" --version 0.1.0 "build/pkgs/$p.pkg"; done
cat > build/distribution.xml <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>RADAR</title>
  <options customize="always" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <choices-outline><line choice="vst3"/><line choice="au"/><line choice="app"/></choices-outline>
  <choice id="vst3" title="VST3 plugin"><pkg-ref id="com.ferluht.radar.vst3"/></choice>
  <choice id="au" title="Audio Unit (Logic, GarageBand)"><pkg-ref id="com.ferluht.radar.au"/></choice>
  <choice id="app" title="Standalone app" start_selected="false"><pkg-ref id="com.ferluht.radar.app"/></choice>
  <pkg-ref id="com.ferluht.radar.vst3">vst3.pkg</pkg-ref>
  <pkg-ref id="com.ferluht.radar.au">au.pkg</pkg-ref>
  <pkg-ref id="com.ferluht.radar.app">app.pkg</pkg-ref>
</installer-gui-script>
X
SIGNARG=(); [ -n "${INSTALLER_ID:-}" ] && SIGNARG=(--sign "$INSTALLER_ID")
productbuild --distribution build/distribution.xml --package-path build/pkgs "${SIGNARG[@]}" RADAR-installer.pkg
echo "built RADAR-installer.pkg"
