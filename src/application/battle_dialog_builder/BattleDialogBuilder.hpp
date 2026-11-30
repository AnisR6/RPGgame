#pragma once
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"
#include "game_state/ecs/system/combat/combat_action/CombatAction.hpp"
#include "game_state/ecs/system/combat/turn_execution_system/BattleOutcomeEvaluator.hpp"
#include "game_state/ecs/world/World.hpp"
#include <string>

namespace BattleDialogBuilder {
std::string buildPreActionDialog(const Engine::ECS::World &world, const CombatAction &combatAction);
std::vector<std::string> buildPostActionDialog(const Engine::ECS::World &world, const ActionResult &actionResult);
std::string buildBattleOutcomeDialog(const BattleOutcome &battleOutcome);
} // namespace BattleDialogBuilder