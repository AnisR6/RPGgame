#include "EffectApplication.hpp"

#include "ecs/combat/systems/combat_action/ActionResult.hpp"
#include "ecs/combat/systems/combat_action/combat_action_executor/StatsContext.hpp"

#include <algorithm>
#include <random>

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

EffectResult applyEffect(const FleeEffect &, const StatsContext &statsContext)
{
	const auto &actorStats = statsContext.actor.stats;
	float enemyPartySpeed = 0.0f;
	for (const auto &enemy : statsContext.targets) {
		enemyPartySpeed += static_cast<float>(enemy.stats.speed);
	}
	const float avgEnemySpeed = enemyPartySpeed / static_cast<float>(statsContext.targets.size());
	const float actorSpeed = actorStats.speed;

	const float chance = std::ranges::clamp(0.50f + (actorSpeed - avgEnemySpeed) * 0.02f, 0.10f, 0.90f);

	static std::mt19937 rng{std::random_device{}()};
	std::uniform_real_distribution dist(0.0f, 1.0f);
	if (dist(rng) < chance) {
		return FleeEffectResult{FleeOutcome::Fled};
	}
	return FleeEffectResult{FleeOutcome::CouldNotFlee};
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
