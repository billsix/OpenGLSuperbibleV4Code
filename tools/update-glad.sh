#!/usr/bin/env bash
#
# Regenerate the vendored glad 2 OpenGL loader in examples/src/shared/glad/ from the
# glad2 generator on PyPI (github.com/Dav1dde/glad): an OpenGL 2.1 compatibility
# profile plus the extensions the demos query or call, with glad's built-in loader (the
# freeglut and Apple GLUT builds load through it; the GLFW shim passes
# glfwGetProcAddress). Runs on the host or in the container from any directory; needs
# python3 with venv and network access to PyPI. --reproducible makes glad use the
# Khronos XML it ships rather than fetch the current one, so the same GLAD_VERSION
# regenerates the same files.
#   make update-glad [GLAD_VERSION=2.0.8]
set -euo pipefail

declare -r glad_version="${GLAD_VERSION:-2.0.8}"
declare repo
repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
declare -r dest="$repo/examples/src/shared/glad"
# Each extension is one the demos test with a GLEE_* macro
# (examples/src/shared/sb4_gl_loader.h), or one whose entry points or enums they or the
# vendored ImGui OpenGL 3 renderer use.
declare -a extensions=(
    GL_ARB_draw_buffers
    GL_ARB_fragment_shader
    GL_ARB_multisample
    GL_ARB_multitexture
    GL_ARB_occlusion_query
    GL_ARB_pixel_buffer_object
    GL_ARB_shader_objects
    GL_ARB_shading_language_100
    GL_ARB_shadow
    GL_ARB_shadow_ambient
    GL_ARB_texture_cube_map
    GL_ARB_texture_env_add
    GL_ARB_texture_float
    GL_ARB_texture_non_power_of_two
    GL_ARB_vertex_array_object
    GL_ARB_vertex_shader
    GL_EXT_bgra
    GL_EXT_framebuffer_object
    GL_EXT_packed_depth_stencil
    GL_EXT_secondary_color
    GL_EXT_texture_filter_anisotropic
)
declare scratch
scratch="$(mktemp -d)"
trap 'rm -rf "$scratch"' EXIT

python3 -m venv "$scratch/venv"
"$scratch/venv/bin/pip" install --quiet --disable-pip-version-check "glad2==$glad_version"
declare extension_list
extension_list="$(
    IFS=,
    echo "${extensions[*]}"
)"
"$scratch/venv/bin/glad" \
    --quiet \
    --reproducible \
    --api gl:compatibility=2.1 \
    --extensions "$extension_list" \
    --out-path "$scratch/out" \
    c \
    --loader

rm -rf "$dest/include" "$dest/src"
mkdir -p "$dest"
cp -r "$scratch/out/include" "$scratch/out/src" "$dest/"
# The generator's licence (MIT for glad, Apache 2.0 for the Khronos specifications,
# the Khronos notice for khrplatform.h) ships in the wheel's metadata.
cp "$scratch"/venv/lib/python*/site-packages/glad2-"$glad_version".dist-info/LICENSE "$dest/LICENSE"
echo "glad $glad_version regenerated into examples/src/shared/glad"
