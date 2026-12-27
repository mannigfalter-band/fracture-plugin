#!/bin/bash
# SPDX-FileCopyrightText: 2026 FRACTURE contributors
# SPDX-License-Identifier: AGPL-3.0-only

set -euo pipefail
cd "$(dirname "$0")/.."
dest="$HOME/Library/Audio/Plug-Ins/Components/FRACTURE.component"
if [[ -e "$dest" || -L "$dest" ]]; then echo "Already installed, check version manually."; exit 1; fi
src="$PWD/Release/AU/FRACTURE.component"
mkdir "$dest"
trap 'rm -rf "$dest"' EXIT
ditto "$src" "$dest"
for n in {1..10}; do
 sleep 1
 if auval -l | grep 'Frct Mnft' >/dev/null; then break; fi
done
auval -strict -v aufx Frct Mnft
