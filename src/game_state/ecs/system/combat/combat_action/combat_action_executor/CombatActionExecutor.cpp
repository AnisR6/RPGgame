#include "CombatActionExecutor.hpp"
#include "effect_application/EffectApplication.hpp"
#include "game_state/ecs/components/combat/StatsComponent.hpp"

ActionResult CombatActionExecutor::execute(const CombatAction &action, const ExecutionMode executionMode)
{
	const auto &actionEffects = world.GetComponent<ActionEffectsComponent>(action.actionEntity);
	if (executionMode == ExecutionMode::Simulate) {
		auto copiedActorStats = getStats(action.actorEntity);

		std::vector<StatsComponent> copiedTargetStats;
		copiedTargetStats.reserve(action.targetEntities.size());

		std::vector<CombatantStatsRef> targets;
		targets.reserve(action.targetEntities.size());

		for (const auto targetEntity : action.targetEntities) {
			if (targetEntity == action.actorEntity) {
				targets.push_back({.combatantEntity = targetEntity, .stats = copiedActorStats});
			} else {
				copiedTargetStats.push_back(getStats(targetEntity));
				targets.push_back({.combatantEntity = targetEntity, .stats = copiedTargetStats.back()});
			}
		}

		const StatsContext copiedStatsContext{
		    .actor = {.combatantEntity = action.actorEntity, .stats = copiedActorStats}, .targets = std::move(targets)};
		return Engine::ECS::EffectApplication::applyEffects(actionEffects, copiedStatsContext);
	}
	if (executionMode == ExecutionMode::Execute) {
		std::vector<CombatantStatsRef> targets;
		targets.reserve(action.targetEntities.size());
		for (const auto targetEntity : action.targetEntities) {
			targets.push_back({.combatantEntity = targetEntity, .stats = getStats(targetEntity)});
		}

		const StatsContext originalStatsContext{
		    .actor = {.combatantEntity = action.actorEntity, .stats = getStats(action.actorEntity)},
		    .targets = std::move(targets)};
		return Engine::ECS::EffectApplication::applyEffects(actionEffects, originalStatsContext);
	}
	return {};
}

StatsComponent &CombatActionExecutor::getStats(const Engine::ECS::Entity combatantEntity)
{
	return world.GetComponent<StatsComponent>(combatantEntity);
}

const StatsComponent &CombatActionExecutor::getStats(const Engine::ECS::Entity combatantEntity) const
{
	return world.GetComponent<StatsComponent>(combatantEntity);
}
