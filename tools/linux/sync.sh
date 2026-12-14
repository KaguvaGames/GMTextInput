#!/bin/bash
# Copies the repo's sources (no build outputs) from this laptop to the Ubuntu VM (~/Github/GMTextInput).
# sync.sh core copies only the C++ sources and the tests.
set -e
cd "$(dirname "$0")/../../.."
FROM=GMTextInput
[ "$1" = core ] && FROM="GMTextInput/tests GMTextInput/source/GMTextInput_gml/extensions/GMTextInput/source/src"
tar cf - --exclude=out --exclude='_work*' --exclude='*.dll' --exclude='*.dylib' --exclude='*.so' --exclude='*.zip' \
  --exclude='*.xcframework' --exclude='*.wasm' --exclude=.git $FROM | ssh ubuntuvm 'mkdir -p ~/Github && cd ~/Github && tar xf -' 2>/dev/null
