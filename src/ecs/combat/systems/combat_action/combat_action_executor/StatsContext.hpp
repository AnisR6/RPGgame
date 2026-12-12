#pragma once
#include "ecs/combat/components/StatsComponent.hpp"
#include <vector>

struct CombatantStatsRef {
	Engine::ECS::Entity combatantEntity;
	StatsComponent &stats;
};

struct StatsContext {
	CombatantStatsRef actor;
	std::vector<CombatantStatsRef> targets;
};
