#!/bin/sh
# Builds dist/BleuVox-<version>-macOS.pkg (VST3 + AU, each selectable under "Customize").
# Run after: cmake --build build --config Release --target BleuVox_VST3 BleuVox_AU
set -eu
cd "$(dirname "$0")/.."

VERSION=$(sed -n 's/^project(BleuVox VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
ART=build/BleuVox_artefacts/Release
WORK=build/pkg
OUT=dist/BleuVox-$VERSION-macOS.pkg

rm -rf "$WORK" && mkdir -p "$WORK/vst3" "$WORK/au" dist
ditto --norsrc --noextattr --noqtn --noacl "$ART/VST3/Bleu Vox.vst3" "$WORK/vst3/Bleu Vox.vst3"
ditto --norsrc --noextattr --noqtn --noacl "$ART/AU/Bleu Vox.component" "$WORK/au/Bleu Vox.component"
xattr -cr "$WORK"
export COPYFILE_DISABLE=1

pkgbuild --root "$WORK/vst3" --install-location /Library/Audio/Plug-Ins/VST3 \
         --identifier pro.skinboy.bleuvox.vst3 --version "$VERSION" "$WORK/vst3.pkg"
pkgbuild --root "$WORK/au" --install-location /Library/Audio/Plug-Ins/Components \
         --identifier pro.skinboy.bleuvox.au --version "$VERSION" "$WORK/au.pkg"

cat > "$WORK/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>Bleu Vox $VERSION</title>
    <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <os-version min="11.0"/>
    <choices-outline>
        <line choice="vst3"/>
        <line choice="au"/>
    </choices-outline>
    <choice id="vst3" title="VST3" description="Bleu Vox.vst3 in /Library/Audio/Plug-Ins/VST3">
        <pkg-ref id="pro.skinboy.bleuvox.vst3"/>
    </choice>
    <choice id="au" title="Audio Unit" description="Bleu Vox.component in /Library/Audio/Plug-Ins/Components">
        <pkg-ref id="pro.skinboy.bleuvox.au"/>
    </choice>
    <pkg-ref id="pro.skinboy.bleuvox.vst3" version="$VERSION">vst3.pkg</pkg-ref>
    <pkg-ref id="pro.skinboy.bleuvox.au" version="$VERSION">au.pkg</pkg-ref>
</installer-gui-script>
XML

productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" "$OUT"
shasum -a 256 "$OUT"
