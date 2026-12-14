#include "TurnExecutionSystem.hpp"

#include "ecs/combat/systems/DeathRules.hpp"
#include "ecs/combat/systems/TurnOrder.hpp"
#include "ecs/combat/systems/target_resolver/TargetResolver.hpp"

namespace Engine::ECS {

TurnExecutionSystem::TurnExecutionSystem(BattleState &battleState, BattleMessageBus &messageBus,
                                         CombatActionExecutor &executor)
    : battleState(battleState), battleMessageBus(messageBus), executor(executor)
{
	battleMessageBus.Subscribe<ShowPreActionDialogFinished>([this](const ShowPreActionDialogFinished &) {
		if (executionState == ExecutionState::ShowPreActionDialog) {
			preActionDialogFinished = true;
		}
	});
	battleMessageBus.Subscribe<ShowPostActionDialogFinished>([this](const ShowPostActionDialogFinished &) {
		if (executionState == ExecutionState::ShowPostActionDialog) {
			postActionDialogFinished = true;
		}
	});
	battleMessageBus.Subscribe<PlayBattleAnimationFinished>([this](const PlayBattleAnimationFinished &) {
		if (executionState == ExecutionState::PlayAnimation) {
			animationFinished = true;
		}
	});
}

void TurnExecutionSystem::Update(SystemContext &context, float deltaTime)
{
	if (battleState.battlePhaseState.currentPhase != BattlePhase::ExecuteTurn) {
		return;
	}

	switch (executionState) {
	case ExecutionState::Idle: {
		auto &actions = battleState.roundActionsState.roundActions;
		sortActions(context, actions);
		currentActionIndex = 0;
		startNextAction(context);
		return;
	}
	case ExecutionState::ShowPreActionDialog: {
		if (preActionDialogFinished) {
			executionState = ExecutionState::ExecuteAction;
		}
		return;
	}
	case ExecutionState::ExecuteAction: {
		executeCurrentAction(context);
		return;
	}

	case ExecutionState::PlayAnimation: {
		if (animationFinished) {
			startPostActionDialog();
		}
		return;
	}
	case ExecutionState::ShowPostActionDialog: {
		if (postActionDialogFinished) {
			executionState = ExecutionState::CheckBattleOutcome;
		}
		return;
	}
	case ExecutionState::CheckBattleOutcome: {
		if (escaped) {
			escaped = false;
			finishBattle(BattleOutcome::Escaped);
			return;
		}

		const auto outcome = BattleOutcomeEvaluator::evaluate(context, battleState);
		if (outcome != BattleOutcome::Ongoing) {
			finishBattle(outcome);
			return;
		}
		++currentActionIndex;
		startNextAction(context);
	}
	}
}

void TurnExecutionSystem::startPreActionDialog(const CombatAction &action)
{
	preActionDialogFinished = false;
	executionState = ExecutionState::ShowPreActionDialog;
	battleMessageBus.Publish(ShowPreActionDialogRequest{action});
}

void TurnExecutionSystem::startPostActionDialog()
{
	postActionDialogFinished = false;
	executionState = ExecutionState::ShowPostActionDialog;
	battleMessageBus.Publish(ShowPostActionDialogRequest{std::move(currentActionResult)});
}

void TurnExecutionSystem::startAnimation(const CombatAction &action)
{
	animationFinished = false;
	executionState = ExecutionState::PlayAnimation;
	battleMessageBus.Publish(PlayBattleAnimationRequest{action});
}

void TurnExecutionSystem::startNextAction(const SystemContext &context)
{
	auto &actions = battleState.roundActionsState.roundActions;

	while (currentActionIndex < actions.size()) {
		auto &action = actions.at(currentActionIndex);

		if (context.HasComponent<DeadComponent>(action.actorEntity)) {
			++currentActionIndex;
			continue;
		}

		if (!TargetResolver::Retarget(battleState, action, context)) {
			++currentActionIndex;
			continue;
		}

		startPreActionDialog(action);
		return;
	}
	// No actions left
	finishTurn(context);
}

void TurnExecutionSystem::sortActions(const SystemContext &context, std::vector<CombatAction> &actions)
{
	std::ranges::stable_sort(actions, [&context](const CombatAction &a, const CombatAction &b) {
		const auto &statsA = context.GetComponent<StatsComponent>(a.actorEntity);
		const auto &statsB = context.GetComponent<StatsComponent>(b.actorEntity);
		return statsA.speed > statsB.speed;
	});
}

void TurnExecutionSystem::executeCurrentAction(SystemContext &context)
{
	// check if actor is still alive before executing their action
	const auto &action = battleState.roundActionsState.roundActions.at(currentActionIndex);

	currentActionResult = executor.execute(action, ExecutionMode::Execute);

	for (const auto &result : currentActionResult) {
		if (const auto *fleeResult = std::get_if<FleeEffectResult>(&result)) {
			if (fleeResult->fleeOutcome == FleeOutcome::Fled) {
				escaped = true;
			}
		}
	}

	const auto &partyMembers = battleState.turnOrderState.playerPartyEntities;
	const auto &enemies = battleState.turnOrderState.enemyEntities;
	std::vector<Entity> combatants;
	combatants.reserve(partyMembers.size() + enemies.size());
	combatants.insert(combatants.end(), partyMembers.cbegin(), partyMembers.cend());
	combatants.insert(combatants.end(), enemies.cbegin(), enemies.cend());

	DeathRules::UpdateDeadComponents(context, combatants);

	startAnimation(action);
}

void TurnExecutionSystem::finishTurn(const SystemContext &context)
{
	battleState.roundActionsState.roundActions.clear();
	currentActionIndex = 0;
	preActionDialogFinished = false;
	animationFinished = false;
	postActionDialogFinished = false;
	executionState = ExecutionState::Idle;

	const auto &turnOrder = battleState.turnOrderState;
	battleState.turnOrderState.currentActorIndex =
	    TurnOrder::FindNextLivingPartyMemberIndex(turnOrder.playerPartyEntities, 0, context);
	battleState.battlePhaseState.currentPhase = BattlePhase::PlayerTurn;

	battleMessageBus.Publish(PlayerTurnStarted{});
}

void TurnExecutionSystem::finishBattle(const BattleOutcome &outcome) const
{
	if (outcome == BattleOutcome::Ongoing) {
		return;
	}

	battleState.battlePhaseState.currentPhase =
	    outcome == BattleOutcome::Victory ? BattlePhase::WonBattle : BattlePhase::LostBattle;

	switch (outcome) {

	case BattleOutcome::Ongoing: {
		return;
	}
	case BattleOutcome::Victory: {
		battleState.battlePhaseState.currentPhase = BattlePhase::WonBattle;
		break;
	}
	case BattleOutcome::Defeat: {
		battleState.battlePhaseState.currentPhase = BattlePhase::LostBattle;
		break;
	}
	case BattleOutcome::Escaped: {
		battleState.battlePhaseState.currentPhase = BattlePhase::Fled;
		break;
	}
	}

	battleState.roundActionsState.roundActions.clear();
	battleMessageBus.Publish(ShowBattleOutcomeDialogRequest{outcome});
}
} // namespace Engine::ECS