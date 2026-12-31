cmake_minimum_required(VERSION 3.20)
project(OpenGLSuperBible4 LANGUAGES C CXX)

# examples/src/shared/gl_state.h needs C++17 (structured bindings, [[nodiscard]]).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# GLUT. SB4_GLUT=freeglut uses the system library on Linux and macOS (freeglut / the GLUT framework); Windows has
# no system GLUT, so freeglut is built from source as a static library, and SB4_FETCH_FREEGLUT=ON does the same on
# any platform. SB4_GLUT=glfw builds the GLUT subset the demos use on GLFW (examples/glut_shim), which opens a native
# Wayland, X11, Windows or macOS window; GLFW comes from the system, or from source with SB4_FETCH_GLFW=ON (the
# default on Windows and macOS).
set(SB4_GLUT "freeglut" CACHE STRING "GLUT implementation: freeglut or glfw (the GLUT shim on GLFW)")
set_property(CACHE SB4_GLUT PROPERTY STRINGS freeglut glfw)
option(SB4_FETCH_FREEGLUT "Build freeglut from source instead of using the system GLUT" ${WIN32})
if(WIN32 OR APPLE)
  set(sb4_fetch_glfw_default ON)
else()
  set(sb4_fetch_glfw_default OFF)
endif()
option(SB4_FETCH_GLFW "Build GLFW from source instead of using the system GLFW (SB4_GLUT=glfw)" ${sb4_fetch_glfw_default})

# The demos are OpenGL 2.1 compatibility code and call ARB entry points that only libGL exports, not GLVND's
# libOpenGL; prefer libGL, as the old Makefiles' -lGL did.
set(OpenGL_GL_PREFERENCE LEGACY)
find_package(OpenGL REQUIRED)

if(SB4_GLUT STREQUAL "glfw")
  if(SB4_FETCH_GLFW)
    include(FetchContent)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(glfw
      URL https://github.com/glfw/glfw/archive/refs/tags/3.4.tar.gz)
    FetchContent_MakeAvailable(glfw)
  else()
    find_package(glfw3 3.3 REQUIRED)
  endif()
  # examples/CMakeLists.txt builds the shim as the sb4_glut library.
elseif(SB4_GLUT STREQUAL "freeglut")
  if(SB4_FETCH_FREEGLUT)
    include(FetchContent)
    set(FREEGLUT_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(FREEGLUT_BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
    set(FREEGLUT_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    FetchContent_Declare(freeglut
      URL https://github.com/FreeGLUTProject/freeglut/archive/refs/tags/v3.8.0.tar.gz)
    FetchContent_MakeAvailable(freeglut)
    add_library(sb4_glut INTERFACE)
    target_link_libraries(sb4_glut INTERFACE freeglut_static)
    target_include_directories(sb4_glut INTERFACE "${freeglut_SOURCE_DIR}/include" "${freeglut_SOURCE_DIR}/include/GL")
    target_compile_definitions(sb4_glut INTERFACE FREEGLUT_STATIC)
  else()
    find_package(GLUT REQUIRED)
    add_library(sb4_glut INTERFACE)
    target_link_libraries(sb4_glut INTERFACE GLUT::GLUT)
    if(NOT APPLE AND GLUT_INCLUDE_DIR AND EXISTS "${GLUT_INCLUDE_DIR}/GL/glut.h")
      # gltools.h includes the bare <glut.h>; the old Makefiles passed -I/usr/include/GL.
      target_include_directories(sb4_glut INTERFACE "${GLUT_INCLUDE_DIR}/GL")
    endif()
  endif()
else()
  message(FATAL_ERROR "SB4_GLUT=${SB4_GLUT}: expected freeglut or glfw")
endif()

if(APPLE)
  add_compile_definitions(GL_SILENCE_DEPRECATION)
elseif(MSVC)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

add_subdirectory(examples)
