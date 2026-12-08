#pragma once
#include "../CombatAction.hpp"
#include "StatsContext.hpp"
#include "game_state/ecs/components/combat/StatsComponent.hpp"
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"
#include "game_state/ecs/world/World.hpp"

enum class ExecutionMode { Execute, Simulate };

class CombatActionExecutor {
  private:
	Engine::ECS::World &world;

	[[nodiscard]] StatsComponent &getStats(Engine::ECS::Entity combatantEntity);
	[[nodiscard]] const StatsComponent &getStats(Engine::ECS::Entity combatantEntity) const;

  public:
	explicit CombatActionExecutor(Engine::ECS::World &world) : world(world) {}
	ActionResult execute(const CombatAction &action, ExecutionMode executionMode);
};