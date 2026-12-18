#pragma once
#include "vgmb/IArchivePlugin.hpp"

namespace vgmb {

class FolderArchivePlugin : public IArchivePlugin {
public:
    std::string name() const override { return "Folder"; }
    bool canHandle(const std::filesystem::path& inputPath) const override;
    bool mount(const std::filesystem::path& inputPath,
               const MountOptions& options = {}) override;
    std::vector<std::string> listFiles() const override;
    std::filesystem::path extractFile(const std::string& virtualPath,
                                      const std::filesystem::path& tempDir) override;
    void unmount() override;

private:
    std::filesystem::path rootPath_;
    std::vector<std::string> files_;
};

} // namespace vgmb