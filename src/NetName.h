// NetName.h
#pragma once
#include <string>

namespace NetName {
    void Init();
    bool IsInitialized();

    void SetName(const std::string& name);
    std::string GetName();

    void SetEnabled(bool enabled);
    bool IsEnabled();
}