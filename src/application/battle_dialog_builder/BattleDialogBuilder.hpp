#pragma once
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"
#include "game_state/ecs/system/combat/combat_action/CombatAction.hpp"
#include "game_state/ecs/world/World.hpp"
#include <string>

namespace BattleDialogBuilder {
std::string buildPreActionDialog(const Engine::ECS::World &world, const CombatAction &combatAction);
std::vector<std::string> buildPostActionDialog(const Engine::ECS::World &world, const ActionResult &actionResult);
} // namespace BattleDialogBuilder