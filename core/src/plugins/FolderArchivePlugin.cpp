#include "vgmb/plugins/FolderArchivePlugin.hpp"

namespace vgmb {

bool FolderArchivePlugin::canHandle(const std::filesystem::path& inputPath) const {
    std::error_code ec;
    return std::filesystem::is_directory(inputPath, ec);
}

bool FolderArchivePlugin::mount(const std::filesystem::path& inputPath,
                                const MountOptions& /*options*/) {
    unmount();

    std::error_code ec;
    if (!std::filesystem::is_directory(inputPath, ec)) {
        return false;
    }

    rootPath_ = inputPath;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             rootPath_, std::filesystem::directory_options::skip_permission_denied, ec)) {
        if (entry.is_regular_file(ec)) {
            auto relPath = std::filesystem::relative(entry.path(), rootPath_, ec);
            if (!ec) {
                files_.push_back(relPath.generic_string());
            }
        }
    }

    return true;
}

std::vector<std::string> FolderArchivePlugin::listFiles() const {
    return files_;
}

std::filesystem::path FolderArchivePlugin::extractFile(
    const std::string& virtualPath,
    const std::filesystem::path& /*tempDir*/) {
    // Already loose on disk—no extraction needed
    return rootPath_ / std::filesystem::path(virtualPath);
}

void FolderArchivePlugin::unmount() {
    rootPath_.clear();
    files_.clear();
}

} // namespace vgmb