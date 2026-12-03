// AntiAim.cpp — Experimental AnimationState version
// Камера свободна, пытаемся крутить модель через animstate
#include "AntiAim.h"
#include "Menu.h"
#include "Offsets.hpp"
#include "OffsetsEx.hpp"
#include "Vector.h"
#include "Aimbot.h"
#include "CreateMoveHook.h"
#include "Memory.h"

#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <atomic>

extern void Log(const char* text);
namespace off = cs2_dumper::offsets::client_dll;

namespace AntiAim {

    float g_desyncAmount = 58.f;
    bool  g_desyncEnabled = true;

    static void L(const char* fmt, ...) {
        char buf[512];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // ====================== Состояние ======================
    static float            s_spinAngle = 0.f;
    static bool             s_jitterState = false;
    static DWORD            s_lastJitter = 0;
    static ULONGLONG        s_lastDiag = 0;
    static std::atomic<bool> s_aaActive{ false };

    // Оффсеты (из дампов)
    // Pawn → m_pMovementServices = 0x1330 (OffsetsEx::BasePlayerPawn)
    // MovementServices → m_AnimationState = 0x310
    // AnimationState:
    //   m_flTurnOnSpotAngle      = 0x2C
    //   m_flPreviousAimYaw       = 0x30
    //   m_flPreviousHorizontalSpeed = 0x34
    static constexpr uintptr_t OFF_MOVEMENT_SERVICES = 0x1330;
    static constexpr uintptr_t OFF_ANIMATION_STATE = 0x310;
    static constexpr uintptr_t OFF_TURN_ON_SPOT = 0x2C;
    static constexpr uintptr_t OFF_PREV_AIM_YAW = 0x30;

    // ====================== Хелперы ======================
    using Memory::IsUserPtr;
    using Memory::IsReadablePtr;
    using Memory::RawRead;
    using Memory::RawReadPtr;

    static uintptr_t ClientBase() {
        static uintptr_t c = 0;
        if (!c) c = (uintptr_t)GetModuleHandleA("client.dll");
        return c;
    }

    template <typename T>
    static bool SafeRead(uintptr_t addr, T& out) {
        if (!IsReadablePtr(addr)) return false;
        __try {
            out = *reinterpret_cast<const T*>(addr);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    template <typename T>
    static bool SafeWrite(uintptr_t addr, const T& val) {
        if (!IsReadablePtr(addr)) return false;
        __try {
            *reinterpret_cast<T*>(addr) = val;
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    static void Normalize(float& a) {
        if (!std::isfinite(a)) { a = 0.f; return; }
        while (a > 180.f) a -= 360.f;
        while (a < -180.f) a += 360.f;
    }

    static float ClampPitch(float p) {
        if (!std::isfinite(p)) return 0.f;
        if (p > 89.f) return 89.f;
        if (p < -89.f) return -89.f;
        return p;
    }

    static bool IsKeyDown(int vk) {
        return vk > 0 && vk <= 255 && (GetAsyncKeyState(vk) & 0x8000) != 0;
    }

    static uintptr_t GetLocalPawn() {
        uintptr_t base = ClientBase();
        if (!base) return 0;
        uintptr_t pawn = 0;
        if (!SafeRead(base + off::dwLocalPlayerPawn, pawn)) return 0;
        return pawn;
    }

    static bool ShouldRun() {
        if (!Menu::AntiAim::Enabled) return false;
        if (Menu::IsOpen()) return false;

        uintptr_t pawn = GetLocalPawn();
        if (!pawn) return false;

        int hp = 0;
        if (!SafeRead(pawn + OffsetsEx::BaseEntity::m_iHealth, hp)) return false;
        if (hp <= 0 || hp > 1000) return false;

        if (IsKeyDown(VK_LBUTTON) || IsKeyDown(0x45)) return false; // не мешаем стрельбе/юзу

        return true;
    }

    bool IsActive() {
        return s_aaActive.load();
    }

    // ====================== Получение AnimationState ======================
    static uintptr_t GetAnimationState(uintptr_t pawn) {
        if (!pawn) return 0;

        uintptr_t movementServices = 0;
        if (!SafeRead(pawn + OFF_MOVEMENT_SERVICES, movementServices) || !IsReadablePtr(movementServices))
            return 0;

        // m_AnimationState лежит прямо внутри CCSPlayer_MovementServices по смещению 0x310
        // (это не указатель, а встроенный объект)
        uintptr_t animState = movementServices + OFF_ANIMATION_STATE;
        if (!IsReadablePtr(animState))
            return 0;

        return animState;
    }

    // ====================== Основная логика ======================
    void OnCreateMove(void* pCmd) {
        s_aaActive = false;

        if (!pCmd || !IsReadablePtr((uintptr_t)pCmd))
            return;

        if (Aimbot::IsActive())
            return;

        if (!ShouldRun())
            return;

        uintptr_t pawn = GetLocalPawn();
        if (!pawn) return;

        // Реальные углы камеры (только читаем, не трогаем)
        uintptr_t client = ClientBase();
        float realPitch = 0.f, realYaw = 0.f;
        if (client) {
            uintptr_t va = client + off::dwViewAngles;
            SafeRead(va + 0, realPitch);
            SafeRead(va + 4, realYaw);
        }

        // ===== Считаем желаемый фейковый yaw =====
        float fakeYaw = realYaw;

        if (Menu::AntiAim::YawBase == 5) { // spin
            static ULONGLONG lastTime = GetTickCount64();
            ULONGLONG now = GetTickCount64();
            float dt = (now - lastTime) * 0.001f;
            lastTime = now;

            s_spinAngle += Menu::AntiAim::YawSpinSpeed * dt * 50.f;
            Normalize(s_spinAngle);
            fakeYaw = s_spinAngle;
        }
        else if (Menu::AntiAim::Jitter) {
            DWORD now = GetTickCount();
            if (now - s_lastJitter > 55) {
                s_lastJitter = now;
                s_jitterState = !s_jitterState;
            }
            fakeYaw += Menu::AntiAim::JitterRange * (s_jitterState ? 1.f : -1.f);
        }
        else if (Menu::AntiAim::YawBase == 2) { // backward
            fakeYaw += 180.f;
        }

        fakeYaw += Menu::AntiAim::YawAdd;
        Normalize(fakeYaw);

        // Desync
        if (g_desyncEnabled && g_desyncAmount != 0.f) {
            static bool side = false;
            static DWORD last = 0;
            if (GetTickCount() - last > 90) {
                last = GetTickCount();
                side = !side;
            }
            fakeYaw += side ? g_desyncAmount : -g_desyncAmount;
            Normalize(fakeYaw);
        }

        // ===== 1. Пишем в AnimationState (главная попытка крутить модель) =====
        uintptr_t animState = GetAnimationState(pawn);
        bool wroteAnim = false;

        if (animState) {
            // Пробуем самые перспективные поля
            wroteAnim |= SafeWrite(animState + OFF_TURN_ON_SPOT, fakeYaw);      // m_flTurnOnSpotAngle
            wroteAnim |= SafeWrite(animState + OFF_PREV_AIM_YAW, fakeYaw);      // m_flPreviousAimYaw

            // На всякий случай ещё пару соседних float'ов
            SafeWrite(animState + 0x34, 0.f); // m_flPreviousHorizontalSpeed (обнуляем, чтобы меньше мешало)
        }

        // ===== 2. Параллельно пишем в UserCmd (сетевая часть) =====
        uintptr_t cmd = (uintptr_t)pCmd;
        float fakePitch = realPitch;

        if (Menu::AntiAim::PitchMode == 1)      fakePitch = 89.f;
        else if (Menu::AntiAim::PitchMode == 2) fakePitch = -89.f;
        else if (Menu::AntiAim::PitchMode == 3) fakePitch = ((GetTickCount() / 100) % 2) ? 89.f : -89.f;
        fakePitch = ClampPitch(fakePitch);

        SafeWrite(cmd + 0x40, fakePitch);
        SafeWrite(cmd + 0x44, fakeYaw);
        SafeWrite(cmd + 0x50, fakePitch);
        SafeWrite(cmd + 0x54, fakeYaw);

        // Камеру НЕ трогаем вообще

        s_aaActive = true;

        // ===== Логи =====
        ULONGLONG now = GetTickCount64();
        if (now - s_lastDiag > 1200) {
            s_lastDiag = now;

            float readTurn = 0.f, readPrev = 0.f;
            if (animState) {
                SafeRead(animState + OFF_TURN_ON_SPOT, readTurn);
                SafeRead(animState + OFF_PREV_AIM_YAW, readPrev);
            }

            L("[AA] AnimState=%s | cam(%.1f %.1f) → fakeYaw=%.1f | turn=%.1f prevAim=%.1f",
                animState ? "OK" : "NULL",
                realPitch, realYaw,
                fakeYaw,
                readTurn, readPrev);
        }
    }

    void PostTick() {
        // Ничего не форсим в Present — камера должна оставаться свободной
    }

    void Init() {
        s_spinAngle = 0.f;
        s_jitterState = false;
        s_lastJitter = 0;
        s_lastDiag = 0;
        s_aaActive = false;
        g_desyncAmount = 58.f;
        g_desyncEnabled = true;

        L("[AA] AnimationState experimental version loaded");
        L("[AA] Path: Pawn+0x1330 → MovSvc+0x310 → TurnOnSpot/PrevAimYaw");
    }

    void OnPostThink() {}
    void Run() {}
}