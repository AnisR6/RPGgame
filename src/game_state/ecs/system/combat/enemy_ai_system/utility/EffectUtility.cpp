#include "EffectUtility.hpp"

namespace Engine::ECS::EffectUtility {

namespace {
float valuateConcreteEffectResult(const DamageEffectResult &effectResult)
{
	float value = 0.f;
	for (const auto &outcome : effectResult.outcomes) {
		const int effectiveDamage = outcome.dealtDamage;
		const float damageUtility = static_cast<float>(effectiveDamage) / static_cast<float>(outcome.targetMaxHP);
		const float killUtility = outcome.gotKilled ? 0.75f : 0.f;

		value += damageUtility + killUtility;
	}
	return value;
}

float valuateConcreteEffectResult(const HealingEffectResult &effectResult)
{
	float value = 0.f;
	for (const auto &outcome : effectResult.outcomes) {
		value += outcome.healedHP;
	}
	return value;
}

float valuateConcreteEffectResult(const CostMPEffectResult &effectResult)
{
	float value = 0.f;
	value -= effectResult.consumedMP;
	return value;
}
} // namespace

float valuateEffectResult(const EffectResult &effectResult)
{
	return std::visit(
	    [](const auto &concreteEffectResult) { return valuateConcreteEffectResult(concreteEffectResult); },
	    effectResult);
}

} // namespace Engine::ECS::EffectUtility