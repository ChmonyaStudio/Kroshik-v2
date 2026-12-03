// SpectatorList.h
#pragma once
#include "imgui/imgui.h"
#include <cstdint>
namespace SpectatorList {
	void Init();
	void Render();
	int  GetCount();          // всего спектаторов
	int  GetWatcherCount();   // смотрят на меня
	bool IsAnyWatching();     // есть хоть один спектатор
	bool IsWatchingMe();      // кто-то смотрит на локального
	void OnRoundChange();
	void OnLocalDeath();
}