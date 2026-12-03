// Vector.h — v2 (namespace-safe, ck::Vec3)
#pragma once
#include <cmath>

// =====================================================================
//  Всё в namespace ck — чтобы не конфликтовать с чужими Vector3
// =====================================================================
namespace ck {

    // -----------------------------------------------------------------
    //  Vec3 — 3D вектор
    // -----------------------------------------------------------------
    struct Vec3 {
        float x, y, z;

        // --- Конструкторы ---
        Vec3() : x(0.f), y(0.f), z(0.f) {}
        Vec3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
        explicit Vec3(float s) : x(s), y(s), z(s) {}

        // --- Арифметика ---
        Vec3 operator+(const Vec3& v) const { return { x + v.x, y + v.y, z + v.z }; }
        Vec3 operator-(const Vec3& v) const { return { x - v.x, y - v.y, z - v.z }; }
        Vec3 operator*(float s)       const { return { x * s,   y * s,   z * s }; }
        Vec3 operator/(float s)       const { return { x / s,   y / s,   z / s }; }
        Vec3 operator-()              const { return { -x, -y, -z }; }

        Vec3& operator+=(const Vec3& v) { x += v.x; y += v.y; z += v.z; return *this; }
        Vec3& operator-=(const Vec3& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
        Vec3& operator*=(float s) { x *= s;   y *= s;   z *= s;   return *this; }
        Vec3& operator/=(float s) { x /= s;   y /= s;   z /= s;   return *this; }

        bool operator==(const Vec3& v) const { return x == v.x && y == v.y && z == v.z; }
        bool operator!=(const Vec3& v) const { return !(*this == v); }

        // --- Проверки ---
        bool IsZero() const { return x == 0.f && y == 0.f && z == 0.f; }
        bool IsFinite() const {
            return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
        }

        // --- Длины ---
        float LengthSqr()    const { return x * x + y * y + z * z; }
        float Length()       const { return sqrtf(LengthSqr()); }
        float Length2DSqr()  const { return x * x + y * y; }
        float Length2D()     const { return sqrtf(Length2DSqr()); }

        // --- Расстояние ---
        float DistanceSqr(const Vec3& o) const {
            float dx = x - o.x, dy = y - o.y, dz = z - o.z;
            return dx * dx + dy * dy + dz * dz;
        }
        float Distance(const Vec3& o) const { return sqrtf(DistanceSqr(o)); }

        // --- Нормализация ---
        Vec3 Normalized() const {
            float len = Length();
            if (len < 1e-6f) return Vec3(0.f, 0.f, 0.f);
            float inv = 1.f / len;
            return { x * inv, y * inv, z * inv };
        }
        void NormalizeInPlace() {
            float len = Length();
            if (len < 1e-6f) { x = y = z = 0.f; return; }
            float inv = 1.f / len;
            x *= inv; y *= inv; z *= inv;
        }

        // --- Dot / Cross ---
        float Dot(const Vec3& v) const {
            return x * v.x + y * v.y + z * v.z;
        }
        Vec3 Cross(const Vec3& v) const {
            return {
                y * v.z - z * v.y,
                z * v.x - x * v.z,
                x * v.y - y * v.x
            };
        }

        // --- Ограничения ---
        Vec3 Clamped(float minV, float maxV) const {
            return {
                (x < minV) ? minV : (x > maxV) ? maxV : x,
                (y < minV) ? minV : (y > maxV) ? maxV : y,
                (z < minV) ? minV : (z > maxV) ? maxV : z
            };
        }

        // --- Lerp ---
        static Vec3 Lerp(const Vec3& a, const Vec3& b, float t) {
            return { a.x + (b.x - a.x) * t,
                     a.y + (b.y - a.y) * t,
                     a.z + (b.z - a.z) * t };
        }

        // --- Доступ по индексу ---
        float  operator[](int i) const { return (&x)[i]; }
        float& operator[](int i) { return (&x)[i]; }
    };

    // -----------------------------------------------------------------
    //  Ang3 — углы (pitch, yaw, roll)
    // -----------------------------------------------------------------
    struct Ang3 {
        float pitch, yaw, roll;

        Ang3() : pitch(0.f), yaw(0.f), roll(0.f) {}
        Ang3(float p, float y, float r) : pitch(p), yaw(y), roll(r) {}

        Ang3 operator+(const Ang3& a) const { return { pitch + a.pitch, yaw + a.yaw, roll + a.roll }; }
        Ang3 operator-(const Ang3& a) const { return { pitch - a.pitch, yaw - a.yaw, roll - a.roll }; }
        Ang3 operator*(float s)       const { return { pitch * s, yaw * s, roll * s }; }

        Ang3& operator+=(const Ang3& a) { pitch += a.pitch; yaw += a.yaw; roll += a.roll; return *this; }
        Ang3& operator-=(const Ang3& a) { pitch -= a.pitch; yaw -= a.yaw; roll -= a.roll; return *this; }

        bool IsZero()   const { return pitch == 0.f && yaw == 0.f && roll == 0.f; }
        bool IsFinite() const {
            return std::isfinite(pitch) && std::isfinite(yaw) && std::isfinite(roll);
        }

        // Нормализация углов: pitch ∈ [-89, 89], yaw ∈ [-180, 180], roll = 0
        void Normalize() {
            if (pitch > 89.f) pitch = 89.f;
            if (pitch < -89.f) pitch = -89.f;
            while (yaw > 180.f) yaw -= 360.f;
            while (yaw < -180.f) yaw += 360.f;
            roll = 0.f;
        }
        Ang3 Normalized() const {
            Ang3 a = *this;
            a.Normalize();
            return a;
        }

        float  operator[](int i) const { return (&pitch)[i]; }
        float& operator[](int i) { return (&pitch)[i]; }
    };

    // -----------------------------------------------------------------
    //  Хелперы для перевода между Vec3 и Ang3
    // -----------------------------------------------------------------

    // Вычислить углы, смотрящие из `src` в `dst`
    inline Ang3 CalcAngles(const Vec3& src, const Vec3& dst) {
        Vec3 delta = dst - src;
        float hyp = delta.Length2D();
        Ang3 out;
        out.pitch = -atan2f(delta.z, hyp) * (180.f / 3.14159265358979323846f);
        out.yaw = atan2f(delta.y, delta.x) * (180.f / 3.14159265358979323846f);
        out.roll = 0.f;
        return out;
    }

    // Углы → вектор направления
    inline Vec3 AnglesToForward(const Ang3& a) {
        constexpr float D2R = 3.14159265358979323846f / 180.f;
        float sp = sinf(a.pitch * D2R);
        float cp = cosf(a.pitch * D2R);
        float sy = sinf(a.yaw * D2R);
        float cy = cosf(a.yaw * D2R);
        return { cp * cy, cp * sy, -sp };
    }

    // Разница между углами (короткая дуга)
    inline Ang3 AngleDelta(const Ang3& a, const Ang3& b) {
        Ang3 d;
        d.pitch = a.pitch - b.pitch;
        d.yaw = a.yaw - b.yaw;
        d.roll = a.roll - b.roll;
        while (d.yaw > 180.f) d.yaw -= 360.f;
        while (d.yaw < -180.f) d.yaw += 360.f;
        return d;
    }

    // Длина вектора (короткая дуга) между углами
    inline float AngleLength(const Ang3& d) {
        return sqrtf(d.pitch * d.pitch + d.yaw * d.yaw);
    }

} // namespace ck

// =====================================================================
//  ГЛОБАЛЬНЫЕ АЛИАСЫ — для совместимости со старым кодом
//  (Aimbot.cpp, Misc.cpp, AntiAim.cpp и т.п.)
// =====================================================================
using Vector3 = ck::Vec3;
using QAngle = ck::Ang3;

// Псевдонимы на случай, если где-то уже используется Vec3/Ang3
using Vec3 = ck::Vec3;
using Ang3 = ck::Ang3;