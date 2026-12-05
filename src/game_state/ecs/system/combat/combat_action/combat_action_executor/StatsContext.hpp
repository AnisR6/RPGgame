#pragma once
#include "game_state/ecs/components/combat/StatsComponent.hpp"
#include "game_state/ecs/entity/Entity.hpp"
#include <vector>

struct CombatantStatsRef {
	Engine::ECS::Entity combatantEntity;
	StatsComponent &stats;
};

struct StatsContext {
	CombatantStatsRef actor;
	std::vector<CombatantStatsRef> targets;
};
