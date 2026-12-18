#include "vgmb/plugins/LooseFilesDiscoveryPlugin.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <unordered_set>

#include "vgmb/AudioProber.hpp"

namespace vgmb {

namespace {

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Skip obvious non-audio files so we don't waste time extracting/probing them
bool isLikelyNonAudio(const std::filesystem::path& path) {
    static const std::unordered_set<std::string> ignoredExts = {
        ".txt", ".json", ".xml", ".ini", ".cfg", ".md", ".csv",
        ".png", ".jpg", ".jpeg", ".bmp", ".tga", ".dds", ".gif",
        ".exe", ".dll", ".so", ".dylib", ".pdb", ".lib", ".obj",
        ".zip", ".7z", ".rar", ".vgmb", ".cpp", ".hpp", ".h", ".c"
    };
    return ignoredExts.count(toLower(path.extension().string())) > 0;
}

// Splits a filename stem like "city_ruins_quiet" into {"city_ruins", "quiet"}.
// If no known variant suffix matches, returns {stem, "main"}.
std::pair<std::string, std::string> splitStemAndVariant(const std::string& stem) {
    static const std::vector<std::string> suffixes = {
        "quiet", "medium", "dynamic", "vocals", "vocal",
        "instrumental", "inst", "8bit", "calm", "battle",
        "ablaze", "intro", "loop", "outro", "alt",
        "phase1", "phase2", "phase3", "phase_1", "phase_2", "phase_3"
    };

    std::string lowerStem = toLower(stem);
    for (const auto& suffix : suffixes) {
        std::string token = "_" + suffix;
        if (lowerStem.size() > token.size() &&
            lowerStem.compare(lowerStem.size() - token.size(), token.size(), token) == 0) {
            std::string base = stem.substr(0, stem.size() - token.size());
            return {base, suffix};
        }
    }

    return {stem, "main"};
}

struct ProbedEntry {
    std::string virtualPath;
    std::string filename;
    std::string variantId;
    AudioInfo info;
};

} // namespace

bool LooseFilesDiscoveryPlugin::canHandle(const IArchivePlugin& archive) const {
    return !archive.listFiles().empty();
}

std::vector<DiscoveredSong> LooseFilesDiscoveryPlugin::discover(
    IArchivePlugin& archive,
    const std::filesystem::path& tempDir) {
    // Group probed audio files by "parentFolder/baseStem" so songs in different folders don't collide
    std::map<std::string, std::vector<ProbedEntry>> groups;

    for (const auto& virtualPath : archive.listFiles()) {
        std::filesystem::path vPath(virtualPath);
        if (isLikelyNonAudio(vPath)) {
            continue;
        }

        std::filesystem::path diskPath = archive.extractFile(virtualPath, tempDir);
        if (diskPath.empty()) {
            continue;
        }

        auto info = ProbeAudio(diskPath);
        if (!info) {
            continue; // Not a supported audio file
        }

        auto [baseStem, variantId] = splitStemAndVariant(vPath.stem().string());
        std::string groupKey = vPath.parent_path().generic_string() + "/" + toLower(baseStem);

        groups[groupKey].push_back(ProbedEntry{
            virtualPath,
            vPath.filename().string(),
            variantId,
            *info
        });
    }

    std::vector<DiscoveredSong> songs;
    songs.reserve(groups.size());

    for (auto& [groupKey, entries] : groups) {
        if (entries.empty()) {
            continue;
        }

        const auto& first = entries.front();
        DiscoveredSong song;

        // Derive clean title from the first entry's base stem
        auto [baseTitle, _] = splitStemAndVariant(
            std::filesystem::path(first.virtualPath).stem().string());
        song.manifest.title = baseTitle;
        song.manifest.sampleRate = first.info.sampleRate;
        song.manifest.loopStart = first.info.hasLoop ? first.info.loopStart : 0;
        song.manifest.loopEnd = first.info.hasLoop ? first.info.loopEnd : first.info.numSamples;

        // Decide PlayMode: Single (1 file), Layered (identical timing/loops), or Sequential
        if (entries.size() == 1) {
            song.manifest.mode = PlayMode::Single;
        } else {
            bool allSynced = true;
            for (size_t i = 1; i < entries.size(); ++i) {
                const auto& a = first.info;
                const auto& b = entries[i].info;
                if (a.sampleRate != b.sampleRate ||
                    a.numSamples != b.numSamples ||
                    a.loopStart != b.loopStart ||
                    a.loopEnd != b.loopEnd) {
                    allSynced = false;
                    break;
                }
            }
            song.manifest.mode = allSynced ? PlayMode::Layered : PlayMode::Sequential;
        }

        for (const auto& entry : entries) {
            std::string archiveAudioPath = "raw/" + entry.filename;
            song.manifest.variants.push_back(Variant{entry.variantId, archiveAudioPath, 0});
            song.sources.push_back(DiscoveredVariantSource{entry.variantId, entry.virtualPath, 0});
        }

        songs.push_back(std::move(song));
    }

    return songs;
}

} // namespace vgmb