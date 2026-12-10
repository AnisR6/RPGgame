#pragma once
#include "application/callbacks/BattleMenuCallbacks.hpp"
#include "application/menu_entries/BattleActionMenuEntry.hpp"
#include "application/menu_entries/BattleActorMenuData.hpp"
#include "battle_scene/BattleScene.hpp"
#include "data/BattleInfo.hpp"
#include "data/DialogState.hpp"
#include "data/TargetMenuState.hpp"
#include "game_state/ecs/components/combat/TargetScopeComponent.hpp"
#include "menu_stack/MenuStack.hpp"
#include "presentation/screens/core/Screen.hpp"

class BattleScreen : public Screen {
  private:
	BattleScreen();
	BattleScene battleScene;
	BattleInfo battleInfo;
	DialogState dialogState;

	MenuStack menuStack;

	TargetMenuState targetMenuState;

	BattleActorMenuData battleActorMenuData;
	BattleMenuCallbacks callbacks;

	std::unique_ptr<Widget> createMenu(MenuType menuType);
	std::unique_ptr<Widget> createMainBattleMenu();
	std::unique_ptr<Widget> createSubMenu(const std::vector<BattleActionMenuEntry> &entries);
	std::unique_ptr<Widget> createTargetMenu();

	void setCurrentMenuToTop();

	void selectAction(const BattleActionMenuEntry &action);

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