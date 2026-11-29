#include "BattleDialogBuilder.hpp"

namespace BattleDialogBuilder {

namespace {
std::string buildEffectDialog(const DamageEffectResult &effectResult)
{
	// targetName should not be part of DamageEffectResult
	std::string message;
	message +=
	    "Does " + std::to_string(effectResult.dealtDamage) + " points of damage to the " + effectResult.targetName;

	if (effectResult.gotKilled) {
		message += "The " + effectResult.targetName + " is defeated.";
	}
	return message;
}

std::string buildEffectDialog(const HealingEffectResult &effectResult)
{
	return "";
}

std::string buildEffectDialog(const CostMPEffectResult &effectResult)
{
	return "";
}
} // namespace

std::string buildPreActionDialog(const std::string &actorName, const std::string &actionVerb,
                                 const std::string &actionName, const std::vector<std::string> &targetNames)
{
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

std::vector<std::string> buildPostActionDialog(const ActionResult &actionResult)
{
	std::vector<std::string> messages;
	messages.reserve(actionResult.size());
	for (const auto &effectResult : actionResult) {
		messages.push_back(std::visit([](const auto &result) { return buildEffectDialog(result); }, effectResult));
	}
	return messages;
}

}; // namespace BattleDialogBuilder