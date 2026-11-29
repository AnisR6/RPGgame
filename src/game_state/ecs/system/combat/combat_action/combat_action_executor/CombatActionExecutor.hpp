#pragma once
#include "../CombatAction.hpp"
#include "game_state/ecs/components/combat/ActionEffectsComponent.hpp"
#include "game_state/ecs/components/combat/StatsComponent.hpp"
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"
#include "game_state/ecs/world/World.hpp"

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