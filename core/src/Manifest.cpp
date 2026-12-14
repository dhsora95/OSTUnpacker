#include "vgmb/Manifest.hpp"
#include <nlohmann/json.hpp>

namespace vgmb{
    NLOHMANN_JSON_SERIALIZE_ENUM(PlayMode, {
        {PlayMode::Single, "single"},
        {PlayMode::Layered, "layered"},
        {PlayMode::Sequential, "sequential"}
        });

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Variant, Variant::id, Variant::file, Variant::subsong);

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Manifest, Manifest::title, Manifest::mode, Manifest::sampleRate, Manifest::loopStart, Manifest::loopEnd, Manifest::variants);


    std::string SerializeManifest(Manifest& manifest){

    }

    Manifest DeserializeManifest(const std::string& json){
        
    }
}