#include "BattleController.hpp"

#include "application/combat/battle_dialog_builder/BattleDialogBuilder.hpp"
#include "ecs/combat/components/BaseAttackComponent.hpp"
#include "ecs/combat/components/CombatSkillComponent.hpp"
#include "ecs/combat/components/FleeComponent.hpp"
#include "ecs/combat/components/KnownActionsComponent.hpp"
#include "ecs/combat/components/SpellComponent.hpp"
#include "ecs/combat/components/StatsComponent.hpp"
#include "ecs/shared/components/NameComponent.hpp"

#include <stdexcept>

BattleController::BattleController(BattleMessageBus &messageBus, BattleScreen &screen, Engine::ECS::World &world)
    : messageBus(messageBus), screen(screen), world(world)
{
	messageBus.Subscribe<BattleInfoResponse>(
	    [this](const BattleInfoResponse &response) { UpdateBattleInfo(response); });

	messageBus.Subscribe<ShowPreActionDialogRequest>(
	    [this](const ShowPreActionDialogRequest &request) { ShowPreActionDialog(request); });

	messageBus.Subscribe<PlayBattleAnimationRequest>(
	    [this](const PlayBattleAnimationRequest &request) { PlayBattleAnimation(request); });

	messageBus.Subscribe<ShowPostActionDialogRequest>(
	    [this](const ShowPostActionDialogRequest &request) { ShowPostActionDialog(request); });

	messageBus.Subscribe<PlayerTurnStarted>([this](const PlayerTurnStarted &) { RequestBattleInfo(); });

	messageBus.Subscribe<ShowBattleOutcomeDialogRequest>(
	    [this](const ShowBattleOutcomeDialogRequest &request) { ShowBattleOutcomeDialog(request); });
}

void BattleController::UpdateBattleInfo(const BattleInfoResponse &response)
{
	// Extract Data of the entities that will be displayed in the screen
	partyMembers = response.playerPartyEntities;
	enemies = response.enemyPartyEntities;
	currentActorIndex = response.currentActorIndex;

	SetBattleInfoForBattleScreen();
	SetCallbacksForBattleScreen();
	SetBattleActorMenuDataForBattleScreen();
}

// fetching initial battle data
void BattleController::RequestBattleInfo() const
{
	messageBus.Publish(BattleInfoRequest{});
}

// create entries for UI
BattleActionMenuEntry BattleController::CreateActionEntry(const Engine::ECS::Entity actionEntity,
                                                          const Engine::ECS::Entity actor) const
{
	if (!world.HasComponent<TargetScopeComponent>(actionEntity)) {
		throw std::runtime_error("BattleController: Action has no TargetScopeComponent");
	}
	auto [name] = world.GetComponent<NameComponent>(actionEntity);
	auto [targetScope] = world.GetComponent<TargetScopeComponent>(actionEntity);
	auto targetGroups = TargetResolver::Resolve(targetScope, actor, partyMembers, enemies, world);
	return {.entity = actionEntity, .name = name, .targetScope = targetScope, .targetGroups = std::move(targetGroups)};
}

CombatantMenuEntry BattleController::CreateCombatantMenuEntry(const Engine::ECS::Entity combatantEntity) const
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

void BattleController::ShowPreActionDialog(const ShowPreActionDialogRequest &request) const
{
	const auto &message = BattleDialogBuilder::buildPreActionDialog(world, request.combatAction);
	DisplayMessageInBattleScreen({message}, [this]() { messageBus.Publish(ShowPreActionDialogFinished{}); });
}

void BattleController::ShowPostActionDialog(const ShowPostActionDialogRequest &request) const
{
	const std::vector<std::string> &messages = BattleDialogBuilder::buildPostActionDialog(world, request.actionResult);
	DisplayMessageInBattleScreen(messages, [this]() { messageBus.Publish(ShowPostActionDialogFinished{}); });
}

void BattleController::ShowBattleOutcomeDialog(const ShowBattleOutcomeDialogRequest &request) const
{
	const std::string &message = BattleDialogBuilder::buildBattleOutcomeDialog(request.battleOutcome);
	DisplayMessageInBattleScreen({message}, [this]() { messageBus.Publish(ShowBattleOutcomeDialogFinished{}); });
}

void BattleController::DisplayMessageInBattleScreen(const std::vector<std::string> &messages,
                                                    const std::function<void()> &onFinished) const
{
	screen.ShowBattleDialog(messages, [onFinished]() { onFinished(); });
}

void BattleController::PlayBattleAnimation(const PlayBattleAnimationRequest &request) const
{
	// placeholder for now until animations are implemented
	messageBus.Publish(PlayBattleAnimationFinished{});
}

void BattleController::SetBattleInfoForBattleScreen() const
{
	std::vector<CombatantMenuEntry> playerPartyEntries;
	std::vector<CombatantMenuEntry> enemyEntries;

	for (const auto &partyMember : partyMembers) {
		playerPartyEntries.push_back(CreateCombatantMenuEntry(partyMember));
	}

	for (const auto &enemy : enemies) {
		enemyEntries.push_back(CreateCombatantMenuEntry(enemy));
	}

	screen.SetBattleInfo(playerPartyEntries, enemyEntries, currentActorIndex);
}

void BattleController::SetCallbacksForBattleScreen()
{
	callbacks.onActionSelected = [this](const std::vector<Engine::ECS::Entity> &targetEntities,
	                                    const Engine::ECS::Entity actionEntity) {
		const auto actor = partyMembers.at(currentActorIndex);

		messageBus.Publish(CombatActionRequest{
		    {.actorEntity = actor, .targetEntities = targetEntities, .actionEntity = actionEntity}});
	};

	screen.SetCallbacks(std::move(callbacks));
}

void BattleController::SetBattleActorMenuDataForBattleScreen() const
{
	const auto &actor = partyMembers.at(currentActorIndex);
	const auto &knownActionsEntities = world.GetComponent<KnownActionsComponent>(actor).knownActionEntities;

	std::optional<BattleActionMenuEntry> baseAttack;
	std::optional<BattleActionMenuEntry> flee;
	std::vector<BattleActionMenuEntry> spells;
	std::vector<BattleActionMenuEntry> skills;

	for (const auto knownAction : knownActionsEntities) {
		if (world.HasComponent<BaseAttackComponent>(knownAction)) {
			baseAttack = CreateActionEntry(knownAction, actor);
		} else if (world.HasComponent<FleeComponent>(knownAction)) {
			flee = CreateActionEntry(knownAction, actor);
		} else if (world.HasComponent<SpellComponent>(knownAction)) {
			spells.push_back(CreateActionEntry(knownAction, actor));
		} else if (world.HasComponent<CombatSkillComponent>(knownAction)) {
			skills.push_back(CreateActionEntry(knownAction, actor));
		}
	}

	BattleActorMenuData data{.baseAttack = std::move(baseAttack),
	                         .flee = std::move(flee),
	                         .spells = std::move(spells),
	                         .skills = std::move(skills)};

	screen.SetBattleActorMenuData(std::move(data));
}
