#include "EnemyAISystem.hpp"
#include "../../components/EnemyAIComponent.hpp"
#include "../target_resolver/TargetResolver.hpp"
#include "action_selection/ActionSelection.hpp"

namespace Engine::ECS {

EnemyAISystem::EnemyAISystem(BattleState &battleState, CombatActionExecutor &executor)
    : battleState(battleState), executor(executor)
{
}

void EnemyAISystem::Update(SystemContext &context, float)
{
	if (battleState.battlePhaseState.currentPhase != BattlePhase::EnemyAITurn) {
		return;
	}
	const auto query =
	    context.CreateQuery<Including<EnemyAIComponent, KnownActionsComponent>, Excluding<DeadComponent>>();

	query.ForEach([this, &context](const Entity actor, const EnemyAIComponent &ai,
	                               const KnownActionsComponent &knownActions) {
		const ActionSelectionContext actionSelectionContext{
		    .battleState = battleState, .knownActionsComponent = knownActions, .enemyAiComponent = ai, .actor = actor};

		const auto chosenAction =
		    Engine::ECS::ActionSelection::chooseAction(context, actionSelectionContext, executor, rng);

		battleState.roundActionsState.roundActions.push_back(chosenAction);
	});

	battleState.battlePhaseState.currentPhase = BattlePhase::ExecuteTurn;
}

} // namespace Engine::ECS