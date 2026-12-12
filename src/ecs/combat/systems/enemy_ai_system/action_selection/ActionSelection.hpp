#pragma once

#include "../../../components/EnemyAIComponent.hpp"
#include "ecs/combat/components/KnownActionsComponent.hpp"
#include "ecs/combat/systems/BattleState.hpp"
#include "ecs/combat/systems/combat_action/CombatAction.hpp"
#include "ecs/combat/systems/combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "ecs/core/systems/SystemContext.hpp"
#include <random>

namespace Engine::ECS {
}
struct ScoredAction {
	CombatAction action;
	// higher score means better action
	float value = 0.f;
	bool operator<(const ScoredAction &other) const { return this->value < other.value; }
};

struct ActionSelectionContext {
	const BattleState &battleState;
	const KnownActionsComponent &knownActionsComponent;
	const EnemyAIComponent &enemyAiComponent;
	const Engine::ECS::Entity &actor;
};

namespace Engine::ECS::ActionSelection {
CombatAction chooseAction(const SystemContext &context, const ActionSelectionContext &actionSelectionContext,
                          CombatActionExecutor &executor, std::mt19937 &rng);

CombatAction selectScoredActionByIntelligence(const std::vector<ScoredAction> &sortedActions, float intelligence,
                                              std::mt19937 &rng);
}; // namespace Engine::ECS::ActionSelection