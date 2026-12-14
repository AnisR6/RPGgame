#include "BattleExitSystem.hpp"

namespace Engine::ECS {
BattleExitSystem::BattleExitSystem(BattleState &battleState) : battleState(battleState) {}

void BattleExitSystem::Update(SystemContext &context, float deltaTime)
{
	const auto state = battleState.battlePhaseState.currentPhase;
	if (state == BattlePhase::WonBattle || state == BattlePhase::LostBattle || state == BattlePhase::Fled) {
	}
}
} // namespace Engine::ECS