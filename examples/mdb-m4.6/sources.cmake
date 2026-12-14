# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
function(mdb_showcase_sources target)
  set(mobile "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  set(app "${mobile}/../mdb-m4.5/demos/c")
  target_sources(${target} PRIVATE "${mobile}/showcase.c" "${app}/application.c"
                 "${app}/quotes.c" "${app}/dashboard.c" "${app}/gallery.c")
  target_include_directories(${target} PRIVATE "${mobile}" "${app}")
  target_compile_features(${target} PRIVATE c_std_11)
endfunction()
