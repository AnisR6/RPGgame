#pragma once
#include "../combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "BattleOutcomeEvaluator.hpp"
#include "application/bus/BattleMessageBus.hpp"
#include "game_state/ecs/system/ISystem.hpp"
#include "game_state/ecs/system/combat/battle_state/BattleState.hpp"
#include "game_state/ecs/system/combat/death_system/DeathSystem.hpp"
#include "game_state/ecs/system/combat/target_resolver/TargetResolver.hpp"

#include <algorithm>

namespace Engine::ECS {

enum class ExecutionState {
	Idle,
	ShowPreActionDialog,
	ExecuteAction,
	ShowPostActionDialog,
	PlayAnimation,
	CheckBattleOutcome,
};

class TurnExecutionSystem : public ISystem {
  private:
	BattleState &battleState;
	BattleMessageBus &battleMessageBus;
	CombatActionExecutor &executor;
	const TargetResolver &targetResolver;
	ExecutionState executionState = ExecutionState::Idle;
	bool preActionDialogFinished = false;
	bool postActionDialogFinished = false;
	bool animationFinished = false;
	std::size_t currentActionIndex = 0;
	ActionResult currentActionResult;

	void startNextAction(const SystemContext &context);
	void startPreActionDialog(const CombatAction &action);
	void startPostActionDialog();
	void startAnimation(const CombatAction &action);

	static void sortActions(const SystemContext &context, std::vector<CombatAction> &actions);
	void executeCurrentAction(SystemContext &context);

	void finishTurn(const SystemContext &context);
	void finishBattle(const BattleOutcome &outcome) const;

  public:
	TurnExecutionSystem(BattleState &battleState, BattleMessageBus &messageBus, CombatActionExecutor &executor,
	                    const TargetResolver &targetResolver);
	void Update(SystemContext &context, float deltaTime) override;
};
} // namespace Engine::ECS