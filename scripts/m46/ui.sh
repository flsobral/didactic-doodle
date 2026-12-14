#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
set -eu
cd "$(dirname "$0")/../.."
id=${1:?pass simulator UDID}
shift
ruby scripts/m46/ui_project.rb
xcodebuild -project build/m46/ui/ShowcaseTests.xcodeproj -scheme TouchTests \
  -derivedDataPath build/m46/ui/derived -destination "platform=iOS Simulator,id=$id" \
  -parallel-testing-enabled NO "$@"
