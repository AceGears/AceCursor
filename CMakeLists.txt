cmake_minimum_required(VERSION 3.21)
project(AceCursor VERSION 0.4.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  add_compile_options(/utf-8 /EHsc /MP $<$<COMPILE_LANGUAGE:CXX>:/permissive->)
  add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
endif()

file(GLOB PLUTOVG third_party/plutovg/source/*.c)
file(GLOB WEBP third_party/libwebp/src/dec/*.c third_party/libwebp/src/demux/*.c third_party/libwebp/src/dsp/*.c
  third_party/libwebp/src/enc/*.c third_party/libwebp/src/mux/*.c third_party/libwebp/src/utils/*.c third_party/libwebp/sharpyuv/*.c)
add_library(vendor STATIC ${PLUTOVG} third_party/plutosvg/plutosvg.c ${WEBP})
target_include_directories(vendor SYSTEM PUBLIC third_party/plutovg/include third_party/plutosvg third_party/libwebp third_party/libwebp/src)
target_compile_definitions(vendor PUBLIC PLUTOVG_BUILD_STATIC PLUTOSVG_BUILD_STATIC PRIVATE PLUTOVG_BUILD PLUTOSVG_BUILD)

# Fonts are compiled in so the app is one self-contained file.
set(FONT_CPP ${CMAKE_BINARY_DIR}/fonts.cpp)
add_custom_command(OUTPUT ${FONT_CPP}
  COMMAND ${CMAKE_COMMAND} -DOUT=${FONT_CPP} -DDIR=${CMAKE_SOURCE_DIR}/assets/fonts -P ${CMAKE_SOURCE_DIR}/tools/embed.cmake
  DEPENDS tools/embed.cmake assets/fonts/Display.ttf assets/fonts/Body.ttf assets/fonts/BodyBold.ttf)
# So are the drawn character frames (built by tools/pack_sprites.py).
set(SPRITE_CPP ${CMAKE_BINARY_DIR}/sprites.cpp)
add_custom_command(OUTPUT ${SPRITE_CPP}
  COMMAND ${CMAKE_COMMAND} -DIN=${CMAKE_SOURCE_DIR}/assets/characters/anime-tabby.acsp -DNAME=sprite_anime_tabby -DOUT=${SPRITE_CPP} -P ${CMAKE_SOURCE_DIR}/tools/embed-file.cmake
  DEPENDS tools/embed-file.cmake assets/characters/anime-tabby.acsp)
file(GLOB CORE src/core/*.cpp src/ui/*.cpp)
add_library(core STATIC ${CORE} ${FONT_CPP} ${SPRITE_CPP})
target_include_directories(core PUBLIC src SYSTEM PUBLIC third_party/json third_party/stb)
target_link_libraries(core PUBLIC vendor)

if(WIN32)
  enable_language(RC)
  add_executable(AceCursor WIN32 src/win/main.cpp src/win/app.rc)
  target_link_libraries(AceCursor PRIVATE core user32 gdi32 shell32 ole32 comdlg32 advapi32 winmm wtsapi32 dwmapi)
  if(MSVC)
    target_link_options(AceCursor PRIVATE /MANIFEST:NO)  # ours is in app.rc
  endif()
endif()

option(ACE_TESTS "Build tests and developer tools" ON)
if(ACE_TESTS)
  enable_testing()
  add_executable(ace_tests tests/tests.cpp)
  target_link_libraries(ace_tests PRIVATE core)
  add_test(NAME unit COMMAND ace_tests)
  add_executable(ace_tool tools/tool.cpp)
  target_link_libraries(ace_tool PRIVATE core)
endif()
