#include "EffectUtility.hpp"
#include <stdexcept>

namespace Engine::ECS::EffectUtility {

namespace {
UtilityWeights getUtilityWeights(const EnemyAIProfile &profile)
{
	switch (profile) {
	case EnemyAIProfile::AggressiveMelee: {
		return {.offense = 1.5f, .recovery = 0.5f};
	}
	case EnemyAIProfile::Support: {
		return {.offense = 0.5f, .recovery = 1.5f};
	}
	// TODO: implement Enemy AI Profile for Debuffer and Buffer (and Buff and Debuff Effect in general)
	case EnemyAIProfile::Debuffer: {
		return {};
	}
	case EnemyAIProfile::Buffer: {
		return {};
	}
	case EnemyAIProfile::Neutral: {
		return {};
	}
	default: {
		throw std::invalid_argument("Unknown EnemyAIProfile supplied in EffectUtility");
	}
	}
}

float valuateConcreteEffectResult(const DamageEffectResult &effectResult, const UtilityWeights &weights)
{
	float value = 0.f;
	for (const auto &outcome : effectResult.outcomes) {
		const int effectiveDamage = outcome.dealtDamage;
		const float damageUtility = static_cast<float>(effectiveDamage) / static_cast<float>(outcome.targetMaxHP);
		const float killUtility = outcome.gotKilled ? 0.75f : 0.f;

		value += damageUtility + killUtility;
	}
	return value * weights.offense;
}

float valuateConcreteEffectResult(const HealingEffectResult &effectResult, const UtilityWeights &weights)
{
	float value = 0.f;
	for (const auto &outcome : effectResult.outcomes) {
		const float maxHP = static_cast<float>(outcome.targetMaxHP);
		const float hpRatio = static_cast<float>(outcome.targetPrevHP) / maxHP;
		const float healingUtility = static_cast<float>(outcome.healedHP) / maxHP;

		// boost the healing value based on how much HP a target has relatively to maxHP
		const float urgency = 2.f - hpRatio;
		value += healingUtility * urgency;
	}
	return value * weights.recovery;
}

float valuateConcreteEffectResult(const CostMPEffectResult &effectResult, const UtilityWeights &weights)
{
	// make mana cost generally less important than damage and healing
	constexpr float baseCostFactor = 0.3f;
	if (effectResult.consumedMP == 0) {
		return 0.f;
	}

	const float value = static_cast<float>(effectResult.consumedMP) / static_cast<float>(effectResult.actorMaxMP);
	return -value * baseCostFactor * weights.resourceCost;
}

float valuateConcreteEffectResult(const FleeEffectResult &, const UtilityWeights &)
{
	return 0.f;
}
} // namespace

float valuateEffectResult(const EffectResult &effectResult, const EnemyAIProfile &profile)
{
	const auto weights = getUtilityWeights(profile);
	return std::visit(
	    [&weights](const auto &concreteEffectResult) {
		    return valuateConcreteEffectResult(concreteEffectResult, weights);
	    },
	    effectResult);
}

} // namespace Engine::ECS::EffectUtility