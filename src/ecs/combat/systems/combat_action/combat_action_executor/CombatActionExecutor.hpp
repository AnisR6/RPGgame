#pragma once
#include "ecs/combat/components/ActionEffectsComponent.hpp"
#include "ecs/combat/components/StatsComponent.hpp"
#include "ecs/combat/systems/combat_action/ActionResult.hpp"
#include "ecs/combat/systems/combat_action/CombatAction.hpp"
#include "ecs/core/entity/Entity.hpp"
#include "ecs/core/world/World.hpp"

#include <vector>

enum class ExecutionMode { Execute, Simulate };

struct CombatantStatsRef {
	Engine::ECS::Entity combatantEntity;
	StatsComponent &stats;
};

struct StatsContext {
	CombatantStatsRef actor;
	std::vector<CombatantStatsRef> targets;
};

class CombatActionExecutor {
  private:
	Engine::ECS::World &world;

	[[nodiscard]] static EffectResult applyEffect(const DamageEffect &effect, const StatsContext &statsContext);
	[[nodiscard]] static EffectResult applyEffect(const HealingEffect &effect, const StatsContext &statsContext);
	[[nodiscard]] static EffectResult applyEffect(const CostMPEffect &effect, const StatsContext &statsContext);

	static ActionResult applyEffects(const ActionEffectsComponent &actionEffectsComponent,
	                                 const StatsContext &statsContext);

	[[nodiscard]] StatsComponent &getStats(Engine::ECS::Entity combatantEntity);
	[[nodiscard]] const StatsComponent &getStats(Engine::ECS::Entity combatantEntity) const;

  public:
	explicit CombatActionExecutor(Engine::ECS::World &world) : world(world) {}
	ActionResult execute(const CombatAction &action, ExecutionMode executionMode);
};