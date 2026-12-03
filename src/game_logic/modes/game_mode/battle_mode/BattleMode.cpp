#include "BattleMode.hpp"

#include "game_state/ecs/prefabs/characters/enemy/Enemy.hpp"
#include "game_state/ecs/prefabs/characters/party_member/PartyMember.hpp"
#include "game_state/ecs/prefabs/characters/player/Player.hpp"
#include "game_state/ecs/prefabs/combat_action/BaseAttack.hpp"
#include "game_state/ecs/prefabs/combat_action/CombatSkill.hpp"
#include "game_state/ecs/prefabs/combat_action/Flee.hpp"
#include "game_state/ecs/prefabs/combat_action/Spell.hpp"
#include "game_state/ecs/system/combat/enemy_ai_system/EnemyAISystem.hpp"
#include "game_state/ecs/system/combat/turn_execution_system/TurnExecutionSystem.hpp"
#include "game_state/ecs/system/combat/turn_order/TurnOrderUtils.hpp"

#include <utility>

namespace Engine::ECS {
BattleMode::BattleMode(BattleMessageBus &messageBus, World &world, BattleState battleState,
                       CombatActionExecutor &executor, const TargetResolver &targetResolver)
    : battleModeMessageBus(messageBus), world(world), battleState(std::move(battleState)), executor(executor),
      targetResolver(targetResolver)
{
	subscribeToEvents();
	registerSystems();
}

void BattleMode::subscribeToEvents()
{
	battleModeMessageBus.subscribe<BattleInfoRequest>(
	    [this](const BattleInfoRequest &request) { handleBattleInfoRequest(); });
	battleModeMessageBus.subscribe<CombatActionRequest>(
	    [this](const CombatActionRequest &request) { handleCombatActionRequest(request); });
	battleModeMessageBus.subscribe<ShowBattleOutcomeDialogFinished>(
	    [this](const ShowBattleOutcomeDialogFinished &) { endBattle(); });
}

void BattleMode::registerSystems()
{
	systemManager.RegisterSystem<EnemyAISystem>(battleState, targetResolver, executor);
	systemManager.RegisterSystem<TurnExecutionSystem>(battleState, battleModeMessageBus, executor, targetResolver);
}

void BattleMode::Update(const float deltaTime)
{
	world.UpdateSystems(systemManager, deltaTime);
}

void BattleMode::createParties(std::vector<Entity> &partyMembers, std::vector<Entity> &enemies) const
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

	auto iceSlash = Prefabs::createCombatSkill(
	    world, {{},
	            {},
	            "Ice Slash",
	            TargetScope::AllEnemies,
	            {{DamageEffect{.power = 10000, .element = ElementType::WATER, .magical = false}}}});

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
	Prefabs::PartyMemberBlueprint partyMember1{"Foo", {}, {}, {{baseAttack, iceSlash, heal, flee}}};
	Prefabs::PartyMemberBlueprint partyMember2{"Bar", {}, defaultStats, {{baseAttack, heal, flee}}};
	Prefabs::PartyMemberBlueprint partyMember3{"Baz", {}, defaultStats, {{baseAttack, fireball, flee}}};

	partyMembers = {Prefabs::createPlayer(world, std::move(playerBlueprint)),
	                Prefabs::createPartyMember(world, std::move(partyMember1)),
	                Prefabs::createPartyMember(world, std::move(partyMember2)),
	                Prefabs::createPartyMember(world, std::move(partyMember3))};
	Prefabs::EnemyBlueprint enemy1{"Slime", {}, defaultStats, {{baseAttack, fireball}}, {}, {}};

	Prefabs::EnemyBlueprint enemy2{"Spider", {}, defaultStats, {{baseAttack, iceSlash}}, {}, {}};

	Prefabs::EnemyBlueprint enemy3{"Goblin", {}, defaultStats, {{baseAttack, heal}}, {}, {}};

	enemies = {Prefabs::createEnemy(world, std::move(enemy1)), Prefabs::createEnemy(world, std::move(enemy2)),
	           Prefabs::createEnemy(world, std::move(enemy3))};
}
void BattleMode::startBattle()
{
	// party members and enemies hardcoded => should be received from the outside
	std::vector<Entity> playerPartyMembers;
	std::vector<Entity> enemies;
	createParties(playerPartyMembers, enemies);

	battleState = {
	    .battlePhaseState = {BattlePhase::PlayerTurn},
	    .turnOrderState = {.playerPartyEntities = std::move(playerPartyMembers), .enemyEntities = std::move(enemies)},
	    .roundActionsState = {}};
}

// TODO: Ending Battle
void BattleMode::endBattle() const {}

void BattleMode::handleBattleInfoRequest() const
{
	const auto playerPartyEntities = battleState.turnOrderState.playerPartyEntities;
	const auto enemyPartyEntities = battleState.turnOrderState.enemyEntities;
	const auto currentActorIndex = battleState.turnOrderState.currentActorIndex;
	BattleInfoResponse response{.playerPartyEntities = playerPartyEntities,
	                            .enemyPartyEntities = enemyPartyEntities,
	                            .currentActorIndex = currentActorIndex};
	battleModeMessageBus.publish(response);
}

void BattleMode::handleCombatActionRequest(const CombatActionRequest &combatActionRequest)
{
	const auto &combatAction = combatActionRequest.combatAction;
	if (battleState.battlePhaseState.currentPhase != BattlePhase::PlayerTurn) {
		return;
	}

	auto &turnOrder = battleState.turnOrderState;

	if (turnOrder.currentActorIndex >= turnOrder.playerPartyEntities.size()) {
		return;
	}
	const Entity currentActor = turnOrder.playerPartyEntities.at(turnOrder.currentActorIndex);

	if (currentActor != combatAction.actorEntity) {
		return;
	}

	battleState.roundActionsState.roundActions.push_back(combatAction);

	turnOrder.currentActorIndex = TurnOrderUtils::findNextLivingPartyMemberIndex(
	    battleState.turnOrderState.playerPartyEntities, turnOrder.currentActorIndex + 1, world);

	if (turnOrder.currentActorIndex < turnOrder.playerPartyEntities.size()) {
		handleBattleInfoRequest();
		return;
	}

	battleState.battlePhaseState.currentPhase = BattlePhase::EnemyAITurn;
}

} // namespace Engine::ECS