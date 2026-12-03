#include "EnemyAISystem.hpp"
#include "../target_resolver/TargetResolver.hpp"
#include "game_state/ecs/components/combat/TargetScopeComponent.hpp"
#include <algorithm>

namespace Engine::ECS {

EnemyAISystem::EnemyAISystem(BattleState &battleState, const TargetResolver &targetResolver,
                             CombatActionExecutor &executor)
    : battleState(battleState), targetResolver(targetResolver), executor(executor)
{
}

void EnemyAISystem::Update(SystemContext &context, float deltaTime)
{
	if (battleState.battlePhaseState.currentPhase != BattlePhase::EnemyAITurn) {
		return;
	}
	const auto query = context.CreateQuery<Including<EnemyAIComponent, KnownActionsComponent, StatsComponent>,
	                                       Excluding<DeadComponent>>();

	query.ForEach([this, &context](const Entity actor, const EnemyAIComponent &ai,
	                               const KnownActionsComponent &knownActions, const StatsComponent &stats) {
		const auto bestAction =
		    chooseHighestValuatedAction(context, actor, ai.profile, knownActions.knownActionEntities);

		battleState.roundActionsState.roundActions.push_back(bestAction);
	});

	battleState.battlePhaseState.currentPhase = BattlePhase::ExecuteTurn;
}

std::vector<CombatAction> EnemyAISystem::possibleActions(const SystemContext &context, const Entity actor,
                                                         const std::vector<Entity> &knownActions) const
{
	std::vector<CombatAction> posActions;
	for (const auto action : knownActions) {
		const auto targetScope = context.GetComponent<TargetScopeComponent>(action).targetScope;

		// the allies and enemies are seen from the actor's perspective
		const auto targetGroups = targetResolver.resolve(targetScope, actor, battleState.turnOrderState.enemyEntities,
		                                                 battleState.turnOrderState.playerPartyEntities);

		for (const auto &targets : targetGroups) {
			posActions.push_back({.actorEntity = actor, .targetEntities = targets, .actionEntity = action});
		}
	}

	return posActions;
}

float EnemyAISystem::valuateEffectResult(const EffectResult &effectResult)
{
	return std::visit(
	    [this](const auto &concreteEffectResult) { return valuateConcreteEffectResult(concreteEffectResult); },
	    effectResult);
}

// TODO: implement valuation functions for each individual EffectResult
float EnemyAISystem::valuateConcreteEffectResult(const DamageEffectResult &effectResult)
{
	return 0.f;
}
float EnemyAISystem::valuateConcreteEffectResult(const HealingEffectResult &effectResult)
{
	return 0.f;
}
float EnemyAISystem::valuateConcreteEffectResult(const CostMPEffectResult &effectResult)
{
	return 0.f;
}

ScoredAction EnemyAISystem::valuateAction(const SystemContext &context, const CombatAction &action,
                                          const EnemyAIProfile &profile)
{
	float value = 0.0f;

	const auto simulationResult = executor.execute(action, ExecutionMode::Simulate);

	for (const auto &effectResult : simulationResult) {
		value += valuateEffectResult(effectResult);
	}
	return {.action = action, .value = value};
}

std::vector<ScoredAction> EnemyAISystem::valuateActions(const SystemContext &context, const EnemyAIProfile &profile,
                                                        const std::vector<CombatAction> &possibleActions)
{
	std::vector<ScoredAction> result;
	result.reserve(possibleActions.size());
	for (const auto &possibleAction : possibleActions) {
		result.push_back(valuateAction(context, possibleAction, profile));
	}

	return result;
}

CombatAction EnemyAISystem::chooseHighestValuatedAction(const SystemContext &context, const Entity &actor,
                                                        const EnemyAIProfile &profile,
                                                        const std::vector<Entity> &knownActions)
{
	const auto actions = possibleActions(context, actor, knownActions);

	if (actions.empty()) {
		throw std::runtime_error("EnemyAISystem: Enemy has no available actions");
	}

	auto valuatedActions = valuateActions(context, profile, actions);

	std::sort(valuatedActions.begin(), valuatedActions.end());

	return valuatedActions.back().action;
}
} // namespace Engine::ECS