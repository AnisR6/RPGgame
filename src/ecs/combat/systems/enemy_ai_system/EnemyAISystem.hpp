#pragma once
#include "ecs/combat/components/DeadComponent.hpp"
#include "ecs/combat/components/EnemyAIComponent.hpp"
#include "ecs/combat/components/KnownActionsComponent.hpp"
#include "ecs/combat/components/StatsComponent.hpp"
#include "ecs/combat/systems/BattleState.hpp"
#include "ecs/combat/systems/combat_action/CombatAction.hpp"
#include "ecs/core/systems/ISystem.hpp"

struct ScoredAction {
	CombatAction action;
	float value = 0.f;

	bool operator<(const ScoredAction &other) const { return this->value < other.value; }
};

namespace Engine::ECS {
class EnemyAISystem : public ISystem {
  private:
	BattleState &battleState;

	[[nodiscard]] std::vector<CombatAction> PossibleActions(const SystemContext &context, Entity actor,
	                                                        const std::vector<Entity> &knownActions) const;

	float ValuateAction(SystemContext &context, const CombatAction &action, const EnemyAIProfile &profile,
	                    const StatsComponent &actorStats);

	std::vector<ScoredAction> ValuateActions(SystemContext &context, Entity actor, const EnemyAIProfile &profile,
	                                         const std::vector<Entity> &knownActions, const StatsComponent &actorStats);

	CombatAction ChooseHighestValuatedAction(SystemContext &context, Entity actor, const EnemyAIProfile &profile,
	                                         const std::vector<Entity> &knownActions, const StatsComponent &actorStats);

  public:
	explicit EnemyAISystem(BattleState &battleState) : battleState(battleState) {}

	void Update(SystemContext &context, float deltaTime) override
	{
		if (battleState.battlePhaseState.currentPhase != BattlePhase::EnemyAITurn) {
			return;
		}

		// chose action for each enemy, push action onto roundActions
		const auto query = context.CreateQuery<Including<EnemyAIComponent, KnownActionsComponent, StatsComponent>,
		                                       Excluding<DeadComponent>>();
		query.ForEach([this, &context](const Entity entity, const EnemyAIComponent &ai,
		                               const KnownActionsComponent &knownActions, const StatsComponent &stats) {
			const auto bestAction =
			    ChooseHighestValuatedAction(context, entity, ai.profile, knownActions.knownActionEntities, stats);

			battleState.roundActionsState.roundActions.push_back(bestAction);
		});

		battleState.battlePhaseState.currentPhase = BattlePhase::ExecuteTurn;
	}
};
} // namespace Engine::ECS