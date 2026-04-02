# LLVM 16 requires CMake >= 3.13.4; 3.14 is the next clean release.
cmake_minimum_required(VERSION 3.14)
# C is required because LLVM's CMake config checks for C headers.
project(ffmpeg-api-analyzer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# LLVM 16+ required for StringRef::starts_with
find_package(LLVM REQUIRED CONFIG)
if(LLVM_VERSION_MAJOR LESS 16)
  message(FATAL_ERROR "LLVM 16+ required (found ${LLVM_PACKAGE_VERSION})")
endif()
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")

# LLVM and Clang share the same version; checking LLVM is sufficient.
find_package(Clang REQUIRED CONFIG)

add_executable(ffmpeg-api-analyzer src/main.cpp)

target_include_directories(ffmpeg-api-analyzer SYSTEM PRIVATE
  ${LLVM_INCLUDE_DIRS}
  ${CLANG_INCLUDE_DIRS}
)
target_compile_definitions(ffmpeg-api-analyzer PRIVATE ${LLVM_DEFINITIONS})
target_link_libraries(ffmpeg-api-analyzer PRIVATE clang-cpp LLVM)
