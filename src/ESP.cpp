// ESP.cpp
#include "ESP.h"
#include "Menu.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Entity.h"
#include "Vector.h"
#include "IconCache.h"
#include "imgui/imgui.h"

#include <Windows.h>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <unordered_map>
#include <mutex>

extern void Log(const char* text);
namespace off = cs2_dumper::offsets::client_dll;

namespace ESP {
using namespace OffsetsEx;

static void L(const char* fmt, ...) {
    char b[512]; va_list ap; va_start(ap, fmt);
    vsnprintf(b, sizeof(b), fmt, ap); va_end(ap); Log(b);
}

static uintptr_t ClientBase() {
    static uintptr_t c = 0;
    if (!c) c = (uintptr_t)GetModuleHandleA("client.dll");
    return c;
}
static inline bool IsPtr(uintptr_t p) {
    return p >= 0x10000ull && p <= 0x00007FFFFFFFFFFFull;
}
template <typename T>
static inline T RR(uintptr_t a, T def = T{}) {
    if (!IsPtr(a)) return def;
    __try { return *reinterpret_cast<T*>(a); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return def; }
}
static float Clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// ── avatars ──────────────────────────────────────────────────────
static std::unordered_map<uint64_t, ImTextureID> g_avatars;
static std::mutex g_avatarMtx;

void SetAvatarTexture(uint64_t steamID, ImTextureID tex) {
    std::lock_guard<std::mutex> lk(g_avatarMtx);
    if (tex) g_avatars[steamID] = tex;
    else g_avatars.erase(steamID);
}
void ClearAvatarTextures() {
    std::lock_guard<std::mutex> lk(g_avatarMtx);
    g_avatars.clear();
}
static ImTextureID FindAvatar(uint64_t id) {
    if (!id) return 0;
    std::lock_guard<std::mutex> lk(g_avatarMtx);
    auto it = g_avatars.find(id);
    return it == g_avatars.end() ? 0 : it->second;
}

// ── cache ────────────────────────────────────────────────────────
struct Cache {
    uintptr_t client = 0, el = 0, localPawn = 0, localCtl = 0;
    int team = 0, slot = -1;
    bool spectating = false;
    DWORD lastHeavy = 0;
} static g;

struct InvItem { int def; const char* icon; int cat; };

struct Ply {
    uintptr_t pawn = 0, ctl = 0;
    uint64_t  steam = 0;
    char      name[64]{};
    int       hp = 0, armor = 0, wdef = 0, clip = 0, res = 0, slot = -1;
    uint8_t   team = 0;
    bool      vis = false, reload = false, bot = false, alive = false;
    float     dist = 0.f;
    Vector3   feet{}, head{};
    DWORD     slowTick = 0;
    bool      cHelmet = false, cKit = false, cScoped = false;
    bool      cDefusing = false, cFlashed = false;
    InvItem   inv[8]{};
    int       invN = 0, invActive = 0;
};
static Ply g_pl[64];
static int  g_n = 0;

static uintptr_t Ent(int idx) {
    if (!IsPtr(g.el) || idx <= 0 || idx > 0x7FFF) return 0;
    __try {
        uintptr_t list = g.el + EntityList::LIST_OFFSET;
        int ci = idx / EntityList::IDENT_PER_CHUNK;
        int ii = idx % EntityList::IDENT_PER_CHUNK;
        if (ci < 0 || ci >= EntityList::MAX_CHUNKS) return 0;
        uintptr_t ch = *(uintptr_t*)(list + 8ull * ci);
        if (!IsPtr(ch)) return 0;
        return *(uintptr_t*)(ch + EntityList::IDENTITY_SIZE * ii + EntityList::IDENTITY_ENTITY);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
static int HIdx(uint32_t h) {
    if (!h || h == 0xFFFFFFFFu) return -1;
    int i = (int)(h & 0x7FFF);
    return i > 0 ? i : -1;
}

// ── weapons ──────────────────────────────────────────────────────
struct WI { const char* name; const char* icon; int cat; };
static WI WInfo(uint16_t id) {
    switch (id) {
    case 1: return {"Deagle","deagle",1}; case 2: return {"Elite","elite",1};
    case 3: return {"FiveSeven","fiveseven",1}; case 4: return {"Glock","glock",1};
    case 7: return {"AK-47","ak47",3}; case 8: return {"AUG","aug",3};
    case 9: return {"AWP","awp",4}; case 10: return {"FAMAS","famas",3};
    case 11: return {"G3SG1","g3sg1",4}; case 13: return {"Galil","galilar",3};
    case 14: return {"M249","m249",6}; case 16: return {"M4A4","m4a1",3};
    case 17: return {"MAC-10","mac10",2}; case 19: return {"P90","p90",2};
    case 23: return {"MP5","mp5sd",2}; case 24: return {"UMP","ump45",2};
    case 25: return {"XM1014","xm1014",5}; case 26: return {"Bizon","bizon",2};
    case 27: return {"MAG-7","mag7",5}; case 28: return {"Negev","negev",6};
    case 29: return {"Sawed","sawedoff",5}; case 30: return {"Tec-9","tec9",1};
    case 31: return {"Zeus","taser",10}; case 32: return {"P2000","p2000",1};
    case 33: return {"MP7","mp7",2}; case 34: return {"MP9","mp9",2};
    case 35: return {"Nova","nova",5}; case 36: return {"P250","p250",1};
    case 38: return {"SCAR","scar20",4}; case 39: return {"SG553","sg556",3};
    case 40: return {"SSG08","ssg08",4};
    case 43: return {"Flash","flashbang",8}; case 44: return {"HE","hegrenade",8};
    case 45: return {"Smoke","smokegrenade",8}; case 46: return {"Molly","molotov",8};
    case 47: return {"Decoy","decoy",8}; case 48: return {"Inc","incgrenade",8};
    case 49: return {"C4","c4",9};
    case 60: return {"M4A1-S","m4a1_silencer",3}; case 61: return {"USP-S","usp_silencer",1};
    case 63: return {"CZ75","cz75a",1}; case 64: return {"R8","revolver",1};
    default: return {nullptr,nullptr,0};
    }
}

static void ReadWeapon(uintptr_t pawn, Ply& p) {
    p.wdef = 0; p.clip = 0; p.res = 0; p.reload = false;
    __try {
        uintptr_t ws = RR<uintptr_t>(pawn + BasePlayerPawn::m_pWeaponServices, 0);
        if (!IsPtr(ws)) return;
        int wi = HIdx(RR<uint32_t>(ws + PlayerWeaponServices::m_hActiveWeapon, 0));
        if (wi <= 0) return;
        uintptr_t w = Ent(wi);
        if (!IsPtr(w)) return;
        p.clip = RR<int>(w + Weapon::m_iClip1, 0);
        if (p.clip < 0 || p.clip > 500) p.clip = 0;
        uintptr_t rp = RR<uintptr_t>(w + Weapon::m_pReserveAmmo, 0);
        int r = IsPtr(rp) ? RR<int>(rp, 0) : 0;
        p.res = (r >= 0 && r <= 999) ? r : 0;
        uintptr_t item = w + Weapon::m_AttributeManager + Weapon::m_Item;
        int def = RR<uint16_t>(item + Weapon::m_iItemDefIndex, 0);
        if (def > 0 && def < 1000) p.wdef = def;
        p.reload = RR<bool>(w + WeaponMods::m_bInReload, false);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

static int ReadInv(uintptr_t pawn, InvItem* out, int maxN, int& active) {
    int n = 0; active = 0;
    __try {
        uintptr_t ws = RR<uintptr_t>(pawn + BasePlayerPawn::m_pWeaponServices, 0);
        if (!IsPtr(ws)) return 0;
        int ai = HIdx(RR<uint32_t>(ws + PlayerWeaponServices::m_hActiveWeapon, 0));
        if (ai > 0) {
            uintptr_t w = Ent(ai);
            if (IsPtr(w)) {
                uintptr_t item = w + Weapon::m_AttributeManager + Weapon::m_Item;
                active = RR<uint16_t>(item + Weapon::m_iItemDefIndex, 0);
            }
        }
        uintptr_t arr = ws + PlayerWeaponServices::m_hMyWeapons;
        for (int i = 0; i < 32 && n < maxN; ++i) {
            int idx = HIdx(RR<uint32_t>(arr + i * 4, 0));
            if (idx <= 0) continue;
            uintptr_t w = Ent(idx);
            if (!IsPtr(w)) continue;
            uintptr_t item = w + Weapon::m_AttributeManager + Weapon::m_Item;
            int def = RR<uint16_t>(item + Weapon::m_iItemDefIndex, 0);
            WI wi = WInfo((uint16_t)def);
            if (!wi.icon) continue;
            if (wi.cat != 8 && wi.cat != 9 && def != active) continue;
            out[n++] = { def, wi.icon, wi.cat };
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return n;
}

static void ReadStates(uintptr_t pawn, Ply& p) {
    __try {
        p.cScoped   = RR<bool>(pawn + States::m_bIsScoped, false);
        p.cDefusing = RR<bool>(pawn + States::m_bIsDefusing, false);
        p.cFlashed  = RR<float>(pawn + States::m_flFlashDuration, 0.f) > 0.1f;
        uintptr_t it = RR<uintptr_t>(pawn + BasePlayerPawn::m_pItemServices, 0);
        if (IsPtr(it)) {
            p.cHelmet = RR<bool>(it + ItemServices::m_bHasHelmet, false);
            p.cKit    = RR<bool>(it + ItemServices::m_bHasDefuser, false);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

static void ApplyGlow(uintptr_t pawn, bool enemy, bool vis) {
    if (!Menu::ESP::Glow) return;
    if (!Menu::ESP::GlowForceAll) {
        if (vis && !Menu::ESP::GlowOnVisible) return;
        if (!vis && !Menu::ESP::GlowOnOccluded) return;
    }
    if (!enemy && Menu::ESP::TeamCheck) return;
    __try {
        uintptr_t gp = pawn + BaseModelEntity::m_Glow;
        int type = (Menu::ESP::GlowStyle == 1) ? 1 : (Menu::ESP::GlowStyle == 2 ? 2 : 3);
        *(int*)(gp + GlowProperty::m_iGlowType) = type;
        *(int*)(gp + GlowProperty::m_nGlowRange) =
            Menu::ESP::GlowThroughWalls ? 99999 : Menu::ESP::GlowRange;
        *(int*)(gp + GlowProperty::m_nGlowRangeMin) = Menu::ESP::GlowRangeMin;
        float br = Clampf(Menu::ESP::GlowBrightness, 0.1f, 3.f);
        float a  = Clampf(Menu::ESP::GlowAlpha, 0.f, 1.f);
        const float* src = Menu::ESP::GlowTeamColor
            ? (enemy ? Menu::ESP::ColorEnemy : Menu::ESP::ColorTeam)
            : Menu::ESP::GlowColor;
        float cr = Clampf(src[0]*br,0.f,1.f), cg = Clampf(src[1]*br,0.f,1.f), cb = Clampf(src[2]*br,0.f,1.f);
        uint8_t* c = (uint8_t*)(gp + GlowProperty::m_glowColorOverride);
        c[0]=(uint8_t)(cr*255); c[1]=(uint8_t)(cg*255); c[2]=(uint8_t)(cb*255); c[3]=(uint8_t)(a*255);
        float* f = (float*)(gp + GlowProperty::m_fGlowColor);
        f[0]=cr; f[1]=cg; f[2]=cb;
        *(bool*)(gp + GlowProperty::m_bEligibleForScreenHighlight) = true;
        *(bool*)(gp + GlowProperty::m_bGlowing) = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

// ── backtrack ────────────────────────────────────────────────────
struct BTRec { Vector3 head, feet; DWORD t; bool ok; };
static constexpr int kBT = 6;
static BTRec g_bt[64][kBT];
static int   g_btw[64]{};
static void BT_Push(int slot, const Vector3& h, const Vector3& f) {
    if (slot < 0 || slot >= 64) return;
    int w = g_btw[slot] % kBT;
    g_bt[slot][w] = { h, f, GetTickCount(), true };
    g_btw[slot] = w + 1;
}

// ── draw helpers ─────────────────────────────────────────────────
static bool ReadVM(float* o) {
    uintptr_t c = ClientBase();
    if (!c) return false;
    __try {
        memcpy(o, (void*)(c + off::dwViewMatrix), 64);
        return std::isfinite(o[0]);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool W2S(const Vector3& v, const float* m, float& sx, float& sy, float sw, float sh) {
    float w = m[12]*v.x + m[13]*v.y + m[14]*v.z + m[15];
    if (w < 0.001f) return false;
    float inv = 1.f / w;
    sx = sw*0.5f + (m[0]*v.x + m[1]*v.y + m[2]*v.z + m[3]) * inv * sw * 0.5f;
    sy = sh*0.5f - (m[4]*v.x + m[5]*v.y + m[6]*v.z + m[7]) * inv * sh * 0.5f;
    return std::isfinite(sx) && std::isfinite(sy);
}
static ImU32 Col4(const float* c, float aMul = 1.f) {
    return ImGui::ColorConvertFloat4ToU32(ImVec4(c[0], c[1], c[2], c[3] * aMul));
}
static void TextOut(ImDrawList* dl, ImFont* font, float fs, ImVec2 p, ImU32 col, const char* t) {
    if (!font || !t || !t[0]) return;
    ImU32 o = IM_COL32(0, 0, 0, 180);
    dl->AddText(font, fs, {p.x-1,p.y}, o, t);
    dl->AddText(font, fs, {p.x+1,p.y}, o, t);
    dl->AddText(font, fs, {p.x,p.y-1}, o, t);
    dl->AddText(font, fs, {p.x,p.y+1}, o, t);
    dl->AddText(font, fs, p, col, t);
}
static void DrawIcon(ImDrawList* dl, float cx, float cy, float sz, const char* key, ImU32 tint = IM_COL32(255,255,255,255)) {
    if (!key) return;
    ImTextureID tex = IconCache::Get(key, (int)sz);
    if (!tex) return;
    float h = sz * 0.5f;
    dl->AddImage(tex, {cx-h,cy-h}, {cx+h,cy+h}, {0,0}, {1,1}, tint);
}
static void DrawCorner(ImDrawList* dl, float x, float y, float w, float h, ImU32 col, float th) {
    float len = Clampf(w * 0.28f, 3.f, 14.f);
    auto seg = [&](float x1, float y1, float x2, float y2) {
        if (Menu::ESP::BoxOutline)
            dl->AddLine({x1,y1},{x2,y2}, IM_COL32(0,0,0,160), th + 1.f);
        dl->AddLine({x1,y1},{x2,y2}, col, th);
    };
    seg(x,y,x+len,y); seg(x,y,x,y+len);
    seg(x+w,y,x+w-len,y); seg(x+w,y,x+w,y+len);
    seg(x,y+h,x+len,y+h); seg(x,y+h,x,y+h-len);
    seg(x+w,y+h,x+w-len,y+h); seg(x+w,y+h,x+w,y+h-len);
}
static void DrawFullBox(ImDrawList* dl, float x, float y, float w, float h, ImU32 col, float th) {
    if (Menu::ESP::BoxOutline)
        dl->AddRect({x-1,y-1},{x+w+1,y+h+1}, IM_COL32(0,0,0,160), Menu::ESP::BoxRounding, 0, th+1.f);
    dl->AddRect({x,y},{x+w,y+h}, col, Menu::ESP::BoxRounding, 0, th);
    if (Menu::ESP::BoxFill || Menu::ESP::Filled)
        dl->AddRectFilled({x,y},{x+w,y+h},
            Col4(Menu::ESP::BoxFillColor,
                Menu::ESP::BoxFillAlpha > 0.f ? Menu::ESP::BoxFillAlpha : Menu::ESP::FillAlpha));
}
static void DrawHP(ImDrawList* dl, float x, float y, float bw, float bh, int hp) {
    hp = (int)Clampf((float)hp, 0, 100);
    float t = hp / 100.f;
    dl->AddRectFilled({x-1,y-1},{x+bw+1,y+bh+1}, IM_COL32(0,0,0,140));
    const float* hi = Menu::ESP::HealthColorFull;
    const float* lo = Menu::ESP::HealthColorLow;
    float r = lo[0]+(hi[0]-lo[0])*t, gcol = lo[1]+(hi[1]-lo[1])*t, b = lo[2]+(hi[2]-lo[2])*t;
    float f = bh * t;
    if (f > 0.4f)
        dl->AddRectFilled({x, y+bh-f},{x+bw, y+bh},
            ImGui::ColorConvertFloat4ToU32(ImVec4(r,gcol,b,Menu::ESP::HealthAlpha)));
}
static void DrawAR(ImDrawList* dl, float x, float y, float bw, float bh, int ar) {
    ar = (int)Clampf((float)ar, 0, 100);
    float t = ar / 100.f, f = bh * t;
    dl->AddRectFilled({x-1,y-1},{x+bw+1,y+bh+1}, IM_COL32(0,0,0,120));
    if (f > 0.4f)
        dl->AddRectFilled({x,y+bh-f},{x+bw,y+bh}, Col4(Menu::ESP::ArmorColor, Menu::ESP::ArmorAlpha));
}

static void DrawSkeleton(ImDrawList* dl, uintptr_t pawn, const float* vm, float sw, float sh) {
    static const int32_t idx[] = {
        6,5,4,3,2,0, 8,9,10, 13,14,15, 22,23,24, 25,26,27
    };
    static const int lines[][2] = {
        {0,1},{1,2},{2,3},{3,4},{4,5},
        {1,6},{6,7},{7,8},
        {1,9},{9,10},{10,11},
        {5,12},{12,13},{13,14},
        {5,15},{15,16},{16,17}
    };
    Vector3 pos[18]{};
    if (Get::BonePositions((intptr_t)pawn, idx, pos, 18) < 4) return;

    ImU32 col = Col4(Menu::ESP::SkeletonColor, Menu::ESP::SkeletonAlpha);
    float th = Clampf(Menu::ESP::SkeletonThickness, 0.5f, 3.f);
    for (auto& ln : lines) {
        const Vector3& a = pos[ln[0]];
        const Vector3& b = pos[ln[1]];
        if (a.IsZero() || b.IsZero()) continue;
        float sx0,sy0,sx1,sy1;
        if (!W2S(a,vm,sx0,sy0,sw,sh) || !W2S(b,vm,sx1,sy1,sw,sh)) continue;
        if (Menu::ESP::SkeletonOutline)
            dl->AddLine({sx0,sy0},{sx1,sy1}, IM_COL32(0,0,0,160), th+1.1f);
        dl->AddLine({sx0,sy0},{sx1,sy1}, col, th);
    }
}

static void DrawAvatarOrTeam(ImDrawList* dl, float cx, float cy, float sz,
    uint64_t steam, uint8_t team, bool bot)
{
    if (!bot && steam) {
        ImTextureID av = FindAvatar(steam);
        if (av) {
            float h = sz * 0.5f;
            dl->AddImage(av, {cx-h,cy-h},{cx+h,cy+h});
            dl->AddCircle({cx,cy}, h, IM_COL32(0,0,0,160), 12, 1.f);
            return;
        }
    }
    const char* ic = (team == 2) ? "t_logo" : "ct_logo";
    ImTextureID tex = IconCache::Get(ic, (int)sz);
    float h = sz * 0.5f;
    if (tex) { dl->AddImage(tex, {cx-h,cy-h},{cx+h,cy+h}); return; }
    ImU32 c = team == 2 ? IM_COL32(230,180,70,255) : IM_COL32(90,160,255,255);
    dl->AddCircleFilled({cx,cy}, h, c, 12);
}

static void DrawBacktrack(ImDrawList* dl, int slot, const float* vm, float sw, float sh) {
    if (!Menu::ESP::ChamsBacktrack || slot < 0 || slot >= 64) return;
    DWORD now = GetTickCount();
    for (int i = 0; i < kBT; ++i) {
        auto& r = g_bt[slot][i];
        if (!r.ok || now - r.t > 250) { r.ok = false; continue; }
        float a = 1.f - float(now - r.t) / 250.f;
        float sx0,sy0,sx1,sy1;
        if (!W2S(r.head,vm,sx0,sy0,sw,sh) || !W2S(r.feet,vm,sx1,sy1,sw,sh)) continue;
        float h = fabsf(sy1-sy0), w = h*0.42f, x = sx0 - w*0.5f;
        dl->AddRect({x,sy0},{x+w,sy1}, IM_COL32(255,70,70,(int)(a*70)), 0.f, 0, 1.f);
    }
}

// ── update ───────────────────────────────────────────────────────
static void UpdateCache() {
    DWORD now = GetTickCount();
    if (now - g.lastHeavy < 50) return;
    g.lastHeavy = now;

    g.client = ClientBase();
    if (!g.client) return;
    g.el        = RR<uintptr_t>(g.client + off::dwEntityList, 0);
    g.localPawn = RR<uintptr_t>(g.client + off::dwLocalPlayerPawn, 0);
    g.localCtl  = RR<uintptr_t>(g.client + off::dwLocalPlayerController, 0);
    if (!IsPtr(g.el)) g.el = 0;
    if (!IsPtr(g.localPawn)) g.localPawn = 0;
    if (!IsPtr(g.localCtl)) g.localCtl = 0;

    g.spectating = Get::IsLocalSpectating((intptr_t)g.localPawn, (intptr_t)g.localCtl);
    g.team = 0; g.slot = -1;

    if (IsPtr(g.localPawn)) {
        int t = Get::PlayerTeam((intptr_t)g.localPawn);
        if (t == 2 || t == 3) g.team = t;
    }
    if (IsPtr(g.localCtl)) {
        for (int i = 1; i <= 64; ++i)
            if (Ent(i) == g.localCtl) { g.slot = i - 1; break; }
    }
}

static void UpdatePlayers() {
    g_n = 0;
    if (!IsPtr(g.el)) return;
    if (!IsPtr(g.localPawn) && !g.spectating) return;

    Vector3 localFeet{};
    if (IsPtr(g.localPawn))
        localFeet = Get::PlayerPos((intptr_t)g.localPawn);
    else if (g.spectating)
        localFeet = Get::SpectatedPos((intptr_t)g.localCtl);

    DWORD now = GetTickCount();

    for (int i = 1; i <= 64 && g_n < 64; ++i) {
        uintptr_t ctl = Ent(i);
        if (!IsPtr(ctl) || ctl == g.localCtl) continue;
        int pi = HIdx(RR<uint32_t>(ctl + PlayerController::m_hPlayerPawn, 0));
        if (pi <= 0) continue;
        uintptr_t pawn = Ent(pi);
        if (!IsPtr(pawn) || pawn == g.localPawn) continue;

        int hp = Get::PlayerHealth((intptr_t)pawn);
        if (hp <= 0 || !Get::PawnAlive((intptr_t)pawn)) continue;
        int team = Get::PlayerTeam((intptr_t)pawn);
        if (team != 2 && team != 3) continue;

        Ply& p = g_pl[g_n];

        // preserve slow-tick fields
        DWORD slow = p.slowTick;
        bool h=p.cHelmet,k=p.cKit,sc=p.cScoped,df=p.cDefusing,fl=p.cFlashed;
        int wd=p.wdef,cl=p.clip,rs=p.res; bool rl=p.reload;
        char nameBuf[64]; memcpy(nameBuf, p.name, 64);
        InvItem invTmp[8]; int invN=p.invN, invA=p.invActive;
        if (invN > 0 && invN <= 8) memcpy(invTmp, p.inv, sizeof(InvItem)*invN);

        // fast fields only
        p.pawn = pawn;
        p.ctl = ctl;
        p.team = (uint8_t)team;
        p.slot = i - 1;
        p.hp = hp;
        p.armor = Get::PlayerArmor((intptr_t)pawn);
        p.alive = true;
        p.steam = RR<uint64_t>(ctl + PlayerController::m_steamID, 0);
        p.bot = (p.steam == 0);

        p.slowTick = slow;
        p.cHelmet=h; p.cKit=k; p.cScoped=sc; p.cDefusing=df; p.cFlashed=fl;
        p.wdef=wd; p.clip=cl; p.res=rs; p.reload=rl;
        memcpy(p.name, nameBuf, 64);
        p.invN=invN; p.invActive=invA;
        if (invN > 0 && invN <= 8) memcpy(p.inv, invTmp, sizeof(InvItem)*invN);

        // ★ origin only — NO bones
        p.feet = Get::PlayerPos((intptr_t)pawn);
        if (p.feet.IsZero()) continue;
        float zoff = RR<float>(pawn + BaseEntity::m_vecViewOffset + 8, 64.f);
        if (!std::isfinite(zoff) || zoff < 32.f || zoff > 90.f) zoff = 64.f;
        p.head = { p.feet.x, p.feet.y, p.feet.z + zoff + 6.f };

        if (!localFeet.IsZero()) {
            float dx = p.feet.x - localFeet.x;
            float dy = p.feet.y - localFeet.y;
            p.dist = sqrtf(dx*dx + dy*dy) * 0.0254f;
        } else p.dist = 0.f;

        p.vis = (g.slot >= 0) ? Get::IsVisible((intptr_t)pawn, g.slot) : true;

        // slow path ~100ms
        if (now - p.slowTick >= 100) {
            p.slowTick = now;
            if (!p.name[0]) {
                std::string nm = Get::PlayerName((intptr_t)ctl);
                strncpy_s(p.name, nm.c_str(), _TRUNCATE);
            }
            ReadWeapon(pawn, p);
            ReadStates(pawn, p);
            p.invN = ReadInv(pawn, p.inv, 8, p.invActive);
            ApplyGlow(pawn, team != g.team, p.vis);
        }

        if (Menu::ESP::ChamsBacktrack)
            BT_Push(p.slot, p.head, p.feet);

        ++g_n;
    }
}

// ── draw one ─────────────────────────────────────────────────────
static void DrawPlayer(ImDrawList* dl, Ply& p, const float* vm, float sw, float sh) {
    if (p.head.IsZero() || p.feet.IsZero()) return;

    Vector3 head = p.head, feet = p.feet;
    feet.z -= 4.f;

    float sxF,syF,sxH,syH;
    if (!W2S(feet,vm,sxF,syF,sw,sh) || !W2S(head,vm,sxH,syH,sw,sh)) return;

    float boxH = fabsf(syF - syH);
    if (boxH < 8.f || boxH > sh * 1.4f) return;
    float boxW = boxH * 0.42f;
    float x = sxH - boxW * 0.5f, y = syH;
    if (sxH < -80.f || sxH > sw + 80.f) return;

    bool enemy = (g.team == 0) || (p.team != g.team);
    const float* boxSrc = Menu::ESP::BoxSplitByTeam
        ? (enemy ? Menu::ESP::ColorEnemy : Menu::ESP::ColorTeam)
        : (p.vis ? Menu::ESP::ColorVisible : Menu::ESP::ColorOccluded);
    ImU32 boxCol = Col4(boxSrc, Menu::ESP::BoxAlpha);

    ImFont* font = ImGui::GetFont();
    float fsN = ImGui::GetFontSize() * 0.80f;
    float fsS = ImGui::GetFontSize() * 0.68f;

    if (Menu::ESP::ChamsBacktrack) DrawBacktrack(dl, p.slot, vm, sw, sh);

    // skeleton only close + enabled
    if (Menu::ESP::Skeleton && (enemy || Menu::ESP::SkeletonTeam || g.team == 0)
        && p.dist < 40.f)
        DrawSkeleton(dl, p.pawn, vm, sw, sh);

    if (Menu::ESP::Box) {
        float th = Clampf(Menu::ESP::BoxThickness, 0.8f, 3.f);
        if (Menu::ESP::BoxStyle == 1) DrawFullBox(dl, x, y, boxW, boxH, boxCol, th);
        else DrawCorner(dl, x, y, boxW, boxH, boxCol, th);
    }

    if (Menu::ESP::Health && p.hp > 0) DrawHP(dl, x - 5.f, y, 2.5f, boxH, p.hp);
    if (Menu::ESP::Armor && p.armor > 0) DrawAR(dl, x - 9.f, y, 2.f, boxH, p.armor);

    if ((Menu::ESP::Name || Menu::ESP::TeamLogo) && font) {
        float av = 12.f;
        float nameW = (Menu::ESP::Name && p.name[0]) ? font->CalcTextSizeA(fsN, FLT_MAX, 0.f, p.name).x : 0.f;
        float total = (Menu::ESP::TeamLogo ? av + 4.f : 0.f) + nameW;
        float sx = x + boxW * 0.5f - total * 0.5f;
        float cy = y - av * 0.5f - 3.f;
        if (Menu::ESP::TeamLogo) {
            DrawAvatarOrTeam(dl, sx + av * 0.5f, cy, av, p.steam, p.team, p.bot);
            sx += av + 4.f;
        }
        if (Menu::ESP::Name && p.name[0])
            TextOut(dl, font, fsN, {sx, cy - fsN * 0.5f}, Col4(Menu::ESP::NameColor, Menu::ESP::NameAlpha), p.name);
    }

    if (Menu::ESP::Distance && font) {
        char db[16]; snprintf(db, sizeof(db), "%.0fm", p.dist);
        ImVec2 ts = font->CalcTextSizeA(fsS, FLT_MAX, 0.f, db);
        TextOut(dl, font, fsS, {x + boxW - ts.x + 2.f, y - ts.y - 1.f},
            Col4(Menu::ESP::DistanceColor, Menu::ESP::DistanceAlpha), db);
    }

    if (Menu::ESP::ShowStates || Menu::ESP::Statuses) {
        const float s = 11.f;
        float rx = x + boxW + 3.f, ry = y + s * 0.5f;
        auto put = [&](bool on, const char* ic, ImU32 tint) {
            if (!on || !ic) return;
            DrawIcon(dl, rx + s * 0.5f, ry, s, ic, tint);
            ry += s + 2.f;
        };
        if (Menu::ESP::StatusHelmet && p.cHelmet) put(true, "armor_helmet", IM_COL32(170,210,255,255));
        if (Menu::ESP::StatusArmor && p.armor > 0) put(true, "armor", IM_COL32(90,160,255,255));
        if (Menu::ESP::StatusKit && p.cKit) put(true, "defuser", IM_COL32(80,230,100,255));
        if (Menu::ESP::StatusFlash && p.cFlashed) put(true, "flashbang", IM_COL32(255,230,80,255));
        if (Menu::ESP::StatusScoped && p.cScoped) put(true, "zoom_in", IM_COL32(210,210,230,255));
        if (Menu::ESP::StatusDefusing && p.cDefusing) put(true, "defuser", IM_COL32(80,255,120,255));
        if (Menu::ESP::StatusReloading && p.reload) put(true, "refresh-cw", IM_COL32(255,180,40,255));
        if (Menu::ESP::StatusBombCarrier && p.wdef == 49) put(true, "c4", IM_COL32(255,70,70,255));
        if (Menu::ESP::StatusBot && p.bot) put(true, "bot", IM_COL32(180,180,180,255));
    }

    float infoY = y + boxH + 3.f;
    const float iSz = 12.f;
    int active = p.invActive ? p.invActive : p.wdef;

    if (Menu::ESP::Weapon) {
        const char* ic = nullptr;
        for (int i = 0; i < p.invN; ++i)
            if (p.inv[i].def == active && p.inv[i].cat != 8) { ic = p.inv[i].icon; break; }
        if (!ic) ic = WInfo((uint16_t)active).icon;
        if (ic && Menu::ESP::WeaponIcon)
            DrawIcon(dl, x + boxW * 0.5f, infoY + iSz * 0.5f, iSz, ic);
        infoY += iSz + 2.f;
        if (Menu::ESP::Ammo && font) {
            WI wi = WInfo((uint16_t)active);
            if (wi.cat >= 1 && wi.cat <= 6) {
                char am[20]; snprintf(am, sizeof(am), "%d/%d", p.clip, p.res);
                ImVec2 ts = font->CalcTextSizeA(fsS, FLT_MAX, 0.f, am);
                TextOut(dl, font, fsS, {x + boxW * 0.5f - ts.x * 0.5f, infoY},
                    Col4(Menu::ESP::AmmoColor, Menu::ESP::AmmoAlpha), am);
                infoY += ts.y + 1.f;
            }
        }
    }

    {
        const char* nd[6]; int nc = 0;
        for (int i = 0; i < p.invN && nc < 6; ++i)
            if (p.inv[i].cat == 8) nd[nc++] = p.inv[i].icon;
        if (nc) {
            float total = nc * iSz + (nc - 1) * 2.f;
            float ix = x + boxW * 0.5f - total * 0.5f + iSz * 0.5f;
            for (int i = 0; i < nc; ++i) { DrawIcon(dl, ix, infoY + iSz * 0.5f, iSz, nd[i]); ix += iSz + 2.f; }
        }
    }

    if (Menu::ESP::HeadDot) {
        float r = Clampf(Menu::ESP::HeadDotSize, 1.f, 8.f);
        dl->AddCircleFilled({sxH,syH}, r, Col4(Menu::ESP::HeadDotColor, Menu::ESP::HeadDotAlpha), 10);
    }
}

// ── render / API ─────────────────────────────────────────────────
void Render() {
    Entity_NotifyFrame();
    UpdateCache();
    if (!Menu::ESP::Enabled) return;
    if (!IsPtr(g.localPawn) && !g.spectating) return;
    if (!g.spectating && IsPtr(g.localPawn) && Get::PlayerHealth((intptr_t)g.localPawn) <= 0) {
        g_n = 0; return;
    }

    UpdatePlayers();
    if (g_n <= 0) return;

    float vm[16]{};
    if (!ReadVM(vm)) return;

    ImGuiIO& io = ImGui::GetIO();
    float sw = io.DisplaySize.x, sh = io.DisplaySize.y;
    if (sw < 100.f || sh < 100.f) return;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const bool teamFilter = Menu::ESP::TeamCheck && (g.team == 2 || g.team == 3);

    for (int i = 0; i < g_n; ++i) {
        Ply& p = g_pl[i];
        if (!IsPtr(p.pawn)) continue;
        if (teamFilter && p.team == g.team) continue;
        if (Menu::ESP::VisibleOnly && !p.vis && !g.spectating) continue;
        if (!Menu::ESP::UnlimitedDistance && p.dist > Menu::ESP::MaxDistance) continue;
        DrawPlayer(dl, p, vm, sw, sh);
    }
}

void ForceRedetect() {}
void SpoofAllSpotted() {
    for (int i = 0; i < g_n; ++i)
        if (IsPtr(g_pl[i].pawn)) Set::RadarHack((intptr_t)g_pl[i].pawn);
}

int GetPlayerCount() { return g_n; }
uintptr_t GetPlayerPawn(int i) { return (i < 0 || i >= g_n) ? 0 : g_pl[i].pawn; }
uintptr_t GetPlayerController(int i) { return (i < 0 || i >= g_n) ? 0 : g_pl[i].ctl; }
bool GetPlayerVisible(int i) { return (i < 0 || i >= g_n) ? false : g_pl[i].vis; }
uint8_t GetPlayerTeam(int i) { return (i < 0 || i >= g_n) ? 0 : g_pl[i].team; }
int GetLocalTeam() { return g.team; }
int GetLocalSlot() { return g.slot; }
uintptr_t GetEntityListAddr() { return g.el; }
bool IsPlayerVisibleByTrace(int i) { return GetPlayerVisible(i); }
Vector3 GetPlayerHead(int i) {
    if (i < 0 || i >= g_n) return {};
    return g_pl[i].head;
}
Vector3 GetLocalEye() {
    if (!IsPtr(g.localPawn)) return {};
    return Get::PlayerEyePos((intptr_t)g.localPawn);
}
float GetLocalPitch() {
    return IsPtr(g.localPawn) ? RR<float>(g.localPawn + BasePlayerPawn::v_angle, 0.f) : 0.f;
}
float GetLocalYaw() {
    return IsPtr(g.localPawn) ? RR<float>(g.localPawn + BasePlayerPawn::v_angle + 4, 0.f) : 0.f;
}

} // namespace ESP
