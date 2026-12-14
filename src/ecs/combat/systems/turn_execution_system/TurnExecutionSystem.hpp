#pragma once
#include "../combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "BattleOutcomeEvaluator.hpp"
#include "application/combat/bus/BattleMessageBus.hpp"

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
	ExecutionState executionState = ExecutionState::Idle;
	bool preActionDialogFinished = false;
	bool postActionDialogFinished = false;
	bool escaped = false;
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
	void finishBattle(const BattleOutcome &outcome);

  public:
	TurnExecutionSystem(BattleState &battleState, BattleMessageBus &messageBus, CombatActionExecutor &executor);
	void Update(SystemContext &context, float deltaTime) override;
	void Reset() override;
};
} // namespace Engine::ECS