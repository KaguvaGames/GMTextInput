#!/bin/bash
# Tries the Mac's own input methods with the extension's code: bash tests/ime_mac.sh
# The list of input sources is the same afterwards; the script checks it.
if ioreg -n Root -d1 -a | grep -A1 CGSSessionScreenIsLocked | grep -q true; then echo "The Mac's screen is locked: no program can be active, and input methods work for nobody else."; exit 2; fi
set -e
cd "$(dirname "$0")"
E=../source/GMTextInput_gml/extensions/GMTextInput/source
OUT=/tmp/gmtextinput_ime; rm -rf "$OUT"; mkdir -p "$OUT/T.app/Contents/MacOS"
I="-I$E/third_party -I$E/third_party/sheenbidi/Headers -I$E/src/core -I$E/src/platform -I$E/src"
cc -O1 $I -c $E/third_party/gmtextinput_sheenbidi.c -o "$OUT/sb.o"
c++ -std=c++17 -fobjc-arc -O1 $I $E/src/core/*.cpp $E/src/platform/ti_platform_mac.mm ime_mac.mm "$OUT/sb.o" -framework Cocoa -framework Carbon -o "$OUT/T.app/Contents/MacOS/T"
cat > "$OUT/T.app/Contents/Info.plist" <<'P'
<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict><key>CFBundleExecutable</key><string>T</string>
<key>CFBundleIdentifier</key><string>com.kaguva.gmtextinput.imetest</string><key>CFBundlePackageType</key><string>APPL</string></dict></plist>
P
plist() { defaults export com.apple.HIToolbox - | plutil -extract AppleEnabledInputSources xml1 -o - - | tr -d '\n' | sed -E 's/.*<plist[^>]*>(.*)<\/plist>/\1/'; }
BEFORE=$(plist)
# whatever happens: the list as it was (TISDisableInputSource answers 0 and doesn't write it down)
putBack() { sleep 1; if [ "$(plist)" = "$BEFORE" ]; then echo "input sources: as before"; else defaults write com.apple.HIToolbox AppleEnabledInputSources "$BEFORE"; defaults delete com.apple.HIToolbox AppleInputSourceHistory 2>/dev/null
    [ "$(plist)" = "$BEFORE" ] && echo "input sources: put back" || echo "INPUT SOURCES ARE NOT AS BEFORE"; fi; }
trap putBack EXIT
open -n -W -a "$OUT/T.app" --stdout "$OUT/log.txt" --stderr "$OUT/log.txt" &
W=$!; S=0
while kill -0 $W 2>/dev/null && [ $S -lt 120 ]; do sleep 1; S=$((S+1)); done
pkill -f "$OUT/T.app" && echo "TIMED OUT" || true
cat "$OUT/log.txt"
