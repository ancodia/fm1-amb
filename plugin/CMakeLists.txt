# SPDX-License-Identifier: MPL-2.0
# KHARAYO as a CLAP plug-in (Linux): cmake -S plugin -B plugin/build && cmake --build plugin/build  ->  plugin/build/KHARAYO.clap
cmake_minimum_required(VERSION 3.16)
project(kharayo_clap CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK REQUIRED gtk+-3.0)
pkg_check_modules(WEBKIT REQUIRED webkit2gtk-4.1)
pkg_check_modules(ALSA REQUIRED alsa)
find_package(Python3 REQUIRED)
find_program(NODE node REQUIRED)
set(ED ${CMAKE_SOURCE_DIR}/../web/editor)
file(GLOB ED_FILES ${ED}/*)
add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/params.gen.h
  COMMAND ${NODE} ${CMAKE_SOURCE_DIR}/tools/gen_params.mjs ${ED}/params.json ${CMAKE_BINARY_DIR}/params.gen.h
  DEPENDS ${ED}/params.json ${CMAKE_SOURCE_DIR}/tools/gen_params.mjs)
add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/assets.gen.cpp
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/embed.py ${CMAKE_BINARY_DIR}/assets.gen.cpp ${ED}
  DEPENDS ${ED_FILES} ${CMAKE_SOURCE_DIR}/tools/embed.py)
add_library(kharayo MODULE src/plugin.cpp src/link.cpp ${CMAKE_BINARY_DIR}/assets.gen.cpp ${CMAKE_BINARY_DIR}/params.gen.h)
target_include_directories(kharayo PRIVATE src ${CMAKE_BINARY_DIR} third_party/clap/include third_party/choc ${GTK_INCLUDE_DIRS} ${WEBKIT_INCLUDE_DIRS} ${ALSA_INCLUDE_DIRS})
target_link_libraries(kharayo PRIVATE ${GTK_LIBRARIES} ${WEBKIT_LIBRARIES} ${ALSA_LIBRARIES} pthread)
target_compile_options(kharayo PRIVATE -Wall -Wno-unused-parameter)
set_target_properties(kharayo PROPERTIES PREFIX "" OUTPUT_NAME "KHARAYO" SUFFIX ".clap" CXX_VISIBILITY_PRESET hidden)

# a small CLAP host to try the plug-in without a DAW: build/host_smoke build/KHARAYO.clap [--gui]
find_package(X11)
if(X11_FOUND)
  add_executable(host_smoke tests/host_smoke.cpp)
  target_include_directories(host_smoke PRIVATE third_party/clap/include ${X11_INCLUDE_DIR})
  target_link_libraries(host_smoke PRIVATE ${X11_LIBRARIES} dl)
endif()

add_executable(link_test tests/link_test.cpp src/link.cpp)
target_include_directories(link_test PRIVATE src ${ALSA_INCLUDE_DIRS})
target_link_libraries(link_test PRIVATE ${ALSA_LIBRARIES} pthread)
