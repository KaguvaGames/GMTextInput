cmake_minimum_required(VERSION 3.18)

# third_party: SheenBidi 2.9.0 (Apache License 2.0), unmodified, in sheenbidi/: the Unicode bidirectional algorithm.
# An OBJECT library whose objects go straight into our library (EXT_MAIN_TARGET): static libraries (iOS) do not absorb the
# static libraries they link. Its names get a prefix (gmtextinput_sheenbidi.h), so another extension's copy can't clash.
enable_language(C)
add_library(ext_third_party INTERFACE)
add_library(tp_sheenbidi OBJECT "${CMAKE_CURRENT_LIST_DIR}/gmtextinput_sheenbidi.c")
set_target_properties(tp_sheenbidi PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden C_STANDARD 11)
target_include_directories(tp_sheenbidi PRIVATE "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_LIST_DIR}/sheenbidi/Headers")
if(MSVC)
  target_compile_options(tp_sheenbidi PRIVATE /W0 /O2)
else()
  target_compile_options(tp_sheenbidi PRIVATE -w -O2)
endif()
if(NOT EXT_MAIN_TARGET)
  set(EXT_MAIN_TARGET "${PROJECT_NAME}")
endif()
target_sources(${EXT_MAIN_TARGET} PRIVATE $<TARGET_OBJECTS:tp_sheenbidi>)
target_include_directories(ext_third_party SYSTEM INTERFACE "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_LIST_DIR}/sheenbidi/Headers")
