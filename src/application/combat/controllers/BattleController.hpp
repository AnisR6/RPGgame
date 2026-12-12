#pragma once

#include "application/combat/bus/BattleMessageBus.hpp"
#include "application/combat/callbacks/BattleMenuCallbacks.hpp"
#include "application/combat/menu_entries/BattleActionMenuEntry.hpp"
#include "application/combat/menu_entries/CombatantMenuEntry.hpp"
#include "ecs/core/world/World.hpp"
#include "presentation/combat/screens/BattleScreen.hpp"

class BattleController {
  private:
	BattleMessageBus &messageBus;
	BattleScreen &screen;
	Engine::ECS::World &world;
	std::vector<Engine::ECS::Entity> partyMembers;
	std::vector<Engine::ECS::Entity> enemies;
	std::size_t currentActorIndex{};
	BattleMenuCallbacks callbacks;

	void SetCallbacksForBattleScreen();
	void SetBattleInfoForBattleScreen() const;
	void SetBattleActorMenuDataForBattleScreen() const;
	void UpdateBattleInfo(const BattleInfoResponse &response);

	[[nodiscard]] BattleActionMenuEntry CreateActionEntry(Engine::ECS::Entity actionEntity,
	                                                      Engine::ECS::Entity actor) const;

	[[nodiscard]] CombatantMenuEntry CreateCombatantMenuEntry(Engine::ECS::Entity combatantEntity) const;

	void ShowPreActionDialog(const ShowPreActionDialogRequest &request) const;
	void ShowPostActionDialog(const ShowPostActionDialogRequest &request) const;
	void ShowBattleOutcomeDialog(const ShowBattleOutcomeDialogRequest &request) const;

	void DisplayMessageInBattleScreen(const std::vector<std::string> &messages,
	                                  const std::function<void()> &onFinished) const;

	void PlayBattleAnimation(const PlayBattleAnimationRequest &request) const;

  public:
	BattleController(BattleMessageBus &messageBus, BattleScreen &screen, Engine::ECS::World &world);
	void RequestBattleInfo() const;
};
