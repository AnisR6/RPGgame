#pragma once
#include "game_state/ecs/entity/Entity.hpp"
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

using EffectResult = std::variant<DamageEffectResult, HealingEffectResult, CostMPEffectResult>;

using ActionResult = std::vector<EffectResult>;