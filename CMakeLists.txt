cmake_minimum_required(VERSION 3.16)
project(SaturnRecomp C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(SATURN_WINDOW "Build saturnwin (SDL2 + Vulkan window front end)" ON)
option(SATURN_NATIVE "Use -march=native (not for redistributable builds)" ON)

set(INC runner/include recompiler/include external/sh2-recomp-core/common)
set(CORE
  runner/src/bus.c runner/src/scu_dsp.c runner/src/sh2_interp.c runner/src/bios.c
  runner/src/cdblock.c runner/src/vdp1.c runner/src/debugview.c runner/src/vdp2.c runner/src/widescreen.c runner/src/cheats.c
  runner/src/m68k.c runner/src/m68k_bus.c runner/src/scsp.c runner/src/scsp_dsp.c
  runner/src/sound.c runner/src/png.c runner/src/smpc.c runner/src/runtime_settings.c
  recompiler/src/disc.c recompiler/src/game_config.c
  external/sh2-recomp-core/common/sh2_decoder.c)

function(saturn_flags tgt)
  target_include_directories(${tgt} PRIVATE ${INC})
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${tgt} PRIVATE -O3)
    if(SATURN_NATIVE)
      target_compile_options(${tgt} PRIVATE -march=native -mtune=native)
    endif()
  endif()
  if(UNIX)
    target_link_libraries(${tgt} PRIVATE m pthread)
  endif()
  if(MINGW)
    target_link_options(${tgt} PRIVATE -Wl,--stack,67108864)
  endif()
  # Binaries go in runner/ so they find runner/shaders/*.spv like build.ps1's output.
  set_target_properties(${tgt} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/runner)
endfunction()

# Headless runtime (no SDL/Vulkan): handy for tests and screenshot capture.
add_executable(saturnboot ${CORE} runner/src/boot.c)
saturn_flags(saturnboot)

if(SATURN_WINDOW)
  find_package(SDL2 REQUIRED)
  find_package(Vulkan REQUIRED)
  find_program(GLSLC glslc HINTS $ENV{VULKAN_SDK}/Bin $ENV{VULKAN_SDK}/bin)
  if(NOT GLSLC)
    message(FATAL_ERROR "glslc not found (Vulkan SDK or mingw-w64-x86_64-shaderc)")
  endif()

  set(SHADERS vdp1.comp vdp2.comp postprocess.comp game_overlay.vert game_overlay.frag)
  set(SPV "")
  foreach(s ${SHADERS})
    set(out ${CMAKE_SOURCE_DIR}/runner/shaders/${s}.spv)
    add_custom_command(OUTPUT ${out}
      COMMAND ${GLSLC} ${CMAKE_SOURCE_DIR}/runner/shaders/${s} -O -o ${out}
      DEPENDS ${CMAKE_SOURCE_DIR}/runner/shaders/${s}
      COMMENT "glslc ${s}")
    list(APPEND SPV ${out})
  endforeach()
  add_custom_target(shaders ALL DEPENDS ${SPV})

  add_executable(saturnwin ${CORE}
    runner/src/window.c runner/src/vulkan_renderer.c
    runner/src/game_overlay.c runner/src/game_overlay_vk.c)
  saturn_flags(saturnwin)
  add_dependencies(saturnwin shaders)
  if(MINGW)
    target_link_libraries(saturnwin PRIVATE mingw32)   # must precede SDL2main
  endif()
  if(TARGET SDL2::SDL2main)
    target_link_libraries(saturnwin PRIVATE SDL2::SDL2main)
  endif()
  if(TARGET SDL2::SDL2)
    target_link_libraries(saturnwin PRIVATE SDL2::SDL2)
  else()
    target_include_directories(saturnwin PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(saturnwin PRIVATE ${SDL2_LIBRARIES})
  endif()
  target_link_libraries(saturnwin PRIVATE Vulkan::Vulkan)
endif()
