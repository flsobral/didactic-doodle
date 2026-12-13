#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail
cd "$(dirname "$0")/../../artifacts/mdb-m4.5-visual-fidelity"
mkdir -p readme-previews

make_preview() {
  local name=$1 width=$2 fps=$3
  ffmpeg -loglevel error -y -i "videos/$name.mp4" -filter_complex \
    "fps=$fps,scale=$width:-1:flags=lanczos,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" \
    -loop 0 "readme-previews/$name.gif"
}

# Use the full presentation timeline at half the original frame rate.
make_preview quotes 432 15
make_preview dashboard 960 15
make_preview gallery 960 15

# Retain the smaller synchronized comparisons for side-by-side review.
make_preview quotes-c-java 564 10
make_preview dashboard-c-java 850 10
make_preview gallery-c-java 850 10
