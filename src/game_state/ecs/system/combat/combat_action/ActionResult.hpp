#pragma once
#include <string>
#include <variant>
#include <vector>

struct DamageEffectResult {
	std::string targetName;
	int dealtDamage;
	bool gotKilled;
};

struct HealingEffectResult {
	int healedHP;
};

struct CostMPEffectResult {};

using EffectResult = std::variant<DamageEffectResult, HealingEffectResult, CostMPEffectResult>;

using ActionResult = std::vector<EffectResult>;