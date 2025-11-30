cmake_minimum_required(VERSION 3.16)
project(uhdr_merge LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(cmake/CPM.cmake)

# Allow overriding libultrahdr source when working locally or offline.
set(LIBULTRAHDR_SOURCE_DIR "" CACHE PATH "Path to an existing libultrahdr checkout")
set(LIBULTRAHDR_GIT_REPO "https://github.com/google/libultrahdr.git" CACHE STRING "Fallback libultrahdr repo")
set(LIBULTRAHDR_GIT_TAG "main" CACHE STRING "Fallback libultrahdr git tag/branch")
set(UHDR_MAX_DIMENSION 65500 CACHE STRING "Max dimension override for libultrahdr build")

set(_uhdr_options
  "UHDR_BUILD_EXAMPLES OFF"
  "UHDR_BUILD_TESTS OFF"
  "UHDR_BUILD_BENCHMARK OFF"
  "UHDR_BUILD_JAVA OFF"
  "UHDR_MAX_DIMENSION=${UHDR_MAX_DIMENSION}"
)

if(LIBULTRAHDR_SOURCE_DIR)
  message(STATUS "Using libultrahdr from user-specified path: ${LIBULTRAHDR_SOURCE_DIR}")
  CPMAddPackage(NAME libultrahdr SOURCE_DIR ${LIBULTRAHDR_SOURCE_DIR} OPTIONS ${_uhdr_options})
else()
  message(STATUS "Fetching libultrahdr from git: ${LIBULTRAHDR_GIT_REPO} (${LIBULTRAHDR_GIT_TAG})")
  CPMAddPackage(
    NAME libultrahdr
    GIT_REPOSITORY ${LIBULTRAHDR_GIT_REPO}
    GIT_TAG ${LIBULTRAHDR_GIT_TAG}
    OPTIONS ${_uhdr_options}
  )
endif()

add_executable(ultrahdr_oneclick src/ultrahdr_oneclick.cpp)
# Prefer static libultrahdr
target_link_libraries(ultrahdr_oneclick PRIVATE uhdr-static)

# Optional: try to link static libjpeg if available
option(FORCE_STATIC_JPEG "Prefer linking against static libjpeg" OFF)
if(FORCE_STATIC_JPEG)
  # Temporarily prefer static libraries when searching
  set(_orig_suffixes ${CMAKE_FIND_LIBRARY_SUFFIXES})
  set(CMAKE_FIND_LIBRARY_SUFFIXES ".a;.lib")
  find_library(JPEG_STATIC_LIB NAMES jpeg)
  # Restore original suffixes
  set(CMAKE_FIND_LIBRARY_SUFFIXES ${_orig_suffixes})
  if(JPEG_STATIC_LIB)
    message(STATUS "Linking against static libjpeg: ${JPEG_STATIC_LIB}")
    target_link_libraries(ultrahdr_oneclick PRIVATE ${JPEG_STATIC_LIB})
  else()
    message(WARNING "FORCE_STATIC_JPEG enabled but static libjpeg not found; falling back to dynamic")
    find_package(JPEG REQUIRED)
    target_link_libraries(ultrahdr_oneclick PRIVATE JPEG::JPEG)
  endif()
else()
  # Default: use system JPEG (likely dynamic)
  find_package(JPEG REQUIRED)
  target_link_libraries(ultrahdr_oneclick PRIVATE JPEG::JPEG)
endif()

if(MSVC)
  target_compile_options(ultrahdr_oneclick PRIVATE /W4)
else()
  target_compile_options(ultrahdr_oneclick PRIVATE -Wall -Wextra -Wshadow)
endif()
