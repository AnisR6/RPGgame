#include "BattleExitSystem.hpp"

#include "application/combat/bus/BattleMessageBus.hpp"

namespace Engine::ECS {
BattleExitSystem::BattleExitSystem(BattleState &battleState, BattleMessageBus &battleMessageBus)
    : battleState(battleState), battleMessageBus(battleMessageBus)
{
}

void BattleExitSystem::Update(SystemContext &context, float deltaTime)
{
	const auto state = battleState.battlePhaseState.currentPhase;
	switch (state) {

	case BattlePhase::WonBattle: {
		HandleWon();
	}
	case BattlePhase::LostBattle: {
		HandleLost();
	}
	case BattlePhase::Fled: {
		HandleFled();
	}
	default: {
		return;
	}
	}
}

void BattleExitSystem::HandleWon() {}

void BattleExitSystem::HandleLost() {}

void BattleExitSystem::HandleFled() {}

} // namespace Engine::ECS