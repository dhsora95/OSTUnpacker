#include <filesystem>
#include <iostream>
#include <string>

#include "vgmb/AudioProber.hpp"
#include "vgmb/BundleWriter.hpp"
#include "vgmb/Manifest.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: vgmb_cli <input_audio> [output.vgmb]\n";
        return 1;
    }

    std::filesystem::path inputPath = argv[1];
    std::filesystem::path outputPath = (argc >= 3)
        ? std::filesystem::path(argv[2])
        : std::filesystem::path(inputPath.stem().string() + ".vgmb");

    // 1. Probe the audio file using libvgmstream
    auto info = vgmb::ProbeAudio(inputPath);
    if (!info) {
        std::cerr << "Error: Could not open or decode audio file: " << inputPath << "\n";
        return 1;
    }

    std::cout << "Probed: " << inputPath.filename().string() << "\n"
              << "  Sample Rate: " << info->sampleRate << " Hz\n"
              << "  Channels:    " << info->channels << "\n"
              << "  Samples:     " << info->numSamples << "\n"
              << "  Loop:        " << (info->hasLoop ? "Yes" : "No");
    if (info->hasLoop) {
        std::cout << " (" << info->loopStart << " -> " << info->loopEnd << ")";
    }
    std::cout << "\n  Subsongs:    " << info->subsongCount << "\n";

    // 2. Build the Manifest from probed metadata
    std::string archiveAudioPath = "raw/" + inputPath.filename().string();

    vgmb::Manifest manifest;
    manifest.title = inputPath.stem().string();
    manifest.mode = vgmb::PlayMode::Single;
    manifest.sampleRate = info->sampleRate;
    manifest.loopStart = info->hasLoop ? info->loopStart : 0;
    manifest.loopEnd = info->hasLoop ? info->loopEnd : info->numSamples;
    manifest.variants.push_back({"main", archiveAudioPath, 0});

    std::string manifestJson = vgmb::SerializeManifest(manifest);

    // 3. Pack manifest.json + raw audio into an uncompressed .vgmb archive
    vgmb::BundleWriter writer;
    if (!writer.open(outputPath)) {
        std::cerr << "Error: Could not create bundle: " << outputPath << "\n";
        return 1;
    }

    if (!writer.addText("manifest.json", manifestJson)) {
        std::cerr << "Error: Failed to write manifest.json into bundle.\n";
        return 1;
    }

    if (!writer.addFile(archiveAudioPath, inputPath)) {
        std::cerr << "Error: Failed to add audio file into bundle.\n";
        return 1;
    }

    if (!writer.finalize()) {
        std::cerr << "Error: Failed to finalize bundle.\n";
        return 1;
    }

    std::cout << "Successfully packed: " << outputPath << "\n";
    return 0;
}