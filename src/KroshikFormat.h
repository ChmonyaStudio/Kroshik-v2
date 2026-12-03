// KroshikFormat.h — Kroshik v2 AURORA · v3
#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace KroshikFormat {

    static constexpr const char* EXT = ".kroshik";

    enum Flags : uint8_t {
        FLAG_NONE = 0,
        FLAG_ENCRYPTED = 1 << 0,
        FLAG_COMPRESSED = 1 << 1,
        FLAG_HWID_LOCK = 1 << 2,
    };

    static constexpr uint8_t FORMAT_VERSION = 3;
    static constexpr uint8_t SIG0 = 0xA7;
    static constexpr uint8_t SIG1 = 0xF3;

#pragma pack(push, 1)
    struct Header {
        uint8_t  sig0;
        uint8_t  sig1;
        uint8_t  version;
        uint8_t  flags;
        uint32_t seed;
        uint32_t payloadSize;
        uint8_t  nonce[12];
        uint8_t  hmac[32];
    };
#pragma pack(pop)
    static_assert(sizeof(Header) == 56, "Header must be 56 bytes");

    std::vector<uint8_t> Pack(const std::string& jsonStr,
        bool encrypt = true,
        bool compress = true,
        bool hwidLock = false);

    std::string Unpack(const std::vector<uint8_t>& blob,
        std::string* outError = nullptr);

    bool SaveToFile(const std::string& path, const std::string& jsonStr,
        bool encrypt = true, bool compress = true, bool hwidLock = false);

    bool LoadFromFile(const std::string& path, std::string& outJson,
        std::string* outError = nullptr);

    bool IsKroshikFile(const std::string& path);

    struct FileInfo {
        bool     valid = false;
        uint8_t  version = 0;
        uint8_t  flags = 0;
        uint32_t payloadSize = 0;
        bool     encrypted = false;
        bool     compressed = false;
        bool     hwidLocked = false;
        std::string error;
    };
    FileInfo Inspect(const std::string& path);

} // namespace KroshikFormat