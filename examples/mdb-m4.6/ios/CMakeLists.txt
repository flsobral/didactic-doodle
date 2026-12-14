# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only

if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
  message(FATAL_ERROR "MDBShowcase iOS requires an iOS CMake toolchain (CMAKE_SYSTEM_NAME=iOS).")
endif()
if(NOT BOARD_BACKEND STREQUAL "IOS_NATIVE" OR NOT DOODLE_RENDERER STREQUAL "SKIA")
  message(FATAL_ERROR "MDBShowcase iOS requires BOARD_BACKEND=IOS_NATIVE and DOODLE_RENDERER=SKIA.")
endif()
if(NOT MAGIC_BACKEND STREQUAL "CPU" AND NOT MAGIC_BACKEND STREQUAL "OPENGL" AND NOT MAGIC_BACKEND STREQUAL "METAL")
  message(FATAL_ERROR "MDBShowcase iOS supports MAGIC_BACKEND=CPU, OPENGL, or METAL.")
endif()

add_executable(MDBShowcase MACOSX_BUNDLE MDBShowcase.mm)
mdb_showcase_sources(MDBShowcase)
target_link_libraries(MDBShowcase PRIVATE Board::Ios Magic::Magic Doodle::Skia z)
target_compile_features(MDBShowcase PRIVATE c_std_11 cxx_std_17)
target_compile_definitions(MDBShowcase PRIVATE
  MDB_IOS_OPENGL=$<STREQUAL:${MAGIC_BACKEND},OPENGL>
  MDB_IOS_METAL=$<STREQUAL:${MAGIC_BACKEND},METAL>)
target_compile_options(MDBShowcase PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)

set(_mdb_ios_assets_dir "${CMAKE_CURRENT_LIST_DIR}/../../mdb-m4.5/demos/assets")
set(_mdb_ios_assets
  MDB-Bold.ttf
  MDB-ExtraBold.ttf
  MDB-ExtraBoldItalic.ttf
  Montserrat-OFL.txt
  quotes-fixture.txt
  pixel-landscape.png)
foreach(_asset IN LISTS _mdb_ios_assets)
  set(_asset_path "${_mdb_ios_assets_dir}/${_asset}")
  if(NOT EXISTS "${_asset_path}")
    message(FATAL_ERROR "MDBShowcase iOS requires bundled resource ${_asset_path}.")
  endif()
  set_source_files_properties("${_asset_path}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  target_sources(MDBShowcase PRIVATE "${_asset_path}")
endforeach()

set_target_properties(MDBShowcase PROPERTIES
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/Info.plist"
  XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.amalgam.mdb.showcase"
  XCODE_ATTRIBUTE_PRODUCT_NAME "MDBShowcase"
  XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
  XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
  XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
  XCODE_ATTRIBUTE_ARCHS "arm64"
  XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/examples/mdb-m4.6/ios")

foreach(_configuration DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
  set_target_properties(MDBShowcase PROPERTIES
    "RUNTIME_OUTPUT_DIRECTORY_${_configuration}" "${CMAKE_BINARY_DIR}/examples/mdb-m4.6/ios")
endforeach()
