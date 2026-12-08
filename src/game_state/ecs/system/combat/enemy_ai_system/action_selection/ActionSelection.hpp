#pragma once
#include "game_state/ecs/components/combat/EnemyAIComponent.hpp"
#include "game_state/ecs/components/combat/KnownActionsComponent.hpp"
#include "game_state/ecs/system/combat/battle_state/BattleState.hpp"
#include "game_state/ecs/system/combat/combat_action/CombatAction.hpp"
#include "game_state/ecs/system/combat/combat_action/combat_action_executor/CombatActionExecutor.hpp"
#include "game_state/ecs/system/combat/target_resolver/TargetResolver.hpp"

#include <random>

struct ScoredAction {
	CombatAction action;
	// higher score means better action
	float value = 0.f;
	bool operator<(const ScoredAction &other) const { return this->value < other.value; }
};

struct ActionSelectionContext {
	const BattleState &battleState;
	const Engine::ECS::TargetResolver &targetResolver;
	const KnownActionsComponent &knownActionsComponent;
	const EnemyAIComponent &enemyAiComponent;
	const Engine::ECS::Entity &actor;
};

namespace Engine::ECS::ActionSelection {
CombatAction chooseAction(const SystemContext &context, const ActionSelectionContext &actionSelectionContext,
                          CombatActionExecutor &executor, std::mt19937 &rng);

CombatAction selectScoredActionByIntelligence(const std::vector<ScoredAction> &sortedActions, const float intelligence,
                                              std::mt19937 &rng);
}; // namespace Engine::ECS::ActionSelection