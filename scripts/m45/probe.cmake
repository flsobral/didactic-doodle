# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
# Opt-in, local test build only. Observe both clients at the same API boundary.
function(magic_add_probe)
  set_property(SOURCE src/magic_context.c APPEND PROPERTY COMPILE_DEFINITIONS
    magic_context_begin_frame=magic_probe_begin magic_context_end_frame=magic_probe_end)
  target_sources(magic_core PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/magic_probe.c")
endfunction()
cmake_language(DEFER CALL magic_add_probe)
