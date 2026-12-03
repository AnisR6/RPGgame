#include "BattleScreen.hpp"

#include "presentation/shared/widgets/menu/Menu.hpp"
#include "presentation/shared/widgets/menu/MenuColumn.hpp"
#include "presentation/shared/widgets/menu/MenuContainer.hpp"
#include "presentation/shared/widgets/menu/MenuText.hpp"

void BattleScreen::SetCallbacks(BattleMenuCallbacks newCallbacks)
{
	callbacks = std::move(newCallbacks);
}

void BattleScreen::SetBattleInfo(std::vector<CombatantMenuEntry> newPlayerParty,
                                 std::vector<CombatantMenuEntry> newEnemies, std::size_t partyMemberIndex)
{
	playerParty = std::move(newPlayerParty);
	enemies = std::move(newEnemies);
	currentPartyMemberIndex = partyMemberIndex;
}

void BattleScreen::SetBattleActorMenuData(BattleActorMenuData data)
{
	battleActorMenuData = std::move(data);
	ShowMain();
}

BattleScreen::BattleScreen() : Screen(padding(24.f, menu(), {.background = sf::Color::Black, .fillParent = true})) {}

void BattleScreen::SelectAction(const BattleActionMenuEntry &action)
{
	auto actionCallback = callbacks.onActionSelected;
	const auto actionEntity = action.entity;

	ShowTargetMenu(
	    action.targetScope, action.targetGroups,
	    [actionCallback = std::move(actionCallback), actionEntity](std::vector<Engine::ECS::Entity> targetEntities) {
		    if (actionCallback) {
			    actionCallback(std::move(targetEntities), actionEntity);
		    }
	    });
}

std::unique_ptr<Widget> BattleScreen::createMainBattleMenu()
{
	std::vector<std::unique_ptr<Widget>> widgets;
	const auto &currPartyMember = playerParty.at(currentPartyMemberIndex);

	widgets.push_back(padding(8.f, text(currPartyMember.name, 28, sf::Color::White)));
	widgets.push_back(padding(
	    8.f, text(std::format("HP: {}/{}", currPartyMember.currHP, currPartyMember.maxHP), 28, sf::Color::White)));

	widgets.push_back(padding(
	    8.f, text(std::format("MP: {}/{}", currPartyMember.currMP, currPartyMember.maxMP), 28, sf::Color::White)));

	if (battleActorMenuData.baseAttack.has_value()) {
		widgets.push_back(button(onPressed([this] { SelectAction(battleActorMenuData.baseAttack.value()); }),
		                         padding(8.f, text("Attack", 28, sf::Color::White))));
	}

	if (!battleActorMenuData.spells.empty()) {
		widgets.push_back(
		    button(onPressed([this] { ShowSpellMenu(); }), padding(8.f, text("Spell", 28, sf::Color::White))));
	}

	if (!battleActorMenuData.skills.empty()) {
		widgets.push_back(
		    button(onPressed([this] { ShowSkillMenu(); }), padding(8.f, text("Skill", 28, sf::Color::White))));
	}

	widgets.push_back(button(onPressed([] {}), padding(8.f, text("Inventory", 28, sf::Color::White))));

	if (battleActorMenuData.flee.has_value()) {
		widgets.push_back(button(onPressed([this] { SelectAction(battleActorMenuData.flee.value()); }),
		                         padding(8.f, text("Flee", 28, sf::Color::White))));
	}

	return menu(padding(8.f, column(std::move(widgets))));
}

std::unique_ptr<Widget> BattleScreen::createSubMenu(const std::vector<BattleActionMenuEntry> &entries)
{
	std::vector<std::unique_ptr<Widget>> buttons;
	for (const auto &entry : entries) {
		buttons.push_back(button(onPressed([this, entry] { SelectAction(entry); }),
		                         padding(8.f, text(entry.name, 28, sf::Color::White))));
	}

	buttons.push_back(button(onPressed([this] { ShowMain(); }), padding(8.f, text("Back", 28, sf::Color::White))));
	return menu(padding(8.f, column(std::move(buttons))));
}

std::unique_ptr<Widget>
BattleScreen::createTargetMenu(const TargetScope targetScope,
                               const std::vector<TargetResolver::TargetGroup> &targetGroups,
                               const std::function<void(std::vector<Engine::ECS::Entity>)> &onTargetSelected)
{
	std::vector<std::unique_ptr<Widget>> buttons;
	std::vector<Engine::ECS::Entity> allyTargets;
	std::vector<Engine::ECS::Entity> enemyTargets;

	for (const auto &entry : playerParty) {
		if (!entry.isDead) {
			allyTargets.push_back(entry.entity);
		}
	}
	for (const auto &entry : enemies) {
		if (!entry.isDead) {
			enemyTargets.push_back(entry.entity);
		}
	}

	for (const auto &targets : targetGroups) {
		const auto label = GetTargetLabel(targetScope, targets);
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

	buttons.push_back(button(onPressed([this] { ShowMain(); }), padding(8.f, text("Back", 28, sf::Color::White))));
	return menu(padding(8.f, column(std::move(buttons))));
}

std::optional<std::string> BattleScreen::GetTargetLabel(const TargetScope scope,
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

		const auto &entries = scope == TargetScope::SingleEnemy ? enemies : playerParty;

		const auto it = std::ranges::find(entries, targets.front(), &CombatantMenuEntry::entity);

		if (it == entries.end()) {
			return std::nullopt;
		}

		return it->name;
	}
	// TODO: Add Target Label for dead
	case TargetScope::SingleDeadAlly:
		return {};
	case TargetScope::AllDeadAllies:
		return {};
	}
	return std::nullopt;
}

// show functions sets the respective menu as content of the screen

void BattleScreen::ShowMain()
{
	SetRootWidget(createMainBattleMenu());
}

void BattleScreen::ShowSpellMenu()
{
	SetRootWidget(createSubMenu(battleActorMenuData.spells));
}

void BattleScreen::ShowSkillMenu()
{
	SetRootWidget(createSubMenu(battleActorMenuData.skills));
}

void BattleScreen::ShowTargetMenu(const TargetScope targetScope,
                                  const std::vector<TargetResolver::TargetGroup> &targetGroups,
                                  const std::function<void(std::vector<Engine::ECS::Entity>)> &onTargetSelected)
{
	SetRootWidget(createTargetMenu(targetScope, targetGroups, onTargetSelected));
}

void BattleScreen::ShowBattleDialog(std::vector<std::string> messages, std::function<void()> onFinished)
{
	battleDialogMessages = std::move(messages);
	onDialogFinished = std::move(onFinished);
	currentMessageIndex = 0;
	RenderBattleDialog();
}

void BattleScreen::RenderBattleDialog()
{

	SetRootWidget(
	    menu(padding(8.f, column(children(text(battleDialogMessages.at(currentMessageIndex), 28, sf::Color::White),
	                                      button(onPressed([this]() { AdvanceBattleDialog(); }),
	                                             padding(8.f, text("Continue", 20, sf::Color::White)))

	                                          )))));
}

void BattleScreen::AdvanceBattleDialog()
{
	if (battleDialogMessages.empty()) {
		return;
	}

	++currentMessageIndex;
	if (currentMessageIndex < battleDialogMessages.size()) {
		RenderBattleDialog();
		return;
	}

	battleDialogMessages.clear();
	currentMessageIndex = 0;

	if (const auto callback = std::move(onDialogFinished)) {
		callback();
	} else {
		ShowMain();
	}
}