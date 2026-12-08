#pragma once
#include "game_state/ecs/components/combat/DeadComponent.hpp"
#include "game_state/ecs/prefabs/characters/enemy/Enemy.hpp"
#include "game_state/ecs/prefabs/characters/party_member/PartyMember.hpp"
#include "game_state/ecs/prefabs/combat_action/BaseAttack.hpp"
#include "game_state/ecs/prefabs/combat_action/CombatSkill.hpp"
#include "game_state/ecs/prefabs/combat_action/Spell.hpp"
#include "game_state/ecs/system/combat/combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "game_state/ecs/system/combat/target_resolver/TargetResolver.hpp"
#include "game_state/ecs/system/combat/turn_execution_system/BattleOutcomeEvaluator.hpp"
#include "game_state/ecs/world/World.hpp"

struct CombatTestFixture {
	Engine::ECS::World world;

	Engine::ECS::SystemManager systemManager;
	CombatActionExecutor executor{world};
	Engine::ECS::TargetResolver targetResolver{world};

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
		return Prefabs::createEnemy(world, {"Enemy", {}, stats, {}, {}, {}});
	}

	Engine::ECS::Entity createPartyMember(const StatsComponent &stats)
	{
		return Prefabs::createPartyMember(world, {"Hero", {}, stats, {}});
	}

	Engine::ECS::Entity createBaseAttack(const int power = 10)
	{
		return Prefabs::createBaseAttack(
		    world, {{},
		            {},
		            "Base Attack",
		            TargetScope::SingleEnemy,
		            {{DamageEffect{.power = power, .element = ElementType::NEUTRAL, .magical = false}}}});
	}

	Engine::ECS::Entity createAttackSpell(const int power, const TargetScope targetScope, const ElementType element)
	{
		return Prefabs::createSpell(
		    world, {{},
		            {},
		            "Spell",
		            targetScope,
		            {{DamageEffect{.power = power, .element = element, .magical = true}, CostMPEffect{.mpCost = 5}}}});
	}

	Engine::ECS::Entity createHealSpell(const int power, const TargetScope targetScope)
	{
		return Prefabs::createSpell(
		    world, {{}, {}, "Spell", targetScope, {{HealingEffect{.power = power}, CostMPEffect{.mpCost = 5}}}});
	}

	Engine::ECS::Entity createRevive(const int power)
	{
		return Prefabs::createSpell(world,
		                            {{}, {}, "Revive", TargetScope::SingleDeadAlly, {{HealingEffect{.power = power}}}});
	}

	Engine::ECS::Entity createSkill(const int power, const TargetScope targetScope, const ElementType element)
	{
		return Prefabs::createCombatSkill(
		    world,
		    {{}, {}, "Skill", targetScope, {{DamageEffect{.power = power, .element = element, .magical = false}}}});
	}

	StatsComponent &getStats(const Engine::ECS::Entity entity) const
	{
		return world.GetComponent<StatsComponent>(entity);
	}
};