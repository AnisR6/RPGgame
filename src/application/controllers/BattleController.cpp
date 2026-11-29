#include "BattleController.hpp"

#include "application/battle_dialog_builder/BattleDialogBuilder.hpp"

#include <utility>

#include "application/messages/BattleMessage.hpp"
#include "game_state/ecs/components/NameComponent.hpp"
#include "game_state/ecs/components/combat/BaseAttackComponent.hpp"
#include "game_state/ecs/components/combat/CombatSkillComponent.hpp"
#include "game_state/ecs/components/combat/DeadComponent.hpp"
#include "game_state/ecs/components/combat/FleeComponent.hpp"
#include "game_state/ecs/components/combat/KnownActionsComponent.hpp"
#include "game_state/ecs/components/combat/SpellComponent.hpp"
#include "game_state/ecs/components/combat/StatsComponent.hpp"
#include "presentation/screens/battle_screen/BattleScreen.hpp"

BattleController::BattleController(BattleMessageBus &messageBus, const Engine::ECS::World &world,
                                   const Engine::ECS::TargetResolver &targetResolver)
    : battleMessageBus(messageBus), world(world), targetResolver(targetResolver)
{
	messageBus.subscribe<BattleInfoResponse>(
	    [this](const BattleInfoResponse &response) { updateBattleInfo(response); });

	messageBus.subscribe<ShowBattleDialogRequest>(
	    [this](const ShowBattleDialogRequest &request) { showPreActionDialog(request); });

	messageBus.subscribe<PlayBattleAnimationRequest>(
	    [this](const PlayBattleAnimationRequest &request) { playBattleAnimation(request); });
	;
	messageBus.subscribe<PlayerTurnStarted>([this](const PlayerTurnStarted &) { requestBattleInfo(); });
}

void BattleController::updateBattleInfo(const BattleInfoResponse &response)
{
	// Extract Data of the entities that will be displayed in the screen
	partyMembers = response.playerPartyEntities;
	enemies = response.enemyPartyEntities;
	currentActorIndex = response.currentActorIndex;

	setBattleInfoForBattleScreen();
	setCallbacksForBattleScreen();
	setBattleActorMenuDataForBattleScreen();
}

// fetching initial battle data
void BattleController::requestBattleInfo() const
{
	battleMessageBus.publish(BattleInfoRequest{});
}

// create entries for UI
BattleActionMenuEntry BattleController::createActionEntry(const Engine::ECS::Entity actionEntity,
                                                          const Engine::ECS::Entity actor) const
{
	if (!world.HasComponent<TargetScopeComponent>(actionEntity)) {
		throw std::runtime_error("BattleController: Action has no TargetScopeComponent");
	}
	auto [name] = world.GetComponent<NameComponent>(actionEntity);
	auto [targetScope] = world.GetComponent<TargetScopeComponent>(actionEntity);
	auto targetGroups = targetResolver.resolve(targetScope, actor, partyMembers, enemies);
	return {.entity = actionEntity, .name = name, .targetScope = targetScope, .targetGroups = std::move(targetGroups)};
}

CombatantMenuEntry BattleController::createCombatantMenuEntry(const Engine::ECS::Entity combatantEntity) const
{
	auto [name] = world.GetComponent<NameComponent>(combatantEntity);
	const auto &stats = world.GetComponent<StatsComponent>(combatantEntity);
	return {.entity = combatantEntity,
	        .name = name,
	        .maxHP = stats.maxHP,
	        .currHP = stats.currHP,
	        .maxMP = stats.maxMP,
	        .currMP = stats.currMP,
	        .isDead = world.HasComponent<DeadComponent>(combatantEntity)};
}

void BattleController::showPreActionDialog(const ShowBattleDialogRequest &request) const
{
	const auto &actorName = world.GetComponent<NameComponent>(request.actorEntity).name;
	const auto &actionName = world.GetComponent<NameComponent>(request.actionEntity).name;
	const auto actionVerb = world.HasComponent<SpellComponent>(request.actionEntity) ? "casts" : "uses";
	std::vector<std::string> targetNames;
	targetNames.reserve(request.targetEntities.size());
	for (const auto target : request.targetEntities) {
		targetNames.emplace_back(world.GetComponent<NameComponent>(target).name);
	}
	const auto &message = BattleDialogBuilder::buildPreActionDialog(actorName, actionVerb, actionName, targetNames);
	displayMessageInBattleScreen(message);
}

void BattleController::showPostActionDialog(const ActionResult &actionResult) const
{
	const std::vector<std::string> &messages = BattleDialogBuilder::buildPostActionDialog(actionResult);
	for (const auto &message : messages) {
		displayMessageInBattleScreen(message);
	}
}

// TODO: ShowBattleDialogFinished should not be published after every single message but every last
void BattleController::displayMessageInBattleScreen(const std::string &message) const
{
	BattleScreen::getInstance().showBattleDialog(message,
	                                             [this]() { battleMessageBus.publish(ShowPreActionDialogFinished{}); });
}

void BattleController::playBattleAnimation(const PlayBattleAnimationRequest &request) const
{
	// placeholder for now until animations are implemented
	battleMessageBus.publish(PlayBattleAnimationFinished{});
}

void BattleController::setBattleInfoForBattleScreen() const
{
	std::vector<CombatantMenuEntry> playerPartyEntries;
	std::vector<CombatantMenuEntry> enemyEntries;

	for (const auto &partyMember : partyMembers) {
		playerPartyEntries.push_back(createCombatantMenuEntry(partyMember));
	}

	for (const auto &enemy : enemies) {
		enemyEntries.push_back(createCombatantMenuEntry(enemy));
	}

	BattleScreen::getInstance().setBattleInfo(playerPartyEntries, enemyEntries, currentActorIndex);
}

void BattleController::setCallbacksForBattleScreen()
{
	callbacks.onActionSelected = [this](std::vector<Engine::ECS::Entity> targetEntities,
	                                    const Engine::ECS::Entity actionEntity) {
		const auto actor = partyMembers.at(currentActorIndex);

		battleMessageBus.publish(CombatActionRequest{
		    .actorEntity = actor, .targetEntities = std::move(targetEntities), .actionEntity = actionEntity});
	};

	BattleScreen::getInstance().setCallbacks(std::move(callbacks));
}

void BattleController::setBattleActorMenuDataForBattleScreen() const
{
	const auto actor = partyMembers.at(currentActorIndex);
	const auto knownActionsEntities = world.GetComponent<KnownActionsComponent>(actor).knownActionEntities;

	std::optional<BattleActionMenuEntry> baseAttack;
	std::optional<BattleActionMenuEntry> flee;
	std::vector<BattleActionMenuEntry> spells;
	std::vector<BattleActionMenuEntry> skills;

	for (const auto knownAction : knownActionsEntities) {
		if (world.HasComponent<BaseAttackComponent>(knownAction)) {
			baseAttack = createActionEntry(knownAction, actor);
		} else if (world.HasComponent<FleeComponent>(knownAction)) {
			flee = createActionEntry(knownAction, actor);
		} else if (world.HasComponent<SpellComponent>(knownAction)) {
			spells.push_back(createActionEntry(knownAction, actor));
		} else if (world.HasComponent<CombatSkillComponent>(knownAction)) {
			skills.push_back(createActionEntry(knownAction, actor));
		}
	}

	BattleActorMenuData data{
	    .baseAttack = baseAttack,
	    .flee = flee,
	    .spells = spells,
	    .skills = skills,
	};

	BattleScreen::getInstance().setBattleActorMenuData(std::move(data));
}
