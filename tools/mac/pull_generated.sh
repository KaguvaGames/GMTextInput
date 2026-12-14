#!/bin/bash
# Copies what extgen generated on the Mac (and the Mac/iOS binaries) back into this repo.
# Run it after every extgen run, before the next sync_to_mac.sh / sync_to_windowspc.sh: those send this repo's
# GMTextInput.yy, which must be the one extgen patched.
set -e
cd "$(dirname "$0")/../../.."
E=GMTextInput/source/GMTextInput_gml/extensions/GMTextInput
ssh macmini "cd ~/Github && tar cf - GMTextInput/docs GMTextInput/source/GMTextInput_gml/scripts/GMTextInput_API GMTextInput/source/GMTextInput_gml/scripts/ExtensionCore_api \
  $E/GMTextInput.yy $E/injections $E/AndroidSource/Java $E/source/code_gen $E/source/cmake $E/source/CMakeLists.txt \
  $E/source/CMakePresets.json $E/source/extgen.schema.json $E/source/src/native/GMTextInput_native.h \
  \$(ls -d $E/libGMTextInput.dylib $E/iOSSourceFromMac 2>/dev/null)" | tar xf -
