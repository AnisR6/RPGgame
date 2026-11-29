#pragma once
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"

namespace BattleDialogBuilder {
std::string buildPreActionDialog(const std::string &actorName, const std::string &actionVerb,
                                 const std::string &actionName, const std::vector<std::string> &targetNames);
std::vector<std::string> buildPostActionDialog(const ActionResult &actionResult);
} // namespace BattleDialogBuilder