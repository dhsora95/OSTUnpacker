#pragma once
#include <cstdint>
#include <vector>
#include <string>

namespace vgmb {
    enum class PlayMode { Single, Layered, Sequential };

    struct Variant {
        std::string id;
        std::string file;
        int subsong = 0;
    };

    struct Manifest {
        std::string title;
        PlayMode mode = PlayMode::Single;
        int sampleRate;
        int loopStart, loopEnd;
        std::vector<Variant> variants;
    };

    std::string SerializeManifest(const Manifest& manifest);

    Manifest DeserializeManifest(const std::string& json);

}