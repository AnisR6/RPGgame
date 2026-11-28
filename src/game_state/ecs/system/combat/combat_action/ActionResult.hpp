#pragma once
#include <variant>
#include <vector>

struct DamageEffectResult {
	int dealtDamage;
	bool killable;
};

struct HealingEffectResult {
	int healedHP;
};

struct CostMPEffectResult {};

using EffectResult = std::variant<DamageEffectResult, HealingEffectResult, CostMPEffectResult>;

using ActionResult = std::vector<EffectResult>;