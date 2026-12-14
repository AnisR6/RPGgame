#include "EffectApplication.hpp"

#include "ecs/combat/systems/combat_action/ActionResult.hpp"
#include "ecs/combat/systems/combat_action/combat_action_executor/StatsContext.hpp"

namespace Engine::ECS::EffectApplication {

namespace {
[[nodiscard]] EffectResult applyEffect(const DamageEffect &effect, const StatsContext &statsContext)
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
		                    .targetMaxHP = stats.maxHP,
		                    .gotKilled = previousHP > 0 && stats.currHP == 0});
	}
	return DamageEffectResult{std::move(outcomes)};
}

[[nodiscard]] EffectResult applyEffect(const HealingEffect &effect, const StatsContext &statsContext)
{
	std::vector<HealingOutcome> outcomes;
	const auto &actorStats = statsContext.actor.stats;
	for (const auto &[combatantEntity, stats] : statsContext.targets) {
		const auto healingPower = effect.power + actorStats.magic;
		const auto previousHP = stats.currHP;
		stats.currHP = std::min(stats.maxHP, stats.currHP + healingPower);

		outcomes.push_back({.targetEntity = combatantEntity,
		                    .healedHP = stats.currHP - previousHP,
		                    .targetPrevHP = previousHP,
		                    .targetMaxHP = stats.maxHP});
	}
	return HealingEffectResult{std::move(outcomes)};
}

[[nodiscard]] EffectResult applyEffect(const CostMPEffect &effect, const StatsContext &statsContext)
{
	auto &actorStats = statsContext.actor.stats;
	const auto previousMP = actorStats.currMP;
	actorStats.currMP = std::max(0, actorStats.currMP - effect.mpCost);
	return CostMPEffectResult{.consumedMP = previousMP - actorStats.currMP, .actorMaxMP = actorStats.maxHP};
}

EffectResult applyEffect(const FleeEffect &, const StatsContext &)
{
	// TODO: likelihood of successful fleeing depends on stats / level
	return FleeEffectResult{FleeOutcome::Fled};
}
} // namespace

ActionResult applyEffects(const ActionEffectsComponent &actionEffectsComponent, const StatsContext &statsContext)
{
	ActionResult result;
	result.reserve(actionEffectsComponent.actionEffects.size());
	for (const auto &effect : actionEffectsComponent.actionEffects) {
		result.push_back(std::visit(
		    [&statsContext](const auto &concreteEffect) { return applyEffect(concreteEffect, statsContext); }, effect));
	}
	return result;
}
} // namespace Engine::ECS::EffectApplication
