#pragma once
#include <memory>
#include "vgmb/IArchivePlugin.hpp"

namespace vgmb {

class ZipArchivePlugin : public IArchivePlugin {
public:
    ZipArchivePlugin();
    ~ZipArchivePlugin() override;

    std::string name() const override { return "ZIP (miniz)"; }
    bool canHandle(const std::filesystem::path& inputPath) const override;
    bool mount(const std::filesystem::path& inputPath,
               const MountOptions& options = {}) override;
    std::vector<std::string> listFiles() const override;
    std::filesystem::path extractFile(const std::string& virtualPath,
                                      const std::filesystem::path& tempDir) override;
    void unmount() override;

private:
    struct Impl; // Keeps <miniz.h> hidden inside the .cpp file
    std::unique_ptr<Impl> impl_;
};

} // namespace vgmb