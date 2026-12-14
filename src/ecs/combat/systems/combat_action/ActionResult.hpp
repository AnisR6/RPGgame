#pragma once
#include "ecs/core/entity/Entity.hpp"
#include <variant>
#include <vector>

struct DamageOutcome {
	Engine::ECS::Entity targetEntity;
	int dealtDamage{};
	int targetMaxHP{};
	bool gotKilled{};
};

struct HealingOutcome {
	Engine::ECS::Entity targetEntity;
	int healedHP{};
	int targetPrevHP{};
	int targetMaxHP{};
};

enum class FleeOutcome { Fled, CouldNotFlee };

struct DamageEffectResult {
	std::vector<DamageOutcome> outcomes;
};

struct HealingEffectResult {
	std::vector<HealingOutcome> outcomes;
};

struct CostMPEffectResult {
	int consumedMP;
	int actorMaxMP;
};

struct FleeEffectResult {
	FleeOutcome fleeOutcome;
};

using EffectResult = std::variant<DamageEffectResult, HealingEffectResult, CostMPEffectResult, FleeEffectResult>;

using ActionResult = std::vector<EffectResult>;