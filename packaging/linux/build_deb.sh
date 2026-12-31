#!/usr/bin/env bash
# Build dist/voxdaub_<version>_amd64.deb from a Linux Release build tree.
# Usage: packaging/linux/build_deb.sh [build-dir] [output-dir]
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../.." && pwd)"
build="${1:-$root/build}"
out="${2:-$root/dist}"

ver="$(sed -n 's/^project(VoxDaub VERSION \([0-9][0-9.]*\).*/\1/p' "$root/CMakeLists.txt" | head -1)"
[ -n "$ver" ] || { echo "could not read version from CMakeLists.txt" >&2; exit 1; }

art="$build/VoxDaub_artefacts/Release"
vst3="$art/VST3/VoxDaub.vst3"
bin="$art/Standalone/VoxDaub"
[ -f "$vst3/Contents/x86_64-linux/VoxDaub.so" ] || { echo "missing $vst3 (build VoxDaub_VST3 first)" >&2; exit 1; }
[ -x "$bin" ] || { echo "missing $bin (build VoxDaub_Standalone first)" >&2; exit 1; }

stage="$build/deb-stage"
rm -rf "$stage"
mkdir -p "$stage/DEBIAN" \
         "$stage/usr/lib/vst3/VoxDaub.vst3/Contents/x86_64-linux" \
         "$stage/usr/lib/vst3/VoxDaub.vst3/Contents/Resources" \
         "$stage/usr/bin" \
         "$stage/usr/share/applications" \
         "$stage/usr/share/icons/hicolor/256x256/apps"

cp "$vst3/Contents/x86_64-linux/VoxDaub.so" "$stage/usr/lib/vst3/VoxDaub.vst3/Contents/x86_64-linux/"
cp "$vst3/Contents/Resources/moduleinfo.json" "$stage/usr/lib/vst3/VoxDaub.vst3/Contents/Resources/"
install -m 755 "$bin" "$stage/usr/bin/voxdaub"
install -m 644 "$root/packaging/linux/voxdaub.desktop" "$stage/usr/share/applications/voxdaub.desktop"
install -m 644 "$root/assets/icons/voxdaub-256.png" "$stage/usr/share/icons/hicolor/256x256/apps/voxdaub.png"

cat > "$stage/DEBIAN/control" <<EOF
Package: voxdaub
Version: $ver
Section: sound
Priority: optional
Architecture: amd64
Depends: libasound2 | libasound2t64, libc6 (>= 2.35), libfontconfig1, libfreetype6, libgcc-s1, libstdc++6
Installed-Size: $(du -sk "$stage" | cut -f1)
Maintainer: LittleJakub <LittleJakub@users.noreply.github.com>
Homepage: https://github.com/LittleJakub/VoxDaub
Description: Paint vocal effects onto any word and export aligned stems (VST3)
 VoxDaub - open-source VST3 vocal effects plug-in (fork of Bleu Vox).
 Installs the VST3 plug-in to /usr/lib/vst3/VoxDaub.vst3, a standalone app
 (voxdaub), a desktop entry and the application icon.
EOF

( cd "$stage" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums )

mkdir -p "$out"
deb="$out/voxdaub_${ver}_amd64.deb"
dpkg-deb --root-owner-group --build "$stage" "$deb" > /dev/null
echo "$deb"
