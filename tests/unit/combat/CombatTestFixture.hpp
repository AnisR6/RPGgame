#pragma once
#include "ecs/combat/prefabs/BaseAttack.hpp"
#include "ecs/combat/prefabs/CombatSkill.hpp"
#include "ecs/combat/prefabs/Enemy.hpp"
#include "ecs/combat/prefabs/PartyMember.hpp"
#include "ecs/combat/prefabs/Spell.hpp"
#include "ecs/combat/systems/combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "ecs/combat/systems/turn_execution_system/BattleOutcomeEvaluator.hpp"
#include "ecs/core/world/World.hpp"

struct CombatTestFixture {
	Engine::ECS::World world;

	Engine::ECS::SystemManager systemManager;
	CombatActionExecutor executor{world};

	BattleOutcomeEvaluator battleOutcomeEvaluator{};

	StatsComponent defaultStats{.maxHP = 100,
	                            .maxMP = 100,
	                            .currHP = 100,
	                            .currMP = 100,
	                            .attack = 10,
	                            .defense = 10,
	                            .magic = 10,
	                            .resistance = 10,
	                            .skill = 10,
	                            .speed = 100};

	void updateSystems() { world.UpdateSystems(systemManager, 0.f); }

	void killCombatant(const Engine::ECS::Entity entity)
	{
		getStats(entity).currHP = 0;
		world.EmplaceComponent<DeadComponent>(entity);
	}

	Engine::ECS::Entity createEntity() { return world.CreateEntity(); }

	Engine::ECS::Entity createEnemy(const StatsComponent &stats)
	{
		return Prefabs::CreateEnemy(world, {"Enemy", {}, stats, {}, {}, {}});
	}

	Engine::ECS::Entity createPartyMember(const StatsComponent &stats)
	{
		return Prefabs::CreatePartyMember(world, {"Hero", {}, stats, {}});
	}

	Engine::ECS::Entity createBaseAttack(const int power = 10)
	{
		return Prefabs::CreateBaseAttack(
		    world, {{},
		            {},
		            "Base Attack",
		            TargetScope::SingleEnemy,
		            {{DamageEffect{.power = power, .element = ElementType::Neutral, .magical = false}}}});
	}

	Engine::ECS::Entity createAttackSpell(const int power, const TargetScope targetScope, const ElementType element)
	{
		return Prefabs::CreateSpell(
		    world, {{},
		            {},
		            "Spell",
		            targetScope,
		            {{DamageEffect{.power = power, .element = element, .magical = true}, CostMPEffect{.mpCost = 5}}}});
	}

	Engine::ECS::Entity createHealSpell(const int power, const TargetScope targetScope)
	{
		return Prefabs::CreateSpell(
		    world, {{}, {}, "Spell", targetScope, {{HealingEffect{.power = power}, CostMPEffect{.mpCost = 5}}}});
	}

	Engine::ECS::Entity createRevive(const int power)
	{
		return Prefabs::CreateSpell(world,
		                            {{}, {}, "Revive", TargetScope::SingleDeadAlly, {{HealingEffect{.power = power}}}});
	}

	Engine::ECS::Entity createSkill(const int power, const TargetScope targetScope, const ElementType element)
	{
		return Prefabs::CreateCombatSkill(
		    world,
		    {{}, {}, "Skill", targetScope, {{DamageEffect{.power = power, .element = element, .magical = false}}}});
	}

	StatsComponent &getStats(const Engine::ECS::Entity entity) const
	{
		return world.GetComponent<StatsComponent>(entity);
	}
};