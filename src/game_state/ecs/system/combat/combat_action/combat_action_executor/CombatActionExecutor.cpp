#include "CombatActionExecutor.hpp"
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
		return applyEffects(actionEffects, copiedStatsContext);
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
		return applyEffects(actionEffects, originalStatsContext);
	}
	return {};
}

ActionResult CombatActionExecutor::applyEffects(const ActionEffectsComponent &actionEffectsComponent,
                                                const StatsContext &statsContext)
{
	ActionResult result;
	result.reserve(actionEffectsComponent.actionEffects.size());
	for (const auto &effect : actionEffectsComponent.actionEffects) {
		result.push_back(std::visit(
		    [&statsContext](const auto &concreteEffect) { return applyEffect(concreteEffect, statsContext); }, effect));
	}
	return result;
}
EffectResult CombatActionExecutor::applyEffect(const DamageEffect &effect, const StatsContext &statsContext)
{
	std::vector<DamageOutcome> outcomes;
	const auto &actorStats = statsContext.actor.stats;
	for (const auto &[combatantEntity, stats] : statsContext.targets) {
		const auto damage = effect.magical ? effect.power + actorStats.magic - stats.resistance
		                                   : effect.power + actorStats.attack - stats.defense;
		const auto previousHP = stats.currHP;
		stats.currHP = std::max(0, stats.currHP - std::max(0, damage));

		outcomes.push_back({.targetEntity = combatantEntity,
		                    .dealtDamage = previousHP - stats.currHP,
		                    .gotKilled = previousHP > 0 && stats.currHP == 0});
	}
	return DamageEffectResult{std::move(outcomes)};
}

EffectResult CombatActionExecutor::applyEffect(const HealingEffect &effect, const StatsContext &statsContext)
{
	std::vector<HealingOutcome> outcomes;
	const auto &actorStats = statsContext.actor.stats;
	for (const auto &[combatantEntity, stats] : statsContext.targets) {
		const auto healingPower = effect.power + actorStats.magic;
		const auto previousHP = stats.currHP;
		stats.currHP = std::min(stats.maxHP, stats.currHP + healingPower);

		outcomes.push_back({.targetEntity = combatantEntity, .healedHP = stats.currHP - previousHP});
	}
	return HealingEffectResult{std::move(outcomes)};
}

EffectResult CombatActionExecutor::applyEffect(const CostMPEffect &effect, const StatsContext &statsContext)
{
	auto &actorStats = statsContext.actor.stats;
	const auto previousMP = actorStats.currMP;
	actorStats.currMP = std::max(0, actorStats.currMP - effect.mpCost);
	return CostMPEffectResult{.consumedMP = previousMP - actorStats.currMP};
}

StatsComponent &CombatActionExecutor::getStats(const Engine::ECS::Entity combatantEntity)
{
	return world.GetComponent<StatsComponent>(combatantEntity);
}

const StatsComponent &CombatActionExecutor::getStats(const Engine::ECS::Entity combatantEntity) const
{
	return world.GetComponent<StatsComponent>(combatantEntity);
}
