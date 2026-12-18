#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "vgmb/BundleWriter.hpp"
#include "vgmb/IArchivePlugin.hpp"
#include "vgmb/ISongDiscoveryPlugin.hpp"
#include "vgmb/Manifest.hpp"
#include "vgmb/plugins/FolderArchivePlugin.hpp"
#include "vgmb/plugins/LooseFilesDiscoveryPlugin.hpp"
#include "vgmb/plugins/ZipArchivePlugin.hpp"
#include "vgmb/plugins/WiiUArchivePlugin.hpp"

namespace {

const char* modeToString(vgmb::PlayMode mode) {
    switch (mode) {
        case vgmb::PlayMode::Single:     return "single";
        case vgmb::PlayMode::Layered:    return "layered";
        case vgmb::PlayMode::Sequential: return "sequential";
    }
    return "unknown";
}

// Ensures the temporary extraction folder is always cleaned up on exit
struct TempDirGuard {
    std::filesystem::path path;
    ~TempDirGuard() {
        if (!path.empty()) {
            std::error_code ec;
            std::filesystem::remove_all(path, ec);
        }
    }
};

} // namespace

int main(int argc, char* argv[]) {
    std::filesystem::path inputPath;
    std::filesystem::path outputDir = "vgmb_out";
    vgmb::MountOptions mountOpts;

    // Parse: vgmb_cli <input> [output_dir] [--keys <key_file>]
    int positional = 0;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--keys" && i + 1 < argc) {
            mountOpts.keyFilePath = argv[++i];
        } else if (positional == 0) {
            inputPath = arg;
            ++positional;
        } else if (positional == 1) {
            outputDir = arg;
            ++positional;
        }
    }

    if (inputPath.empty()) {
        std::cerr << "Usage: vgmb_cli <input_folder_or_archive> [output_dir] [--keys <keys.txt>]\n";
        return 1;
    }

    // 1. Register available archive plugins
    std::vector<std::unique_ptr<vgmb::IArchivePlugin>> archivePlugins;
    archivePlugins.push_back(std::make_unique<vgmb::FolderArchivePlugin>());
    archivePlugins.push_back(std::make_unique<vgmb::ZipArchivePlugin>());
    archivePlugins.push_back(std::make_unique<vgmb::WiiUArchivePlugin>());

    vgmb::IArchivePlugin* archive = nullptr;
    for (auto& plugin : archivePlugins) {
        if (plugin->canHandle(inputPath)) {
            archive = plugin.get();
            break;
        }
    }

    if (!archive) {
        std::cerr << "Error: No archive plugin supports: " << inputPath << "\n";
        return 1;
    }

    std::cout << "Mounting with [" << archive->name() << "]: " << inputPath << "\n";
    if (!archive->mount(inputPath, mountOpts)) {
        std::cerr << "Error: Failed to mount: " << inputPath << "\n";
        return 1;
    }

    // 2. Prepare temporary working directory for container extraction
    TempDirGuard tempGuard{std::filesystem::temp_directory_path() / "vgmb_cli_work"};
    std::error_code ec;
    std::filesystem::remove_all(tempGuard.path, ec);
    std::filesystem::create_directories(tempGuard.path, ec);

    // 3. Register song discovery plugins and scan the mounted archive
    std::vector<std::unique_ptr<vgmb::ISongDiscoveryPlugin>> discoveryPlugins;
    discoveryPlugins.push_back(std::make_unique<vgmb::LooseFilesDiscoveryPlugin>());

    vgmb::ISongDiscoveryPlugin* discovery = nullptr;
    for (auto& plugin : discoveryPlugins) {
        if (plugin->canHandle(*archive)) {
            discovery = plugin.get();
            break;
        }
    }

    if (!discovery) {
        std::cerr << "Error: No discovery plugin could scan this archive.\n";
        archive->unmount();
        return 1;
    }

    std::cout << "Scanning with [" << discovery->name() << "]...\n";
    auto songs = discovery->discover(*archive, tempGuard.path);
    std::cout << "Discovered " << songs.size() << " song(s).\n";

    if (songs.empty()) {
        archive->unmount();
        return 0;
    }

    // 4. Batch-pack every discovered song into its own .vgmb bundle
    std::filesystem::create_directories(outputDir, ec);
    int packedCount = 0;

    for (const auto& song : songs) {
        std::filesystem::path bundlePath = outputDir / (song.manifest.title + ".vgmb");
        std::string manifestJson = vgmb::SerializeManifest(song.manifest);

        vgmb::BundleWriter writer;
        if (!writer.open(bundlePath)) {
            std::cerr << "Error: Could not create " << bundlePath << "\n";
            continue;
        }

        bool ok = writer.addText("manifest.json", manifestJson);
        for (size_t i = 0; ok && i < song.sources.size(); ++i) {
            auto diskPath = archive->extractFile(song.sources[i].virtualPath, tempGuard.path);
            if (diskPath.empty()) {
                ok = false;
                break;
            }
            ok = writer.addFile(song.manifest.variants[i].file, diskPath);
        }

        if (ok && writer.finalize()) {
            std::cout << "  Packed: " << bundlePath.filename().string()
                      << " (" << modeToString(song.manifest.mode)
                      << ", " << song.manifest.variants.size() << " variant(s))\n";
            ++packedCount;
        } else {
            std::cerr << "  Failed: " << bundlePath.filename().string() << "\n";
        }
    }

    archive->unmount();
    std::cout << "Done. Packed " << packedCount << "/" << songs.size() << " bundle(s) into "
              << outputDir << "\n";
    return 0;
}