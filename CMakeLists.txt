cmake_minimum_required(VERSION 3.25)

project("EDUI-Plus" VERSION 0.4.4 LANGUAGES C CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The read-only developer tool needs neither game movies nor player dependencies.
option(EDUI_PROBE_ONLY "Configure the developer probe without player assets" OFF)
add_subdirectory(third_party/minhook EXCLUDE_FROM_ALL)
add_subdirectory(src/probe)
if(EDUI_PROBE_ONLY)
  return()
endif()

# Use the pinned libdeflate zlib codec statically. No extra runtime DLL.
include(FetchContent)
set(archive "${CMAKE_SOURCE_DIR}/build/libdeflate-v1.24.tar.gz")
if(NOT EXISTS "${archive}")
  set(archive "https://codeload.github.com/ebiggers/libdeflate/tar.gz/refs/tags/v1.24")
endif()
FetchContent_Declare(libdeflate
  URL "${archive}"
  DOWNLOAD_NAME libdeflate-v1.24.tar.gz
  URL_HASH SHA256=ad8d3723d0065c4723ab738be9723f2ff1cb0f1571e8bfcf0301ff9661f475e8
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(LIBDEFLATE_BUILD_SHARED_LIB OFF)
set(LIBDEFLATE_BUILD_GZIP OFF)
set(LIBDEFLATE_BUILD_STATIC_LIB ON)
FetchContent_MakeAvailable(libdeflate)
set_property(DIRECTORY "${libdeflate_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)
# Parse the local Market.json without initializing COM on the game's UI thread.
set(json_archive "${CMAKE_SOURCE_DIR}/build/yyjson-0.12.0.tar.gz")
if(NOT EXISTS "${json_archive}")
  set(json_archive "https://codeload.github.com/ibireme/yyjson/tar.gz/refs/tags/0.12.0")
endif()
FetchContent_Declare(yyjson
  URL "${json_archive}"
  URL_HASH SHA256=b16246f617b2a136c78d73e5e2647c6f1de1313e46678062985bdcf1f40bb75d
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(YYJSON_INSTALL OFF CACHE BOOL "" FORCE)
set(YYJSON_DISABLE_WRITER ON CACHE BOOL "" FORCE)
set(YYJSON_DISABLE_UTILS ON CACHE BOOL "" FORCE)
set(YYJSON_DISABLE_INCR_READER ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(yyjson)
configure_file(src/plugin/EDUI-Plus.rc.in EDUI-Plus.rc @ONLY)

add_library(radio_backend STATIC
  src/features/radio/audio.cpp src/features/radio/audio.h
  src/features/radio/game_music.cpp src/features/radio/game_music.h
  src/features/radio/catalog.cpp src/features/radio/catalog.h
  src/features/radio/history.cpp src/features/radio/history.h
  src/features/radio/player.cpp src/features/radio/player.h
  src/features/radio/playback_journal.h src/runtime/session_journal.h
  src/features/radio/bridge.cpp src/features/radio/bridge.h
)
target_include_directories(radio_backend PUBLIC src)
target_compile_definitions(radio_backend PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_compile_options(radio_backend PRIVATE /W4 /EHsc /permissive- /utf-8)
target_link_libraries(radio_backend PUBLIC shell32 ole32 bcrypt PRIVATE yyjson)

set(plugin_sources
  src/plugin/proxy.cpp
  src/plugin/EDUI-Plus.def
  src/plugin/EDUI-Plus.rc.in
  src/compatibility/game_builds.h
  src/compatibility/ui_compatibility.h
  src/probe/bridge.h
  src/localization/locale.h
  src/localization/locale.cpp
  src/scaleform/panel_locales.h
  src/runtime/runtime.cpp
  src/runtime/runtime.h
  src/runtime/log_callback.h
  src/scaleform/scaleform_resource_patch.cpp
  src/scaleform/scaleform_resource_patch.h
  src/features/navigation_search/search_keyboard.cpp
  src/features/navigation_search/search_keyboard.h
  src/features/navigation_search/search_panel.as.inc
  src/features/market_search/market_search.as.inc
  src/features/market_search/market_list.as.inc
  src/features/quantity_input/quantity_editor.as.inc
  src/features/market_search/market_aliases.h
  src/features/market_search/market_aliases.cpp
  src/features/radio/radio_home.as.inc
  src/features/radio/radio_playlist.as.inc
)
set_source_files_properties(src/plugin/EDUI-Plus.rc.in src/features/navigation_search/search_panel.as.inc
  src/features/market_search/market_search.as.inc src/features/market_search/market_list.as.inc
  src/features/quantity_input/quantity_editor.as.inc
  src/features/radio/radio_home.as.inc src/features/radio/radio_playlist.as.inc
  PROPERTIES HEADER_FILE_ONLY TRUE)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" FILES ${plugin_sources})
add_library(EDUI-Plus SHARED "${CMAKE_CURRENT_BINARY_DIR}/EDUI-Plus.rc" ${plugin_sources})

target_compile_definitions(EDUI-Plus PRIVATE EDUI_PLUS_RADIO EDUI_PLUS_VERSION=L"${PROJECT_VERSION}")

target_compile_definitions(EDUI-Plus PRIVATE
  WIN32_LEAN_AND_MEAN
  NOMINMAX
  UNICODE
  _UNICODE
  _CRT_SECURE_NO_WARNINGS
)

target_compile_options(EDUI-Plus PRIVATE
  "$<$<COMPILE_LANGUAGE:CXX>:/W4;/EHsc;/permissive->"
)

set(panel_dir "${CMAKE_SOURCE_DIR}/build/native-package")
if(NOT EXISTS "${panel_dir}/localized_deltas.h")
  message(FATAL_ERROR "Generate all locale deltas with tools/build_localized_panels.py first. See README.md.")
endif()
target_include_directories(EDUI-Plus PRIVATE src "${panel_dir}")
target_link_libraries(EDUI-Plus PRIVATE minhook libdeflate::libdeflate_static bcrypt user32 shell32 ole32 yyjson version radio_backend)
set_target_properties(EDUI-Plus PROPERTIES
  PREFIX ""
  OUTPUT_NAME "${PROJECT_NAME}"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
)

install(TARGETS EDUI-Plus RUNTIME DESTINATION .)

# Exercise the navigation data source without having to start the game.
add_executable(navigation_preview EXCLUDE_FROM_ALL
  offline/preview/navigation.cpp
  offline/preview/navigation_preview.cpp
)
target_compile_options(navigation_preview PRIVATE /W4 /EHsc /permissive- /utf-8)
target_link_libraries(navigation_preview PRIVATE windowsapp)

add_executable(panel_replay EXCLUDE_FROM_ALL offline/replay/panel_replay.cpp offline/replay/navigation_panel.cpp)
target_compile_options(panel_replay PRIVATE /W4 /EHsc /permissive-)

foreach(test IN ITEMS test_resource test_localized_panels)
  add_executable(${test} EXCLUDE_FROM_ALL tests/${test}.cpp src/features/market_search/market_aliases.cpp src/localization/locale.cpp)
  target_include_directories(${test} PRIVATE src "${panel_dir}")
  target_compile_definitions(${test} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
  target_compile_options(${test} PRIVATE /W4 /EHsc /permissive- /utf-8)
  target_link_libraries(${test} PRIVATE minhook libdeflate::libdeflate_static bcrypt user32 shell32 ole32 yyjson version)
endforeach()
target_compile_definitions(test_resource PRIVATE EDUI_PLUS_RADIO)
target_link_libraries(test_resource PRIVATE radio_backend)
foreach(test IN ITEMS test_radio_audio test_radio_catalog test_radio_player test_radio_history test_radio_travel)
  add_executable(${test} EXCLUDE_FROM_ALL tests/${test}.cpp)
  target_compile_definitions(${test} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
  target_compile_options(${test} PRIVATE /W4 /EHsc /permissive- /utf-8)
  target_link_libraries(${test} PRIVATE radio_backend)
endforeach()
