include(FetchContent)

FetchContent_Declare(
            nlohmann_json
                GIT_REPOSITORY https://github.com/nlohmann/json.git
                    GIT_TAG v3.11.3
)

FetchContent_Declare(
            miniz
                GIT_REPOSITORY https://github.com/richgel999/miniz.git
                    GIT_TAG 3.0.2
)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_MakeAvailable(nlohmann_json miniz)

add_library(vgmb_core STATIC
    src/Manifest.cpp
        src/BundleWriter.cpp
)

target_include_directories(vgmb_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(vgmb_core PUBLIC
    nlohmann_json::nlohmann_json
        miniz
)


