#pragma once

#include "application/bus/BattleMessageBus.hpp"
#include "application/callbacks/BattleMenuCallbacks.hpp"
#include "application/menu_entries/BattleActionMenuEntry.hpp"
#include "application/menu_entries/CombatantMenuEntry.hpp"
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"
#include "game_state/ecs/world/World.hpp"

class BattleController {
  private:
	BattleMessageBus &battleMessageBus;
	const Engine::ECS::World &world;
	std::vector<Engine::ECS::Entity> partyMembers;
	std::vector<Engine::ECS::Entity> enemies;
	std::size_t currentActorIndex{};
	BattleMenuCallbacks callbacks;
	const Engine::ECS::TargetResolver &targetResolver;

	void setCallbacksForBattleScreen();
	void setBattleInfoForBattleScreen() const;
	void setBattleActorMenuDataForBattleScreen() const;
	void updateBattleInfo(const BattleInfoResponse &response);

	[[nodiscard]] BattleActionMenuEntry createActionEntry(Engine::ECS::Entity actionEntity,
	                                                      Engine::ECS::Entity actor) const;
	[[nodiscard]] CombatantMenuEntry createCombatantMenuEntry(Engine::ECS::Entity combatantEntity) const;

	void showPreActionDialog(const ShowPreActionDialogRequest &request) const;
	void showPostActionDialog(const ShowPostActionDialogRequest &request) const;
	void showBattleOutcomeDialog(const ShowBattleOutcomeDialogRequest &request) const;
	static void displayMessageInBattleScreen(const std::vector<std::string> &messages,
	                                         const std::function<void()> &onFinished);

	void playBattleAnimation(const PlayBattleAnimationRequest &request) const;

  public:
	explicit BattleController(BattleMessageBus &messageBus, const Engine::ECS::World &world,
	                          const Engine::ECS::TargetResolver &targetResolver);
	void requestBattleInfo() const;
};