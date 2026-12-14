

#include "ecs/combat/components/ActionEffectsComponent.hpp"
#include "ecs/combat/components/StatsComponent.hpp"
#include "ecs/combat/components/TargetScopeComponent.hpp"
#include "ecs/combat/prefabs/BaseAttack.hpp"
#include "ecs/combat/prefabs/CombatSkill.hpp"
#include "ecs/combat/prefabs/Enemy.hpp"
#include "ecs/combat/prefabs/Flee.hpp"
#include "ecs/combat/prefabs/PartyMember.hpp"
#include "ecs/combat/prefabs/Spell.hpp"
#include "ecs/core/entity/Entity.hpp"
#include "ecs/core/world/World.hpp"
#include "ecs/shared/prefabs/Player.hpp"

#include <vector>
namespace Engine::Debug::Combat {

void CreateParties(ECS::World &world, std::vector<ECS::Entity> &partyMembers, std::vector<ECS::Entity> &enemies)
{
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

	auto fireball = Prefabs::CreateSpell(
	    world, {{},
	            {},
	            "Fireball",
	            TargetScope::SingleEnemy,
	            {{DamageEffect{.power = 10, .element = ElementType::Fire, .magical = true}, CostMPEffect{5}}}});

	auto heal =
	    Prefabs::CreateSpell(world, {{}, {}, "Heal", TargetScope::SingleAlly, {{HealingEffect{10}, CostMPEffect{5}}}});

	auto revive = Prefabs::CreateSpell(
	    world, {{}, {}, "Revive", TargetScope::SingleDeadAlly, {{HealingEffect{10}, CostMPEffect{5}}}});

	auto iceSlash = Prefabs::CreateCombatSkill(
	    world, {{},
	            {},
	            "Ice Slash",
	            TargetScope::AllEnemies,
	            {{DamageEffect{.power = 5, .element = ElementType::Water, .magical = false}}}});

	auto omegaSlash = Prefabs::CreateCombatSkill(
	    world, {{},
	            {},
	            "Omega Slash",
	            TargetScope::AllEnemies,
	            {{DamageEffect{.power = 1000, .element = ElementType::Neutral, .magical = false}}}});

	auto baseAttack = Prefabs::CreateBaseAttack(
	    world, {{},
	            {},
	            "Base Attack",
	            TargetScope::SingleEnemy,
	            {{DamageEffect{.power = 10, .element = ElementType::Neutral, .magical = false}}}});

	auto flee = Prefabs::CreateFlee(world, {{}, {}, "Flee"});

	Prefabs::PlayerBlueprint playerBlueprint{
	    "John Doe", {}, {}, {}, {}, {}, defaultStats, {{baseAttack, fireball, iceSlash, omegaSlash, heal, flee}}};

	// creating party members
	Prefabs::PartyMemberBlueprint partyMember1{"Foo", {}, defaultStats, {{baseAttack, iceSlash, heal, flee}}};
	Prefabs::PartyMemberBlueprint partyMember2{"Bar", {}, defaultStats, {{baseAttack, heal, revive, flee}}};
	Prefabs::PartyMemberBlueprint partyMember3{"Baz", {}, defaultStats, {{baseAttack, fireball, revive, flee}}};

	partyMembers = {Prefabs::CreatePlayer(world, std::move(playerBlueprint)),
	                Prefabs::CreatePartyMember(world, std::move(partyMember1)),
	                Prefabs::CreatePartyMember(world, std::move(partyMember2)),
	                Prefabs::CreatePartyMember(world, std::move(partyMember3))};
	Prefabs::EnemyBlueprint enemy1{"Slime",
	                               {},
	                               defaultStats,
	                               {{baseAttack, fireball}},
	                               {.profile = EnemyAIProfile::AggressiveMelee, .intelligence = 0.f},
	                               {}};

	Prefabs::EnemyBlueprint enemy2{"Spider",
	                               {},
	                               defaultStats,
	                               {{baseAttack, iceSlash}},
	                               {.profile = EnemyAIProfile::AggressiveMelee, .intelligence = 0.8f},
	                               {}};

	Prefabs::EnemyBlueprint enemy3{
	    "Goblin", {}, defaultStats, {{baseAttack, heal}}, {.profile = EnemyAIProfile::Support, .intelligence = 0.5},
	    {}};

	enemies = {Prefabs::CreateEnemy(world, std::move(enemy1)), Prefabs::CreateEnemy(world, std::move(enemy2)),
	           Prefabs::CreateEnemy(world, std::move(enemy3))};
}
} // namespace Engine::Debug::Combat
