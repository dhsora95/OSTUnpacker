#pragma once
#include <cstdint>
#include <optional>
#include <filesystem>

namespace vgmb {
    struct AudioInfo{
        int sampleRate = 0;
        int channels = 0;
        std::int64_t numSamples = 0;
        std::int64_t loopStart = 0, loopEnd = 0;
        bool hasLoop = false;
        int subsongCount = 0;
    };

    std::optional<AudioInfo> ProbeAudio(const std::filesystem::path& filePath, int subsong = 0);
}