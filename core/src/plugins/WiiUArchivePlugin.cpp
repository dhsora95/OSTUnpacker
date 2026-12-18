#include "vgmb/plugins/WiiUArchivePlugin.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>

extern "C" {
#include <aes.h>
}

namespace vgmb {

namespace {

using Key128 = std::array<uint8_t, 16>;

uint32_t readLE32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint64_t readLE64(const uint8_t* p) {
    return static_cast<uint64_t>(readLE32(p)) |
           (static_cast<uint64_t>(readLE32(p + 4)) << 32);
}

uint32_t readBE32(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) |
           static_cast<uint32_t>(p[3]);
}

int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Parses a Cemu-style keys.txt (one 32-hex-char key per line, '#' comments)
// or a raw 16-byte binary .key file.
std::vector<Key128> loadKeys(const std::filesystem::path& keyPath) {
    std::vector<Key128> keys;
    if (keyPath.empty()) return keys;

    std::error_code ec;
    auto fileSize = std::filesystem::file_size(keyPath, ec);
    if (ec) return keys;

    // Raw 16-byte binary key file
    if (fileSize == 16) {
        std::ifstream f(keyPath, std::ios::binary);
        Key128 k{};
        if (f.read(reinterpret_cast<char*>(k.data()), 16)) {
            keys.push_back(k);
        }
        return keys;
    }

    // Text keys.txt
    std::ifstream f(keyPath);
    std::string line;
    while (std::getline(f, line)) {
        auto hashPos = line.find('#');
        if (hashPos != std::string::npos) {
            line.resize(hashPos);
        }

        // Collect hex characters before whitespace
        std::string hex;
        for (char c : line) {
            if (std::isspace(static_cast<unsigned char>(c))) {
                if (!hex.empty()) break;
                continue;
            }
            if (hexVal(c) >= 0) {
                hex.push_back(c);
            } else {
                hex.clear();
                break;
            }
        }

        if (hex.size() == 32) {
            Key128 k{};
            for (size_t i = 0; i < 16; ++i) {
                k[i] = static_cast<uint8_t>((hexVal(hex[i * 2]) << 4) | hexVal(hex[i * 2 + 1]));
            }
            keys.push_back(k);
        }
    }

    return keys;
}

void aes128CbcDecrypt(const Key128& key, const uint8_t iv[16], uint8_t* data, size_t size) {
    AES_ctx ctx;
    AES_init_ctx_iv(&ctx, key.data(), iv);
    AES_CBC_decrypt_buffer(&ctx, data, size);
}

} // namespace

struct WiiUArchivePlugin::Impl {
    std::ifstream file;
    bool isWux = false;
    uint32_t sectorSize = 0x8000;
    uint64_t uncompressedSize = 0;
    uint64_t wuxDataOffset = 0;
    std::vector<uint32_t> sectorTable;

    std::vector<Key128> candidateKeys;
    Key128 discKey{};
    bool hasDiscKey = false;

    struct Partition {
        std::string name;
        uint64_t offset = 0;
    };
    std::vector<Partition> partitions;
    std::vector<std::string> files;

    // Reads arbitrary bytes from the logical (uncompressed) disc image
    bool readLogical(uint64_t offset, uint8_t* out, size_t size) {
        if (!file.is_open()) return false;

        if (!isWux) {
            file.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
            return static_cast<bool>(file.read(reinterpret_cast<char*>(out), size));
        }

        size_t remaining = size;
        uint64_t curOffset = offset;
        uint8_t* dst = out;

        while (remaining > 0) {
            uint64_t sectorIdx = curOffset / sectorSize;
            uint64_t inSectorOffset = curOffset % sectorSize;
            if (sectorIdx >= sectorTable.size()) return false;

            size_t chunk = std::min<size_t>(remaining, sectorSize - inSectorOffset);
            uint64_t physOffset = wuxDataOffset +
                                  static_cast<uint64_t>(sectorTable[sectorIdx]) * sectorSize +
                                  inSectorOffset;

            file.seekg(static_cast<std::streamoff>(physOffset), std::ios::beg);
            if (!file.read(reinterpret_cast<char*>(dst), chunk)) {
                return false;
            }

            dst += chunk;
            curOffset += chunk;
            remaining -= chunk;
        }
        return true;
    }
};

WiiUArchivePlugin::WiiUArchivePlugin() : impl_(std::make_unique<Impl>()) {}
WiiUArchivePlugin::~WiiUArchivePlugin() { unmount(); }

bool WiiUArchivePlugin::canHandle(const std::filesystem::path& inputPath) const {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(inputPath, ec)) return false;

    std::string ext = inputPath.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".wux" || ext == ".wud";
}

bool WiiUArchivePlugin::mount(const std::filesystem::path& inputPath,
                              const MountOptions& options) {
    unmount();

    impl_->file.open(inputPath, std::ios::binary);
    if (!impl_->file.is_open()) return false;

    // 1. Check for WUX0 header
    uint8_t header[32]{};
    if (!impl_->file.read(reinterpret_cast<char*>(header), sizeof(header))) {
        return false;
    }

    uint32_t magic0 = readLE32(header + 0x00);
    uint32_t magic1 = readLE32(header + 0x04);
    if (magic0 == 0x30585557 && magic1 == 0x1099d02e) { // "WUX0"
        impl_->isWux = true;
        impl_->sectorSize = readLE32(header + 0x08);
        impl_->uncompressedSize = readLE64(header + 0x0C);

        uint64_t sectorCount = (impl_->uncompressedSize + impl_->sectorSize - 1) / impl_->sectorSize;
        impl_->sectorTable.resize(static_cast<size_t>(sectorCount));

        if (!impl_->file.read(reinterpret_cast<char*>(impl_->sectorTable.data()),
                              sectorCount * sizeof(uint32_t))) {
            return false;
        }

        uint64_t tableEnd = 0x20 + sectorCount * sizeof(uint32_t);
        impl_->wuxDataOffset = ((tableEnd + impl_->sectorSize - 1) / impl_->sectorSize) * impl_->sectorSize;
    } else {
        impl_->isWux = false;
        impl_->sectorSize = 0x8000;
    }

    // 2. Load keys from --keys
    impl_->candidateKeys = loadKeys(options.keyFilePath);
    if (impl_->candidateKeys.empty()) {
        std::cerr << "[WiiU] No keys loaded. Pass --keys <keys.txt>\n";
        return false;
    }

    // 3. Read encrypted partition table at logical offset 0x18000 (size 0x8000)
    std::vector<uint8_t> encToc(0x8000);
    if (!impl_->readLogical(0x18000, encToc.data(), encToc.size())) {
        std::cerr << "[WiiU] Failed to read partition table at 0x18000\n";
        return false;
    }

    // 4. Find the matching Disc Key by testing each key against magic 0xCCA6E67B
    std::vector<uint8_t> decToc(0x8000);
    const uint8_t zeroIv[16]{};

    for (const auto& key : impl_->candidateKeys) {
        decToc = encToc;
        aes128CbcDecrypt(key, zeroIv, decToc.data(), decToc.size());
        if (readBE32(decToc.data()) == 0xCCA6E67B) {
            impl_->discKey = key;
            impl_->hasDiscKey = true;
            break;
        }
    }

    if (!impl_->hasDiscKey) {
        std::cerr << "[WiiU] None of the " << impl_->candidateKeys.size()
                  << " loaded key(s) matched this disc.\n";
        return false;
    }

    // 5. Parse partition entries (start at 0x800, 0x80 bytes each)
    uint32_t partCount = readBE32(decToc.data() + 0x1C);
    std::cout << "[WiiU] Disc key matched! Found " << partCount << " partition(s):\n";

    for (uint32_t i = 0; i < partCount; ++i) {
        size_t entryOff = 0x800 + static_cast<size_t>(i) * 0x80;
        if (entryOff + 0x80 > decToc.size()) break;

        char nameBuf[26]{};
        std::memcpy(nameBuf, decToc.data() + entryOff, 25);
        uint64_t partOffset = static_cast<uint64_t>(readBE32(decToc.data() + entryOff + 0x20)) * 0x8000ULL;

        impl_->partitions.push_back({nameBuf, partOffset});
        std::cout << "  - " << nameBuf << " @ 0x" << std::hex << partOffset << std::dec << "\n";
    }

    return true;
}

std::vector<std::string> WiiUArchivePlugin::listFiles() const {
    return impl_->files;
}

std::filesystem::path WiiUArchivePlugin::extractFile(
    const std::string& /*virtualPath*/,
    const std::filesystem::path& /*tempDir*/) {
    // Part B will implement GM partition FST + file extraction
    return {};
}

void WiiUArchivePlugin::unmount() {
    if (impl_) {
        if (impl_->file.is_open()) impl_->file.close();
        impl_->sectorTable.clear();
        impl_->candidateKeys.clear();
        impl_->partitions.clear();
        impl_->files.clear();
        impl_->hasDiscKey = false;
    }
}

} // namespace vgmb