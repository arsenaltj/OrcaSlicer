cmake_minimum_required(VERSION 3.24)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
project(orca_mobile_slicing LANGUAGES C CXX)
option(ORCA_SDK_HOST "Build standalone host SDK Core without the desktop GUI" OFF)
option(ORCA_SDK_ACCEPTANCE_BUILD "SDK-only moderate optimization for local compilation acceptance" OFF)
option(ORCA_SDK_PRECOMPILED_HEADERS "Reuse stable SDK Core C++ headers during standalone builds" OFF)
if(NOT IOS AND NOT ORCA_SDK_HOST AND (NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a"))
    message(FATAL_ERROR "This entry is for Android arm64-v8a; use the pinned NDK toolchain and -DANDROID_ABI=arm64-v8a")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(ANDROID)
 set(CMAKE_ANDROID_API 24)
 set(ANDROID_STL c++_static CACHE STRING "" FORCE)
 set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384 -Wl,--exclude-libs,ALL")
 set(ORCA_SDK_PLATFORM_LIBS log)
else()
 set(ORCA_SDK_PLATFORM_LIBS "")
endif()
set(ORCA_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." CACHE PATH "OrcaSlicer source root")
option(ORCA_MOBILE_REAL_TRIANGULATION "Compile existing shared Core CGAL constrained triangulation" OFF)
option(ORCA_MOBILE_TEXTURE_IMPORT "Compile ordinary GLB UV/base-color manufacturing import" OFF)
if(ORCA_MOBILE_TEXTURE_IMPORT AND NOT ORCA_MOBILE_REAL_TRIANGULATION)
 message(FATAL_ERROR "Texture manufacturing import requires the existing real multi-material triangulation")
endif()
set(ORCA_MOBILE_CGAL_INCLUDE "" CACHE PATH "Verified CGAL 6.2.1 include root")
include("${ORCA_SOURCE_ROOT}/cmake/OrcaExternalDependencies.cmake")
include(FetchContent)
# Boost must have an explicit linkage before its targets are created. Other
# dependencies may change BUILD_SHARED_LIBS later during configuration.
if(WIN32)
 set(_orca_boost_default SHARED)
else()
 set(_orca_boost_default STATIC)
endif()
set(ORCA_SDK_BOOST_LINKAGE "${_orca_boost_default}" CACHE STRING "Standalone SDK Boost linkage: STATIC or SHARED")
set_property(CACHE ORCA_SDK_BOOST_LINKAGE PROPERTY STRINGS STATIC SHARED)
if(NOT ORCA_SDK_BOOST_LINKAGE MATCHES "^(STATIC|SHARED)$")
 message(FATAL_ERROR "ORCA_SDK_BOOST_LINKAGE must be STATIC or SHARED")
endif()
if(DEFINED BUILD_SHARED_LIBS)
 set(_orca_restore_shared_defined TRUE)
 set(_orca_restore_shared "${BUILD_SHARED_LIBS}")
endif()
if(ORCA_SDK_BOOST_LINKAGE STREQUAL "SHARED")
 set(BUILD_SHARED_LIBS ON)
else()
 set(BUILD_SHARED_LIBS OFF)
endif()
set(BOOST_ENABLE_CMAKE ON CACHE BOOL "" FORCE)
set(BOOST_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(BOOST_SKIP_INSTALL_RULES ON CACHE BOOL "" FORCE)
set(BOOST_INCLUDE_LIBRARIES "system;filesystem;thread;log;locale;regex;chrono;date_time;iostreams;atomic" CACHE STRING "" FORCE)
set(BOOST_FILESYSTEM_DISABLE_STATX ON CACHE BOOL "Disable statx for Android API 24" FORCE)
set(BOOST_FILESYSTEM_HAS_STATX OFF CACHE BOOL "Disable statx detection for Android API 24" FORCE)
set(BOOST_LOCALE_ENABLE_ICONV OFF CACHE BOOL "Disable iconv on Android API 24" FORCE)
FetchContent_Declare(boost
    URL https://github.com/boostorg/boost/releases/download/boost-1.84.0/boost-1.84.0.tar.gz
    URL_HASH SHA256=4d27e9efed0f6f152dc28db6430b9d3dfb40c0345da7342eaa5a987dde57bd95)
FetchContent_MakeAvailable(boost)
set(_orca_boost_audit "{\"requested\":\"${ORCA_SDK_BOOST_LINKAGE}\",\"targets\":{")
set(_orca_boost_provenance "")
set(_orca_boost_separator "")
foreach(_orca_boost_component filesystem system thread log locale regex chrono date_time iostreams atomic)
 if(NOT TARGET Boost::${_orca_boost_component})
  message(FATAL_ERROR "Pinned Boost::${_orca_boost_component} target is missing")
 endif()
 get_target_property(_orca_boost_type Boost::${_orca_boost_component} TYPE)
 if(_orca_boost_component STREQUAL "system" OR _orca_boost_component STREQUAL "regex")
  set(_orca_expected_boost_type INTERFACE_LIBRARY)
 else()
  set(_orca_expected_boost_type "${ORCA_SDK_BOOST_LINKAGE}_LIBRARY")
 endif()
 if(NOT _orca_boost_type STREQUAL _orca_expected_boost_type)
  message(FATAL_ERROR "Boost::${_orca_boost_component} is ${_orca_boost_type}; requested ${ORCA_SDK_BOOST_LINKAGE}")
 endif()
 get_target_property(_orca_boost_real Boost::${_orca_boost_component} ALIASED_TARGET)
 get_target_property(_orca_boost_source Boost::${_orca_boost_component} SOURCE_DIR)
 if(NOT _orca_boost_real OR NOT EXISTS "${_orca_boost_source}/CMakeLists.txt")
  message(FATAL_ERROR "Pinned Boost::${_orca_boost_component} alias/source is missing")
 endif()
 file(SHA256 "${_orca_boost_source}/CMakeLists.txt" _orca_boost_source_sha)
 string(APPEND _orca_boost_audit "${_orca_boost_separator}\"${_orca_boost_component}\":\"${_orca_boost_type}\"")
 string(APPEND _orca_boost_provenance "${_orca_boost_separator}\"${_orca_boost_component}\":{\"alias\":\"Boost::${_orca_boost_component}\",\"realTarget\":\"${_orca_boost_real}\",\"sourceCmake\":\"${_orca_boost_source}/CMakeLists.txt\",\"sourceCmakeSha256\":\"${_orca_boost_source_sha}\"}")
 set(_orca_boost_separator ",")
endforeach()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/boost-linkage.json" "${_orca_boost_audit}},\"provenance\":{${_orca_boost_provenance}}}\n")
if(_orca_restore_shared_defined)
 set(BUILD_SHARED_LIBS "${_orca_restore_shared}")
else()
 unset(BUILD_SHARED_LIBS)
endif()
FetchContent_GetProperties(boost)
file(GLOB _orca_boost_component_includes LIST_DIRECTORIES true "${boost_SOURCE_DIR}/libs/*/include")
add_library(orca_boost_headers INTERFACE)
target_include_directories(orca_boost_headers INTERFACE "${boost_SOURCE_DIR}" "${boost_SOURCE_DIR}/libs/headers/include" ${_orca_boost_component_includes})
add_library(boost_headeronly ALIAS orca_boost_headers)
set(TBB_TEST OFF CACHE BOOL "" FORCE)
set(TBB_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TBB_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(TBB_ENABLE_IPO OFF CACHE BOOL "" FORCE)
set(TBBMALLOC_BUILD ON CACHE BOOL "" FORCE)
set(JUST_INSTALL_CEREAL ON CACHE BOOL "" FORCE)
set(SKIP_PERFORMANCE_COMPARISON ON CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(cereal
    URL https://mirror.nju.edu.cn/macports/distfiles/cereal/cereal-1.3.0.tar.gz
    URL_HASH SHA256=9E6AAC6FA2835BBC0361718945D0FE468C6B1283A212A271257A1F1A8C418991)
FetchContent_MakeAvailable(cereal)
FetchContent_Declare(tbb
    URL https://github.com/oneapi-src/oneTBB/archive/refs/tags/v2021.5.0.zip
    URL_HASH SHA256=83ea786c964a384dd72534f9854b419716f412f9d43c0be88d41874763e7bb47)
if(ANDROID)
    # Model and Slicing are loaded into one process. Bind both to the exact
    # qualified runtime instead of packaging two different libtbb.so files.
    set(ORCA_MOBILE_ANDROID_TBB_RUNTIME "" CACHE FILEPATH "Explicit approved Android libtbb.so shared with Model")
    if(NOT IS_ABSOLUTE "${ORCA_MOBILE_ANDROID_TBB_RUNTIME}")
        message(FATAL_ERROR "Android Slicing requires absolute ORCA_MOBILE_ANDROID_TBB_RUNTIME")
    endif()
    set(TBB_BUILD OFF CACHE BOOL "Use qualified runtime; only allocator is compiled" FORCE)
endif()
FetchContent_MakeAvailable(tbb)
if(ANDROID)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    execute_process(COMMAND "${Python3_EXECUTABLE}"
        "${ORCA_SOURCE_ROOT}/src/orca_model_sdk/repair_core/verify_approved_tbb.py"
        --library "${ORCA_MOBILE_ANDROID_TBB_RUNTIME}" --include "${tbb_SOURCE_DIR}/include"
        --manifest "${ORCA_SOURCE_ROOT}/src/orca_model_sdk/repair_core/approved_tbb.json"
        --output "${CMAKE_CURRENT_BINARY_DIR}/approved-tbb-binding.json"
        COMMAND_ERROR_IS_FATAL ANY)
    add_library(orca_slicing_approved_tbb SHARED IMPORTED GLOBAL)
    set_target_properties(orca_slicing_approved_tbb PROPERTIES
        IMPORTED_LOCATION "${ORCA_MOBILE_ANDROID_TBB_RUNTIME}" IMPORTED_SONAME "libtbb.so"
        INTERFACE_INCLUDE_DIRECTORIES "${tbb_SOURCE_DIR}/include")
    add_library(TBB::tbb ALIAS orca_slicing_approved_tbb)
endif()
if(TARGET tbbmalloc AND ANDROID)
    set_target_properties(tbbmalloc PROPERTIES LINK_FLAGS "" LINK_DEPENDS "")
endif()
FetchContent_Declare(eigen
    URL https://gitlab.com/libeigen/eigen/-/archive/5.0.1/eigen-5.0.1.zip
    URL_HASH SHA256=0dbb1f9e3aaad66f352c03227d8c983f6f0b49e0b07e71a7300f4abcc01aee12)
FetchContent_MakeAvailable(eigen)
set(NLOPT_PYTHON OFF CACHE BOOL "" FORCE)
set(NLOPT_OCTAVE OFF CACHE BOOL "" FORCE)
set(NLOPT_MATLAB OFF CACHE BOOL "" FORCE)
set(NLOPT_GUILE OFF CACHE BOOL "" FORCE)
set(NLOPT_SWIG OFF CACHE BOOL "" FORCE)
set(NLOPT_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(nlopt
    URL https://github.com/stevengj/nlopt/archive/v2.5.0.tar.gz
    URL_HASH SHA256=c6dd7a5701fff8ad5ebb45a3dc8e757e61d52658de3918e38bab233e7fd3b4ae)
FetchContent_MakeAvailable(nlopt)
if(TARGET nlopt AND NOT TARGET NLopt::nlopt)
    add_library(NLopt::nlopt ALIAS nlopt)
endif()
set(LIBNOISE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(libnoise
    URL https://github.com/SoftFever/Orca-deps-libnoise/archive/refs/tags/1.0.zip
    URL_HASH SHA256=96ffd6cc47898dd8147aab53d7d1b1911b507d9dbaecd5613ca2649468afd8b6)
FetchContent_MakeAvailable(libnoise)
set(PNG_SHARED OFF CACHE BOOL "" FORCE)
set(PNG_STATIC ON CACHE BOOL "" FORCE)
set(PNG_TESTS OFF CACHE BOOL "" FORCE)
if(IOS)
 set(PNG_FRAMEWORK OFF CACHE BOOL "Build a static iOS codec" FORCE)
endif()
set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(zlib URL https://github.com/madler/zlib/archive/refs/tags/v1.2.13.zip
 URL_HASH SHA256=c2856951bbf30e30861ace3765595d86ba13f2cf01279d901f6c62258c57f4ff)
FetchContent_MakeAvailable(zlib)
if(IOS)
 # zlib 1.2.13 mistakes modern TargetConditionals for classic MacOS and
 # replaces fdopen with NULL. iOS has real POSIX fdopen; keep it unchanged.
 target_compile_definitions(zlibstatic PRIVATE fdopen=fdopen)
endif()
if(NOT TARGET ZLIB::ZLIB)
 add_library(ZLIB::ZLIB INTERFACE IMPORTED GLOBAL)
 set_target_properties(ZLIB::ZLIB PROPERTIES INTERFACE_LINK_LIBRARIES "$<BUILD_INTERFACE:zlibstatic>")
 set_target_properties(ZLIB::ZLIB PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${zlib_SOURCE_DIR};${zlib_BINARY_DIR}")
endif()
set(ZLIB_LIBRARY zlibstatic CACHE STRING "" FORCE)
set(ZLIB_INCLUDE_DIR "${zlib_SOURCE_DIR};${zlib_BINARY_DIR}" CACHE STRING "" FORCE)
FetchContent_Declare(png URL https://github.com/glennrp/libpng/archive/refs/tags/v1.6.59.zip
 URL_HASH SHA256=6fd97a1e5e2ac55cec0a538a9800a351eb3844086736291844ebd12db72ba433)
FetchContent_MakeAvailable(png)
if(ORCA_MOBILE_TEXTURE_IMPORT)
 if(DEFINED BUILD_SHARED_LIBS)
  set(_orca_texture_restore_shared_defined TRUE)
  set(_orca_texture_restore_shared "${BUILD_SHARED_LIBS}")
 else()
  set(_orca_texture_restore_shared_defined FALSE)
 endif()
 # Same immutable source pins as desktop deps. Only codec/processing Core is
 # enabled: no GUI, camera, networking, video or platform UI dependencies.
 set(ENABLE_SHARED OFF CACHE BOOL "" FORCE)
 set(ENABLE_STATIC ON CACHE BOOL "" FORCE)
 set(WITH_SIMD OFF CACHE BOOL "" FORCE)
 FetchContent_Declare(jpeg URL https://github.com/libjpeg-turbo/libjpeg-turbo/archive/refs/tags/3.2.0.zip
  URL_HASH SHA256=1b4c2cb6cba1ca5e53b9e85eeeab02154cab4b70894c96e97a9c747a26d19d63)
 # Upstream libjpeg-turbo deliberately rejects add_subdirectory(), which is
 # what FetchContent_MakeAvailable() would use. Keep the pinned source but
 # build it with the same Android toolchain in its own CMake project.
 FetchContent_GetProperties(jpeg)
 if(NOT jpeg_POPULATED)
  FetchContent_Populate(jpeg)
 endif()
 set(_orca_jpeg_source_include "${jpeg_SOURCE_DIR}/src")
 if(NOT EXISTS "${_orca_jpeg_source_include}/jpeglib.h")
  message(FATAL_ERROR "Pinned libjpeg-turbo source is missing jpeglib.h")
 endif()
 include(ExternalProject)
 file(MAKE_DIRECTORY "${jpeg_BINARY_DIR}")
 if(MSVC)
  set(_orca_jpeg_archive "${jpeg_BINARY_DIR}/jpeg-static.lib")
 else()
  set(_orca_jpeg_archive "${jpeg_BINARY_DIR}/${CMAKE_STATIC_LIBRARY_PREFIX}jpeg${CMAKE_STATIC_LIBRARY_SUFFIX}")
 endif()
 set(_orca_jpeg_platform_args "")
 if(IOS)
  list(APPEND _orca_jpeg_platform_args
   "-DCMAKE_SYSTEM_NAME=iOS"
   "-DCMAKE_SYSTEM_PROCESSOR=arm64"
   "-DCMAKE_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}"
   "-DCMAKE_OSX_ARCHITECTURES=${CMAKE_OSX_ARCHITECTURES}"
   "-DCMAKE_OSX_DEPLOYMENT_TARGET=${CMAKE_OSX_DEPLOYMENT_TARGET}")
 endif()
 ExternalProject_Add(orca_mobile_jpeg_external
  SOURCE_DIR "${jpeg_SOURCE_DIR}"
  BINARY_DIR "${jpeg_BINARY_DIR}"
  DOWNLOAD_COMMAND ""
  UPDATE_COMMAND ""
  PATCH_COMMAND ""
  CMAKE_GENERATOR "${CMAKE_GENERATOR}"
  CMAKE_ARGS
   "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
   "-DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}"
   ${_orca_jpeg_platform_args}
   "-DANDROID_ABI=${ANDROID_ABI}"
   "-DANDROID_PLATFORM=${ANDROID_PLATFORM}"
   "-DANDROID_STL=${ANDROID_STL}"
   "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
   "-DCMAKE_POSITION_INDEPENDENT_CODE=ON"
   "-DENABLE_SHARED=OFF"
   "-DENABLE_STATIC=ON"
   "-DWITH_SIMD=OFF"
   "-DWITH_TURBOJPEG=OFF"
   "-DWITH_TOOLS=OFF"
   "-DWITH_TESTS=OFF"
  BUILD_COMMAND "${CMAKE_COMMAND}" --build <BINARY_DIR> --target jpeg-static --parallel 1
  INSTALL_COMMAND ""
  BUILD_BYPRODUCTS "${_orca_jpeg_archive}")
 add_library(jpeg-static STATIC IMPORTED GLOBAL)
 set_target_properties(jpeg-static PROPERTIES IMPORTED_LOCATION "${_orca_jpeg_archive}"
  INTERFACE_INCLUDE_DIRECTORIES "${_orca_jpeg_source_include};${jpeg_BINARY_DIR}")
 add_dependencies(jpeg-static orca_mobile_jpeg_external)
 set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
 set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
 set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
 set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
 set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
 set(ASSIMP_BUILD_ZLIB OFF CACHE BOOL "" FORCE)
 set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
 set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
 set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
 set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
 FetchContent_Declare(assimp URL https://github.com/assimp/assimp/archive/refs/tags/v5.4.3.tar.gz
  URL_HASH SHA256=66dfbaee288f2bc43172440a55d0235dfc7bf885dda6435c038e8000e79582cb)
 FetchContent_MakeAvailable(assimp)
 set(BUILD_LIST core,imgcodecs,imgproc CACHE STRING "" FORCE)
 set(JPEG_LIBRARY "${_orca_jpeg_archive}" CACHE FILEPATH "" FORCE)
 set(JPEG_INCLUDE_DIR "${_orca_jpeg_source_include}" CACHE PATH "" FORCE)
 set(PNG_LIBRARY png_static CACHE STRING "" FORCE)
 set(PNG_PNG_INCLUDE_DIR "${png_SOURCE_DIR};${png_BINARY_DIR}" CACHE STRING "" FORCE)
 foreach(_option BUILD_TESTS BUILD_PERF_TESTS BUILD_EXAMPLES BUILD_JAVA BUILD_opencv_apps BUILD_opencv_python2 BUILD_opencv_python3
   BUILD_ANDROID_PROJECTS BUILD_ANDROID_EXAMPLES INSTALL_ANDROID_EXAMPLES
   BUILD_opencv_java BUILD_opencv_highgui BUILD_PNG BUILD_JPEG BUILD_ZLIB BUILD_WEBP BUILD_TIFF BUILD_OPENEXR
   WITH_IPP WITH_ITT WITH_FFMPEG WITH_GSTREAMER WITH_GTK WITH_GTK_2_X WITH_QT WITH_OPENGL WITH_OPENCL
   WITH_OPENEXR WITH_OPENJPEG WITH_WEBP WITH_TIFF WITH_AVIF WITH_IMGCODEC_GIF WITH_KLEIDICV WITH_CAROTENE
   WITH_CUDA WITH_EIGEN WITH_LAPACK WITH_PROTOBUF WITH_ADE WITH_VTK WITH_WIN32UI WITH_MSMF WITH_DSHOW
   WITH_ANDROID_MEDIANDK WITH_ANDROID_CAMERA WITH_JASPER WITH_QUIRC ENABLE_PRECOMPILED_HEADERS OPENCV_DOWNLOAD_FFMPEG)
  set(${_option} OFF CACHE BOOL "" FORCE)
 endforeach()
 set(WITH_JPEG ON CACHE BOOL "" FORCE)
 set(WITH_PNG ON CACHE BOOL "" FORCE)
 # OpenCV exports its static targets even when this SDK does not install them.
 # Give that export graph the actual archives from the pinned parent targets;
 # linking target names here makes OpenCV's export depend on foreign sets.
 if(ANDROID OR IOS)
  function(_orca_mobile_pinned_archive target expected_name fallback_dir output)
   get_target_property(_name ${target} OUTPUT_NAME)
   if(NOT "${_name}" STREQUAL "${expected_name}")
    message(FATAL_ERROR "Pinned ${target} archive name changed: ${_name}")
   endif()
   get_target_property(_dir ${target} ARCHIVE_OUTPUT_DIRECTORY)
   if(NOT _dir)
    if(CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
     set(_dir "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}")
    else()
     set(_dir "${fallback_dir}")
    endif()
   endif()
   string(TOUPPER "${CMAKE_BUILD_TYPE}" _config)
   get_target_property(_postfix ${target} "${_config}_POSTFIX")
   if(NOT _postfix)
    set(_postfix "")
   endif()
   set(${output} "${_dir}/${CMAKE_STATIC_LIBRARY_PREFIX}${_name}${_postfix}${CMAKE_STATIC_LIBRARY_SUFFIX}" PARENT_SCOPE)
  endfunction()
  _orca_mobile_pinned_archive(zlibstatic z "${zlib_BINARY_DIR}" _orca_opencv_zlib_archive)
  _orca_mobile_pinned_archive(png_static png16 "${png_BINARY_DIR}" _orca_opencv_png_archive)
  set(ZLIB_LIBRARY "${_orca_opencv_zlib_archive}" CACHE FILEPATH "" FORCE)
  set(ZLIB_LIBRARIES "${_orca_opencv_zlib_archive}")
  set(PNG_LIBRARY "${_orca_opencv_png_archive}" CACHE FILEPATH "" FORCE)
  set(PNG_LIBRARIES "${_orca_opencv_png_archive};${_orca_opencv_zlib_archive}")
  message(STATUS "Pinned OpenCV static codecs: zlib=${ZLIB_LIBRARY}; png=${PNG_LIBRARY}")
 endif()
 FetchContent_Declare(opencv URL https://github.com/opencv/opencv/archive/refs/tags/4.14.0.tar.gz
  URL_HASH SHA256=ee8fb9b30eb60850431b4656447080e3737b56e45719c92b67f245950609f86e)
 FetchContent_MakeAvailable(opencv)
 if(NOT TARGET opencv_imgcodecs)
  message(FATAL_ERROR "Pinned OpenCV imgcodecs target is unavailable")
 endif()
 add_dependencies(opencv_imgcodecs orca_mobile_jpeg_external)
 if(ANDROID OR IOS)
  add_dependencies(opencv_core zlibstatic)
  add_dependencies(opencv_imgcodecs png_static zlibstatic)
 endif()
 target_include_directories(opencv_imgcodecs PRIVATE "${jpeg_BINARY_DIR}")
 if(_orca_texture_restore_shared_defined)
  set(BUILD_SHARED_LIBS "${_orca_texture_restore_shared}" CACHE BOOL "" FORCE)
 else()
  unset(BUILD_SHARED_LIBS CACHE)
  unset(BUILD_SHARED_LIBS)
 endif()
endif()
# Expose the desktop libnoise/ include layout in this build directory.
# Stage only public headers; dependency sources and shared core stay unchanged.
FetchContent_GetProperties(libnoise)
if(NOT EXISTS "${libnoise_SOURCE_DIR}/src/module/modulebase.h")
    message(FATAL_ERROR "Pinned libnoise source headers are missing")
endif()
file(COPY "${libnoise_SOURCE_DIR}/src/"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/generated/libnoise"
     FILES_MATCHING PATTERN "*.h")
if(NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/generated/libnoise/module/modulebase.h")
    message(FATAL_ERROR "Could not stage the libnoise public header layout")
endif()
if(TARGET noise AND NOT TARGET noise::noise)
    add_library(noise::noise ALIAS noise)
endif()

set(EXPAT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${ORCA_DEPS_SOURCE}/nlohmann" "deps/nlohmann")
# Reuse the desktop pure SmartSlicing core; this subdirectory has no GUI/JNI sources.
set(SLIC3R_ENC_CHECK OFF CACHE BOOL "" FORCE)
add_subdirectory("${ORCA_SOURCE_ROOT}/src/slic3r/AI" "orca_ai")
add_subdirectory("${ORCA_DEPS_SOURCE}/fast_float" "deps/fast_float")
add_subdirectory("${ORCA_DEPS_SOURCE}/admesh" "deps/admesh")
target_include_directories(admesh SYSTEM PUBLIC "${ORCA_SOURCE_ROOT}/src")
target_link_libraries(admesh PUBLIC orca_boost_headers Boost::log)
# Upstream v2.5 uses Clipper2; the removed legacy clipper target is not rebuilt.
add_subdirectory("${ORCA_DEPS_SOURCE}/clipper2" "deps/clipper2")
set(ORCA_MOBILE_EXPAT_SOURCE "${ORCA_DEPS_SOURCE}/expat" CACHE PATH "Pinned Expat source directory with CMake interface")
if(NOT EXISTS "${ORCA_MOBILE_EXPAT_SOURCE}/CMakeLists.txt")
 message(FATAL_ERROR "Supply explicit pinned ORCA_MOBILE_EXPAT_SOURCE; this checkout no longer vendors Expat")
endif()
if(ANDROID OR IOS)
 # Match the desktop parser pin and entity-amplification guard configuration.
 set(_orca_expat_header "${ORCA_MOBILE_EXPAT_SOURCE}/lib/expat.h")
 if(NOT EXISTS "${_orca_expat_header}")
  message(FATAL_ERROR "Android Slicing requires the verified Expat 2.10.0 release source (see deps/Expat/EXPAT.cmake)")
 endif()
 file(READ "${_orca_expat_header}" _orca_expat_header_content)
 if(NOT _orca_expat_header_content MATCHES "#[ \t]*define XML_MAJOR_VERSION 2[\r\n]"
    OR NOT _orca_expat_header_content MATCHES "#[ \t]*define XML_MINOR_VERSION 10[\r\n]"
    OR NOT _orca_expat_header_content MATCHES "#[ \t]*define XML_MICRO_VERSION 0[\r\n]")
  message(FATAL_ERROR "Android Slicing requires the verified Expat 2.10.0 release source (see deps/Expat/EXPAT.cmake)")
 endif()
 set(EXPAT_DTD ON CACHE BOOL "Enable Expat DTD support for Android Slicing" FORCE)
 set(EXPAT_GE ON CACHE BOOL "Enable Expat general entities for Android Slicing" FORCE)
 foreach(_orca_expat_option IN ITEMS EXPAT_SHARED_LIBS EXPAT_BUILD_TOOLS EXPAT_BUILD_EXAMPLES
         EXPAT_BUILD_TESTS EXPAT_BUILD_DOCS EXPAT_BUILD_FUZZERS EXPAT_BUILD_PKGCONFIG)
  set(${_orca_expat_option} OFF CACHE BOOL "Build only the static Android Slicing parser" FORCE)
 endforeach()
endif()
add_subdirectory("${ORCA_MOBILE_EXPAT_SOURCE}" "deps/expat")
if(ANDROID)
 get_target_property(_orca_expat_type expat TYPE)
 if(NOT _orca_expat_type STREQUAL "STATIC_LIBRARY")
  message(FATAL_ERROR "Android Slicing requires Expat's static expat target")
 endif()
endif()
add_subdirectory("${ORCA_DEPS_SOURCE}/glu-libtess" "deps/glu-libtess")
add_subdirectory("${ORCA_DEPS_SOURCE}/libigl" "deps/libigl")
add_subdirectory("${ORCA_DEPS_SOURCE}/mcut" "deps/mcut")
add_subdirectory("${ORCA_DEPS_SOURCE}/miniz" "deps/miniz")
add_subdirectory("${ORCA_DEPS_SOURCE}/qhull" "deps/qhull")
add_subdirectory("${ORCA_DEPS_SOURCE}/qoi" "deps/qoi")
add_subdirectory("${ORCA_DEPS_SOURCE}/semver" "deps/semver")
if(MSVC)
 # Clipper2's upstream headers do not annotate Windows DLL exports. Its
 # standalone shared target must generate a real import library for consumers.
 set_target_properties(Clipper2 PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
 foreach(_sdk_dependency IN ITEMS admesh Clipper2)
  target_compile_definitions(${_sdk_dependency} PRIVATE _USE_MATH_DEFINES BOOST_ALL_NO_LIB __TBB_NO_IMPLICIT_LINKAGE=1 __TBBMALLOC_NO_IMPLICIT_LINKAGE=1)
  target_compile_options(${_sdk_dependency} PRIVATE /utf-8 /bigobj)
 endforeach()
endif()

add_library(libnest2d INTERFACE)
target_include_directories(libnest2d INTERFACE "${ORCA_DEPS_SOURCE}/libnest2d/include")
target_link_libraries(libnest2d INTERFACE NLopt::nlopt orca_boost_headers TBB::tbb)

set(ORCA_SLIC3R_CORE_SOURCE_DIR "${ORCA_SOURCE_ROOT}/src/libslic3r")
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_custom_target(orca_slicer_core_manifest_check ALL
        COMMAND ${Python3_EXECUTABLE}
                ${ORCA_SOURCE_ROOT}/scripts/verify_core_source_manifest.py
                --source-root ${ORCA_SOURCE_ROOT}
        WORKING_DIRECTORY ${ORCA_SOURCE_ROOT}
        COMMENT "Checking shared OrcaSlicer::Core source manifest"
        VERBATIM
    )
endif()

include("${ORCA_SLIC3R_CORE_SOURCE_DIR}/core_sources.cmake")
set(ORCA_LIBSLIC3R_CPP ${ORCA_SLIC3R_CORE_SOURCES})
list(FILTER ORCA_LIBSLIC3R_CPP INCLUDE REGEX "\\.(cpp|mm)$")
# Android-only support units are part of the mobile build but are intentionally
# outside the desktop source inventory.
list(APPEND ORCA_LIBSLIC3R_CPP
    "${ORCA_SOURCE_ROOT}/src/libslic3r/ExPolygonCollection.cpp"
    "${ORCA_SOURCE_ROOT}/src/libslic3r/JumpPointSearch.cpp"
    "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/platform/AndroidSha256Digest.cpp")
if(NOT ORCA_MOBILE_REAL_TRIANGULATION)
 list(APPEND ORCA_LIBSLIC3R_CPP "${ORCA_SOURCE_ROOT}/src/libslic3r/MobileTriangulation.cpp")
endif()
set(_mobile_excludes
    "/Sha256Digest.cpp$"
    "/SLA/"
    "/SLAPrint.cpp$" "/SLAPrintSteps.cpp$"
    "/Format/AssimpImport.cpp$" "/Format/DRC.cpp$" "/Format/OBJ.cpp$"
    "/Format/SL1.cpp$" "/Format/STEP.cpp$" "/Format/svg.cpp$"
    "/ObjColorUtils.cpp$"
    "/TexturePainting.cpp$" "/TextureToColor/"
    "/PNGReadWrite.cpp$" "/MeshBoolean.cpp$" "/CutSurface.cpp$" "/IntersectionPoints.cpp$"
    "/Triangulation.cpp$" "/TryCatchSignal"
    "/OpenVDBUtils.cpp$" "/Geometry/VoronoiUtilsCgal.cpp$"
    "/Shape/TextShape.cpp$" "/Emboss.cpp"
    "/GCodeSender.cpp$" "/ProjectTask.cpp"
)
foreach(_pattern IN LISTS _mobile_excludes)
    list(FILTER ORCA_LIBSLIC3R_CPP EXCLUDE REGEX "${_pattern}")
endforeach()
if(ORCA_MOBILE_TEXTURE_IMPORT)
 list(APPEND ORCA_LIBSLIC3R_CPP
  "${ORCA_SOURCE_ROOT}/src/libslic3r/Format/AssimpImport.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/TexturePainting.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/TextureToColor/TextureToColor.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/TextureToColor/ColorUtils.cpp")
endif()
if(ORCA_MOBILE_REAL_TRIANGULATION)
 find_package(Python3 COMPONENTS Interpreter REQUIRED)
 set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ORCA_SOURCE_ROOT}/src/libslic3r/MeshBoolean.cpp")
 set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/extract_parameterization.py")
 execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/extract_parameterization.py"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/MeshBoolean.cpp" "${CMAKE_CURRENT_BINARY_DIR}/generated/MeshParameterization.cpp"
  COMMAND_ERROR_IS_FATAL ANY)
 execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/extract_enhanced_repair.py"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/MeshRepair.cpp" "${CMAKE_CURRENT_BINARY_DIR}/generated/MobileEnhancedRepair.cpp"
  COMMAND_ERROR_IS_FATAL ANY)
 set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ORCA_SOURCE_ROOT}/src/libslic3r/MeshRepair.cpp" "${CMAKE_CURRENT_LIST_DIR}/extract_enhanced_repair.py")
 if(NOT EXISTS "${ORCA_MOBILE_CGAL_INCLUDE}/CGAL/version.h")
  message(FATAL_ERROR "Executable triangulation requires verified CGAL 6.2.1 public headers")
 endif()
 list(APPEND ORCA_LIBSLIC3R_CPP
  "${ORCA_SOURCE_ROOT}/src/libslic3r/Emboss.cpp"
  "${CMAKE_CURRENT_BINARY_DIR}/generated/MeshParameterization.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/PNGReadWrite.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/SLA/IndexedMesh.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/Triangulation.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/IntersectionPoints.cpp"
  "${CMAKE_CURRENT_BINARY_DIR}/generated/MobileEnhancedRepair.cpp")
 # CGAL's existing Boost multiprecision backend avoids importing host GMP DLLs
 # into the Android artifact. Core algorithms and their public API stay unchanged.
 set_source_files_properties(
  "${ORCA_SOURCE_ROOT}/src/libslic3r/Triangulation.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/IntersectionPoints.cpp"
  "${CMAKE_CURRENT_BINARY_DIR}/generated/MobileEnhancedRepair.cpp"
  "${CMAKE_CURRENT_BINARY_DIR}/generated/MeshParameterization.cpp"
  PROPERTIES COMPILE_DEFINITIONS "CGAL_DISABLE_GMP=1;CGAL_NO_CORE=1"
  SKIP_PRECOMPILE_HEADERS ON
  INCLUDE_DIRECTORIES "${ORCA_MOBILE_CGAL_INCLUDE}")
endif()
set_source_files_properties("${ORCA_SOURCE_ROOT}/src/libslic3r/PNGReadWrite.cpp"
 PROPERTIES INCLUDE_DIRECTORIES "${png_SOURCE_DIR};${png_BINARY_DIR};${zlib_SOURCE_DIR};${zlib_BINARY_DIR}")
file(READ "${ORCA_SOURCE_ROOT}/resources/info/nozzle_info.json" ORCA_MOBILE_NOZZLE_INFO)
file(READ "${ORCA_SOURCE_ROOT}/resources/info/nozzle_incompatibles.json" ORCA_MOBILE_NOZZLE_INCOMPATIBLES)
configure_file("${CMAKE_CURRENT_LIST_DIR}/nozzle_resources.hpp.in" "${CMAKE_CURRENT_BINARY_DIR}/generated/orca_mobile_nozzle_resources.hpp" @ONLY)
add_library(orca_slicer_core STATIC ${ORCA_LIBSLIC3R_CPP})
if(MSVC)
 add_library(orca_sdk_nowide STATIC
  "${boost_SOURCE_DIR}/libs/nowide/src/console_buffer.cpp"
  "${boost_SOURCE_DIR}/libs/nowide/src/cstdio.cpp"
  "${boost_SOURCE_DIR}/libs/nowide/src/cstdlib.cpp"
  "${boost_SOURCE_DIR}/libs/nowide/src/filebuf.cpp"
  "${boost_SOURCE_DIR}/libs/nowide/src/iostream.cpp"
  "${boost_SOURCE_DIR}/libs/nowide/src/stat.cpp")
 target_link_libraries(orca_sdk_nowide PRIVATE orca_boost_headers)
 target_compile_definitions(orca_sdk_nowide PRIVATE BOOST_ALL_NO_LIB BOOST_NOWIDE_STATIC_LINK)
 set_source_files_properties("${ORCA_SOURCE_ROOT}/src/libslic3r/Emboss.cpp"
  PROPERTIES COMPILE_DEFINITIONS "UNICODE;_UNICODE" SKIP_PRECOMPILE_HEADERS ON)
 target_sources(orca_slicer_core PRIVATE "${ORCA_SOURCE_ROOT}/src/libslic3r/TryCatchSignalSEH.cpp")
 target_link_libraries(orca_slicer_core PRIVATE orca_sdk_nowide Gdi32.lib User32.lib)
endif()
target_sources(orca_slicer_core PRIVATE "${CMAKE_CURRENT_LIST_DIR}/nanosvg_impl.cpp")
target_link_libraries(orca_slicer_core PRIVATE "$<LINK_ONLY:png_static>" "$<LINK_ONLY:zlibstatic>")
if(ORCA_MOBILE_TEXTURE_IMPORT)
 if(NOT EXISTS "${OPENCV_CONFIG_FILE_INCLUDE_DIR}/opencv2/opencv_modules.hpp"
    OR NOT EXISTS "${OPENCV_CONFIG_FILE_INCLUDE_DIR}/opencv2/cvconfig.h")
  message(FATAL_ERROR "Pinned OpenCV generated headers are unavailable")
 endif()
 if(NOT EXISTS "${ORCA_MOBILE_CGAL_INCLUDE}/CGAL/Exact_predicates_inexact_constructions_kernel.h")
  message(FATAL_ERROR "Texture import requires verified CGAL 6.2.1 public headers")
 endif()
 target_link_libraries(orca_slicer_core PRIVATE assimp jpeg-static opencv_core opencv_imgproc opencv_imgcodecs)
 add_dependencies(orca_slicer_core orca_mobile_jpeg_external)
 target_include_directories(orca_slicer_core PRIVATE "${_orca_jpeg_source_include}" "${jpeg_BINARY_DIR}"
  "${opencv_SOURCE_DIR}/include" "${opencv_BINARY_DIR}" "${OPENCV_CONFIG_FILE_INCLUDE_DIR}"
  "${opencv_SOURCE_DIR}/modules/core/include" "${opencv_SOURCE_DIR}/modules/imgproc/include"
  "${opencv_SOURCE_DIR}/modules/imgcodecs/include" "${ORCA_MOBILE_CGAL_INCLUDE}" ${OpenCV_INCLUDE_DIRS})
 set_source_files_properties(
  "${ORCA_SOURCE_ROOT}/src/libslic3r/TextureToColor/TextureToColor.cpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/TextureToColor/ColorUtils.cpp"
  PROPERTIES COMPILE_DEFINITIONS "CGAL_DISABLE_GMP=1;CGAL_NO_CORE=1"
  SKIP_PRECOMPILE_HEADERS ON)
 target_compile_definitions(orca_slicer_core PUBLIC ORCA_MOBILE_TEXTURE_IMPORT=1)
endif()
# The mobile implementation is a platform-specific build of the same public
# core target consumed by the desktop configure.
add_library(OrcaSlicer::Core ALIAS orca_slicer_core)
target_compile_definitions(orca_slicer_core PUBLIC
    ORCA_MOBILE_ANDROID=1
    USE_TBB=1
    TBB_USE_CAPTURED_EXCEPTION=0
    BOOST_ALL_NO_LIB=1
    BOOST_ERROR_CODE_HEADER_ONLY=1
    BOOST_SYSTEM_NO_DEPRECATED=1
    ORCA_CHECK_GCODE_PLACEHOLDERS=0)
if(NOT MSVC)
 target_compile_options(orca_slicer_core PRIVATE -fvisibility=hidden)
else()
 target_compile_definitions(orca_slicer_core PUBLIC _USE_MATH_DEFINES PRIVATE __TBB_NO_IMPLICIT_LINKAGE=1 __TBBMALLOC_NO_IMPLICIT_LINKAGE=1)
 target_compile_options(orca_slicer_core PRIVATE /utf-8 /bigobj)
 # The desktop root enables the conforming lambda frontend. Preserve that
 # behavior for the implementation units that require constexpr local lookup,
 # without invalidating unrelated SDK Core objects or changing upstream source.
 foreach(_sdk_lambda_source IN ITEMS Fill/FillRectilinear.cpp GCode/GCodeProcessor.cpp
  GCode/SeamPlacer.cpp Model.cpp TextureDisplacement.cpp)
  set_source_files_properties("${ORCA_SOURCE_ROOT}/src/libslic3r/${_sdk_lambda_source}"
   PROPERTIES COMPILE_OPTIONS "/Zc:lambda" SKIP_PRECOMPILE_HEADERS ON)
 endforeach()
 target_link_libraries(orca_slicer_core PRIVATE Psapi.lib bcrypt.lib Crypt32.lib)
endif()
if(ORCA_SDK_ACCEPTANCE_BUILD)
 if(MSVC)
  target_compile_options(orca_slicer_core PRIVATE /O1)
 else()
  target_compile_options(orca_slicer_core PRIVATE -O1)
 endif()
endif()
if(ORCA_SDK_PRECOMPILED_HEADERS)
 # These implementation units configure Boost/Eigen/CGAL before their first
 # domain include. Do not move that configuration across a forced PCH boundary.
 foreach(_local_macro_source IN ITEMS Arrange.cpp Geometry.cpp MinAreaBoundingBox.cpp
  OpenVDBUtils.cpp Orient.cpp Preset.cpp Sha256Digest.cpp Fill/FillAdaptive.cpp
  SLA/SupportTreeBuilder.cpp)
  set_source_files_properties("${ORCA_SOURCE_ROOT}/src/libslic3r/${_local_macro_source}"
   PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
 endforeach()
 target_precompile_headers(orca_slicer_core PRIVATE
  <algorithm> <array> <cmath> <memory> <string> <vector>
  <Eigen/Core> <Eigen/Geometry> <boost/filesystem/path.hpp>
  "${ORCA_SOURCE_ROOT}/src/libslic3r/Point.hpp"
  "${ORCA_SOURCE_ROOT}/src/libslic3r/TriangleMesh.hpp")
endif()
if(ORCA_MOBILE_REAL_TRIANGULATION)
 target_compile_definitions(orca_slicer_core PUBLIC ORCA_MOBILE_REAL_TRIANGULATION=1)
endif()
target_include_directories(orca_slicer_core
    PRIVATE "${ORCA_SOURCE_ROOT}/src/libslic3r"
    PUBLIC "${ORCA_SOURCE_ROOT}/src" "${CMAKE_CURRENT_BINARY_DIR}/generated"
           "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/platform")
set(ORCA_CHECK_GCODE_PLACEHOLDERS 0 CACHE STRING "" FORCE)
configure_file("${ORCA_SOURCE_ROOT}/src/libslic3r/libslic3r_version.h.in" "${CMAKE_CURRENT_BINARY_DIR}/generated/libslic3r_version.h" @ONLY)

target_link_libraries(orca_slicer_core PUBLIC
    Eigen3::Eigen admesh libigl libnest2d miniz qoi semver::semver expat Clipper2 glu-libtess mcut qhull
    TBB::tbb TBB::tbbmalloc
    orca_boost_headers cereal
    Boost::filesystem Boost::system Boost::thread Boost::log
    Boost::locale Boost::regex Boost::chrono Boost::date_time Boost::iostreams Boost::atomic
    noise::noise
    ${CMAKE_DL_LIBS} ${ORCA_SDK_PLATFORM_LIBS})

if(EXISTS "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/c_api.cpp" AND EXISTS "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/engine.cpp")
    add_library(orca_mobile_slicing_sdk SHARED
        "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/c_api.cpp"
        "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/engine.cpp"
        "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/project_support.cpp"
        "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/geometry_tools_support.cpp"
        "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/recommendation_support.cpp"
        "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/smart_slice_bridge.cpp"
)
    execute_process(COMMAND git -C "${ORCA_SOURCE_ROOT}" rev-parse HEAD
        OUTPUT_VARIABLE ORCA_MOBILE_SLICING_SOURCE_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE _orca_identity_status)
    if(NOT _orca_identity_status EQUAL 0 OR NOT ORCA_MOBILE_SLICING_SOURCE_COMMIT MATCHES "^[0-9a-f]+$")
        message(FATAL_ERROR "Native slicing requires a verified source commit")
    endif()
    target_compile_definitions(orca_mobile_slicing_sdk PRIVATE ORCA_MOBILE_ANDROID=1 ORCA_SLICING_BUILD
        ORCA_MOBILE_SLICING_SOURCE_COMMIT="${ORCA_MOBILE_SLICING_SOURCE_COMMIT}")
    target_compile_definitions(orcaslicer_ai_smart_slicing PRIVATE ORCA_SMART_SLICING_SOURCE_COMMIT="${ORCA_MOBILE_SLICING_SOURCE_COMMIT}")
    target_include_directories(orca_mobile_slicing_sdk PRIVATE "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/include" "${ORCA_SOURCE_ROOT}/src")
    target_link_libraries(orca_mobile_slicing_sdk PRIVATE OrcaSlicer::Core OrcaSlicer::SmartSlicingCore ${ORCA_SDK_PLATFORM_LIBS})
    set_target_properties(orca_mobile_slicing_sdk PROPERTIES OUTPUT_NAME orca_mobile_slicing_sdk_c CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
    if(ANDROID)
     target_link_options(orca_mobile_slicing_sdk PRIVATE "-Wl,--no-undefined" "-Wl,--version-script=${CMAKE_CURRENT_LIST_DIR}/exports/slicing.map")
     set_property(TARGET orca_mobile_slicing_sdk APPEND PROPERTY LINK_DEPENDS "${ORCA_MOBILE_ANDROID_TBB_RUNTIME}")
     add_custom_command(TARGET orca_mobile_slicing_sdk POST_BUILD
         COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ORCA_MOBILE_ANDROID_TBB_RUNTIME}" "$<TARGET_FILE_DIR:orca_mobile_slicing_sdk>/libtbb.so"
         COMMENT "Copying exact qualified shared TBB runtime without transformation")
    endif()
    if(MSVC)
     target_compile_definitions(orca_mobile_slicing_sdk PRIVATE _USE_MATH_DEFINES __TBB_NO_IMPLICIT_LINKAGE=1 __TBBMALLOC_NO_IMPLICIT_LINKAGE=1)
     target_compile_options(orca_mobile_slicing_sdk PRIVATE /utf-8 /bigobj /Zc:lambda)
     target_link_options(orca_mobile_slicing_sdk PRIVATE /OPT:REF)
    elseif(APPLE)
     target_link_options(orca_mobile_slicing_sdk PRIVATE -Wl,-dead_strip)
    else()
     target_link_options(orca_mobile_slicing_sdk PRIVATE -Wl,--gc-sections)
    endif()
    add_executable(orca_mobile_slicing_json_gate "${CMAKE_CURRENT_LIST_DIR}/slicing_json_gate.cpp")
    target_include_directories(orca_mobile_slicing_json_gate PRIVATE "${ORCA_SOURCE_ROOT}/src/orca_mobile_slicing_sdk/include")
    target_link_libraries(orca_mobile_slicing_json_gate PRIVATE orca_mobile_slicing_sdk)
    if(ORCA_SDK_HOST)
        if(Python3_Interpreter_FOUND)
            enable_testing()
            add_test(NAME public_three_mf_component_world
                COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_LIST_DIR}/tests/three_mf_component_world_test.py
                    $<TARGET_FILE:orca_mobile_slicing_sdk> --public-operations)
        endif()
        add_executable(orca_plate_process_test "${CMAKE_CURRENT_LIST_DIR}/tests/plate_process_test.cpp")
        target_link_libraries(orca_plate_process_test PRIVATE OrcaSlicer::Core)
        add_executable(orca_resident_memory_test "${CMAKE_CURRENT_LIST_DIR}/tests/resident_memory_test.cpp")
        target_include_directories(orca_resident_memory_test PRIVATE "${ORCA_SOURCE_ROOT}/src")
        add_executable(orca_honor_tool_routing_test "${CMAKE_CURRENT_LIST_DIR}/tests/honor_forge_routing_test.cpp")
        target_link_libraries(orca_honor_tool_routing_test PRIVATE OrcaSlicer::Core)
        add_executable(orca_honor_mixed_routing_test "${CMAKE_CURRENT_LIST_DIR}/tests/honor_mixed_routing_test.cpp")
        target_link_libraries(orca_honor_mixed_routing_test PRIVATE OrcaSlicer::Core)
        add_executable(orca_cooling_tool_domain_test "${CMAKE_CURRENT_LIST_DIR}/tests/cooling_tool_domain_test.cpp")
        target_link_libraries(orca_cooling_tool_domain_test PRIVATE OrcaSlicer::Core)
        add_executable(orca_honor_multihead_thermal_test "${CMAKE_CURRENT_LIST_DIR}/tests/honor_multihead_thermal_test.cpp")
        target_link_libraries(orca_honor_multihead_thermal_test PRIVATE OrcaSlicer::Core)
        add_executable(orca_material_variant_layout_test "${CMAKE_CURRENT_LIST_DIR}/tests/material_variant_layout_test.cpp")
        target_link_libraries(orca_material_variant_layout_test PRIVATE OrcaSlicer::Core)
        add_executable(orca_typed_config_restore_test "${CMAKE_CURRENT_LIST_DIR}/tests/typed_config_restore_test.cpp")
        target_link_libraries(orca_typed_config_restore_test PRIVATE OrcaSlicer::Core)
        add_executable(orca_cooling_tool_domain_baseline EXCLUDE_FROM_ALL "${CMAKE_CURRENT_LIST_DIR}/tests/cooling_tool_domain_test.cpp")
        target_compile_definitions(orca_cooling_tool_domain_baseline PRIVATE ORCA_COOLING_BASELINE)
        target_link_libraries(orca_cooling_tool_domain_baseline PRIVATE OrcaSlicer::Core)
        if(MSVC)
            foreach(_cooling_target orca_plate_process_test orca_cooling_tool_domain_test orca_cooling_tool_domain_baseline orca_material_variant_layout_test orca_honor_multihead_thermal_test orca_typed_config_restore_test)
                target_compile_options(${_cooling_target} PRIVATE /utf-8 /bigobj)
                target_compile_definitions(${_cooling_target} PRIVATE BOOST_ALL_NO_LIB __TBB_NO_IMPLICIT_LINKAGE=1 __TBBMALLOC_NO_IMPLICIT_LINKAGE=1)
            endforeach()
            target_compile_options(orca_honor_tool_routing_test PRIVATE /utf-8 /bigobj)
            target_compile_definitions(orca_honor_tool_routing_test PRIVATE BOOST_ALL_NO_LIB __TBB_NO_IMPLICIT_LINKAGE=1 __TBBMALLOC_NO_IMPLICIT_LINKAGE=1)
            target_compile_options(orca_honor_mixed_routing_test PRIVATE /utf-8 /bigobj)
            target_compile_definitions(orca_honor_mixed_routing_test PRIVATE BOOST_ALL_NO_LIB __TBB_NO_IMPLICIT_LINKAGE=1 __TBBMALLOC_NO_IMPLICIT_LINKAGE=1)
        endif()
    endif()
endif()

add_executable(orca_mobile_stl_gate "${CMAKE_CURRENT_LIST_DIR}/stl_gcode_gate.cpp")
target_compile_definitions(orca_mobile_stl_gate PRIVATE ORCA_MOBILE_ANDROID=1)
target_include_directories(orca_mobile_stl_gate PRIVATE "${ORCA_SOURCE_ROOT}/src")
target_link_libraries(orca_mobile_stl_gate PRIVATE OrcaSlicer::Core ${ORCA_SDK_PLATFORM_LIBS})

install(TARGETS orca_slicer_core ARCHIVE DESTINATION lib)
if(TARGET orca_mobile_slicing_sdk)
    install(TARGETS orca_mobile_slicing_sdk LIBRARY DESTINATION lib)
endif()
install(TARGETS orca_mobile_stl_gate RUNTIME DESTINATION bin)
