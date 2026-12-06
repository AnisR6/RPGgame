#include "BattleDialogBuilder.hpp"

#include "game_state/ecs/components/NameComponent.hpp"
#include "game_state/ecs/components/combat/SpellComponent.hpp"
#include "game_state/ecs/system/combat/combat_action/CombatAction.hpp"
#include "game_state/ecs/world/World.hpp"

namespace BattleDialogBuilder {

namespace {
std::vector<std::string> buildEffectDialog(const Engine::ECS::World &world, const DamageEffectResult &effectResult)
{
	std::vector<std::string> messages;
	for (const auto &outcome : effectResult.outcomes) {
		std::string message;
		const auto targetName = world.GetComponent<NameComponent>(outcome.targetEntity).name;

		message += targetName + " takes " + std::to_string(outcome.dealtDamage) + " points of damage.";

		if (outcome.gotKilled) {
			message += " " + targetName + " is defeated.";
		}
		messages.push_back(message);
	}
	return messages;
}

std::vector<std::string> buildEffectDialog(const Engine::ECS::World &world, const HealingEffectResult &effectResult)
{
	std::vector<std::string> messages;
	for (const auto &outcome : effectResult.outcomes) {
		std::string message;
		const auto &targetName = world.GetComponent<NameComponent>(outcome.targetEntity).name;
		if (outcome.targetPrevHP == 0) {
			message += targetName + " was revived. ";
		}
		message += targetName + " recovers " + std::to_string(outcome.healedHP) + " HP.";
		messages.push_back(message);
	}
	return messages;
}

std::vector<std::string> buildEffectDialog(const Engine::ECS::World &world, const CostMPEffectResult &effectResult)
{
	return {};
}
} // namespace

std::string buildPreActionDialog(const Engine::ECS::World &world, const CombatAction &combatAction)
{
	auto &actorName = world.GetComponent<NameComponent>(combatAction.actorEntity).name;
	const auto &actionName = world.GetComponent<NameComponent>(combatAction.actionEntity).name;
	const auto actionVerb = world.HasComponent<SpellComponent>(combatAction.actionEntity) ? "casts" : "uses";

	std::vector<std::string> targetNames;
	targetNames.reserve(combatAction.targetEntities.size());
	for (const auto target : combatAction.targetEntities) {
		targetNames.emplace_back(world.GetComponent<NameComponent>(target).name);
	}

	std::string message = actorName + " " + actionVerb + " " + actionName;
	if (!targetNames.empty()) {
		message += " on ";
		for (std::size_t i = 0; i < targetNames.size(); ++i) {
			if (i > 0 && i != targetNames.size() - 1) {
				message += ", ";
			}
			if (i > 0 && i == targetNames.size() - 1) {
				message += " and ";
			}
			message += targetNames.at(i);
		}
	}
	message += '.';
	return message;
}

std::vector<std::string> buildPostActionDialog(const Engine::ECS::World &world, const ActionResult &actionResult)
{
	std::vector<std::string> messages;
	messages.reserve(actionResult.size());
	for (const auto &effectResult : actionResult) {
		std::visit(
		    [&world, &messages](const auto &result) {
			    for (auto &message : buildEffectDialog(world, result)) {
				    messages.push_back(std::move(message));
			    }
		    },
		    effectResult);
	}
	return messages;
}

std::string buildBattleOutcomeDialog(const BattleOutcome &battleOutcome)
{
	switch (battleOutcome) {
	case BattleOutcome::Ongoing: {
		throw std::logic_error("Battle is still ongoing");
	}
	case BattleOutcome::Victory: {
		return "Victory!";
	}
	case BattleOutcome::Defeat: {
		return "Your party has been defeated!";
	}
	case BattleOutcome::Escaped: {
		// TODO: flee logic
	}
	}

	throw std::logic_error("Invalid battle outcome");
}
}; // namespace BattleDialogBuilder