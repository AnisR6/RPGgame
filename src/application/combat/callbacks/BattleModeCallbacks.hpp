#pragma once
#include <functional>

struct BattleModeCallbacks {
	std::function<void()> onBattleEnd;
};