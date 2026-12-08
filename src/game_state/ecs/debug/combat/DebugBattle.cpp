#include "DebugBattle.hpp"

#include "game_state/ecs/components/combat/StatsComponent.hpp"
#include "game_state/ecs/prefabs/characters/enemy/Enemy.hpp"
#include "game_state/ecs/prefabs/characters/party_member/PartyMember.hpp"
#include "game_state/ecs/prefabs/characters/player/Player.hpp"
#include "game_state/ecs/prefabs/combat_action/BaseAttack.hpp"
#include "game_state/ecs/prefabs/combat_action/CombatSkill.hpp"
#include "game_state/ecs/prefabs/combat_action/Flee.hpp"
#include "game_state/ecs/prefabs/combat_action/Spell.hpp"

namespace Engine::Debug::Combat {

void createParties(ECS::World &world, std::vector<ECS::Entity> &partyMembers, std::vector<ECS::Entity> &enemies)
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

	auto fireball = Prefabs::createSpell(
	    world, {{},
	            {},
	            "Fireball",
	            TargetScope::SingleEnemy,
	            {{DamageEffect{.power = 10, .element = ElementType::FIRE, .magical = true}, CostMPEffect{5}}}});

	auto heal =
	    Prefabs::createSpell(world, {{}, {}, "Heal", TargetScope::SingleAlly, {{HealingEffect{10}, CostMPEffect{5}}}});

	auto revive = Prefabs::createSpell(
	    world, {{}, {}, "Revive", TargetScope::SingleDeadAlly, {{HealingEffect{10}, CostMPEffect{5}}}});

	auto iceSlash = Prefabs::createCombatSkill(
	    world, {{},
	            {},
	            "Ice Slash",
	            TargetScope::AllEnemies,
	            {{DamageEffect{.power = 10, .element = ElementType::WATER, .magical = false}}}});

	auto baseAttack = Prefabs::createBaseAttack(
	    world, {{},
	            {},
	            "Base Attack",
	            TargetScope::SingleEnemy,
	            {{DamageEffect{.power = 10, .element = ElementType::NEUTRAL, .magical = false}}}});

	auto flee = Prefabs::createFlee(world, {{}, {}, "Flee"});

	Prefabs::PlayerBlueprint playerBlueprint{
	    "John Doe", {}, {}, {}, {}, {}, defaultStats, {{baseAttack, fireball, iceSlash, heal, flee}}};

	// creating party members
	Prefabs::PartyMemberBlueprint partyMember1{"Foo", {}, defaultStats, {{baseAttack, iceSlash, heal, flee}}};
	Prefabs::PartyMemberBlueprint partyMember2{"Bar", {}, defaultStats, {{baseAttack, heal, revive, flee}}};
	Prefabs::PartyMemberBlueprint partyMember3{"Baz", {}, defaultStats, {{baseAttack, fireball, revive, flee}}};

	partyMembers = {Prefabs::createPlayer(world, std::move(playerBlueprint)),
	                Prefabs::createPartyMember(world, std::move(partyMember1)),
	                Prefabs::createPartyMember(world, std::move(partyMember2)),
	                Prefabs::createPartyMember(world, std::move(partyMember3))};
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

	enemies = {Prefabs::createEnemy(world, std::move(enemy1)), Prefabs::createEnemy(world, std::move(enemy2)),
	           Prefabs::createEnemy(world, std::move(enemy3))};
}
} // namespace Engine::Debug::Combat
