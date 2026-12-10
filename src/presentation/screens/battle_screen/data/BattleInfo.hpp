#pragma once
#include "application/menu_entries/CombatantMenuEntry.hpp"
#include <vector>

struct BattleInfo {
	std::vector<CombatantMenuEntry> playerParty;
	std::vector<CombatantMenuEntry> enemies;
	std::size_t currentPartyMemberIndex = 0;
};
