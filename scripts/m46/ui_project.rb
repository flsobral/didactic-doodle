# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
# Generate a local test-only runner for the already installed showcase.
require 'xcodeproj'
require 'fileutils'
dir = File.expand_path('build/m46/ui')
FileUtils.mkdir_p(dir)
project = Xcodeproj::Project.new("#{dir}/ShowcaseTests.xcodeproj")
target = project.new_target(:ui_test_bundle, 'TouchTests', :ios, '17.0')
target.build_configurations.each do |config|
  config.build_settings['GENERATE_INFOPLIST_FILE'] = 'YES'
  config.build_settings['PRODUCT_BUNDLE_IDENTIFIER'] = 'com.amalgam.mdb.touchtests'
  config.build_settings['SWIFT_VERSION'] = '5.0'
  config.build_settings['TARGETED_DEVICE_FAMILY'] = '1,2'
end
src = project.main_group.new_file(File.expand_path('scripts/m46/TouchTests.swift'))
target.source_build_phase.add_file_reference(src)
project.save
scheme = Xcodeproj::XCScheme.new
scheme.add_build_target(target)
scheme.add_test_target(target)
scheme.save_as(project.path, 'TouchTests')
