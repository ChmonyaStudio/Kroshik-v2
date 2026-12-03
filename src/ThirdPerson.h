#pragma once

namespace ThirdPerson {
    bool Init();
    void Run();
    void Shutdown();
    void SetActive(bool on);
    bool IsActive();
}