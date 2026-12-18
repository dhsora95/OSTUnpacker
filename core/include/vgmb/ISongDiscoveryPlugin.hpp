#pragma once
#include <string>
#include <vector>
#include "vgmb/IArchivePlugin.hpp"
#include "vgmb/Manifest.hpp"

namespace vgmb {

struct DiscoveredVariantSource {
    std::string id;          // e.g., "main", "quiet", "dynamic"
    std::string virtualPath; // Path inside the mounted IArchivePlugin
    int subsong = 0;
};

struct DiscoveredSong {
    Manifest manifest; // Ready-to-serialize metadata (title, mode, sampleRate, loops, variants)
    std::vector<DiscoveredVariantSource> sources; // Where to pull the raw files from
};

class ISongDiscoveryPlugin {
public:
    virtual ~ISongDiscoveryPlugin() = default;

    virtual std::string name() const = 0;

    // Returns true if this plugin recognizes the game/engine layout in the archive
    virtual bool canHandle(const IArchivePlugin& archive) const = 0;

    // Scans the archive (using tempDir to extract files for ProbeAudio) and groups songs
    virtual std::vector<DiscoveredSong> discover(
        IArchivePlugin& archive,
        const std::filesystem::path& tempDir) = 0;
};

} // namespace vgmb