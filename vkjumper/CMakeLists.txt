cmake_minimum_required(VERSION 3.16)
project(VkJumper LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(ANDROID)
  include(FetchContent)
  set(ALSOFT_UTILS OFF CACHE BOOL "" FORCE)
  set(ALSOFT_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(ALSOFT_TESTS OFF CACHE BOOL "" FORCE)
  set(ALSOFT_INSTALL OFF CACHE BOOL "" FORCE)
  set(ALSOFT_INSTALL_CONFIG OFF CACHE BOOL "" FORCE)
  set(ALSOFT_INSTALL_HRTF_DATA OFF CACHE BOOL "" FORCE)
  set(ALSOFT_INSTALL_AMBDEC_PRESETS OFF CACHE BOOL "" FORCE)
  set(ALSOFT_INSTALL_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(ALSOFT_INSTALL_UTILS OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(openal-soft
    GIT_REPOSITORY https://github.com/kcat/openal-soft.git
    GIT_TAG 1.25.2
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(openal-soft)

  add_library(vkjumper SHARED
    src/app/main.cpp
    src/platform/android/android_platform.cpp
    src/game/game.cpp
    src/game/game_impl.cpp
    src/game/game_world.cpp
    src/game/game_enemies.cpp
    src/game/game_render.cpp
    src/game/game_render_actors.cpp
    src/game/game_render_ui.cpp
    src/render/renderer.cpp
    src/audio/audio.cpp
    "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c"
  )
  target_include_directories(vkjumper PRIVATE
    "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue"
  )
  target_compile_definitions(vkjumper PRIVATE VK_USE_PLATFORM_ANDROID_KHR)
  find_library(ANDROID_VULKAN_LIB vulkan REQUIRED)
  find_library(ANDROID_LOG_LIB log REQUIRED)
  find_library(ANDROID_SYSTEM_LIB android REQUIRED)
  target_link_libraries(vkjumper PRIVATE
    OpenAL
    "${ANDROID_VULKAN_LIB}"
    "${ANDROID_LOG_LIB}"
    "${ANDROID_SYSTEM_LIB}"
  )
else()
  find_package(Vulkan REQUIRED)
  find_package(glfw3 CONFIG REQUIRED)
  find_package(OpenAL REQUIRED)

  add_executable(vkjumper
    src/app/main.cpp
    src/game/game.cpp
    src/game/game_impl.cpp
    src/game/game_world.cpp
    src/game/game_enemies.cpp
    src/game/game_render.cpp
    src/game/game_render_actors.cpp
    src/game/game_render_ui.cpp
    src/render/renderer.cpp
    src/audio/audio.cpp
  )
  target_link_libraries(vkjumper PRIVATE Vulkan::Vulkan glfw OpenAL::OpenAL)
  target_compile_definitions(vkjumper PRIVATE
    VKJUMPER_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")

  # ---- shader compilation (glslc or glslangValidator) ----
  find_program(GLSLC glslc)
  find_program(GLSLANG glslangValidator)
  if(NOT GLSLC AND NOT GLSLANG)
    message(FATAL_ERROR "Need glslc or glslangValidator (sudo apt install glslang-tools)")
  endif()

  set(SHADER_OUT ${CMAKE_BINARY_DIR}/shaders)
  file(MAKE_DIRECTORY ${SHADER_OUT})
  set(SPV_FILES)
  foreach(S quad.vert quad.frag)
    set(IN  ${CMAKE_SOURCE_DIR}/shaders/${S})
    set(OUT ${SHADER_OUT}/${S}.spv)
    if(GLSLC)
      add_custom_command(OUTPUT ${OUT} COMMAND ${GLSLC} ${IN} -o ${OUT} DEPENDS ${IN})
    else()
      add_custom_command(OUTPUT ${OUT} COMMAND ${GLSLANG} -V ${IN} -o ${OUT} DEPENDS ${IN})
    endif()
    list(APPEND SPV_FILES ${OUT})
  endforeach()
  add_custom_target(shaders ALL DEPENDS ${SPV_FILES})
  add_dependencies(vkjumper shaders)
  # the executable looks for ./shaders/*.spv next to itself
  add_custom_command(TARGET vkjumper POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${SHADER_OUT} $<TARGET_FILE_DIR:vkjumper>/shaders)
  add_custom_command(TARGET vkjumper POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:vkjumper>/assets)
endif()

target_include_directories(vkjumper PRIVATE
  src/app
  src/audio
  src/game
  src/render
  src/platform/android
  third_party
)
