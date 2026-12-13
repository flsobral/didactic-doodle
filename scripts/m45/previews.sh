#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail
cd "$(dirname "$0")/../../artifacts/mdb-m4.5-visual-fidelity"
mkdir -p readme-previews
for scene in quotes dashboard gallery; do
  width=850
  if [[ "$scene" = quotes ]]; then width=564; fi
  ffmpeg -loglevel error -y -i "videos/$scene-c-java.mp4" -filter_complex \
    "fps=10,scale=$width:-1:flags=lanczos,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" \
    -loop 0 "readme-previews/$scene-c-java.gif"
done
