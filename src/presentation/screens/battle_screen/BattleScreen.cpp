#include "BattleScreen.hpp"

#include "../../../game_state/ecs/system/combat/target_resolver/TargetResolver.hpp"
#include "game_state/ecs/components/combat/TargetScopeComponent.hpp"
#include "presentation/widgets/menu/Menu.hpp"
#include "presentation/widgets/menu/MenuButton.hpp"
#include "presentation/widgets/menu/MenuColumn.hpp"
#include "presentation/widgets/menu/MenuContainer.hpp"
#include "presentation/widgets/menu/MenuText.hpp"

BattleScreen &BattleScreen::getInstance()
{
	static BattleScreen instance;
	return instance;
}

void BattleScreen::drawScene(sf::RenderTarget &target) const
{
	battleScene.draw(target);
}

void BattleScreen::setBattleBackground(const std::filesystem::path &path)
{
	battleScene.loadBackground(path);
}

// Menu Stack

void BattleScreen::pushMenu(std::unique_ptr<Widget> widget)
{
	menuStack.push_back(std::move(widget));
}

void BattleScreen::popMenu()
{
	menuStack.pop_back();
}

void BattleScreen::clearMenuStack()
{
	menuStack.clear();
}

void BattleScreen::setCallbacks(BattleMenuCallbacks newCallbacks)
{
	callbacks = std::move(newCallbacks);
}

void BattleScreen::setBattleInfo(BattleInfo newBattleInfo)
{
	battleInfo.playerParty = std::move(newBattleInfo.playerParty);
	battleInfo.enemies = std::move(newBattleInfo.enemies);
	battleInfo.currentPartyMemberIndex = newBattleInfo.currentPartyMemberIndex;
}

void BattleScreen::setBattleActorMenuData(BattleActorMenuData data)
{
	battleActorMenuData = std::move(data);
	showMain();
}

BattleScreen::BattleScreen() : Screen(padding(24.f, menu(), {.background = sf::Color::Black, .fillParent = true})) {}

void BattleScreen::selectAction(const BattleActionMenuEntry &action)
{
	auto actionCallback = callbacks.onActionSelected;
	const auto actionEntity = action.entity;

	showTargetMenu(
	    action.targetScope, action.targetGroups,
	    [actionCallback = std::move(actionCallback), actionEntity](std::vector<Engine::ECS::Entity> targetEntities) {
		    if (actionCallback) {
			    actionCallback(std::move(targetEntities), actionEntity);
		    }
	    });
}

std::unique_ptr<Widget> BattleScreen::createMainBattleMenu()
{
	const auto &playerParty = battleInfo.playerParty;
	const auto currentPartyMemberIndex = battleInfo.currentPartyMemberIndex;
	std::vector<std::unique_ptr<Widget>> widgets;
	const auto &currPartyMember = playerParty.at(currentPartyMemberIndex);

	widgets.push_back(padding(8.f, text(currPartyMember.name, 28, sf::Color::White)));
	widgets.push_back(padding(
	    8.f, text(std::format("HP: {}/{}", currPartyMember.currHP, currPartyMember.maxHP), 28, sf::Color::White)));

	widgets.push_back(padding(
	    8.f, text(std::format("MP: {}/{}", currPartyMember.currMP, currPartyMember.maxMP), 28, sf::Color::White)));

	if (battleActorMenuData.baseAttack.has_value()) {
		widgets.push_back(button(onPressed([this] { selectAction(battleActorMenuData.baseAttack.value()); }),
		                         padding(8.f, text("Attack", 28, sf::Color::White))));
	}

	if (!battleActorMenuData.spells.empty()) {
		widgets.push_back(
		    button(onPressed([this] { showSpellMenu(); }), padding(8.f, text("Spell", 28, sf::Color::White))));
	}

	if (!battleActorMenuData.skills.empty()) {
		widgets.push_back(
		    button(onPressed([this] { showSkillMenu(); }), padding(8.f, text("Skill", 28, sf::Color::White))));
	}

	widgets.push_back(button(onPressed([] {}), padding(8.f, text("Inventory", 28, sf::Color::White))));

	if (battleActorMenuData.flee.has_value()) {
		widgets.push_back(button(onPressed([this] { selectAction(battleActorMenuData.flee.value()); }),
		                         padding(8.f, text("Flee", 28, sf::Color::White))));
	}

	return menu(padding(8.f, column(std::move(widgets))));
}

std::unique_ptr<Widget> BattleScreen::createSubMenu(const std::vector<BattleActionMenuEntry> &entries)
{
	std::vector<std::unique_ptr<Widget>> buttons;
	for (const auto &entry : entries) {
		buttons.push_back(button(onPressed([this, entry] { selectAction(entry); }),
		                         padding(8.f, text(entry.name, 28, sf::Color::White))));
	}

	buttons.push_back(button(onPressed([this] { showMain(); }), padding(8.f, text("Back", 28, sf::Color::White))));
	return menu(padding(8.f, column(std::move(buttons))));
}

std::unique_ptr<Widget>
BattleScreen::createTargetMenu(const TargetScope targetScope, const std::vector<Engine::ECS::TargetGroup> &targetGroups,
                               const std::function<void(std::vector<Engine::ECS::Entity>)> &onTargetSelected)
{
	std::vector<std::unique_ptr<Widget>> buttons;

	for (const auto &targets : targetGroups) {
		const auto label = getTargetLabel(targetScope, targets);
		if (!label) {
			continue;
		}
		buttons.push_back(button(onPressed([onTargetSelected, targets] {
			                         const auto callback = onTargetSelected;
			                         auto safeTargets = targets;
			                         if (callback) {
				                         callback(std::move(safeTargets));
			                         }
		                         }),
		                         padding(8.f, text(label.value(), 28, sf::Color::White))));
	}

	buttons.push_back(button(onPressed([this] { showMain(); }), padding(8.f, text("Back", 28, sf::Color::White))));
	return menu(padding(8.f, column(std::move(buttons))));
}

std::optional<std::string> BattleScreen::getTargetLabel(const TargetScope scope,
                                                        const std::vector<Engine::ECS::Entity> &targets) const
{
	switch (scope) {
	case TargetScope::Self:
		return "Self";

	case TargetScope::AllEnemies:
		return "All Enemies";

	case TargetScope::AllAllies:
		return "All Allies";

	case TargetScope::SingleEnemy:
	case TargetScope::SingleAlly: {
		if (targets.size() != 1) {
			return std::nullopt;
		}

		const auto &entries = scope == TargetScope::SingleEnemy ? battleInfo.enemies : battleInfo.playerParty;

		const auto it = std::ranges::find(entries, targets.front(), &CombatantMenuEntry::entity);

		if (it == entries.end()) {
			return std::nullopt;
		}

		return it->name;
	}
	case TargetScope::SingleDeadAlly: {
		if (targets.size() != 1) {
			return std::nullopt;
		}

		const auto it = std::ranges::find(battleInfo.playerParty, targets.front(), &CombatantMenuEntry::entity);

		if (it == battleInfo.playerParty.end()) {
			return std::nullopt;
		}

		return it->name;
	}
	case TargetScope::AllDeadAllies: {
		return "All Allies";
	}
	}
	return std::nullopt;
}

// show functions sets the respective menu as content of the screen

void BattleScreen::showMain()
{
	setRootWidget(createMainBattleMenu());
}

void BattleScreen::showSpellMenu()
{
	setRootWidget(createSubMenu(battleActorMenuData.spells));
}

void BattleScreen::showSkillMenu()
{
	setRootWidget(createSubMenu(battleActorMenuData.skills));
}

void BattleScreen::showTargetMenu(const TargetScope targetScope,
                                  const std::vector<Engine::ECS::TargetGroup> &targetGroups,
                                  const std::function<void(std::vector<Engine::ECS::Entity>)> &onTargetSelected)
{
	setRootWidget(createTargetMenu(targetScope, targetGroups, onTargetSelected));
}

void BattleScreen::showBattleDialog(DialogState newDialogState)
{
	dialogState.battleDialogMessages = std::move(newDialogState.battleDialogMessages);
	dialogState.onDialogFinished = std::move(newDialogState.onDialogFinished);
	dialogState.currentMessageIndex = 0;
	renderBattleDialog();
}

void BattleScreen::renderBattleDialog()
{

	setRootWidget(menu(padding(
	    8.f,
	    column(children(
	        text(dialogState.battleDialogMessages.at(dialogState.currentMessageIndex), 28, sf::Color::White),
	        button(onPressed([this]() { advanceBattleDialog(); }), padding(8.f, text("Continue", 20, sf::Color::White)))

	            )))));
}

void BattleScreen::advanceBattleDialog()
{
	if (dialogState.battleDialogMessages.empty()) {
		return;
	}

	++dialogState.currentMessageIndex;
	if (dialogState.currentMessageIndex < dialogState.battleDialogMessages.size()) {
		renderBattleDialog();
		return;
	}

	dialogState.battleDialogMessages.clear();
	dialogState.currentMessageIndex = 0;

	if (const auto callback = std::move(dialogState.onDialogFinished)) {
		callback();
	} else {
		showMain();
	}
}