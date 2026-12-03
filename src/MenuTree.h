// MenuTree.h — Kroshik v3 · legacy wrapper
#pragma once
#include "MenuNav.h"
#include "imgui/imgui.h"

namespace MenuTree {
    inline void Init() { Menu::Nav::Init(); }

    inline void RenderRail() {}
    inline void RenderPages() {}
    inline bool MatchFilter(const char*) { return true; }
    inline void TriggerCategoryChange(int cat) { Menu::Nav::SetCategory(cat); }
    inline float GetCategoryChangeAnim() { return 1.f; }
    inline bool PageIsComingSoon(int) { return false; }
}