#pragma once
#include "game_logic/modes/game_mode/battle_mode/BattleMode.hpp"
#include "game_state/ecs/components/combat/EnemyAIComponent.hpp"
#include "game_state/ecs/components/combat/KnownActionsComponent.hpp"
#include "game_state/ecs/system/ISystem.hpp"
#include "game_state/ecs/system/combat/combat_action/CombatAction.hpp"

struct ScoredAction {
	CombatAction action;
	// higher score means better action
	float value = 0.f;
	bool operator<(const ScoredAction &other) const { return this->value < other.value; }
};

namespace Engine::ECS {
class EnemyAISystem : public ISystem {
  private:
	BattleState &battleState;
	const TargetResolver &targetResolver;
	CombatActionExecutor &executor;

	[[nodiscard]] std::vector<CombatAction> possibleActions(const SystemContext &context, Entity actor,
	                                                        const std::vector<Entity> &knownActions) const;

	[[nodiscard]] ScoredAction valuateAction(const SystemContext &context, const CombatAction &action,
	                                         const EnemyAIProfile &profile) const;

	[[nodiscard]] std::vector<ScoredAction> valuateActions(const SystemContext &context, const EnemyAIProfile &profile,
	                                                       const std::vector<CombatAction> &possibleActions) const;

	[[nodiscard]] CombatAction chooseHighestValuatedAction(const SystemContext &context, const Entity &actor,
	                                                       const EnemyAIProfile &profile,
	                                                       const std::vector<Entity> &knownActions) const;

  public:
	EnemyAISystem(BattleState &battleState, const TargetResolver &targetResolver, CombatActionExecutor &executor);
	void Update(SystemContext &context, float deltaTime) override;
};
} // namespace Engine::ECS