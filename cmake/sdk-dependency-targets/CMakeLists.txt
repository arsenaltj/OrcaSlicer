cmake_minimum_required(VERSION 3.13)
project(deps_src)

# Include all dependency subdirectories

# Header-only libraries (INTERFACE)
add_subdirectory("${ORCA_DEPS_SOURCE}/agg" "${CMAKE_CURRENT_BINARY_DIR}/agg")
add_subdirectory("${ORCA_DEPS_SOURCE}/ankerl" "${CMAKE_CURRENT_BINARY_DIR}/ankerl")
add_subdirectory("${ORCA_DEPS_SOURCE}/earcut" "${CMAKE_CURRENT_BINARY_DIR}/earcut")
add_subdirectory("${ORCA_DEPS_SOURCE}/fast_float" "${CMAKE_CURRENT_BINARY_DIR}/fast_float")
add_subdirectory("${ORCA_DEPS_SOURCE}/nanosvg" "${CMAKE_CURRENT_BINARY_DIR}/nanosvg")
add_subdirectory("${ORCA_DEPS_SOURCE}/nlohmann" "${CMAKE_CURRENT_BINARY_DIR}/nlohmann")
add_subdirectory("${ORCA_DEPS_SOURCE}/stb_dxt" "${CMAKE_CURRENT_BINARY_DIR}/stb_dxt")     # Header-only STB DXT compression library

# Static libraries
add_subdirectory("${ORCA_DEPS_SOURCE}/Shiny" "${CMAKE_CURRENT_BINARY_DIR}/Shiny")
add_subdirectory("${ORCA_DEPS_SOURCE}/admesh" "${CMAKE_CURRENT_BINARY_DIR}/admesh")
add_subdirectory("${ORCA_DEPS_SOURCE}/clipper2" "${CMAKE_CURRENT_BINARY_DIR}/clipper2")
add_subdirectory("${ORCA_DEPS_SOURCE}/glu-libtess" "${CMAKE_CURRENT_BINARY_DIR}/glu-libtess")
add_subdirectory("${ORCA_DEPS_SOURCE}/hidapi" "${CMAKE_CURRENT_BINARY_DIR}/hidapi")
add_subdirectory("${ORCA_DEPS_SOURCE}/hints" "${CMAKE_CURRENT_BINARY_DIR}/hints")        # Hints library with utility executable
add_subdirectory("${ORCA_DEPS_SOURCE}/imgui" "${CMAKE_CURRENT_BINARY_DIR}/imgui")
add_subdirectory("${ORCA_DEPS_SOURCE}/imguizmo" "${CMAKE_CURRENT_BINARY_DIR}/imguizmo")
add_subdirectory("${ORCA_DEPS_SOURCE}/libigl" "${CMAKE_CURRENT_BINARY_DIR}/libigl")
add_subdirectory("${ORCA_DEPS_SOURCE}/libnest2d" "${CMAKE_CURRENT_BINARY_DIR}/libnest2d")
add_subdirectory("${ORCA_DEPS_SOURCE}/mcut" "${CMAKE_CURRENT_BINARY_DIR}/mcut")
add_subdirectory("${ORCA_DEPS_SOURCE}/md4c" "${CMAKE_CURRENT_BINARY_DIR}/md4c")
add_subdirectory("${ORCA_DEPS_SOURCE}/mdns" "${CMAKE_CURRENT_BINARY_DIR}/mdns")
add_subdirectory("${ORCA_DEPS_SOURCE}/miniz" "${CMAKE_CURRENT_BINARY_DIR}/miniz")
add_subdirectory("${ORCA_DEPS_SOURCE}/minilzo" "${CMAKE_CURRENT_BINARY_DIR}/minilzo")
add_subdirectory("${ORCA_DEPS_SOURCE}/qhull" "${CMAKE_CURRENT_BINARY_DIR}/qhull")
add_subdirectory("${ORCA_DEPS_SOURCE}/qoi" "${CMAKE_CURRENT_BINARY_DIR}/qoi")
add_subdirectory("${ORCA_DEPS_SOURCE}/semver" "${CMAKE_CURRENT_BINARY_DIR}/semver")      # Semver static library
