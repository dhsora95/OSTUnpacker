#pragma once
#include <filesystem>
#include <string>
#include <miniz.h>

namespace vgmb{
    class BundleWriter{
    public:
        BundleWriter() = default;
        ~BundleWriter();

        BundleWriter(const BundleWriter&) = delete;
        BundleWriter& operator=(const BundleWriter&) = delete;

        bool open(const std::filesystem::path& outputPath);
        bool addFile(const std::string& archivePath, const std::filesystem::path& diskPath);
        bool addText(const std::string& archivePath, const std::string& content);
        bool finalize();

    private:
        mz_zip_archive archive_{};
        bool isOpen_ = false;
    };
}