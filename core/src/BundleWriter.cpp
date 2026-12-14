#include "vgmb/BundleWriter.hpp"

namespace vgmb {
    BundleWriter::~BundleWriter(){
        if(isOpen_){
            finalize();
        }
    }

    bool BundleWriter::open(const std::filesystem::path& outputPath){
        if(isOpen_){
            return false;
        }

        archive_ = {};
        if(!mz_zip_writer_init_file(&archive_, outputPath.string().c_str(), 0)){
            return false;
        }

        isOpen_ = true;
        return true;
    }

    bool BundleWriter::addFile(const std::string& archivePath, const std::filesystem::path& diskPath){
        if(!isOpen_){
            return false;
        }
        return mz_zip_writer_add_file(&archive_, archivePath.c_str(), diskPath.string().c_str(), nullptr, 0, MZ_NO_COMPRESSION);
    }


    bool BundleWriter::addText(const std::string& archivePath, const std::string& content){
        if(!isOpen_){
            return false;
        }

        return mz_zip_writer_add_mem(&archive_, archivePath.c_str(), content.data(), content.size(), MZ_NO_COMPRESSION);
    }

    bool BundleWriter::finalize(){
        if(!isOpen_){
            return false;
        }

        bool finalized = mz_zip_writer_finalize_archive(&archive_);
        bool ended = mz_zip_writer_end(&archive_);
        isOpen_ = false;

        return finalized && ended;
    }
    
}