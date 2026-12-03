// MeshPreview.h — OBJ/MTL + texture preview
#pragma once
#include "imgui/imgui.h"

namespace MeshPreview {

    enum class RenderMode : int {
        Wireframe = 0,
        Solid = 1,
        Textured = 2,
        Both = 3,
    };

    // ─── загрузка ───
    bool Load(const char* objPath);
    bool IsLoaded();
    void Shutdown();

    // ─── рендер ───
    void Render(ImVec2 size);

    // ─── управление ───
    void  SetRotationSpeed(float degPerSec);
    float GetRotationSpeed();

    void  SetScale(float scale);
    float GetScale();

    void  SetTiltX(float rad);
    float GetTiltX();

    void  SetRenderMode(RenderMode mode);
    RenderMode GetRenderMode();

    void  SetShowWireframeOverlay(bool on);
    bool  GetShowWireframeOverlay();

    void  ResetView();

    // ─── инфо ───
    int   GetTriangleCount();
    int   GetVertexCount();
    const char* GetTextureName();

} // namespace MeshPreview