cmake_minimum_required(VERSION 3.22.1)
project(vz_shorts_jni LANGUAGES CXX)
add_library(vz_shorts_jni SHARED native_bridge.cpp
    ../../core/src/json_value.cpp
    ../../core/src/scene_plan.cpp
    ../../core/src/style_pack.cpp
    ../../core/src/fallback_planner.cpp)
target_include_directories(vz_shorts_jni PRIVATE ../../core/include ../../core/src)
target_compile_features(vz_shorts_jni PRIVATE cxx_std_17)
