#pragma once
#include "game_logic/modes/game_mode/battle_mode/BattleMode.hpp"
#include "game_state/ecs/system/ISystem.hpp"

#include <random>

namespace Engine::ECS {
class EnemyAISystem : public ISystem {
  private:
	BattleState &battleState;
	const TargetResolver &targetResolver;
	CombatActionExecutor &executor;
	std::mt19937 rng{std::random_device{}()};

  public:
	EnemyAISystem(BattleState &battleState, const TargetResolver &targetResolver, CombatActionExecutor &executor);
	void Update(SystemContext &context, float deltaTime) override;
};
} // namespace Engine::ECS