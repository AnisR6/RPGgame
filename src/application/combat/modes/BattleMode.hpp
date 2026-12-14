#pragma once
#include "application/combat/bus/BattleMessageBus.hpp"
#include "application/combat/callbacks/BattleModeCallbacks.hpp"
#include "application/combat/controllers/BattleController.hpp"
#include "application/shared/modes/IMode.hpp"
#include "ecs/combat/systems/BattleState.hpp"
#include "ecs/combat/systems/combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "ecs/core/systems/SystemManager.hpp"
#include "ecs/core/world/World.hpp"
#include "presentation/combat/screens/BattleScreen.hpp"
#include "presentation/shared/rendering/Renderer.hpp"

class BattleMode : public IMode {
  public:
	BattleMode(Engine::ECS::World &world, Renderer &renderer, BattleModeCallbacks battleModeCallbacks);
	void OnEnter() override;
	void OnExit() override;
	bool HandleEvent(const sf::Event &event) override;
	void Update(float deltaTime) override;
	void Render(sf::RenderWindow &window) override;

  private:
	void SubscribeToEvents();
	void RegisterSystems();
	void ResetSystems();

	void StartBattle();
	void EndBattle();

	void HandleBattleInfoRequest() const;
	void HandleCombatActionRequest(const CombatActionRequest &combatActionRequest);

	BattleMessageBus messageBus;
	Engine::ECS::World &world;
	Renderer &renderer;
	BattleModeCallbacks battleModeCallbacks;
	Engine::ECS::SystemManager systemManager;
	BattleState battleState;
	CombatActionExecutor executor;
	BattleController controller;
	BattleScreen screen;
};
