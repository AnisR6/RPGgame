#include "ActionSelection.hpp"

#include "game_state/ecs/system/combat/enemy_ai_system/EnemyAISystem.hpp"
#include "utility/EffectUtility.hpp"

#include <algorithm>
#include <random>

namespace Engine::ECS::ActionSelection {
namespace {
std::vector<CombatAction> possibleActions(const SystemContext &context,
                                          const ActionSelectionContext &actionSelectionContext)
{
	std::vector<CombatAction> posActions;
	const auto &targetResolver = actionSelectionContext.targetResolver;
	const auto &battleState = actionSelectionContext.battleState;
	const auto &actor = actionSelectionContext.actor;
	const auto &knownActions = actionSelectionContext.knownActionsComponent.knownActionEntities;

	for (const auto &action : knownActions) {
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

ScoredAction valuateAction(const CombatAction &action, const EnemyAIProfile &profile, CombatActionExecutor &executor)
{
	float value = 0.0f;
	const auto simulationResult = executor.execute(action, ExecutionMode::Simulate);

	for (const auto &effectResult : simulationResult) {
		value += EffectUtility::valuateEffectResult(effectResult, profile);
	}

	return {.action = action, .value = value};
}

std::vector<ScoredAction> valuateActions(const EnemyAIProfile &profile,
                                         const std::vector<CombatAction> &possibleActions,
                                         CombatActionExecutor &executor)
{
	std::vector<ScoredAction> result;
	result.reserve(possibleActions.size());
	for (const auto &possibleAction : possibleActions) {
		result.push_back(valuateAction(possibleAction, profile, executor));
	}

	return result;
}
} // namespace

CombatAction chooseAction(const SystemContext &context, const ActionSelectionContext &actionSelectionContext,
                          CombatActionExecutor &executor, std::mt19937 &rng)
{
	const auto actions = possibleActions(context, actionSelectionContext);

	if (actions.empty()) {
		throw std::runtime_error("EnemyAISystem: Enemy has no available actions");
	}

	auto valuatedActions = valuateActions(actionSelectionContext.enemyAiComponent.profile, actions, executor);

	std::sort(valuatedActions.begin(), valuatedActions.end());

	const float intelligence = actionSelectionContext.enemyAiComponent.intelligence;

	// the higher the intelligence of an enemy is the more likely it is to choose the highest valuated action
	std::bernoulli_distribution actGreedy(intelligence);
	if (actGreedy(rng)) {
		return valuatedActions.back().action;
	}

	// otherwise it chooses randomly from the 10 highest valuated actions
	constexpr std::size_t maxCandidates = 10;

	const std::size_t candidateCount = std::min(maxCandidates, valuatedActions.size());

	std::uniform_int_distribution selectCandidate(valuatedActions.size() - candidateCount, valuatedActions.size() - 1);

	return valuatedActions.at(selectCandidate(rng)).action;
}
} // namespace Engine::ECS::ActionSelection