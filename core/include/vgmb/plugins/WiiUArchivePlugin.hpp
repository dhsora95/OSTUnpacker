#pragma once
#include <memory>
#include "vgmb/IArchivePlugin.hpp"

namespace vgmb {

class WiiUArchivePlugin : public IArchivePlugin {
public:
    WiiUArchivePlugin();
    ~WiiUArchivePlugin() override;

    std::string name() const override { return "Wii U (WUD/WUX)"; }
    bool canHandle(const std::filesystem::path& inputPath) const override;
    bool mount(const std::filesystem::path& inputPath,
               const MountOptions& options = {}) override;
    std::vector<std::string> listFiles() const override;
    std::filesystem::path extractFile(const std::string& virtualPath,
                                      const std::filesystem::path& tempDir) override;
    void unmount() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace vgmb