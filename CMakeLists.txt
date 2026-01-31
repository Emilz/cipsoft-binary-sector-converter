cmake_minimum_required(VERSION 3.15)

project(SectorConverter VERSION 0.1.0 LANGUAGES CXX)

# ---- C++ standard ----
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- Build type default ----
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif()

# ---- Target ----
add_executable(sector_converter
  src/binarysectorloader.cpp
  src/conversionlist.cpp
  src/main.cpp
  src/objects.cpp
  src/readbinaryfile.cpp
  src/readscriptfile.cpp
  src/readstream.cpp
  src/sector.cpp
  src/stringutils.cpp
  src/textsectorwriter.cpp
  src/writescriptfile.cpp
)

target_include_directories(sector_converter PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Helpful warnings (tuned to be non-noisy for typical legacy code).
if(MSVC)
  target_compile_options(sector_converter PRIVATE /W4 /permissive-)
else()
  target_compile_options(sector_converter PRIVATE -Wall -Wextra -Wpedantic)
endif()

# std::filesystem: GCC < 9 may require explicit linkage
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9)
  target_link_libraries(sector_converter PRIVATE stdc++fs)
endif()
