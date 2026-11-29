cmake_minimum_required(VERSION 3.16)
project(VkJumper CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(OpenAL REQUIRED)

add_executable(vkjumper
  src/main.cpp
  src/game.cpp
  src/renderer.cpp
  src/audio.cpp
)
target_link_libraries(vkjumper PRIVATE Vulkan::Vulkan glfw OpenAL::OpenAL)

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
