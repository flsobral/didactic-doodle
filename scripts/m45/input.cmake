# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
function(board_add_input_probe)
  set_property(SOURCE src/board_core.c APPEND PROPERTY COMPILE_DEFINITIONS
    board_app_create=board_probe_create)
  target_sources(board_core PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/board_input_probe.c")
endfunction()
cmake_language(DEFER CALL board_add_input_probe)
