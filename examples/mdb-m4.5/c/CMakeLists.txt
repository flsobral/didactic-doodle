# SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
# SPDX-License-Identifier: LGPL-2.1-only
cmake_minimum_required(VERSION 3.21)
project(MdbShowcaseC LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Board CONFIG REQUIRED)
find_package(Magic CONFIG REQUIRED)
find_package(Doodle CONFIG REQUIRED)

add_executable(mdb_showcase_c main.c)
set_target_properties(mdb_showcase_c PROPERTIES LINKER_LANGUAGE CXX)
target_link_libraries(mdb_showcase_c PRIVATE
  Board::Board
  Board::Sdl2
  Magic::Magic
  Doodle::Doodle
  Doodle::Skia
)
