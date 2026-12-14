cmake_minimum_required(VERSION 3.14)
set(PATCH_VERSION 1 CACHE STRING "Patch version")
project(Lab4 VERSION 0.0.${PATCH_VERSION} LANGUAGES CXX)

add_executable(Lab4 src/main.cpp)
target_compile_features(Lab4 PRIVATE cxx_std_20)
set_target_properties(Lab4 PROPERTIES CXX_EXTENSIONS OFF)

install(TARGETS Lab4 RUNTIME DESTINATION bin)
include(CPack)
