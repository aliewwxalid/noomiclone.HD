cmake_minimum_required(VERSION 3.22.1)
project(noomi_bridge LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(nlohmann_json)

add_library(noomi_bridge SHARED
    jni_entry.cpp
    UnityBridge.cpp
    Config/Config.cpp
)
target_include_directories(noomi_bridge PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(noomi_bridge PRIVATE nlohmann_json::nlohmann_json android log dl)
target_compile_features(noomi_bridge PRIVATE cxx_std_17)
