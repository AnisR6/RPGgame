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

	case TargetScope::SingleAlly:
	case TargetScope::SingleEnemy: {
		const auto &candidates = targetScope == TargetScope::SingleAlly ? allies : enemies;
		std::vector<TargetGroup> result;

		for (const auto candidate : candidates) {
			if (!world.HasComponent<DeadComponent>(candidate)) {
				result.push_back({candidate});
			}
		}
		return result;
	}
	case TargetScope::AllAllies:
	case TargetScope::AllEnemies: {
		const auto &candidates = targetScope == TargetScope::AllAllies ? allies : enemies;
		TargetGroup targetGroup;

		for (const auto candidate : candidates) {
			if (!world.HasComponent<DeadComponent>(candidate)) {
				targetGroup.push_back(candidate);
			}
		}

		if (targetGroup.empty()) {
			return {};
		}

		return {std::move(targetGroup)};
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
		TargetGroup targetGroup;

		for (const auto ally : allies) {
			if (world.HasComponent<DeadComponent>(ally)) {
				targetGroup.push_back(ally);
			}
		}

		if (targetGroup.empty()) {
			return {};
		}
		return {std::move(targetGroup)};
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

	auto targetGroups = resolve(targetScope, action.actorEntity, allies, opponents);

	if (targetGroups.empty()) {
		action.targetEntities.clear();
		return false;
	}

	if (std::ranges::find(targetGroups, action.targetEntities) != targetGroups.end()) {
		return true;
	}

	action.targetEntities = std::move(targetGroups.front());
	return true;
}
} // namespace Engine::ECS