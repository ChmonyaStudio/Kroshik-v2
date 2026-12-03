// StlPreview.h
#pragma once
#include "imgui/imgui.h"

namespace StlPreview {

    // =====================================================================
    //  РЕЖИМ ОТОБРАЖЕНИЯ
    // =====================================================================
    enum class RenderMode : int {
        Wireframe = 0,
        Solid = 1,
        Both = 2,
    };

    // =====================================================================
    //  ЗАГРУЗКА
    // =====================================================================
    bool Load(const char* filepath);
    bool IsLoaded();
    void Shutdown();

    // =====================================================================
    //  РЕНДЕР (вызывать каждый кадр пока вкладка открыта)
    // =====================================================================
    void Render(ImVec2 size);

    // =====================================================================
    //  УПРАВЛЕНИЕ
    // =====================================================================
    void SetAutoRotate(bool enabled);
    bool IsAutoRotate();

    void SetLOD(int lod);
    int  GetLOD();

    void SetRenderMode(RenderMode mode);
    RenderMode GetRenderMode();

    void SetSolidColor(float r, float g, float b, float a = 1.0f);
    void GetSolidColor(float& r, float& g, float& b, float& a);

    void ResetView();

    // ★ НОВОЕ API
    void  SetRotationSpeed(float degPerSec);   // 0 = стоп
    float GetRotationSpeed();

    void  SetScale(float scale);               // 0.4 .. 3.0
    float GetScale();
} // namespace StlPreview