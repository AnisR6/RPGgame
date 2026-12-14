#include "BattleExitSystem.hpp"

#include "application/combat/bus/BattleMessageBus.hpp"

namespace Engine::ECS {
BattleExitSystem::BattleExitSystem(BattleState &battleState, BattleMessageBus &battleMessageBus)
    : battleState(battleState), battleMessageBus(battleMessageBus)
{
	battleMessageBus.Subscribe<ShowBattleOutcomeDialogFinished>(
	    [this](const ShowBattleOutcomeDialogFinished &) { outcomeDialogFinished = true; });
}

void BattleExitSystem::Update(SystemContext &context, float deltaTime)
{
	const auto state = battleState.battlePhaseState.currentPhase;
	switch (state) {
	case BattlePhase::WonBattle: {
		HandleWon();
		break;
	}
	case BattlePhase::LostBattle: {
		HandleLost();
		break;
	}
	case BattlePhase::Fled: {
		HandleFled();
		break;
	}
	default: {
		return;
	}
	}

	if (outcomeDialogFinished) {
		battleMessageBus.Publish(BattleExitRequest{});
		outcomeDialogFinished = false;
	}
}

void BattleExitSystem::Reset()
{
	outcomeDialogFinished = false;
}

void BattleExitSystem::HandleWon()
{
	// TODO: receiving XP and item drops, showing level up dialog
}

void BattleExitSystem::HandleLost()
{
	// TODO: show defeat dialog and prompt whether to start again at last spawn point or get to the main menu
}

void BattleExitSystem::HandleFled()
{
	// TODO: show flee dialog and then leave battle without receiving XP or items
}

} // namespace Engine::ECS