#include "vgmb/Manifest.hpp"
#include <nlohmann/json.hpp>

namespace vgmb{
    NLOHMANN_JSON_SERIALIZE_ENUM(PlayMode, {
        {PlayMode::Single, "single"},
        {PlayMode::Layered, "layered"},
        {PlayMode::Sequential, "sequential"}
        });

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Variant, id, file, subsong);

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Manifest, title, mode, sampleRate, loopStart, loopEnd, variants);


    std::string SerializeManifest(const Manifest& manifest){
        nlohmann::json j = manifest;
        return j.dump(2);
    }

    Manifest DeserializeManifest(const std::string& json){
        return nlohmann::json::parse(json).get<Manifest>();
    }
}