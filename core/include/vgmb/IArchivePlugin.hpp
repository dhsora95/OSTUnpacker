#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace vgmb {

struct MountOptions {
    std::filesystem::path keyFilePath; // e.g., Wii U keys.txt or Switch prod.keys (optional)
};

class IArchivePlugin {
public:
    virtual ~IArchivePlugin() = default;

    // Human-readable name (e.g., "Folder", "ZIP (miniz)", "Wii U WUD/WUX")
    virtual std::string name() const = 0;

    // Quick check: can this plugin open the given file or folder?
    virtual bool canHandle(const std::filesystem::path& inputPath) const = 0;

    // Mount the container and read its file table
    virtual bool mount(const std::filesystem::path& inputPath,
                       const MountOptions& options = {}) = 0;

    // List all virtual paths inside the container (using '/' separators)
    virtual std::vector<std::string> listFiles() const = 0;

    // Return a real disk path to a file (extracting/decrypting to tempDir if needed)
    virtual std::filesystem::path extractFile(const std::string& virtualPath,
                                              const std::filesystem::path& tempDir) = 0;

    // Release any open file handles
    virtual void unmount() = 0;
};

} // namespace vgmb