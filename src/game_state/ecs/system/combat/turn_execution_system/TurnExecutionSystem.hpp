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
	CheckBattleOutcome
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

	void startNextAction(const SystemContext &context);
	void startPreActionDialog(const CombatAction &action);
	void startAnimation(const CombatAction &action);
	void finishTurn(const SystemContext &context);
	void finishBattle(BattleOutcome outcome);

  public:
	TurnExecutionSystem(BattleState &battleState, BattleMessageBus &messageBus, CombatActionExecutor &executor,
	                    const TargetResolver &targetResolver)
	    : battleState(battleState), battleMessageBus(messageBus), executor(executor), targetResolver(targetResolver)
	{
		battleMessageBus.subscribe<ShowPreActionDialogFinished>([this](const ShowPreActionDialogFinished &) {
			if (executionState == ExecutionState::ShowPreActionDialog) {
				preActionDialogFinished = true;
			}
		});
		battleMessageBus.subscribe<ShowPostActionDialogFinished>([this](const ShowPostActionDialogFinished &) {
			if (executionState == ExecutionState::ShowPostActionDialog) {
				postActionDialogFinished = true;
			}
		});
		battleMessageBus.subscribe<PlayBattleAnimationFinished>([this](const PlayBattleAnimationFinished &) {
			if (executionState == ExecutionState::PlayAnimation) {
				animationFinished = true;
			}
		});
	}

	void Update(SystemContext &context, float deltaTime) override
	{
		if (battleState.battlePhaseState.currentPhase != BattlePhase::ExecuteTurn) {
			return;
		}

		auto &actions = battleState.roundActionsState.roundActions;
		switch (executionState) {
		case ExecutionState::Idle: {
			std::ranges::stable_sort(actions, [&context](const CombatAction &a, const CombatAction &b) {
				const auto &statsA = context.GetComponent<StatsComponent>(a.actorEntity);
				const auto &statsB = context.GetComponent<StatsComponent>(b.actorEntity);
				return statsA.speed > statsB.speed;
			});

			currentActionIndex = 0;
			startNextAction(context);
			return;
		}
		case ExecutionState::ShowPreActionDialog: {
			if (!preActionDialogFinished) {
				return;
			}

			preActionDialogFinished = false;
			executionState = ExecutionState::ExecuteAction;
			return;
		}
		case ExecutionState::ExecuteAction: {

			// check if actor is still alive before executing their action
			const CombatAction &action = actions.at(currentActionIndex);

			executor.execute(action, ExecutionMode::Execute);

			const auto &partyMembers = battleState.turnOrderState.playerPartyEntities;
			const auto &enemies = battleState.turnOrderState.enemyEntities;
			std::vector<Entity> combatants;
			combatants.reserve(partyMembers.size() + enemies.size());
			combatants.insert(combatants.end(), partyMembers.cbegin(), partyMembers.cend());
			combatants.insert(combatants.end(), enemies.cbegin(), enemies.cend());

			DeathSystem::Update(context, combatants);

			startAnimation(action);
			return;
		}

		case ExecutionState::PlayAnimation: {
			if (!animationFinished) {
				return;
			}

			animationFinished = false;
			executionState = ExecutionState::ShowPostActionDialog;
			return;
		}
		case ExecutionState::ShowPostActionDialog: {
			if (!postActionDialogFinished) {
				return;
			}

			postActionDialogFinished = false;
			executionState = ExecutionState::CheckBattleOutcome;
			return;
		}
		case ExecutionState::CheckBattleOutcome: {
			const auto outcome = BattleOutcomeEvaluator::evaluate(context, battleState);
			if (outcome != BattleOutcome::Ongoing) {
				finishBattle(outcome);
				return;
			}

			++currentActionIndex;
			startNextAction(context);
			return;
		}
		}
	}
};
} // namespace Engine::ECS