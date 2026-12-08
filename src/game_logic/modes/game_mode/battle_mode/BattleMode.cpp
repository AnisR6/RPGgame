#include "BattleMode.hpp"

#include "game_state/ecs/debug/combat/DebugBattle.hpp"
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

void BattleMode::startBattle()
{
	// party members and enemies hardcoded => should be received from the outside
	std::vector<Entity> playerPartyMembers;
	std::vector<Entity> enemies;
	Debug::Combat::createParties(world, playerPartyMembers, enemies);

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