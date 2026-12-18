include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/archive/refs/tags/v3.11.3.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_Declare(
    miniz
    URL https://github.com/richgel999/miniz/archive/refs/tags/3.0.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_Declare(
    tiny_aes
    GIT_REPOSITORY https://github.com/kokke/tiny-AES-c.git
    GIT_TAG v1.0.0
)
FetchContent_MakeAvailable(tiny_aes)

# Minimal libvgmstream build: disable CLI, player plugins, and external system codecs for now
set(BUILD_CLI OFF CACHE BOOL "" FORCE)
set(BUILD_V123 OFF CACHE BOOL "" FORCE)
set(BUILD_AUDACIOUS OFF CACHE BOOL "" FORCE)
set(BUILD_FB2K OFF CACHE BOOL "" FORCE)
set(BUILD_WINAMP OFF CACHE BOOL "" FORCE)
set(BUILD_XMPLAY OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

set(USE_FFMPEG OFF CACHE BOOL "" FORCE)
set(USE_MPEG OFF CACHE BOOL "" FORCE)
set(USE_VORBIS OFF CACHE BOOL "" FORCE)
set(USE_G719 OFF CACHE BOOL "" FORCE)
set(USE_G7221 OFF CACHE BOOL "" FORCE)
set(USE_ATRAC9 OFF CACHE BOOL "" FORCE)
set(USE_CELT OFF CACHE BOOL "" FORCE)
set(USE_SPEEX OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    vgmstream
    URL https://github.com/vgmstream/vgmstream/archive/refs/heads/master.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(nlohmann_json miniz vgmstream)

add_library(vgmb_core STATIC
    src/Manifest.cpp
    src/BundleWriter.cpp
    src/AudioProber.cpp
    src/plugins/FolderArchivePlugin.cpp
    src/plugins/ZipArchivePlugin.cpp
    src/plugins/LooseFilesDiscoveryPlugin.cpp
    src/plugins/WiiUArchivePlugin.cpp
    ${tiny_aes_SOURCE_DIR}/aes.c
)

target_include_directories(vgmb_core PRIVATE
    ${tiny_aes_SOURCE_DIR}
)

target_include_directories(vgmb_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(vgmb_core PUBLIC
    nlohmann_json::nlohmann_json
    miniz
    libvgmstream
)