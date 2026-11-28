#include "TargetResolver.hpp"
#include "game_state/ecs/components/combat/DeadComponent.hpp"

namespace Engine::ECS {
[[nodiscard]] std::vector<TargetGroup> TargetResolver::resolve(const TargetScope targetScope, Entity actor,
                                                               const std::vector<Entity> &allies,
                                                               const std::vector<Entity> &enemies) const
{
	switch (targetScope) {
	case TargetScope::Self:
		return {{actor}};

	case TargetScope::SingleAlly: {
		std::vector<TargetGroup> result;

		for (const auto ally : allies) {
			result.push_back({ally});
		}
		return result;
	}
	case TargetScope::SingleEnemy: {
		std::vector<TargetGroup> result;

		for (const auto enemy : enemies) {
			result.push_back({enemy});
		}
		return result;
	}
	case TargetScope::AllAllies: {
		return allies.empty() ? std::vector<TargetGroup>{} : std::vector<TargetGroup>{allies};
	}
	case TargetScope::AllEnemies: {
		return enemies.empty() ? std::vector<TargetGroup>{} : std::vector<TargetGroup>{enemies};
	}
	case TargetScope::SingleDeadAlly: {
		std::vector<TargetGroup> result;

		for (const auto ally : allies) {
			if (world.HasComponent<DeadComponent>(ally)) {
				result.push_back({ally});
			}
		}

		return result;
	}
	case TargetScope::AllDeadAllies: {
		std::vector<Entity> deadAllies;

		std::vector<TargetGroup> result;
		for (const auto ally : allies) {
			if (world.HasComponent<DeadComponent>(ally)) {
				deadAllies.push_back(ally);
			}
		}

		result.push_back(std::move(deadAllies));
		return result;
	}
	}

	return {};
}

bool TargetResolver::retarget(const BattleState &state, CombatAction &action) const
{
	const auto &targetScope = world.GetComponent<TargetScopeComponent>(action.actionEntity).targetScope;
	const auto &players = state.turnOrderState.playerPartyEntities;
	const auto &enemies = state.turnOrderState.enemyEntities;

	const bool actorIsPlayer = std::ranges::find(players, action.actorEntity) != players.end();
	const auto &allies = actorIsPlayer ? players : enemies;
	const auto &opponents = actorIsPlayer ? enemies : players;

	switch (targetScope) {
	case TargetScope::SingleEnemy:
	case TargetScope::SingleAlly: {
		const auto &candidates = targetScope == TargetScope::SingleEnemy ? opponents : allies;

		if (!action.targetEntities.empty()) {
			// check if original target is still living
			const auto originalTarget = action.targetEntities.front();

			if (std::ranges::find(candidates, originalTarget) != candidates.end()
			    && !world.HasComponent<DeadComponent>(originalTarget)) {
				return true;
			}
		}

		for (const auto candidate : candidates) {
			if (!world.HasComponent<DeadComponent>(candidate)) {
				action.targetEntities = {candidate};
				return true;
			}
		}

		// all targets are dead
		action.targetEntities.clear();
		return false;
	}
	case TargetScope::AllEnemies:
	case TargetScope::AllAllies: {
		const auto &candidates = targetScope == TargetScope::AllEnemies ? opponents : allies;
		action.targetEntities.clear();

		for (const auto candidate : candidates) {
			if (!world.HasComponent<DeadComponent>(candidate)) {
				action.targetEntities.push_back(candidate);
			}
		}

		return !action.targetEntities.empty();
	}
	case TargetScope::Self: {
		action.targetEntities = {action.actorEntity};
		return !world.HasComponent<DeadComponent>(action.actorEntity);
	}
	case TargetScope::SingleDeadAlly: {
		if (!action.targetEntities.empty()) {
			const auto &originalTarget = action.targetEntities.front();

			if (std::ranges::find(allies, originalTarget) != allies.end()
			    && world.HasComponent<DeadComponent>(originalTarget)) {
				return true;
			}
		}

		for (const auto ally : allies) {
			if (world.HasComponent<DeadComponent>(ally)) {
				action.targetEntities = {ally};
				return true;
			}
		}

		action.targetEntities.clear();
		return false;
	}
	case TargetScope::AllDeadAllies: {
		action.targetEntities.clear();
		for (const auto ally : allies) {
			if (world.HasComponent<DeadComponent>(ally)) {
				action.targetEntities.push_back(ally);
			}
		}
		return !action.targetEntities.empty();
	}
	}
	return false;
}
} // namespace Engine::ECS