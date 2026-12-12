#pragma once
#include "ecs/combat/systems/combat_action/ActionResult.hpp"
#include "ecs/combat/systems/turn_execution_system/BattleOutcomeEvaluator.hpp"
#include "ecs/core/world/World.hpp"

#include <string>
#include <vector>

namespace BattleDialogBuilder {
std::string buildPreActionDialog(const Engine::ECS::World &world, const CombatAction &combatAction);
std::vector<std::string> buildPostActionDialog(const Engine::ECS::World &world, const ActionResult &actionResult);
std::string buildBattleOutcomeDialog(const BattleOutcome &battleOutcome);
} // namespace BattleDialogBuilder