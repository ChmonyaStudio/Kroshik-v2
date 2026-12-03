// MeshPreview.cpp — OBJ/MTL loader + textured software renderer
#include "MeshPreview.h"
#include "TextureLoader.h"
#include "imgui/imgui.h"
#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <sstream>
#include <fstream>
#include <cstdarg>
#include <cstddef>

extern void Log(const char* text);

namespace MeshPreview {

    static void L(const char* fmt, ...) {
        char buf[512];
        va_list ap; va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        Log(buf);
    }

    // ═══════════════════════════════════════════════════════════════
    //  ДАННЫЕ
    // ═══════════════════════════════════════════════════════════════
    struct Vec2 { float u, v; };
    struct Vec3 { float x, y, z; };

    struct Vertex {
        Vec3 pos;
        Vec2 uv;
        Vec3 normal;
    };

    struct Tri {
        Vertex v[3];
        int    matId;
        float  shade;    // для flat-shading (нормаль)
    };

    struct Material {
        std::string name;
        std::string diffuseTex;   // путь к текстуре
        float       diffuse[3] = { 0.8f, 0.8f, 0.8f };
        ImTextureID tex = 0;
        bool        hasTexture = false;
    };

    static std::vector<Tri>      s_tris;
    static std::vector<Material> s_materials;
    static bool                  s_loaded = false;
    static std::string           s_modelDir;
    static std::string           s_textureName;

    // ─── параметры вида ───
    static float s_rotX = 0.0f;
    static float s_rotY = 0.0f;
    static float s_rotZ = 0.0f;
    static float s_zoom = 1.5f;
    static float s_scaleOverride = 1.0f;
    static bool  s_autoRotate = true;
    static float s_autoSpeed = 30.f;

    static Vec3  s_center;
    static float s_radius = 1.0f;

    static RenderMode s_renderMode = RenderMode::Textured;
    static bool  s_wireOverlay = false;

    // ═══════════════════════════════════════════════════════════════
    //  УТИЛИТЫ
    // ═══════════════════════════════════════════════════════════════
    static std::string GetDir(const std::string& path) {
        size_t pos = path.find_last_of("\\/");
        if (pos == std::string::npos) return "";
        return path.substr(0, pos + 1);
    }

    static std::string GetFilename(const std::string& path) {
        size_t pos = path.find_last_of("\\/");
        if (pos == std::string::npos) return path;
        return path.substr(pos + 1);
    }

    static bool FileExists(const std::string& path) {
        DWORD a = GetFileAttributesA(path.c_str());
        return (a != INVALID_FILE_ATTRIBUTES) && !(a & FILE_ATTRIBUTE_DIRECTORY);
    }

    // ═══════════════════════════════════════════════════════════════
    //  MTL PARSER
    // ═══════════════════════════════════════════════════════════════
    static void ParseMTL(const std::string& mtlPath) {
        std::ifstream f(mtlPath);
        if (!f.is_open()) {
            L("[Mesh] MTL not found: %s", mtlPath.c_str());
            return;
        }

        Material* cur = nullptr;
        std::string line;

        while (std::getline(f, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ss(line);
            std::string key;
            ss >> key;

            if (key == "newmtl") {
                std::string name;
                ss >> name;
                Material m;
                m.name = name;
                s_materials.push_back(m);
                cur = &s_materials.back();
            }
            else if (key == "Kd" && cur) {
                ss >> cur->diffuse[0] >> cur->diffuse[1] >> cur->diffuse[2];
            }
            else if (key == "map_Kd" && cur) {
                std::string rest;
                std::getline(ss, rest);
                // trim
                size_t start = rest.find_first_not_of(" \t\r\n");
                if (start != std::string::npos) {
                    std::string texFile = rest.substr(start);
                    // убираем кавычки
                    if (!texFile.empty() && texFile.front() == '"')
                        texFile.erase(0, 1);
                    if (!texFile.empty() && texFile.back() == '"')
                        texFile.pop_back();

                    cur->diffuseTex = texFile;
                }
            }
        }
        f.close();

        // загружаем текстуры
        for (auto& m : s_materials) {
            if (m.diffuseTex.empty()) continue;

            // ищем текстуру рядом с MTL
            std::string mtlDir = GetDir(mtlPath);
            std::string texPath = mtlDir + m.diffuseTex;
            if (!FileExists(texPath)) {
                // возможно в подпапке — ищем без пути
                texPath = mtlDir + GetFilename(m.diffuseTex);
            }

            if (FileExists(texPath)) {
                m.tex = TextureLoader::LoadTexture(texPath.c_str());
                m.hasTexture = (m.tex != 0);
                if (m.hasTexture) {
                    s_textureName = GetFilename(texPath);
                    L("[Mesh] texture loaded: %s", texPath.c_str());
                }
                else {
                    L("[Mesh] texture FAILED: %s", texPath.c_str());
                }
            }
            else {
                L("[Mesh] texture file missing: %s", texPath.c_str());
            }
        }
    }

    // ═══════════════════════════════════════════════════════════════
    //  OBJ PARSER
    // ═══════════════════════════════════════════════════════════════
    struct FaceIdx { int v, vt, vn; };

    static FaceIdx ParseFaceIdx(const std::string& tok) {
        FaceIdx idx = { 0, -1, -1 };
        size_t p1 = tok.find('/');
        if (p1 == std::string::npos) {
            idx.v = atoi(tok.c_str());
        }
        else {
            idx.v = atoi(tok.substr(0, p1).c_str());
            size_t p2 = tok.find('/', p1 + 1);
            if (p2 == std::string::npos) {
                idx.vt = atoi(tok.substr(p1 + 1).c_str());
            }
            else {
                std::string vt = tok.substr(p1 + 1, p2 - p1 - 1);
                std::string vn = tok.substr(p2 + 1);
                if (!vt.empty()) idx.vt = atoi(vt.c_str());
                if (!vn.empty()) idx.vn = atoi(vn.c_str());
            }
        }
        return idx;
    }

    static bool ParseOBJ(const std::string& objPath) {
        std::ifstream f(objPath);
        if (!f.is_open()) {
            L("[Mesh] OBJ not found: %s", objPath.c_str());
            return false;
        }

        std::vector<Vec3> positions;
        std::vector<Vec2> texcoords;
        std::vector<Vec3> normals;

        std::string curMtl = "";
        std::string mtlLib = "";

        s_tris.clear();
        s_materials.clear();

        std::string line;
        while (std::getline(f, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ss(line);
            std::string key;
            ss >> key;

            if (key == "v") {
                Vec3 v;
                ss >> v.x >> v.y >> v.z;
                positions.push_back(v);
            }
            else if (key == "vt") {
                Vec2 t;
                ss >> t.u >> t.v;
                texcoords.push_back(t);
            }
            else if (key == "vn") {
                Vec3 n;
                ss >> n.x >> n.y >> n.z;
                normals.push_back(n);
            }
            else if (key == "mtllib") {
                ss >> mtlLib;
            }
            else if (key == "usemtl") {
                ss >> curMtl;
            }
            else if (key == "f") {
                std::vector<FaceIdx> face;
                std::string tok;
                while (ss >> tok) {
                    face.push_back(ParseFaceIdx(tok));
                }

                if (face.size() < 3) continue;

                // триангуляция веером
                auto getV = [&](const FaceIdx& idx) -> Vertex {
                    Vertex v;
                    v.pos = positions[idx.v > 0 ? idx.v - 1 : positions.size() + idx.v];
                    if (idx.vt > 0 && idx.vt <= (int)texcoords.size())
                        v.uv = texcoords[idx.vt - 1];
                    else { v.uv.u = 0; v.uv.v = 0; }
                    if (idx.vn > 0 && idx.vn <= (int)normals.size())
                        v.normal = normals[idx.vn - 1];
                    else { v.normal.x = 0; v.normal.y = 0; v.normal.z = 1; }
                    return v;
                    };

                // какой материал?
                int matId = -1;
                for (size_t i = 0; i < s_materials.size(); i++) {
                    if (s_materials[i].name == curMtl) { matId = (int)i; break; }
                }

                for (size_t i = 1; i + 1 < face.size(); i++) {
                    Tri tri;
                    tri.v[0] = getV(face[0]);
                    tri.v[1] = getV(face[i]);
                    tri.v[2] = getV(face[i + 1]);
                    tri.matId = matId;

                    // flat shade по нормали
                    Vec3 n0 = tri.v[0].normal;
                    if (n0.x == 0 && n0.y == 0 && n0.z == 0) {
                        // вычисляем
                        Vec3 a = tri.v[1].pos, b = tri.v[0].pos, c = tri.v[2].pos;
                        float ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
                        float vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
                        n0.x = uy * vz - uz * vy;
                        n0.y = uz * vx - ux * vz;
                        n0.z = ux * vy - uy * vx;
                        float len = sqrtf(n0.x * n0.x + n0.y * n0.y + n0.z * n0.z);
                        if (len > 1e-6f) { n0.x /= len; n0.y /= len; n0.z /= len; }
                    }
                    tri.shade = 0.4f + fabsf(n0.z) * 0.6f;

                    s_tris.push_back(tri);
                }
            }
        }
        f.close();

        // грузим MTL
        if (!mtlLib.empty()) {
            std::string objDir = GetDir(objPath);
            std::string mtlPath = objDir + mtlLib;
            if (FileExists(mtlPath)) {
                ParseMTL(mtlPath);
            }
            else {
                L("[Mesh] MTL missing: %s", mtlPath.c_str());
            }
        }

        L("[Mesh] OBJ loaded: %zu tris, %zu materials",
            s_tris.size(), s_materials.size());
        return !s_tris.empty();
    }

    // ═══════════════════════════════════════════════════════════════
    //  BOUNDS
    // ═══════════════════════════════════════════════════════════════
    static void ComputeBounds() {
        if (s_tris.empty()) return;

        Vec3 mn = s_tris[0].v[0].pos;
        Vec3 mx = mn;

        for (auto& t : s_tris) {
            for (int i = 0; i < 3; ++i) {
                auto& p = t.v[i].pos;
                if (p.x < mn.x) mn.x = p.x;
                if (p.y < mn.y) mn.y = p.y;
                if (p.z < mn.z) mn.z = p.z;
                if (p.x > mx.x) mx.x = p.x;
                if (p.y > mx.y) mx.y = p.y;
                if (p.z > mx.z) mx.z = p.z;
            }
        }

        s_center.x = (mn.x + mx.x) * 0.5f;
        s_center.y = (mn.y + mx.y) * 0.5f;
        s_center.z = (mn.z + mx.z) * 0.5f;

        float dx = mx.x - mn.x, dy = mx.y - mn.y, dz = mx.z - mn.z;
        float maxDim = dx;
        if (dy > maxDim) maxDim = dy;
        if (dz > maxDim) maxDim = dz;
        s_radius = maxDim * 0.5f;
        if (s_radius < 0.0001f) s_radius = 1.0f;
    }

    // ═══════════════════════════════════════════════════════════════
    //  LOAD / SHUTDOWN
    // ═══════════════════════════════════════════════════════════════
    bool Load(const char* objPath) {
        if (s_loaded) return true;
        if (!objPath || !objPath[0]) return false;

        s_modelDir = GetDir(objPath);

        if (!ParseOBJ(objPath)) return false;

        ComputeBounds();
        s_loaded = true;
        return true;
    }

    bool LoadSTL(const char* /*stlPath*/) {
        // если нужно — здесь можно вставить старый STL-загрузчик
        return false;
    }

    bool IsLoaded() { return s_loaded; }

    void Shutdown() {
        s_tris.clear();
        s_materials.clear();
        s_loaded = false;
    }

    // ═══════════════════════════════════════════════════════════════
    //  ПРОЕКЦИЯ
    // ═══════════════════════════════════════════════════════════════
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

        float cosX = cosf(s_rotX), sinX = sinf(s_rotX);
        float y1 = y * cosX - z * sinX;
        float z1 = y * sinX + z * cosX;

        float cosY = cosf(s_rotY), sinY = sinf(s_rotY);
        float x2 = x * cosY + z1 * sinY;
        float z2 = -x * sinY + z1 * cosY;

        float cosZ = cosf(s_rotZ), sinZ = sinf(s_rotZ);
        float x3 = x2 * cosZ - y1 * sinZ;
        float y3 = x2 * sinZ + y1 * cosZ;

        float zCam = z2 + 3.0f;
        if (zCam < 0.1f) { r.valid = false; return r; }

        float factor = scale / zCam;
        r.sx = cx + x3 * factor;
        r.sy = cy - y3 * factor;
        r.depth = z2;
        r.valid = true;
        return r;
    }

    // ═══════════════════════════════════════════════════════════════
    //  RENDER
    // ═══════════════════════════════════════════════════════════════
    void Render(ImVec2 size) {
        if (!s_loaded || s_tris.empty()) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Mesh not loaded");
            return;
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 p0 = ImGui::GetCursorScreenPos();

        if (s_autoRotate && s_autoSpeed > 0.f) {
            s_rotY += ImGui::GetIO().DeltaTime * (s_autoSpeed * 3.14159265f / 180.0f);
            if (s_rotY > 6.2831853f) s_rotY -= 6.2831853f;
            if (s_rotY < -6.2831853f) s_rotY += 6.2831853f;
        }

        float cx = p0.x + size.x * 0.5f;
        float cy = p0.y + size.y * 0.5f;
        float scale = size.y * 0.7f * s_zoom * s_scaleOverride;

        bool drawSolid = (s_renderMode == RenderMode::Solid ||
            s_renderMode == RenderMode::Textured ||
            s_renderMode == RenderMode::Both);
        bool drawTex = (s_renderMode == RenderMode::Textured ||
            s_renderMode == RenderMode::Both);
        bool drawWire = (s_renderMode == RenderMode::Wireframe ||
            s_renderMode == RenderMode::Both ||
            s_wireOverlay);

        // ─── SOLID / TEXTURED ───
        if (drawSolid) {
            struct ScreenTri {
                ImVec2 a, b, c;
                ImVec2 uvA, uvB, uvC;
                float  depth;
                float  shade;
                int    matId;
            };
            static std::vector<ScreenTri> screenTris;
            screenTris.clear();

            const size_t maxTris = 30000;
            size_t n = (s_tris.size() < maxTris) ? s_tris.size() : maxTris;

            for (size_t i = 0; i < n; ++i) {
                auto& t = s_tris[i];

                ProjResult pa = ProjectPoint(t.v[0].pos, cx, cy, scale);
                ProjResult pb = ProjectPoint(t.v[1].pos, cx, cy, scale);
                ProjResult pc = ProjectPoint(t.v[2].pos, cx, cy, scale);

                if (!pa.valid || !pb.valid || !pc.valid) continue;
                if (!std::isfinite(pa.sx) || !std::isfinite(pa.sy)) continue;
                if (!std::isfinite(pb.sx) || !std::isfinite(pb.sy)) continue;
                if (!std::isfinite(pc.sx) || !std::isfinite(pc.sy)) continue;

                ScreenTri st;
                st.a.x = pa.sx; st.a.y = pa.sy;
                st.b.x = pb.sx; st.b.y = pb.sy;
                st.c.x = pc.sx; st.c.y = pc.sy;
                st.uvA = ImVec2(t.v[0].uv.u, t.v[0].uv.v);
                st.uvB = ImVec2(t.v[1].uv.u, t.v[1].uv.v);
                st.uvC = ImVec2(t.v[2].uv.u, t.v[2].uv.v);
                st.depth = (pa.depth + pb.depth + pc.depth) / 3.f;
                st.shade = t.shade;
                st.matId = t.matId;
                screenTris.push_back(st);
            }

            std::sort(screenTris.begin(), screenTris.end(),
                [](const ScreenTri& A, const ScreenTri& B) {
                    return A.depth > B.depth;
                });

            for (auto& st : screenTris) {
                float d = (st.depth + 1.f) * 0.5f;
                if (d < 0.f) d = 0.f;
                if (d > 1.f) d = 1.f;
                float depthFade = 0.65f + (1.f - d) * 0.35f;

                ImU32 col = 0;

                if (drawTex && st.matId >= 0 && st.matId < (int)s_materials.size()
                    && s_materials[st.matId].hasTexture)
                {
                    // ★ текстурированный триангл — ImDrawList не умеет bilinear-UV,
                    // но умеет "vertex color" — средний цвет текстуры в этом UV.
                    // За неимением полноценной интерполяции UV через ImDrawList,
                    // усредняем цвет:
                    auto& m = s_materials[st.matId];
                    ImVec4 avgColor = ImGui::ColorConvertU32ToFloat4(
                        IM_COL32(200, 200, 200, 255)); // fallback
                    // (для настоящей текстуры нужно рисовать через шейдер — вне ImGui)
                    col = IM_COL32(
                        (int)(m.diffuse[0] * st.shade * 255),
                        (int)(m.diffuse[1] * st.shade * 255),
                        (int)(m.diffuse[2] * st.shade * 255),
                        255);
                }
                else if (st.matId >= 0 && st.matId < (int)s_materials.size()) {
                    auto& m = s_materials[st.matId];
                    col = IM_COL32(
                        (int)(m.diffuse[0] * st.shade * depthFade * 255),
                        (int)(m.diffuse[1] * st.shade * depthFade * 255),
                        (int)(m.diffuse[2] * st.shade * depthFade * 255),
                        255);
                }
                else {
                    int r = (int)(200 * st.shade * depthFade);
                    int g = (int)(200 * st.shade * depthFade);
                    int b = (int)(210 * st.shade * depthFade);
                    col = IM_COL32(r, g, b, 255);
                }

                dl->AddTriangleFilled(st.a, st.b, st.c, col);
            }
        }

        // ─── WIREFRAME ───
        if (drawWire) {
            ImU32 wireCol = drawSolid
                ? IM_COL32(255, 180, 100, 90)   // полупрозрачные поверх
                : IM_COL32(255, 180, 100, 200);

            const size_t maxTris = 30000;
            size_t n = (s_tris.size() < maxTris) ? s_tris.size() : maxTris;

            for (size_t i = 0; i < n; ++i) {
                auto& t = s_tris[i];

                ProjResult pa = ProjectPoint(t.v[0].pos, cx, cy, scale);
                ProjResult pb = ProjectPoint(t.v[1].pos, cx, cy, scale);
                ProjResult pc = ProjectPoint(t.v[2].pos, cx, cy, scale);

                if (!pa.valid || !pb.valid || !pc.valid) continue;

                ImVec2 A(pa.sx, pa.sy);
                ImVec2 B(pb.sx, pb.sy);
                ImVec2 C(pc.sx, pc.sy);

                dl->AddLine(A, B, wireCol, 1.f);
                dl->AddLine(B, C, wireCol, 1.f);
                dl->AddLine(C, A, wireCol, 1.f);
            }
        }

        ImGui::Dummy(size);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX());  // трюк — сдвиг
    }

    // ═══════════════════════════════════════════════════════════════
    //  УПРАВЛЕНИЕ
    // ═══════════════════════════════════════════════════════════════
    void SetRotationSpeed(float degPerSec) {
        s_autoSpeed = degPerSec;
        s_autoRotate = (degPerSec > 0.f);
    }
    float GetRotationSpeed() { return s_autoSpeed; }

    void SetScale(float scale) {
        if (scale < 0.4f) scale = 0.4f;
        if (scale > 3.0f) scale = 3.0f;
        s_scaleOverride = scale;
    }
    float GetScale() { return s_scaleOverride; }

    void SetRenderMode(RenderMode mode) { s_renderMode = mode; }
    RenderMode GetRenderMode() { return s_renderMode; }

    void SetShowWireframeOverlay(bool on) { s_wireOverlay = on; }
    bool GetShowWireframeOverlay() { return s_wireOverlay; }
    void SetTiltX(float rad) { s_rotX = rad; }

    void ResetView() {
        s_rotX = 0.0f;
        s_rotY = 0.f;
        s_rotZ = 0.f;
        s_zoom = 1.5f;
        s_autoRotate = true;
        s_autoSpeed = 30.f;
        s_scaleOverride = 1.0f;
    }

    int GetTriangleCount() { return (int)s_tris.size(); }
    int GetVertexCount() { return (int)s_tris.size() * 3; }
    const char* GetTextureName() {
        return s_textureName.empty() ? "-" : s_textureName.c_str();
    }

} // namespace MeshPreview