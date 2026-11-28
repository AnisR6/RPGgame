#pragma once
#include "application/bus/BattleMessageBus.hpp"
#include "game_logic/mappers/BattleMapper.hpp"
#include "game_state/ecs/system/combat/battle_state/BattleState.hpp"
#include "game_state/ecs/system/combat/combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "game_state/ecs/system/combat/target_resolver/TargetResolver.hpp"
#include "game_state/ecs/world/World.hpp"

namespace Engine::ECS {
class BattleMode {
  private:
	BattleMessageBus &battleModeMessageBus;
	World &world;
	SystemManager systemManager;
	BattleState battleState;
	CombatActionExecutor &executor;
	const TargetResolver &targetResolver;

	void subscribeToEvents();
	void registerSystems();

	void handleBattleInfoRequest() const;
	void handleCombatActionRequest(const CombatActionRequest &combatActionRequest);

	// To be removed; helper for hardcoding party members and enemies
	void createParties(std::vector<Entity> &partyMembers, std::vector<Entity> &enemies) const;

  public:
	BattleMode(BattleMessageBus &messageBus, World &world, BattleState battleState, CombatActionExecutor &executor,
	           const TargetResolver &targetResolver);

	void startBattle();
	void Update(float deltaTime);
	void endBattle() const;
};
} // namespace Engine::ECS