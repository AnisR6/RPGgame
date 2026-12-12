#pragma once

#include "ecs/combat/systems/BattleState.hpp"
#include "ecs/combat/systems/combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "ecs/core/systems/ISystem.hpp"
#include "ecs/core/systems/SystemContext.hpp"

#include <random>

namespace Engine::ECS {
class EnemyAISystem : public ISystem {
  private:
	BattleState &battleState;
	CombatActionExecutor &executor;
	std::mt19937 rng{std::random_device{}()};

  public:
	EnemyAISystem(BattleState &battleState, CombatActionExecutor &executor);
	void Update(SystemContext &context, float deltaTime) override;
};
} // namespace Engine::ECS