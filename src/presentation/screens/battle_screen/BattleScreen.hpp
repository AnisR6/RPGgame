#pragma once
#include "application/callbacks/BattleMenuCallbacks.hpp"
#include "application/menu_entries/BattleActionMenuEntry.hpp"
#include "application/menu_entries/BattleActorMenuData.hpp"
#include "application/menu_entries/CombatantMenuEntry.hpp"
#include "battle_scene/BattleScene.hpp"
#include "game_state/ecs/components/combat/TargetScopeComponent.hpp"
#include "presentation/screens/core/Screen.hpp"

struct BattleInfo {
	std::vector<CombatantMenuEntry> playerParty;
	std::vector<CombatantMenuEntry> enemies;
	std::size_t currentPartyMemberIndex = 0;
};

struct DialogState {
	std::vector<std::string> battleDialogMessages;
	std::function<void()> onDialogFinished;
	std::size_t currentMessageIndex = 0;
};

class BattleScreen : public Screen {
  private:
	BattleScreen();
	BattleScene battleScene;
	BattleInfo battleInfo;
	DialogState dialogState;

	BattleActorMenuData battleActorMenuData;

	BattleMenuCallbacks callbacks;

	std::vector<std::unique_ptr<Widget>> menuStack;

	void pushMenu(std::unique_ptr<Widget> widget);
	void popMenu();
	void clearMenuStack();

	std::unique_ptr<Widget> createMainBattleMenu();

	std::unique_ptr<Widget> createSubMenu(const std::vector<BattleActionMenuEntry> &entries);

	std::unique_ptr<Widget>
	createTargetMenu(TargetScope targetScope, const std::vector<Engine::ECS::TargetGroup> &targetGroups,
	                 const std::function<void(std::vector<Engine::ECS::Entity>)> &onTargetSelected);

	void selectAction(const BattleActionMenuEntry &action);
	void showMain();
	void showSpellMenu();
	void showSkillMenu();
	void showTargetMenu(TargetScope targetScope, const std::vector<Engine::ECS::TargetGroup> &targetGroups,
	                    const std::function<void(std::vector<Engine::ECS::Entity>)> &onTargetSelected);

	[[nodiscard]] std::optional<std::string> getTargetLabel(TargetScope scope,
	                                                        const std::vector<Engine::ECS::Entity> &targets) const;

  public:
	static BattleScreen &getInstance();
	void setCallbacks(BattleMenuCallbacks newCallbacks);
	void setBattleInfo(BattleInfo newBattleInfo);
	void setBattleActorMenuData(BattleActorMenuData data);

	void showBattleDialog(DialogState newDialogState);
	void renderBattleDialog();
	void advanceBattleDialog();
	void playBattleAnimation();

	void setBattleBackground(const std::filesystem::path &path);
	void drawScene(sf::RenderTarget &target) const override;

	BattleScreen(const BattleScreen &) = delete;
	BattleScreen &operator=(const BattleScreen &) = delete;
};