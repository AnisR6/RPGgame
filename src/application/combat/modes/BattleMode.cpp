#include "application/combat/modes/BattleMode.hpp"

#include "../debug_battle/DebugBattle.hpp"
#include "ecs/combat/prefabs/CombatSkill.hpp"
#include "ecs/combat/prefabs/Enemy.hpp"
#include "ecs/combat/systems/TurnOrder.hpp"
#include "ecs/combat/systems/battle_exit_system/BattleExitSystem.hpp"
#include "ecs/combat/systems/enemy_ai_system/EnemyAISystem.hpp"
#include "ecs/combat/systems/turn_execution_system/TurnExecutionSystem.hpp"
#include "presentation/shared/rendering/Renderer.hpp"
#include <utility>
using Engine::ECS::Entity;

BattleMode::BattleMode(Engine::ECS::World &world, Renderer &renderer, BattleModeCallbacks battleModeCallbacks)
    : world(world), renderer(renderer), battleModeCallbacks(std::move(battleModeCallbacks)), executor(world),
      controller(messageBus, screen, world)
{
	SubscribeToEvents();
	RegisterSystems();
}

void BattleMode::OnEnter()
{
	StartBattle();
	controller.RequestBattleInfo();
}

void BattleMode::OnExit()
{
	EndBattle();
}

bool BattleMode::HandleEvent(const sf::Event &event)
{
	return screen.HandleEvent(event);
}

void BattleMode::Render(sf::RenderWindow &window)
{
	renderer.Render(window, screen);
}

void BattleMode::SubscribeToEvents()
{
	messageBus.Subscribe<BattleInfoRequest>([this](const BattleInfoRequest &) { HandleBattleInfoRequest(); });
	messageBus.Subscribe<CombatActionRequest>(
	    [this](const CombatActionRequest &request) { HandleCombatActionRequest(request); });
	messageBus.Subscribe<BattleExitRequest>([this](const BattleExitRequest &) { battleModeCallbacks.onBattleEnd(); });
}

void BattleMode::RegisterSystems()
{
	systemManager.RegisterSystem<Engine::ECS::EnemyAISystem>(battleState, executor);
	systemManager.RegisterSystem<Engine::ECS::TurnExecutionSystem>(battleState, messageBus, executor);
	systemManager.RegisterSystem<Engine::ECS::BattleExitSystem>(battleState, messageBus);
}

void BattleMode::ResetSystems()
{
	systemManager.Reset();
}

void BattleMode::Update(const float deltaTime)
{
	world.UpdateSystems(systemManager, deltaTime);
}

void BattleMode::StartBattle()
{
	ResetSystems();
	std::vector<Entity> playerPartyMembers;
	std::vector<Entity> enemies;
	Engine::Debug::Combat::CreateParties(world, playerPartyMembers, enemies);

	battleState = {
	    .battlePhaseState = {BattlePhase::PlayerTurn},
	    .turnOrderState = {.playerPartyEntities = std::move(playerPartyMembers), .enemyEntities = std::move(enemies)},
	    .roundActionsState = {}};
}

void BattleMode::EndBattle()
{
	for (const auto enemyEntity : battleState.turnOrderState.enemyEntities) {
		if (!world.DestroyEntity(enemyEntity)) {
			throw std::logic_error("Enemy Entity could not be destroyed.");
		}
	}
	battleState = {};
	ResetSystems();
}

void BattleMode::HandleBattleInfoRequest() const
{
	const auto &turnOrder = battleState.turnOrderState;

	messageBus.Publish(BattleInfoResponse{.playerPartyEntities = turnOrder.playerPartyEntities,
	                                      .enemyPartyEntities = turnOrder.enemyEntities,
	                                      .currentActorIndex = turnOrder.currentActorIndex});
}

void BattleMode::HandleCombatActionRequest(const CombatActionRequest &combatActionRequest)
{
	if (battleState.battlePhaseState.currentPhase != BattlePhase::PlayerTurn) {
		return;
	}

	auto &turnOrder = battleState.turnOrderState;

	if (turnOrder.currentActorIndex >= turnOrder.playerPartyEntities.size()) {
		return;
	}

	const Entity currentActor = turnOrder.playerPartyEntities.at(turnOrder.currentActorIndex);

	if (currentActor != combatActionRequest.combatAction.actorEntity) {
		return;
	}

	battleState.roundActionsState.roundActions.push_back(combatActionRequest.combatAction);

	turnOrder.currentActorIndex = TurnOrder::FindNextLivingPartyMemberIndex(turnOrder.playerPartyEntities,
	                                                                        turnOrder.currentActorIndex + 1, world);

	if (turnOrder.currentActorIndex < turnOrder.playerPartyEntities.size()) {
		HandleBattleInfoRequest();
		return;
	}

	battleState.battlePhaseState.currentPhase = BattlePhase::EnemyAITurn;
}
