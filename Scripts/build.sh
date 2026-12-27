#!/bin/bash
# SPDX-FileCopyrightText: 2026 PALIMPSEST contributors
# SPDX-FileCopyrightText: 2026 FRACTURE contributors
# SPDX-License-Identifier: AGPL-3.0-only

set -euo pipefail
cd "$(dirname "$0")/.."
if [[ -d /Library/Developer/CommandLineTools ]]; then
  export DEVELOPER_DIR="${DEVELOPER_DIR:-/Library/Developer/CommandLineTools}"
fi
export CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 "$@"
cmake --build build --target FRACTURE_AU FRACTURE_VST3 host_check fracture_tests polarity articulation render
ctest --test-dir build --output-on-failure
for item in AU/FRACTURE.component VST3/FRACTURE.vst3; do
  bundle="build/FRACTURE_artefacts/Release/$item"
  codesign --force --sign - --timestamp=none "$bundle"
  mkdir -p "Release/$(dirname "$item")"
  ditto "$bundle" "Release/$item"
  codesign --verify --strict "Release/$item"
  file "Release/$item/Contents/MacOS/FRACTURE"
  build/host_check_artefacts/Release/host_check "$PWD/Release/$item"
done
