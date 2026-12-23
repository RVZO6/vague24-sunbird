#!/usr/bin/env bash
# Builds the library, saves it where Sunbird looks, and writes the plugin that loads it.
set -euo pipefail
cd "$(dirname "$0")"
H="$HOME/Library/Application Support/libdiscord/sunbird"
clang -O2 -Wall -fexceptions -fvisibility=hidden -arch arm64 -mmacosx-version-min=13.0 -dynamiclib -install_name square.dylib -o square.dylib square.c
codesign -f -s - square.dylib 2>/dev/null
SHA=$(shasum -a 256 square.dylib | cut -d' ' -f1)
mkdir -p "$H/native"; cp square.dylib "$H/native/$SHA.dylib"
sed "s/@@SHA@@/$SHA/" plugin.js > vague24-squares.js
echo "$SHA"
