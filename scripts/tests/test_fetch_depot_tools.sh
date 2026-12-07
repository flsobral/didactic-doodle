#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/mdb-fetch-depot-tools.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

git init --bare "$tmp/origin.git" >/dev/null
git init -b main "$tmp/seed" >/dev/null
git -C "$tmp/seed" config user.name "MDB test"
git -C "$tmp/seed" config user.email "mdb-test@example.invalid"
printf 'pinned source\n' > "$tmp/seed/README.md"
git -C "$tmp/seed" add README.md
git -C "$tmp/seed" commit -m "initial source" >/dev/null
git -C "$tmp/seed" remote add origin "$tmp/origin.git"
git -C "$tmp/seed" push -u origin main >/dev/null
git --git-dir="$tmp/origin.git" symbolic-ref HEAD refs/heads/main
pin=$(git -C "$tmp/seed" rev-parse HEAD)

TOTALCROSS_DEPOT_TOOLS_REPO="$tmp/origin.git" \
TOTALCROSS_DEPOT_TOOLS_REF="$pin" \
TOTALCROSS_DEPOT_TOOLS_DIR="$tmp/cache" \
  bash "$root/deps/fetch-depot-tools.sh" >/dev/null

# Generated caches are untracked and must not make a correct pinned checkout
# unusable on its next invocation.
mkdir -p "$tmp/cache/libpng/local"
printf 'generated\n' > "$tmp/cache/libpng/local/output.txt"
TOTALCROSS_DEPOT_TOOLS_REPO="$tmp/origin.git" \
TOTALCROSS_DEPOT_TOOLS_REF="$pin" \
TOTALCROSS_DEPOT_TOOLS_DIR="$tmp/cache" \
  bash "$root/deps/fetch-depot-tools.sh" >/dev/null

printf 'local edit\n' > "$tmp/cache/README.md"
if TOTALCROSS_DEPOT_TOOLS_REPO="$tmp/origin.git" \
  TOTALCROSS_DEPOT_TOOLS_REF="$pin" \
  TOTALCROSS_DEPOT_TOOLS_DIR="$tmp/cache" \
  bash "$root/deps/fetch-depot-tools.sh" >/dev/null 2>&1; then
  echo "expected tracked modifications to be rejected" >&2
  exit 1
fi

git -C "$tmp/cache" checkout -- README.md
printf 'new source\n' > "$tmp/seed/README.md"
git -C "$tmp/seed" add README.md
git -C "$tmp/seed" commit -m "second source" >/dev/null
git -C "$tmp/seed" push origin main >/dev/null
other_pin=$(git -C "$tmp/seed" rev-parse HEAD)
if TOTALCROSS_DEPOT_TOOLS_REPO="$tmp/origin.git" \
  TOTALCROSS_DEPOT_TOOLS_REF="$other_pin" \
  TOTALCROSS_DEPOT_TOOLS_DIR="$tmp/cache" \
  bash "$root/deps/fetch-depot-tools.sh" >/dev/null 2>&1; then
  echo "expected a mismatched existing checkout to be rejected" >&2
  exit 1
fi
[[ $(git -C "$tmp/cache" rev-parse HEAD) == "$pin" ]]

echo "fetch-depot-tools safety checks passed"
