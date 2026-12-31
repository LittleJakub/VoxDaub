#!/bin/sh
# Builds dist/VoxDaub-<version>-macOS.pkg (VST3 + AU + standalone app, each selectable under "Customize").
# Run after: cmake --build build --config Release --target VoxDaub_VST3 VoxDaub_AU VoxDaub_Standalone
set -eu
cd "$(dirname "$0")/.."

VERSION=$(sed -n 's/^project(VoxDaub VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
ART=build/VoxDaub_artefacts/Release
WORK=build/pkg
OUT=dist/VoxDaub-$VERSION-macOS.pkg

rm -rf "$WORK" && mkdir -p "$WORK/vst3" "$WORK/au" "$WORK/app" dist
ditto --norsrc --noextattr --noqtn --noacl "$ART/VST3/VoxDaub.vst3" "$WORK/vst3/VoxDaub.vst3"
ditto --norsrc --noextattr --noqtn --noacl "$ART/AU/VoxDaub.component" "$WORK/au/VoxDaub.component"
ditto --norsrc --noextattr --noqtn --noacl "$ART/Standalone/VoxDaub.app" "$WORK/app/VoxDaub.app"
xattr -cr "$WORK"
export COPYFILE_DISABLE=1

pkgbuild --root "$WORK/vst3" --install-location /Library/Audio/Plug-Ins/VST3 \
         --identifier com.voxdaub.voxdaub.vst3 --version "$VERSION" "$WORK/vst3.pkg"
pkgbuild --root "$WORK/au" --install-location /Library/Audio/Plug-Ins/Components \
         --identifier com.voxdaub.voxdaub.au --version "$VERSION" "$WORK/au.pkg"
pkgbuild --root "$WORK/app" --install-location /Applications \
         --identifier com.voxdaub.voxdaub.app --version "$VERSION" "$WORK/app.pkg"

cat > "$WORK/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>VoxDaub $VERSION</title>
    <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <os-version min="11.0"/>
    <choices-outline>
        <line choice="vst3"/>
        <line choice="au"/>
        <line choice="app"/>
    </choices-outline>
    <choice id="vst3" title="VST3" description="VoxDaub.vst3 in /Library/Audio/Plug-Ins/VST3">
        <pkg-ref id="com.voxdaub.voxdaub.vst3"/>
    </choice>
    <choice id="au" title="Audio Unit" description="VoxDaub.component in /Library/Audio/Plug-Ins/Components">
        <pkg-ref id="com.voxdaub.voxdaub.au"/>
    </choice>
    <choice id="app" title="Standalone app" description="VoxDaub.app in /Applications">
        <pkg-ref id="com.voxdaub.voxdaub.app"/>
    </choice>
    <pkg-ref id="com.voxdaub.voxdaub.vst3" version="$VERSION">vst3.pkg</pkg-ref>
    <pkg-ref id="com.voxdaub.voxdaub.au" version="$VERSION">au.pkg</pkg-ref>
    <pkg-ref id="com.voxdaub.voxdaub.app" version="$VERSION">app.pkg</pkg-ref>
</installer-gui-script>
XML

productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" "$OUT"
shasum -a 256 "$OUT"
