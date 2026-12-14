#pragma once
#include "ecs/combat/systems/BattleState.hpp"
#include "ecs/core/systems/ISystem.hpp"

namespace Engine::ECS {
class BattleExitSystem : public ISystem {
  private:
	BattleState &battleState;

  public:
	explicit BattleExitSystem(BattleState &battleState);
	void Update(SystemContext &context, float deltaTime) override;
};
} // namespace Engine::ECS