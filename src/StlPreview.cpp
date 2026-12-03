// StlPreview.cpp
#include "StlPreview.h"
#include "imgui/imgui.h"
#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <unordered_set>
#include <string>
#include <algorithm>

extern void Log(const char* text);

namespace StlPreview {

    // =====================================================================
    //  LOG
    // =====================================================================
    static void L(const char* fmt, ...) {
        char buf[512];
        va_list ap; va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // =====================================================================
    //  DATA
    // =====================================================================
    struct Vec3 {
        float x, y, z;
        Vec3() : x(0), y(0), z(0) {}
        Vec3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
    };

    struct Triangle {
        Vec3 a, b, c;
    };

    struct Edge {
        Vec3 a, b;
    };

    static std::vector<Triangle> s_tris;
    static std::vector<Edge>     s_edges;
    static bool                  s_loaded = false;

    static float s_rotX = 0.0f;   // -90° — Z-up → Y-up
    static float s_rotY = 0.0f;
    static float s_rotZ = 0.0f;
    static float s_zoom = 1.5f;       // ★ ДЕФОЛТ 1.5 — модель ×1.5 больше

    static bool  s_autoRotate = true;
    static float s_autoSpeed = 30.0f;

    static Vec3  s_center;
    static float s_radius = 1.0f;

    static int   s_lodLevel = 1;

    // Render mode
    static RenderMode s_renderMode = RenderMode::Wireframe;
    static float s_solidColor[4] = { 0.78f, 0.78f, 0.80f, 1.0f };

    // =====================================================================
    //  HASH для dedupe рёбер
    // =====================================================================
    static int HashEdge(const Vec3& a, const Vec3& b) {
        auto enc = [](float v) -> int { return (int)(v * 1000.0f); };

        int ax = enc(a.x), ay = enc(a.y), az = enc(a.z);
        int bx = enc(b.x), by = enc(b.y), bz = enc(b.z);

        int h1 = ax * 73856093 ^ ay * 19349663 ^ az * 83492791;
        int h2 = bx * 73856093 ^ by * 19349663 ^ bz * 83492791;

        if (h1 > h2) { int t = h1; h1 = h2; h2 = t; }

        return h1 ^ (h2 * 2654435761);
    }

    // =====================================================================
    //  ПАРСЕР BINARY STL
    // =====================================================================
    static bool ParseBinarySTL(const char* data, size_t size) {
        if (size < 84) return false;

        uint32_t triCount = *reinterpret_cast<const uint32_t*>(data + 80);

        if (triCount == 0 || triCount > 5000000) {
            L("[STL] bad triangle count: %u", triCount);
            return false;
        }

        size_t expectedSize = 84 + (size_t)triCount * 50;
        if (size < expectedSize) {
            L("[STL] file too small: %zu < %zu", size, expectedSize);
            return false;
        }

        s_tris.clear();
        s_tris.reserve(triCount);

        const uint8_t* p = reinterpret_cast<const uint8_t*>(data) + 84;

        for (uint32_t i = 0; i < triCount; i++) {
            p += 12;   // нормаль

            Vec3 v1, v2, v3;
            memcpy(&v1, p, 12); p += 12;
            memcpy(&v2, p, 12); p += 12;
            memcpy(&v3, p, 12); p += 12;
            p += 2;

            Triangle t;
            t.a = v1; t.b = v2; t.c = v3;
            s_tris.push_back(t);
        }

        L("[STL] loaded %u triangles", triCount);
        return true;
    }

    // =====================================================================
    //  Построение рёбер (с LOD)
    // =====================================================================
    static void BuildEdges() {
        s_edges.clear();

        std::unordered_set<int> seen;
        seen.reserve(s_tris.size() * 3);

        int edgeCounter = 0;

        auto addEdge = [&](const Vec3& a, const Vec3& b) {
            int h = HashEdge(a, b);
            if (seen.count(h)) return;
            seen.insert(h);

            edgeCounter++;
            if (edgeCounter % s_lodLevel != 0) return;

            Edge e;
            e.a = a; e.b = b;
            s_edges.push_back(e);
            };

        for (auto& t : s_tris) {
            addEdge(t.a, t.b);
            addEdge(t.b, t.c);
            addEdge(t.c, t.a);
        }

        L("[STL] edges: %zu (LOD=%d, from %zu tris)",
            s_edges.size(), s_lodLevel, s_tris.size());
    }

    // =====================================================================
    //  Bounds
    // =====================================================================
    static void ComputeBounds() {
        if (s_tris.empty()) return;

        Vec3 mn = s_tris[0].a;
        Vec3 mx = s_tris[0].a;

        for (auto& t : s_tris) {
            Vec3 verts[3] = { t.a, t.b, t.c };
            for (auto& v : verts) {
                if (v.x < mn.x) mn.x = v.x;
                if (v.y < mn.y) mn.y = v.y;
                if (v.z < mn.z) mn.z = v.z;
                if (v.x > mx.x) mx.x = v.x;
                if (v.y > mx.y) mx.y = v.y;
                if (v.z > mx.z) mx.z = v.z;
            }
        }

        s_center.x = (mn.x + mx.x) * 0.5f;
        s_center.y = (mn.y + mx.y) * 0.5f;
        s_center.z = (mn.z + mx.z) * 0.5f;

        float dx = mx.x - mn.x;
        float dy = mx.y - mn.y;
        float dz = mx.z - mn.z;
        float maxDim = dx;
        if (dy > maxDim) maxDim = dy;
        if (dz > maxDim) maxDim = dz;

        s_radius = maxDim * 0.5f;
        if (s_radius < 0.0001f) s_radius = 1.0f;

        L("[STL] center=(%.2f,%.2f,%.2f) radius=%.2f",
            s_center.x, s_center.y, s_center.z, s_radius);
    }

    // =====================================================================
    //  Load
    // =====================================================================
    bool Load(const char* filepath) {
        if (s_loaded) return true;
        if (!filepath || !filepath[0]) return false;

        HANDLE hFile = CreateFileA(filepath, GENERIC_READ, FILE_SHARE_READ,
            nullptr, OPEN_EXISTING, 0, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) {
            L("[STL] can't open: %s", filepath);
            return false;
        }

        DWORD size = GetFileSize(hFile, nullptr);
        if (size == 0 || size > 200 * 1024 * 1024) {
            CloseHandle(hFile);
            L("[STL] bad size: %u", size);
            return false;
        }

        std::vector<uint8_t> buffer(size);
        DWORD read = 0;
        if (!ReadFile(hFile, buffer.data(), size, &read, nullptr) || read != size) {
            CloseHandle(hFile);
            L("[STL] read failed");
            return false;
        }
        CloseHandle(hFile);

        // Проверяем ASCII/binary
        bool isAscii = (size > 5 && memcmp(buffer.data(), "solid ", 6) == 0);

        if (isAscii) {
            if (!ParseBinarySTL(reinterpret_cast<const char*>(buffer.data()), size)) {
                L("[STL] ASCII not supported — re-export as Binary");
                return false;
            }
        }
        else {
            if (!ParseBinarySTL(reinterpret_cast<const char*>(buffer.data()), size)) {
                return false;
            }
        }

        ComputeBounds();
        BuildEdges();

        s_loaded = true;
        return true;
    }

    // =====================================================================
    //  Проекция
    // =====================================================================
    struct ProjResult {
        float sx, sy;
        float depth;
        bool  valid;
    };

    static ProjResult ProjectPoint(const Vec3& p, float cx, float cy, float scale) {
        ProjResult r;

        float x = (p.x - s_center.x) / s_radius;
        float y = (p.y - s_center.y) / s_radius;
        float z = (p.z - s_center.z) / s_radius;

        // Rotate X
        float cosX = cosf(s_rotX), sinX = sinf(s_rotX);
        float y1 = y * cosX - z * sinX;
        float z1 = y * sinX + z * cosX;

        // Rotate Y
        float cosY = cosf(s_rotY), sinY = sinf(s_rotY);
        float x2 = x * cosY + z1 * sinY;
        float z2 = -x * sinY + z1 * cosY;

        // Rotate Z
        float cosZ = cosf(s_rotZ), sinZ = sinf(s_rotZ);
        float x3 = x2 * cosZ - y1 * sinZ;
        float y3 = x2 * sinZ + y1 * cosZ;

        float zCam = z2 + 3.0f;
        if (zCam < 0.1f) {
            r.valid = false;
            return r;
        }

        float factor = scale / zCam;
        r.sx = cx + x3 * factor;
        r.sy = cy - y3 * factor;
        r.depth = z2;
        r.valid = true;
        return r;
    }

    // =====================================================================
    //  RENDER
    // =====================================================================
    void Render(ImVec2 size) {
        if (!s_loaded || s_edges.empty()) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "STL not loaded");
            return;
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 p0 = ImGui::GetCursorScreenPos();

        if (s_autoRotate) {
            s_rotY += ImGui::GetIO().DeltaTime * (s_autoSpeed * 3.14159265f / 180.0f);
            if (s_rotY > 6.2831853f) s_rotY -= 6.2831853f;
        }

        float cx = p0.x + size.x * 0.5f;
        float cy = p0.y + size.y * 0.5f;
        float scale = size.y * 0.7f * s_zoom;   // 0.7 базовый × s_zoom (1.5)

        // =================================================================
        //  SOLID MODE
        // =================================================================
        if (s_renderMode == RenderMode::Solid) {

            struct ScreenTriangle {
                ImVec2 a, b, c;
                float  depth;
            };

            static std::vector<ScreenTriangle> screenTris;
            screenTris.clear();

            // Лимит — ImGui не любит больше ~30k треугольников за кадр
            size_t maxTris = 30000;
            size_t triCount = s_tris.size();
            if (triCount > maxTris) triCount = maxTris;

            screenTris.reserve(triCount);

            for (size_t i = 0; i < triCount; i++) {
                auto& t = s_tris[i];

                ProjResult pa = ProjectPoint(t.a, cx, cy, scale);
                ProjResult pb = ProjectPoint(t.b, cx, cy, scale);
                ProjResult pc = ProjectPoint(t.c, cx, cy, scale);

                if (!pa.valid || !pb.valid || !pc.valid) continue;
                if (!std::isfinite(pa.sx) || !std::isfinite(pa.sy)) continue;
                if (!std::isfinite(pb.sx) || !std::isfinite(pb.sy)) continue;
                if (!std::isfinite(pc.sx) || !std::isfinite(pc.sy)) continue;

                ScreenTriangle st;
                st.a.x = pa.sx; st.a.y = pa.sy;
                st.b.x = pb.sx; st.b.y = pb.sy;
                st.c.x = pc.sx; st.c.y = pc.sy;
                st.depth = (pa.depth + pb.depth + pc.depth) / 3.0f;

                screenTris.push_back(st);
            }

            // Сортировка back-to-front
            std::sort(screenTris.begin(), screenTris.end(),
                [](const ScreenTriangle& A, const ScreenTriangle& B) {
                    return A.depth > B.depth;
                });

            int baseAlpha = (int)(s_solidColor[3] * 255.0f);

            for (auto& st : screenTris) {
                float d = (st.depth + 1.0f) * 0.5f;
                if (d < 0.0f) d = 0.0f;
                if (d > 1.0f) d = 1.0f;

                // Освещение по глубине
                float brightness = 0.55f + (1.0f - d) * 0.45f;

                int r = (int)(s_solidColor[0] * brightness * 255.0f);
                int g = (int)(s_solidColor[1] * brightness * 255.0f);
                int b = (int)(s_solidColor[2] * brightness * 255.0f);

                if (r > 255) r = 255; if (r < 0) r = 0;
                if (g > 255) g = 255; if (g < 0) g = 0;
                if (b > 255) b = 255; if (b < 0) b = 0;

                ImU32 col = IM_COL32(r, g, b, baseAlpha);

                dl->AddTriangleFilled(st.a, st.b, st.c, col);
            }
        }
        // =================================================================
        //  WIREFRAME MODE
        // =================================================================
        else {
            struct ScreenEdge {
                ImVec2 a, b;
                float  depth;
            };
            static std::vector<ScreenEdge> screenEdges;
            screenEdges.clear();
            screenEdges.reserve(s_edges.size());

            for (auto& e : s_edges) {
                ProjResult pa = ProjectPoint(e.a, cx, cy, scale);
                ProjResult pb = ProjectPoint(e.b, cx, cy, scale);

                if (!pa.valid || !pb.valid) continue;
                if (!std::isfinite(pa.sx) || !std::isfinite(pa.sy)) continue;
                if (!std::isfinite(pb.sx) || !std::isfinite(pb.sy)) continue;

                ScreenEdge se;
                se.a.x = pa.sx; se.a.y = pa.sy;
                se.b.x = pb.sx; se.b.y = pb.sy;
                se.depth = (pa.depth + pb.depth) * 0.5f;

                screenEdges.push_back(se);
            }

            std::sort(screenEdges.begin(), screenEdges.end(),
                [](const ScreenEdge& a, const ScreenEdge& b) {
                    return a.depth > b.depth;
                });

            for (auto& se : screenEdges) {
                float d = (se.depth + 1.0f) * 0.5f;
                if (d < 0.0f) d = 0.0f;
                if (d > 1.0f) d = 1.0f;

                int alpha = (int)(80 + (1.0f - d) * 175.0f);
                ImU32 col = IM_COL32(255, 180, 100, alpha);

                dl->AddLine(se.a, se.b, col, 1.0f);
            }
        }

        ImGui::Dummy(size);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX());  // трюк — сдвиг
    }

    // =====================================================================
    //  CONTROL METHODS
    // =====================================================================
    void SetAutoRotate(bool enabled) { s_autoRotate = enabled; }
    bool IsAutoRotate() { return s_autoRotate; }

    void SetLOD(int lod) {
        if (lod < 1) lod = 1;
        if (lod > 16) lod = 16;
        if (lod == s_lodLevel) return;
        s_lodLevel = lod;
        if (s_loaded) BuildEdges();
    }
    int GetLOD() { return s_lodLevel; }

    void SetRenderMode(RenderMode mode) { s_renderMode = mode; }
    RenderMode GetRenderMode() { return s_renderMode; }

    void SetSolidColor(float r, float g, float b, float a) {
        s_solidColor[0] = r; s_solidColor[1] = g;
        s_solidColor[2] = b; s_solidColor[3] = a;
    }
    void GetSolidColor(float& r, float& g, float& b, float& a) {
        r = s_solidColor[0]; g = s_solidColor[1];
        b = s_solidColor[2]; a = s_solidColor[3];
    }

    void ResetView() {
        s_rotX = -1.5708f;
        s_rotY = 0.0f;
        s_rotZ = 0.0f;
        s_zoom = 1.5f;
        s_autoRotate = true;
    }

    bool IsLoaded() { return s_loaded; }

    void Shutdown() {
        s_tris.clear();
        s_edges.clear();
        s_loaded = false;
    }

} // namespace StlPreview