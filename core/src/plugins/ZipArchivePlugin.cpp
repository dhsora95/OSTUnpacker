#include "vgmb/plugins/ZipArchivePlugin.hpp"

#include <algorithm>
#include <cctype>
#include <miniz.h>

namespace vgmb {

struct ZipArchivePlugin::Impl {
    mz_zip_archive archive{};
    bool isOpen = false;
    std::vector<std::string> files;
};

ZipArchivePlugin::ZipArchivePlugin() : impl_(std::make_unique<Impl>()) {}

ZipArchivePlugin::~ZipArchivePlugin() {
    unmount();
}

bool ZipArchivePlugin::canHandle(const std::filesystem::path& inputPath) const {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(inputPath, ec)) {
        return false;
    }

    std::string ext = inputPath.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    return ext == ".zip" || ext == ".pk3" || ext == ".vgmb";
}

bool ZipArchivePlugin::mount(const std::filesystem::path& inputPath,
                             const MountOptions& /*options*/) {
    unmount();

    if (!mz_zip_reader_init_file(&impl_->archive, inputPath.string().c_str(), 0)) {
        return false;
    }

    impl_->isOpen = true;
    mz_uint numFiles = mz_zip_reader_get_num_files(&impl_->archive);

    for (mz_uint i = 0; i < numFiles; ++i) {
        if (mz_zip_reader_is_file_a_directory(&impl_->archive, i)) {
            continue;
        }

        char filename[512];
        mz_uint len = mz_zip_reader_get_filename(&impl_->archive, i, filename, sizeof(filename));
        if (len > 0) {
            impl_->files.emplace_back(filename);
        }
    }

    return true;
}

std::vector<std::string> ZipArchivePlugin::listFiles() const {
    return impl_->files;
}

std::filesystem::path ZipArchivePlugin::extractFile(
    const std::string& virtualPath,
    const std::filesystem::path& tempDir) {
    if (!impl_->isOpen) {
        return {};
    }

    std::filesystem::path outPath = tempDir / std::filesystem::path(virtualPath);
    std::error_code ec;
    std::filesystem::create_directories(outPath.parent_path(), ec);

    if (!mz_zip_reader_extract_file_to_file(&impl_->archive,
                                            virtualPath.c_str(),
                                            outPath.string().c_str(),
                                            0)) {
        return {};
    }

    return outPath;
}

void ZipArchivePlugin::unmount() {
    if (impl_ && impl_->isOpen) {
        mz_zip_reader_end(&impl_->archive);
        impl_->isOpen = false;
    }
    if (impl_) {
        impl_->files.clear();
    }
}

} // namespace vgmb