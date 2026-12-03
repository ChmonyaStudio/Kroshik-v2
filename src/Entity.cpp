// Entity.cpp
#include "Entity.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Vector.h"
#include "Memory.h"

#include <Windows.h>
#include <cmath>
#include <cstdint>
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdarg>

extern void Log(const char* text);

static void L(const char* fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Log(buf);
}

// Дешёвая проверка — без VirtualQuery
static inline bool IsPtr(uintptr_t p) {
    return p >= 0x10000ull && p <= 0x00007FFFFFFFFFFFull;
}

template<typename T>
static inline T RD(uintptr_t a, T def = T{}) {
    if (!IsPtr(a)) return def;
    __try { return *reinterpret_cast<const T*>(a); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return def; }
}
static inline uintptr_t RDp(uintptr_t a) {
    return RD<uintptr_t>(a, 0);
}

static uintptr_t ClientBase() {
    static uintptr_t c = 0;
    if (!c) c = (uintptr_t)GetModuleHandleA("client.dll");
    return c;
}
static uintptr_t GetEntityList() {
    uintptr_t client = ClientBase();
    if (!client) return 0;
    return RDp(client + cs2_dumper::offsets::client_dll::dwEntityList);
}

static uintptr_t ResolveHandle(uintptr_t entityList, int32_t handle) {
    if (!IsPtr(entityList) || !handle || handle == -1) return 0;
    using namespace OffsetsEx;
    int index = handle & 0x7FFF;
    int chunkIdx = index / EntityList::IDENT_PER_CHUNK;
    int inChunk  = index % EntityList::IDENT_PER_CHUNK;
    if (chunkIdx < 0 || chunkIdx >= EntityList::MAX_CHUNKS) return 0;
    uintptr_t chunk = RDp(entityList + EntityList::LIST_OFFSET + 8ull * chunkIdx);
    if (!IsPtr(chunk)) return 0;
    return RDp(chunk + EntityList::IDENTITY_SIZE * inChunk + EntityList::IDENTITY_ENTITY);
}

static uintptr_t GetSceneNode(uintptr_t pawn) {
    if (!IsPtr(pawn)) return 0;
    uintptr_t sn = RDp(pawn + OffsetsEx::BaseEntity::m_pGameSceneNode);
    return IsPtr(sn) ? sn : 0;
}

// ── ModelState chain (cached per pawn per frame stamp) ───────────
static uint32_t g_frameStamp = 1;

void Entity_NotifyFrame() { // optional: call once from ESP::Render
    ++g_frameStamp;
    if (g_frameStamp == 0) g_frameStamp = 1;
}

struct MsCache {
    uintptr_t pawn = 0;
    uintptr_t ms = 0;
    uint32_t  stamp = 0;
    float     mtw[12]{};
    bool      mtwOk = false;
};
static MsCache s_ms[48];

static uintptr_t GetModelStateCached(uintptr_t pawn) {
    for (auto& e : s_ms) {
        if (e.pawn == pawn && e.stamp == g_frameStamp && IsPtr(e.ms))
            return e.ms;
    }
    uintptr_t sn = GetSceneNode(pawn);
    if (!sn) return 0;
    uintptr_t skel = RDp(sn + OffsetsEx::SkeletonInstance::m_pSkeletonInstance);
    if (!IsPtr(skel)) return 0;
    uintptr_t ms = RDp(skel + OffsetsEx::ModelState::m_modelState);
    if (!IsPtr(ms)) return 0;

    for (auto& e : s_ms) {
        if (e.pawn == 0 || e.stamp != g_frameStamp) {
            e.pawn = pawn; e.ms = ms; e.stamp = g_frameStamp; e.mtwOk = false;
            break;
        }
    }
    return ms;
}

static bool GetModelToWorld(uintptr_t pawn, float* out12) {
    for (auto& e : s_ms) {
        if (e.pawn == pawn && e.stamp == g_frameStamp && e.mtwOk) {
            memcpy(out12, e.mtw, 12 * sizeof(float));
            return true;
        }
    }
    uintptr_t ms = GetModelStateCached(pawn);
    if (!ms) return false;
    float m[12]{};
    __try {
        memcpy(m, (const void*)(ms + OffsetsEx::ModelState::m_modelToWorld), sizeof(m));
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }

    float sum = 0.f;
    for (int i = 0; i < 12; ++i) {
        if (!std::isfinite(m[i])) return false;
        sum += fabsf(m[i]);
    }
    if (sum < 0.5f) return false;

    for (auto& e : s_ms) {
        if (e.pawn == pawn && e.stamp == g_frameStamp) {
            memcpy(e.mtw, m, sizeof(m));
            e.mtwOk = true;
            break;
        }
    }
    memcpy(out12, m, sizeof(m));
    return true;
}

// ── Bones ────────────────────────────────────────────────────────
static uintptr_t s_boneOff = 0;
static DWORD     s_boneValidateAt = 0;

static bool ValidateBoneArray(uintptr_t ms, uintptr_t arrOff) {
    if (!IsPtr(ms)) return false;
    const uintptr_t stride = 0x20;
    const uintptr_t posOff = OffsetsEx::ModelState::BONE_POS_OFFSET;
    __try {
        for (int i = 0; i < 3; ++i) {
            float fx = *(float*)(ms + arrOff + i * stride + posOff + 0);
            float fy = *(float*)(ms + arrOff + i * stride + posOff + 4);
            float fz = *(float*)(ms + arrOff + i * stride + posOff + 8);
            if (!std::isfinite(fx) || !std::isfinite(fy) || !std::isfinite(fz)) return false;
            if (fabsf(fx) > 500.f || fabsf(fy) > 500.f || fabsf(fz) > 500.f) return false;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return true;
}

uintptr_t Get::GetBoneArray(intptr_t pawn, int& outNumBones) {
    outNumBones = 0;
    if (!pawn) return 0;
    uintptr_t up = (uintptr_t)pawn;
    uintptr_t ms = GetModelStateCached(up);
    if (!ms) return 0;

    uintptr_t off = s_boneOff;
    DWORD now = GetTickCount();
    if (!off) {
        using namespace OffsetsEx::ModelState;
        for (int i = 0; i < m_boneArrayCandidateCount; ++i) {
            if (ValidateBoneArray(ms, m_boneArrayCandidates[i])) {
                off = m_boneArrayCandidates[i];
                s_boneOff = off;
                s_boneValidateAt = now + 1000;
                L("[BONES] m_boneArray=0x%llX", (unsigned long long)off);
                break;
            }
        }
        if (!off) return 0;
    } else if (now >= s_boneValidateAt) {
        s_boneValidateAt = now + 1000;
        if (!ValidateBoneArray(ms, off)) {
            s_boneOff = 0;
            return 0;
        }
    }

    int n = RD<int>(ms + 0x1C0, 128);
    if (n < 20 || n > 256) n = 128;
    outNumBones = n;
    return ms + off;
}

int Get::BonePositions(intptr_t pawn, const int32_t* indices, Vector3* out, int count) {
    if (!pawn || !indices || !out || count <= 0) return 0;

    float m[12]{};
    if (!GetModelToWorld((uintptr_t)pawn, m)) return 0;

    int numBones = 0;
    uintptr_t boneArray = GetBoneArray(pawn, numBones);
    if (!IsPtr(boneArray) || numBones <= 0) return 0;

    const uintptr_t stride = 0x20;
    const uintptr_t posOff = OffsetsEx::ModelState::BONE_POS_OFFSET;
    int got = 0;

    for (int k = 0; k < count; ++k) {
        out[k] = {};
        int bi = indices[k];
        if (bi < 0 || bi >= numBones) continue;
        uintptr_t addr = boneArray + (uintptr_t)bi * stride + posOff;
        Vector3 local = RD<Vector3>(addr, {});
        if (!std::isfinite(local.x) || !std::isfinite(local.y) || !std::isfinite(local.z))
            continue;
        Vector3 world = {
            m[0]*local.x + m[1]*local.y + m[2]*local.z + m[3],
            m[4]*local.x + m[5]*local.y + m[6]*local.z + m[7],
            m[8]*local.x + m[9]*local.y + m[10]*local.z + m[11]
        };
        if (!std::isfinite(world.x) || !std::isfinite(world.y) || !std::isfinite(world.z))
            continue;
        if (fabsf(world.x) > 1e5f || fabsf(world.y) > 1e5f || fabsf(world.z) > 1e5f)
            continue;
        out[k] = world;
        ++got;
    }
    return got;
}

// ── UTF-8 names ──────────────────────────────────────────────────
static bool IsValidUtf8(const char* s, size_t n) {
    if (!s) return false;
    size_t i = 0;
    while (i < n) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x80) { ++i; continue; }
        int len = 0;
        if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        else return false;
        if (i + len > n) return false;
        for (int j = 1; j < len; ++j)
            if (((unsigned char)s[i + j] & 0xC0) != 0x80) return false;
        i += len;
    }
    return true;
}

static std::string ToUTF8(const std::string& str) {
    if (str.empty()) return str;
    if (IsValidUtf8(str.c_str(), str.size())) return str;
    int nw = MultiByteToWideChar(CP_ACP, 0, str.c_str(), (int)str.size(), nullptr, 0);
    if (nw <= 0) return str;
    std::wstring w(nw, L'\0');
    MultiByteToWideChar(CP_ACP, 0, str.c_str(), (int)str.size(), &w[0], nw);
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), nw, nullptr, 0, nullptr, nullptr);
    if (n <= 0) return str;
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), nw, &out[0], n, nullptr, nullptr);
    return out;
}

static bool ReadCString(uintptr_t addr, char* buf, size_t maxLen) {
    if (!IsPtr(addr) || !buf || maxLen < 2) return false;
    __try {
        for (size_t i = 0; i < maxLen - 1; ++i) {
            char c = *(char*)(addr + i);
            buf[i] = c;
            if (c == 0) return true;
        }
        buf[maxLen - 1] = 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ── GETTERS ──────────────────────────────────────────────────────
intptr_t Get::PlayerPawnAddress(intptr_t controller) {
    if (!controller) return 0;
    int32_t handle = RD<int32_t>((uintptr_t)controller + OffsetsEx::PlayerController::m_hPlayerPawn, 0);
    if (!handle || handle == -1) return 0;
    uintptr_t el = GetEntityList();
    if (!el) return 0;
    return (intptr_t)ResolveHandle(el, handle);
}

bool Get::PawnAlive(intptr_t pawn) {
    if (!pawn) return false;
    return RD<uint8_t>((uintptr_t)pawn + OffsetsEx::BaseEntity::m_lifeState, 1) == 0;
}
bool Get::PlayerAlive(intptr_t pawn) {
    if (!pawn) return false;
    int hp = RD<int>((uintptr_t)pawn + OffsetsEx::BaseEntity::m_iHealth, 0);
    return hp > 0 && hp <= 1000 && PawnAlive(pawn);
}
int Get::PlayerTeam(intptr_t pawn) {
    if (!pawn) return 0;
    int t = (int)RD<uint8_t>((uintptr_t)pawn + OffsetsEx::BaseEntity::m_iTeamNum, 0);
    return (t == 2 || t == 3) ? t : 0;
}
int Get::PlayerHealth(intptr_t pawn) {
    if (!pawn) return 0;
    int hp = RD<int>((uintptr_t)pawn + OffsetsEx::BaseEntity::m_iHealth, 0);
    return (hp < 0 || hp > 1000) ? 0 : hp;
}
int Get::PlayerArmor(intptr_t pawn) {
    if (!pawn) return 0;
    int a = RD<int>((uintptr_t)pawn + OffsetsEx::States::m_ArmorValue, 0);
    return (a < 0 || a > 200) ? 0 : a;
}

Vector3 Get::PlayerPos(intptr_t pawn) {
    if (!pawn) return {};
    uintptr_t sn = GetSceneNode((uintptr_t)pawn);
    if (sn) {
        Vector3 pos = RD<Vector3>(sn + OffsetsEx::BaseEntity::m_vecAbsOrigin, {});
        if (std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z)
            && fabsf(pos.x) < 1e5f && fabsf(pos.y) < 1e5f
            && !(pos.x == 0.f && pos.y == 0.f && pos.z == 0.f))
            return pos;
    }
    Vector3 fb = RD<Vector3>((uintptr_t)pawn + OffsetsEx::BasePlayerPawn::m_vOldOrigin, {});
    if (std::isfinite(fb.x) && std::isfinite(fb.y) && fabsf(fb.x) < 1e5f
        && !(fb.x == 0.f && fb.y == 0.f))
        return fb;
    return {};
}

Vector3 Get::PlayerEyePos(intptr_t pawn) {
    Vector3 pos = PlayerPos(pawn);
    if (pos.IsZero()) return {};
    float z = RD<float>((uintptr_t)pawn + OffsetsEx::BaseEntity::m_vecViewOffset + 8, 64.f);
    if (!std::isfinite(z) || z < 32.f || z > 90.f) z = 64.f;
    pos.z += z;
    return pos;
}

// ★ По умолчанию БЕЗ костей — origin + viewOffset. Кости только через BonePos*
Vector3 Get::PlayerHeadPos(intptr_t pawn) {
    Vector3 e = PlayerEyePos(pawn);
    if (!e.IsZero()) { e.z += 4.f; return e; }
    return {};
}

Vector3 Get::BonePos(intptr_t pawn, int32_t boneIndex) {
    Vector3 out{};
    BonePosEx(pawn, boneIndex, out);
    return out;
}
bool Get::BonePosEx(intptr_t pawn, int32_t boneIndex, Vector3& out) {
    out = {};
    if (!pawn || boneIndex < 0 || boneIndex > 200) return false;
    return BonePositions(pawn, &boneIndex, &out, 1) == 1 && !out.IsZero();
}

bool Get::IsDormant(intptr_t pawn) {
    if (!pawn) return true;
    uintptr_t sn = GetSceneNode((uintptr_t)pawn);
    if (!sn) return true;
    return RD<uint8_t>(sn + 0xED, 1) != 0;
}
bool Get::IsVisible(intptr_t pawn, int localSlot) {
    if (!pawn) return false;
    uintptr_t ss = (uintptr_t)pawn + OffsetsEx::CSPlayerPawn::m_entitySpottedState;
    if (RD<bool>(ss + OffsetsEx::EntitySpottedState::m_bSpotted, false)) return true;
    if (localSlot < 0 || localSlot > 63) return false;
    int word = localSlot / 32, bit = localSlot % 32;
    uint32_t mask = RD<uint32_t>(
        ss + OffsetsEx::EntitySpottedState::m_bSpottedByMask + (uintptr_t)word * 4, 0);
    return (mask & (1u << bit)) != 0;
}

std::string Get::PlayerName(intptr_t controller) {
    if (!controller) return "Unknown";
    uintptr_t strPtr = RDp((uintptr_t)controller + OffsetsEx::PlayerController::m_sSanitizedPlayerName);
    char buf[128]{};
    if (IsPtr(strPtr) && ReadCString(strPtr, buf, sizeof(buf))) {
        std::string s(buf);
        if (!s.empty() && s.size() < 64) return ToUTF8(s);
    }
    if (ReadCString((uintptr_t)controller + 0x6FC, buf, sizeof(buf))) {
        std::string s(buf);
        if (!s.empty() && s.size() < 64) return ToUTF8(s);
    }
    return "Unknown";
}

Vector3 Get::WindowSize() {
    return { ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y, 0 };
}
Vector3 Get::LastCameraPos(intptr_t pawn) {
    if (!pawn) return {};
    return RD<Vector3>((uintptr_t)pawn + OffsetsEx::BasePlayerPawn::m_vOldOrigin, {});
}

bool Get::IsLocalSpectating(intptr_t /*localPawn*/, intptr_t localController) {
    if (!localController) return false;
    uint8_t mode = RD<uint8_t>((uintptr_t)localController + OffsetsEx::ObserverServices::m_iObserverMode, 0);
    return mode != 0;
}
Vector3 Get::SpectatedPos(intptr_t localController) {
    if (!localController) return {};
    int32_t h = RD<int32_t>((uintptr_t)localController + OffsetsEx::PlayerController::m_hPlayerPawn, 0);
    if (!h || h == -1) return {};
    uintptr_t el = GetEntityList();
    if (!el) return {};
    uintptr_t pawn = ResolveHandle(el, h);
    if (!IsPtr(pawn)) return {};
    return PlayerPos((intptr_t)pawn);
}

void Set::RadarHack(intptr_t pawn) {
    if (!pawn) return;
    uintptr_t ss = (uintptr_t)pawn + OffsetsEx::CSPlayerPawn::m_entitySpottedState;
    __try {
        *(bool*)(ss + OffsetsEx::EntitySpottedState::m_bSpotted) = true;
        *(uint32_t*)(ss + OffsetsEx::EntitySpottedState::m_bSpottedByMask + 0) = 0xFFFFFFFFu;
        *(uint32_t*)(ss + OffsetsEx::EntitySpottedState::m_bSpottedByMask + 4) = 0xFFFFFFFFu;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void Set::GlowHack(intptr_t pawn, uint32_t rgbaOverride, int glowType, int range) {
    if (!pawn) return;
    using namespace OffsetsEx;
    uintptr_t glowBase = (uintptr_t)pawn + Glow::m_Glow;
    __try {
        *(uint32_t*)(glowBase + GlowProperty::m_glowColorOverride) = rgbaOverride;
        *(int*)(glowBase + GlowProperty::m_iGlowType) = glowType;
        *(int*)(glowBase + GlowProperty::m_nGlowRange) = range;
        *(int*)(glowBase + GlowProperty::m_nGlowRangeMin) = 0;
        *(bool*)(glowBase + GlowProperty::m_bGlowing) = true;
        *(bool*)(glowBase + GlowProperty::m_bEligibleForScreenHighlight) = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void Set::GlowDisable(intptr_t pawn) {
    if (!pawn) return;
    using namespace OffsetsEx;
    uintptr_t glowBase = (uintptr_t)pawn + Glow::m_Glow;
    __try {
        *(uint32_t*)(glowBase + GlowProperty::m_glowColorOverride) = 0;
        *(int*)(glowBase + GlowProperty::m_iGlowType) = 0;
        *(bool*)(glowBase + GlowProperty::m_bGlowing) = false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
