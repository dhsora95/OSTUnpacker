#pragma once
#include "vgmb/ISongDiscoveryPlugin.hpp"

namespace vgmb {

class LooseFilesDiscoveryPlugin : public ISongDiscoveryPlugin {
public:
    std::string name() const override { return "Loose Files (Generic)"; }

    // Fallback discovery plugin: can inspect any mounted archive
    bool canHandle(const IArchivePlugin& archive) const override;

    std::vector<DiscoveredSong> discover(
        IArchivePlugin& archive,
        const std::filesystem::path& tempDir) override;
};

} // namespace vgmb