# Developer-only observer. Keep its artifact out of the player's install tree.
configure_file(EDUI-Probe.rc.in EDUI-Probe.rc @ONLY)
add_library(EDUI-Probe SHARED EXCLUDE_FROM_ALL
  bridge.h observer.cpp runtime.cpp
  "${CMAKE_CURRENT_BINARY_DIR}/EDUI-Probe.rc"
  ../plugin/proxy.cpp ../plugin/EDUI-Plus.def
  ../scaleform/scaleform_resource_patch.cpp
  ../features/navigation_search/search_keyboard.cpp
)
target_include_directories(EDUI-Probe PRIVATE ..)
target_compile_definitions(EDUI-Probe PRIVATE
  EDUI_PROBE_ONLY WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
target_compile_options(EDUI-Probe PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/W4;/EHsc;/permissive->")
target_link_libraries(EDUI-Probe PRIVATE minhook bcrypt version user32)
set_target_properties(EDUI-Probe PROPERTIES
  PREFIX ""
  RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/devtools"
  RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/devtools/Debug"
)

add_executable(test_probe_bridge EXCLUDE_FROM_ALL ../../tests/test_probe_bridge.cpp)
target_include_directories(test_probe_bridge PRIVATE ..)
target_compile_definitions(test_probe_bridge PRIVATE EDUI_PROBE_ONLY WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_compile_options(test_probe_bridge PRIVATE /W4 /EHsc /permissive-)
target_link_libraries(test_probe_bridge PRIVATE bcrypt)
set_target_properties(test_probe_bridge PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/devtools")
add_dependencies(test_probe_bridge EDUI-Probe)
