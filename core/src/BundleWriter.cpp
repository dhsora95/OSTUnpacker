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

    
}