# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only

if(NOT DEFINED ENV{MDB_WIN32_XWIN_ROOT})
  message(FATAL_ERROR "Set MDB_WIN32_XWIN_ROOT to the splat directory produced by xwin.")
endif()

set(_mdb_xwin "$ENV{MDB_WIN32_XWIN_ROOT}")
set(_mdb_xwin_crt "${_mdb_xwin}/crt")
set(_mdb_xwin_sdk "${_mdb_xwin}/sdk")

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)
set(CMAKE_SYSTEM_VERSION 10.0.26100.0)
set(CMAKE_C_COMPILER clang-cl)
set(CMAKE_CXX_COMPILER clang-cl)
set(CMAKE_C_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_CXX_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_LINKER lld-link CACHE FILEPATH "Windows PE linker")
set(CMAKE_AR llvm-lib CACHE FILEPATH "COFF library manager")
set(CMAKE_RC_COMPILER llvm-rc CACHE FILEPATH "Windows resource compiler")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "Static MSVC runtime" FORCE)

set(_mdb_windows_includes
  "${_mdb_xwin_crt}/include"
  "${_mdb_xwin_sdk}/include/ucrt"
  "${_mdb_xwin_sdk}/include/shared"
  "${_mdb_xwin_sdk}/include/um"
  "${_mdb_xwin_sdk}/include/winrt")
foreach(_mdb_include IN LISTS _mdb_windows_includes)
  string(APPEND CMAKE_C_FLAGS_INIT " /I${_mdb_include}")
  string(APPEND CMAKE_CXX_FLAGS_INIT " /I${_mdb_include}")
endforeach()
string(APPEND CMAKE_CXX_FLAGS_INIT " /EHsc")

set(_mdb_windows_libs
  "${_mdb_xwin_crt}/lib/x86"
  "${_mdb_xwin_sdk}/lib/ucrt/x86"
  "${_mdb_xwin_sdk}/lib/um/x86")
foreach(_mdb_library IN LISTS _mdb_windows_libs)
  string(APPEND CMAKE_EXE_LINKER_FLAGS_INIT " /libpath:${_mdb_library}")
  string(APPEND CMAKE_SHARED_LINKER_FLAGS_INIT " /libpath:${_mdb_library}")
  string(APPEND CMAKE_MODULE_LINKER_FLAGS_INIT " /libpath:${_mdb_library}")
endforeach()

set(CMAKE_FIND_ROOT_PATH "${_mdb_xwin_crt}" "${_mdb_xwin_sdk}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE NEVER)
