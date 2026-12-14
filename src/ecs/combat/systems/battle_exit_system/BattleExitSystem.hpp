#pragma once
#include "application/combat/bus/BattleMessageBus.hpp"
#include "ecs/combat/systems/BattleState.hpp"
#include "ecs/core/systems/ISystem.hpp"

namespace Engine::ECS {
class BattleExitSystem : public ISystem {
  private:
	BattleState &battleState;
	BattleMessageBus &battleMessageBus;
	bool outcomeDialogFinished = false;

	void HandleWon();
	void HandleLost();
	void HandleFled();

  public:
	BattleExitSystem(BattleState &battleState, BattleMessageBus &battleMessageBus);
	void Update(SystemContext &context, float deltaTime) override;
	void Reset() override;
};
} // namespace Engine::ECS