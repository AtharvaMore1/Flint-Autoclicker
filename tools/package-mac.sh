#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
build="${1:-build/mac}"
stage=$(mktemp -d "${TMPDIR:-/tmp}/Flint.XXXXXX")
out="$stage/volume"
mkdir "$out"
app="$out/FlintAutoClicker.app"
echo "$out"
ditto --norsrc --noextattr "$build/FlintAutoClicker.app" "$app"
mkdir -p "$app/Contents/Resources"
printf '[Paths]\nPlugins = PlugIns\nQmlImports = Resources/qml\n' >"$app/Contents/Resources/qt.conf"
qt_libs=$(qtpaths --query QT_INSTALL_LIBS)
options=(-qmldir="$PWD/qml" -libpath="$qt_libs" -no-strip)
help=$(macdeployqt -help 2>&1 || true)
if [[ "$help" == *-no-codesign* ]]; then options+=(-no-codesign); fi
macdeployqt "$app" "${options[@]}"
printf '[Paths]\nPlugins = PlugIns\nQmlImports = Resources/qml\n' >"$app/Contents/Resources/qt.conf"
# The official universal kit uses a single prefix and macdeployqt handles its rpaths.
if [[ "$qt_libs" == /opt/homebrew/* || "$qt_libs" == /usr/local/* ]]; then
    python3 tools/verify-mac.py "$app"
fi
# Copy only the distribution files. Finder tags invalidate a strict bundle signature.
ditto --norsrc --noextattr "$app" "$stage/clean.app"
mv "$app" "$stage/unsigned.app"
mv "$stage/clean.app" "$app"
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
ln -s /Applications "$out/Applications"
mkdir -p dist
ditto -c -k --keepParent --norsrc --noextattr "$app" dist/FlintAutoClicker.zip
hdiutil makehybrid -hfs -hfs-volume-name FlintAutoClicker -o "$stage/volume.dmg" "$out"
hdiutil convert "$stage/volume.dmg" -format UDZO -ov -o dist/FlintAutoClicker.dmg
hdiutil verify dist/FlintAutoClicker.dmg
