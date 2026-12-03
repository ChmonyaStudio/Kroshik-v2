// ================================================================
//  KroshikFormat.cpp — Kroshik v2 AURORA · v3
//  ★ ChaCha20 (RFC 8439) + HMAC-SHA256 + zlib
//  ★ Без открытого magic в бинарнике
//  ★ build_salt из __DATE__ __TIME__
// ================================================================
#include "KroshikFormat.h"
#include "Assets.h"

#include <Windows.h>
#include <bcrypt.h>
#include <zlib.h>

#include <cstdio>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <random>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

extern void Log(const char* text);

namespace KroshikFormat {

    // ═══════════════════════════════════════════════════════════════
    //  BUILD SALT
    // ═══════════════════════════════════════════════════════════════
    constexpr uint32_t fnv1a_impl(const char* s, uint32_t h) {
        return (*s == 0) ? h
            : fnv1a_impl(s + 1,
                (h ^ (uint32_t)(uint8_t)*s) * 0x01000193u);
    }
    constexpr uint32_t fnv1a(const char* s) {
        return fnv1a_impl(s, 0x811C9DC5u);
    }

    static constexpr uint32_t BUILD_SALT =
        fnv1a(__DATE__) ^ (fnv1a(__TIME__) * 0x9E3779B1u);

    // ═══════════════════════════════════════════════════════════════
    //  SECURE ZERO (не зависит от Windows.h)
    // ═══════════════════════════════════════════════════════════════
    static void secure_zero(void* p, size_t n) {
        volatile uint8_t* v = (volatile uint8_t*)p;
        while (n--) *v++ = 0;
    }

    // ═══════════════════════════════════════════════════════════════
    //  SHA256 / HMAC через BCrypt
    // ═══════════════════════════════════════════════════════════════
    static bool Sha256(const uint8_t* data, size_t len, uint8_t out[32]) {
        BCRYPT_ALG_HANDLE hAlg = nullptr;
        if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM,
            nullptr, 0) != 0)
            return false;

        bool ok = false;
        BCRYPT_HASH_HANDLE hHash = nullptr;
        if (BCryptCreateHash(hAlg, &hHash, nullptr, 0, nullptr, 0, 0) == 0) {
            if (BCryptHashData(hHash, (PUCHAR)data, (ULONG)len, 0) == 0) {
                if (BCryptFinishHash(hHash, out, 32, 0) == 0)
                    ok = true;
            }
            BCryptDestroyHash(hHash);
        }
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return ok;
    }

    static bool HmacSha256(const uint8_t* key, size_t keyLen,
        const uint8_t* msg, size_t msgLen,
        uint8_t out[32])
    {
        constexpr size_t BLOCK = 64;
        uint8_t k[BLOCK] = {};
        if (keyLen > BLOCK) {
            if (!Sha256(key, keyLen, k)) return false;
        }
        else {
            memcpy(k, key, keyLen);
        }

        uint8_t ipad[BLOCK], opad[BLOCK];
        for (size_t i = 0; i < BLOCK; ++i) {
            ipad[i] = k[i] ^ 0x36;
            opad[i] = k[i] ^ 0x5C;
        }

        uint8_t inner[32];

        // inner hash = SHA256(ipad || msg)
        {
            BCRYPT_ALG_HANDLE hAlg = nullptr;
            if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM,
                nullptr, 0) != 0) return false;
            BCRYPT_HASH_HANDLE h = nullptr;
            bool ok = false;
            if (BCryptCreateHash(hAlg, &h, nullptr, 0, nullptr, 0, 0) == 0) {
                if (BCryptHashData(h, ipad, (ULONG)BLOCK, 0) == 0 &&
                    BCryptHashData(h, (PUCHAR)msg, (ULONG)msgLen, 0) == 0 &&
                    BCryptFinishHash(h, inner, 32, 0) == 0)
                    ok = true;
                BCryptDestroyHash(h);
            }
            BCryptCloseAlgorithmProvider(hAlg, 0);
            if (!ok) return false;
        }

        // outer hash = SHA256(opad || inner)
        {
            BCRYPT_ALG_HANDLE hAlg = nullptr;
            if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM,
                nullptr, 0) != 0) return false;
            BCRYPT_HASH_HANDLE h = nullptr;
            bool ok = false;
            if (BCryptCreateHash(hAlg, &h, nullptr, 0, nullptr, 0, 0) == 0) {
                if (BCryptHashData(h, opad, (ULONG)BLOCK, 0) == 0 &&
                    BCryptHashData(h, inner, 32, 0) == 0 &&
                    BCryptFinishHash(h, out, 32, 0) == 0)
                    ok = true;
                BCryptDestroyHash(h);
            }
            BCryptCloseAlgorithmProvider(hAlg, 0);
            if (!ok) return false;
        }

        secure_zero(k, sizeof(k));
        secure_zero(ipad, sizeof(ipad));
        secure_zero(opad, sizeof(opad));
        secure_zero(inner, sizeof(inner));
        return true;
    }

    // ═══════════════════════════════════════════════════════════════
    //  CHACHA20 (RFC 8439)
    // ═══════════════════════════════════════════════════════════════
    static inline uint32_t rotl32(uint32_t x, int n) {
        return (x << n) | (x >> (32 - n));
    }

    static inline void qr(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d) {
        a += b; d ^= a; d = rotl32(d, 16);
        c += d; b ^= c; b = rotl32(b, 12);
        a += b; d ^= a; d = rotl32(d, 8);
        c += d; b ^= c; b = rotl32(b, 7);
    }

    static void chacha20_block(const uint32_t in[16], uint8_t out[64]) {
        uint32_t x[16];
        for (int i = 0; i < 16; ++i) x[i] = in[i];

        for (int i = 0; i < 10; ++i) {
            qr(x[0], x[4], x[8], x[12]);
            qr(x[1], x[5], x[9], x[13]);
            qr(x[2], x[6], x[10], x[14]);
            qr(x[3], x[7], x[11], x[15]);
            qr(x[0], x[5], x[10], x[15]);
            qr(x[1], x[6], x[11], x[12]);
            qr(x[2], x[7], x[8], x[13]);
            qr(x[3], x[4], x[9], x[14]);
        }

        for (int i = 0; i < 16; ++i) {
            uint32_t v = x[i] + in[i];
            out[i * 4 + 0] = (uint8_t)(v >> 0);
            out[i * 4 + 1] = (uint8_t)(v >> 8);
            out[i * 4 + 2] = (uint8_t)(v >> 16);
            out[i * 4 + 3] = (uint8_t)(v >> 24);
        }
    }

    static void chacha20_xor(uint8_t* data, size_t len,
        const uint8_t key[32],
        const uint8_t nonce[12],
        uint32_t counter)
    {
        uint32_t state[16];

        state[0] = 0x61707865u;
        state[1] = 0x3320646Eu;
        state[2] = 0x79622D32u;
        state[3] = 0x6B206574u;

        for (int i = 0; i < 8; ++i) {
            state[4 + i] =
                ((uint32_t)key[i * 4 + 0]) |
                ((uint32_t)key[i * 4 + 1] << 8) |
                ((uint32_t)key[i * 4 + 2] << 16) |
                ((uint32_t)key[i * 4 + 3] << 24);
        }

        state[12] = counter;

        state[13] =
            ((uint32_t)nonce[0]) |
            ((uint32_t)nonce[1] << 8) |
            ((uint32_t)nonce[2] << 16) |
            ((uint32_t)nonce[3] << 24);
        state[14] =
            ((uint32_t)nonce[4]) |
            ((uint32_t)nonce[5] << 8) |
            ((uint32_t)nonce[6] << 16) |
            ((uint32_t)nonce[7] << 24);
        state[15] =
            ((uint32_t)nonce[8]) |
            ((uint32_t)nonce[9] << 8) |
            ((uint32_t)nonce[10] << 16) |
            ((uint32_t)nonce[11] << 24);

        uint8_t block[64];
        size_t off = 0;
        while (off < len) {
            chacha20_block(state, block);
            state[12]++;

            size_t n = (len - off < 64) ? (len - off) : 64;
            for (size_t i = 0; i < n; ++i)
                data[off + i] ^= block[i];

            off += n;
        }

        secure_zero(block, sizeof(block));
        secure_zero(state, sizeof(state));
    }

    // ═══════════════════════════════════════════════════════════════
    //  HWID — SMBIOS + MachineGuid + VolumeSerial
    // ═══════════════════════════════════════════════════════════════
    static std::string GetHWID() {
        std::string material;

        // 1) SMBIOS table
        {
            const DWORD size = GetSystemFirmwareTable('RSMB', 0, nullptr, 0);
            if (size > 0) {
                std::vector<uint8_t> buf(size);
                if (GetSystemFirmwareTable('RSMB', 0, buf.data(), size) == size) {
                    size_t n = size < 4096 ? size : 4096;
                    material.append((const char*)buf.data(), n);
                }
            }
        }

        // 2) MachineGuid
        {
            HKEY hKey = nullptr;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\Microsoft\\Cryptography",
                0, KEY_READ | KEY_WOW64_64KEY, &hKey) == ERROR_SUCCESS) {
                char guid[256] = {};
                DWORD sz = sizeof(guid);
                DWORD type = 0;
                if (RegQueryValueExA(hKey, "MachineGuid", nullptr, &type,
                    (LPBYTE)guid, &sz) == ERROR_SUCCESS && type == REG_SZ) {
                    material.append(guid);
                }
                RegCloseKey(hKey);
            }
        }

        // 3) Volume serial
        {
            DWORD serial = 0;
            if (GetVolumeInformationA("C:\\", nullptr, 0, &serial,
                nullptr, nullptr, nullptr, 0)) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%08X", serial);
                material.append(buf);
            }
        }

        // Hash
        uint8_t hash[32] = {};
        Sha256((const uint8_t*)material.data(), material.size(), hash);

        char out[33];
        for (int i = 0; i < 16; ++i)
            snprintf(out + i * 2, 3, "%02X", hash[i]);
        out[32] = 0;
        return out;
    }

    // ═══════════════════════════════════════════════════════════════
    //  KEY DERIVATION — encKey и macKey
    // ═══════════════════════════════════════════════════════════════
    static void DeriveKeys(uint32_t seed, bool useHwid,
        uint8_t encKey[32], uint8_t macKey[32])
    {
        std::string hwid = useHwid ? GetHWID() : "";

        std::vector<uint8_t> material;
        material.reserve(8 + hwid.size());
        material.push_back((uint8_t)((seed >> 0) & 0xFF));
        material.push_back((uint8_t)((seed >> 8) & 0xFF));
        material.push_back((uint8_t)((seed >> 16) & 0xFF));
        material.push_back((uint8_t)((seed >> 24) & 0xFF));
        material.push_back((uint8_t)((BUILD_SALT >> 0) & 0xFF));
        material.push_back((uint8_t)((BUILD_SALT >> 8) & 0xFF));
        material.push_back((uint8_t)((BUILD_SALT >> 16) & 0xFF));
        material.push_back((uint8_t)((BUILD_SALT >> 24) & 0xFF));
        material.insert(material.end(), hwid.begin(), hwid.end());

        {
            std::vector<uint8_t> m = material;
            m.push_back('E'); m.push_back('N'); m.push_back('C');
            Sha256(m.data(), m.size(), encKey);
        }
        {
            std::vector<uint8_t> m = material;
            m.push_back('M'); m.push_back('A'); m.push_back('C');
            Sha256(m.data(), m.size(), macKey);
        }

        secure_zero(material.data(), material.size());
    }

    // ═══════════════════════════════════════════════════════════════
    //  ZLIB
    // ═══════════════════════════════════════════════════════════════
    static bool ZlibCompress(const std::string& in, std::vector<uint8_t>& out) {
        uLongf bound = compressBound((uLong)in.size());
        out.resize(bound);
        uLongf outLen = bound;
        int r = compress2(out.data(), &outLen,
            (const Bytef*)in.data(), (uLong)in.size(), 9);
        if (r != Z_OK) { out.clear(); return false; }
        out.resize(outLen);
        return true;
    }

    static bool ZlibDecompress(const std::vector<uint8_t>& in, std::string& out) {
        if (in.empty()) return false;
        uLongf outLen = 8192;
        for (int tries = 0; tries < 12; ++tries) {
            out.resize(outLen);
            int r = uncompress((Bytef*)out.data(), &outLen,
                (const Bytef*)in.data(), (uLong)in.size());
            if (r == Z_OK) { out.resize(outLen); return true; }
            if (r != Z_BUF_ERROR) { out.clear(); return false; }
            outLen *= 2;
            if (outLen > 64 * 1024 * 1024) break;
        }
        out.clear();
        return false;
    }

    // ═══════════════════════════════════════════════════════════════
    //  PACK
    // ═══════════════════════════════════════════════════════════════
    std::vector<uint8_t> Pack(const std::string& jsonStr,
        bool encrypt, bool compress, bool hwidLock)
    {
        std::vector<uint8_t> result;
        if (jsonStr.empty()) return result;

        std::vector<uint8_t> payload;
        if (compress) {
            if (!ZlibCompress(jsonStr, payload)) return {};
        }
        else {
            payload.assign(jsonStr.begin(), jsonStr.end());
        }

        Header hdr = {};
        hdr.sig0 = SIG0;
        hdr.sig1 = SIG1;
        hdr.version = FORMAT_VERSION;
        hdr.flags = 0;
        if (encrypt)  hdr.flags |= FLAG_ENCRYPTED;
        if (compress) hdr.flags |= FLAG_COMPRESSED;
        if (hwidLock) hdr.flags |= FLAG_HWID_LOCK;

        std::random_device rd;
        std::mt19937 gen(rd());
        hdr.seed = gen();
        for (int i = 0; i < 12; ++i)
            hdr.nonce[i] = (uint8_t)(gen() & 0xFF);

        hdr.payloadSize = (uint32_t)payload.size();

        uint8_t encKey[32] = {}, macKey[32] = {};
        DeriveKeys(hdr.seed, hwidLock, encKey, macKey);

        if (!HmacSha256(macKey, 32, payload.data(), payload.size(), hdr.hmac))
            return {};

        if (encrypt) {
            chacha20_xor(payload.data(), payload.size(),
                encKey, hdr.nonce, 1);
        }

        result.resize(sizeof(Header) + payload.size());
        memcpy(result.data(), &hdr, sizeof(Header));
        memcpy(result.data() + sizeof(Header), payload.data(), payload.size());

        secure_zero(encKey, 32);
        secure_zero(macKey, 32);
        return result;
    }

    // ═══════════════════════════════════════════════════════════════
    //  UNPACK
    // ═══════════════════════════════════════════════════════════════
    std::string Unpack(const std::vector<uint8_t>& blob, std::string* outError) {
        auto fail = [&](const char* msg) -> std::string {
            if (outError) *outError = msg;
            return "";
            };

        if (blob.size() < sizeof(Header)) return fail("File too small");
        if (blob.size() > 64 * 1024 * 1024) return fail("File too large");

        Header hdr;
        memcpy(&hdr, blob.data(), sizeof(Header));

        if (hdr.sig0 != SIG0 || hdr.sig1 != SIG1)
            return fail("Invalid signature");
        if (hdr.version != FORMAT_VERSION)
            return fail("Unsupported format version (need v3)");
        if (blob.size() < sizeof(Header) + hdr.payloadSize)
            return fail("Truncated file");

        std::vector<uint8_t> payload(blob.begin() + sizeof(Header),
            blob.begin() + sizeof(Header) + hdr.payloadSize);

        bool useHwid = (hdr.flags & FLAG_HWID_LOCK) != 0;
        uint8_t encKey[32] = {}, macKey[32] = {};
        DeriveKeys(hdr.seed, useHwid, encKey, macKey);

        if (hdr.flags & FLAG_ENCRYPTED) {
            chacha20_xor(payload.data(), payload.size(),
                encKey, hdr.nonce, 1);
        }

        uint8_t check[32] = {};
        if (!HmacSha256(macKey, 32, payload.data(), payload.size(), check))
            return fail("HMAC compute failed");

        uint8_t diff = 0;
        for (int i = 0; i < 32; ++i) diff |= (hdr.hmac[i] ^ check[i]);
        if (diff != 0) {
            if (hdr.flags & FLAG_HWID_LOCK)
                return fail("HWID mismatch or file tampered");
            return fail("HMAC mismatch — file corrupted or tampered");
        }

        std::string result;
        if (hdr.flags & FLAG_COMPRESSED) {
            if (!ZlibDecompress(payload, result))
                return fail("Decompression failed");
        }
        else {
            result.assign(payload.begin(), payload.end());
        }

        secure_zero(encKey, 32);
        secure_zero(macKey, 32);

        if (outError) outError->clear();
        return result;
    }

    // ═══════════════════════════════════════════════════════════════
    //  FILE I/O
    // ═══════════════════════════════════════════════════════════════
    bool SaveToFile(const std::string& path, const std::string& jsonStr,
        bool encrypt, bool compress, bool hwidLock)
    {
        auto blob = Pack(jsonStr, encrypt, compress, hwidLock);
        if (blob.empty()) { Log("[Kroshik] Pack failed"); return false; }

        std::ofstream f(path, std::ios::binary);
        if (!f) { Log("[Kroshik] Cannot open for write"); return false; }
        f.write((const char*)blob.data(), blob.size());
        f.close();

        char buf[256];
        snprintf(buf, sizeof(buf),
            "[Kroshik] Saved: %s (%zu bytes, flags=0x%X)",
            path.c_str(), blob.size(), ((Header*)blob.data())->flags);
        Log(buf);
        return true;
    }

    bool LoadFromFile(const std::string& path, std::string& outJson,
        std::string* outError)
    {
        std::ifstream f(path, std::ios::binary);
        if (!f) {
            if (outError) *outError = "Cannot open file";
            return false;
        }

        f.seekg(0, std::ios::end);
        size_t size = (size_t)f.tellg();
        f.seekg(0, std::ios::beg);

        if (size < sizeof(Header) || size > 64 * 1024 * 1024) {
            if (outError) *outError = "Invalid file size";
            return false;
        }

        std::vector<uint8_t> blob(size);
        f.read((char*)blob.data(), size);
        f.close();

        outJson = Unpack(blob, outError);
        return !outJson.empty();
    }

    // ═══════════════════════════════════════════════════════════════
    //  INSPECT
    // ═══════════════════════════════════════════════════════════════
    bool IsKroshikFile(const std::string& path) {
        return Inspect(path).valid;
    }

    FileInfo Inspect(const std::string& path) {
        FileInfo info;
        std::ifstream f(path, std::ios::binary);
        if (!f) { info.error = "Cannot open"; return info; }

        Header hdr;
        f.read((char*)&hdr, sizeof(Header));
        if (f.gcount() != sizeof(Header)) { info.error = "Too small"; return info; }
        if (hdr.sig0 != SIG0 || hdr.sig1 != SIG1) {
            info.error = "Not a v3 config";
            return info;
        }
        if (hdr.version != FORMAT_VERSION) {
            info.error = "Unsupported version";
            return info;
        }

        info.valid = true;
        info.version = hdr.version;
        info.flags = hdr.flags;
        info.payloadSize = hdr.payloadSize;
        info.encrypted = (hdr.flags & FLAG_ENCRYPTED) != 0;
        info.compressed = (hdr.flags & FLAG_COMPRESSED) != 0;
        info.hwidLocked = (hdr.flags & FLAG_HWID_LOCK) != 0;
        return info;
    }

} // namespace KroshikFormat