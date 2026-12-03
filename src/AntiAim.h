// AntiAim.h
#pragma once

namespace AntiAim {
    void Init();
    void Run();                       // совместимость (пусто)
    void OnCreateMove(void* pCmd);    // не пишет углы (камера не крутится)
    void OnPostThink();               // ★ пишет m_angEyeAngles + AnimBreak
    void PostTick();                  // совместимость — вызывает OnPostThink

}